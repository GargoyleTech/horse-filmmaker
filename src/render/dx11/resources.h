#pragma once
#include "common.h"
#include <atomic>

namespace dx11 {
constexpr D3DFORMAT INTZ = D3DFORMAT(MAKEFOURCC('I','N','T','Z'));
constexpr D3DFORMAT NullTarget = D3DFORMAT(MAKEFOURCC('N','U','L','L'));

struct Format {
    DXGI_FORMAT resource, linear, srgb = DXGI_FORMAT_UNKNOWN, depth = DXGI_FORMAT_UNKNOWN;
    UINT bytes = 4, block = 1;
};

// One texture or surface allocation. The interface side owns the lock state,
// the render thread owns the views and the copies. Commands hold plain
// pointers, which stay valid because objects are deleted in stream order.
struct Image : std::enable_shared_from_this<Image> {
    Owner owner;
    D3DSURFACE_DESC desc;
    UINT levels, layers, depth;
    Format format{};
    ComPtr<ID3D11Resource> gpu;
    bool autoMips = false, readable = false;

    // Render thread, or anyone after Stream::sync.
    ComPtr<ID3D11ShaderResourceView> views[2];
    std::vector<ComPtr<ID3D11RenderTargetView>> targets;
    std::vector<ComPtr<ID3D11DepthStencilView>> depths;
    std::unordered_map<UINT64, ComPtr<ID3D11DepthStencilView>> smallerDepth;
    ComPtr<ID3D11Resource> staging;
    bool dirty = false, queued = false;

    // Readbacks that the render thread maps when the GPU is done.
    D3D11_MAPPED_SUBRESOURCE stagedData{};
    std::atomic<UINT> completed{0};
    UINT requested = 0, serial = 0;

    // Interface side.
    std::vector<uint8_t> pixels;
    D3D11_BOX box{};
    D3D11_MAPPED_SUBRESOURCE expandedWrite{};
    UINT pitch = 0, slice = 0, locked = UINT_MAX;
    bool mapped = false, streamed = false, uploadStale = false;

    bool expanded() const {
        return desc.Format==D3DFMT_L8 || desc.Format==D3DFMT_A8L8 || desc.Format==D3DFMT_R8G8B8;
    }
    bool keepUpload() const {
        // Source edits uncompressed atlas pages in place. Streaming mip
        // chains and render targets do not need a persistent CPU page.
        return levels==1 && layers==1 && !depth && format.block==1 && !expanded() &&
               !(desc.Usage & (D3DUSAGE_RENDERTARGET | D3DUSAGE_DEPTHSTENCIL));
    }
    void overwritten() { uploadStale=keepUpload() && !cpu(); }
    bool cpu() const { return desc.Pool==D3DPOOL_SYSTEMMEM || desc.Pool==D3DPOOL_SCRATCH; }
    Image(Owner o, UINT w, UINT h, UINT d, UINT mips, UINT faces, D3DFORMAT fmt,
          DWORD usage, D3DPOOL pool, D3DMULTISAMPLE_TYPE ms = D3DMULTISAMPLE_NONE);
    HRESULT init();
    HRESULT lock(UINT index, D3DLOCKED_BOX *data, const D3DBOX *area, DWORD flags);
    HRESULT lock2D(UINT index, D3DLOCKED_RECT *data, const RECT *area, DWORD flags);
    HRESULT unlock(UINT index);
    void markDirty();
    void requestMips();
    D3DSURFACE_DESC describe(UINT index) const;

