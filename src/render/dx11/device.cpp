#include "device.h"
#include "backend.h"
#include <cstdio>
#include <cstdarg>
#include <share.h>
#include <unordered_set>

namespace dx11 {
void log(const char *format, ...) {
    FILE *file = nullptr;
    // Export helpers write to the same file.
    if ((file=_fsopen("sfm-dx11.log","at",_SH_DENYNO))!=nullptr) {
        va_list args;
        va_start(args,format);
        vfprintf(file,format,args);
        va_end(args);
        fputc('\n',file);
        fclose(file);
    }
}
HRESULT failure(const char *operation, HRESULT hr) {
    static int count=0;
    if (++count<=50) log("%s failed (%08x)",operation,hr);
    return hr;
}

// Only one device exists at a time. Objects that outlive it are deleted
// directly, because nothing is left that could use them.
static std::atomic<Device *> live{nullptr};

HRESULT parentDevice(Device *device, IDirect3DDevice9 **out) {
    return retain<IDirect3DDevice9>(device,out);
}

void retire(Device *device, IUnknown *object, void (*destroy)(IUnknown *)) {
    if (live.load(std::memory_order_acquire)!=device) { destroy(object); return; }
    if (GetCurrentThreadId()==device->producer) {
        device->stream.record(0,[=](Renderer &r,uint8_t *) { if (!r.rehearsing()) destroy(object); });
        return;
    }
    std::lock_guard<std::mutex> lock(device->lateMutex);
    device->late.push_back({object,destroy});
    device->anyLate.store(true,std::memory_order_release);
}

void Device::uploaded(size_t bytes) {
    if ((uploads+=bytes)<(32u<<20)) return;
    uploads=0;
    stream.flush();
    if (!stream.reached(uploadMark)) {
        // A range that is held for its second run would never get there.
        stream.breakRange();
        stream.flush();
        stream.waitUntil(uploadMark);
    }
    uploadMark=stream.position();
}

void Device::retireLate() {
    producer=GetCurrentThreadId();
    if (!anyLate.load(std::memory_order_acquire)) return;
    std::vector<Retired> list;
    {
        std::lock_guard<std::mutex> lock(lateMutex);
        list.swap(late);
        anyLate=false;
    }
    for (auto &item:list) push([item](Renderer &r) { if (!r.rehearsing()) item.destroy(item.object); });
}

HRESULT Device::init(IDirect3D9 *api, UINT ordinal, HWND hwnd, DWORD flags, D3DPRESENT_PARAMETERS &pp, bool debug, bool threaded) {
    adapters=api;
    creation={ordinal,D3DDEVTYPE_HAL,hwnd,flags};
    DX_TRY(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
    // D3D9 numbers monitors. DXGI numbers physical adapters, each of which
    // can own several monitors. Match the output instead of copying the index.
    HMONITOR monitor=api->GetAdapterMonitor(ordinal);
    for (UINT i=0; !adapter; ++i) {
        ComPtr<IDXGIAdapter> a;
        if (FAILED(factory->EnumAdapters(i,&a))) break;
        for (UINT j=0; ; ++j) {
            ComPtr<IDXGIOutput> output;
            if (FAILED(a->EnumOutputs(j,&output))) break;
            DXGI_OUTPUT_DESC desc{};
            if (SUCCEEDED(output->GetDesc(&desc)) && desc.Monitor==monitor) { adapter=a; break; }
        }
    }
    if (!adapter) DX_TRY(factory->EnumAdapters(0,&adapter));
    const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0};
    UINT options=D3D11_CREATE_DEVICE_BGRA_SUPPORT | (debug ? D3D11_CREATE_DEVICE_DEBUG : 0);
    // The driver would move the same work to yet another thread.
    if (threaded) options|=D3D11_CREATE_DEVICE_PREVENT_INTERNAL_THREADING_OPTIMIZATIONS;
    auto create=[&] {
        return D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,options,levels,1,D3D11_SDK_VERSION,
                                 &render.gpu,nullptr,&render.ctx);
    };
    HRESULT hr=create();
    if (debug && hr==DXGI_ERROR_SDK_COMPONENT_MISSING) {
        log("Debug layer not installed, continuing without validation.");
        options &= ~D3D11_CREATE_DEVICE_DEBUG;
        hr=create();
    }
    if (FAILED(hr)) return failure("D3D11CreateDevice",hr);
    tracePresents=debug;
    if (debug) render.gpu.As(&render.messages);
    DX_TRY(render.init());
    DXGI_ADAPTER_DESC desc{};
    adapter->GetDesc(&desc);
    if (!stream.init()) return E_OUTOFMEMORY;
    if (threaded) {
        thread=std::thread([this] {
            SetThreadDescription(GetCurrentThread(),L"SFM Direct3D 11");
            render.run(stream);
        });
    } else {
        stream.context=this;
        stream.serial=[](void *p) {
            auto &d=*static_cast<Device *>(p);
            while (d.stream.done()!=d.stream.available()) d.render.work(d.stream,d.stream.available());
            d.render.work(d.stream,d.stream.available());
        };
    }
    producer=GetCurrentThreadId();
    live=this;
    log("Direct3D 11 device: %ls, feature level %04x, debug=%d, render thread=%d, constant offsets=%d",
        desc.Description,render.gpu->GetFeatureLevel(),!!render.messages,threaded,render.constantOffsets);
    return Reset(&pp);
}

