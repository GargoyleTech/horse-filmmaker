#include "cbase.h"
#include "weapon_runtime.h"
#include "ordnance.h"
#include "tf_weapon_rocketlauncher.h"
#include "tf_weapon_grenade_pipebomb.h"
#include "tf_obj.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "igamesystem.h"
#include "Sprite.h"

// Use the same force curve and cvars as the legacy player damage path.
extern float DamageForce(const Vector &size, float damage, float scale);
extern ConVar tf_damageforcescale_self_soldier_rj;
extern ConVar tf_damageforcescale_self_soldier_badrj;
extern ConVar tf_damagescale_self_soldier;

namespace SfmTf
{
namespace
{
    enum Model { AirStrike, Plasma, Cannon, Practice, Scottish, Quickie, Bomber };
    struct ProjectileModel
    {
        const char *retail;
        const char *normal;
        const char *loaded;
    };
#define ORDNANCE_MODEL(path) { SFM_TF2_MODEL_PREFIX path, "models/" path, nullptr }
    ProjectileModel models[] = {
        ORDNANCE_MODEL("weapons/w_models/w_rocket_airstrike/w_rocket_airstrike.mdl"),
        ORDNANCE_MODEL("weapons/w_models/w_drg_ball.mdl"),
        ORDNANCE_MODEL("weapons/w_models/w_cannonball.mdl"),
        ORDNANCE_MODEL("weapons/w_models/w_stickybomb2.mdl"),
        ORDNANCE_MODEL("weapons/w_models/w_stickybomb_d.mdl"),
        ORDNANCE_MODEL("workshop/weapons/c_models/c_kingmaker_sticky/w_kingmaker_stickybomb.mdl"),
        ORDNANCE_MODEL("workshop/weapons/c_models/c_quadball/w_quadball_grenade.mdl")
    };
#undef ORDNANCE_MODEL
    const char *glowMaterial;

    CSprite *EnergyGlow(const Vector &origin, int team, bool large)
    {
        if (!glowMaterial)
            return nullptr;
        CSprite *sprite = CSprite::SpriteCreate(glowMaterial, origin, false);
        if (sprite)
        {
            const bool red = team == TF_TEAM_RED;
            sprite->SetTransparency(kRenderTransAdd, red ? 255 : 70, red ? 105 : 180, red ? 40 : 255, 255, kRenderFxNone);
            sprite->SetScale(large ? 0.45f : 0.23f);
            sprite->SetSolid(SOLID_NONE);
        }
        return sprite;
    }

    // The Bison pierces players, cannot be airblasted and can hit the same
    // target more than once. Sweep the distance actually travelled each tick.
    // A stock sprite records its flight without a new network class.
    struct Ring
    {
        CHandle<CTFPlayer> owner;
        CHandle<CTFWeaponBase> weapon;
        CHandle<CSprite> glow;
        Vector origin, velocity;
        float previous, expires, nextHit, damage;
        int type;

        bool Advance()
        {
            const float now = gpGlobals->curtime;
            if (!owner.Get() || !weapon.Get() || now >= expires)
                return false;
            const Vector end = origin + velocity * (now - previous);
            previous = now;
            const Vector size(1.f, 1.f, 1.f);
            CTraceFilterSimpleList filter(COLLISION_GROUP_PROJECTILE);
            filter.AddEntityToIgnore(owner.Get());
            for (;;)
            {
                trace_t trace;
                UTIL_TraceHull(origin, end, -size, size, MASK_SHOT, &filter, &trace);
                if (!trace.DidHit())
                    break;
                CBaseEntity *target = trace.m_pEnt;
                if (!target || target->IsWorld() || (trace.surface.flags & SURF_SKY))
                    return false;
                if (!target->IsPlayer() && !target->IsBaseObject() && !target->IsNPC())
                    return false;
                filter.AddEntityToIgnore(target);
                if (target->InSameTeam(owner.Get()) || now < nextHit)
                    continue;
                nextHit = now + 0.025f;
                CTakeDamageInfo info(glow.Get() ? static_cast<CBaseEntity *>(glow.Get()) : weapon.Get(),
                    owner.Get(), weapon.Get(), vec3_origin, trace.endpos,
                    target->IsBaseObject() ? damage * 0.2f : damage, type);
                info.SetReportedPosition(owner->GetAbsOrigin());
                target->TakeDamage(info);
            }
            origin = end;
            if (glow.Get())
                glow->SetAbsOrigin(origin);
            return true;
        }
    };

