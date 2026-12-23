#include "cbase.h"
#include "weapon_runtime.h"
#include "throwables.h"
#include "melee.h"
#include "tf_weaponbase_grenadeproj.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "particles/particles.h"
#include "particle_parse.h"
#include "shake.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

extern ISoundEmitterSystemBase *soundemitterbase;

namespace SfmTf
{
namespace Throwables
{
    struct Model
    {
        Kind kind;
        int variant;
        const char *modern;
        const char *legacy;
        const char *loaded;
    };

#define THROW_MODEL(kind, variant, name) {Kind::kind, variant, SFM_TF2_MODEL_PREFIX name, "models/" name, nullptr}
    static Model models[] = {
        // The numeric variants are ProjectileType_t in the modern SDK.
        THROW_MODEL(Jar, 22, "weapons/c_models/c_xms_urinejar.mdl"),
        THROW_MODEL(Jar, 24, "weapons/c_models/c_breadmonster/c_breadmonster.mdl"),
        THROW_MODEL(Milk, 25, "weapons/c_models/c_breadmonster/c_breadmonster_milk.mdl"),
        THROW_MODEL(Jar, 0, "weapons/c_models/urinejar.mdl"),
        THROW_MODEL(Milk, 0, "workshop/weapons/c_models/c_madmilk/c_madmilk.mdl"),
        THROW_MODEL(Gas, 0, "weapons/c_models/c_gascan/c_gascan.mdl"),
        THROW_MODEL(Cleaver, 0, "workshop_partner/weapons/c_models/c_sd_cleaver/c_sd_cleaver.mdl"),
        THROW_MODEL(Baseball, 0, "weapons/w_models/w_baseball.mdl"),
        THROW_MODEL(Ornament, 0, "weapons/c_models/c_xms_festive_ornament.mdl"),
        THROW_MODEL(Sandwich, 0, "items/plate.mdl"),
        THROW_MODEL(Chocolate, 0, "workshop/weapons/c_models/c_chocolate/plate_chocolate.mdl"),
        THROW_MODEL(Steak, 0, "workshop/weapons/c_models/c_buffalo_steak/plate_buffalo_steak.mdl"),
        THROW_MODEL(Robot, 0, "items/plate_robo_sandwich.mdl"),
        THROW_MODEL(Festive, 0, "items/plate_sandwich_xmas.mdl"),
        THROW_MODEL(Banana, 0, "items/banana/plate_banana.mdl"),
        THROW_MODEL(Fishcake, 0, "workshop/weapons/c_models/c_fishcake/plate_fishcake.mdl"),
        // Fallbacks for profiles that mount only a subset of the retail models.
        THROW_MODEL(None, 0, "weapons/w_models/w_grenade_grenadelauncher.mdl"),
        THROW_MODEL(None, 1, "items/medkit_small.mdl"),
        THROW_MODEL(None, 2, "items/medkit_medium.mdl")
    };
#undef THROW_MODEL

    static const char *WorldModel(CTFWeaponBase *w, Kind k)
    {
        const int variant = int(Attr(w, "override_projectile_type"));
        const int fallback = Food(k) ? (Bar(k) || k == Kind::Banana ? 1 : 2) : 0;
        const char *plate = nullptr;
        for (const Model &model : models)
        {
            if (!model.loaded) continue;
            if (model.kind == k && (!model.variant || model.variant == variant)) return model.loaded;
            if (Food(k) && model.kind == Kind::Sandwich) plate = model.loaded;
            if (model.kind == Kind::None && model.variant == fallback) return plate ? plate : model.loaded;
        }
        return plate;
    }

    static const char *sounds[] = {
        "Jar.Explode", "Weapon_GasCan.Explode", "Cleaver.ImpactFlesh", "Cleaver.ImpactWorld",
        "BallBuster.OrnamentImpact", "BallBuster.HitBall", "BallBuster.HitFlesh", "BallBuster.HitWorld",
        "HealthKit.Touch", "BaseCombatCharacter.AmmoPickup", "TFPlayer.FlameOut", "Jar.Throw"
    };
    static const char *particles[] = {
        "peejar_impact", "peejar_impact_milk", "gas_can_impact_blue", "gas_can_impact_red",
        "gas_can_blue", "gas_can_red", "xms_ornament_smash_red", "xms_ornament_smash_blue",
        "peejar_trail_blu", "peejar_trail_red", "peejar_trail_blu_glow", "peejar_trail_red_glow",
        "stunballtrail_blue", "stunballtrail_red", "peejar_drips", "peejar_drips_milk",
        "gas_can_drips_red", "gas_can_drips_blue", "xms_ornament_glitter", "miss_text"
    };

