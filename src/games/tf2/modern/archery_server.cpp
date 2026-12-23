#include "cbase.h"
#include "weapon_runtime.h"
#include "archery.h"
#include "hauling.h"
#include "tf_obj.h"
#include "engineer.h"
#include "tf_gamestats.h"
#include "tf_weapon_medigun.h"
#include "tf_weaponbase_rocket.h"
#include "decals.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "particle_parse.h"
#include "particles/particles.h"
#include "physics_shared.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"
#include "spritetrail.h"

#ifdef CreateEvent
#undef CreateEvent
#endif

namespace SfmTf
{
bool RangerMarked(CTFPlayer *victim)
{
    if (!victim || !victim->IsPlayerClass(TF_CLASS_ENGINEER)) return false;
    auto *primary = SlotWeapon(victim, Primary);
    return Attr(primary, "mark_for_death_on_building_pickup") != 0 &&
        (IsHauling(victim) || primary->m_flSfmEnd > gpGlobals->curtime);
}

namespace
{
    enum ArrowModel { Arrow, FestiveArrow, Syringe, FestiveSyringe, Claw, ModelCount };
    const char *const models[ModelCount] = {
        SFM_TF2_MODEL_PREFIX "weapons/w_models/w_arrow.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/w_models/w_arrow_xmas.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/w_models/w_syringe_proj.mdl",
        SFM_TF2_MODEL_PREFIX "workshop/weapons/c_models/c_crusaders_crossbow/c_crusaders_crossbow_xmas_proj.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/w_models/w_repair_claw.mdl"
    };
    const char *loadedModels[ModelCount];
    const char *const trails[][2] = {
        { "effects/arrowtrail_red.vmt", "effects/arrowtrail_blu.vmt" },
        { "effects/healingtrail_red.vmt", "effects/healingtrail_blu.vmt" },
        { "effects/repair_claw_trail_red.vmt", "effects/repair_claw_trail_blue.vmt" }
    };
    bool loadedTrails[ARRAYSIZE(trails)][2];
    const char *const repairEffects[] = { "repair_claw_heal_red", "repair_claw_heal_blue" };

    bool HasEffect(const char *name)
    {
        return g_pParticleSystemMgr && g_pParticleSystemMgr->FindParticleSystem(name);
    }

    void ImpactSound(CBaseEntity *entity, const char *name)
    {
        CSoundParameters params;
        if (CBaseEntity::GetParametersForSound(name, params, nullptr)) entity->EmitSound(name);
    }

    void HealPlayer(CTFPlayer *medic, CTFPlayer *patient, float health)
    {
        auto *held = patient->GetActiveTFWeapon();
        if (Attr(held, "weapon_blocks_healing") != 0) return;
        for (int i = 0; i < patient->WeaponCount(); ++i)
        {
            auto *item = dynamic_cast<CTFWeaponBase *>(patient->GetWeapon(i));
            health *= Attr(item, "mult_healing_from_medics", 1.0f);
        }
        health *= Attr(held, "mult_health_fromhealers_penalty_active", 1.0f);
        const int healed = patient->TakeHealth(health, DMG_GENERIC);
        if (healed <= 0) return;

        ImpactSound(patient, "Weapon_Arrow.ImpactFleshCrossbowHeal");
        CTF_GameStats.Event_PlayerHealedOther(medic, healed);
        if (auto *event = gameeventmanager->CreateEvent("player_healonhit"))
        {
            event->SetInt("entindex", patient->entindex());
            event->SetInt("amount", healed);
            gameeventmanager->FireEvent(event);
        }
        auto *gun = dynamic_cast<CWeaponMedigun *>(medic->Weapon_OwnsThisID(TF_WEAPON_MEDIGUN));
        if (gun)
        {
            const float sinceHit = gpGlobals->curtime - patient->GetLastDamageTime();
            const float scale = RemapValClamped(sinceHit, 10.0f, 15.0f, 3.0f, 1.0f);
            gun->AddCharge(healed * gpGlobals->frametime / (24.0f * scale));
        }
    }

    bool CanRepair(CBaseObject *object)
    {
        return object && !object->IsDying() && object->GetHealth() > 0 && !object->HasSapper() &&
            !object->IsDisabled() && !object->IsBuilding() && !object->IsPlacing() && !object->IsAnUpgrade();
    }

