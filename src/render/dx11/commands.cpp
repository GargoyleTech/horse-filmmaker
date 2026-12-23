#include "device.h"

// The recording half of the interface. A call that changes nothing is dropped
// here. The command that replaces a binding is always recorded before the old
// object is released, so the renderer never holds a pointer to a deleted one.
namespace dx11 {
static RECT bounds(const Surface &s) { return {0,0,LONG(s.desc.Width),LONG(s.desc.Height)}; }
static Target target(IDirect3DSurface9 *surface) {
    auto s=static_cast<Surface *>(surface);
    return s ? Target{s->image.get(),s->index} : Target{};
}

HRESULT Device::BeginScene() {
    retireLate();
    return S_OK;
}
HRESULT Device::EndScene() {
    if (render.messages) push([](Renderer &r) { r.debugMessages(); });
    stream.flush();
    return S_OK;
}

HRESULT Device::SetRenderTarget(DWORD i, IDirect3DSurface9 *surface) {
    if (i>=4 || (!i && !surface)) return D3DERR_INVALIDCALL;
    if (!i && GetCurrentThreadId()!=producer) retireLate();
    if (i && rt[i].Get()==surface) return S_OK;
    push([i,t=target(surface)](Renderer &r) { r.setTarget(i,t); });
    rt[i]=static_cast<Surface *>(surface);
    if (!i) {
        auto &desc=rt[0]->desc;
        s.viewport={0,0,desc.Width,desc.Height,0,1};
        s.scissor=bounds(*rt[0].Get());
    }
    return S_OK;
}
HRESULT Device::GetRenderTarget(DWORD i, IDirect3DSurface9 **out) {
    if (i>=4 || !out) return D3DERR_INVALIDCALL;
    *out=nullptr;
    return rt[i] ? rt[i].CopyTo(out) : D3DERR_NOTFOUND;
}
HRESULT Device::SetDepthStencilSurface(IDirect3DSurface9 *surface) {
    if (ds.Get()==surface) return S_OK;
    push([t=target(surface)](Renderer &r) { r.setDepth(t); });
    ds=static_cast<Surface *>(surface);
    return S_OK;
}
HRESULT Device::SetViewport(const D3DVIEWPORT9 *vp) {
    if (!vp || !vp->Width || !vp->Height) return D3DERR_INVALIDCALL;
    if (!memcmp(&s.viewport,vp,sizeof(*vp))) return S_OK;
    s.viewport=*vp;
    push([v=*vp](Renderer &r) { r.setViewport(v); });
    return S_OK;
}
HRESULT Device::SetScissorRect(const RECT *rect) {
    if (EqualRect(&s.scissor,rect)) return S_OK;
    s.scissor=*rect;
    push([v=*rect](Renderer &r) { r.setScissor(v); });
    return S_OK;
}
HRESULT Device::SetClipPlane(DWORD i, const float *p) {
    if (i>=6) return D3DERR_INVALIDCALL;
    if (!memcmp(s.planes[i],p,sizeof(s.planes[i]))) return S_OK;
    memcpy(s.planes[i],p,sizeof(s.planes[i]));
    std::array<float,4> v{p[0],p[1],p[2],p[3]};
    push([i,v](Renderer &r) { r.setPlane(i,v.data()); });
    return S_OK;
}
HRESULT Device::GetClipPlane(DWORD i, float *p) {
    if (i>=6) return D3DERR_INVALIDCALL;
    memcpy(p,s.planes[i],sizeof(s.planes[i]));
    return S_OK;
}

HRESULT Device::SetRenderState(D3DRENDERSTATETYPE state, DWORD v) {
    if (UINT(state)>=std::size(s.rs)) return D3DERR_INVALIDCALL;
    if (s.rs[state]==v) return S_OK;
    s.rs[state]=v;
    push([state=UINT(state),v](Renderer &r) { r.setRenderState(state,v); });
    return S_OK;
}
HRESULT Device::GetRenderState(D3DRENDERSTATETYPE state, DWORD *out) {
    if (UINT(state)>=std::size(s.rs)) return D3DERR_INVALIDCALL;
    *out=s.rs[state];
    return S_OK;
}

static DWORD slot(DWORD sampler) {
    return sampler>=D3DVERTEXTEXTURESAMPLER0 ? sampler-D3DVERTEXTEXTURESAMPLER0+16 : sampler;
}
HRESULT Device::SetTexture(DWORD sampler, IDirect3DBaseTexture9 *tex) {
    auto i=slot(sampler);
    if (i>=20) return D3DERR_INVALIDCALL;
    if (s.textures[i].Get()==tex) return S_OK;
    push([i,image=imageOf(tex)](Renderer &r) { r.setTexture(i,image); });
    s.textures[i]=tex;
    return S_OK;
}
HRESULT Device::GetTexture(DWORD sampler, IDirect3DBaseTexture9 **out) {
    auto i=slot(sampler);
    return i<20 ? s.textures[i].CopyTo(out) : D3DERR_INVALIDCALL;
}
HRESULT Device::SetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE state, DWORD v) {
    auto i=slot(sampler);
    if (i>=20 || UINT(state)>=16) return D3DERR_INVALIDCALL;
    if (s.sampler[i][state]==v) return S_OK;
    s.sampler[i][state]=v;
    push([i,state=UINT(state),v](Renderer &r) { r.setSampler(i,state,v); });
    return S_OK;
}
HRESULT Device::GetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE state, DWORD *out) {
    auto i=slot(sampler);
    if (i>=20 || UINT(state)>=16) return D3DERR_INVALIDCALL;
    *out=s.sampler[i][state];
    return S_OK;
}

