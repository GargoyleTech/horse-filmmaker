// TF2 War Paint rendering for every client DLL. See sfm_weapon_paint.h.
#include "cbase.h"
#include "sfm_weapon_paint.h"
#include "imaterialproxydict.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialproxy.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "materialsystem/materialsystemutil.h"
#include "tier1/KeyValues.h"

#ifdef SFM_WEAPON_PAINT
#include <string>
#include <unordered_map>
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "igamesystem.h"
#include "istudiorender.h"
#include "model_types.h"
#include "toolframework/isfmweaponpaint.h"
#include "paint/texture_cache.h"
#endif

namespace SfmTf
{
namespace Paint
{
namespace
{
C_BaseEntity *boundEntity(void *argument)
{
    auto *renderable = static_cast<IClientRenderable *>(argument);
    auto *unknown = renderable ? renderable->GetIClientUnknown() : nullptr;
    return unknown ? unknown->GetBaseEntity() : nullptr;
}

// TF2 item VMTs name their paintable base texture through the WeaponSkin proxy. Every game
// registers it, so a TF2 weapon looks the same whichever client draws it:
// - inside a Draw scope (live finish, backpack preview) the variable shows the finish;
// - on any other entity draw it shows the VMT's own texture, never a texture another draw left;
// - recorded puppets have no entity: the host binds their recorded finish itself.
class WeaponSkinProxy : public IMaterialProxy
{
    IMaterialVar *base = nullptr;
    CTextureReference original;

    void rememberOriginal()
    {
        if (!base->IsTexture()) return;
        auto *texture = base->GetTextureValue();
        if (!IsErrorTexture(texture)) original.Init(texture);
    }

public:
    bool Init(IMaterial *material, KeyValues *) override
    {
        bool found = false;
        base = material->FindVar("$basetexture", &found, false);
        if (!found || !base) return false;
        rememberOriginal();
        return true;
    }

    void OnBind(void *argument) override
    {
        // During async loading the var can still be a string.
        if (!base->IsTexture() || Draw::bind(base) || !boundEntity(argument)) return;
        ITexture *texture = original;
        if (!texture) rememberOriginal();
        else if (base->GetTextureValue() != texture) base->SetTextureValue(texture);
    }

    IMaterial *GetMaterial() override { return base ? base->GetOwningMaterial() : nullptr; }
    void Release() override { delete this; }
};
EXPOSE_MATERIAL_PROXY(WeaponSkinProxy, WeaponSkin);
}

#ifdef SFM_WEAPON_PAINT
namespace
{
LiveSource *live = nullptr;

bool liveFinish(C_BaseAnimating *entity, Finish &finish)
{
    return live && entity && live->Find(entity, finish);
}

void describe(const Finish &f, char (&name)[96])
{
    V_snprintf(name, sizeof(name), "%s%d_%d_%d_%u_%d", MovieWeaponPaint::prefix,
        f.kit, f.item, f.wear, f.seed, int(f.blue));
}

class WeaponPaintSystem : public CAutoGameSystem, public ISfmWeaponPaint
{
    // Material name -> whether its TF2 VMT carries the WeaponSkin proxy.
    std::unordered_map<std::string, bool> paintable;

public:
    WeaponPaintSystem() : CAutoGameSystem("SFM weapon paint") {}

    void Shutdown() override
    {
        shutdown();
        paintable.clear();
    }

    ITexture *ResolvePaintTexture(const char *name) override
    {
        unsigned fields[5];
        if (!MovieWeaponPaint::parse(name, fields)) return nullptr;
        Finish finish{int(fields[0]), int(fields[1]), int(fields[2]), fields[3], fields[4] != 0};
        const auto *entry = resolve(finish, filesystem, materials, Usage::Recording);
        return entry ? entry->image : nullptr;
    }

