#include "cbase.h"
#include "weapon_runtime.h"
#include "flames.h"
#include "support.h"
#include "tf_weaponbase_gun.h"
#include "tf_weapon_grenade_pipebomb.h"
#include "tf_projectile_flare.h"
#include "tf_projectile_rocket.h"
#include "particle_parse.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

namespace SfmTf
{
void PrecacheFlames()
{
    // Only reference particles that the current SFM content actually loaded.
    // Both projectile variants also inherit the legacy flare model and trail.
    UTIL_PrecacheOther("tf_projectile_flare");
    const char *effects[] = {
        "heavy_ring_of_fire", "torch_player_burn", "ExplosionCore_MidAir_Flare",
        "Explosions_MA_FlyingEmbers", "projectile_fireball", "projectile_fireball_crit_red",
        "projectile_fireball_crit_blue", "drg_manmelter_projectile", "drg_manmelter_impact",
        "deflect_fx", "pyro_blast", "projectile_fireball_end", "drg_manmelter_vacuum_flames",
        "drg_phlo_stream", "drg_phlo_stream_crit", "flamethrower_rainbow", "flamethrower_rainbow_FP"
    };
    for (const char *name : effects)
        if (FlameParticle(name))
            PrecacheParticleSystem(name);

    const char *sounds[] = {
        "Weapon_DragonsFury.Single", "Weapon_DragonsFury.SingleCrit", "Weapon_DragonsFury.BonusDamage",
        "Weapon_Detonator.Detonate", "Weapon_Detonator.DetonateWorld", "TFPlayer.FlareImpact",
        "TFPlayer.AirBlastImpact", "Weapon_FlameThrower.AirBurstAttackDeflect", "TFPlayer.FlameOut"
    };
    CSoundParameters params;
    for (const char *name : sounds)
        if (CBaseEntity::GetParametersForSound(name, params, nullptr))
            CBaseEntity::PrecacheScriptSound(name);
}

bool FlameSound(CBaseEntity *entity, const char *name)
{
    CSoundParameters params;
    if (!CBaseEntity::GetParametersForSound(name, params, nullptr))
        return false;
    entity->EmitSound(name);
    return true;
}

void LightArrow(CTFPlayer *player)
{
    CTFWeaponBase *bow = player->GetActiveTFWeapon();
    if (IsItem(bow, "tf_weapon_compound_bow") && bow->Clip1() > 0)
        bow->m_iSfmCount = 1;
}

float FlamesBurnDuration(CTFPlayer *victim, CTFWeaponBase *w, float remaining, float fallback)
{
    if (!w || w->m_iSfmDefinition < 0)
        return fallback;
    const bool fireball = IsFireball(w);
    if (victim->IsPlayerClass(TF_CLASS_PYRO))
        return fireball ? 1.0f : fallback;

    float duration = MAX(remaining, 0.0f);
    const float life = Attr(w, "mult_wpn_burntime", 1.0f);
    if (fireball)
        duration += 2.0f * life;
    else if (IsItem(w, "tf_weapon_flamethrower"))
    {
        if (duration <= 0)
            duration = 3.0f;
        duration += 0.4f * life * Attr(w, "afterburn_duration_mult", 1.0f);
    }
    else if (w->GetWeaponID() == TF_WEAPON_FLAREGUN)
        duration += 7.5f * life;
    else if (Attr(w, "ring_of_fire_while_aiming"))
    {
        if (duration <= 0)
            duration = 8.0f;
    }
    else
        return fallback;
    return MIN(duration, 10.0f);
}

void FlamesDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, WeaponDamage &info)
{
    const int type = info.GetDamageType();
    if ((type & DMG_BURN) && source && source->m_iSfmDefinition >= 0 &&
        (source->GetWeaponID() == TF_WEAPON_FLAREGUN || source->GetWeaponID() == TF_WEAPON_FLAMETHROWER ||
         Attr(source, "ring_of_fire_while_aiming")) &&
        (info.GetDamageCustom() == TF_DMG_CUSTOM_BURNING || info.GetDamageCustom() == TF_DMG_CUSTOM_BURNING_FLARE))
    {
        // Scale the old three-point tick in place so prior resistances survive.
        info.ScaleDamage((4.0f / TF_BURNING_DMG) * Attr(source, "mult_wpn_burndmg", 1.0f));
    }

    if (victim->m_Shared.InCond(TF_COND_INVULNERABLE))
        return;
    if (victim->IsPlayerClass(TF_CLASS_HEAVYWEAPONS) && victim->m_Shared.InCond(TF_COND_AIMING) &&
        !Attr(source, "mod_pierce_resists_absorbs"))
    {
        const float projected = info.GetDamage() * ((type & DMG_CRITICAL) ? TF_DAMAGE_CRIT_MULTIPLIER : 1.0f);
        if (victim->GetHealth() - projected <= victim->GetMaxHealth() * 0.5f)
            info.ScaleDamage(Attr(victim->GetActiveTFWeapon(), "spunup_damage_resistance", 1.0f));
    }
    if (!attacker || attacker == victim || attacker->InSameTeam(victim))
        return;

    if (source && (type & DMG_BULLET))
    {
        if (IsItem(source, "tf_weapon_minigun") && !victim->m_Shared.InCond(TF_COND_HEALTH_BUFF))
        {
            const float chance = Attr(source, "mult_onhit_enemyspeed");
            if (chance > 0 && (chance >= 1 || RandomFloat(0, 1) < chance))
            {
                const float distance = victim->GetAbsOrigin().DistToSqr(attacker->GetAbsOrigin());
                const float slow = RemapValClamped(distance, 512.f * 512.f, 1536.f * 1536.f, 0.6f, 0.f);
                // This SFM branch takes the fraction of movement retained.
                if (slow > 0)
                    victim->m_Shared.StunPlayerMovement(0.2f, 1.0f - slow);
            }
        }
    }
    if ((type & DMG_IGNITE) && !(type & DMG_CRITICAL))
    {
        // A reflected flare or fireball gets a single mini-crit, including
        // when a Detonator or Scorch Shot also hits an already-burning target.
        auto *flare = dynamic_cast<CTFProjectile_Flare *>(info.GetInflictor());
        if (flare && (flare->GetReflected() || (victim->m_Shared.InCond(TF_COND_BURNING) &&
                                               Attr(source, "or_minicrit_vs_playercond_burning"))))
            info.miniCrit = true;
    }
}

