#pragma once

#include <cstddef>
#include <cstdint>

class IMaterial;
class IMaterialVar;
class ITexture;
class KeyValues;

// Stock IFM x86 CAmbientOcclusionMaterialProxy, vtable 0x10ad7e6c.
namespace sfm_ambientocclusion {
constexpr char kInterfaceName[] = "sfm_ambientocclusion_proxy_IMaterialProxy003";

template <typename Function, typename Object>
Function Method(Object* object, std::size_t byteOffset) {
    auto table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Function>(table[byteOffset / sizeof(void*)]);
}

struct BindData {
    ITexture* frontNormalsDepth;
    float jitterSeed;
    float eyePosZNear[4];
    float eyeDir[4];
    float farZ;
    float bias;
    float strength;
    float radius;
    float viewProjection[16];
    std::int32_t aoMode;
};
static_assert(sizeof(void*) == 4, "The stock IFM proxy ABI is Win32 x86");
static_assert(offsetof(BindData, jitterSeed) == 0x04);
static_assert(offsetof(BindData, eyePosZNear) == 0x08);
static_assert(offsetof(BindData, eyeDir) == 0x18);
static_assert(offsetof(BindData, farZ) == 0x28);
static_assert(offsetof(BindData, radius) == 0x34);
static_assert(offsetof(BindData, viewProjection) == 0x38);
static_assert(offsetof(BindData, aoMode) == 0x78);
static_assert(sizeof(BindData) == 0x7c);

class Proxy final {
public:
    virtual bool Init(IMaterial* material, KeyValues*) {
        if (!material) return false;
        using FindVar = IMaterialVar* (__thiscall*)(IMaterial*, const char*, bool*, bool);
        static const char* const names[] = {
            "$FRONTNDTEXTURE", "$JITTERSEED", "$EYEPOSZNEAR", "$EYEDIR",
            "$FARZ", "$BIAS", "$STRENGTH", "$RADIUS", "$VIEWPROJ", "$AOMODE"
        };
        const auto find = Method<FindVar>(material, 0x2c);
        for (std::size_t i = 0; i < 10; ++i) {
            bool found = false;
            vars_[i] = find(material, names[i], &found, false);
            if (!found) return false;
        }
        return true;
    }

    virtual void OnBind(void* data) {
        if (!data) return;
        for (auto* var : vars_) if (!var) return;
        const auto& p = *static_cast<const BindData*>(data);
        using SetTexture = void (__thiscall*)(IMaterialVar*, ITexture*);
        using SetFloat = void (__thiscall*)(IMaterialVar*, float);
        using SetVector = void (__thiscall*)(IMaterialVar*, const float*, int);
        using SetMatrix = void (__thiscall*)(IMaterialVar*, const float*);
        using SetInt = void (__thiscall*)(IMaterialVar*, int);
        Method<SetTexture>(vars_[0], 0x38)(vars_[0], p.frontNormalsDepth);
        Method<SetFloat>(vars_[1], 0x0c)(vars_[1], p.jitterSeed);
        Method<SetVector>(vars_[2], 0x30)(vars_[2], p.eyePosZNear, 4);
        Method<SetVector>(vars_[3], 0x30)(vars_[3], p.eyeDir, 4);
        Method<SetFloat>(vars_[4], 0x0c)(vars_[4], p.farZ);
        Method<SetFloat>(vars_[5], 0x0c)(vars_[5], p.bias);
        Method<SetFloat>(vars_[6], 0x0c)(vars_[6], p.strength);
        Method<SetFloat>(vars_[7], 0x0c)(vars_[7], p.radius);
        Method<SetMatrix>(vars_[8], 0x4c)(vars_[8], p.viewProjection);
        Method<SetInt>(vars_[9], 0x10)(vars_[9], p.aoMode);
    }

    virtual void Release() { delete this; }
    virtual IMaterial* GetMaterial() {
        if (!vars_[0]) return nullptr;
        using GetOwner = IMaterial* (__thiscall*)(IMaterialVar*);
        return Method<GetOwner>(vars_[0], 0x60)(vars_[0]);
    }

private:
    virtual ~Proxy() = default;
    IMaterialVar* vars_[10] = {};
};
static_assert(sizeof(Proxy) == 0x2c);
} // namespace sfm_ambientocclusion