HRESULT Device::SetVertexDeclaration(IDirect3DVertexDeclaration9 *v) {
    s.fvf=0;
    if (s.decl.Get()==v) return S_OK;
    auto decl=static_cast<Declaration *>(v);
    push([decl](Renderer &r) { r.decl=decl; r.dirtyProgram=true; });
    s.decl=decl;
    return S_OK;
}
HRESULT Device::SetVertexShader(IDirect3DVertexShader9 *v) {
    if (s.vs.Get()==v) return S_OK;
    auto shader=static_cast<VertexShader *>(v);
    push([code=shader ? &shader->bytecode : nullptr](Renderer &r) { r.vs=code; r.dirtyProgram=true; });
    s.vs=shader;
    return S_OK;
}
HRESULT Device::SetPixelShader(IDirect3DPixelShader9 *v) {
    if (s.ps.Get()==v) return S_OK;
    auto shader=static_cast<PixelShader *>(v);
    push([code=shader ? &shader->bytecode : nullptr](Renderer &r) { r.ps=code; r.dirtyProgram=true; });
    s.ps=shader;
    return S_OK;
}
HRESULT Device::setRegisters(UINT stage, void *mirror, const void *data, UINT bytes) {
    if (!bytes || !memcmp(mirror,data,bytes)) return S_OK;
    const UINT offset=UINT(static_cast<uint8_t *>(mirror)-reinterpret_cast<uint8_t *>(&s.constants[stage]));
    memcpy(mirror,data,bytes);
    auto out=stream.record(bytes,[stage,offset,bytes](Renderer &r,uint8_t *p) { r.setConstants(stage,offset,p,bytes); });
    memcpy(out,data,bytes);
    return S_OK;
}

HRESULT Device::SetStreamSource(UINT i,IDirect3DVertexBuffer9 *b,UINT offset,UINT stride) {
    if (i>=16) return D3DERR_INVALIDCALL;
    auto &v=s.streams[i];
    if (v.buffer.Get()==b && v.offset==offset && v.stride==stride) return S_OK;
    auto buffer=static_cast<VertexBuffer *>(b);
    push([i,offset,stride,memory=buffer ? &buffer->storage : nullptr](Renderer &r) { r.setStream(i,memory,offset,stride); });
    v.buffer=buffer;
    v.offset=offset;
    v.stride=stride;
    return S_OK;
}
HRESULT Device::GetStreamSource(UINT i,IDirect3DVertexBuffer9 **b,UINT *offset,UINT *stride) {
    if (i>=16) return D3DERR_INVALIDCALL;
    auto &v=s.streams[i];
    *offset=v.offset;
    *stride=v.stride;
    return v.buffer.CopyTo(b);
}
HRESULT Device::SetIndices(IDirect3DIndexBuffer9 *b) {
    if (s.indices.Get()==b) return S_OK;
    auto buffer=static_cast<IndexBuffer *>(b);
    push([memory=buffer ? &buffer->storage : nullptr,wide=buffer && buffer->desc.Format==D3DFMT_INDEX32](Renderer &r) {
        r.setIndices(memory,wide);
    });
    s.indices=buffer;
    return S_OK;
}