    struct DisabledBuilding
    {
        CHandle<CBaseObject> object;
        float until;
    };

    struct BlastJump
    {
        CHandle<CTFPlayer> player;
        float spawn, last;
    };

    struct PlasmaBurn
    {
        CHandle<CTFWeaponBase> weapon;
        float spawn, end;
    };

    // None of these lifetimes depend on the launcher still being active.
    class OrdnanceSystem : public CAutoGameSystemPerFrame
    {
    public:
        OrdnanceSystem() : CAutoGameSystemPerFrame("SFM TF ordnance") {}
        CUtlVector<Ring> rings;
        CUtlVector<DisabledBuilding> buildings;
        BlastJump jumps[MAX_PLAYERS + 1]{};
        PlasmaBurn burns[MAX_PLAYERS + 1]{};

        void Disable(CBaseObject *object)
        {
            int i = 0;
            while (i < buildings.Count() && buildings[i].object.Get() != object)
                ++i;
            if (i == buildings.Count())
                buildings.AddToTail();
            buildings[i].object = object;
            buildings[i].until = gpGlobals->curtime + 4.f;
            object->SetDisabled(true);
        }

        void FrameUpdatePostEntityThink() override
        {
            for (int i = rings.Count() - 1; i >= 0; --i)
            {
                if (rings[i].Advance())
                    continue;
                if (rings[i].glow.Get())
                    UTIL_Remove(rings[i].glow.Get());
                rings.FastRemove(i);
            }
            for (int i = buildings.Count() - 1; i >= 0; --i)
            {
                CBaseObject *object = buildings[i].object.Get();
                if (object && gpGlobals->curtime < buildings[i].until)
                {
                    if (!object->IsDisabled())
                        object->SetDisabled(true);
                    continue;
                }
                if (object)
                    object->UpdateDisabledState(); // A sapper may still be attached.
                buildings.FastRemove(i);
            }
            for (int i = 1; i <= gpGlobals->maxClients; ++i)
            {
                BlastJump &state = jumps[i];
                CTFPlayer *p = state.player.Get();
                if (p && (!p->IsAlive() || p->GetSpawnTime() != state.spawn || p->GetWaterLevel() != WL_NotInWater ||
                    ((p->GetFlags() & FL_ONGROUND) && gpGlobals->curtime > state.last + 0.1f)))
                    state.player = nullptr;
            }
        }

        void LevelShutdownPostEntity() override
        {
            rings.Purge();
            buildings.Purge();
            for (auto &jump : jumps)
                jump.player = nullptr;
            for (auto &burn : burns)
                burn.weapon = nullptr;
        }
    } ordnance;

