// Native frame integration for the SFM AMD64 DX9 backend.
// Optifilm shader and matrix inverse attribution in sfm_lightshafts.inl.
#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <dxgi1_4.h>
#include <cmath>
#include <cstring>
#include "tier0/icommandline.h"
#include "tier0/dbg.h"
#include "sfm_frame.h"

bool SfmVolumeEnabled()
{
    static const bool enabled = CommandLine()->FindParm("-sfm_single_pass_volumetrics") != 0;
    return enabled;
}

namespace {
const D3DFORMAT kINTZ = D3DFORMAT(MAKEFOURCC('I','N','T','Z'));

// Own one COM reference. The surface returned by GetSurfaceLevel holds
// its texture alive, so it follows the normal target reset/release path.
template<class T> struct Ref {
    T *p = nullptr;
    ~Ref() { if (p) p->Release(); }
    Ref() = default;
    Ref(const Ref&) = delete;
    Ref& operator=(const Ref&) = delete;
};

#include "sfm_lightshafts.inl"

struct Programs {
    IDirect3DDevice9 *owner;
    IDirect3DVertexDeclaration9 *decl;
    IDirect3DVertexShader9 *vs;
    IDirect3DPixelShader9 *ps[4];
    bool ready;
};
Programs programs = {};

bool Compile(const char *source, const char *target, const D3D_SHADER_MACRO *defs, ID3DBlob **code)
{
    Ref<ID3DBlob> errors;
    const HRESULT hr = D3DCompile(source, strlen(source), "sfm_lightshafts", defs, nullptr,
                                   "main", target, 0, 0, code, &errors.p);
    if (FAILED(hr))
        Warning("SFM lightshafts: %s\n", errors.p ? (const char*)errors.p->GetBufferPointer() : "compile failed");
    return SUCCEEDED(hr);
}

bool EnsurePrograms(IDirect3DDevice9 *device)
{
    if (programs.owner == device) return programs.ready;
    SfmReleaseVolumeShaders();
    programs.owner = device;
    const D3DVERTEXELEMENT9 format[] = {
        {0,0,D3DDECLTYPE_FLOAT4,D3DDECLMETHOD_DEFAULT,D3DDECLUSAGE_POSITION,0}, D3DDECL_END()
    };
    Ref<ID3DBlob> vs;
    if (!Compile(kVS,"vs_3_0",nullptr,&vs.p) ||
        FAILED(device->CreateVertexDeclaration(format,&programs.decl)) ||
        FAILED(device->CreateVertexShader((DWORD*)vs.p->GetBufferPointer(),&programs.vs))) return false;
    for (int i=0;i<4;++i) {
        D3D_SHADER_MACRO defines[3] = {};
        int n=0;
        if (i & 1) defines[n++] = {"SHADOWS","1"};
        if (i & 2) defines[n++] = {"UBER","1"};
        Ref<ID3DBlob> ps;
        if (!Compile(kPS,"ps_3_0",defines,&ps.p) ||
            FAILED(device->CreatePixelShader((DWORD*)ps.p->GetBufferPointer(),&programs.ps[i]))) return false;
    }
    programs.ready = true;
    return true;
}

static bool Invert(const float m[16], float out[16])
{
    float inv[16];
    inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
    double det = double(m[0]) * inv[0] + double(m[1]) * inv[4] + double(m[2]) * inv[8] + double(m[3]) * inv[12];
    if (std::fabs(det) < 1e-30)
        return false;
    for (int i = 0; i < 16; ++i)
        out[i] = float(inv[i] / det);
    return true;
}


} // namespace