    // Trades the texture for that of an image of the same size.
    void exchange(Image &other);
    HRESULT stage(ID3D11DeviceContext *ctx);
    void publish(UINT serial);
    void generate(ID3D11DeviceContext *ctx);
    ID3D11ShaderResourceView *srv(ID3D11DeviceContext *ctx, bool srgb);
    ID3D11RenderTargetView *rtv(UINT index, bool srgb);
    ID3D11DepthStencilView *dsv(UINT index, UINT width, UINT height, D3DMULTISAMPLE_TYPE ms);
    bool shadow() const { return format.depth != DXGI_FORMAT_UNKNOWN && desc.Format != INTZ; }
    UINT samples() const { return std::max(1u, UINT(desc.MultiSampleType)); }
};

struct Surface final : Resource<IDirect3DSurface9, D3DRTYPE_SURFACE> {
    std::shared_ptr<Image> image;
    ComPtr<IDirect3DBaseTexture9> texture;
    UINT index;
    D3DSURFACE_DESC desc;
    Surface(const std::shared_ptr<Image> &img, UINT sub = 0, IDirect3DBaseTexture9 *parent = nullptr)
        : Resource(img->owner), image(img), texture(parent), index(sub), desc(img->describe(sub)) {}
    // The parent must be released here. By the time the render thread deletes
    // this surface there may be later commands that use the texture.
    void destroy() override {
        texture.Reset();
        Resource::destroy();
    }
    HRESULT STDMETHODCALLTYPE GetContainer(REFIID iid, void **out) override {
        if (texture) return texture->QueryInterface(iid, out);
        ComPtr<IDirect3DDevice9> device;
        parentDevice(owner.device, &device);
        return device->QueryInterface(iid, out);
    }
    HRESULT STDMETHODCALLTYPE GetDesc(D3DSURFACE_DESC *d) override { *d = desc; return S_OK; }
    HRESULT STDMETHODCALLTYPE LockRect(D3DLOCKED_RECT *p, const RECT *r, DWORD f) override { return image->lock2D(index,p,r,f); }
    HRESULT STDMETHODCALLTYPE UnlockRect() override { return image->unlock(index); }
    HRESULT STDMETHODCALLTYPE GetDC(HDC *) override { return D3DERR_INVALIDCALL; }
    HRESULT STDMETHODCALLTYPE ReleaseDC(HDC) override { return D3DERR_INVALIDCALL; }
};

template<class T, D3DRESOURCETYPE Type> struct TextureBase : Resource<T, Type> {
    std::shared_ptr<Image> image;
    DWORD lod = 0;
    D3DTEXTUREFILTERTYPE filter = D3DTEXF_LINEAR;
    explicit TextureBase(const std::shared_ptr<Image> &img) : Resource<T, Type>(img->owner), image(img) {}
    DWORD STDMETHODCALLTYPE SetLOD(DWORD n) override { return std::exchange(lod, std::min<DWORD>(image->levels-1,n)); }
    DWORD STDMETHODCALLTYPE GetLOD() override { return lod; }
    DWORD STDMETHODCALLTYPE GetLevelCount() override { return image->levels; }
    HRESULT STDMETHODCALLTYPE SetAutoGenFilterType(D3DTEXTUREFILTERTYPE v) override { filter = v; return S_OK; }
    D3DTEXTUREFILTERTYPE STDMETHODCALLTYPE GetAutoGenFilterType() override { return filter; }
    void STDMETHODCALLTYPE GenerateMipSubLevels() override { image->requestMips(); }
    HRESULT levelDesc(UINT level, D3DSURFACE_DESC *out) {
        if (level >= image->levels) return D3DERR_INVALIDCALL;
        *out = image->describe(level);
        return S_OK;
    }
    HRESULT surface(UINT face, UINT level, IDirect3DSurface9 **out) {
        if (level >= image->levels || face >= image->layers) return D3DERR_INVALIDCALL;
        *out = new Surface(image, face*image->levels+level, this);
        return S_OK;
    }
};

struct Texture final : TextureBase<IDirect3DTexture9, D3DRTYPE_TEXTURE> {
    using TextureBase::TextureBase;
    HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT l, D3DSURFACE_DESC *d) override { return levelDesc(l, d); }
    HRESULT STDMETHODCALLTYPE GetSurfaceLevel(UINT l, IDirect3DSurface9 **s) override { return surface(0, l, s); }
    HRESULT STDMETHODCALLTYPE LockRect(UINT l, D3DLOCKED_RECT *p, const RECT *r, DWORD f) override { return image->lock2D(l,p,r,f); }
    HRESULT STDMETHODCALLTYPE UnlockRect(UINT l) override { return image->unlock(l); }
    HRESULT STDMETHODCALLTYPE AddDirtyRect(const RECT *) override { image->markDirty(); return S_OK; }
};

