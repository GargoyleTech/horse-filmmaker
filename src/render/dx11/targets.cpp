#include "renderer.h"

namespace dx11 {
void Renderer::setTarget(UINT i, Target target) {
    if (!(rt[i]==target)) {
        rt[i]=target;
        dirtyTargets=true;
    }
    if (!i && target) {
        auto d=target.desc();
        setViewport({0,0,d.Width,d.Height,0,1});
        setScissor(target.bounds());
    }
}

void Renderer::setDepth(Target target) {
    if (ds==target) return;
    ds=target;
    dirtyTargets=true;
    dirtyStates|=Raster; // The bias scale follows the depth format.
}

void Renderer::setViewport(const D3DVIEWPORT9 &v) {
    viewport=v;
    dirtyStates|=Viewport;
}
void Renderer::setScissor(const RECT &r) {
    scissor=r;
    dirtyStates|=Viewport;
}

void Renderer::unbindReads() {
    ID3D11ShaderResourceView *empty[16]{};
    ctx->PSSetShaderResources(0,16,empty);
    ctx->VSSetShaderResources(0,4,empty);
    memset(boundViews,0,sizeof(boundViews));
    memset(boundImages,0,sizeof(boundImages));
    dirtySamples=~0u;
}

// The contents changed. Mip chains that the driver generates are refreshed
// when the texture is next bound.
void Renderer::touched(Image &image) {
    image.dirty=true;
    image.queued=false;
    if (!image.autoMips) return;
    for (UINT i=0;i<20;++i) if (textures[i]==&image) dirtySamples|=1u<<i;
}

void Renderer::bindTargets() {
    submit();
    // A texture can change from sampler to target without an explicit unbind
    // in the Source stream. Drop stale reads before binding the next pass.
    ID3D11RenderTargetView *views[4]{};
    UINT count=0;
    // The first run of a range draws normals in place of the picture.
    const bool rehearsal=rehearsing() && rt[0].image==range.scene;
    if (rehearsal) {
        views[0]=film.compact->rtv(0,false);
        count=1;
    } else for (UINT i=0;i<4;++i) {
        if (!rt[i]) continue;
        views[i]=rt[i].image->rtv(rt[i].index,rs[D3DRS_SRGBWRITEENABLE]!=0);
        touched(*rt[i].image);
        count=i+1;
    }
    for (UINT i=0;i<20;++i) {
        if (!boundViews[i]) continue;
        bool conflict=boundImages[i]==ds.image;
        for (auto &t:rt) conflict|=boundImages[i]==t.image;
        if (!conflict) continue;
        ID3D11ShaderResourceView *empty=nullptr;
        if (i<16) ctx->PSSetShaderResources(i,1,&empty);
        else ctx->VSSetShaderResources(i-16,1,&empty);
        boundViews[i]=nullptr;
        boundImages[i]=nullptr;
    }
    // Reads that the previous or the new targets hide need another look.
    dirtySamples=~0u;
    ID3D11DepthStencilView *depth=nullptr;
    if (ds && rt[0]) {
        auto d=rt[0].desc();
        depth=ds.image->dsv(ds.index,d.Width,d.Height,d.MultiSampleType);
    }
    ctx->OMSetRenderTargets(count,views,depth);
    dirtyTargets=false;
}

HRESULT Renderer::fill(Target target, const RECT *r, D3DCOLOR color) {
    if (rehearsing()) return S_OK;
    float rgba[4];
    unpack(target.image==film.normals ? 0 : color,rgba);
    auto view=target.image->rtv(target.index,false);
    if (!view) return D3DERR_INVALIDCALL;
    touched(*target.image);
    if (r && ctx1) ctx1->ClearView(view,rgba,r,1);
    else ctx->ClearRenderTargetView(view,rgba);
    return S_OK;
}

void Renderer::clear(const D3DRECT *rects, DWORD count, DWORD flags, D3DCOLOR color, float z, DWORD stencil) {
    if (rehearsing()) return;
    if (timing) timePass("clear",rt[0]);
    auto &vp=viewport;
    RECT extent{LONG(vp.X),LONG(vp.Y),LONG(vp.X+vp.Width),LONG(vp.Y+vp.Height)};
    if (rs[D3DRS_SCISSORTESTENABLE] && !IntersectRect(&extent,&extent,&scissor)) return;
    for (DWORD i=0;i<std::max(1ul,count);++i) {
        RECT area=extent;
        if (count) {
            RECT requested{rects[i].x1,rects[i].y1,rects[i].x2,rects[i].y2};
            if (!IntersectRect(&area,&area,&requested)) continue;
        }
        if (flags&D3DCLEAR_TARGET) {
            for (auto &target:rt) {
                if (!target || target.image->desc.Format==NullTarget) continue;
                auto whole=target.bounds();
                if (FAILED(fill(target,EqualRect(&area,&whole) ? nullptr : &area,color))) return;
            }
        }
        if (ds && rt[0] && (flags&(D3DCLEAR_ZBUFFER|D3DCLEAR_STENCIL))) {
            UINT bits=0;
            if (flags&D3DCLEAR_ZBUFFER) bits|=D3D11_CLEAR_DEPTH;
            if ((flags&D3DCLEAR_STENCIL) && ds.image->format.depth==DXGI_FORMAT_D24_UNORM_S8_UINT)
                bits|=D3D11_CLEAR_STENCIL;
            auto whole=rt[0].bounds();
            auto d=rt[0].desc();
            auto view=ds.image->dsv(ds.index,d.Width,d.Height,d.MultiSampleType);
            if (!view) return;
            if (ctx1 && bits==D3D11_CLEAR_DEPTH && !EqualRect(&whole,&area)) {
                const float depth[4]={z,0,0,0};
                ctx1->ClearView(view,depth,&area,1);
            } else if (bits) ctx->ClearDepthStencilView(view,bits,z,BYTE(stencil));
        }
    }
}

void Renderer::copyAll(Image &src, Image &dst) {
    ctx->CopyResource(dst.gpu.Get(),src.gpu.Get());
    touched(dst);
}

void Renderer::upload(Image &image, UINT index, const D3D11_BOX *box, const void *data, UINT pitch, UINT slice) {
    ctx->UpdateSubresource(image.gpu.Get(),index,box,data,pitch,slice);
    touched(image);
}

void Renderer::use(Storage &memory, ID3D11Buffer *buffer) {
    if (memory.now==buffer) return;
    memory.now=buffer;
    for (UINT i=0;i<16;++i) if (streams[i]==&memory) dirtyStreams|=1u<<i;
    if (indices==&memory) dirtyIndices=true;
}

void Renderer::updateBuffer(Storage &memory, UINT offset, UINT bytes, bool discard, const void *data) {
    if (memory.dynamic) {
        if (range.run==Range::Second) {
            // The first run left every version in a buffer of its own.
            if (discard) use(memory,memory.order[memory.turn++]);
            return;
        }
        if (discard && rehearsing()) {
            auto &order=memory.order;
            if (memory.range!=range.serial) {
                memory.range=range.serial;
                memory.before=memory.now;
                memory.turn=0;
                order.clear();
                range.renamed.push_back(&memory);
            }
            auto taken=[&](ID3D11Buffer *b) { return b==memory.before || std::find(order.begin(),order.end(),b)!=order.end(); };
            ID3D11Buffer *next=taken(memory.gpu.Get()) ? nullptr : memory.gpu.Get();
            for (auto &b:memory.spares) if (!next && !taken(b.Get())) next=b.Get();
            if (!next) next=memory.now;     // cannot happen, see Storage::discarding
            order.push_back(next);
            use(memory,next);
        }
        auto buffer=memory.now;
        D3D11_MAPPED_SUBRESOURCE map{};
        HRESULT hr=ctx->Map(buffer,0,discard ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE,0,&map);
        if (FAILED(hr)) { failure("Map buffer",hr); return; }
        memcpy(static_cast<uint8_t *>(map.pData)+offset,data,bytes);
        ctx->Unmap(buffer,0);
    } else {
        D3D11_BOX area{offset,0,0,offset+bytes,1,1};
        ctx->UpdateSubresource(memory.gpu.Get(),0,&area,data,0,0);
    }
}

void Renderer::copy(Target src, const RECT &a, Target dst, const RECT &b, bool whole, bool linear) {
    // Uploads are due in both runs, copies of what was drawn only in the second.
    if (rehearsing() && !src.image->cpu()) return;
    if (timing) timePass("copy to",dst);
    auto &in=*src.image, &out=*dst.image;
    bool sameSize=a.right-a.left==b.right-b.left && a.bottom-a.top==b.bottom-b.top;
    bool sameStorage=in.format.resource==out.format.resource;
    if (in.samples()>1 && out.samples()==1 && sameStorage && whole && sameSize && !out.readable) {
        ctx->ResolveSubresource(out.gpu.Get(),dst.index,in.gpu.Get(),src.index,in.format.linear);
    } else if (sameStorage && sameSize && in.samples()==out.samples()) {
        D3D11_BOX box{UINT(a.left),UINT(a.top),0,UINT(a.right),UINT(a.bottom),1};
        ctx->CopySubresourceRegion(out.gpu.Get(),dst.index,b.left,b.top,0,in.gpu.Get(),src.index,
                                   in.samples()>1 || in.format.depth ? nullptr : &box);
    } else blit(src,&a,out.rtv(dst.index,false),b,linear,true);
    touched(out);
}

HRESULT Renderer::initBlit() {
    static const char vs[]=R"(
        cbuffer Region { float4 uvRect; };
        struct BlitVertex { float4 pos:SV_Position; float2 uv:TEXCOORD0; };
        BlitVertex main(uint index:SV_VertexID) {
            float2 corner=float2((index<<1)&2,index&2);
            BlitVertex o;
            o.pos=float4(corner*float2(2,-2)+float2(-1,1),0,1);
            o.uv=uvRect.xy+corner*uvRect.zw;
            return o;
        })";
    static const char ps[]=R"(
        Texture2D image:register(t0);
        SamplerState state:register(s0);
        float4 main(float4 pos:SV_Position,float2 uv:TEXCOORD0):SV_Target { return image.SampleLevel(state,uv,0); })";
    ComPtr<ID3DBlob> code;
    DX_TRY(compile(vs,"vs_5_0",&code));
    DX_TRY(gpu->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&copyVS));
    DX_TRY(compile(ps,"ps_5_0",&code));
    DX_TRY(gpu->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&copyPS));
    D3D11_BUFFER_DESC d{16,D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER};
    DX_TRY(gpu->CreateBuffer(&d,nullptr,&copyParams));
    D3D11_SAMPLER_DESC sampler{};
    sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.ComparisonFunc=D3D11_COMPARISON_NEVER;
    sampler.MaxAnisotropy=1;
    for (int i=0;i<2;++i) {
        sampler.Filter=i ? D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT : D3D11_FILTER_MIN_MAG_MIP_POINT;
        DX_TRY(gpu->CreateSamplerState(&sampler,&copySampler[i]));
    }
    D3D11_DEPTH_STENCIL_DESC depth{};
    depth.DepthFunc=D3D11_COMPARISON_ALWAYS;
    DX_TRY(gpu->CreateDepthStencilState(&depth,&copyDepth));
    D3D11_RASTERIZER_DESC rs{};
    rs.FillMode=D3D11_FILL_SOLID;
    rs.CullMode=D3D11_CULL_NONE;
    rs.DepthClipEnable=TRUE;
    DX_TRY(gpu->CreateRasterizerState(&rs,&copyRaster));
    return S_OK;
}

