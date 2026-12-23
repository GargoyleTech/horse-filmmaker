#include "cbase.h"
#include "weapon_runtime.h"
#include "flames.h"
#include "tf_projectile_flare.h"
#include "tf_weapon_grenade_pipebomb.h"
#include "tf_gamerules.h"
#include "tf_fx.h"
#include "collisionutils.h"
#include "particle_parse.h"

namespace SfmTf
{
// Inherit DT_TFProjectile_Flare for the model, team trail, interpolation and
// recording. Variant-specific collision and detonation are server-side.
class CSfmFlare : public CTFProjectile_Flare
{
    DECLARE_CLASS(CSfmFlare, CTFProjectile_Flare);
    bool spent = false;
    bool bounced = false;

    void Bounce(CTFPlayer *target)
    {
        bounced = true;
        SetCollisionGroup(COLLISION_GROUP_DEBRIS);
        const bool burning = target->m_Shared.InCond(TF_COND_BURNING);
        Vector velocity = GetAbsVelocity();
        CBaseEntity *owner = GetOwnerEntity();
        m_hEnemy = target;
        CTakeDamageInfo hit(this, owner, GetLauncher(), vec3_origin, GetAbsOrigin(), GetDamage(),
                            GetDamageType() | DMG_PREVENT_PHYSICS_FORCE, TF_DMG_CUSTOM_BURNING_FLARE);
        target->TakeDamage(hit);
        if (owner && !target->InSameTeam(owner) && target->IsAlive())
        {
            Vector dir = velocity;
            VectorNormalize(dir);
            dir.z = 1.0f;
            if (target->GetGroundEntity())
                target->m_Shared.StunPlayerMovement(0.5f, 0.f);
            target->SetGroundEntity(nullptr);
            target->RemoveFlag(FL_ONGROUND);
            target->ApplyAbsVelocityImpulse(dir * (burning ? 400.f : 100.f));
        }
        velocity.x *= 0.07f;
        velocity.y *= 0.07f;
        velocity.z = 100.f;
        SetAbsVelocity(velocity + RandomVector(-2.f, 2.f));
        QAngle angles;
        VectorAngles(velocity, angles);
        SetAbsAngles(angles);
        SetLocalAngularVelocity(QAngle(RandomFloat(180.f, 720.f), RandomFloat(-720.f, -180.f), RandomFloat(180.f, 720.f)));
        EmitSound("TFPlayer.FlareImpact");
    }

    // TF2 uses a separate, fixed radius for jumping. Legacy RadiusDamage
    // has no self-only radius and would apply another push in OnTakeDamage.
    void FlareJump(CTFPlayer *owner, CTFWeaponBase *launcher, const Vector &origin)
    {
        if (!owner || !owner->IsAlive() || owner->m_Shared.InCond(TF_COND_INVULNERABLE))
            return;
        const float distance = MIN(origin.DistTo(owner->GetAbsOrigin()), origin.DistTo(owner->WorldSpaceCenter()));
        if (distance > 100.f)
            return;
        trace_t tr;
        UTIL_TraceLine(origin, owner->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr);
        if (tr.DidHit())
            return;
        const float damage = RemapValClamped(distance, 0.f, 100.f, GetDamage(), 0.5f * GetDamage());
        const float self = damage * Attr(launcher, "blast_dmg_to_self", 1.f);
        CTakeDamageInfo info(this, owner, launcher, vec3_origin, origin, self,
                             DMG_BLAST | DMG_PREVENT_PHYSICS_FORCE, TF_DMG_CUSTOM_BURNING_FLARE);
        owner->TakeDamage(info);
        if (!owner->IsAlive())
            return;
        Vector direction = owner->WorldSpaceCenter() - origin + Vector(0, 0, 10);
        VectorNormalize(direction);
        const Vector size = owner->WorldAlignSize();
        const float volume = MAX(size.x * size.y * size.z, 1.f);
        const float push = MIN(1000.f, damage * 8.5f * (48.f * 48.f * 82.f) / volume);
        owner->ApplyAbsVelocityImpulse(direction * push * Attr(launcher, "mult_dmgself_push_force", 1.f));
    }