    void NoteBlast(CTFPlayer *player)
    {
        BlastJump &state = ordnance.jumps[player->entindex()];
        state.player = player;
        state.spawn = player->GetSpawnTime();
        state.last = gpGlobals->curtime;
    }
}

void PrecacheOrdnance()
{
    for (auto &model : models)
    {
        const char *path = filesystem->FileExists(model.retail, "GAME") ? model.retail : model.normal;
        model.loaded = filesystem->FileExists(path, "GAME") && CBaseEntity::PrecacheModel(path) > 0 ? path : nullptr;
    }
    glowMaterial = nullptr;
    const char *const sprites[] = { "sprites/light_glow02_add.vmt", "sprites/glow01.vmt", "sprites/light_glow02_noz.vmt" };
    for (const char *path : sprites)
    {
        if (filesystem->FileExists(UTIL_VarArgs("materials/%s", path), "GAME") && CBaseEntity::PrecacheModel(path) > 0)
        {
            glowMaterial = path;
            break;
        }
    }
}

void FireBison(CTFPlayer *player, CTFWeaponBase *weapon)
{
    auto *gun = static_cast<CTFWeaponBaseGun *>(weapon);
    Vector muzzle, forward;
    QAngle angles;
    gun->GetProjectileFireSetup(player, Vector(23.5f, 8.f, (player->GetFlags() & FL_DUCKING) ? 8.f : -3.f),
        &muzzle, &angles, false);
    trace_t trace;
    UTIL_TraceLine(player->EyePosition(), muzzle, MASK_SOLID_BRUSHONLY, player, COLLISION_GROUP_NONE, &trace);
    AngleVectors(angles, &forward);
    Ring &ring = ordnance.rings[ordnance.rings.AddToTail()];
    ring.owner = player;
    ring.weapon = weapon;
    ring.origin = trace.endpos;
    ring.velocity = forward * (1200.f * Attr(weapon, "mult_projectile_speed", 1.f));
    ring.previous = ring.nextHit = gpGlobals->curtime;
    ring.expires = gpGlobals->curtime + 12.f;
    ring.damage = GunDamage(weapon, 20.f);
    ring.type = DMG_BULLET | DMG_USEDISTANCEMOD | DMG_NOCLOSEDISTANCEMOD | DMG_PREVENT_PHYSICS_FORCE;
    if (weapon->IsCurrentAttackACrit())
        ring.type |= DMG_CRITICAL;
    ring.glow = EnergyGlow(ring.origin, player->GetTeamNumber(), weapon->IsCurrentAttackACrit());
}

void ConfigureRocket(CTFPlayer *player, CTFRocketLauncher *weapon, CTFBaseRocket *rocket)
{
    QAngle angles = rocket->GetAbsAngles();
    if (IsItem(weapon, "tf_weapon_particle_cannon"))
    {
        // The particle cannon's viewmodel is flipped in the SDK.
        Vector muzzle;
        weapon->GetProjectileFireSetup(player, Vector(23.5f, 8.f, (player->GetFlags() & FL_DUCKING) ? 8.f : -3.f),
            &muzzle, &angles, false);
        trace_t tr;
        UTIL_TraceLine(player->EyePosition(), muzzle, MASK_SOLID_BRUSHONLY, player, COLLISION_GROUP_NONE, &tr);
        rocket->SetAbsOrigin(tr.endpos);
        rocket->m_bSfmChargedShot = weapon->m_iSfmMode == ChargingPlasma;
        if (models[Plasma].loaded)
            rocket->SetModel(models[Plasma].loaded);
        if (auto *sprite = EnergyGlow(rocket->GetAbsOrigin(), player->GetTeamNumber(), rocket->m_bSfmChargedShot))
            sprite->SetParent(rocket);
    }
    else if (Attr(weapon, "mini_rockets") && models[AirStrike].loaded)
        rocket->SetModel(models[AirStrike].loaded);
    const float spread = Attr(weapon, "projectile_spread_angle");
    if (spread > 0.f)
    {
        angles.x += RandomFloat(-spread, spread);
        angles.y += RandomFloat(-spread, spread);
    }
    // CTFBaseRocket::Create hardcodes 1100. Update the initial interpolation
    // history as well, so fast rockets don't leave a stock-speed trail.
    Vector velocity;
    AngleVectors(angles, &velocity);
    velocity *= weapon->GetProjectileSpeed();
    rocket->SetAbsAngles(angles);
    rocket->SetAbsVelocity(velocity);
    rocket->SetupInitialTransmittedGrenadeVelocity(velocity);
    UTIL_SetSize(rocket, vec3_origin, vec3_origin);
}

void ConfigurePipe(CTFGrenadePipebombProjectile *pipe, CTFWeaponBase *weapon)
{
    const bool sticky = pipe->GetType() == TF_GL_MODE_REMOTE_DETONATE;
    // InitGrenade reads script damage directly, bypassing the gun modifiers.
    pipe->m_flFullDamage = GunDamage(weapon, pipe->m_flFullDamage);
    pipe->SetDamage(pipe->m_flFullDamage * (sticky ? 1.f : 0.6f));
    // Bypass the airborne sticky ramp here. It is evaluated at detonation.
    pipe->SetDamageRadius(pipe->CBaseGrenade::GetDamageRadius() * Attr(weapon, "mult_explosion_radius", 1.f));
    const char *model = nullptr;
    if (sticky)
    {
        if (Attr(weapon, "no_self_blast_dmg"))
            model = models[Practice].loaded;
        else if (Attr(weapon, "set_detonate_mode") == 1.f)
        {
            // Keep the client's selective-detonation list intact outside the
            // owner's PVS, as for defensive bombs in the SDK.
            pipe->SetTransmitState(FL_EDICT_ALWAYS);
            model = models[Scottish].loaded;
        }
        else if (Attr(weapon, "stickybomb_charge_damage_increase"))
            model = models[Quickie].loaded;
    }
    else
    {
        if (Attr(weapon, "grenade_no_spin"))
        {
            // The legacy factory applies both a local and a VPhysics impulse.
            pipe->SetLocalAngularVelocity(vec3_angle);
            const AngularImpulse zero(0.f, 0.f, 0.f);
            if (auto *physics = pipe->VPhysicsGetObject())
                physics->SetVelocity(nullptr, &zero);
        }
        float fuse = 2.f * Attr(weapon, "fuse_mult", 1.f);
        if (IsItem(weapon, "tf_weapon_cannon"))
        {
            model = models[Cannon].loaded;
            fuse = MAX(0.f, weapon->m_flSfmEnd - gpGlobals->curtime);
            if (fuse == 0.f && pipe->GetThrower())
            {
                // Detonate at the muzzle before the next physics step moves it.
                trace_t tr;
                UTIL_TraceLine(pipe->GetAbsOrigin(), pipe->GetThrower()->EyePosition(), MASK_SOLID, pipe,
                    COLLISION_GROUP_NONE, &tr);
                pipe->Explode(&tr, pipe->GetDamageType());
                return;
            }
        }
        else if (Attr(weapon, "grenade_no_bounce"))
            model = models[Bomber].loaded;
        pipe->SetDetonateTimerLength(fuse);
        if (fuse < 0.2f)
            pipe->SetNextThink(pipe->GetDetonateTime());
    }
    if (model)
    {
        pipe->SetModel(model);
        UTIL_SetSize(pipe, Vector(-2, -2, -2), Vector(2, 2, 2));
    }
}

namespace
{
    void ApplyBlastBonus(CTFPlayer *victim, CTFWeaponBase *source, WeaponDamage &info)
    {
        int type = info.GetDamageType();
        bool mini = Attr(source, "mini_crit_airborne") && OrdnanceBlastJumping(victim);
        if (auto *rocket = dynamic_cast<CTFBaseRocket *>(info.GetInflictor()))
        {
            if (IsItem(source, "tf_weapon_particle_cannon") && (rocket->m_bSfmChargedShot || (type & DMG_CRITICAL)))
            {
                type &= ~DMG_CRITICAL;
                mini = true;
            }
            if (rocket->GetReflected())
                mini = true;
        }
        if (auto *pipe = dynamic_cast<CTFGrenadePipebombProjectile *>(info.GetInflictor()))
        {
            if (pipe->SfmDoubleDonk(victim) || (pipe->GetReflected() && pipe->GetType() == TF_GL_MODE_REGULAR))
                mini = true;
        }
        info.SetDamageType(type);
        if (mini) info.miniCrit = true;
    }

