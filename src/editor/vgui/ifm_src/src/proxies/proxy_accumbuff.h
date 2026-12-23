#pragma once

#include <cstddef>

class IMaterial;
class IMaterialVar;
class ITexture;
class KeyValues;

// Isolated Win32 IMaterialProxy003 implementation for the accumulation pass.
namespace sfm_accumbuff {
constexpr char kInterfaceName[] = "accumbuff4sample_IMaterialProxy003";

template <typename Function, typename Object>
Function Method(Object* object, std::size_t byteOffset) {
    auto table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Function>(table[byteOffset / sizeof(void*)]);
}

struct BindData {
    ITexture* texture0;
    ITexture* texture1;
    float sampleWeight;
    bool clear;
};
static_assert(sizeof(void*) == 4, "The stock IFM proxy ABI is Win32 x86");
static_assert(offsetof(BindData, texture1) == 0x04);
static_assert(offsetof(BindData, sampleWeight) == 0x08);
static_assert(offsetof(BindData, clear) == 0x0c);
static_assert(sizeof(BindData) == 0x10);

class Proxy final {
public:
    virtual bool Init(IMaterial* material, KeyValues*) {
        if (!material) return false;
        using FindVar = IMaterialVar* (__thiscall*)(IMaterial*, const char*, bool*, bool);
        auto find = Method<FindVar>(material, 0x2c);
        bool found = false;
        texture0_ = find(material, "$TEXTURE0", &found, false);
        if (!found) return false;
        texture1_ = find(material, "$TEXTURE1", &found, false);
        if (!found) return false;
        weights_ = find(material, "$WEIGHTS", &found, false);
        return found;
    }

    virtual void OnBind(void* data) {
        if (!data || !texture0_ || !texture1_ || !weights_) return;
        const auto& params = *static_cast<const BindData*>(data);
        using SetTexture = void (__thiscall*)(IMaterialVar*, ITexture*);
        using SetVector = void (__thiscall*)(IMaterialVar*, float, float, float, float);
        Method<SetTexture>(texture0_, 0x38)(texture0_, params.texture0);
        Method<SetTexture>(texture1_, 0x38)(texture1_, params.texture1);
        const float weight = params.clear ? 0.0f : params.sampleWeight;
        const float previous = params.clear ? 0.0f : 1.0f - params.sampleWeight;
        Method<SetVector>(weights_, 0x24)(weights_, weight, previous, 0.0f, 0.0f);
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
static_assert(sizeof(Proxy) == 0x10);
} // namespace sfm_accumbuff
