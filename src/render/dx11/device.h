#pragma once
#include "renderer.h"
#include <mutex>
#include <thread>

namespace dx11 {
struct StreamSource {
    ComPtr<VertexBuffer> buffer;
    UINT offset = 0, stride = 0;
};

struct State {
    DWORD rs[256]{};
    DWORD sampler[20][16]{};
    ComPtr<IDirect3DBaseTexture9> textures[20];
    ComPtr<Declaration> decl;
    ComPtr<VertexShader> vs;
    ComPtr<PixelShader> ps;
    ComPtr<IndexBuffer> indices;
    StreamSource streams[16];
    UINT indexFrequency = 1, instanceStreams = 0;
    Registers constants[2]{};
    D3DVIEWPORT9 viewport{};
    RECT scissor{};
    float planes[6][4]{};
    DWORD fvf = 0;
    State() { defaultStates(rs,sampler); }
};

// The recording half of the film export passes.
struct Passes final : SfmFilmPasses {
    Device &device;
    enum { Unknown, Ready, Failed } state = Unknown;
    std::shared_ptr<Image> compact, samples[Film::Batch];
    ComPtr<Surface> mask;
    bool finished = false;
    bool tooLarge = false;      // no memory for samples of this size
    D3DSURFACE_DESC refused{};
    explicit Passes(Device &d) : device(d) {}
    bool ready();
    bool prepareNormals();
    void check(const State &s);
    bool beginNormals() override;
    bool occlude(const SfmOcclusion &how) override;
    bool useMask() override;
    bool beginOpaque() override;
    void endOpaque(const SfmOcclusion &how) override;
    bool opaqueFinished() override;
    bool collect(unsigned index) override;
    bool average() override;
    void release() override;
};

// The interface that Source calls. It keeps a mirror of the state for queries
// and to drop repeated calls, and records everything else for the renderer.
struct Device final : Object<IDirect3DDevice9> {
    ComPtr<IDirect3D9> adapters;
    D3DDEVICE_CREATION_PARAMETERS creation{};
    D3DPRESENT_PARAMETERS params{};
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory> factory;
    Stream stream;
    Renderer render;
    std::thread thread;
    ComPtr<IDXGISwapChain> swap;
    HWND window = nullptr;
    UINT swapWidth = 0, swapHeight = 0;
    ComPtr<Surface> back, autoDepth, rt[4], ds;
    State s;
    UINT64 visiblePresents = 0;
    bool tracePresents = false;
    // Objects released by a thread other than the one that records.
    struct Retired { IUnknown *object; void (*destroy)(IUnknown *); };
    DWORD producer = 0;
    std::mutex lateMutex;
    std::vector<Retired> late;
    std::atomic<bool> anyLate{false};
    Passes passes{*this};

    // Pixels wait on the heap until the render thread has uploaded them. Hands
    // them over in blocks, and waits when it is more than a block behind.
    size_t uploads = 0;
    uint64_t uploadMark = 0;
    void uploaded(size_t bytes);

    template<class F> void push(F &&f) {
        stream.record(0,[f=std::forward<F>(f)](Renderer &r,uint8_t *) { f(r); });
    }
    Owner owner() { return {this,render.gpu.Get(),render.ctx.Get()}; }
    HRESULT init(IDirect3D9 *api, UINT ordinal, HWND hwnd, DWORD flags, D3DPRESENT_PARAMETERS &pp, bool debug, bool threaded);
    ~Device();
    void retireLate();
    void restore(const State &saved);
    HRESULT draw(D3DPRIMITIVETYPE type, UINT count, INT base, UINT first, bool indexed);
    HRESULT setRegisters(UINT stage, void *mirror, const void *data, UINT bytes);
    HRESULT createSurface(UINT w, UINT h, D3DFORMAT format, D3DMULTISAMPLE_TYPE samples,
                          DWORD usage, D3DPOOL pool, IDirect3DSurface9 **out, bool readable=false);