    void BreakStickies(const Vector &origin, float radius)
    {
        for (CEntitySphereQuery it(origin, radius); it.GetCurrentEntity(); it.NextEntity())
        {
            auto *pipe = dynamic_cast<CTFGrenadePipebombProjectile *>(it.GetCurrentEntity());
            if (!pipe || pipe->GetType() != TF_GL_MODE_REMOTE_DETONATE || pipe->InSameTeam(this) ||
                pipe->GetAbsOrigin().DistToSqr(origin) > radius * radius)
                continue;
            trace_t tr;
            UTIL_TraceLine(origin, pipe->GetAbsOrigin(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &tr);
            if (!tr.DidHit())
            {
                pipe->Fizzle();
                pipe->Detonate();
            }
        }
    }

public:
    int mode = NormalFlare;

    unsigned int PhysicsSolidMaskForEntity() const override
    {
        // The second Scorch hit comes from its ground explosion.
        return bounced ? MASK_SOLID_BRUSHONLY : BaseClass::PhysicsSolidMaskForEntity();
    }

    void Burst(bool selfOnly, const Vector &normal)
    {
        if (spent || IsMarkedForDeletion())
            return;
        spent = true;
        SetTouch(nullptr);
        SetThink(nullptr);
        AddSolidFlags(FSOLID_NOT_SOLID);
        const Vector origin = GetAbsOrigin() + normal;
        auto *owner = ToTFPlayer(GetOwnerEntity());
        auto *launcher = dynamic_cast<CTFWeaponBase *>(GetLauncher());
        if (owner && !selfOnly)
        {
            const float radius = 110.f * Attr(launcher, "mult_explosion_radius", 1.f);
            CTakeDamageInfo info(this, owner, launcher, vec3_origin, origin, GetDamage(),
                                 GetDamageType() | DMG_HALF_FALLOFF, TF_DMG_CUSTOM_BURNING_FLARE);
            TFGameRules()->RadiusDamage(info, origin, radius, CLASS_NONE, owner);
            BreakStickies(origin, radius);
        }
        FlareJump(owner, launcher, origin);
        CPVSFilter filter(origin);
        TE_TFExplosion(filter, 0.f, origin, normal, TF_WEAPON_FLAREGUN, entindex());
        const char *particle = selfOnly ? "Explosions_MA_FlyingEmbers" : "ExplosionCore_MidAir_Flare";
        if (FlameParticle(particle))
            DispatchParticleEffect(particle, origin, vec3_angle);
        FlameSound(this, selfOnly ? "Weapon_Detonator.DetonateWorld" : "Weapon_Detonator.Detonate");
        UTIL_Remove(this);
    }

    void Explode(trace_t *trace, CBaseEntity *other) override
    {
        if (spent || !other)
            return;
        CTFPlayer *player = ToTFPlayer(other);
        if (mode == ScorchShot && player && !bounced)
        {
            Bounce(player);
            return;
        }
        if (!player && (mode == Detonator || mode == ScorchShot))
        {
            if (!m_hEnemy.Get())
                m_hEnemy = other;
            if (other->m_takedamage != DAMAGE_NO)
                other->TakeDamage(CTakeDamageInfo(this, GetOwnerEntity(), GetLauncher(), vec3_origin, GetAbsOrigin(),
                                                 GetDamage(), GetDamageType(), TF_DMG_CUSTOM_BURNING_FLARE));
            // A Detonator impact can jump its owner. Only manual detonation
            // burns bystanders. Scorch Shot always bursts on world impact.
            Burst(mode == Detonator, trace->plane.normal);
            return;
        }
        if (mode == NormalFlare && player && player->m_Shared.InCond(TF_COND_BURNING))
            SetCritical(true);
        if (mode == Manmelter && FlameParticle("drg_manmelter_impact"))
            DispatchParticleEffect("drg_manmelter_impact", trace->endpos, vec3_angle);
        spent = true;
        BaseClass::Explode(trace, other);
    }
};

LINK_ENTITY_TO_CLASS(sfm_tf_flare, CSfmFlare);

CBaseEntity *LaunchFlare(CTFPlayer *p, CTFWeaponBase *w, const Vector &origin, const QAngle &angles, float damage)
{
    auto *flare = static_cast<CSfmFlare *>(CBaseEntity::CreateNoSpawn("sfm_tf_flare", origin, angles, p));
    if (!flare)
        return nullptr;
    flare->mode = FlareType(w);
    flare->SetLauncher(w);
    flare->ChangeTeam(p->GetTeamNumber());
    flare->SetScorer(p);
    flare->SetCritical(w->IsCurrentAttackACrit());
    flare->SetDamage(damage);
    DispatchSpawn(flare);
    trace_t obstruction;
    UTIL_TraceLine(p->EyePosition(), origin, MASK_SOLID_BRUSHONLY, p, COLLISION_GROUP_NONE, &obstruction);
    if (obstruction.DidHit())
    {
        flare->SetAbsOrigin(obstruction.endpos);
        if (flare->mode == Detonator || flare->mode == ScorchShot)
            flare->Burst(flare->mode == Detonator, obstruction.plane.normal);
        else
            UTIL_Remove(flare);
        return nullptr;
    }
    Vector direction;
    AngleVectors(angles, &direction);
    const float scale = Attr(w, "mult_projectile_speed", 1.f);
    const Vector velocity = direction * (2000.f * scale);
    flare->SetAbsVelocity(velocity);
    flare->SetupInitialTransmittedGrenadeVelocity(velocity);
    flare->SetGravity(0.3f * scale);
    if (flare->mode == Manmelter && FlameParticle("drg_manmelter_projectile"))
        DispatchParticleEffect("drg_manmelter_projectile", PATTACH_ABSORIGIN_FOLLOW, flare);
    return flare;
}

void DetonateFlares(CTFPlayer *p, CTFWeaponBase *w)
{
    CBaseEntity *entity = nullptr;
    while ((entity = gEntList.FindEntityByClassname(entity, "sfm_tf_flare")) != nullptr)
    {
        auto *flare = static_cast<CSfmFlare *>(entity);
        if (flare->mode == Detonator && flare->GetLauncher() == w && flare->GetOwnerEntity() == p)
            flare->Burst(false, vec3_origin);
    }
}
}

// Sweep a narrow ray against the world and an expanded ray against combat
// targets. A large solid hull would stop against doorways and fail to pierce.
class CSfmFireball : public CTFProjectile_Flare
{
    DECLARE_CLASS(CSfmFireball, CTFProjectile_Flare);
    DECLARE_DATADESC();
    CUtlVector<EHANDLE> hit;
    Vector start;
    float launched, lastMove;
    bool refunded = false;
    bool playedImpact = false;

