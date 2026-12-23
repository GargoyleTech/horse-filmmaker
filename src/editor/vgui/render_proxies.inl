// IFM factory dispatch for the proxies used by InitSceneImageProcessing.
// Read the same native parameter structs as the render code. Do not reuse
// 32-bit offset tables for pointers or rely on aliasing unrelated structs.
namespace {
enum class Pass { Accumulate, Downsample, Blur, Combine, Occlusion, AOBlur };
struct Binding {
    const char *name;
    Pass pass;
    const char *vars[10];
};
constexpr Binding bindings[] = {
    {"accumbuff4sample", Pass::Accumulate, {"$TEXTURE0", "$TEXTURE1", "$WEIGHTS"}},
    {"sfm_downsample_proxy", Pass::Downsample, {"$BASETEXTURE"}},
    {"sfm_shape_proxy", Pass::Downsample, {"$BASETEXTURE"}},
    {"sfm_blurfilterx_proxy", Pass::Blur, {"$BASETEXTURE", "$BLOOMWIDTH"}},
    {"sfm_blurfiltery_proxy", Pass::Blur, {"$BASETEXTURE", "$BLOOMWIDTH"}},
    {"sfm_integercombine_proxy", Pass::Combine,
        {"$ORIGINALTEXTURE", "$BLURREDTEXTURE", "$BLOOMAMOUNT", "$ISFLOAT"}},
    {"sfm_ambientocclusion_proxy", Pass::Occlusion,
        {"$FRONTNDTEXTURE", "$JITTERSEED", "$EYEPOSZNEAR", "$EYEDIR", "$FARZ",
         "$BIAS", "$STRENGTH", "$RADIUS", "$VIEWPROJ", "$AOMODE"}},
    {"sfm_ao_blur_proxy", Pass::AOBlur, {"$FRONTNDTEXTURE", "$AOTEXTURE", "$JITTERSEED"}}
};

class ResolveProxy final : public IMaterialProxy {
    const Binding &binding;
    IMaterial *material = nullptr;
    IMaterialVar *v[10] = {};
public:
    explicit ResolveProxy(const Binding &b) : binding(b) {}
    bool Init(IMaterial *m, KeyValues *) override {
        material = nullptr;
        if (!m) return false;
        for (int i=0; i<10 && binding.vars[i]; ++i) {
            bool found = false;
            v[i] = m->FindVar(binding.vars[i], &found, false);
            if (!found || !v[i]) return false;
        }
        material = m;
        return true;
    }
    IMaterial *GetMaterial() override { return material; }
    void Release() override { delete this; }
    void OnBind(void *data) override {
        if (!data || !material) return;
        switch (binding.pass) {
        case Pass::Accumulate: {
            auto &p = *static_cast<AccumParams_t *>(data);
            v[0]->SetTextureValue(p.m_pTexture0);
            v[1]->SetTextureValue(p.m_pTexture1);
            v[2]->SetVecValue(p.m_bClear ? 0.f : p.m_fSampleWeight,
                              p.m_bClear ? 0.f : 1.f - p.m_fSampleWeight, 0, 0);
            break;
        }
        case Pass::Downsample:
            // The sample and shape records both start with one texture pointer.
            v[0]->SetTextureValue(*static_cast<ITexture **>(data));
            break;
        case Pass::Blur: {
            auto &p = *static_cast<GaussParams_t *>(data);
            v[0]->SetTextureValue(p.m_pInputTexture);
            v[1]->SetFloatValue(p.m_flBloomWidth);
            break;
        }
        case Pass::Combine: {
            auto &p = *static_cast<CombineParams_t *>(data);
            v[0]->SetTextureValue(p.m_pOriginalImage);
            v[1]->SetTextureValue(p.m_pBlurredImage);
            v[2]->SetVecValue(p.m_flBloomAmount, 0, 0, 0);
            v[3]->SetIntValue(p.m_bIsFloat);
            break;
        }
        case Pass::Occlusion: {
            auto &p = *static_cast<AmbientOcclusionParams_t *>(data);
            v[0]->SetTextureValue(p.m_pFrontNDBuffer);
            v[1]->SetFloatValue(p.m_fJitterSeed);
            v[2]->SetVecValue(p.m_vEyePosZnear.Base(), 4);
            v[3]->SetVecValue(p.m_vEyeDirection.Base(), 4);
            v[4]->SetFloatValue(p.m_flFarZ);
            v[5]->SetFloatValue(p.m_flBias);
            v[6]->SetFloatValue(p.m_flStrength);
            v[7]->SetFloatValue(p.m_flRadius);
            v[8]->SetMatrixValue(p.m_matViewProj);
            v[9]->SetIntValue(p.m_AOMode);
            break;
        }
        case Pass::AOBlur: {
            auto &p = *static_cast<AOBlurParams_t *>(data);
            v[0]->SetTextureValue(p.m_pFrontNDBuffer);
            v[1]->SetTextureValue(p.m_pTempBuffer);
            v[2]->SetFloatValue(p.m_fJitterSeed);
            break;
        }
        }
    }
};
}

IMaterialProxy *CIFMTool::LookupProxy(const char *name)
{
    if (!name) return nullptr;
    for (const auto &binding : bindings)
        if (!V_stricmp(name, binding.name))
            return new ResolveProxy(binding);
    return nullptr;
}