    void RepairBuilding(CTFPlayer *player, CBaseObject *object, int amount)
    {
        if (!CanRepair(object) || !player->IsPlayerClass(TF_CLASS_ENGINEER)) return;
        if (EngineerShielded(object)) amount = int(amount * WranglerShield);
        const int missing = object->GetMaxHealth() - object->GetHealth();
        const int metal = MIN(player->GetBuildResources(), (MIN(amount, missing) + 3) / 4);
        if (metal <= 0) return;

        // Command_Repair in this branch always uses wrench values.
        const int repaired = MIN(missing, 4 * metal);
        player->RemoveBuildResources(metal);
        object->SetHealth(float(object->GetHealth() + repaired));
        ImpactSound(object, "Weapon_Arrow.ImpactMetal");
        const char *effect = repairEffects[object->GetTeamNumber() == TF_TEAM_BLUE ? 1 : 0];
        if (HasEffect(effect)) DispatchParticleEffect(effect, object->WorldSpaceCenter(), vec3_angle);
        if (auto *event = gameeventmanager->CreateEvent("building_healed"))
        {
            event->SetInt("building", object->entindex());
            event->SetInt("healer", player->entindex());
            event->SetInt("amount", repaired);
            gameeventmanager->FireEvent(event);
        }
    }

    // A flying arrow first collides with the player hull. Prefer a real studio
    // trace, then resolve grazes to the nearest animated hitbox, as in the SDK.
    bool ArrowHeadshot(CTFPlayer *victim, const Vector &origin, const Vector &direction)
    {
        auto *studio = victim->GetModelPtr();
        if (!studio || victim->GetHitboxSet() < 0 || victim->GetHitboxSet() >= victim->GetHitboxSetCount())
            return false;
        auto *set = studio->pHitboxSet(victim->GetHitboxSet());
        if (!set) return false;

        Ray_t ray;
        ray.Init(origin - direction * 2.0f, origin + direction * 40.0f);
        trace_t trace;
        enginetrace->ClipRayToEntity(ray, MASK_SHOT, victim, &trace);
        if (trace.DidHit() && trace.hitgroup != HITGROUP_GENERIC) return trace.hitgroup == HITGROUP_HEAD;

        const Vector point = origin + direction * 16.0f;
        const float scale = victim->GetModelHierarchyScale();
        float nearest = FLT_MAX;
        int group = HITGROUP_GENERIC;
        for (int i = 0; i < set->numhitboxes; ++i)
        {
            auto *box = set->pHitbox(i);
            if (!box || box->bone < 0 || box->bone >= studio->numbones()) continue;
            matrix3x4_t transform;
            victim->GetBoneTransform(box->bone, transform);
            Vector local;
            VectorITransform(point, transform, local);
            float distance = 0;
            for (int axis = 0; axis < 3; ++axis)
            {
                const float delta = local[axis] - clamp(local[axis], box->bbmin[axis] * scale, box->bbmax[axis] * scale);
                distance += delta * delta;
            }
            if (distance < nearest)
            {
                nearest = distance;
                group = box->group;
            }
        }
        return group == HITGROUP_HEAD;
    }
}

void PrecacheArchery()
{
    if (HasEffect("flaming_arrow")) PrecacheParticleSystem("flaming_arrow");
    for (const char *name : repairEffects)
        if (HasEffect(name)) PrecacheParticleSystem(name);
    for (int i = 0; i < ModelCount; ++i)
    {
        // Prefer the project's retail model mount, then the normal game path.
        const char *path = models[i];
        if (!filesystem->FileExists(path, "GAME"))
            path = UTIL_VarArgs("models/%s", models[i] + sizeof(SFM_TF2_MODEL_PREFIX) - 1);
        loadedModels[i] = filesystem->FileExists(path, "GAME") && CBaseEntity::PrecacheModel(path) > 0
            ? STRING(AllocPooledString(path)) : nullptr;
    }
    for (int i = 0; i < ARRAYSIZE(trails); ++i)
        for (int team = 0; team < 2; ++team)
        {
            const char *name = trails[i][team];
            loadedTrails[i][team] = filesystem->FileExists(UTIL_VarArgs("materials/%s", name), "GAME") &&
                CBaseEntity::PrecacheModel(name) > 0;
        }
    const char *const sounds[] = {
        "Weapon_CompoundBow.SinglePull", "Weapon_CompoundBow.Single", "Weapon_CompoundBow.SingleCrit",
        "Weapon_CrusadersCrossbow.Single", "Weapon_CrusadersCrossbow.SingleCrit",
        "Weapon_RescueRanger.Single", "Weapon_RescueRanger.SingleCrit",
        "Weapon_Arrow.ImpactFlesh", "Weapon_Arrow.ImpactFleshCrossbowHeal", "Weapon_Arrow.ImpactMetal",
        "Weapon_Arrow.ImpactWood", "Weapon_Arrow.ImpactConcrete",
        "Building_Teleporter.Send", "Building_Teleporter.Receive", "Player.UseDeny"
    };
    for (const char *name : sounds)
    {
        CSoundParameters params;
        if (CBaseEntity::GetParametersForSound(name, params, nullptr)) CBaseEntity::PrecacheScriptSound(name);
    }
}

} // namespace SfmTf

