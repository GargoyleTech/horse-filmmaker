#include "renderer.h"
#include <cmath>

namespace dx11 {
void Renderer::setRenderState(UINT state, DWORD v) {
    if (rs[state]==v) return;
    rs[state]=v;
    switch (state) {
    case D3DRS_SRGBWRITEENABLE: dirtyTargets=true; break;
    case D3DRS_ALPHATESTENABLE: case D3DRS_ALPHAREF: case D3DRS_ALPHAFUNC:
    case D3DRS_FOGENABLE: case D3DRS_FOGCOLOR: case D3DRS_CLIPPLANEENABLE:
        dirtyFixed=true;
        if (state!=D3DRS_ALPHAREF && state!=D3DRS_FOGCOLOR) updateOptions();
        break;
    case D3DRS_FILLMODE: case D3DRS_CULLMODE: case D3DRS_SCISSORTESTENABLE: case D3DRS_MULTISAMPLEANTIALIAS:
    case D3DRS_ANTIALIASEDLINEENABLE: case D3DRS_SLOPESCALEDEPTHBIAS: case D3DRS_DEPTHBIAS:
        dirtyStates|=Raster; break;
    case D3DRS_ZENABLE: case D3DRS_ZWRITEENABLE: case D3DRS_ZFUNC: case D3DRS_STENCILENABLE:
    case D3DRS_STENCILMASK: case D3DRS_STENCILWRITEMASK: case D3DRS_STENCILREF:
    case D3DRS_STENCILFAIL: case D3DRS_STENCILZFAIL: case D3DRS_STENCILPASS: case D3DRS_STENCILFUNC:
    case D3DRS_TWOSIDEDSTENCILMODE: case D3DRS_CCW_STENCILFAIL: case D3DRS_CCW_STENCILZFAIL:
    case D3DRS_CCW_STENCILPASS: case D3DRS_CCW_STENCILFUNC:
        dirtyStates|=Depth; break;
    case D3DRS_ADAPTIVETESS_Y: case D3DRS_POINTSIZE: case D3DRS_SEPARATEALPHABLENDENABLE:
    case D3DRS_ALPHABLENDENABLE: case D3DRS_SRCBLEND: case D3DRS_DESTBLEND: case D3DRS_BLENDOP:
    case D3DRS_SRCBLENDALPHA: case D3DRS_DESTBLENDALPHA: case D3DRS_BLENDOPALPHA:
    case D3DRS_COLORWRITEENABLE: case D3DRS_COLORWRITEENABLE1: case D3DRS_COLORWRITEENABLE2:
    case D3DRS_COLORWRITEENABLE3: case D3DRS_BLENDFACTOR: case D3DRS_MULTISAMPLEMASK:
        dirtyStates|=Blend; break;
    }
}
void Renderer::updateOptions() {
    const DWORD test=rs[D3DRS_ALPHATESTENABLE] ? rs[D3DRS_ALPHAFUNC] : 0;
    const UINT options=(test && test!=D3DCMP_ALWAYS ? AlphaTest : 0) | (rs[D3DRS_FOGENABLE] ? Fog : 0) |
                       (rs[D3DRS_CLIPPLANEENABLE] ? ClipPlanes : 0);
    if (options==programOptions) return;
    programOptions=options;
    dirtyProgram=true;
}
void Renderer::setTexture(UINT i, Image *image) {
    textures[i]=image;
    dirtySamples|=1u<<i;
}
void Renderer::setSampler(UINT i, UINT state, DWORD v) {
    sampler[i][state]=v;
    dirtySamples|=1u<<i;
}
void Renderer::setStream(UINT i, Storage *buffer, UINT offset, UINT stride) {
    streams[i]=buffer;
    offsets[i]=buffer ? offset : 0;
    strides[i]=buffer ? stride : 0;
    dirtyStreams|=1u<<i;
}
void Renderer::setIndices(Storage *buffer, bool wide) {
    indices=buffer;
    wideIndices=wide;
    dirtyIndices=true;
}
void Renderer::setConstants(UINT stage, UINT offset, const void *data, UINT bytes) {
    memcpy(reinterpret_cast<uint8_t *>(&constants[stage])+offset,data,bytes);
    dirtyFrom[stage]=std::min(dirtyFrom[stage],offset);
}
void Renderer::setPlane(UINT i, const float *plane) {
    memcpy(fixed.plane[i],plane,sizeof(fixed.plane[i]));
    dirtyFixed=true;
}

HRESULT Renderer::makeSampler(UINT i, bool shadow, ID3D11SamplerState **out) {
    const auto &v=sampler[i];
    D3D11_SAMPLER_DESC d{};
    bool aniso=v[D3DSAMP_MINFILTER]==D3DTEXF_ANISOTROPIC || v[D3DSAMP_MAGFILTER]==D3DTEXF_ANISOTROPIC;
    UINT filter=(v[D3DSAMP_MINFILTER]>=D3DTEXF_LINEAR ? 16 : 0) |
                (v[D3DSAMP_MAGFILTER]>=D3DTEXF_LINEAR ? 4 : 0) |
                (v[D3DSAMP_MIPFILTER]>=D3DTEXF_LINEAR ? 1 : 0);
    d.Filter=D3D11_FILTER((shadow?128:0)|(aniso?D3D11_FILTER_ANISOTROPIC:filter));
    d.AddressU=D3D11_TEXTURE_ADDRESS_MODE(v[D3DSAMP_ADDRESSU]);
    d.AddressV=D3D11_TEXTURE_ADDRESS_MODE(v[D3DSAMP_ADDRESSV]);
    d.AddressW=D3D11_TEXTURE_ADDRESS_MODE(v[D3DSAMP_ADDRESSW]);
    d.MipLODBias=std::clamp(asFloat(v[D3DSAMP_MIPMAPLODBIAS]),-16.f,15.99f);
    d.MaxAnisotropy=std::clamp<UINT>(v[D3DSAMP_MAXANISOTROPY],1,16);
    d.ComparisonFunc=shadow?D3D11_COMPARISON_LESS_EQUAL:D3D11_COMPARISON_NEVER;
    unpack(v[D3DSAMP_BORDERCOLOR],d.BorderColor);
    d.MinLOD=float(v[D3DSAMP_MAXMIPLEVEL]);
    d.MaxLOD=v[D3DSAMP_MIPFILTER]==D3DTEXF_NONE ? d.MinLOD : D3D11_FLOAT32_MAX;
    auto &state=samplers[d];
    if (!state) DX_TRY(gpu->CreateSamplerState(&d,&state));
    *out=state.Get();
    return S_OK;
}

HRESULT Renderer::bindSamples(UINT mask) {
    UINT cubes=(ps ? ps->cubeMask : 0) | (vs->cubeMask<<16);
    UINT volumes=(ps ? ps->volumeMask : 0) | (vs->volumeMask<<16);
    dirtySamples|=(cubeMask^cubes)|(volumeMask^volumes);
    cubeMask=cubes;
    volumeMask=volumes;
    const UINT changes=(dirtySamples | (mask^lastMask)) & (mask|lastMask);
    if (!changes) return S_OK;
    for (UINT left=changes; left; left&=left-1) {
        unsigned long i;
        _BitScanForward(&i,left);
        UINT bit=1u<<i;
        auto img=(mask & bit) ? textures[i] : nullptr;
        // Some combos leave the previous material's cubemap or volume bound
        // to an unused sampler. Only bind a view matching this declaration.
        if (img && ((img->layers==6)!=bool(cubes&bit) || bool(img->depth)!=bool(volumes&bit))) img=nullptr;
        bool shadow=img && img->shadow() && i<16;
        if (shadow!=bool(comparisons&bit)) {
            comparisons^=bit;
            dirtyProgram=true;
        }
        // D3D11 forbids sampling a writable output. A stale binding for a
        // shader branch that isn't taken must not unbind the render target.
        if (img) {
            if (img==ds.image) img=nullptr;
            for (const auto &target:rt) if (target.image==img) img=nullptr;
        }
        ID3D11ShaderResourceView *view=img ? img->srv(ctx.Get(),sampler[i][D3DSAMP_SRGBTEXTURE]!=0) : nullptr;
        ID3D11SamplerState *samp=nullptr;
        if (mask&bit) DX_TRY(makeSampler(i,shadow,&samp));
        if (view!=boundViews[i]) {
            if (i<16) ctx->PSSetShaderResources(i,1,&view);
            else ctx->VSSetShaderResources(i-16,1,&view);
            boundViews[i]=view;
        }
        boundImages[i]=view ? img : nullptr;
        if (samp && samp!=boundSamplers[i]) {
            if (i<16) ctx->PSSetSamplers(i,1,&samp);
            else ctx->VSSetSamplers(i-16,1,&samp);
            boundSamplers[i]=samp;
        }
    }
    dirtySamples&=~changes;
    lastMask=mask;
    return S_OK;
}

static D3D11_BLEND alphaFactor(DWORD color) {
    switch (color) {
    case D3DBLEND_SRCCOLOR: return D3D11_BLEND_SRC_ALPHA;
    case D3DBLEND_INVSRCCOLOR: return D3D11_BLEND_INV_SRC_ALPHA;
    case D3DBLEND_DESTCOLOR: return D3D11_BLEND_DEST_ALPHA;
    case D3DBLEND_INVDESTCOLOR: return D3D11_BLEND_INV_DEST_ALPHA;
    default: return D3D11_BLEND(color);
    }
}

HRESULT Renderer::bindStates() {
    if (dirtyStates&Viewport) {
        // D3D9 rasterizes at integer pixel centers. Shift the viewport so the
        // vertex transform and clip distances keep the original precision.
        auto &v=viewport;
        D3D11_VIEWPORT vp{v.X+.5f,v.Y+.5f,float(v.Width),float(v.Height),v.MinZ,v.MaxZ};
        ctx->RSSetViewports(1,&vp);
        ctx->RSSetScissorRects(1,&scissor);
    }
    if (dirtyStates&Raster) {
        D3D11_RASTERIZER_DESC raster{};
        raster.FillMode=rs[D3DRS_FILLMODE]==D3DFILL_WIREFRAME?D3D11_FILL_WIREFRAME:D3D11_FILL_SOLID;
        raster.CullMode=D3D11_CULL_MODE(rs[D3DRS_CULLMODE]);
        raster.DepthClipEnable=TRUE;
        raster.ScissorEnable=rs[D3DRS_SCISSORTESTENABLE]!=0;
        raster.MultisampleEnable=rs[D3DRS_MULTISAMPLEANTIALIAS]!=0;
        raster.AntialiasedLineEnable=rs[D3DRS_ANTIALIASEDLINEENABLE]!=0;
        raster.SlopeScaledDepthBias=asFloat(rs[D3DRS_SLOPESCALEDEPTHBIAS]);
        float scale=(ds && ds.image->format.depth==DXGI_FORMAT_D16_UNORM) ? 65535.f : 16777215.f;
        raster.DepthBias=int(std::round(asFloat(rs[D3DRS_DEPTHBIAS])*scale));
        auto &rast=rasterizers[raster];
        if (!rast) DX_TRY(gpu->CreateRasterizerState(&raster,&rast));
        if (rast.Get()!=boundRaster) ctx->RSSetState(rast.Get());
        boundRaster=rast.Get();
    }
    if (dirtyStates&Depth) {
        D3D11_DEPTH_STENCIL_DESC depth{};
        depth.DepthEnable=rs[D3DRS_ZENABLE]!=0;
        depth.DepthWriteMask=rs[D3DRS_ZWRITEENABLE] ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
        depth.DepthFunc=D3D11_COMPARISON_FUNC(rs[D3DRS_ZFUNC]);
        // The final depth is already there, so a surface has to match its own.
        if (range.run==Range::Second && depth.DepthFunc==D3D11_COMPARISON_LESS) depth.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        depth.StencilEnable=rs[D3DRS_STENCILENABLE]!=0;
        depth.StencilReadMask=BYTE(rs[D3DRS_STENCILMASK]);
        depth.StencilWriteMask=BYTE(rs[D3DRS_STENCILWRITEMASK]);
        depth.FrontFace={D3D11_STENCIL_OP(rs[D3DRS_STENCILFAIL]),D3D11_STENCIL_OP(rs[D3DRS_STENCILZFAIL]),
                         D3D11_STENCIL_OP(rs[D3DRS_STENCILPASS]),D3D11_COMPARISON_FUNC(rs[D3DRS_STENCILFUNC])};
        depth.BackFace=depth.FrontFace;
        if (rs[D3DRS_TWOSIDEDSTENCILMODE])
            depth.BackFace={D3D11_STENCIL_OP(rs[D3DRS_CCW_STENCILFAIL]),D3D11_STENCIL_OP(rs[D3DRS_CCW_STENCILZFAIL]),
                            D3D11_STENCIL_OP(rs[D3DRS_CCW_STENCILPASS]),D3D11_COMPARISON_FUNC(rs[D3DRS_CCW_STENCILFUNC])};
        auto &stencil=depthStates[depth];
        if (!stencil) DX_TRY(gpu->CreateDepthStencilState(&depth,&stencil));
        ctx->OMSetDepthStencilState(stencil.Get(),rs[D3DRS_STENCILREF]);
    }
    if (dirtyStates&Blend) {
        D3D11_BLEND_DESC blend{};
        blend.AlphaToCoverageEnable=rs[D3DRS_ADAPTIVETESS_Y]==MAKEFOURCC('A','T','O','C') ||
                                    rs[D3DRS_POINTSIZE]==MAKEFOURCC('A','2','M','1');
        bool alpha=rs[D3DRS_SEPARATEALPHABLENDENABLE]!=0;
        auto &t=blend.RenderTarget[0];
        t.BlendEnable=rs[D3DRS_ALPHABLENDENABLE]!=0;
        t.SrcBlend=D3D11_BLEND(rs[D3DRS_SRCBLEND]);
        t.DestBlend=D3D11_BLEND(rs[D3DRS_DESTBLEND]);
        t.BlendOp=D3D11_BLEND_OP(rs[D3DRS_BLENDOP]);
        t.SrcBlendAlpha=alphaFactor(rs[alpha?D3DRS_SRCBLENDALPHA:D3DRS_SRCBLEND]);
        t.DestBlendAlpha=alphaFactor(rs[alpha?D3DRS_DESTBLENDALPHA:D3DRS_DESTBLEND]);
        t.BlendOpAlpha=D3D11_BLEND_OP(rs[alpha?D3DRS_BLENDOPALPHA:D3DRS_BLENDOP]);
        t.RenderTargetWriteMask=BYTE(rs[D3DRS_COLORWRITEENABLE]);
        for (int i=1;i<4;++i) {
            auto &m=blend.RenderTarget[i];
            m=t;
            m.RenderTargetWriteMask=BYTE(rs[D3DRS_COLORWRITEENABLE1+i-1]);
            if (m.RenderTargetWriteMask!=t.RenderTargetWriteMask) blend.IndependentBlendEnable=TRUE;
        }
        if (drawWork==DepthTest || drawWork==DepthOnly) for (auto &m:blend.RenderTarget) m.RenderTargetWriteMask=0;
        auto &state=blends[blend];
        if (!state) DX_TRY(gpu->CreateBlendState(&blend,&state));
        float factor[4];
        unpack(rs[D3DRS_BLENDFACTOR],factor);
        ctx->OMSetBlendState(state.Get(),factor,rs[D3DRS_MULTISAMPLEMASK]);
    }
    dirtyStates=0;
    return S_OK;
}

// t16..18 are independent of the legacy sampler table (its entries 16..19
// are vertex textures). Only the comparison sampler needs a free slot.
void Renderer::unbindCsm() {
    if (!boundCsm) return;
    ID3D11ShaderResourceView *empty[3]{};
    ctx->PSSetShaderResources(16,3,empty);
    ID3D11SamplerState *none=nullptr;
    ctx->PSSetSamplers(boundCsmSlot,1,&none);
    boundSamplers[boundCsmSlot]=nullptr;
    dirtySamples|=1u<<boundCsmSlot;
    boundCsm=false;
    dirtyProgram=true;
}

HRESULT Renderer::bindCsm(UINT mask) {
    if (!csm.depth[0] || drawWork!=Shade || !ps || (csm.option==CsmLightmap && !(mask&2)) || mask==0xffff) {
        unbindCsm();
        return S_OK;
    }
    const UINT slot=csmSamplerSlot(mask);
    if (boundCsm && boundCsmSlot==slot) return S_OK;
    unbindCsm();
    boundCsmSlot=slot;
    ID3D11ShaderResourceView *views[3]{};
    for (unsigned i=0;i<3;++i) {
        auto image=csm.depth[i].get();
        if (image==ds.image) return S_OK;
        for (auto &target:rt) if (image==target.image) return S_OK;
        views[i]=image->srv(ctx.Get(),false);
        if (!views[i]) return S_OK;
    }
    if (!csmSampler) {
        D3D11_SAMPLER_DESC d{};
        d.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
        d.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
        d.AddressU=d.AddressV=d.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        d.MaxAnisotropy=1;
        DX_TRY(gpu->CreateSamplerState(&d,&csmSampler));
    }
    const auto &data=csm.constants;
    if (!csmBuffer) {
        D3D11_BUFFER_DESC d{sizeof(data),D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER};
        D3D11_SUBRESOURCE_DATA init{&data};
        DX_TRY(gpu->CreateBuffer(&d,&init,&csmBuffer));
        uploadedCsm=data;
        log("CSM: binding three %ux%u depth maps to sunlit draws.",csm.depth[0]->desc.Width,csm.depth[0]->desc.Height);
    } else if (memcmp(&data,&uploadedCsm,sizeof(data))) {
        ctx->UpdateSubresource(csmBuffer.Get(),0,nullptr,&data,0,0);
        uploadedCsm=data;
    }
    ctx->PSSetConstantBuffers(2,1,csmBuffer.GetAddressOf());
    if (csm.option==CsmVertex) ctx->VSSetConstantBuffers(2,1,csmBuffer.GetAddressOf());
    ctx->PSSetShaderResources(16,3,views);
    ctx->PSSetSamplers(slot,1,csmSampler.GetAddressOf());
    boundSamplers[slot]=csmSampler.Get();
    boundCsm=true;
    dirtyProgram=true;
    return S_OK;
}

HRESULT Renderer::bindProgram() {
    const UINT csmOption=boundCsm ? csm.option : 0;
    auto vertex=vs->select(owner(),decl,0,(programOptions & ClipPlanes)|csmOption);
    const bool shade=ps && drawWork!=DepthOnly && drawWork<Normal;
    const UINT options=csmOption | (programOptions & (AlphaTest|Fog)) | (drawWork==NormalTest ? NormalOutput : 0);
    auto pixel=shade ? ps->select(owner(),nullptr,comparisons,options) : nullptr;
    if (!vertex || (shade && !pixel)) return E_FAIL;
    auto layout=vs->layout(owner(),*vertex,*decl,instanceStreams);
    if (!layout) return E_FAIL;
    if (layout!=boundLayout) ctx->IASetInputLayout(boundLayout=layout);
    if (vertex->vs.Get()!=boundVS) ctx->VSSetShader(boundVS=vertex->vs.Get(),nullptr,0);
    auto shader=pixel ? pixel->ps.Get() : drawWork>=Normal ? film.normal[drawWork-Normal].Get() : nullptr;
    if (shader!=boundPS || !shader) ctx->PSSetShader(boundPS=shader,nullptr,0);
    // Each program declares how much of the register file it can read.
    usedConstants[0]=vs->constantBytes;
    // The cascade variant also reads the three model rows at c58..60.
    if (csmOption==CsmLightmap) usedConstants[0]=std::max(usedConstants[0],UINT(offsetof(Registers,c)+61*16));
    usedConstants[1]=shade ? ps->constantBytes : 0;
    dirtyProgram=false;
    return S_OK;
}

// Bank 0 and 1 hold the vertex and pixel registers, 2 the fixed state.
HRESULT Renderer::uploadConstants(UINT bank, const void *data, UINT bytes) {
    D3D11_MAPPED_SUBRESOURCE map{};
    if (!constantOffsets) {
        auto b=constantBuffers[bank].Get();
        DX_TRY(ctx->Map(b,0,D3D11_MAP_WRITE_DISCARD,0,&map));
        memcpy(map.pData,data,bytes);
        ctx->Unmap(b,0);
        if (bank!=1) ctx->VSSetConstantBuffers(bank==2,1,&b);
        if (bank!=0) ctx->PSSetConstantBuffers(bank==2,1,&b);
        return S_OK;
    }
    const UINT size=(bytes+255)&~255u;
    const bool wrap=constantCursor==ConstantRing;
    if (wrap) constantCursor=0;
    auto b=constantRing.Get();
    DX_TRY(ctx->Map(b,0,wrap ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE,0,&map));
    memcpy(static_cast<uint8_t *>(map.pData)+constantCursor,data,bytes);
    ctx->Unmap(b,0);
    const UINT first=constantCursor/16, count=size/16;
    if (bank!=1) ctx1->VSSetConstantBuffers1(bank==2,1,&b,&first,&count);
    if (bank!=0) ctx1->PSSetConstantBuffers1(bank==2,1,&b,&first,&count);
    constantCursor+=size;
    return S_OK;
}

HRESULT Renderer::bindConstants() {
    // Starting the ring over replaces its memory, including the ranges that
    // the other banks still point to. Upload all of them again.
    if (constantOffsets && constantCursor+2*sizeof(Registers)+sizeof(FixedConstants)+3*256>ConstantRing) {
        constantCursor=ConstantRing;
        dirtyFixed=true;
        uploaded[0]=uploaded[1]=0;
    }
    if (dirtyFixed) {
        fixed.alphaFunc=rs[D3DRS_ALPHATESTENABLE] ? rs[D3DRS_ALPHAFUNC] : 0;
        fixed.alphaRef=(rs[D3DRS_ALPHAREF]&255)/255.f;
        fixed.clipMask=rs[D3DRS_CLIPPLANEENABLE];
        fixed.fogEnabled=rs[D3DRS_FOGENABLE];
        unpack(rs[D3DRS_FOGCOLOR],fixed.fogColor);
        DX_TRY(uploadConstants(2,&fixed,sizeof(fixed)));
        dirtyFixed=false;
    }
    for (UINT i=0;i<2;++i) {
        const UINT need=usedConstants[i];
        if (need<=uploaded[i] && dirtyFrom[i]>=need) continue;
        if (!need) continue;
        DX_TRY(uploadConstants(i,&constants[i],need));
        uploaded[i]=need;
        dirtyFrom[i]=sizeof(Registers);
    }
    return S_OK;
}

HRESULT Renderer::apply() {
    if (!decl || !vs) return D3DERR_INVALIDCALL;
    if (dirtyTargets) bindTargets();
    const Work work=rehearsing() ? rehearsalWork() : Shade;
    if (work!=drawWork) {
        drawWork=work;
        dirtyProgram=true;
        dirtyStates|=Blend;
    }
    if (dirtyStates) DX_TRY(bindStates());
    UINT samplers=ps && work!=DepthOnly ? ps->samplerMask : 0;
    if (work>=Normal) samplers&=work==WrinkledNormal ? BumpSampler|WrinkleSamplers : work==BumpedNormal ? BumpSampler : 0;
    DX_TRY(bindCsm(samplers));
    DX_TRY(bindSamples(samplers|(vs->samplerMask<<16)));
    if (dirtyProgram) DX_TRY(bindProgram());
    if (dirtyStreams) {
        unsigned long first,last;
        _BitScanForward(&first,dirtyStreams);
        _BitScanReverse(&last,dirtyStreams);
        ID3D11Buffer *buffers[16];
        for (UINT i=first;i<=last;++i) buffers[i]=streams[i] ? streams[i]->now : nullptr;
        ctx->IASetVertexBuffers(first,last-first+1,buffers+first,strides+first,offsets+first);
        dirtyStreams=0;
    }
    if (dirtyIndices) {
        ctx->IASetIndexBuffer(indices ? indices->now : nullptr,wideIndices?DXGI_FORMAT_R32_UINT:DXGI_FORMAT_R16_UINT,0);
        dirtyIndices=false;
    }
    return bindConstants();
}

void Renderer::draw(D3DPRIMITIVETYPE type, UINT n, INT base, UINT first, bool indexed) {
    if (rehearsing() && !rehearsed()) return;
    HRESULT hr=apply();
    if (drawWork>=NormalTest) ++range.receivers;
    if (FAILED(hr)) {
        if (missed++<10) log("Rejected draw: type=%d vertices=%u decl=%p vs=%p ps=%p hr=%08x",type,n,decl,vs,ps,hr);
        return;
    }
    if (timing) timePass(rehearsing() ? "depth" : nullptr,rt[0]);
    auto topology=D3D11_PRIMITIVE_TOPOLOGY(type);
    if (topology!=boundTopology) ctx->IASetPrimitiveTopology(boundTopology=topology);
    if (indexed && (indexFrequency&D3DSTREAMSOURCE_INDEXEDDATA))
        ctx->DrawIndexedInstanced(n,indexFrequency & ~D3DSTREAMSOURCE_INDEXEDDATA,first,base,0);
    else if (indexed) ctx->DrawIndexed(n,first,base);
    else ctx->Draw(n,first);
    if (++draws==1) log("First D3D11 draw submitted.");
    if (messages && draws<1000) debugMessages();
}

void Renderer::drawImmediate(D3DPRIMITIVETYPE type, UINT count, const uint8_t *vertices, UINT vertexBytes, UINT stride,
                             const uint8_t *indexData, UINT indexBytes, bool wide) {
    // D3D9 leaves stream zero and the index buffer unset after these calls.
    struct Unset {
        Renderer &r; bool indexed;
        ~Unset() { r.setStream(0,nullptr,0,0); if (indexed) r.setIndices(nullptr,false); }
    } unset{*this,indexBytes!=0};
    if (rehearsing() && !rehearsed()) return;
    HRESULT hr=apply();
    if (FAILED(hr)) { ++missed; return; }
    if (timing) timePass(rehearsing() ? "depth" : nullptr,rt[0]);
    const UINT align=16, size=((vertexBytes+align-1)&~(align-1))+((indexBytes+align-1)&~(align-1));
    ID3D11Buffer *buffer=immediateRing.Get();
    ComPtr<ID3D11Buffer> large;
    UINT at=0;
    D3D11_MAP mode=D3D11_MAP_WRITE_DISCARD;
    if (size>VertexRing) {
        D3D11_BUFFER_DESC d{size,D3D11_USAGE_DYNAMIC,D3D11_BIND_VERTEX_BUFFER|D3D11_BIND_INDEX_BUFFER,D3D11_CPU_ACCESS_WRITE};
        if (FAILED(gpu->CreateBuffer(&d,nullptr,&large))) return;
        buffer=large.Get();
    } else {
        if (immediateCursor+size<=VertexRing) mode=D3D11_MAP_WRITE_NO_OVERWRITE;
        else immediateCursor=0;
        at=immediateCursor;
        immediateCursor+=size;
    }
    D3D11_MAPPED_SUBRESOURCE map{};
    if (FAILED(ctx->Map(buffer,0,mode,0,&map))) return;
    const UINT indexAt=at+((vertexBytes+align-1)&~(align-1));
    memcpy(static_cast<uint8_t *>(map.pData)+at,vertices,vertexBytes);
    if (indexBytes) memcpy(static_cast<uint8_t *>(map.pData)+indexAt,indexData,indexBytes);
    ctx->Unmap(buffer,0);
    ctx->IASetVertexBuffers(0,1,&buffer,&stride,&at);
    if (indexBytes) ctx->IASetIndexBuffer(buffer,wide?DXGI_FORMAT_R32_UINT:DXGI_FORMAT_R16_UINT,indexAt);
    auto topology=D3D11_PRIMITIVE_TOPOLOGY(type);
    if (topology!=boundTopology) ctx->IASetPrimitiveTopology(boundTopology=topology);
    if (indexBytes) ctx->DrawIndexed(count,0,0);
    else ctx->Draw(count,0);
    ++draws;
}
} // namespace dx11
