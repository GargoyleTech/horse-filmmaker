#include "cbase.h"
#include "weapon_runtime.h"

#ifdef SFM_TF_GAME
#include "syringe.h"
#include "tf_projectile_nail.h"
#include "effect_dispatch_data.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "particle_parse.h"
#include "particles/particles.h"
#ifdef CLIENT_DLL
#include "c_basetempentity.h"
#include "c_baseviewmodel.h"
#include "c_te_legacytempents.h"
#include "c_te_effect_dispatch.h"
#include "cliententitylist.h"
#include "input.h"
#else
#include "te_effect_dispatch.h"
#include "recipientfilter.h"
#endif

namespace SfmTf
{
namespace
{
    constexpr int Lifetime = 6;
    const char *const Trails[2][2] = {
        { "nailtrails_medic_red", "nailtrails_medic_red_crit" },
        { "nailtrails_medic_blue", "nailtrails_medic_blue_crit" }
    };

    bool HasTrail(const char *name)
    {
        return g_pParticleSystemMgr && g_pParticleSystemMgr->FindParticleSystem(name);
    }
}

const char *SyringeModel()
{
    // Share the Crossbow's retail model cache entry when the TF mount is present.
    constexpr const char *retail = SFM_TF2_MODEL_PREFIX "weapons/w_models/w_syringe_proj.mdl";
    static const char *const model = filesystem->FileExists(retail, "GAME")
        ? retail : "models/weapons/w_models/w_syringe_proj.mdl";
    return model;
}

// FireNail supplies the muzzle offset and spread on both sides. It sets the
// returned server projectile's launcher, weapon ID, critical flag and damage.
CTFProjectile_Syringe *LaunchSyringe(const Vector &origin, const QAngle &angles,
    CBaseEntity *owner, CBaseEntity *scorer, bool critical, int modelIndex, const char *effect)
{
    if (!owner) return nullptr;
    Vector forward;
    AngleVectors(angles, &forward);
    const Vector velocity = forward * CTFProjectile_Syringe::GetInitialVelocity();
    CEffectData data;
    data.m_vOrigin = origin;
    data.m_vStart = velocity;
    data.m_fFlags = Lifetime;
    data.m_nDamageType = critical ? DMG_CRITICAL : 0;

#ifdef GAME_DLL
    auto *needle = static_cast<CTFProjectile_Syringe *>(
        CBaseEntity::CreateNoSpawn("tf_projectile_syringe", origin, angles, owner));
    if (!needle) return nullptr;
    needle->SetScorer(scorer);
    if (DispatchSpawn(needle) < 0 || needle->IsMarkedForDeletion()) return nullptr;
    needle->ChangeTeam(owner->GetTeamNumber());
    needle->SetAbsVelocity(velocity);
    needle->AddEffects(EF_NODRAW);
    needle->SetContextThink(&CBaseEntity::SUB_Remove, gpGlobals->curtime + Lifetime, "SyringeExpire");

    // As in the SDK, include viewers at both ends of the shot, even across
    // water. The legacy base allocates a filter per shot and never frees it.
    trace_t trace;
    UTIL_TraceLine(origin, origin + forward * MAX_COORD_RANGE,
        CONTENTS_SOLID | CONTENTS_MOVEABLE | CONTENTS_WINDOW | CONTENTS_GRATE,
        owner, COLLISION_GROUP_NONE, &trace);
    CRecipientFilter filter;
    if (UTIL_PointContents(origin, MASK_WATER) != UTIL_PointContents(trace.endpos, MASK_WATER))
        filter.AddAllPlayers();
    else
    {
        filter.AddRecipientsByPAS(origin);
        filter.AddRecipientsByPAS(trace.endpos);
    }
    data.m_nEntIndex = owner->entindex();
    data.m_nMaterial = needle->GetModelIndex();
    DispatchEffect(filter, 0.0f, effect, data);
    return needle;
#else
    data.m_hEntity = ClientEntityList().EntIndexToHandle(owner->entindex());
    data.m_nMaterial = modelIndex;
    DispatchEffect(effect, data);
    return nullptr;
#endif
}

#ifdef CLIENT_DLL
void SyringeVisual(const CEffectData &data, float gravity)
{
    auto *player = ToTFPlayer(data.GetEntity());
    if (!player || player->IsDormant() || data.m_nMaterial <= 0) return;

    // SFM viewmodels can lack a muzzle attachment. In that case use the
    // simulation origin, without tracing from an uninitialized attachment.
    Vector origin = data.m_vOrigin;
    const bool firstPerson = player == C_BasePlayer::GetLocalPlayer() && !::input->CAM_IsThirdPerson();
    C_BaseAnimating *model = firstPerson ? static_cast<C_BaseAnimating *>(player->GetViewModel())
                                         : static_cast<C_BaseAnimating *>(player->GetActiveWeapon());
    if (model)
    {
        const int muzzle = model->LookupAttachment("muzzle");
        Vector position;
        QAngle angles;
        if (muzzle > 0 && model->GetAttachment(muzzle, position, angles))
        {
            if (!firstPerson)
                origin = position;
            else
            {
                Vector forward;
                AngleVectors(angles, &forward);
                trace_t trace;
                UTIL_TraceLine(position - forward * 50.0f, position, MASK_SOLID,
                    player, COLLISION_GROUP_NONE, &trace);
                if (trace.fraction < 1.0f) origin = trace.endpos;
            }
        }
    }

    auto *needle = tempents->ClientProjectile(origin, data.m_vStart, Vector(0, 0, -800.0f * gravity),
        data.m_nMaterial, data.m_fFlags, player, "Impact", nullptr);
    if (!needle) return;
    const int skin = player->GetTeamNumber() == TF_TEAM_BLUE ? 1 : 0;
    const bool critical = (data.m_nDamageType & DMG_CRITICAL) != 0;
    needle->SetSkin(skin);
    if (critical && HasTrail(Trails[skin][1])) needle->AddParticleEffect(Trails[skin][1]);
    else if (HasTrail(Trails[skin][0])) needle->AddParticleEffect(Trails[skin][0]);
    needle->AddEffects(EF_NOSHADOW);
    needle->flags |= FTENT_USEFASTCOLLISIONS;
}
#else
void PrecacheSyringeTrails()
{
    for (const auto &team : Trails)
        for (const char *trail : team)
            if (HasTrail(trail)) PrecacheParticleSystem(trail);
}
#endif
}
#endif