    // Use the legacy line-of-sight and half-falloff rules for each target.
    // The old RadiusDamage API has only one radius and cannot report kills
    // or damage across targets, or treat buildings separately from players.
    float Splash(const CTakeDamageInfo &info, CBaseEntity *target, float radius, CBaseEntity *direct)
    {
        if (target == direct)
            return 1.f;
        const Vector origin = info.GetDamagePosition();
        Vector nearest;
        target->CollisionProp()->CalcNearestPoint(origin, &nearest);
        if ((nearest - origin).LengthSqr() > radius * radius)
            return 0.f;
        trace_t tr;
        const Vector spot = target->BodyTarget(origin, false);
        const int mask = MASK_SHOT & ~CONTENTS_HITBOX;
        UTIL_TraceLine(origin, spot, mask, info.GetInflictor(), COLLISION_GROUP_PROJECTILE, &tr);
        if (tr.startsolid && tr.m_pEnt && tr.m_pEnt != target)
            UTIL_TraceLine(origin, spot, mask, tr.m_pEnt, COLLISION_GROUP_PROJECTILE, &tr);
        if (tr.fraction != 1.f && tr.m_pEnt != target)
            return 0.f;
        const float distance = target->IsPlayer() ?
            MIN(origin.DistTo(target->WorldSpaceCenter()), origin.DistTo(target->GetAbsOrigin())) :
            origin.DistTo(tr.endpos);
        return RemapValClamped(distance, 0.f, radius, 1.f, 0.5f);
    }

