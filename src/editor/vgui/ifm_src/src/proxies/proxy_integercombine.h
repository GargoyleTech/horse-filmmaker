#pragma once

#include <cstddef>
#include <cstdint>

class IMaterial;
class IMaterialVar;
class ITexture;
class KeyValues;

namespace sfm_integercombine {

constexpr char kInterfaceName[] = "sfm_integercombine_proxy_IMaterialProxy003";

// Stock reads the flag as one byte; padding is not read.
struct BindData {
    ITexture* originalTexture;
    ITexture* blurredTexture;
    float bloomAmount;
    std::uint8_t isFloat;
};
static_assert(offsetof(BindData, blurredTexture) == 0x04, "Win32 payload");
static_assert(offsetof(BindData, bloomAmount) == 0x08, "Win32 payload");
static_assert(offsetof(BindData, isFloat) == 0x0c, "Win32 payload");
static_assert(sizeof(BindData) == 0x10, "Win32 payload");

template <typename Method, typename Object>
Method VTableMethod(Object* object, std::size_t offset) {
    auto table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Method>(table[offset / sizeof(void*)]);
}

class MaterialProxy {
public:
    virtual bool Init(IMaterial* material, KeyValues*) {
        if (!material) return false; // Defensive extension; stock assumes non-null.
        using Find = IMaterialVar* (__thiscall*)(IMaterial*, const char*, bool*, bool);
        auto find = VTableMethod<Find>(material, 0x2c);
        bool found = false;
        original_ = find(material, "$ORIGINALTEXTURE", &found, false);
        if (!found) return false;
        blurred_ = find(material, "$BLURREDTEXTURE", &found, false);
        if (!found) return false;
        bloom_ = find(material, "$BLOOMAMOUNT", &found, false);
        if (!found) return false;
        isFloat_ = find(material, "$ISFLOAT", &found, false);
        return found;
    }

    virtual void OnBind(void* data) {
        if (!data || !original_ || !blurred_ || !bloom_ || !isFloat_) return;
        const auto& bind = *static_cast<const BindData*>(data);
        using SetTexture = void (__thiscall*)(IMaterialVar*, ITexture*);
        using SetVector4 = void (__thiscall*)(IMaterialVar*, float, float, float, float);
        using SetInt = void (__thiscall*)(IMaterialVar*, int);
        VTableMethod<SetTexture>(original_, 0x38)(original_, bind.originalTexture);
        VTableMethod<SetTexture>(blurred_, 0x38)(blurred_, bind.blurredTexture);
        VTableMethod<SetVector4>(bloom_, 0x24)(bloom_, bind.bloomAmount, 0.0f, 0.0f, 0.0f);
        VTableMethod<SetInt>(isFloat_, 0x10)(isFloat_, bind.isFloat != 0);
    }

    virtual void Release() { delete this; }
    virtual IMaterial* GetMaterial() {
        if (!original_) return nullptr;
        using GetOwner = IMaterial* (__thiscall*)(IMaterialVar*);
        return VTableMethod<GetOwner>(original_, 0x60)(original_);
    }

private:
    virtual ~MaterialProxy() = default;
    IMaterialVar* original_ = nullptr;
    IMaterialVar* blurred_ = nullptr;
    IMaterialVar* bloom_ = nullptr;
    IMaterialVar* isFloat_ = nullptr;
};
static_assert(sizeof(MaterialProxy) == 0x14, "Win32 proxy ABI");

} // namespace sfm_integercombine