HRESULT Renderer::blit(Target src,const RECT *from,ID3D11RenderTargetView *dest,const RECT &to,bool linear,bool stretch) {
    if (!dest) return D3DERR_INVALIDCALL;
    if (!copyRaster) DX_TRY(initBlit());
    const auto desc=src.desc();
    std::shared_ptr<Image> resolved;
    if (src.image->samples()>1) {
        resolved=std::make_shared<Image>(src.image->owner,desc.Width,desc.Height,0,1,1,desc.Format,
                                         D3DUSAGE_RENDERTARGET,D3DPOOL_DEFAULT);
        DX_TRY(resolved->init());
        ctx->ResolveSubresource(resolved->gpu.Get(),0,src.image->gpu.Get(),src.index,src.image->format.linear);
        src={resolved.get(),0};
    }
    RECT area=from ? *from : src.bounds();
    float shape[4]={float(area.left)/desc.Width,float(area.top)/desc.Height,
        float(area.right-area.left)/desc.Width,float(area.bottom-area.top)/desc.Height};
    D3D11_VIEWPORT vp{float(to.left),float(to.top),float(to.right-to.left),float(to.bottom-to.top),0,1};
    // A magnifying, filtered D3D9 StretchRect steps between the first and
    // last texels. The default raster interpolation instead spans both
    // outer edges. The difference is visible on screen-space refraction.
    if (stretch && linear) {
        auto scale=[](float &origin,float &extent,float srcSize,float dstSize,float size) {
            if (srcSize<dstSize && srcSize>1) {
                extent=(srcSize-1)/(dstSize-1)*dstSize/size;
                origin-=0.5f/(256.f*size); // Truncated eight-bit subtexel weights.
            }
        };
        scale(shape[0],shape[2],float(area.right-area.left),vp.Width,float(desc.Width));
        scale(shape[1],shape[3],float(area.bottom-area.top),vp.Height,float(desc.Height));
    }
    unbindReads();
    ctx->OMSetRenderTargets(1,&dest,nullptr);
    ctx->OMSetDepthStencilState(copyDepth.Get(),0);
    ctx->OMSetBlendState(nullptr,nullptr,~0u);
    ctx->RSSetState(copyRaster.Get());
    ctx->RSSetViewports(1,&vp);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->IASetInputLayout(nullptr);
    ctx->VSSetShader(copyVS.Get(),nullptr,0);
    ctx->PSSetShader(copyPS.Get(),nullptr,0);
    ctx->UpdateSubresource(copyParams.Get(),0,nullptr,shape,0,0);
    ctx->VSSetConstantBuffers(0,1,copyParams.GetAddressOf());
    ID3D11ShaderResourceView *view=src.image->srv(ctx.Get(),false);
    ctx->PSSetShaderResources(0,1,&view);
    ctx->PSSetSamplers(0,1,copySampler[linear].GetAddressOf());
    ctx->Draw(3,0);
    view=nullptr;
    ctx->PSSetShaderResources(0,1,&view);
    ctx->OMSetRenderTargets(0,nullptr,nullptr);
    invalidate();
    return S_OK;
}
} // namespace dx11