// GetAvailableTextureMem is a 32-bit estimate. Match the active D3D9
// adapter to its DXGI output for the process's current local memory budget.
bool SfmTextureMemory(IDirect3DDevice9 *device, UINT64 *available)
{
    if (!device || !available) return false;
    *available = device->GetAvailableTextureMem();
    Ref<IDirect3D9> api;
    Ref<IDXGIFactory1> factory;
    D3DDEVICE_CREATION_PARAMETERS params = {};
    if (FAILED(device->GetCreationParameters(&params)) ||
        FAILED(device->GetDirect3D(&api.p)) ||
        FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory.p)))) return *available != 0;
    HMONITOR monitor = api.p->GetAdapterMonitor(params.AdapterOrdinal);
    for (UINT i=0; monitor; ++i) {
        Ref<IDXGIAdapter1> adapter;
        if (FAILED(factory.p->EnumAdapters1(i,&adapter.p))) break;
        for (UINT j=0; ; ++j) {
            Ref<IDXGIOutput> output;
            if (FAILED(adapter.p->EnumOutputs(j,&output.p))) break;
            DXGI_OUTPUT_DESC desc = {};
            if (FAILED(output.p->GetDesc(&desc)) || desc.Monitor != monitor) continue;
            Ref<IDXGIAdapter3> memory;
            DXGI_QUERY_VIDEO_MEMORY_INFO info = {};
            if (FAILED(adapter.p->QueryInterface(IID_PPV_ARGS(&memory.p))) ||
                FAILED(memory.p->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&info)) ||
                !info.Budget) return *available != 0;
            *available = info.Budget > info.CurrentUsage ? info.Budget - info.CurrentUsage : 0;
            return true;
        }
    }
    return *available != 0;
}

void SfmReleaseVolumeShaders()
{
    for (auto shader : programs.ps) if (shader) shader->Release();
    if (programs.vs) programs.vs->Release();
    if (programs.decl) programs.decl->Release();
    programs = {};
}

bool SfmCreateReadableDepth(IDirect3DDevice9 *dev, UINT width, UINT height,
                            D3DFORMAT format, IDirect3DSurface9 **out)
{
    if (format != D3DFMT_D24S8 && format != D3DFMT_D24X8) return false;
    Ref<IDirect3DTexture9> depth;
    if (FAILED(dev->CreateTexture(width,height,1,D3DUSAGE_DEPTHSTENCIL,kINTZ,
                                  D3DPOOL_DEFAULT,&depth.p,nullptr))) return false;
    return SUCCEEDED(depth.p->GetSurfaceLevel(0,out));
}

void SfmTryReadableBackDepth(IDirect3DDevice9 *dev, IDirect3DSurface9 **original)
{
    D3DSURFACE_DESC desc;
    if (!*original || FAILED((*original)->GetDesc(&desc)) || desc.MultiSampleType != D3DMULTISAMPLE_NONE) return;
    Ref<IDirect3DSurface9> result;
    if (!SfmCreateReadableDepth(dev,desc.Width,desc.Height,desc.Format,&result.p) ||
        FAILED(dev->SetDepthStencilSurface(result.p))) return;
    (*original)->Release();
    *original = result.p;
    result.p = nullptr;
}

extern int g_SfmShaftPermutation;