Device::~Device() {
    if (render.ctx) {
        retireLate();
        for (auto &t:rt) t.Reset();
        ds.Reset(); back.Reset(); autoDepth.Reset();
        passes.mask.Reset();
        s=State{};
        stream.sync();
        live=nullptr;
        render.stopping=true;
        stream.wake();
        if (thread.joinable()) thread.join();
        render.ctx->ClearState();
        render.ctx->Flush();
        render.debugMessages();
    }
    log("Direct3D 11 shutdown: draws=%llu rejected=%llu",render.draws,render.missed);
    log("Shaders: %u in %.2f s. Visibility queries: %u waits, %.2f s.",
        shaderCost.count,shaderCost.seconds,SfmQueryWaits,SfmQueryWaitSeconds);
}

HRESULT Device::Reset(D3DPRESENT_PARAMETERS *pp) {
    if (!pp) return D3DERR_INVALIDCALL;
    if (!pp->hDeviceWindow) pp->hDeviceWindow=creation.hFocusWindow;
    RECT r{};
    GetClientRect(pp->hDeviceWindow,&r);
    if (!pp->BackBufferWidth) pp->BackBufferWidth=std::max(1L,r.right);
    if (!pp->BackBufferHeight) pp->BackBufferHeight=std::max(1L,r.bottom);
    if (pp->BackBufferFormat==D3DFMT_UNKNOWN) pp->BackBufferFormat=D3DFMT_X8R8G8B8;
    params=*pp;
    retireLate();
    {
        Direct direct(stream,render);
        render.reset();
        swap.Reset();
    }
    for (auto &t:rt) t.Reset();
    ds.Reset(); back.Reset(); autoDepth.Reset();
    passes.mask.Reset();
    s=State{};
    log("Back buffer %ux%u format=%d depth=%d ms=%d",pp->BackBufferWidth,pp->BackBufferHeight,
        pp->BackBufferFormat,pp->AutoDepthStencilFormat,pp->MultiSampleType);
    ComPtr<IDirect3DSurface9> surface;
    DX_TRY(CreateRenderTarget(pp->BackBufferWidth,pp->BackBufferHeight,pp->BackBufferFormat,
                              pp->MultiSampleType,0,FALSE,&surface,nullptr));
    back=static_cast<Surface *>(surface.Get());
    if (pp->EnableAutoDepthStencil) {
        DX_TRY(CreateDepthStencilSurface(pp->BackBufferWidth,pp->BackBufferHeight,pp->AutoDepthStencilFormat,
                                         pp->MultiSampleType,0,FALSE,&surface,nullptr));
        autoDepth=static_cast<Surface *>(surface.Get());
        SetDepthStencilSurface(autoDepth.Get());
    }
    return SetRenderTarget(0,back.Get());
}