    void Burn(CBaseEntity *entity, CTFPlayer *p, CTFWeaponBase *w, const Vector &pos, bool centered)
    {
        if (hit.Find(entity) != hit.InvalidIndex())
            return;
        CTFPlayer *player = ToTFPlayer(entity);
        if (entity->InSameTeam(p))
        {
            if (player)
                SfmTf::LightArrow(player);
            return;
        }
        if (player && player->m_Shared.InCond(TF_COND_INVULNERABLE))
            return;
        trace_t visible;
        UTIL_TraceLine(pos, entity->WorldSpaceCenter(), MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_NONE, &visible);
        if (visible.DidHit())
            return;
        hit.AddToTail(entity);
        const bool bonus = !player || (centered && player->m_Shared.InCond(TF_COND_BURNING));
        int type = DMG_IGNITE | DMG_USEDISTANCEMOD | DMG_NOCLOSEDISTANCEMOD;
        if (GetDamageType() & DMG_CRITICAL)
            type |= DMG_CRITICAL;
        CTakeDamageInfo info(this, p, w, vec3_origin, pos, GetDamage() * (bonus ? 3.f : 1.f),
                             type, TF_DMG_CUSTOM_BURNING);
        info.SetReportedPosition(p->GetAbsOrigin());
        entity->TakeDamage(info);
        if (!refunded && w && w->GetOwner() == p && !GetReflected())
        {
            SfmTf::AcceleratePressure(w);
            refunded = true;
        }
        if (SfmTf::FlameParticle("torch_player_burn"))
            DispatchParticleEffect("torch_player_burn", pos, vec3_angle);
        if (bonus && !playedImpact)
        {
            SfmTf::FlameSound(this, "Weapon_DragonsFury.BonusDamage");
            playedImpact = true;
        }
    }

public:
    int GetWeaponID() const override { return TF_WEAPON_FLAMETHROWER; }

    void Spawn() override
    {
        BaseClass::Spawn();
        SetSolid(SOLID_BBOX);
        AddSolidFlags(FSOLID_TRIGGER | FSOLID_NOT_SOLID);
        SetRenderMode(kRenderNone);
        SetTouch(nullptr);
        SetMoveType(MOVETYPE_NONE);
        start = GetAbsOrigin();
        launched = lastMove = gpGlobals->curtime;
        SetThink(&CSfmFireball::Flight);
        SetNextThink(launched + gpGlobals->interval_per_tick);
    }