struct Cube final : TextureBase<IDirect3DCubeTexture9, D3DRTYPE_CUBETEXTURE> {
    using TextureBase::TextureBase;
    HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT l, D3DSURFACE_DESC *d) override { return levelDesc(l,d); }
    HRESULT STDMETHODCALLTYPE GetCubeMapSurface(D3DCUBEMAP_FACES face, UINT l, IDirect3DSurface9 **s) override {
        return surface(face, l, s);
    }
    HRESULT STDMETHODCALLTYPE LockRect(D3DCUBEMAP_FACES face, UINT l, D3DLOCKED_RECT *p, const RECT *r, DWORD f) override {
        return image->lock2D(face*image->levels+l,p,r,f);
    }
    HRESULT STDMETHODCALLTYPE UnlockRect(D3DCUBEMAP_FACES face, UINT l) override { return image->unlock(face*image->levels+l); }
    HRESULT STDMETHODCALLTYPE AddDirtyRect(D3DCUBEMAP_FACES, const RECT *) override { image->markDirty(); return S_OK; }
};

struct Volume final : TextureBase<IDirect3DVolumeTexture9, D3DRTYPE_VOLUMETEXTURE> {
    using TextureBase::TextureBase;
    HRESULT STDMETHODCALLTYPE GetLevelDesc(UINT l, D3DVOLUME_DESC *d) override {
        if (l >= image->levels) return D3DERR_INVALIDCALL;
        auto s = image->describe(l);
        *d = {s.Format, D3DRTYPE_VOLUME, s.Usage, s.Pool, s.Width, s.Height, std::max(1u,image->depth >> l)};
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetVolumeLevel(UINT, IDirect3DVolume9 **) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE LockBox(UINT l, D3DLOCKED_BOX *p, const D3DBOX *b, DWORD f) override { return image->lock(l,p,b,f); }
    HRESULT STDMETHODCALLTYPE UnlockBox(UINT l) override { return image->unlock(l); }
    HRESULT STDMETHODCALLTYPE AddDirtyBox(const D3DBOX *) override { image->markDirty(); return S_OK; }
};

inline Image *imageOf(IDirect3DBaseTexture9 *t) {
    if (!t) return nullptr;
    switch (t->GetType()) {
    case D3DRTYPE_TEXTURE: return static_cast<Texture *>(t)->image.get();
    case D3DRTYPE_CUBETEXTURE: return static_cast<Cube *>(t)->image.get();
    case D3DRTYPE_VOLUMETEXTURE: return static_cast<Volume *>(t)->image.get();
    default: return nullptr;
    }
}

// The memory of a vertex or index buffer. A rehearsed range of commands runs
// twice, so its discards have to leave the earlier contents alone. They move
// on to spare buffers, in the same order both times. See Renderer::rehearse.
struct Storage {
    ComPtr<ID3D11Buffer> gpu;
    bool dynamic = false;
    ID3D11Buffer *now = nullptr;                // render thread, like the rest
    std::vector<ComPtr<ID3D11Buffer>> spares;
    // The range that this buffer was last discarded in, its buffer before
    // that, and the ones it moved on to.
    UINT range = 0;
    ID3D11Buffer *before = nullptr;
    std::vector<ID3D11Buffer *> order;
    size_t turn = 0;
    // Recording side. Every discard in a range needs one more spare.
    UINT counted = 0, discards = 0, made = 0;
    void discarding(Device &device);
};

template<class T, D3DRESOURCETYPE Type, class Desc> struct Buffer final : Resource<T,Type> {
    using Resource<T,Type>::owner;
    Desc desc;
    Storage storage;
    std::vector<uint8_t> shadow, large;     // static contents, oversized locks
    uint8_t *data = nullptr;
    uint64_t position = 0;
    UINT offset = 0, bytes = 0;
    bool mapped = false, reading = false, discard = false;
    Buffer(Owner o, Desc d) : Resource<T,Type>(o), desc(d) {}
    HRESULT init();
    HRESULT STDMETHODCALLTYPE GetDesc(Desc *d) override { *d = desc; return S_OK; }
    HRESULT STDMETHODCALLTYPE Lock(UINT offset, UINT size, void **data, DWORD flags) override;
    HRESULT STDMETHODCALLTYPE Unlock() override;
};

using VertexBuffer = Buffer<IDirect3DVertexBuffer9, D3DRTYPE_VERTEXBUFFER, D3DVERTEXBUFFER_DESC>;
using IndexBuffer = Buffer<IDirect3DIndexBuffer9, D3DRTYPE_INDEXBUFFER, D3DINDEXBUFFER_DESC>;
} // namespace dx11