HRESULT Device::Present(const RECT *src, const RECT *dst, HWND overrideWindow, const RGNDATA *) {
    HWND hwnd=overrideWindow ? overrideWindow : params.hDeviceWindow;
    RECT rect{};
    retireLate();
    if (!GetClientRect(hwnd,&rect) || !rect.right || !rect.bottom || IsIconic(hwnd)) return S_OK;
    // DXGI may send messages to the window, which belongs to this thread.
    Direct direct(stream,render);
    auto &ctx=render.ctx;
    auto &gpu=render.gpu;
    const UINT width=rect.right, height=rect.bottom;
    if (!swap || window!=hwnd || width!=swapWidth || height!=swapHeight) {
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        render.dirtyTargets=true;
        swap.Reset();
        DXGI_SWAP_CHAIN_DESC d{};
        d.BufferDesc={width,height,{0,1},DXGI_FORMAT_B8G8R8A8_UNORM};
        d.SampleDesc.Count=1;
        d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        d.BufferCount=2;
        d.OutputWindow=hwnd;
        d.Windowed=TRUE;
        d.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
        DX_TRY(factory->CreateSwapChain(gpu.Get(),&d,&swap));
        factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
        window=hwnd; swapWidth=width; swapHeight=height;
    }
    ComPtr<ID3D11Texture2D> target;
    DX_TRY(swap->GetBuffer(0,IID_PPV_ARGS(&target)));
    ComPtr<ID3D11RenderTargetView> view;
    DX_TRY(gpu->CreateRenderTargetView(target.Get(),nullptr,&view));
    DX_TRY(render.blit({back->image.get(),0},src,view.Get(),dst?*dst:rect,true));
    HRESULT hr=swap->Present(params.PresentationInterval==D3DPRESENT_INTERVAL_IMMEDIATE ? 0 : 1,0);
    if (FAILED(hr)) {
        HRESULT removed=gpu->GetDeviceRemovedReason();
        render.removed=FAILED(removed);
        return failure("Present",FAILED(removed) ? removed : hr);
    }
    // Traces also count frames of a window on a desktop that is not on screen (DXGI_STATUS_OCCLUDED).
    if ((tracePresents || (!visiblePresents && hr==S_OK)) && IsWindowVisible(hwnd)) {
        if (++visiblePresents==1) log("First visible DXGI present: %ux%u",width,height);
        // Sample the first few frames, then powers of two. Diagnostics can
        // distinguish a live game window from an earlier editor presentation.
        if (tracePresents && (visiblePresents<=4 || !(visiblePresents & (visiblePresents-1))))
            log("DXGI present %llu hwnd=%p draws=%llu",visiblePresents,hwnd,render.draws);
    }
    return S_OK;
}

UINT Device::GetAvailableTextureMem() {
    DXGI_ADAPTER_DESC d{};
    adapter->GetDesc(&d);
    return UINT(std::min<size_t>(d.DedicatedVideoMemory ? d.DedicatedVideoMemory : d.SharedSystemMemory,0xfff00000));
}

HRESULT Device::createSurface(UINT w, UINT h, D3DFORMAT f, D3DMULTISAMPLE_TYPE ms, DWORD usage,
                              D3DPOOL pool, IDirect3DSurface9 **out, bool readable) {
    *out=nullptr;
    auto image=std::make_shared<Image>(owner(),w,h,0,1,1,f,usage,pool,ms);
    DX_TRY(image->init());
    image->readable=readable;
    *out=new Surface(image);
    return S_OK;
}