// Legacy datamap templates must be specialized in the global namespace.
// Inherit DT_TFBaseRocket for the existing client interpolation and SFM
// recording path. All variant, scoring and impact state stays on the server.
class CSfmArrow : public CTFBaseRocket
{
    DECLARE_CLASS(CSfmArrow, CTFBaseRocket);
    DECLARE_DATADESC();
public:
    using ArcheryKind = SfmTf::ArcheryKind;
    ArcheryKind kind = ArcheryKind::Bow;
    SfmTf::ArrowModel model = SfmTf::Arrow;
    bool critical = false;
    bool burning = false;
    int reflections = 0;
    int repair = 0;
    float launched = 0;
    CHandle<CSpriteTrail> trail;

    int GetWeaponID() const override
    {
        if (kind == ArcheryKind::Crossbow) return TF_WEAPON_SYRINGEGUN_MEDIC;
        if (kind == ArcheryKind::Ranger) return TF_WEAPON_SHOTGUN_PRIMARY;
        return TF_WEAPON_SNIPERRIFLE;
    }

    int GetDamageType() override
    {
        return (kind == ArcheryKind::Ranger ? DMG_BUCKSHOT | DMG_USEDISTANCEMOD : DMG_BULLET | DMG_USE_HITLOCATIONS)
            | (critical ? DMG_CRITICAL : 0) | (burning ? DMG_IGNITE : 0);
    }

    float GetDamage() override
    {
        const float age = gpGlobals->curtime - launched;
        return kind == ArcheryKind::Crossbow
            ? m_flDamage * RemapValClamped(age, 0.0f, 0.6f, 0.5f, 1.0f) : m_flDamage;
    }

    void Spawn() override
    {
        if (SfmTf::loadedModels[model])
        {
            SetModel(SfmTf::loadedModels[model]);
            if (kind == ArcheryKind::Crossbow) SetModelScale(3.0f);
        }
        else AddEffects(EF_NODRAW);
        launched = gpGlobals->curtime;
        m_bCollideWithTeammates = kind == ArcheryKind::Crossbow;
        m_flCollideWithTeammatesTime = launched + 0.25f;
        SetMoveType(MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_CUSTOM);
        SetSolid(SOLID_BBOX);
        SetCollisionGroup(TFCOLLISION_GROUP_ROCKETS);
        UTIL_SetSize(this, Vector(-1, -1, -1), Vector(1, 1, 1));
        AddEffects(EF_NOSHADOW);
        AddFlag(FL_GRENADE);
        AddEFlags(EFL_NO_WATER_VELOCITY_CHANGE);
        SetTouch(&CTFBaseRocket::RocketTouch);
        SetThink(&CSfmArrow::FlightThink);
        SetNextThink(launched + 0.05f);
        RefreshTrail();
        if (burning && SfmTf::HasEffect("flaming_arrow"))
            DispatchParticleEffect("flaming_arrow", PATTACH_ABSORIGIN_FOLLOW, this);
    }