// Source draws subdivision patches by repeating the same indexed strip.
// Its morph and quad streams advance once per patch, independent of stride.
HRESULT Device::SetStreamSourceFreq(UINT stream_,UINT divider) {
    if (stream_>=16 || !divider) return D3DERR_INVALIDCALL;
    auto frequency=s.indexFrequency, instanced=s.instanceStreams;
    if (!stream_) {
        if (divider!=1 && (!(divider&D3DSTREAMSOURCE_INDEXEDDATA) ||
            (divider&D3DSTREAMSOURCE_INSTANCEDATA) || divider==D3DSTREAMSOURCE_INDEXEDDATA))
            return D3DERR_INVALIDCALL;
        frequency=divider;
    } else if (divider==1) instanced&=~(1u<<stream_);
    else if (divider==(D3DSTREAMSOURCE_INSTANCEDATA|1u)) instanced|=1u<<stream_;
    else return D3DERR_INVALIDCALL;
    if (frequency==s.indexFrequency && instanced==s.instanceStreams) return S_OK;
    s.indexFrequency=frequency;
    s.instanceStreams=instanced;
    push([frequency,instanced](Renderer &r) {
        r.indexFrequency=frequency;
        r.instanceStreams=instanced;
        r.dirtyProgram=true;
    });
    return S_OK;
}
HRESULT Device::GetStreamSourceFreq(UINT i,UINT *divider) {
    if (i>=16 || !divider) return D3DERR_INVALIDCALL;
    *divider=i==0 ? s.indexFrequency :
        (s.instanceStreams&(1u<<i)) ? D3DSTREAMSOURCE_INSTANCEDATA|1u : 1u;
    return S_OK;
}

// Replay a state block through the setters, which drop what already matches.
void Device::restore(const State &saved) {
    for (UINT i=0;i<std::size(saved.rs);++i) SetRenderState(D3DRENDERSTATETYPE(i),saved.rs[i]);
    for (UINT i=0;i<20;++i) {
        DWORD id=i<16 ? i : D3DVERTEXTEXTURESAMPLER0+i-16;
        for (UINT j=0;j<16;++j) SetSamplerState(id,D3DSAMPLERSTATETYPE(j),saved.sampler[i][j]);
        SetTexture(id,saved.textures[i].Get());
    }
    SetVertexDeclaration(saved.decl.Get());
    s.fvf=saved.fvf;
    SetVertexShader(saved.vs.Get());
    SetPixelShader(saved.ps.Get());
    SetIndices(saved.indices.Get());
    for (UINT i=0;i<16;++i) {
        SetStreamSource(i,saved.streams[i].buffer.Get(),saved.streams[i].offset,saved.streams[i].stride);
        if (i) SetStreamSourceFreq(i,(saved.instanceStreams>>i)&1 ? D3DSTREAMSOURCE_INSTANCEDATA|1u : 1u);
    }
    SetStreamSourceFreq(0,saved.indexFrequency);
    for (UINT i=0;i<2;++i) setRegisters(i,&s.constants[i],&saved.constants[i],sizeof(Registers));
    for (UINT i=0;i<6;++i) SetClipPlane(i,saved.planes[i]);
    if (saved.viewport.Width) SetViewport(&saved.viewport);
    SetScissorRect(&saved.scissor);
}

static UINT vertexCount(D3DPRIMITIVETYPE type, UINT n) {
    switch (type) {
    case D3DPT_POINTLIST: return n;
    case D3DPT_LINELIST: return n*2;
    case D3DPT_LINESTRIP: return n+1;
    case D3DPT_TRIANGLELIST: return n*3;
    case D3DPT_TRIANGLESTRIP: return n+2;
    default: return 0;
    }
}