void FlamesDealt(CTFPlayer *attacker, int type, float amount)
{
    if ((type & (DMG_BURN | DMG_IGNITE)) && attacker->IsPlayerClass(TF_CLASS_PYRO))
    {
        // Flares and their afterburn build Mmmph even with another weapon out.
        CTFWeaponBase *primary = SlotWeapon(attacker, Primary);
        if (IsPhlog(primary) && primary->m_iSfmMode == 0 && primary->m_flSfmReady <= gpGlobals->curtime)
        {
            primary->m_flSfmMeter = clamp(primary->m_flSfmMeter + amount / 3.0f, 0.f, 100.f);
        }
    }
}

static bool Extinguish(CTFPlayer *p, CTFWeaponBase *w, CTFPlayer *target, bool revenge)
{
    if (!target || !target->IsAlive() || target == p || !p->InSameTeam(target) ||
        !target->m_Shared.InCond(TF_COND_BURNING))
        return false;
    CTFPlayer *burner = target->m_Shared.GetOriginalBurnAttacker();
    target->m_Shared.RemoveCond(TF_COND_BURNING);
    FlameSound(target, "TFPlayer.FlameOut");
    if (FlameParticle("deflect_fx"))
        DispatchParticleEffect("deflect_fx", target->WorldSpaceCenter(), vec3_angle);

    if (!revenge || (burner && !burner->InSameTeam(p)))
    {
        if (revenge && w->m_iSfmCount < 35)
        {
            w->m_iSfmCount += 1;
            w->WeaponSound(SPECIAL1);
            if (FlameParticle("drg_manmelter_vacuum_flames") && w->LookupAttachment("muzzle") > 0)
                DispatchParticleEffect("drg_manmelter_vacuum_flames", PATTACH_POINT_FOLLOW, w, "muzzle");
        }
        const int heal = int(Attr(w, "extinguish_restores_health"));
        if (heal > 0)
            p->TakeHealth(heal, DMG_GENERIC);
    }
    return true;
}

void AbsorbFlames(CTFPlayer *p, CTFWeaponBase *w)
{
    Vector forward;
    AngleVectors(p->EyeAngles(), &forward);
    const Vector hull(16, 16, 16);
    trace_t tr;
    UTIL_TraceHull(p->EyePosition(), p->EyePosition() + forward * 256.0f, -hull, hull,
                   MASK_SOLID, p, COLLISION_GROUP_NONE, &tr);
    if (Extinguish(p, w, ToTFPlayer(tr.m_pEnt), true))
        w->m_flSfmNext = gpGlobals->curtime + 0.5f;
}