template<class TextureType, class Interface>
static HRESULT createTexture(Owner o, UINT w, UINT h, UINT d, UINT levels, UINT layers,
                             DWORD usage, D3DFORMAT format, D3DPOOL pool, Interface **out) {
    *out=nullptr;
    auto image=std::make_shared<Image>(o,w,h,d,levels,layers,format,usage,pool);
    DX_TRY(image->init());
    *out=new TextureType(image);
    return S_OK;
}
HRESULT Device::CreateTexture(UINT w,UINT h,UINT n,DWORD u,D3DFORMAT f,D3DPOOL p,IDirect3DTexture9 **out,HANDLE *) {
    return createTexture<Texture>(owner(),w,h,0,n,1,u,f,p,out);
}
HRESULT Device::CreateVolumeTexture(UINT w,UINT h,UINT d,UINT n,DWORD u,D3DFORMAT f,D3DPOOL p,IDirect3DVolumeTexture9 **out,HANDLE *) {
    return createTexture<Volume>(owner(),w,h,d,n,1,u,f,p,out);
}
HRESULT Device::CreateCubeTexture(UINT w,UINT n,DWORD u,D3DFORMAT f,D3DPOOL p,IDirect3DCubeTexture9 **out,HANDLE *) {
    return createTexture<Cube>(owner(),w,w,0,n,6,u,f,p,out);
}

HRESULT Device::CreateVertexBuffer(UINT bytes,DWORD usage,DWORD fvf,D3DPOOL pool,IDirect3DVertexBuffer9 **out,HANDLE *) {
    *out=nullptr;
    std::unique_ptr<VertexBuffer> b(new VertexBuffer(owner(),{D3DFMT_VERTEXDATA,D3DRTYPE_VERTEXBUFFER,usage,pool,bytes,fvf}));
    DX_TRY(b->init());
    *out=b.release();
    return S_OK;
}
HRESULT Device::CreateIndexBuffer(UINT bytes,DWORD usage,D3DFORMAT format,D3DPOOL pool,IDirect3DIndexBuffer9 **out,HANDLE *) {
    *out=nullptr;
    std::unique_ptr<IndexBuffer> b(new IndexBuffer(owner(),{format,D3DRTYPE_INDEXBUFFER,usage,pool,bytes}));
    DX_TRY(b->init());
    *out=b.release();
    return S_OK;
}

HRESULT Device::CreateVertexShader(const DWORD *code, IDirect3DVertexShader9 **out) {
    auto shader=std::make_unique<VertexShader>(owner(),code);
    if (!shader->bytecode.valid()) return D3DERR_INVALIDCALL;
    *out=shader.release();
    return S_OK;
}
HRESULT Device::CreatePixelShader(const DWORD *code, IDirect3DPixelShader9 **out) {
    auto shader=std::make_unique<PixelShader>(owner(),code);
    if (!shader->bytecode.valid()) return D3DERR_INVALIDCALL;
    *out=shader.release();
    return S_OK;
}

struct Block final : Child<IDirect3DStateBlock9> {
    Device &device;
    State saved;
    explicit Block(Device &d) : Child(d.owner()), device(d), saved(d.s) {}
    void destroy() override { delete this; }
    HRESULT STDMETHODCALLTYPE Capture() override { saved=device.s; return S_OK; }
    HRESULT STDMETHODCALLTYPE Apply() override { device.restore(saved); return S_OK; }
};

HRESULT Device::CreateStateBlock(D3DSTATEBLOCKTYPE type, IDirect3DStateBlock9 **out) {
    if (type!=D3DSBT_ALL) return D3DERR_INVALIDCALL;
    *out=new Block(*this);
    return S_OK;
}