    bool supports(IMaterial *material)
    {
        if (!material || material->IsErrorMaterial()) return false;
        const char *name = material->GetName();
        auto it = paintable.find(name);
        if (it != paintable.end()) return it->second;
        // Some older SFM VMTs (e.g. the Trench Gun) mask a mounted VMT
        // that includes WeaponSkin. Verify eligibility against TF2 itself.
        char path[MAX_PATH];
        V_snprintf(path, sizeof(path), SFM_TF2_MATERIAL_PREFIX "%s.vmt", name);
        KeyValues::AutoDelete data(new KeyValues("VertexLitGeneric"));
        bool supported = data->LoadFromFile(filesystem, path, "GAME") && data->FindKey("Proxies/WeaponSkin");
        paintable.emplace(name, supported);
        return supported;
    }
};
WeaponPaintSystem paintSystem;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR(WeaponPaintSystem, ISfmWeaponPaint, SFM_WEAPON_PAINT_INTERFACE_VERSION, paintSystem);

IMaterial *surface(MDLHandle_t model, int skin, int body, const Texture &texture, bool &overridden)
{
    overridden = false;
    if (model == MDLHANDLE_INVALID || !g_pStudioRender) return nullptr;
    if (!texture.material.empty())
    {
        auto *mat = materials->FindMaterial(texture.material.c_str(), TEXTURE_GROUP_MODEL, false);
        if (!IsErrorMaterial(mat))
        {
            overridden = true;
            return mat;
        }
    }
    IMaterial *list[32];
    int count = g_pStudioRender->GetMaterialListFromBodyAndSkin(model, skin, body, ARRAYSIZE(list), list);
    for (int i = 0; i < count; ++i)
        if (paintSystem.supports(list[i])) return list[i];
    return nullptr;
}
}

void SetLiveSource(LiveSource *source)
{
    live = source;
}

bool hasFinish(C_BaseAnimating *entity)
{
    Finish finish;
    return liveFinish(entity, finish);
}

void record(C_BaseAnimating *entity, KeyValues *message)
{
    Finish finish;
    if (!message || !liveFinish(entity, finish) || !entity->GetModel()) return;
    const auto *entry = resolve(finish, filesystem, materials, Usage::Recording);
    if (!entry) return;
    bool forced;
    auto *material = surface(modelinfo->GetCacheHandle(entity->GetModel()), entity->GetSkin(), entity->GetBody(), *entry, forced);
    if (!material) return;
    char name[96];
    describe(finish, name);
    message->SetString("sfm_weapon_paint", name);
    message->SetString("sfm_weapon_material", material->GetName());
    if (forced) message->SetString("sfm_weapon_override", material->GetName());
}

thread_local Draw *Draw::current = nullptr;

Draw::Draw(C_BaseAnimating *entity, int flags) : previous(current)
{
    current = this;
    if (flags & (STUDIO_SHADOWTEXTURE | STUDIO_SHADOWDEPTHTEXTURE | STUDIO_SSAODEPTHTEXTURE)) return;
    Finish finish;
    if (!liveFinish(entity, finish) || !live->Drawable(entity)) return;
    const auto *entry = resolve(finish, filesystem, materials, Usage::Live);
    if (entry && entity->GetModel())
        begin(modelinfo->GetCacheHandle(entity->GetModel()), entity->GetSkin(), entity->GetBody(), *entry);
}

Draw::Draw(MDLHandle_t model, int skin, const Texture &texture) : previous(current)
{
    current = this;
    begin(model, skin, 0, texture);
}

void Draw::begin(MDLHandle_t model, int skin, int body, const Texture &texture)
{
    image = texture.image;
    auto *material = surface(model, skin, body, texture, forced);
    if (!material) return; // Additional active VMTs still use their WeaponSkin proxies.
    if (forced) modelrender->ForcedMaterialOverride(material);
    bool found = false;
    auto *base = material->FindVar("$basetexture", &found, false);
    if (found) bind(base);
}

bool Draw::bind(IMaterialVar *base)
{
    Draw *draw = current;
    if (!draw || !draw->image || !base || !base->IsTexture()) return false;
    auto *value = base->GetTextureValue();
    // Each mesh binds the material again. Save the replaced texture only once per draw.
    if (value == draw->image) return true;
    if (IsErrorTexture(value) || draw->count >= ARRAYSIZE(draw->saved)) return false;
    value->IncrementReferenceCount();
    draw->saved[draw->count++] = {base, value};
    base->SetTextureValue(draw->image);
    return true;
}

Draw::~Draw()
{
    current = previous;
    if (forced) modelrender->ForcedMaterialOverride(nullptr);
    while (count)
    {
        const auto &s = saved[--count];
        s.var->SetTextureValue(s.texture);
        s.texture->DecrementReferenceCount();
    }
}
#endif
}
}
