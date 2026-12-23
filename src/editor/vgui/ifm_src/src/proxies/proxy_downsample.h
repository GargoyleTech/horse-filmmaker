#pragma once

#include <cstddef>

class IMaterial;
class IMaterialVar;
class ITexture;
class KeyValues;

namespace sfm_downsample {

constexpr char kInterfaceName[] = "sfm_downsample_proxy_IMaterialProxy003";

struct BindData {
    ITexture* baseTexture;
};
static_assert(sizeof(BindData) == 4, "The stock proxy ABI is Win32 x86.");

template <typename Method, typename Object>
Method VTableMethod(Object* object, std::size_t byteOffset) {
    auto table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Method>(table[byteOffset / sizeof(void*)]);
}

class MaterialProxy {
public:
    virtual bool Init(IMaterial* material, KeyValues*) {
        if (!material) return false;
        using FindVar = IMaterialVar* (__thiscall*)(IMaterial*, const char*, bool*, bool);
        bool found = false;
        baseTexture_ = VTableMethod<FindVar>(material, 0x2c)(material, "$BASETEXTURE", &found, false);
        return found;
    }

    virtual void OnBind(void* data) {
        if (!baseTexture_ || !data) return;
        using SetTexture = void (__thiscall*)(IMaterialVar*, ITexture*);
        VTableMethod<SetTexture>(baseTexture_, 0x38)(baseTexture_, static_cast<BindData*>(data)->baseTexture);
    }

    virtual void Release() { delete this; }

    virtual IMaterial* GetMaterial() {
        if (!baseTexture_) return nullptr;
        using GetOwner = IMaterial* (__thiscall*)(IMaterialVar*);
        return VTableMethod<GetOwner>(baseTexture_, 0x60)(baseTexture_);
    }

private:
    virtual ~MaterialProxy() = default;
    IMaterialVar* baseTexture_ = nullptr;
};
static_assert(sizeof(MaterialProxy) == 8, "The stock proxy instance is 8 bytes on Win32.");

} // namespace sfm_downsample