    void RefreshTrail()
    {
        if (trail.Get()) UTIL_Remove(trail.Get());
        const int team = GetTeamNumber() == TF_TEAM_BLUE ? 1 : 0;
        m_nSkin = model == SfmTf::Arrow || model == SfmTf::FestiveArrow ? 0 : team;
        const int type = static_cast<int>(kind);
        if (!SfmTf::loadedTrails[type][team]) return;
        trail = CSpriteTrail::SpriteTrailCreate(SfmTf::trails[type][team], GetAbsOrigin(), true);
        if (!trail.Get()) return;
        trail->FollowEntity(this);
        trail->SetTransparency(kRenderTransAlpha, 255, 255, 255, 255, kRenderFxNone);
        trail->SetStartWidth(kind == ArcheryKind::Ranger || critical ? 5.0f : 3.0f);
        trail->SetTextureResolution(1.0f / 96.0f);
        trail->SetLifeTime(0.3f);
        trail->SetAttachment(this, 0);
    }

    void CheckReflection()
    {
        if (reflections == GetReflected()) return;
        reflections = GetReflected();
        if (auto *pyro = ToTFPlayer(GetOwnerEntity()))
        {
            critical = critical || pyro->m_Shared.InCond(TF_COND_CRITBOOSTED);
            SetLauncher(pyro->GetActiveTFWeapon());
        }
        RefreshTrail();
    }

    void FlightThink()
    {
        if (!GetOwnerEntity() || gpGlobals->curtime - launched >= 10.0f)
        {
            UTIL_Remove(this);
            return;
        }
        CheckReflection();
        if (gpGlobals->curtime >= m_flCollideWithTeammatesTime) m_bCollideWithTeammates = true;
        QAngle angles;
        VectorAngles(GetAbsVelocity(), angles);
        SetAbsAngles(angles);
        SetNextThink(gpGlobals->curtime + 0.05f);
    }

    void Explode(trace_t *trace, CBaseEntity *other) override
    {
        auto *owner = ToTFPlayer(GetOwnerEntity());
        if (!owner || !other || other == owner || GetMoveType() == MOVETYPE_NONE)
        {
            UTIL_Remove(this);
            return;
        }
        CheckReflection();
        const Vector velocity = GetAbsVelocity();
        Vector direction = velocity;
        VectorNormalize(direction);
        SetTouch(nullptr);
        SetSolid(SOLID_NONE);
        RemoveFlag(FL_GRENADE);
        SetMoveType(MOVETYPE_NONE);
        SetAbsVelocity(vec3_origin);
        if (trail.Get()) UTIL_Remove(trail.Get());

        auto *victim = ToTFPlayer(other);
        const bool friendly = GetTeamNumber() == other->GetTeamNumber();
        if (victim && (!victim->IsAlive() || victim->m_Shared.InCond(TF_COND_INVULNERABLE)))
        {
            UTIL_Remove(this);
            return;
        }
        if (friendly)
        {
            if (victim && kind == ArcheryKind::Crossbow) SfmTf::HealPlayer(owner, victim, GetDamage() * 2.0f);
            else if (kind == ArcheryKind::Ranger) SfmTf::RepairBuilding(owner, dynamic_cast<CBaseObject *>(other), repair);
            UTIL_Remove(this);
            return;
        }

        if (!other->IsWorld() && other->m_takedamage != DAMAGE_NO)
        {
            const bool head = victim && kind == ArcheryKind::Bow && SfmTf::ArrowHeadshot(victim, trace->endpos, direction);
            CTakeDamageInfo info(this, owner, GetLauncher(), velocity, trace->endpos, GetDamage(),
                GetDamageType() | (head ? DMG_CRITICAL : 0), head ? TF_DMG_CUSTOM_HEADSHOT : TF_DMG_CUSTOM_NONE);
            other->TakeDamage(info);
        }
        UTIL_ImpactTrace(trace, DMG_BULLET);
        const char *sound = victim ? "Weapon_Arrow.ImpactFlesh" : "Weapon_Arrow.ImpactConcrete";
        if (!victim && trace->surface.surfaceProps >= 0)
        {
            auto *surface = physprops->GetSurfaceData(trace->surface.surfaceProps);
            if (surface && surface->game.material == CHAR_TEX_WOOD) sound = "Weapon_Arrow.ImpactWood";
            if (surface && surface->game.material == CHAR_TEX_METAL) sound = "Weapon_Arrow.ImpactMetal";
        }
        SfmTf::ImpactSound(this, sound);
        if (kind != ArcheryKind::Bow || (!other->IsWorld() && (!victim || !victim->IsAlive())))
        {
            UTIL_Remove(this);
            return;
        }
        // Leave the shaft visible briefly on a wall or a living target.
        SetAbsOrigin(trace->endpos + direction * (victim ? 12.0f : 2.0f));
        if (victim) SetParent(victim);
        SetThink(&CBaseEntity::SUB_Remove);
        SetNextThink(gpGlobals->curtime + 3.0f);
    }
};