    void Flight()
    {
        auto *p = ToTFPlayer(GetOwnerEntity());
        auto *w = dynamic_cast<CTFWeaponBase *>(GetLauncher());
        const float now = gpGlobals->curtime;
        const Vector origin = GetAbsOrigin();
        const float remaining = 500.f - origin.DistTo(start);
        if (!p || now - launched >= 0.5f || remaining <= 0.01f || (UTIL_PointContents(origin, MASK_WATER) & MASK_WATER))
        {
            UTIL_Remove(this);
            return;
        }
        // Use current velocity so an airblast can redirect the next sweep.
        Vector dir = GetAbsVelocity();
        const float speed = VectorNormalize(dir);
        const float step = MIN((now - lastMove) * speed, remaining);
        lastMove = now;
        trace_t world;
        UTIL_TraceLine(origin, origin + dir * step, MASK_SOLID_BRUSHONLY | MASK_WATER, this, COLLISION_GROUP_DEBRIS, &world);
        const Vector end = world.endpos;
        const Vector hull(22.5f, 22.5f, 22.5f);
        Ray_t sweep;
        sweep.Init(origin, end, -hull, hull);
        CBaseEntity *targets[64];
        const int count = UTIL_EntitiesInBox(targets, ARRAYSIZE(targets), VectorMin(origin, end) - hull,
                                             VectorMax(origin, end) + hull, FL_CLIENT | FL_OBJECT);
        for (int i = 0; i < count; ++i)
        {
            CBaseEntity *entity = targets[i];
            if (entity == p || !entity->IsAlive() || (!entity->IsPlayer() && !entity->IsBaseObject()))
                continue;
            const Vector mins = entity->GetAbsOrigin() + entity->WorldAlignMins();
            const Vector maxs = entity->GetAbsOrigin() + entity->WorldAlignMaxs();
            CBaseTrace touch, center;
            if (!IntersectRayWithBox(sweep, mins, maxs, 0.f, &touch))
                continue;
            // Test the center line ahead of the leading edge, as in the SDK.
            const bool centered = IntersectRayWithBox(origin, end - origin + dir * (0.5f * step),
                                                       mins, maxs, 0.f, &center);
            Burn(entity, p, w, touch.endpos, centered);
        }
        SetAbsOrigin(end);
        if (world.DidHit() || step >= remaining)
        {
            if (!(world.contents & MASK_WATER) && SfmTf::FlameParticle("projectile_fireball_end"))
                DispatchParticleEffect("projectile_fireball_end", end, GetAbsAngles());
            UTIL_Remove(this);
        }
        else
            SetNextThink(now + gpGlobals->interval_per_tick);
    }
};

LINK_ENTITY_TO_CLASS(tf_projectile_balloffire, CSfmFireball);
BEGIN_DATADESC(CSfmFireball)
    DEFINE_THINKFUNC(Flight),
END_DATADESC()

namespace SfmTf
{
void LaunchFireball(CTFPlayer *p, CTFWeaponBase *w)
{
    Vector forward, right, up;
    AngleVectors(p->EyeAngles(), &forward, &right, &up);
    const Vector eye = p->Weapon_ShootPosition();
    const Vector origin = eye + forward * 3.f + right * 7.f - up * 9.f;
    trace_t wall;
    UTIL_TraceLine(eye, origin, MASK_SOLID_BRUSHONLY, p, COLLISION_GROUP_NONE, &wall);
    if (wall.DidHit())
        return;
    Vector dir = eye + forward * 500.f - origin;
    VectorNormalize(dir);
    QAngle angles;
    VectorAngles(dir, angles);
    auto *ball = static_cast<CSfmFireball *>(CBaseEntity::CreateNoSpawn("tf_projectile_balloffire", origin, angles, p));
    if (!ball)
        return;
    const bool crit = p->m_Shared.InCond(TF_COND_CRITBOOSTED);
    ball->SetLauncher(w);
    ball->SetScorer(p);
    ball->ChangeTeam(p->GetTeamNumber());
    ball->SetCritical(crit);
    ball->SetDamage(GunDamage(w, 25.f));
    DispatchSpawn(ball);
    ball->SetAbsVelocity(dir * 3000.f);
    ball->SetupInitialTransmittedGrenadeVelocity(dir * 3000.f);
    const char *fx = crit ? (p->GetTeamNumber() == TF_TEAM_BLUE ? "projectile_fireball_crit_blue" :
                             "projectile_fireball_crit_red") : "projectile_fireball";
    if (FlameParticle(fx))
        DispatchParticleEffect(fx, PATTACH_ABSORIGIN_FOLLOW, ball);
}
}