bool SfmDrawLightShaft(IDirect3DDevice9 *dev, const float *normal, const float *slices)
{
    const int kind = g_SfmShaftPermutation;
    if (kind < 0 || kind > 3) return false;
    DWORD clip, stencil;
    Ref<IDirect3DSurface9> surface;
    Ref<IDirect3DTexture9> depth;
    D3DSURFACE_DESC desc;
    D3DVIEWPORT9 view;
    if (FAILED(dev->GetRenderState(D3DRS_CLIPPLANEENABLE,&clip)) || clip != 63 ||
        FAILED(dev->GetRenderState(D3DRS_STENCILENABLE,&stencil)) || stencil ||
        FAILED(dev->GetDepthStencilSurface(&surface.p)) || !surface.p ||
        FAILED(surface.p->GetDesc(&desc)) || desc.Format != kINTZ ||
        FAILED(surface.p->GetContainer(__uuidof(IDirect3DTexture9),(void**)&depth.p)) ||
        FAILED(dev->GetViewport(&view)) || !view.Width || !view.Height ||
        view.MinZ != 0 || view.MaxZ != 1 || !EnsurePrograms(dev)) return false;

    // Match the shader's row layout. World-space planes use the transpose
    // of the view-projection matrix to undo the clip-space transform.
    float c[22][4] = {}, vp[16], inverse[16], screen[4];
    if (FAILED(dev->GetVertexShaderConstantF(8,vp,4)) ||
        FAILED(dev->GetVertexShaderConstantF(48,c[0],4)) ||
        FAILED(dev->GetPixelShaderConstantF(31,screen,1)) || !Invert(vp,inverse)) return false;
    memcpy(c[4],vp,sizeof(vp));
    memcpy(c[8],inverse,sizeof(inverse));
    for (int i=0;i<6;++i) {
        float plane[4];
        if (FAILED(dev->GetClipPlane(i,plane))) return false;
        for (int j=0;j<4;++j)
            c[12+i][j] = plane[0]*vp[j]+plane[1]*vp[4+j]+plane[2]*vp[8+j]+plane[3]*vp[12+j];
    }
    memcpy(c[18],normal,3*sizeof(float));
    c[18][3] = slices[0];
    c[19][0] = slices[1];
    c[19][1] = slices[2];
    c[20][0] = float(view.X); c[20][1] = float(view.Y);
    c[20][2] = 2.f/view.Width; c[20][3] = 2.f/view.Height;
    c[21][0] = screen[0]/view.Width; c[21][1] = screen[1]/view.Height;
    c[21][2] = 1.f/desc.Width; c[21][3] = 1.f/desc.Height;

    // Restore D3D state before returning to Source's cached state tracker,
    // even if a driver rejects a sampler or the alternate draw.
    Ref<IDirect3DStateBlock9> saved;
    Ref<IDirect3DVertexBuffer9> stream;
    UINT offset, stride;
    if (FAILED(dev->GetStreamSource(0,&stream.p,&offset,&stride)) ||
        FAILED(dev->CreateStateBlock(D3DSBT_ALL,&saved.p)) ||
        FAILED(dev->SetDepthStencilSurface(nullptr))) return false;
    static const float quad[][4] = {{-1,1,.5f,1},{1,1,.5f,1},{-1,-1,.5f,1},{1,-1,.5f,1}};
    bool drawn =
        SUCCEEDED(dev->SetRenderState(D3DRS_ZENABLE,FALSE)) &&
        SUCCEEDED(dev->SetRenderState(D3DRS_CLIPPLANEENABLE,0)) &&
        SUCCEEDED(dev->SetVertexDeclaration(programs.decl)) &&
        SUCCEEDED(dev->SetVertexShader(programs.vs)) &&
        SUCCEEDED(dev->SetPixelShader(programs.ps[kind])) &&
        SUCCEEDED(dev->SetPixelShaderConstantF(41,c[0],22)) &&
        SUCCEEDED(dev->SetSamplerState(4,D3DSAMP_MAGFILTER,D3DTEXF_POINT)) &&
        SUCCEEDED(dev->SetSamplerState(4,D3DSAMP_MINFILTER,D3DTEXF_POINT)) &&
        SUCCEEDED(dev->SetSamplerState(4,D3DSAMP_MIPFILTER,D3DTEXF_NONE)) &&
        SUCCEEDED(dev->SetSamplerState(4,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP)) &&
        SUCCEEDED(dev->SetSamplerState(4,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP)) &&
        SUCCEEDED(dev->SetSamplerState(4,D3DSAMP_SRGBTEXTURE,FALSE)) &&
        SUCCEEDED(dev->SetTexture(4,depth.p)) &&
        SUCCEEDED(dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,quad,sizeof(quad[0])));
    dev->SetTexture(4,nullptr);
    dev->SetDepthStencilSurface(surface.p);
    saved.p->Apply();
    dev->SetStreamSource(0,stream.p,offset,stride);
    return drawn;
}