    static bool HasSound(const char *name)
    {
        return soundemitterbase && soundemitterbase->GetSoundIndex(name) != soundemitterbase->InvalidIndex();
    }

    static void Sound(CBaseEntity *entity, const char *name)
    {
        if (HasSound(name)) entity->EmitSound(name);
    }

    static bool HasParticle(const char *name)
    {
        return g_pParticleSystemMgr && g_pParticleSystemMgr->FindParticleSystem(name);
    }

    static void Burst(const char *name, const Vector &origin)
    {
        if (HasParticle(name)) DispatchParticleEffect(name, origin, vec3_angle);
        else UTIL_Smoke(origin, 1.f, 12.f);
    }

    void SplashEffect(CTFPlayer *p, Kind k)
    {
        color32 tint = {255, 218, 37, 72};
        if (k == Kind::Milk) tint = {235, 248, 255, 80};
        if (k == Kind::Gas) tint = {145, 184, 86, 72};
        if (k == Kind::Cola) tint = {182, 76, 245, 88};
        UTIL_ScreenFade(p, tint, 0.5f, 0.1f, FFADE_IN);
    }

    void Drips(CTFPlayer *p, Kind k, bool start)
    {
        const char *name = k == Kind::Jar ? "peejar_drips" : k == Kind::Milk ? "peejar_drips_milk" :
            (p->GetTeamNumber() == TF_TEAM_BLUE ? "gas_can_drips_red" : "gas_can_drips_blue");
        if (!HasParticle(name)) return;
        if (start) DispatchParticleEffect(name, PATTACH_ABSORIGIN_FOLLOW, p);
        else StopParticleEffect(p, name);
    }

    static bool ClearPath(const Vector &start, const Vector &end, CBaseEntity *skip)
    {
        trace_t tr;
        CTraceFilterNoPlayers filter(skip, COLLISION_GROUP_PROJECTILE);
        UTIL_TraceLine(start, end, MASK_SHOT_HULL, &filter, &tr);
        return !tr.DidHit();
    }

} // namespace Throwables
} // namespace SfmTf

// The Gas Passer has an initial jar splash plus twenty short-lived puffs.
// Each falls, separates from its neighbours, and stops at brush geometry.
// A single cloud can only coat a given player once after the initial hit.
class CSfmGasCloud : public CBaseEntity
{
    DECLARE_CLASS(CSfmGasCloud, CBaseEntity);
    DECLARE_DATADESC();
public:
    using Kind = SfmTf::Throwables::Kind;

    struct Puff
    {
        Vector pos;
        EHANDLE effect;
        bool active = false;
    };
    Puff points[20];
    CHandle<CTFPlayer> touched[MAX_PLAYERS + 1];
    CHandle<CTFWeaponBase> weapon;
    float end, lastMove, nextSmoke;

    void Start(CTFWeaponBase *launcher)
    {
        weapon = launcher;
        end = gpGlobals->curtime + 5.f;
        lastMove = nextSmoke = gpGlobals->curtime;
        const char *name = GetTeamNumber() == TF_TEAM_BLUE ? "gas_can_blue" : "gas_can_red";
        bool show = SfmTf::Throwables::HasParticle(name);
        Vector origin = GetAbsOrigin();
        Vector center = origin + Vector(0, 0, 30);
        if (!SfmTf::Throwables::ClearPath(origin, center, this)) center = origin;

        for (auto &point : points)
        {
            point.pos = center + Vector(RandomFloat(-25, 25), RandomFloat(-25, 25), 0);
            if (!SfmTf::Throwables::ClearPath(center, point.pos, this)) point.pos = center;
            if (UTIL_PointContents(point.pos, MASK_WATER) & MASK_WATER) continue;
            point.active = true;
            if (!show) continue;
            CBaseEntity *fx = CBaseEntity::CreateNoSpawn("info_particle_system", point.pos, vec3_angle);
            if (!fx) continue;
            fx->KeyValue("effect_name", name);
            fx->KeyValue("start_active", "1");
            if (DispatchSpawn(fx) < 0) continue;
            fx->Activate();
            point.effect = fx;
        }
        SetThink(&CSfmGasCloud::Spread);
        SetNextThink(gpGlobals->curtime);
    }

