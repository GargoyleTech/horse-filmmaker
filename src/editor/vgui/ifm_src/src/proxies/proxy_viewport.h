#pragma once

#include <cstddef>
#include <new>

class IMaterial;
class IMaterialVar;
class ITexture;
class KeyValues;

namespace sfm_viewport_proxy {

template <typename Function, typename Object>
Function Method(Object* object, std::size_t byteOffset) {
    const auto* vtable = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Function>(vtable[byteOffset / sizeof(void*)]);
}

class Proxy {
public:
    virtual bool Init(IMaterial* material, KeyValues*) {
        using Find = IMaterialVar* (__thiscall*)(IMaterial*, const char*, bool*, bool);
        auto find = Method<Find>(material, 0x2c);
        bool found = false;
        texture0_ = find(material, "$TEXTURE0", &found, false);
        if (!found) return false;
        texture1_ = find(material, "$TEXTURE1", &found, false);
        if (!found) return false;
        weights_ = find(material, "$WEIGHTS", &found, false);
        return found;
    }

    virtual void OnBind(void* data) {
        if (!texture0_ || !texture1_) return;
        using SetTexture = void (__thiscall*)(IMaterialVar*, ITexture*);
        Method<SetTexture>(texture0_, 0x38)(texture0_, static_cast<ITexture*>(data));
        Method<SetTexture>(texture1_, 0x38)(texture1_, static_cast<ITexture*>(data));
        using SetVector = void (__thiscall*)(IMaterialVar*, float, float, float, float);
        Method<SetVector>(weights_, 0x24)(weights_, 1.0f, 0.0f, 0.0f, 0.0f);
    }

    virtual void Release() { delete this; }

    virtual IMaterial* GetMaterial() {
        if (!weights_) return nullptr;
        using GetOwner = IMaterial* (__thiscall*)(IMaterialVar*);
        return Method<GetOwner>(weights_, 0x60)(weights_);
    }

private:
    virtual ~Proxy() = default;
    IMaterialVar* texture0_ = nullptr;
    IMaterialVar* texture1_ = nullptr;
    IMaterialVar* weights_ = nullptr;
};

static_assert(sizeof(Proxy) == 0x10, "viewport proxy requires x86");
inline void* Create() { return new (std::nothrow) Proxy; }

} // namespace sfm_viewport_proxy
