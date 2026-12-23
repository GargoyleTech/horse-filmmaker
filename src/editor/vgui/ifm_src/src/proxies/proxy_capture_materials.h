#pragma once

#include "tier1/KeyValues.h"
#include <cstddef>

class IMaterial;
class ITexture;
class IMaterialSystem;

// The material-construction tail of stock CIFMTool_SetupCaptureResources
// (0x102bdfa0). Call after EndRenderTargetAllocation on the render thread.
namespace ifm_capture_materials {

struct Targets {
    ITexture* linear;
    ITexture* ping;
    ITexture* pong;
    ITexture* firstResult;
    ITexture* sample;
    ITexture* frontNormalsDepth;
};

struct Materials {
    IMaterial* linearToGamma = nullptr;
    IMaterial* pingToGamma = nullptr;
    IMaterial* pongToGamma = nullptr;
    IMaterial* blit = nullptr;
    IMaterial* posterScene = nullptr;
    IMaterial* accumulator = nullptr;
    IMaterial* blurX = nullptr;
    IMaterial* shape = nullptr;
    IMaterial* blurY = nullptr;
    IMaterial* combine = nullptr;
    IMaterial* integerCombine = nullptr;
    IMaterial* ambientOcclusion = nullptr;
};

namespace detail {
enum class Kind { Gamma, Blit, Poster, Accumulator, Filter, Combine, IntegerCombine, Ambient };
struct Definition {
    IMaterial* Materials::*destination;
    ITexture* Targets::*source;
    Kind kind;
    const char* name;
    const char* shader;
    const char* proxy;
};

inline constexpr Definition definitions[] = {
    {&Materials::linearToGamma, &Targets::linear, Kind::Gamma, "SFM_LinearToGammaBlt", "UnlitGeneric", nullptr},
    {&Materials::pingToGamma, &Targets::ping, Kind::Gamma, "SFM_LinearToGammaBltPP0", "UnlitGeneric", nullptr},
    {&Materials::pongToGamma, &Targets::pong, Kind::Gamma, "SFM_LinearToGammaBltPP1", "UnlitGeneric", nullptr},
    {&Materials::blit, &Targets::firstResult, Kind::Blit, "SFM_Blt", "UnlitGeneric", nullptr},
    {&Materials::posterScene, &Targets::sample, Kind::Poster, "PosterSceneMaterial", "UnlitGeneric", nullptr},
    {&Materials::accumulator, &Targets::sample, Kind::Accumulator, "accumbuff4sample", "accumbuff4sample", "accumbuff4sample"},
    {&Materials::blurX, &Targets::sample, Kind::Filter, "sfm_blurfilterx_material", "sfm_blurfilterx_shader", "sfm_blurfilterx_proxy"},
    {&Materials::shape, &Targets::sample, Kind::Filter, "sfm_shape_material", "sfm_shape_shader", "sfm_shape_proxy"},
    {&Materials::blurY, &Targets::sample, Kind::Filter, "sfm_blurfiltery_material", "sfm_blurfiltery_shader", "sfm_blurfiltery_proxy"},
    {&Materials::combine, &Targets::sample, Kind::Combine, "sfm_integercombine_material", "sfm_integercombine_shader", "sfm_integercombine_proxy"},
    {&Materials::integerCombine, &Targets::sample, Kind::IntegerCombine, "sfm_integercombine_material", "sfm_integercombine_shader", "sfm_integercombine_proxy"},
    {&Materials::ambientOcclusion, &Targets::frontNormalsDepth, Kind::Ambient, "sfm_ambientocclusion_material", "sfm_ambientocclusion_shader", "sfm_ambientocclusion_proxy"}
};

template<class Function, class Object>
Function Slot(Object* object, std::size_t byteOffset) {
    return reinterpret_cast<Function>((*reinterpret_cast<void***>(object))[byteOffset / sizeof(void*)]);
}

inline const char* TextureName(ITexture* texture) {
    using GetName = const char* (__thiscall*)(ITexture*);
    return Slot<GetName>(texture, 0)(texture);
}

inline KeyValues* Describe(const Definition& def, ITexture* texture, bool floatHdr) {
    auto* kv = new KeyValues(def.shader);
    switch (def.kind) {
    case Kind::Gamma:
    case Kind::Blit:
    case Kind::Poster:
        kv->SetString("$basetexture", TextureName(texture));
        kv->SetInt("$nofog", 1);
        kv->SetInt("$nocull", 1);
        if (def.kind != Kind::Poster) {
            kv->SetInt("$ignorez", 1);
            kv->SetInt("$gammacolorread", 1);
            kv->SetInt("$linearwrite", def.kind == Kind::Blit);
        }
        return kv;
    case Kind::Accumulator:
        kv->SetString("$TEXTURE0", TextureName(texture));
        kv->SetString("$TEXTURE1", TextureName(texture));
        kv->SetString("$TEXTURE2", TextureName(texture));
        kv->SetString("$TEXTURE3", TextureName(texture));
        kv->SetString("$WEIGHTS", "[0.25 0.75 0.0 0.0]");
        break;
    case Kind::Filter:
        kv->SetString("$BASETEXTURE", TextureName(texture));
        break;
    case Kind::Combine:
    case Kind::IntegerCombine:
        kv->SetString("$ORIGINALTEXTURE", TextureName(texture));
        kv->SetString("$BLURREDTEXTURE", TextureName(texture));
        kv->SetString("$BLOOMAMOUNT", "[0.35 0.75 0.0 0.0]");
        kv->SetString("$ISFLOAT", def.kind == Kind::Combine && floatHdr ? "1" : "0");
        break;
    case Kind::Ambient:
        kv->SetString("$FRONTNDTEXTURE", TextureName(texture));
        break;
    }
    kv->SetInt("$nocull", 1);
    kv->FindKey("proxies", true)->FindKey(def.proxy, true);
    return kv;
}
} // namespace detail

// CreateMaterial receives ownership of each tree. Use Tier1 built against
// the same KeyValuesSystem and allocator as the material provider. A retry
// replaces every visited material, including those from an incomplete call.
inline bool SetUp(IMaterialSystem* system, const Targets& targets, int hdrType, Materials& materials) {
    static_assert(sizeof(void*) == 4 && sizeof(KeyValues) == 0x24, "stock x86 ABI");
    const bool floatHdr = hdrType == 2;
    if (!system || !targets.linear || !targets.ping || !targets.pong ||
        !targets.firstResult || !targets.sample || (floatHdr && !targets.frontNormalsDepth))
        return false;

    using MaterialOp = void (__thiscall*)(IMaterial*);
    using Create = IMaterial* (__thiscall*)(IMaterialSystem*, const char*, KeyValues*);
    for (const auto& def : detail::definitions) {
        if (def.kind == detail::Kind::Ambient && !floatHdr)
            continue;
        KeyValues* description = detail::Describe(def, targets.*def.source, floatHdr);
        IMaterial*& material = materials.*def.destination;
        if (material) {
            detail::Slot<MaterialOp>(material, 0x34)(material);
            material = nullptr;
        }
        material = detail::Slot<Create>(system, 0x130)(system, def.name, description);
        if (!material)
            return false;
        detail::Slot<MaterialOp>(material, 0x94)(material);
    }
    return true;
}
} // namespace ifm_capture_materials
