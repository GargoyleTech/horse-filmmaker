#include "../dx11/backend.h"

// The single-threaded exporter keeps the source alive for a synchronous
// retry if the driver cannot copy into a CPU-readable render target.
static bool QueueFilmSurface(void **slot, int w, int h, bool floating)
{
    IDirect3DDevice9 *device=Dx9Device();
    IDirect3DSurface9 *src=nullptr;
    if(!device || FAILED(device->GetRenderTarget(0,&src)))return false;
    D3DSURFACE_DESC desc={};
    bool ok=SUCCEEDED(src->GetDesc(&desc)) && desc.Width==UINT(w) && desc.Height==UINT(h)
        && (floating ? desc.Format==D3DFMT_A32B32G32R32F : (desc.Format==D3DFMT_A8R8G8B8 || desc.Format==D3DFMT_X8R8G8B8))
        && desc.MultiSampleType==D3DMULTISAMPLE_NONE;
    auto dst=static_cast<IDirect3DSurface9 *>(*slot);
    if(ok && !dst){
        ok=SUCCEEDED(device->CreateRenderTarget(w,h,desc.Format,D3DMULTISAMPLE_NONE,0,TRUE,&dst,nullptr));
        if(ok)*slot=dst;
    }
    if(ok)ok=SUCCEEDED(device->StretchRect(src,nullptr,dst,nullptr,D3DTEXF_NONE));
    src->Release();
    return ok;
}

// Null with the Direct3D 9 renderer.
extern "C" __declspec(dllexport) SfmFilmPasses *SFMFilmPasses()
{
    return SfmDX11FilmPasses();
}

extern "C" __declspec(dllexport) bool SFMQueueFilmColor(void **slot,int w,int h)
{
    return QueueFilmSurface(slot,w,h,false);
}

extern "C" __declspec(dllexport) bool SFMQueueFilmFloat(void **slot,int w,int h)
{
    return QueueFilmSurface(slot,w,h,true);
}

// Map only on the renderer thread. Let the host scatter directly into the
// requested channels without making a second full RGBA32F staging copy.
extern "C" __declspec(dllexport) int SFMMapFilmFloat(void *slot,const float **data,int *pitch,bool wait)
{
    auto surface=static_cast<IDirect3DSurface9 *>(slot);
    D3DLOCKED_RECT bits={};
    HRESULT hr=surface->LockRect(&bits,nullptr,D3DLOCK_READONLY|D3DLOCK_NOSYSLOCK|(wait?0:D3DLOCK_DONOTWAIT));
    if(!wait && hr==D3DERR_WASSTILLDRAWING)return 0;
    if(FAILED(hr))return -1;
    *data=static_cast<const float*>(bits.pBits);
    *pitch=bits.Pitch;
    return 1;
}

extern "C" __declspec(dllexport) bool SFMEndFilmFloat(void *slot,bool release)
{
    auto surface=static_cast<IDirect3DSurface9 *>(slot);
    if(release){surface->Release();return true;}
    return SUCCEEDED(surface->UnlockRect());
}

// -1 requests ReadPixels, 0 leaves the copy pending and 1 means complete.
extern "C" __declspec(dllexport) int SFMMapFilmColor(void *slot,unsigned char *pixels,int w,int h,bool wait)
{
    auto surface=static_cast<IDirect3DSurface9 *>(slot);
    if(!pixels){surface->Release();return 1;}
    D3DLOCKED_RECT bits={};
    HRESULT hr=surface->LockRect(&bits,nullptr,D3DLOCK_READONLY|D3DLOCK_NOSYSLOCK|(wait?0:D3DLOCK_DONOTWAIT));
    if(!wait && hr==D3DERR_WASSTILLDRAWING)return 0;
    if(FAILED(hr))return -1;
    bool ok=ShaderUtil()->ConvertImageFormat(static_cast<unsigned char *>(bits.pBits),IMAGE_FORMAT_BGRA8888,
        pixels,IMAGE_FORMAT_BGR888,w,h,bits.Pitch,w*3);
    return SUCCEEDED(surface->UnlockRect()) && ok?1:-1;
}