LINK_ENTITY_TO_CLASS(tf_projectile_arrow, CSfmArrow);
LINK_ENTITY_TO_CLASS(tf_projectile_healing_bolt, CSfmArrow);

BEGIN_DATADESC(CSfmArrow)
    DEFINE_THINKFUNC(FlightThink),
END_DATADESC()

namespace SfmTf
{
bool LaunchArrow(CTFPlayer *player, CTFWeaponBase *weapon, ArcheryKind kind, float charge, bool tired, bool critical)
{
    auto *gun = dynamic_cast<CTFWeaponBaseGun *>(weapon);
    if (!gun) return false;
    Vector source;
    QAngle aim;
    // The legacy fire setup does not flip the offset. All three weapons
    // invert the SDK arrow's -8 lateral muzzle offset by default.
    gun->GetProjectileFireSetup(player, Vector(23.5f, 8.0f, -3.0f), &source, &aim, false);
    trace_t muzzle;
    UTIL_TraceHull(player->Weapon_ShootPosition(), source, Vector(-1, -1, -1), Vector(1, 1, 1),
                   MASK_SOLID, player, COLLISION_GROUP_NONE, &muzzle);
    if (muzzle.DidHit()) source = player->Weapon_ShootPosition();
    if (tired)
    {
        aim.x += RandomFloat(-6.0f, 6.0f);
        aim.y += RandomFloat(-6.0f, 6.0f);
    }
    const bool bow = kind == ArcheryKind::Bow;
    const bool healing = kind == ArcheryKind::Crossbow;
    auto *arrow = static_cast<CSfmArrow *>(CBaseEntity::CreateNoSpawn(
        healing ? "tf_projectile_healing_bolt" : "tf_projectile_arrow", source, aim, player));
    if (!arrow) return false;
    const int variant = int(Attr(weapon, "override_projectile_type"));
    arrow->model = bow ? Arrow : (healing ? Syringe : Claw);
    if (bow && variant == 19 && loadedModels[FestiveArrow]) arrow->model = FestiveArrow;
    if (healing && variant == 23 && loadedModels[FestiveSyringe]) arrow->model = FestiveSyringe;
    if (!loadedModels[arrow->model]) arrow->model = Syringe;
    arrow->kind = kind;
    arrow->critical = critical;
    arrow->burning = bow && weapon->m_iSfmCount != 0;
    arrow->repair = int(Attr(weapon, "arrow_heals_buildings", 60.0f));
    arrow->SetLauncher(weapon);
    arrow->SetDamage(GunDamage(weapon, bow ? 50.0f + 70.0f * charge : (healing ? 75.0f : 40.0f)));
    arrow->ChangeTeam(player->GetTeamNumber());
    if (DispatchSpawn(arrow) < 0 || arrow->IsMarkedForDeletion()) return false;

    const float speed = (bow ? 1800.0f + 800.0f * charge : 2400.0f) * Attr(weapon, "mult_projectile_speed", 1.0f);
    Vector forward;
    AngleVectors(aim, &forward);
    arrow->SetGravity(bow ? 0.5f - 0.4f * charge : 0.2f);
    arrow->SetAbsVelocity(forward * speed);
    arrow->SetupInitialTransmittedGrenadeVelocity(forward * speed);
    CTF_GameStats.Event_PlayerFiredWeapon(player, critical);
    return true;
}
}