void RingOfFire(CTFPlayer *p, CTFWeaponBase *w, float damage)
{
    const Vector origin = p->GetAbsOrigin();
    const float radius = 135.0f;
    for (CEntitySphereQuery it(origin, radius); it.GetCurrentEntity(); it.NextEntity())
    {
        CTFPlayer *target = ToTFPlayer(it.GetCurrentEntity());
        if (!target || target->InSameTeam(p) || !target->IsAlive() || target->m_Shared.InCond(TF_COND_INVULNERABLE))
            continue;
        const float height = origin.z - target->GetAbsOrigin().z;
        if (height <= target->GetPlayerMins().z - 32.f || height >= target->GetPlayerMaxs().z)
            continue;
        Vector nearest;
        target->CollisionProp()->CalcNearestPoint(origin, &nearest);
        if (origin.DistToSqr(nearest) > radius * radius || !p->FVisible(target, MASK_SOLID_BRUSHONLY))
            continue;
        target->TakeDamage(CTakeDamageInfo(p, p, w, vec3_origin, origin, damage, DMG_IGNITE, TF_DMG_CUSTOM_BURNING));
    }
    if (FlameParticle("heavy_ring_of_fire"))
        DispatchParticleEffect("heavy_ring_of_fire", origin, vec3_angle);
    else if (FlameParticle("torch_player_burn"))
    {
        for (int i = 0; i < 8; ++i)
        {
            Vector dir;
            AngleVectors(QAngle(0, 45.f * i, 0), &dir);
            DispatchParticleEffect("torch_player_burn", origin + dir * 95.f, vec3_angle);
        }
    }
}

static void PushPlayer(CTFPlayer *p, CTFWeaponBase *w, CTFPlayer *target)
{
    // Use the Pyro's pitch and the bearing to the target. Reflect incoming
    // momentum and spend half of that impulse from the blast's base power.
    QAngle angles;
    VectorAngles(target->WorldSpaceCenter() - p->WorldSpaceCenter(), angles);
    angles.x = p->EyeAngles().x;
    Vector dir;
    AngleVectors(angles, &dir);
    const Vector velocity = target->GetAbsVelocity();
    const float reflected = MAX(0.0f, -2.f * DotProduct(velocity, dir));
    const float power = 600.0f * Attr(w, "airblast_pushback_scale", 1.f);
    Vector force = dir * (reflected + MAX(0.f, power - 0.5f * reflected));
    if (target->GetGroundEntity())
    {
        const Vector start = target->GetAbsOrigin();
        trace_t tr;
        UTIL_TraceHull(start, start - Vector(0, 0, 5), target->GetPlayerMins(), target->GetPlayerMaxs(),
                       MASK_PLAYERSOLID, target, COLLISION_GROUP_PLAYER_MOVEMENT, &tr);
        const Vector normal = tr.DidHit() ? tr.plane.normal : Vector(0, 0, 1);
        const float down = DotProduct(velocity + force, normal);
        if (down < 0)
            force -= normal * (2.f * down);
        if (force.z + velocity.z < 100.f)
        {
            const float len = force.Length();
            const float z = MIN(100.f - velocity.z, len);
            const float xy = force.Length2D();
            if (xy > 0)
                force *= sqrtf(MAX(0.f, len * len - z * z)) / xy;
            force.z = z;
        }
    }
    force.z *= Attr(w, "airblast_vertical_pushback_scale", 1.0f);
    SupportAirblast(target, force);
    if (force.LengthSqr() < 0.01f)
        return;
    target->RemoveFlag(FL_ONGROUND);
    target->SetGroundEntity(nullptr);
    target->ApplyAbsVelocityImpulse(force);
    if (!Attr(w, "airblast_pushback_no_viewpunch"))
        target->m_Local.m_vecPunchAngle.SetX(RandomInt(10, 15));
    target->EmitSound("TFPlayer.AirBlastImpact");
}