    void UpdateOnRemove() override
    {
        for (auto &point : points)
            if (point.effect.Get()) UTIL_Remove(point.effect.Get());
        BaseClass::UpdateOnRemove();
    }

    void Move(Puff &point, float dt)
    {
        const Vector bottom = point.pos - Vector(0, 0, 25);
        trace_t tr;
        UTIL_TraceLine(bottom, bottom - Vector(0, 0, 125.f * dt), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr);
        if (!tr.startsolid) point.pos += tr.endpos - bottom;

        Vector away = vec3_origin;
        for (const auto &other : points)
        {
            if (!other.active || &point == &other) continue;
            Vector delta = point.pos - other.pos;
            if (delta.LengthSqr() < 47.5f * 47.5f) away += delta;
        }
        if (VectorNormalize(away) > 0.f)
        {
            Vector dest = point.pos + away * 10.f;
            if (SfmTf::Throwables::ClearPath(point.pos, dest, this)) point.pos = dest;
        }
        if (UTIL_PointContents(point.pos, MASK_WATER) & MASK_WATER)
        {
            point.active = false;
            if (point.effect.Get()) UTIL_Remove(point.effect.Get());
            point.effect = nullptr;
        }
        else if (point.effect.Get())
            point.effect->SetAbsOrigin(point.pos);
    }

    void Spread()
    {
        CTFPlayer *owner = ToTFPlayer(GetOwnerEntity());
        const float now = gpGlobals->curtime;
        if (!owner || now >= end)
        {
            UTIL_Remove(this);
            return;
        }
        for (auto &point : points)
        {
            if (!point.active) continue;
            Move(point, now - lastMove);
            if (point.active && !point.effect.Get() && now >= nextSmoke)
            {
                UTIL_Smoke(point.pos, 2.f, 6.f);
                nextSmoke = now + 0.25f;
            }
        }
        lastMove = now;

        for (int i = 1; i <= gpGlobals->maxClients; ++i)
        {
            auto *p = ToTFPlayer(UTIL_PlayerByIndex(i));
            if (!p || !p->IsAlive() || p->GetTeamNumber() == GetTeamNumber() || touched[i].Get() == p) continue;
            for (const auto &point : points)
            {
                if (!point.active) continue;
                Vector nearest;
                p->CollisionProp()->CalcNearestPoint(point.pos, &nearest);
                if ((nearest - point.pos).LengthSqr() > 25.f * 25.f || !SfmTf::Throwables::ClearPath(point.pos, nearest, this)) continue;
                touched[i] = p;
                SfmTf::Throwables::Coat(p, owner, weapon.Get(), Kind::Gas);
                break;
            }
        }
        SetNextThink(now + 0.05f);
    }
};
LINK_ENTITY_TO_CLASS(sfm_tf_gas_cloud, CSfmGasCloud);
BEGIN_DATADESC(CSfmGasCloud)
    DEFINE_THINKFUNC(Spread),
END_DATADESC()

namespace SfmTf
{
namespace Throwables
{

