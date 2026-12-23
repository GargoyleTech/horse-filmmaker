#pragma once
#include <cstddef>

// Recovered from stock x86 ifm.dll (image base 0x10000000).
// Factory 0x102220e0, vtable 0x10ad7f14, Init 0x10221fc0,
// OnBind 0x10222030, Release 0x10221d20, GetMaterial 0x10221cd0.
// Init finds $INPUT, $SCALEBIAS, $HSLNOISESCALE in that order and
// stops at the first failed lookup. OnBind requires all three variables.
// The payload layout below is observed at OnBind; field semantics beyond
// their destinations have not been established from its callers.
namespace ifm_filmgrain1 {
inline constexpr char kInterfaceName[] = "hsl_filmgrain_pass1_IMaterialProxy003";
class Material;
class MaterialVar;
class Texture;
class KeyValues;
struct BindData {
    Texture* input;
    float scaleBias[4];
    float hslNoiseScale[3];
};
static_assert(sizeof(void*) == 4, "This implementation targets the Win32 ABI.");
static_assert(sizeof(BindData) == 0x20);
static_assert(offsetof(BindData, scaleBias) == 0x04);
static_assert(offsetof(BindData, hslNoiseScale) == 0x14);

template <typename Method, typename Object>
Method MethodAt(Object* object, std::size_t byteOffset) {
    return reinterpret_cast<Method>((*reinterpret_cast<void***>(object))[byteOffset / 4]);
}
class Proxy final {
public:
    virtual bool Init(Material* material, KeyValues*) {
        using FindVar = MaterialVar* (__thiscall*)(Material*, const char*, bool*, bool);
        auto find = MethodAt<FindVar>(material, 0x2c);
        bool found = false;
        input_ = find(material, "$INPUT", &found, false);
        if (!found) return false;
        scaleBias_ = find(material, "$SCALEBIAS", &found, false);
        if (!found) return false;
        noiseScale_ = find(material, "$HSLNOISESCALE", &found, false);
        return found;
    }
    virtual void OnBind(void* data) {
        if (!input_ || !scaleBias_ || !noiseScale_) return;
        auto* bind = static_cast<BindData*>(data);
        using SetTexture = void (__thiscall*)(MaterialVar*, Texture*);
        using SetVector4 = void (__thiscall*)(MaterialVar*, float, float, float, float);
        MethodAt<SetTexture>(input_, 0x38)(input_, bind->input);
        MethodAt<SetVector4>(scaleBias_, 0x24)(scaleBias_, bind->scaleBias[0],
            bind->scaleBias[1], bind->scaleBias[2], bind->scaleBias[3]);
        MethodAt<SetVector4>(noiseScale_, 0x24)(noiseScale_, bind->hslNoiseScale[0],
            bind->hslNoiseScale[1], bind->hslNoiseScale[2], 1.0f);
    }
    virtual void Release() { delete this; }
    virtual Material* GetMaterial() {
        if (!input_) return nullptr;
        using GetOwner = Material* (__thiscall*)(MaterialVar*);
        return MethodAt<GetOwner>(input_, 0x60)(input_);
    }
private:
    virtual ~Proxy() = default;
    MaterialVar* input_ = nullptr;
    MaterialVar* scaleBias_ = nullptr;
    MaterialVar* noiseScale_ = nullptr;
};
static_assert(sizeof(Proxy) == 0x10);
} // namespace ifm_filmgrain1
