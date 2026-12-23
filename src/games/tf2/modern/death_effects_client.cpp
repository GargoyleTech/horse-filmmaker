#include "cbase.h"
#include "death_effects.h"
#include "c_tf_player.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/materialsystemutil.h"
#include "particle_property.h"
#include "particles/particles.h"
#include "physpropclientside.h"

namespace SfmTf
{
namespace
{
    bool AttachEffect(C_BaseEntity &entity, const char *name)
    {
        auto *definition = g_pParticleSystemMgr ? g_pParticleSystemMgr->FindParticleSystem(name) : nullptr;
        if (!definition) return false;
        definition->PrecacheForMovie();
        return entity.ParticleProp()->Create(name, PATTACH_ABSORIGIN_FOLLOW) != nullptr;
    }

    void SetStatueMotion(C_BaseAnimating &body, bool enabled)
    {
        IPhysicsObject *parts[VPHYSICS_MAX_OBJECT_LIST_COUNT];
        const int count = body.VPhysicsGetObjectList(parts, ARRAYSIZE(parts));
        for (int i = 0; i < count; ++i)
        {
            if (!parts[i]) continue;
            parts[i]->EnableMotion(enabled);
            if (enabled) parts[i]->Wake();
        }
    }

    float MakeStatue(C_BaseAnimating &body, const Vector &feet, CMaterialReference &material, bool ice)
    {
        const char *name = ice ? "models/player/shared/ice_player" : "models/player/shared/gold_player";
        material.Init(name, TEXTURE_GROUP_CLIENT_EFFECTS, false);
        if (material.IsValid() && material->IsErrorMaterial()) material.Shutdown();

        if (ice) AttachEffect(body, "xms_icicle_impact_dryice");
        if (!material.IsValid()) return 0.f;
        body.SetPlaybackRate(0.f);
        if (!body.IsRagdoll()) return 0.f;

        // SFM lacks the SDK's fixed joints and on-ground ragdoll bit. Only
        // pin a pose with ground under it, so airborne bodies can still fall.
        trace_t ground;
        UTIL_TraceLine(feet + Vector(0, 0, 4), feet - Vector(0, 0, 6),
            MASK_SOLID_BRUSHONLY, &body, COLLISION_GROUP_NONE, &ground);
        if (!ground.DidHit() || ground.plane.normal.z < 0.7f) return 0.f;
        SetStatueMotion(body, false);
        return ice ? RandomFloat(9.f, 11.f) : 0.f;
    }
}

float StartDeathEffect(C_BaseAnimating &body, int effect, int team, const Vector &feet, CMaterialReference &material)
{
    switch (effect)
    {
    case DeathGold:
    case DeathIce:
        return MakeStatue(body, feet, material, effect == DeathIce);

    case DeathAsh:
        if (AttachEffect(body, "drg_fiery_death") || AttachEffect(body, "burningplayer_corpse"))
            return 0.5f;
        break;

    case DeathPlasma:
    case DeathPlasmaCharged: // Gibs disabled on the server.
        // SFM's Portal dissolve requests an unmounted "dissolve" system.
        // Use the opposite team color as in C_TFRagdoll::DissolveEntity.
        AttachEffect(body, team == TF_TEAM_BLUE ? "electrocuted_red" : "electrocuted_blue");
        return 2.f;
    }
    return 0.f;
}

void UpdateDeathEffect(C_BaseAnimating &body, int effect, float timeLeft)
{
    if (effect == DeathIce)
    {
        if (timeLeft <= 0.f && body.IsRagdoll()) SetStatueMotion(body, true);
        return;
    }
    if (effect == DeathAsh) return;

    // TF's plasma dissolve darkens the model for one second, then fades
    // its alpha over the last tenth of a second.
    const byte shade = static_cast<byte>(255.f * clamp(timeLeft - 1.f, 0.f, 1.f));
    body.SetRenderColor(shade, shade, shade);
    if (timeLeft <= 0.1f)
    {
        body.SetRenderMode(kRenderTransColor);
        body.SetRenderAlpha(static_cast<byte>(255.f * clamp(timeLeft * 10.f, 0.f, 1.f)));
    }
}

void StartPlasmaGibs(C_TFPlayer &player, int team)
{
    // Let each newly spawned prop own its fade so it can outlive the ragdoll.
    auto &gibs = *player.GetSpawnedGibs();
    for (int i = 0; i < gibs.Count(); ++i)
    {
        auto *gib = dynamic_cast<C_PhysPropClientside *>(gibs[i].Get());
        if (!gib) continue;
        AttachEffect(*gib, team == TF_TEAM_BLUE ? "electrocuted_gibbed_red" : "electrocuted_gibbed_blue");
        gib->StartFadeOut(0.3f);
    }
}
}