    static void JarSplash(CBaseEntity *projectile, const Vector &origin, CTFPlayer *owner, CTFWeaponBase *launcher, Kind k)
    {
        const bool gas = k == Kind::Gas;
        const bool blue = projectile->GetTeamNumber() == TF_TEAM_BLUE;
        Burst(gas ? (blue ? "gas_can_impact_blue" : "gas_can_impact_red") :
              (k == Kind::Milk ? "peejar_impact_milk" : "peejar_impact"), origin);
        Sound(projectile, gas ? "Weapon_GasCan.Explode" : "Jar.Explode");
        bool extinguishedAlly = false;
        CBaseEntity *list[MAX_PLAYERS + 1];
        int count = UTIL_EntitiesInSphere(list, ARRAYSIZE(list), origin, 200.f, FL_CLIENT);
        for (int i = 0; i < count; ++i)
        {
            auto *p = ToTFPlayer(list[i]);
            if (!p || !p->IsAlive() || !ClearPath(origin, p->WorldSpaceCenter(), projectile)) continue;
            if (p->GetTeamNumber() != projectile->GetTeamNumber())
                Coat(p, owner, launcher, k);
            else if (p->m_Shared.InCond(TF_COND_BURNING))
            {
                p->m_Shared.RemoveCond(TF_COND_BURNING);
                Sound(p, "TFPlayer.FlameOut");
                if (p != owner) extinguishedAlly = true;
            }
        }
        if (gas)
        {
            auto *cloud = static_cast<CSfmGasCloud *>(CBaseEntity::Create("sfm_tf_gas_cloud", origin, vec3_angle, owner));
            if (cloud)
            {
                cloud->ChangeTeam(projectile->GetTeamNumber());
                cloud->Start(launcher);
            }
        }
        else if (extinguishedAlly && launcher && launcher->GetTFPlayerOwner() == owner && Identify(launcher) == k)
        {
            // The SDK awards this once, only while progress is below the bonus.
            float fraction = 1.f - Attr(launcher, "extinguish_reduces_cooldown", 0.8f);
            if (fraction > 0 && launcher->m_flSfmMeter < 100.f * fraction)
                launcher->m_flSfmReady -= Recharge(launcher, k) * fraction;
        }
    }

    static void Shatter(CBaseEntity *projectile, const Vector &origin, CTFPlayer *owner, CTFWeaponBase *launcher)
    {
        Burst(projectile->GetTeamNumber() == TF_TEAM_BLUE ? "xms_ornament_smash_blue" : "xms_ornament_smash_red", origin);
        Sound(projectile, "BallBuster.OrnamentImpact");
        CBaseEntity *list[128];
        int count = UTIL_EntitiesInSphere(list, ARRAYSIZE(list), origin, 50.f, 0);
        for (int i = 0; i < count; ++i)
        {
            CBaseEntity *target = list[i];
            if (!target || target == projectile || target->m_takedamage == DAMAGE_NO ||
                (target != owner && target->GetTeamNumber() == projectile->GetTeamNumber())) continue;
            Vector nearest;
            target->CollisionProp()->CalcNearestPoint(origin, &nearest);
            float distance = (nearest - origin).Length();
            if (distance > 50.f || !ClearPath(origin, nearest, projectile)) continue;
            float damage = 15.f * 0.9f * (1.f - distance / 50.f);
            if (damage > 0)
                target->TakeDamage(CTakeDamageInfo(projectile, owner, launcher, vec3_origin, origin,
                                   damage, DMG_BLAST | DMG_PREVENT_PHYSICS_FORCE));
        }
    }
} // namespace Throwables
} // namespace SfmTf

// Use the shipped grenade send table, interpolation and VPhysics. Keeping
// FL_GRENADE and the base reflect-owner handle also allows legacy airblasts.
class CSfmThrownProjectile : public CTFWeaponBaseGrenadeProj
{
    DECLARE_CLASS(CSfmThrownProjectile, CTFWeaponBaseGrenadeProj);
    DECLARE_DATADESC();
public:
    using Kind = SfmTf::Throwables::Kind;
    Kind kind = Kind::None;
    float launched = 0.f;
    bool spent = false;
    bool pending = false;
    bool sky = false;
    Vector contact, direction;
    CHandle<CTFPlayer> target;
    int definition = -1;

    CTFPlayer *Owner()
    {
        auto *reflected = ToTFPlayer(GetReflectOwner());
        return reflected ? reflected : ToTFPlayer(GetThrower());
    }

    CTFWeaponBase *Launcher()
    {
        auto *w = dynamic_cast<CTFWeaponBase *>(GetLauncher());
        return w && w->m_iSfmDefinition == definition ? w : nullptr;
    }

    void Spawn() override
    {
        SetDetonateTimerLength(SfmTf::Throwables::Ball(kind) ? 15.f : 2.f);
        BaseClass::Spawn();
        AddSolidFlags(FSOLID_TRIGGER);
        AddFlag(FL_GRENADE);
        m_takedamage = DAMAGE_NO;
        launched = gpGlobals->curtime;
        SetTouch(&CSfmThrownProjectile::Hit);
    }

