#pragma once

#include <cstddef>

class IMaterial;
class IMaterialVar;
class ITexture;
class KeyValues;

namespace sfm_blur_x {

constexpr char kInterfaceName[] = "sfm_blurfilterx_proxy_IMaterialProxy003";
struct BindData {
    ITexture* baseTexture;
    float bloomWidth;
};
static_assert(offsetof(BindData, bloomWidth) == 4 && sizeof(BindData) == 8,
              "The stock proxy bind ABI is Win32 x86.");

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
        auto find = VTableMethod<FindVar>(material, 0x2c);
        bool found = false;
        baseTexture_ = find(material, "$BASETEXTURE", &found, false);
        if (!found) return false;
        found = false;
        bloomWidth_ = find(material, "$BLOOMWIDTH", &found, false);
        return found;
    }
    virtual void OnBind(void* data) {
        if (!baseTexture_ || !bloomWidth_ || !data) return;
        const auto& bind = *static_cast<const BindData*>(data);
        using SetTexture = void (__thiscall*)(IMaterialVar*, ITexture*);
        using SetFloat = void (__thiscall*)(IMaterialVar*, float);
        VTableMethod<SetTexture>(baseTexture_, 0x38)(baseTexture_, bind.baseTexture);
        VTableMethod<SetFloat>(bloomWidth_, 0x0c)(bloomWidth_, bind.bloomWidth);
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
    IMaterialVar* bloomWidth_ = nullptr;
};
static_assert(sizeof(MaterialProxy) == 12, "The stock proxy instance is 12 bytes on Win32.");

} // namespace sfm_blur_x