    HRESULT STDMETHODCALLTYPE TestCooperativeLevel() override {
        return render.removed.load(std::memory_order_relaxed) ? D3DERR_DRIVERINTERNALERROR : S_OK;
    }
    UINT STDMETHODCALLTYPE GetAvailableTextureMem() override;
    HRESULT STDMETHODCALLTYPE EvictManagedResources() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetDirect3D(IDirect3D9 **out) override { return adapters.CopyTo(out); }
    HRESULT STDMETHODCALLTYPE GetDeviceCaps(D3DCAPS9 *caps) override {
        return adapters->GetDeviceCaps(creation.AdapterOrdinal,creation.DeviceType,caps);
    }
    HRESULT STDMETHODCALLTYPE GetDisplayMode(UINT, D3DDISPLAYMODE *mode) override {
        return adapters->GetAdapterDisplayMode(creation.AdapterOrdinal,mode);
    }
    HRESULT STDMETHODCALLTYPE GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *out) override { *out=creation; return S_OK; }
    HRESULT STDMETHODCALLTYPE Reset(D3DPRESENT_PARAMETERS *pp) override;
    HRESULT STDMETHODCALLTYPE Present(const RECT *, const RECT *, HWND, const RGNDATA *) override;
    HRESULT STDMETHODCALLTYPE GetBackBuffer(UINT, UINT, D3DBACKBUFFER_TYPE, IDirect3DSurface9 **out) override { return back.CopyTo(out); }
    HRESULT STDMETHODCALLTYPE CreateTexture(UINT,UINT,UINT,DWORD,D3DFORMAT,D3DPOOL,IDirect3DTexture9 **,HANDLE *) override;
    HRESULT STDMETHODCALLTYPE CreateVolumeTexture(UINT,UINT,UINT,UINT,DWORD,D3DFORMAT,D3DPOOL,IDirect3DVolumeTexture9 **,HANDLE *) override;
    HRESULT STDMETHODCALLTYPE CreateCubeTexture(UINT,UINT,DWORD,D3DFORMAT,D3DPOOL,IDirect3DCubeTexture9 **,HANDLE *) override;
    HRESULT STDMETHODCALLTYPE CreateVertexBuffer(UINT,DWORD,DWORD,D3DPOOL,IDirect3DVertexBuffer9 **,HANDLE *) override;
    HRESULT STDMETHODCALLTYPE CreateIndexBuffer(UINT,DWORD,D3DFORMAT,D3DPOOL,IDirect3DIndexBuffer9 **,HANDLE *) override;
    HRESULT STDMETHODCALLTYPE CreateRenderTarget(UINT w,UINT h,D3DFORMAT f,D3DMULTISAMPLE_TYPE ms,DWORD,BOOL lockable,IDirect3DSurface9 **out,HANDLE *) override {
        return createSurface(w,h,f,ms,D3DUSAGE_RENDERTARGET,D3DPOOL_DEFAULT,out,lockable!=FALSE);
    }
    HRESULT STDMETHODCALLTYPE CreateDepthStencilSurface(UINT w,UINT h,D3DFORMAT f,D3DMULTISAMPLE_TYPE ms,DWORD,BOOL,IDirect3DSurface9 **out,HANDLE *) override {
        return createSurface(w,h,f,ms,D3DUSAGE_DEPTHSTENCIL,D3DPOOL_DEFAULT,out);
    }
    HRESULT STDMETHODCALLTYPE CreateOffscreenPlainSurface(UINT w,UINT h,D3DFORMAT f,D3DPOOL pool,IDirect3DSurface9 **out,HANDLE *) override {
        return createSurface(w,h,f,D3DMULTISAMPLE_NONE,0,pool,out);
    }
    HRESULT STDMETHODCALLTYPE UpdateSurface(IDirect3DSurface9 *,const RECT *,IDirect3DSurface9 *,const POINT *) override;
    HRESULT STDMETHODCALLTYPE UpdateTexture(IDirect3DBaseTexture9 *,IDirect3DBaseTexture9 *) override;
    HRESULT STDMETHODCALLTYPE GetRenderTargetData(IDirect3DSurface9 *a,IDirect3DSurface9 *b) override {
        return StretchRect(a,nullptr,b,nullptr,D3DTEXF_NONE);
    }
    HRESULT STDMETHODCALLTYPE GetFrontBufferData(UINT,IDirect3DSurface9 *out) override { return GetRenderTargetData(back.Get(),out); }
    HRESULT STDMETHODCALLTYPE StretchRect(IDirect3DSurface9 *,const RECT *,IDirect3DSurface9 *,const RECT *,D3DTEXTUREFILTERTYPE) override;
    HRESULT STDMETHODCALLTYPE ColorFill(IDirect3DSurface9 *,const RECT *,D3DCOLOR) override;
    HRESULT STDMETHODCALLTYPE SetRenderTarget(DWORD,IDirect3DSurface9 *) override;
    HRESULT STDMETHODCALLTYPE GetRenderTarget(DWORD,IDirect3DSurface9 **) override;
    HRESULT STDMETHODCALLTYPE SetDepthStencilSurface(IDirect3DSurface9 *) override;
    HRESULT STDMETHODCALLTYPE GetDepthStencilSurface(IDirect3DSurface9 **out) override { return ds ? ds.CopyTo(out) : D3DERR_NOTFOUND; }
    HRESULT STDMETHODCALLTYPE BeginScene() override;
    HRESULT STDMETHODCALLTYPE EndScene() override;
    HRESULT STDMETHODCALLTYPE Clear(DWORD,const D3DRECT *,DWORD,D3DCOLOR,float,DWORD) override;
    HRESULT STDMETHODCALLTYPE SetViewport(const D3DVIEWPORT9 *) override;
    HRESULT STDMETHODCALLTYPE GetViewport(D3DVIEWPORT9 *out) override { *out=s.viewport; return S_OK; }
    HRESULT STDMETHODCALLTYPE SetClipPlane(DWORD,const float *) override;
    HRESULT STDMETHODCALLTYPE GetClipPlane(DWORD,float *) override;
    HRESULT STDMETHODCALLTYPE SetRenderState(D3DRENDERSTATETYPE,DWORD) override;
    HRESULT STDMETHODCALLTYPE GetRenderState(D3DRENDERSTATETYPE,DWORD *) override;
    HRESULT STDMETHODCALLTYPE CreateStateBlock(D3DSTATEBLOCKTYPE, IDirect3DStateBlock9 **) override;
    HRESULT STDMETHODCALLTYPE GetTexture(DWORD,IDirect3DBaseTexture9 **) override;
    HRESULT STDMETHODCALLTYPE SetTexture(DWORD,IDirect3DBaseTexture9 *) override;
    HRESULT STDMETHODCALLTYPE GetSamplerState(DWORD,D3DSAMPLERSTATETYPE,DWORD *) override;
    HRESULT STDMETHODCALLTYPE SetSamplerState(DWORD,D3DSAMPLERSTATETYPE,DWORD) override;
    HRESULT STDMETHODCALLTYPE SetScissorRect(const RECT *r) override;
    HRESULT STDMETHODCALLTYPE GetScissorRect(RECT *out) override { *out=s.scissor; return S_OK; }
    HRESULT STDMETHODCALLTYPE DrawPrimitive(D3DPRIMITIVETYPE t,UINT first,UINT n) override { return draw(t,n,0,first,false); }
    HRESULT STDMETHODCALLTYPE DrawIndexedPrimitive(D3DPRIMITIVETYPE t,INT base,UINT,UINT,UINT first,UINT n) override { return draw(t,n,base,first,true); }
    HRESULT STDMETHODCALLTYPE DrawPrimitiveUP(D3DPRIMITIVETYPE,UINT,const void *,UINT) override;
    HRESULT STDMETHODCALLTYPE DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE,UINT,UINT,UINT,const void *,D3DFORMAT,const void *,UINT) override;
    HRESULT STDMETHODCALLTYPE CreateVertexDeclaration(const D3DVERTEXELEMENT9 *v,IDirect3DVertexDeclaration9 **out) override {
        *out=new Declaration(owner(),v); return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetVertexDeclaration(IDirect3DVertexDeclaration9 *v) override;
    HRESULT STDMETHODCALLTYPE GetVertexDeclaration(IDirect3DVertexDeclaration9 **out) override { return s.decl.CopyTo(out); }
    HRESULT STDMETHODCALLTYPE SetFVF(DWORD v) override { s.fvf=v; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetFVF(DWORD *out) override { *out=s.fvf; return S_OK; }
    HRESULT STDMETHODCALLTYPE CreateVertexShader(const DWORD *,IDirect3DVertexShader9 **) override;
    HRESULT STDMETHODCALLTYPE SetVertexShader(IDirect3DVertexShader9 *v) override;
    HRESULT STDMETHODCALLTYPE GetVertexShader(IDirect3DVertexShader9 **out) override { return s.vs.CopyTo(out); }
    HRESULT STDMETHODCALLTYPE CreatePixelShader(const DWORD *,IDirect3DPixelShader9 **) override;
    HRESULT STDMETHODCALLTYPE SetPixelShader(IDirect3DPixelShader9 *p) override;
    HRESULT STDMETHODCALLTYPE GetPixelShader(IDirect3DPixelShader9 **out) override { return s.ps.CopyTo(out); }

#define REGISTER_METHODS(Stage, index, suffix, T, member) \
    HRESULT STDMETHODCALLTYPE Set##Stage##ShaderConstant##suffix(UINT first, const T *data, UINT n) override { \
        auto &values=s.constants[index].member; \
        if (first>std::size(values) || n>std::size(values)-first) return D3DERR_INVALIDCALL; \
        return setRegisters(index,values+first,data,n*sizeof(*values)); \
    } \
    HRESULT STDMETHODCALLTYPE Get##Stage##ShaderConstant##suffix(UINT first, T *data, UINT n) override { \
        auto &values=s.constants[index].member; \
        if (first>std::size(values) || n>std::size(values)-first) return D3DERR_INVALIDCALL; \
        memcpy(data,values+first,n*sizeof(*values)); return S_OK; \
    }
    REGISTER_METHODS(Vertex,0,F,float,c)
    REGISTER_METHODS(Vertex,0,I,int,i)
    REGISTER_METHODS(Vertex,0,B,BOOL,b)
    REGISTER_METHODS(Pixel,1,F,float,c)
    REGISTER_METHODS(Pixel,1,I,int,i)
    REGISTER_METHODS(Pixel,1,B,BOOL,b)