    void Jump(const CTakeDamageInfo &info, CTFPlayer *owner, CTFWeaponBase *weapon,
              CBaseEntity *direct, bool hitEnemy, bool charged)
    {
        if (!owner || !owner->IsAlive())
            return;
        const bool rocket = weapon->GetWeaponID() == TF_WEAPON_ROCKETLAUNCHER;
        const float radius = rocket ? TF_ROCKET_RADIUS * (charged ? 1.33f : 1.f) : 146.f;
        const float fraction = Splash(info, owner, radius, direct);
        if (fraction <= 0.f)
            return;

        const float base = float(weapon->GetTFWpnData().GetWeaponData(TF_WEAPON_PRIMARY_MODE).m_nDamage);
        // TF's radius damage discounts pipes only. The player damage code
        // applies Soldier's separate airborne reduction after this step.
        const float damage = base * (rocket ? 1.f : 0.75f) * fraction;
        const float scale = hitEnemy ? 1.f : Attr(weapon, "rocket_jump_dmg_reduction", 1.f);
        const bool practice = Attr(weapon, "no_self_blast_dmg") != 0.f;
        CTakeDamageInfo self = info;
        self.SetDamage(damage * scale);
        self.SetRadius(radius);
        self.SetDamageType(info.GetDamageType() & ~(DMG_IGNITE | DMG_CRITICAL));
        Vector dir = owner->WorldSpaceCenter() - info.GetDamagePosition() + Vector(0, 0, 10);
        VectorNormalize(dir);
        CalculateExplosiveDamageForce(&self, dir, info.GetDamagePosition());
        if (practice || scale != 1.f)
        {
            // OnTakeDamage skips zero damage, and otherwise computes impulse
            // from the reduced health loss. Preserve the unmodified jump.
            self.AddDamageType(DMG_PREVENT_PHYSICS_FORCE);
            if (owner->GetMoveType() == MOVETYPE_WALK && !owner->m_Shared.InCond(TF_COND_DISGUISED))
            {
                float push = 9.f, forceDamage = damage;
                if (owner->IsPlayerClass(TF_CLASS_SOLDIER))
                {
                    const bool grounded = (owner->GetFlags() & FL_ONGROUND) != 0;
                    push = grounded ? tf_damageforcescale_self_soldier_badrj.GetFloat() : tf_damageforcescale_self_soldier_rj.GetFloat();
                    if (!grounded)
                        forceDamage *= tf_damagescale_self_soldier.GetFloat();
                }
                owner->ApplyAbsVelocityImpulse(dir * DamageForce(owner->WorldAlignSize(), forceDamage, push));
            }
        }
        NoteBlast(owner);
        if (weapon->GetTFPlayerOwner() == owner && IsItem(weapon, "tf_weapon_rocketlauncher_airstrike"))
            weapon->m_flSfmEnd = gpGlobals->curtime + 0.1f; // Allow a command for the ground flag to clear.
        if (!practice)
            owner->TakeDamage(self);
    }
}

void OrdnanceBlast(const CTakeDamageInfo &info, float radius, CBaseEntity *direct, bool charged)
{
    auto *weapon = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
    auto *owner = ToTFPlayer(info.GetAttacker());
    if (!weapon || !info.GetInflictor() || !info.GetAttacker())
        return;
    const Vector origin = info.GetDamagePosition();
    const bool plasma = IsItem(weapon, "tf_weapon_particle_cannon");
    const bool destroyStickies = Attr(weapon, "stickies_detonate_stickies") != 0.f;
    const int maxExtra = int(Attr(weapon, "clipsize_increase_on_kill"));
    int dealt = 0;
    if (info.GetDamage() > 0.f)
    {
        for (CEntitySphereQuery query(origin, radius); query.GetCurrentEntity(); query.NextEntity())
        {
            CBaseEntity *target = query.GetCurrentEntity();
            if (target == info.GetAttacker() || target == info.GetInflictor() ||
                target->m_takedamage == DAMAGE_NO || target->IsMarkedForDeletion())
                continue;

            const bool enemy = !target->InSameTeam(info.GetAttacker());
            if (destroyStickies && enemy && (target->GetFlags() & FL_GRENADE))
            {
                auto *sticky = dynamic_cast<CTFGrenadePipebombProjectile *>(target);
                if (sticky && sticky->GetType() == TF_GL_MODE_REMOTE_DETONATE && !sticky->IsEffectActive(EF_NODRAW))
                {
                    trace_t tr;
                    UTIL_TraceLine(origin, sticky->GetAbsOrigin(), MASK_SOLID_BRUSHONLY, info.GetInflictor(), COLLISION_GROUP_NONE, &tr);
                    if (tr.fraction == 1.f)
                    {
                        sticky->Fizzle();
                        sticky->Detonate();
                    }
                    continue;
                }
            }

            const float scale = Splash(info, target, radius, direct);
            if (scale <= 0.f)
                continue;
            CTakeDamageInfo hit = info;
            hit.ScaleDamage(scale);
            hit.SetRadius(radius);
            if (charged)
                hit.AddDamageType(DMG_IGNITE);
            if (target->IsBaseObject())
            {
                hit.ScaleDamage(plasma ? 0.2f : Attr(weapon, "mult_dmg_vs_buildings", 1.f));
                if (charged && enemy)
                {
                    if (auto *building = dynamic_cast<CBaseObject *>(target))
                        ordnance.Disable(building);
                }
            }
            CTFPlayer *victim = ToTFPlayer(target);
            const Vector spot = target->BodyTarget(origin, false);
            Vector dir = spot - origin;
            VectorNormalize(dir);
            CalculateExplosiveDamageForce(&hit, dir, origin);
            int inherited = 0;
            if (maxExtra && victim && enemy)
            {
                auto *primary = SlotWeapon(victim, Primary);
                auto *sword = SlotWeapon(victim, Melee);
                if (Attr(primary, "clipsize_increase_on_kill"))
                    inherited = primary->m_iSfmCount;
                else if (Attr(sword, "decapitate_type"))
                    inherited = sword->m_iSfmCount;
            }
            const int before = target->GetHealth();
            target->TakeDamage(hit);
            target->TraceAttackToTriggers(hit, origin, spot, dir);
            if (!victim || !enemy || before <= 0 || victim->GetHealth() >= before)
                continue;
            if (charged && victim->m_Shared.InCond(TF_COND_BURNING) && victim->m_Shared.GetBurnAttacker() == owner)
            {
                PlasmaBurn &burn = ordnance.burns[victim->entindex()];
                burn.weapon = weapon;
                burn.spawn = victim->GetSpawnTime();
                burn.end = gpGlobals->curtime + 6.f;
            }
            dealt += before - victim->GetHealth();
            if (maxExtra && !victim->IsAlive() && owner && owner->IsAlive() && weapon->GetTFPlayerOwner() == owner)
                weapon->m_iSfmCount = MIN(maxExtra, weapon->m_iSfmCount + 1 + inherited);
        }
    }

    // Black Box healing is capped once for the entire rocket.
    const float heal = Attr(weapon, "add_health_on_radius_damage");
    if (heal > 0.f && dealt > 0 && owner && owner->IsAlive() && weapon->GetTFPlayerOwner() == owner)
    {
        const float base = float(weapon->GetTFWpnData().GetWeaponData(TF_WEAPON_PRIMARY_MODE).m_nDamage);
        owner->TakeHealth(int(heal * MIN(1.f, dealt / MAX(1.f, base))), DMG_GENERIC);
    }
    Jump(info, owner, weapon, direct, dealt > 0, charged);
}

bool OrdnanceBlastJumping(CTFPlayer *player)
{
    if (!player || !player->IsAlive() || (player->GetFlags() & FL_ONGROUND) || player->GetWaterLevel() != WL_NotInWater)
        return false;
    const BlastJump &jump = ordnance.jumps[player->entindex()];
    return jump.player.Get() == player && jump.spawn == player->GetSpawnTime();
}

void OrdnanceDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, WeaponDamage &info)
{
    const int type = info.GetDamageType();
    if (info.GetDamage() <= 0.f)
        return;
    if ((type & DMG_BLAST) && attacker && !victim->InSameTeam(attacker) && source && source->m_iSfmDefinition >= 0)
        ApplyBlastBonus(victim, source, info);
    if ((type & DMG_BLAST) && !(type & DMG_PREVENT_PHYSICS_FORCE))
        NoteBlast(victim);

    // Limit only ticks still attributed to this charged shot. Another source
    // of fire must be allowed to take over the normal burning condition.
    if (!(type & DMG_BURN) || info.GetDamageCustom() != TF_DMG_CUSTOM_BURNING ||
        !attacker || !IsItem(source, "tf_weapon_particle_cannon"))
        return;
    PlasmaBurn &burn = ordnance.burns[victim->entindex()];
    if (burn.weapon.Get() != source || burn.spawn != victim->GetSpawnTime())
        return;
    if (gpGlobals->curtime >= burn.end)
    {
        info.SetDamage(0.f);
        victim->m_Shared.RemoveCond(TF_COND_BURNING);
        burn.weapon = nullptr;
    }
    else
        info.ScaleDamage(4.f / TF_BURNING_DMG);
}
}
