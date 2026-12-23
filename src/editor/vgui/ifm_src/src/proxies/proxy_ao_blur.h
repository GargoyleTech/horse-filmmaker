#pragma once

#include <cstddef>

class IMaterial;
class IMaterialVar;
class ITexture;
class KeyValues;

// sfm_ao_blur_proxy_IMaterialProxy003: stock creator 0x10221f90, vtable 0x10ad7ef0.
namespace sfm_ao_blur {

constexpr char kInterfaceName[] = "sfm_ao_blur_proxy_IMaterialProxy003";

constexpr std::size_t kFindVar = 0x2c / sizeof(void*);
constexpr std::size_t kSetFloatValue = 0x0c / sizeof(void*);
constexpr std::size_t kSetTextureValue = 0x38 / sizeof(void*);
constexpr std::size_t kGetOwningMaterial = 0x60 / sizeof(void*);

template <typename Function, typename Object>
Function GetMethod(Object* object, std::size_t slot) {
    const auto* vtable = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Function>(vtable[slot]);
}

inline IMaterialVar* FindVar(IMaterial* material, const char* name, bool& found) {
    using Method = IMaterialVar* (__thiscall*)(IMaterial*, const char*, bool*, bool);
    return GetMethod<Method>(material, kFindVar)(material, name, &found, false);
}

struct AoBlurBindData {
    ITexture* frontNormalsDepth;
    ITexture* ambientOcclusion;
    float jitterSeed;
};

static_assert(offsetof(AoBlurBindData, ambientOcclusion) == 0x04);
static_assert(offsetof(AoBlurBindData, jitterSeed) == 0x08);
static_assert(sizeof(AoBlurBindData) == 0x0c);

class AoBlurMaterialProxy {
public:
    // IMaterialProxy003 slots 0–3, followed by the deleting destructor.
    virtual bool Init(IMaterial* material, KeyValues*) {
        if (!material) {
            return false;
        }

        bool found = false;
        frontNormalsDepth_ = FindVar(material, "$FRONTNDTEXTURE", found);
        if (!found) {
            return false;
        }
        ambientOcclusion_ = FindVar(material, "$AOTEXTURE", found);
        if (!found) {
            return false;
        }
        jitterSeed_ = FindVar(material, "$JITTERSEED", found);
        return found;
    }

    virtual void OnBind(void* data) {
        if (!data || !frontNormalsDepth_ || !ambientOcclusion_ || !jitterSeed_) {
            return;
        }

        const auto& bind = *static_cast<const AoBlurBindData*>(data);
        using SetTexture = void (__thiscall*)(IMaterialVar*, ITexture*);
        using SetFloat = void (__thiscall*)(IMaterialVar*, float);
        GetMethod<SetTexture>(frontNormalsDepth_, kSetTextureValue)(frontNormalsDepth_, bind.frontNormalsDepth);
        GetMethod<SetTexture>(ambientOcclusion_, kSetTextureValue)(ambientOcclusion_, bind.ambientOcclusion);
        GetMethod<SetFloat>(jitterSeed_, kSetFloatValue)(jitterSeed_, bind.jitterSeed);
    }

    virtual void Release() {
        delete this;
    }

    virtual IMaterial* GetMaterial() {
        if (!frontNormalsDepth_) {
            return nullptr;
        }

        using Method = IMaterial* (__thiscall*)(IMaterialVar*);
        return GetMethod<Method>(frontNormalsDepth_, kGetOwningMaterial)(frontNormalsDepth_);
    }

private:
    virtual ~AoBlurMaterialProxy() = default;

    IMaterialVar* frontNormalsDepth_ = nullptr;
    IMaterialVar* ambientOcclusion_ = nullptr;
    IMaterialVar* jitterSeed_ = nullptr;
};

static_assert(sizeof(AoBlurMaterialProxy) == 0x10);

} // namespace sfm_ao_blur