static void ReflectProjectile(CTFPlayer *p, CTFWeaponBase *w, CBaseEntity *entity, const Vector &forward)
{
    if (p->InSameTeam(entity))
        return;
    auto *pipe = dynamic_cast<CTFGrenadePipebombProjectile *>(entity);
    auto *grenade = dynamic_cast<CTFWeaponBaseGrenadeProj *>(entity);
    auto *rocket = dynamic_cast<CTFBaseRocket *>(entity);
    const bool sticky = pipe && pipe->GetType() == TF_GL_MODE_REMOTE_DETONATE;
    Vector dir;
    if (sticky)
        dir = entity->WorldSpaceCenter() - p->WorldSpaceCenter();
    else
    {
        trace_t tr;
        CTraceFilterIgnoreTeammates filter(p, COLLISION_GROUP_NONE, p->GetTeamNumber());
        UTIL_TraceLine(p->EyePosition(), p->EyePosition() + forward * MAX_TRACE_LENGTH, MASK_SOLID, &filter, &tr);
        dir = tr.endpos - entity->WorldSpaceCenter();
    }
    if (VectorNormalize(dir) == 0)
        dir = forward;

    Vector velocity = entity->GetAbsVelocity();
    AngularImpulse spin;
    IPhysicsObject *physics = entity->VPhysicsGetObject();
    if (physics)
        physics->GetVelocity(&velocity, &spin);
    velocity = dir * velocity.Length();
    if (physics)
    {
        physics->EnableMotion(true);
        physics->SetVelocity(&velocity, &spin);
    }
    else
        entity->SetAbsVelocity(velocity);

    if (sticky)
    {
        // A sticky can be dislodged but still belongs to its Demoman.
        CTakeDamageInfo hit(p, p, w, dir * 1000.f, entity->GetAbsOrigin(), 0, DMG_BULLET);
        pipe->OnTakeDamage(hit);
    }
    else
    {
        entity->ChangeTeam(p->GetTeamNumber());
        if (grenade)
            grenade->SetThrower(p);
        else
            entity->SetOwnerEntity(p);
    }
    const bool crit = p->m_Shared.InCond(TF_COND_CRITBOOSTED);
    if (grenade)
    {
        grenade->SetReflectOwner(p);
        grenade->IncrementReflected();
        if (crit && !sticky)
            grenade->SetCritical(true);
    }
    if (rocket)
    {
        rocket->IncrementReflected();
        rocket->m_nSkin = p->GetTeamNumber() == TF_TEAM_BLUE ? 1 : 0;
        if (auto *flare = dynamic_cast<CTFProjectile_Flare *>(rocket))
        {
            flare->SetScorer(p);
            if (crit)
                flare->SetCritical(true);
        }
        else if (auto *missile = dynamic_cast<CTFProjectile_Rocket *>(rocket))
        {
            missile->SetScorer(p);
            if (crit)
                missile->SetCritical(true);
        }
    }
    QAngle angles;
    VectorAngles(dir, angles);
    entity->SetAbsAngles(angles);
    entity->EmitSound("Weapon_FlameThrower.AirBurstAttackDeflect");
    CDisablePredictionFiltering disabler;
    if (FlameParticle("deflect_fx"))
        DispatchParticleEffect("deflect_fx", PATTACH_ABSORIGIN_FOLLOW, entity);
}

void Airblast(CTFPlayer *p, CTFWeaponBase *w, const Vector &forward)
{
    const float radius = 128.f * Attr(w, "deflection_size_multiplier", 1.f);
    truncatedcone_t cone;
    cone.origin = p->EyePosition();
    cone.normal = forward;
    cone.h = 2.f * radius;
    cone.theta = 35.f * Attr(w, "mult_airblast_cone_scale", 1.f);
    CBaseEntity *objects[64];
    const int count = UTIL_EntitiesInSphere(objects, ARRAYSIZE(objects), cone.origin + forward * radius,
                                            radius, FL_CLIENT | FL_GRENADE);
    for (int i = 0; i < count; ++i)
    {
        CBaseEntity *entity = objects[i];
        if (entity == p || entity->IsMarkedForDeletion() || !p->FVisible(entity, MASK_SOLID))
            continue;
        if (auto *target = ToTFPlayer(entity))
        {
            if (!target->IsAlive() || target->IsObserver())
                continue;
            if (p->InSameTeam(target))
            {
                if (!Attr(w, "airblast_put_out_teammate_disabled"))
                    Extinguish(p, w, target, false);
            }
            else if (!Attr(w, "airblast_pushback_disabled") &&
                     physcollision->IsBoxIntersectingCone(target->GetAbsOrigin() + target->WorldAlignMins(),
                                                         target->GetAbsOrigin() + target->WorldAlignMaxs(), cone))
                PushPlayer(p, w, target);
        }
        else if (!Attr(w, "airblast_deflect_projectiles_disabled"))
            ReflectProjectile(p, w, entity, forward);
    }
}
}