    void Trail()
    {
        bool blue = GetTeamNumber() == TF_TEAM_BLUE;
        const char *trail = SfmTf::Throwables::Ball(kind) ? (blue ? "stunballtrail_blue" : "stunballtrail_red") :
            kind == Kind::Cleaver ? (blue ? "peejar_trail_blu_glow" : "peejar_trail_red_glow") :
            (blue ? "peejar_trail_blu" : "peejar_trail_red");
        if (SfmTf::Throwables::HasParticle(trail)) DispatchParticleEffect(trail, PATTACH_ABSORIGIN_FOLLOW, this);
    }

    void Detonate() override
    {
        // Never allow a stock pipebomb explosion to inherit the damage of
        // the backing pistol or shotgun.
        if (pending) return;
        if (SfmTf::Throwables::Ball(kind) || kind == Kind::Cleaver) UTIL_Remove(this);
        else QueueImpact(nullptr, GetAbsOrigin(), GetAbsVelocity());
    }

    void QueueImpact(CTFPlayer *player, const Vector &where, const Vector &velocity)
    {
        if (spent || pending || IsMarkedForDeletion()) return;
        pending = true;
        target = player;
        contact = where;
        direction = velocity;
        VectorNormalize(direction);
        // Mutating physics state or dealing damage inside VPhysicsCollision
        // can destroy an object still in use by the physics solver.
        SetContextThink(&CSfmThrownProjectile::Impact, gpGlobals->curtime, "ThrowableImpact");
    }

    void VPhysicsCollision(int index, gamevcollisionevent_t *event) override
    {
        BaseClass::VPhysicsCollision(index, event);
        if (spent || pending) return;
        CBaseEntity *other = event->pEntities[1 - index];
        if (!other || other->IsPlayer() || other->IsSolidFlagSet(FSOLID_VOLUME_CONTENTS)) return;
        Vector point;
        event->pInternalData->GetContactPoint(point);
        Vector dir = event->preVelocity[index];
        VectorNormalize(dir);
        trace_t tr;
        UTIL_TraceLine(point - dir * 12.f, point + dir * 12.f, MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr);
        sky = tr.DidHit() && (tr.surface.flags & SURF_SKY);
        if (tr.DidHit() && !tr.startsolid) point = tr.endpos + tr.plane.normal;
        else point -= dir * 2.f;
        QueueImpact(nullptr, point, dir);
    }

    void Hit(CBaseEntity *other)
    {
        if (pending || !other || IsMarkedForDeletion()) return;
        auto *p = ToTFPlayer(other);
        if (!p || !p->IsAlive()) return;
        if (spent)
        {
            if (kind != Kind::Baseball || !p->IsPlayerClass(TF_CLASS_SCOUT)) return;
            auto *bat = SfmTf::SlotWeapon(p, SfmTf::Melee);
            if (SfmTf::Throwables::Identify(bat) != Kind::Baseball || bat->m_iSfmCount || bat->m_iSfmMode == SfmTf::Throwables::WindingUp) return;
            SfmTf::Throwables::Refill(bat);
            SfmTf::Throwables::Sound(p, "BaseCombatCharacter.AmmoPickup");
            UTIL_Remove(this);
            return;
        }
        if (p == Owner()) return;
        if (p->GetTeamNumber() == GetTeamNumber())
        {
            if (kind == Kind::Baseball || kind == Kind::Cleaver) return;
            bool burning = (kind == Kind::Jar || kind == Kind::Milk) && p->m_Shared.InCond(TF_COND_BURNING);
            if (!burning && gpGlobals->curtime < launched + 0.25f) return;
        }
        if ((SfmTf::Throwables::Ball(kind) || kind == Kind::Cleaver) && SfmTf::Throwables::Phased(p)) return;
        // The base grenade also calls Touch from its one-tick forward sweep.
        // Use the player's hull even when the projectile has not arrived yet.
        Vector point;
        p->CollisionProp()->CalcNearestPoint(GetAbsOrigin(), &point);
        QueueImpact(p, point, GetAbsVelocity());
    }

