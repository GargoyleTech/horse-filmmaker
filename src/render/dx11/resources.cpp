#include "device.h"

namespace dx11 {
static Format storage(D3DFORMAT f) {
    using F = DXGI_FORMAT;
    const F none = DXGI_FORMAT_UNKNOWN;
    auto simple = [none](F typed, UINT bytes) { return Format{typed,typed,none,none,bytes}; };
    switch (f) {
    case D3DFMT_A8R8G8B8: return { DXGI_FORMAT_B8G8R8A8_TYPELESS, DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB };
    case D3DFMT_X8R8G8B8: return { DXGI_FORMAT_B8G8R8X8_TYPELESS, DXGI_FORMAT_B8G8R8X8_UNORM, DXGI_FORMAT_B8G8R8X8_UNORM_SRGB };
    case D3DFMT_R8G8B8: case D3DFMT_L8: case D3DFMT_A8L8:
    case D3DFMT_A8B8G8R8: case D3DFMT_X8B8G8R8:
        return { DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
                 none, f==D3DFMT_L8 ? 1u : f==D3DFMT_A8L8 ? 2u : f==D3DFMT_R8G8B8 ? 3u : 4u };
    case D3DFMT_A2B10G10R10: return simple(DXGI_FORMAT_R10G10B10A2_UNORM,4);
    case D3DFMT_A8: return simple(DXGI_FORMAT_A8_UNORM,1);
    case D3DFMT_R5G6B5: return simple(DXGI_FORMAT_B5G6R5_UNORM,2);
    case D3DFMT_A1R5G5B5: case D3DFMT_X1R5G5B5: return simple(DXGI_FORMAT_B5G5R5A1_UNORM,2);
    case D3DFMT_A4R4G4B4: return simple(DXGI_FORMAT_B4G4R4A4_UNORM,2);
    case D3DFMT_Q8W8V8U8: return simple(DXGI_FORMAT_R8G8B8A8_SNORM,4);
    case D3DFMT_V8U8: return simple(DXGI_FORMAT_R8G8_SNORM,2);
    case D3DFMT_Q16W16V16U16: return simple(DXGI_FORMAT_R16G16B16A16_SNORM,8);
    case D3DFMT_A16B16G16R16: return simple(DXGI_FORMAT_R16G16B16A16_UNORM,8);
    case D3DFMT_A16B16G16R16F: return simple(DXGI_FORMAT_R16G16B16A16_FLOAT,8);
    case D3DFMT_A32B32G32R32F: return simple(DXGI_FORMAT_R32G32B32A32_FLOAT,16);
    case D3DFMT_R32F: return simple(DXGI_FORMAT_R32_FLOAT,4);
    case D3DFMT_R16F: return simple(DXGI_FORMAT_R16_FLOAT,2);
    case D3DFMT_G16R16F: return simple(DXGI_FORMAT_R16G16_FLOAT,4);
    case D3DFMT_G32R32F: return simple(DXGI_FORMAT_R32G32_FLOAT,8);
    case D3DFMT_DXT1: return {DXGI_FORMAT_BC1_TYPELESS,DXGI_FORMAT_BC1_UNORM,DXGI_FORMAT_BC1_UNORM_SRGB,none,8,4};
    case D3DFMT_DXT2: case D3DFMT_DXT3:
        return {DXGI_FORMAT_BC2_TYPELESS,DXGI_FORMAT_BC2_UNORM,DXGI_FORMAT_BC2_UNORM_SRGB,none,16,4};
    case D3DFMT_DXT4: case D3DFMT_DXT5:
        return {DXGI_FORMAT_BC3_TYPELESS,DXGI_FORMAT_BC3_UNORM,DXGI_FORMAT_BC3_UNORM_SRGB,none,16,4};
    case MAKEFOURCC('A','T','I','1'): return {DXGI_FORMAT_BC4_UNORM,DXGI_FORMAT_BC4_UNORM,none,none,8,4};
    case MAKEFOURCC('A','T','I','2'): return {DXGI_FORMAT_BC5_UNORM,DXGI_FORMAT_BC5_UNORM,none,none,16,4};
    case D3DFMT_D16: case D3DFMT_D16_LOCKABLE:
        return {DXGI_FORMAT_R16_TYPELESS,DXGI_FORMAT_R16_UNORM,none,DXGI_FORMAT_D16_UNORM,2};
    case D3DFMT_D24S8: case D3DFMT_D24X8: case INTZ:
        return {DXGI_FORMAT_R24G8_TYPELESS,DXGI_FORMAT_R24_UNORM_X8_TYPELESS,none,DXGI_FORMAT_D24_UNORM_S8_UINT};
    case NullTarget: return simple(DXGI_FORMAT_R8_UNORM,1);
    default: return {};
    }
}

Image::Image(Owner o, UINT w, UINT h, UINT d, UINT mips, UINT faces, D3DFORMAT fmt,
             DWORD usage, D3DPOOL pool, D3DMULTISAMPLE_TYPE ms)
    : owner(o), desc{fmt,D3DRTYPE_SURFACE,usage,pool,ms,0,w,h}, levels(mips), layers(faces),
      depth(d), format(storage(fmt)) {
    if (!levels) {
        levels = 1;
        for (UINT v = std::max({w,h,d}); v>1; v>>=1) ++levels;
    }
}

HRESULT Image::init() {
    if (!format.resource) {
        log("Unsupported texture format %08x (%ux%u)",desc.Format,desc.Width,desc.Height);
        return D3DERR_NOTAVAILABLE;
    }
    const bool cpu = this->cpu();
    bool rt = (desc.Usage & D3DUSAGE_RENDERTARGET) != 0;
    autoMips = !cpu && levels>1 && (desc.Usage & D3DUSAGE_AUTOGENMIPMAP);
    UINT bind = D3D11_BIND_SHADER_RESOURCE;
    if (format.depth) bind |= D3D11_BIND_DEPTH_STENCIL;
    else if (rt || autoMips) bind |= D3D11_BIND_RENDER_TARGET;
    UINT misc = autoMips ? D3D11_RESOURCE_MISC_GENERATE_MIPS : 0;
    if (layers == 6 && !cpu) misc |= D3D11_RESOURCE_MISC_TEXTURECUBE;
    auto usage = cpu ? D3D11_USAGE_STAGING : D3D11_USAGE_DEFAULT;
    UINT access = cpu ? D3D11_CPU_ACCESS_READ | D3D11_CPU_ACCESS_WRITE : 0;
    if (cpu) bind = 0;
    HRESULT hr;
    if (depth) {
        D3D11_TEXTURE3D_DESC d{desc.Width,desc.Height,depth,levels,format.resource,usage,bind,access,misc};
        ComPtr<ID3D11Texture3D> tex;
        hr = owner.gpu->CreateTexture3D(&d,nullptr,&tex);
        gpu = tex;
    } else {
        D3D11_TEXTURE2D_DESC d{desc.Width,desc.Height,levels,layers,format.resource,{samples(),0},usage,bind,access,misc};
        ComPtr<ID3D11Texture2D> tex;
        hr = owner.gpu->CreateTexture2D(&d,nullptr,&tex);
        gpu = tex;
    }
    if (FAILED(hr)) log("Texture %ux%ux%u format=%08x levels=%u usage=%x pool=%d failed %08x",
                        desc.Width,desc.Height,depth,desc.Format,levels,desc.Usage,desc.Pool,hr);
    if (cpu) staging = gpu;
    return hr;
}

void Image::exchange(Image &other) {
    std::swap(gpu,other.gpu);
    std::swap(format,other.format);
    std::swap(targets,other.targets);
    for (int i=0;i<2;++i) std::swap(views[i],other.views[i]);
}

D3DSURFACE_DESC Image::describe(UINT index) const {
    auto d = desc;
    d.Width = std::max(1u,d.Width >> (index % levels));
    d.Height = std::max(1u,d.Height >> (index % levels));
    return d;
}

ID3D11ShaderResourceView *Image::srv(ID3D11DeviceContext *ctx, bool srgb) {
    if (!format.srgb) srgb = false;
    auto &view = views[srgb];
    if (!view) {
        D3D11_SHADER_RESOURCE_VIEW_DESC d{};
        d.Format = srgb ? format.srgb : format.linear;
        d.ViewDimension = depth ? D3D11_SRV_DIMENSION_TEXTURE3D : layers==6 ? D3D11_SRV_DIMENSION_TEXTURECUBE :
                          samples()>1 ? D3D11_SRV_DIMENSION_TEXTURE2DMS : D3D11_SRV_DIMENSION_TEXTURE2D;
        if (samples()==1) d.Texture2D.MipLevels = levels;
        HRESULT hr = owner.gpu->CreateShaderResourceView(gpu.Get(),&d,&view);
        if (FAILED(hr)) failure("CreateShaderResourceView",hr);
    }
    if (dirty && autoMips && view) {
        ctx->GenerateMips(view.Get());
        dirty = false;
    }
    return view.Get();
}

void Image::generate(ID3D11DeviceContext *ctx) {
    if (autoMips) {
        dirty = true;
        srv(ctx,false);
    }
}

// Views belong to the image. Source asks for a new surface object each time
// it selects a texture level as the target.
ID3D11RenderTargetView *Image::rtv(UINT index, bool srgb) {
    if (!format.srgb) srgb = false;
    if (targets.empty()) targets.resize(size_t(levels)*layers*2);
    auto &view = targets[index*2+srgb];
    if (!view) {
        D3D11_RENDER_TARGET_VIEW_DESC d{};
        d.Format = srgb ? format.srgb : format.linear;
        if (layers > 1) {
            d.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
            d.Texture2DArray = {index % levels, index / levels, 1};
        } else {
            d.ViewDimension = samples()>1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
            d.Texture2D.MipSlice = index;
        }
        HRESULT hr = owner.gpu->CreateRenderTargetView(gpu.Get(), &d, &view);
        if (FAILED(hr)) failure("CreateRenderTargetView",hr);
    }
    return view.Get();
}

ID3D11DepthStencilView *Image::dsv(UINT index, UINT width, UINT height, D3DMULTISAMPLE_TYPE ms) {
    // Source reuses the full-size default depth surface for reduced-size
    // passes. D3D11 requires identical attachment dimensions. Keep a matching
    // surface per size for those passes, including their clears and stencil.
    const auto own=describe(index);
    if (width!=own.Width || height!=own.Height || ms!=own.MultiSampleType) {
        UINT64 key=UINT64(width)<<32 | UINT64(height)<<8 | ms;
        auto &view=smallerDepth[key];
        if (!view) {
            D3D11_TEXTURE2D_DESC d{width,height,1,1,format.depth,
                {std::max(1u,UINT(ms)),0},D3D11_USAGE_DEFAULT,D3D11_BIND_DEPTH_STENCIL};
            ComPtr<ID3D11Texture2D> texture;
            HRESULT hr=owner.gpu->CreateTexture2D(&d,nullptr,&texture);
            if (SUCCEEDED(hr)) hr=owner.gpu->CreateDepthStencilView(texture.Get(),nullptr,&view);
            if (FAILED(hr)) failure("Create reduced depth surface",hr);
        }
        return view.Get();
    }
    if (depths.empty()) depths.resize(size_t(levels)*layers);
    auto &view=depths[index];
    if (!view) {
        D3D11_DEPTH_STENCIL_VIEW_DESC d{};
        d.Format = format.depth;
        d.ViewDimension = samples()>1 ? D3D11_DSV_DIMENSION_TEXTURE2DMS : D3D11_DSV_DIMENSION_TEXTURE2D;
        d.Texture2D.MipSlice = index;
        HRESULT hr = owner.gpu->CreateDepthStencilView(gpu.Get(), &d, &view);
        if (FAILED(hr)) failure("CreateDepthStencilView",hr);
    }
    return view.Get();
}

// Issue the GPU copy for a readback when the source is complete. The map can
// then be polled while later work is already running.
HRESULT Image::stage(ID3D11DeviceContext *ctx) {
    if (queued || staging == gpu) return S_OK;
    if (depth || samples()>1) return D3DERR_INVALIDCALL;
    if (!staging) {
        D3D11_TEXTURE2D_DESC d{desc.Width,desc.Height,levels,layers,format.resource,{1,0},D3D11_USAGE_STAGING,
                               0,D3D11_CPU_ACCESS_READ,0};
        ComPtr<ID3D11Texture2D> tex;
        DX_TRY(owner.gpu->CreateTexture2D(&d,nullptr,&tex));
        staging = tex;
    }
    ctx->CopyResource(staging.Get(),gpu.Get());
    queued = true;
    return S_OK;
}

void Image::publish(UINT serial) {
    completed.store(serial,std::memory_order_release);
    WakeByAddressAll(&completed);
}

HRESULT Image::lock2D(UINT index, D3DLOCKED_RECT *data, const RECT *area, DWORD flags) {
    if (!data) return D3DERR_INVALIDCALL;
    D3DBOX bounds{};
    if (area) bounds = {UINT(area->left),UINT(area->top),UINT(area->right),UINT(area->bottom),0,1};
    D3DLOCKED_BOX result{};
    HRESULT hr = lock(index,&result,area ? &bounds : nullptr,flags);
    if (SUCCEEDED(hr)) *data = {result.RowPitch,result.pBits};
    return hr;
}

// Oversized blocks travel in their own allocation instead of the ring.
static uint8_t *carry(Stream &stream, size_t bytes, std::shared_ptr<std::vector<uint8_t>> &heap) {
    if (bytes <= Stream::LargePayload) return nullptr;
    heap = std::make_shared<std::vector<uint8_t>>(bytes);
    return heap->data();
}

void Image::markDirty() {
    if (autoMips) owner.device->push([this](Renderer &r) { r.touched(*this); });
}
void Image::requestMips() {
    if (autoMips) owner.device->push([this](Renderer &r) { generate(r.ctx.Get()); });
}

HRESULT Image::lock(UINT index, D3DLOCKED_BOX *data, const D3DBOX *area, DWORD flags) {
    if (index >= levels*layers || locked != UINT_MAX || !data) return D3DERR_INVALIDCALL;
    auto d = describe(index);
    UINT z = std::max(1u,depth >> (index%levels));
    box = {0,0,0,d.Width,d.Height,z};
    if (area) box = {area->Left,area->Top,area->Front,area->Right,area->Bottom,area->Back};
    if (box.left >= box.right || box.top >= box.bottom || box.front >= box.back ||
        box.right > d.Width || box.bottom > d.Height || box.back > z) return D3DERR_INVALIDCALL;
    const UINT b = format.block;
    const bool readOnly = (flags & D3DLOCK_READONLY) != 0;
    if (flags & D3DLOCK_DISCARD) uploadStale=false;
    streamed = readOnly && requested && !index && !expanded();
    if (streamed) {
        // The render thread maps finished copies by itself, so film frames
        // can be polled without stopping it.
        auto &stream = owner.device->stream;
        auto &awaited = owner.device->render.awaited;
        UINT seen;
        while ((seen = completed.load(std::memory_order_acquire)) != requested) {
            if (flags & D3DLOCK_DONOTWAIT) { stream.ask(); return D3DERR_WASSTILLDRAWING; }
            // Without this the render thread sleeps between two looks at the
            // GPU, and the shortest sleep can take a 15.6 ms timer tick.
            awaited = true;
            stream.ask();
            WaitOnAddress(&completed,&seen,sizeof(seen),1);
        }
        awaited = false;
        if (!stagedData.pData) { requested=0; return D3DERR_DRIVERINTERNALERROR; }
        *data = {int(stagedData.RowPitch),int(stagedData.DepthPitch),static_cast<uint8_t *>(stagedData.pData) +
                 (box.top/b)*stagedData.RowPitch + (box.left/b)*format.bytes};
        locked = index;
        return S_OK;
    }
    mapped = readOnly || cpu();
    expandedWrite = {};
    if (mapped || uploadStale) {
        Direct direct(owner.device->stream,owner.device->render);
        DX_TRY(stage(owner.ctx));
        D3D11_MAPPED_SUBRESOURCE m{};
        HRESULT hr = owner.ctx->Map(staging.Get(),index,(readOnly || uploadStale) ? D3D11_MAP_READ : D3D11_MAP_READ_WRITE,
            (flags & D3DLOCK_DONOTWAIT) ? D3D11_MAP_FLAG_DO_NOT_WAIT : 0,&m);
        if (hr == DXGI_ERROR_WAS_STILL_DRAWING) return D3DERR_WASSTILLDRAWING;
        if (FAILED(hr)) return failure("Map texture",hr);
        if (uploadStale) {
            // An UpdateSurface or GPU copy bypassed the CPU lightmap page.
            // Refresh it lazily, only when the caller actually locks it.
            const UINT row = d.Width*format.bytes;
            pixels.resize(size_t(row)*d.Height);
            for (UINT y=0;y<d.Height;++y)
                memcpy(pixels.data()+y*row,static_cast<uint8_t *>(m.pData)+y*m.RowPitch,row);
            uploadStale=false;
            if (!mapped) owner.ctx->Unmap(staging.Get(),index);
        }
        if (mapped && expanded()) {
            // The staging texture has RGBA texels. Source expects its original
            // L, LA or BGR bytes, with the same layout as an ordinary upload.
            pitch=(box.right-box.left)*format.bytes;
            slice=pitch*(box.bottom-box.top);
            pixels.resize(size_t(slice)*(box.back-box.front));
            m.pData=static_cast<uint8_t *>(m.pData)+box.front*m.DepthPitch+box.top*m.RowPitch+box.left*4;
            for (UINT k=0;k<box.back-box.front;++k) {
                for (UINT y=0;y<box.bottom-box.top;++y) {
                    auto in=static_cast<uint8_t *>(m.pData)+k*m.DepthPitch+y*m.RowPitch;
                    auto out=pixels.data()+k*slice+y*pitch;
                    for (UINT x=0;x<box.right-box.left;++x,in+=4,out+=format.bytes) {
                        out[0]=in[0];
                        if (format.bytes==2) out[1]=in[3];
                        if (format.bytes==3) { out[0]=in[2]; out[1]=in[1]; out[2]=in[0]; }
                    }
                }
            }
            if (!readOnly) expandedWrite=m;
            *data={int(pitch),int(slice),pixels.data()};
        } else if (mapped) {
            *data = {int(m.RowPitch),int(m.DepthPitch),static_cast<uint8_t *>(m.pData) +
                     box.front*m.DepthPitch + (box.top/b)*m.RowPitch + (box.left/b)*format.bytes};
        }
        if (mapped) {
            locked=index;
            return S_OK;
        }
    }
    if (keepUpload()) {
        // A non-discard LockRect can cover the entire lightmap page while
        // the caller touches only the few texels affected by a moving light.
        pitch=d.Width*format.bytes;
        slice=pitch*d.Height;
        pixels.resize(slice);
        *data={int(pitch),int(slice),pixels.data()+box.top*pitch+box.left*format.bytes};
    } else {
        pitch = ((box.right-box.left+b-1)/b)*format.bytes;
        slice = pitch*((box.bottom-box.top+b-1)/b);
        pixels.resize(size_t(slice)*(box.back-box.front));
        *data = {int(pitch),int(slice),pixels.data()};
    }
    locked = index;
    return S_OK;
}

HRESULT Image::unlock(UINT index) {
    if (locked == UINT_MAX || locked != index) return D3DERR_INVALIDCALL;
    locked = UINT_MAX;
    auto &device = *owner.device;
    if (streamed) {
        streamed = false;
        requested = 0;
        device.push([self=shared_from_this()](Renderer &r) {
            if (!self->stagedData.pData) return;
            r.ctx->Unmap(self->staging.Get(),0);
            self->stagedData={};
        });
        return S_OK;
    }
    if (expanded() && (!mapped || expandedWrite.pData)) {
        size_t count = pixels.size()/format.bytes;
        pixels.resize(count*4);
        for (size_t i = count; i-- > 0;) {
            auto in = pixels.data()+i*format.bytes;
            uint8_t r = in[0], g = r, b = r, a = 255;
            if (format.bytes==2) a = in[1];
            if (format.bytes==3) { r = in[2]; g = in[1]; }
            auto out = pixels.data()+4*i;
            out[0]=r; out[1]=g; out[2]=b; out[3]=a;
        }
        pitch = (box.right-box.left)*4;
        slice = pitch*(box.bottom-box.top);
    }
    if (mapped) {
        Direct direct(device.stream,device.render);
        queued = false;
        if (expandedWrite.pData) {
            for (UINT k=0;k<box.back-box.front;++k) {
                auto dest=static_cast<uint8_t *>(expandedWrite.pData)+k*expandedWrite.DepthPitch;
                for (UINT y=0;y<box.bottom-box.top;++y)
                    memcpy(dest+y*expandedWrite.RowPitch,pixels.data()+k*slice+y*pitch,pitch);
            }
        }
        owner.ctx->Unmap(staging.Get(),index);
        if (expanded()) std::vector<uint8_t>().swap(pixels);
        return S_OK;
    }
    auto d = describe(index);
    bool full = !box.left && !box.top && !box.front && box.right==d.Width && box.bottom==d.Height &&
                box.back==std::max(1u,depth >> (index%levels));
    if (!keepUpload()) {
        const size_t bytes=pixels.size();
        device.stream.record(0,[=,pitch=pitch,slice=slice,box=box,data=std::move(pixels)](Renderer &r,uint8_t *) {
            r.upload(*this,index,full ? nullptr : &box,data.data(),pitch,slice);
        });
        pixels = {};
        device.uploaded(bytes);
        return S_OK;
    }
    const UINT row=(box.right-box.left)*format.bytes, rows=box.bottom-box.top;
    std::shared_ptr<std::vector<uint8_t>> heap;
    auto large=carry(device.stream,size_t(row)*rows,heap);
    auto out=device.stream.record(large ? 0 : size_t(row)*rows,[=,box=box](Renderer &r,uint8_t *data) {
        r.upload(*this,index,full ? nullptr : &box,heap ? heap->data() : data,row,row*rows);
    });
    if (large) out=large;
    for (UINT y=0;y<rows;++y) memcpy(out+size_t(y)*row,pixels.data()+(box.top+y)*pitch+box.left*format.bytes,row);
    if (large) device.uploaded(size_t(row)*rows);
    return S_OK;
}

template<class T, D3DRESOURCETYPE Type, class Desc>
HRESULT Buffer<T,Type,Desc>::init() {
    // Static meshes may be relocked for reads or partial edits, including
    // index remapping. Dynamic streams normally use discard/no-overwrite.
    const bool dynamic = storage.dynamic = (desc.Usage & D3DUSAGE_DYNAMIC) && (desc.Usage & D3DUSAGE_WRITEONLY);
    D3D11_BUFFER_DESC d{};
    d.ByteWidth = desc.Size;
    d.BindFlags = Type == D3DRTYPE_VERTEXBUFFER ? D3D11_BIND_VERTEX_BUFFER : D3D11_BIND_INDEX_BUFFER;
    d.Usage = dynamic ? D3D11_USAGE_DYNAMIC : D3D11_USAGE_DEFAULT;
    d.CPUAccessFlags = dynamic ? D3D11_CPU_ACCESS_WRITE : 0;
    DX_TRY(owner.gpu->CreateBuffer(&d,nullptr,&storage.gpu));
    storage.now = storage.gpu.Get();
    if (!dynamic) shadow.resize(desc.Size);
    return S_OK;
}

template<class T, D3DRESOURCETYPE Type, class Desc>
HRESULT Buffer<T,Type,Desc>::Lock(UINT start, UINT size, void **out, DWORD flags) {
    if (mapped || start >= desc.Size || size > desc.Size-start || !out) return D3DERR_INVALIDCALL;
    if (!size) size = desc.Size-start;
    offset = start;
    bytes = size;
    reading = (flags & D3DLOCK_READONLY) != 0;
    discard = (flags & D3DLOCK_DISCARD) != 0;
    if (storage.dynamic) {
        if (reading) return D3DERR_INVALIDCALL;
        if (bytes <= Stream::LargePayload) data = owner.device->stream.payload(bytes,&position);
        else {
            large.resize(bytes);
            data = large.data();
        }
    } else data = shadow.data()+offset;
    *out = data;
    mapped = true;
    return S_OK;
}

// The spare for the next discard is made here, because a range can still be
// given up on this side if there is no memory for it.
void Storage::discarding(Device &device) {
    auto &stream=device.stream;
    const UINT open=stream.range();
    if (!open) return;
    if (counted!=open) { counted=open; discards=0; }
    if (++discards<=made) return;
    D3D11_BUFFER_DESC d{};
    gpu->GetDesc(&d);
    ComPtr<ID3D11Buffer> spare;
    if (FAILED(device.render.gpu->CreateBuffer(&d,nullptr,&spare))) { stream.breakRange(); return; }
    ++made;
    stream.record(0,[this,spare](Renderer &r,uint8_t *) { if (r.range.run!=Range::Second) spares.push_back(spare); });
}

template<class T, D3DRESOURCETYPE Type, class Desc>
HRESULT Buffer<T,Type,Desc>::Unlock() {
    if (!mapped) return D3DERR_INVALIDCALL;
    mapped = false;
    if (!storage.dynamic && reading) return S_OK;
    auto &stream = owner.device->stream;
    auto buffer = &storage;
    if (storage.dynamic && discard) storage.discarding(*owner.device);
    if (storage.dynamic && large.empty() && stream.retained(position)) {
        stream.record(0,[buffer,offset=offset,bytes=bytes,discard=discard,data=data](Renderer &r,uint8_t *) {
            r.updateBuffer(*buffer,offset,bytes,discard,data);
        });
        return S_OK;
    }
    for (UINT at=0; at<bytes;) {
        const UINT n=std::min(bytes-at,UINT(Stream::LargePayload));
        auto out=stream.record(n,[buffer,offset=offset+at,n,discard=discard && !at](Renderer &r,uint8_t *p) {
            r.updateBuffer(*buffer,offset,n,discard,p);
        });
        memcpy(out,data+at,n);
        at+=n;
    }
    std::vector<uint8_t>().swap(large);
    return S_OK;
}

template struct Buffer<IDirect3DVertexBuffer9,D3DRTYPE_VERTEXBUFFER,D3DVERTEXBUFFER_DESC>;
template struct Buffer<IDirect3DIndexBuffer9,D3DRTYPE_INDEXBUFFER,D3DINDEXBUFFER_DESC>;
} // namespace dx11