#undef REGISTER_METHODS

    HRESULT STDMETHODCALLTYPE SetStreamSource(UINT,IDirect3DVertexBuffer9 *,UINT,UINT) override;
    HRESULT STDMETHODCALLTYPE GetStreamSource(UINT,IDirect3DVertexBuffer9 **,UINT *,UINT *) override;
    HRESULT STDMETHODCALLTYPE SetStreamSourceFreq(UINT stream,UINT divider) override;
    HRESULT STDMETHODCALLTYPE GetStreamSourceFreq(UINT stream,UINT *divider) override;
    HRESULT STDMETHODCALLTYPE SetIndices(IDirect3DIndexBuffer9 *b) override;
    HRESULT STDMETHODCALLTYPE GetIndices(IDirect3DIndexBuffer9 **out) override { return s.indices.CopyTo(out); }
    HRESULT STDMETHODCALLTYPE CreateQuery(D3DQUERYTYPE,IDirect3DQuery9 **) override;

    // Source uses programmable materials and manages its own window and cursor.
    // Decline unused D3D9 fixed-function, palette, patch and swap-chain calls.
    HRESULT STDMETHODCALLTYPE SetCursorProperties(UINT,UINT,IDirect3DSurface9 *) override { return E_NOTIMPL; }
    void STDMETHODCALLTYPE SetCursorPosition(int,int,DWORD) override {}
    BOOL STDMETHODCALLTYPE ShowCursor(BOOL) override { return FALSE; }
    HRESULT STDMETHODCALLTYPE CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS *,IDirect3DSwapChain9 **) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetSwapChain(UINT,IDirect3DSwapChain9 **) override { return E_NOTIMPL; }
    UINT STDMETHODCALLTYPE GetNumberOfSwapChains() override { return 1; }
    HRESULT STDMETHODCALLTYPE GetRasterStatus(UINT,D3DRASTER_STATUS *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetDialogBoxMode(BOOL) override { return E_NOTIMPL; }
    void STDMETHODCALLTYPE SetGammaRamp(UINT,DWORD,const D3DGAMMARAMP *) override {}
    void STDMETHODCALLTYPE GetGammaRamp(UINT,D3DGAMMARAMP *) override {}
    HRESULT STDMETHODCALLTYPE SetTransform(D3DTRANSFORMSTATETYPE,const D3DMATRIX *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetTransform(D3DTRANSFORMSTATETYPE,D3DMATRIX *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE MultiplyTransform(D3DTRANSFORMSTATETYPE,const D3DMATRIX *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetMaterial(const D3DMATERIAL9 *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetMaterial(D3DMATERIAL9 *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetLight(DWORD,const D3DLIGHT9 *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetLight(DWORD,D3DLIGHT9 *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE LightEnable(DWORD,BOOL) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetLightEnable(DWORD,BOOL *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE BeginStateBlock() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE EndStateBlock(IDirect3DStateBlock9 **) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetClipStatus(const D3DCLIPSTATUS9 *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetClipStatus(D3DCLIPSTATUS9 *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetTextureStageState(DWORD,D3DTEXTURESTAGESTATETYPE,DWORD *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetTextureStageState(DWORD,D3DTEXTURESTAGESTATETYPE,DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE ValidateDevice(DWORD *passes) override { *passes=1; return S_OK; }
    HRESULT STDMETHODCALLTYPE SetPaletteEntries(UINT,const PALETTEENTRY *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetPaletteEntries(UINT,PALETTEENTRY *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetCurrentTexturePalette(UINT) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetCurrentTexturePalette(UINT *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE SetSoftwareVertexProcessing(BOOL) override { return E_NOTIMPL; }
    BOOL STDMETHODCALLTYPE GetSoftwareVertexProcessing() override { return FALSE; }
    HRESULT STDMETHODCALLTYPE SetNPatchMode(float) override { return E_NOTIMPL; }
    float STDMETHODCALLTYPE GetNPatchMode() override { return 0; }
    HRESULT STDMETHODCALLTYPE ProcessVertices(UINT,UINT,UINT,IDirect3DVertexBuffer9 *,IDirect3DVertexDeclaration9 *,DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE DrawRectPatch(UINT,const float *,const D3DRECTPATCH_INFO *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE DrawTriPatch(UINT,const float *,const D3DTRIPATCH_INFO *) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE DeletePatch(UINT) override { return E_NOTIMPL; }
};
} // namespace dx11