    void DirectHit(CTFPlayer *p, CTFPlayer *owner, CTFWeaponBase *w)
    {
        if (!p || !p->IsAlive() || p->GetTeamNumber() == GetTeamNumber() ||
            p->m_Shared.InCond(TF_COND_INVULNERABLE) ||
            p->m_Shared.InCond(TF_COND_INVULNERABLE_WEARINGOFF) || SfmTf::Throwables::Phased(p)) return;

        const float age = gpGlobals->curtime - launched;
        float damage = kind == Kind::Cleaver ? 50.f : 15.f;
        int flags = kind == Kind::Cleaver ? DMG_SLASH : DMG_CLUB;
        // Airblasts can upgrade the grenade to a full crit in flight.
        if ((GetDamageType() & DMG_CRITICAL) || (kind == Kind::Ornament && age >= 0.8f)) flags |= DMG_CRITICAL;
        if (kind == Kind::Baseball)
        {
            const float ratio = MIN(age / 0.8f, 1.f);
            if (ratio > 0.1f && p->GetWaterLevel() != WL_Eyes)
                p->m_Shared.StunPlayerMovement(MAX(2.f, 6.f * ratio) + (ratio >= 1.f ? 1.f : 0.f), 0.5f);
            if (ratio >= 1.f) damage *= 1.5f;
            SfmTf::Throwables::Sound(this, "BallBuster.HitFlesh");
        }
        else
        {
            SfmTf::Throwables::Bleed(p, owner, w);
            if (kind == Kind::Cleaver)
            {
                if (age >= 0.5f && w && w->GetTFPlayerOwner() == owner && !w->m_iSfmCount)
                    w->m_flSfmReady -= 1.5f;
                SfmTf::Throwables::Sound(this, "Cleaver.ImpactFlesh");
            }
            else if (SfmTf::Throwables::HasParticle("xms_ornament_glitter"))
                DispatchParticleEffect("xms_ornament_glitter", PATTACH_POINT_FOLLOW, p, "head");
        }
        // The bat's mult_dmg applies to swings only, not its projectile.
        CTakeDamageInfo info(this, owner, w, direction * damage, contact, damage, flags);
        p->TakeDamage(info);
    }

    void Impact()
    {
        CTFPlayer *owner = Owner();
        if (sky || !owner)
        {
            UTIL_Remove(this);
            return;
        }
        pending = false;
        spent = true;
        auto *w = Launcher();
        auto *p = target.Get();
        if (kind == Kind::Jar || kind == Kind::Milk || kind == Kind::Gas)
        {
            // The new gas cloud traces from inside the shattered can.
            SetSolidFlags(FSOLID_NOT_SOLID);
            SfmTf::Throwables::JarSplash(this, contact, owner, w, kind);
        }
        else
        {
            if (kind == Kind::Ornament) SfmTf::Throwables::Shatter(this, contact, owner, w);
            if (p) DirectHit(p, owner, w);
            if (kind == Kind::Baseball)
            {
                if (p) SetDetonateTimerLength(4.f);
                else SfmTf::Throwables::Sound(this, "BallBuster.HitWorld");
                StopParticleEffects(this);
                return;
            }
            if (kind == Kind::Cleaver && !p)
            {
                SfmTf::Throwables::Sound(this, "Cleaver.ImpactWorld");
                SetDetonateTimerLength(2.f);
                StopParticleEffects(this);
                return;
            }
        }
        UTIL_Remove(this);
    }
};
LINK_ENTITY_TO_CLASS(sfm_tf_thrown_projectile, CSfmThrownProjectile);
BEGIN_DATADESC(CSfmThrownProjectile)
    DEFINE_THINKFUNC(Impact),
    DEFINE_ENTITYFUNC(Hit),
END_DATADESC()

namespace SfmTf
{
namespace Throwables
{

