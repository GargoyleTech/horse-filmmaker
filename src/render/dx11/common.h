#pragma once

#include <windows.h>
#include <d3d9.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace dx11 {
using Microsoft::WRL::ComPtr;

void log(const char *format, ...);
HRESULT failure(const char *operation, HRESULT hr);
#define DX_TRY(call) do { HRESULT result_ = (call); if (FAILED(result_)) return failure(#call, result_); } while (0)

template<class T> HRESULT retain(T *value, T **out) {
    if (!out) return E_POINTER;
    if (value) value->AddRef();
    *out = value;
    return S_OK;
}

// The renderer owns its children and drains them before destroying the device.
// Bindings hold references just like the Source command interface expects.
template<class Interface> class Object : public Interface {
    volatile LONG refs = 1;
public:
    virtual ~Object() = default;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        bool supported = iid == __uuidof(IUnknown) || iid == __uuidof(Interface);
        if constexpr (std::is_base_of_v<IDirect3DResource9, Interface>)
            supported |= iid == __uuidof(IDirect3DResource9);
        if constexpr (std::is_base_of_v<IDirect3DBaseTexture9, Interface>)
            supported |= iid == __uuidof(IDirect3DBaseTexture9);
        if (!supported) return E_NOINTERFACE;
        *out = static_cast<Interface *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG n = InterlockedDecrement(&refs);
        if (!n) destroy();
        return n;
    }
    virtual void destroy() { delete this; }
};

// The interface side records commands. Only the render thread, or a caller
// that has stopped it, may use the immediate context.
struct Device;
struct Renderer;
struct Owner {
    Device *device;
    ID3D11Device *gpu;
    ID3D11DeviceContext *ctx;
};
HRESULT parentDevice(Device *device, IDirect3DDevice9 **out);
// Commands already recorded may still name an object whose last reference is
// gone, so it is deleted in stream order.
void retire(Device *device, IUnknown *object, void (*destroy)(IUnknown *));

template<class Interface> struct Child : Object<Interface> {
    Owner owner;
    explicit Child(Owner o) : owner(o) {}
    HRESULT STDMETHODCALLTYPE GetDevice(IDirect3DDevice9 **out) override { return parentDevice(owner.device, out); }
    void destroy() override {
        retire(owner.device, this, [](IUnknown *p) { delete static_cast<Child *>(static_cast<Interface *>(p)); });
    }
};

template<class Interface, D3DRESOURCETYPE Type> struct Resource : Child<Interface> {
    using Child<Interface>::Child;
    DWORD priority = 0;
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, const void *, DWORD, DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, void *, DWORD *) override { return D3DERR_NOTFOUND; }
    HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID) override { return D3DERR_NOTFOUND; }
    DWORD STDMETHODCALLTYPE SetPriority(DWORD p) override { return std::exchange(priority, p); }
    DWORD STDMETHODCALLTYPE GetPriority() override { return priority; }
    void STDMETHODCALLTYPE PreLoad() override {}
    D3DRESOURCETYPE STDMETHODCALLTYPE GetType() override { return Type; }
};

// Keys are zero-initialized POD D3D state descriptions.
struct Bits {
    template<class T> size_t operator()(const T &value) const {
        auto data = reinterpret_cast<const uint8_t *>(&value);
        size_t h = 2166136261u;
        for (size_t i = 0; i < sizeof(T); ++i) h = (h ^ data[i]) * 16777619u;
        return h;
    }
    template<class T> bool operator()(const T &a, const T &b) const { return !memcmp(&a, &b, sizeof(T)); }
};

template<class Desc, class State> using Cache = std::unordered_map<Desc, ComPtr<State>, Bits, Bits>;

inline float asFloat(DWORD d) {
    float f;
    memcpy(&f, &d, sizeof(f));
    return f;
}

inline void unpack(DWORD rgba, float *out) {
    out[0] = ((rgba >> 16) & 255) / 255.f;
    out[1] = ((rgba >> 8) & 255) / 255.f;
    out[2] = (rgba & 255) / 255.f;
    out[3] = (rgba >> 24) / 255.f;
}
} // namespace dx11