struct Query final : Child<IDirect3DQuery9> {
    std::shared_ptr<QueryState> state=std::make_shared<QueryState>();
    Query(Owner o,D3DQUERYTYPE t) : Child(o) { state->type=t; }
    D3DQUERYTYPE STDMETHODCALLTYPE GetType() override { return state->type; }
    DWORD STDMETHODCALLTYPE GetDataSize() override {
        return (state->type==D3DQUERYTYPE_TIMESTAMP || state->type==D3DQUERYTYPE_TIMESTAMPFREQ) ? 8 : 4;
    }
    HRESULT STDMETHODCALLTYPE Issue(DWORD flags) override {
        if (flags==D3DISSUE_END) ++state->issued;
        owner.device->push([state=state,serial=state->issued,flags](Renderer &r) { r.issue(state,serial,flags); });
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetData(void *data,DWORD bytes,DWORD flags) override {
        if (data && bytes<GetDataSize()) return D3DERR_INVALIDCALL;
        if (state->resolved.load(std::memory_order_acquire)!=state->issued) {
            if (flags&D3DGETDATA_FLUSH) owner.device->stream.ask();
            if (!(flags&SfmGetDataWait)) return S_FALSE;
            auto &waiting=owner.device->render.awaited;
            state->awaited=true;
            waiting=true;
            UINT seen=state->resolved.load();
            if (seen!=state->issued) WaitOnAddress(&state->resolved,&seen,sizeof(seen),1);
            waiting=false;
            state->awaited=false;
            if (state->resolved.load()!=state->issued) return S_FALSE;
        }
        if (!data) return S_OK;
        if (GetDataSize()==8) memcpy(data,&state->value,8);
        else *static_cast<DWORD *>(data)=DWORD(std::min<UINT64>(state->value,UINT_MAX));
        return S_OK;
    }
};

HRESULT Device::CreateQuery(D3DQUERYTYPE type, IDirect3DQuery9 **out) {
    D3D11_QUERY_DESC d{};
    switch (type) {
    case D3DQUERYTYPE_EVENT: d.Query=D3D11_QUERY_EVENT; break;
    case D3DQUERYTYPE_OCCLUSION: d.Query=D3D11_QUERY_OCCLUSION; break;
    case D3DQUERYTYPE_TIMESTAMP: d.Query=D3D11_QUERY_TIMESTAMP; break;
    case D3DQUERYTYPE_TIMESTAMPFREQ:
    case D3DQUERYTYPE_TIMESTAMPDISJOINT: d.Query=D3D11_QUERY_TIMESTAMP_DISJOINT; break;
    default: return D3DERR_NOTAVAILABLE;
    }
    if (!out) return S_OK;
    std::unique_ptr<Query> q(new Query(owner(),type));
    DX_TRY(render.gpu->CreateQuery(&d,&q->state->query));
    *out=q.release();
    return S_OK;
}

} // namespace dx11

double SfmQueryWaitSeconds = 0;
unsigned SfmQueryWaits = 0;

IDirect3DDevice9 *SfmCreateDX11Device(IDirect3D9 *adapters, UINT ordinal, HWND hwnd,
                                     DWORD flags, D3DPRESENT_PARAMETERS &params, bool debug, bool threaded) {
    auto device=std::make_unique<dx11::Device>();
    if (FAILED(device->init(adapters,ordinal,hwnd,flags,params,debug,threaded))) return nullptr;
    return device.release();
}

void SfmSetDX11Csm(const SfmCsmState *state) {
    auto device=dx11::live.load();
    if (!device) return;
    auto clear=[device] {
        device->push([](dx11::Renderer &r) {
            r.unbindCsm();
            r.csm={};
        });
    };
    if (!state) return clear();
    dx11::CsmBinding binding;
    switch (state->modelLayout) {
    case 0: break;
    case 1: binding.option=dx11::CsmVertex; break;
    case 13: binding.option=dx11::CsmPixel13; break;
    case 20: binding.option=dx11::CsmPixel20; break;
    default: return clear();
    }
    for (unsigned i=0;i<3;++i) {
        auto image=dx11::imageOf(state->depth[i]);
        if (!image || image->format.depth==DXGI_FORMAT_UNKNOWN || image->samples()!=1) return clear();
        binding.depth[i]=image->shared_from_this();
    }
    auto &c=binding.constants;
    memcpy(c.worldToTexture,state->worldToTexture,sizeof(c.worldToTexture));
    memcpy(c.sun,state->sun,sizeof(c.sun));
    memcpy(c.params,state->params,sizeof(c.params));
    device->push([binding=std::move(binding)](dx11::Renderer &r) {
        r.unbindCsm();
        r.csm=binding;
    });
}

SfmFilmPasses *SfmDX11FilmPasses() {
    auto device=dx11::live.load();
    return device ? &device->passes : nullptr;
}