    bool Launch(CTFPlayer *p, CTFWeaponBase *w, Kind k, const Vector &origin)
    {
        const char *model = WorldModel(w, k);
        if (!model) return false;
        Vector forward, right, up, velocity;
        AngleVectors(p->EyeAngles(), &forward, &right, &up);
        AngularImpulse spin(300, 0, 0);
        if (Ball(k) || k == Kind::Cleaver)
        {
            velocity = forward * 10.f + up;
            VectorNormalize(velocity);
            velocity *= 3000.f;
            spin.Init(0, k == Kind::Cleaver ? 500.f : RandomFloat(0, 100), 0);
        }
        else
        {
            velocity = forward * (k == Kind::Gas ? 2000.f : 1000.f) + up * (200.f + RandomFloat(-10, 10))
                       + right * RandomFloat(-10, 10);
        }
        velocity *= Attr(w, "mult_projectile_speed", 1.f);
        auto *shot = static_cast<CSfmThrownProjectile *>(CBaseEntity::CreateNoSpawn(
            "sfm_tf_thrown_projectile", origin, Ball(k) ? p->GetAbsAngles() : p->EyeAngles(), p));
        if (!shot) return false;
        shot->kind = k;
        shot->definition = w->m_iSfmDefinition;
        shot->SetThrower(p);
        shot->SetModel(model);
        if (DispatchSpawn(shot) < 0) return false;
        if (!shot->VPhysicsGetObject())
        {
            UTIL_Remove(shot);
            return false;
        }
        shot->InitGrenade(velocity, spin, p, w->GetTFWpnData());
        shot->SetLauncher(w);
        shot->SetDamage(0.f);
        shot->SetDamageRadius(0.f);
        if (Ball(k) || k == Kind::Cleaver)
        {
            w->CalcIsAttackCritical();
            shot->SetCritical(w->IsCurrentAttackACrit() || p->m_Shared.InCond(TF_COND_CRITBOOSTED));
        }
        if (k == Kind::Cleaver) shot->m_nSkin = w->m_nSkin.Get();
        shot->Trail();
        int sound = Ball(k) ? SPECIAL2 : SINGLE;
        if (ShootSound(w, sound)) w->WeaponSound(WeaponSound_t(sound));
        else Sound(p, Ball(k) ? "BallBuster.HitBall" : "Jar.Throw");

        // As in TossJarThink, immediately splash if the throw starts against
        // a brush. VPhysics otherwise resolves a spawn inside thin geometry.
        if (!Ball(k) && k != Kind::Cleaver)
        {
            Vector dir = velocity;
            VectorNormalize(dir);
            const Vector size(8, 8, 8);
            trace_t tr;
            UTIL_TraceHull(origin, origin + dir * 32.f, -size, size, MASK_SOLID_BRUSHONLY, p, COLLISION_GROUP_NONE, &tr);
            if (tr.DidHit())
            {
                shot->sky = (tr.surface.flags & SURF_SKY) != 0;
                shot->QueueImpact(nullptr, tr.endpos + tr.plane.normal, velocity);
            }
        }
        return true;
    }
} // namespace Throwables
} // namespace SfmTf

// A separate, non-respawning pickup avoids the legacy map item's respawn,
// achievement and team filters. The owner gets the lunch back, never HP.
class CSfmThrownLunch : public CBaseAnimating
{
    DECLARE_CLASS(CSfmThrownLunch, CBaseAnimating);
    DECLARE_DATADESC();
public:
    using Kind = SfmTf::Throwables::Kind;
    CHandle<CTFWeaponBase> weapon;
    CHandle<CTFPlayer> thrower;
    Kind kind;
    float thrown;

    void Spawn() override
    {
        BaseClass::Spawn();
        SetMoveType(MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_BOUNCE);
        SetSolid(SOLID_BBOX);
        SetSolidFlags(FSOLID_NOT_SOLID | FSOLID_TRIGGER | FSOLID_NOT_STANDABLE);
        SetCollisionGroup(COLLISION_GROUP_WEAPON);
        UTIL_SetSize(this, Vector(-17, -17, -10), Vector(17, 17, 10));
        SetGravity(1.f);
        SetElasticity(0.2f);
        SetFriction(0.8f);
        m_takedamage = DAMAGE_NO;
        thrown = gpGlobals->curtime;
        SetTouch(&CSfmThrownLunch::Pickup);
        SetThink(&CSfmThrownLunch::CheckLifetime);
        SetNextThink(thrown + 0.25f);
    }

    void CheckLifetime()
    {
        if (!thrower.Get() || !weapon.Get() || weapon->GetTFPlayerOwner() != thrower.Get() ||
            SfmTf::Throwables::Identify(weapon.Get()) != kind || gpGlobals->curtime >= thrown + 30.f || !IsInWorld())
            UTIL_Remove(this);
        else
            SetNextThink(gpGlobals->curtime + 0.25f);
    }