HRESULT Device::draw(D3DPRIMITIVETYPE type,UINT count,INT base,UINT first,bool indexed) {
    if (!count) return S_OK;
    const UINT n=vertexCount(type,count);
    if (!n || !s.decl || !s.vs) return D3DERR_INVALIDCALL;
    if (passes.finished) passes.check(s);
    push([=](Renderer &r) { r.draw(type,n,base,first,indexed); });
    stream.nudge();
    return S_OK;
}
HRESULT Device::DrawPrimitiveUP(D3DPRIMITIVETYPE type,UINT n,const void *vertices,UINT stride) {
    return DrawIndexedPrimitiveUP(type,0,vertexCount(type,n),n,nullptr,D3DFMT_UNKNOWN,vertices,stride);
}
HRESULT Device::DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE type,UINT minV,UINT numV,UINT n,const void *indices,
                                      D3DFORMAT format,const void *vertices,UINT stride) {
    const UINT count=vertexCount(type,n);
    if (!count || !s.decl || !s.vs) return D3DERR_INVALIDCALL;
    const bool wide=format==D3DFMT_INDEX32;
    const UINT vertexBytes=(minV+numV)*stride, indexBytes=indices ? (wide?4:2)*count : 0;
    if (vertexBytes+indexBytes>Stream::LargePayload) {
        std::vector<uint8_t> heap(vertexBytes+indexBytes);
        memcpy(heap.data(),vertices,vertexBytes);
        if (indexBytes) memcpy(heap.data()+vertexBytes,indices,indexBytes);
        push([=,heap=std::move(heap)](Renderer &r) {
            r.drawImmediate(type,count,heap.data(),vertexBytes,stride,heap.data()+vertexBytes,indexBytes,wide);
        });
    } else {
        auto out=stream.record(vertexBytes+indexBytes,[=](Renderer &r,uint8_t *p) {
            r.drawImmediate(type,count,p,vertexBytes,stride,p+vertexBytes,indexBytes,wide);
        });
        memcpy(out,vertices,vertexBytes);
        if (indexBytes) memcpy(out+vertexBytes,indices,indexBytes);
    }
    s.streams[0]={};
    if (indexBytes) s.indices.Reset();
    stream.nudge();
    return S_OK;
}

HRESULT Device::ColorFill(IDirect3DSurface9 *surface, const RECT *area, D3DCOLOR color) {
    if (!surface) return D3DERR_INVALIDCALL;
    push([t=target(surface),r=area?*area:RECT{},part=area!=nullptr,color](Renderer &render) {
        render.fill(t,part?&r:nullptr,color);
    });
    return S_OK;
}

HRESULT Device::Clear(DWORD count,const D3DRECT *rects,DWORD flags,D3DCOLOR color,float z,DWORD stencil) {
    if (count && !rects) return D3DERR_INVALIDCALL;
    auto out=stream.record(count*sizeof(D3DRECT),[=](Renderer &r,uint8_t *p) {
        r.clear(reinterpret_cast<D3DRECT *>(p),count,flags,color,z,stencil);
    });
    if (count) memcpy(out,rects,count*sizeof(D3DRECT));
    return S_OK;
}

HRESULT Device::UpdateTexture(IDirect3DBaseTexture9 *source, IDirect3DBaseTexture9 *dest) {
    auto src=imageOf(source), dst=imageOf(dest);
    if (!src || !dst || src==dst || src->format.resource!=dst->format.resource || src->levels!=dst->levels ||
        src->desc.Width!=dst->desc.Width || src->desc.Height!=dst->desc.Height || src->depth!=dst->depth ||
        src->layers!=dst->layers || src->samples()!=dst->samples())
        return D3DERR_INVALIDCALL;
    push([src,dst](Renderer &r) { r.copyAll(*src,*dst); });
    dst->overwritten();
    return S_OK;
}

HRESULT Device::UpdateSurface(IDirect3DSurface9 *src,const RECT *from,IDirect3DSurface9 *dst,const POINT *pt) {
    if (!src || !dst) return D3DERR_INVALIDCALL;
    RECT a=from ? *from : bounds(*static_cast<Surface *>(src));
    LONG x=pt?pt->x:0,y=pt?pt->y:0;
    RECT b{x,y,x+a.right-a.left,y+a.bottom-a.top};
    return StretchRect(src,&a,dst,&b,D3DTEXF_NONE);
}

HRESULT Device::StretchRect(IDirect3DSurface9 *source,const RECT *from,IDirect3DSurface9 *dest,const RECT *to,
                            D3DTEXTUREFILTERTYPE filter) {
    if (!source || !dest) return D3DERR_INVALIDCALL;
    auto &src=*static_cast<Surface *>(source);
    auto &dst=*static_cast<Surface *>(dest);
    auto a=from?*from:bounds(src), b=to?*to:bounds(dst);
    if (a.right<=a.left || a.bottom<=a.top || b.right<=b.left || b.bottom<=b.top) return D3DERR_INVALIDCALL;
    auto &out=*dst.image;
    push([=,in=target(source),result=target(dest),whole=!from && !to](Renderer &r) {
        r.copy(in,a,result,b,whole,filter==D3DTEXF_LINEAR);
    });
    out.overwritten();
    if (out.readable) {
        out.requested=++out.serial;
        push([image=out.shared_from_this(),serial=out.serial](Renderer &r) { r.read(image,serial); });
        stream.flush();
    }
    return S_OK;
}
} // namespace dx11