    void Pickup(CBaseEntity *other)
    {
        CTFPlayer *p = ToTFPlayer(other);
        if (!p || !p->IsAlive() || !weapon.Get() || IsMarkedForDeletion() ||
            !SfmTf::Throwables::ClearPath(GetAbsOrigin(), p->WorldSpaceCenter(), this)) return;
        if (p == thrower.Get())
        {
            if (gpGlobals->curtime < thrown + 0.3f || weapon->m_iSfmCount || SfmTf::Throwables::Identify(weapon.Get()) != kind) return;
            SfmTf::Throwables::Refill(weapon.Get());
            SfmTf::Throwables::Sound(p, "BaseCombatCharacter.AmmoPickup");
        }
        else
        {
            const float ratio = (SfmTf::Throwables::Bar(kind) || kind == Kind::Banana) ? 0.2f : 0.5f;
            // Match map health kits, including pack modifiers and melee bleed.
            float amount = ceilf(SfmTf::MeleePackHeal(p, ceilf(p->GetMaxHealth() * ratio)));
            int healed = p->TakeHealth(amount, DMG_GENERIC);
            bool used = SfmTf::Throwables::StopBleeding(p) || healed > 0;
            if (p->m_Shared.InCond(TF_COND_BURNING))
            {
                p->m_Shared.RemoveCond(TF_COND_BURNING);
                used = true;
            }
            if (kind == Kind::Ammo)
            {
                for (int slot = TF_AMMO_PRIMARY; slot <= TF_AMMO_METAL; ++slot)
                    if (p->GiveAmmo(int(ceilf(p->GetMaxAmmo(slot) * ratio)), slot, true)) used = true;
            }
            if (!used) return;
            if (healed) p->AdjustDrownDmg(-healed);
            SfmTf::Throwables::Sound(p, "HealthKit.Touch");
        }
        SetTouch(nullptr);
        UTIL_Remove(this);
    }
};
LINK_ENTITY_TO_CLASS(sfm_tf_thrown_lunch, CSfmThrownLunch);
BEGIN_DATADESC(CSfmThrownLunch)
    DEFINE_THINKFUNC(CheckLifetime),
    DEFINE_ENTITYFUNC(Pickup),
END_DATADESC()

namespace SfmTf
{
namespace Throwables
{

    bool DropFood(CTFPlayer *p, CTFWeaponBase *w, Kind k)
    {
        static CHandle<CSfmThrownLunch> plates[MAX_PLAYERS + 1];
        const char *model = WorldModel(w, k);
        if (!model) return false;
        Vector forward;
        AngleVectors(p->EyeAngles() + QAngle(-10, 0, 0), &forward);
        Vector pos = p->EyePosition() - Vector(0, 0, 8);
        auto *plate = static_cast<CSfmThrownLunch *>(CBaseEntity::CreateNoSpawn("sfm_tf_thrown_lunch", pos, vec3_angle));
        if (!plate) return false;
        plate->weapon = w;
        plate->thrower = p;
        plate->kind = k;
        plate->SetModel(model);
        if (DispatchSpawn(plate) < 0) return false;
        if (k == Kind::Robot || k == Kind::Festive || Bar(k)) plate->m_nSkin = p->GetTeamNumber() == TF_TEAM_BLUE;
        plate->SetAbsVelocity(forward * 500.f);
        auto &last = plates[p->entindex()];
        if (last.Get() && last->thrower.Get() == p) UTIL_Remove(last.Get());
        last = plate;
        return true;
    }
}
using namespace Throwables;

void PrecacheThrowables()
{
    for (Model &model : models)
    {
        model.loaded = nullptr;
        const char *path = filesystem->FileExists(model.modern, "GAME") ? model.modern : model.legacy;
        if (filesystem->FileExists(path, "GAME") && CBaseEntity::PrecacheModel(path) > 0)
            model.loaded = path;
    }
    for (const char *name : sounds)
        if (HasSound(name)) CBaseEntity::PrecacheScriptSound(name);
    for (const char *name : particles)
        if (HasParticle(name)) PrecacheParticleSystem(name);
}
}
