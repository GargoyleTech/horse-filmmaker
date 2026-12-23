#include "cbase.h"
#include "weapon_runtime.h"
#include "engineer.h"
#include "tf_weaponbase_gun.h"
#include "ilagcompensationmanager.h"

namespace SfmTf
{
namespace
{
// The Pomson stops on an enemy. An orb passes through players and zaps
// independently of the movement trace. Neither can travel through a wall.
class EnergyFilter : public CTraceFilterSimple
{
public:
    EnergyFilter(CTFPlayer *owner, bool orb)
        : CTraceFilterSimple(owner, COLLISION_GROUP_NONE), team(owner->GetTeamNumber()), ball(orb) {}
    bool ShouldHitEntity(IHandleEntity *handle, int mask) override
    {
        CBaseEntity *other = EntityFromEntityHandle(handle);
        if (other && ((ball && other->IsPlayer()) ||
            ((other->IsBaseObject() || other->IsPlayer()) && other->GetTeamNumber() == team) ||
            other->GetCollisionGroup() == TFCOLLISION_GROUP_ROCKETS))
            return false;
        return CTraceFilterSimple::ShouldHitEntity(handle, mask);
    }
private:
    int team;
    bool ball;
};

class CEngineerShot : public CBaseEntity
{
public:
    DECLARE_CLASS(CEngineerShot, CBaseEntity);

    void Launch(CTFPlayer *owner, CTFWeaponBase *weapon, const Vector &direction, bool ball)
    {
        orb = ball;
        launcher = weapon;
        ChangeTeam(owner->GetTeamNumber());
        SetMoveType(MOVETYPE_NONE);
        SetSolid(SOLID_BBOX);
        AddSolidFlags(FSOLID_NOT_SOLID);
        SetCollisionGroup(TFCOLLISION_GROUP_ROCKETS);
        UTIL_SetSize(this, Vector(-1, -1, -1), Vector(1, 1, 1));
        AddEffects(EF_NODRAW);
        if (orb)
            AddFlag(FL_GRENADE);
        // The Pyro's deflection path can redirect an orb via SetAbsVelocity.
        // Pomson rings deliberately don't advertise FL_GRENADE.
        SetAbsVelocity(direction * ((orb ? 700.0f : 1200.0f) * Attr(weapon, "mult_projectile_speed", 1)));
        critical = !orb && weapon->IsCurrentAttackACrit();
        damage = GunDamage(weapon, orb ? 15.0f : 60.0f);
        trail = GetAbsOrigin();
        lastMove = nextZap = nextSweep = nextBeam = gpGlobals->curtime;
        expires = lastMove + (orb ? 1.2f : 8.0f);
        SetThink(&CEngineerShot::FlightThink);
        SetNextThink(lastMove + gpGlobals->interval_per_tick);
    }

    int UpdateTransmitState() override { return SetTransmitState(FL_EDICT_DONTSEND); }

private:
    CHandle<CTFWeaponBase> launcher;
    Vector trail;
    float lastMove, nextZap, nextSweep, nextBeam, expires, damage;
    bool orb, critical;

    void Hit(CTFPlayer *owner, CBaseEntity *target, const Vector &position)
    {
        int type = orb ? DMG_SHOCK : DMG_BULLET | DMG_USEDISTANCEMOD |
                   DMG_NOCLOSEDISTANCEMOD | DMG_PREVENT_PHYSICS_FORCE;
        if (critical)
            type |= DMG_CRITICAL;
        float amount = target->IsBaseObject() ? damage * 0.2f : damage;
        CTakeDamageInfo info(this, owner, launcher.Get(), amount, type);
        info.SetDamagePosition(position);
        info.SetReportedPosition(owner->GetAbsOrigin());
        if (orb)
            EngineerBeam(GetTeamNumber(), GetAbsOrigin(), target->EyePosition(), 3.0f, 3.0f);
        target->TakeDamage(info);
    }

    void Zap(CTFPlayer *owner, int limit)
    {
        CBaseEntity *nearby[MAX_PLAYERS];
        int count = UTIL_EntitiesInSphere(nearby, ARRAYSIZE(nearby), GetAbsOrigin(), 100.0f, FL_CLIENT);
        int hits = 0;
        for (int i = 0; i < count && hits < limit; ++i)
        {
            int j = RandomInt(i, count - 1);
            CTFPlayer *victim = ToTFPlayer(nearby[j]);
            nearby[j] = nearby[i];
            if (!victim || !victim->IsAlive() || InSameTeam(victim) ||
                victim->m_Shared.InCond(TF_COND_INVULNERABLE) || !FVisible(victim, MASK_OPAQUE))
                continue;
            Hit(owner, victim, GetAbsOrigin());
            ++hits;
        }
        if (hits && owner->IsAlive() && GetAbsOrigin().DistToSqr(owner->GetAbsOrigin()) < 80 * 80)
            Hit(owner, owner, GetAbsOrigin());
    }

    void Burst()
    {
        if (IsMarkedForDeletion())
            return;
        CTFPlayer *owner = ToTFPlayer(GetOwnerEntity());
        if (owner)
            Zap(owner, 16);
        UTIL_Remove(this);
    }

    bool Intercept()
    {
        // SFM's rockets, grenade projectiles, stickies and arrows mark
        // themselves FL_GRENADE. Never remove unrelated map entities.
        CBaseEntity *nearby[64];
        int count = UTIL_EntitiesInSphere(nearby, ARRAYSIZE(nearby), GetAbsOrigin(), 150.0f, FL_GRENADE);
        for (int i = 0; i < count; ++i)
        {
            CBaseEntity *other = nearby[i];
            if (!other || other == this || other->IsMarkedForDeletion() || InSameTeam(other) ||
                Q_strnicmp(other->GetClassname(), "tf_projectile_", 14) ||
                GetAbsOrigin().DistToSqr(other->GetAbsOrigin()) > 100 * 100 || !FVisible(other, MASK_SOLID))
                continue;
            EngineerBeam(GetTeamNumber(), GetAbsOrigin(), other->GetAbsOrigin(), 3.0f, 3.0f);
            if (auto *ball = dynamic_cast<CEngineerShot *>(other))
            {
                ball->Burst();
                Burst();
                return true;
            }
            // UpdateOnRemove takes care of the pipebomb launcher's handles.
            other->SetTouch(nullptr);
            other->AddEffects(EF_NODRAW);
            UTIL_Remove(other);
        }
        return false;
    }

    void FlightThink()
    {
        CTFPlayer *owner = ToTFPlayer(GetOwnerEntity());
        if (!owner || !InSameTeam(owner) || !IsInWorld())
        {
            UTIL_Remove(this);
            return;
        }
        const float now = gpGlobals->curtime;
        Vector start = GetAbsOrigin();
        Vector end = start + GetAbsVelocity() * MAX(0.0f, MIN(now, expires) - lastMove);
        lastMove = now;
        const float half = orb ? 2.0f : 1.0f;
        Vector bounds(half, half, half);
        trace_t tr;
        EnergyFilter filter(owner, orb);
        UTIL_TraceHull(start, end, -bounds, bounds, MASK_SHOT, &filter, &tr);
        SetAbsOrigin(tr.endpos);
        if (now >= nextBeam || tr.DidHit())
        {
            EngineerBeam(GetTeamNumber(), trail, tr.endpos, orb ? 16.0f : critical ? 7.0f : 4.0f, orb ? 2.0f : 0);
            trail = tr.endpos;
            nextBeam = now + 0.04f;
        }
        if (tr.DidHit() && (tr.surface.flags & SURF_SKY))
        {
            UTIL_Remove(this);
            return;
        }
        if (orb)
        {
            if (tr.DidHit() || now >= expires)
            {
                Burst();
                return;
            }
            if (now >= nextSweep)
            {
                nextSweep = now + 0.1f;
                if (Intercept())
                    return;
                if (now >= nextZap)
                {
                    nextZap = now + 0.15f;
                    Zap(owner, 2);
                }
            }
        }
        else if (tr.DidHit() || now >= expires)
        {
            if (tr.m_pEnt && !tr.m_pEnt->IsWorld() && tr.m_pEnt->m_takedamage)
                Hit(owner, tr.m_pEnt, tr.endpos);
            UTIL_Remove(this);
            return;
        }
        SetNextThink(now + gpGlobals->interval_per_tick);
    }
};

LINK_ENTITY_TO_CLASS(sfm_tf_pomson_ring, CEngineerShot);
LINK_ENTITY_TO_CLASS(tf_projectile_mechanicalarmorb, CEngineerShot);

void LaunchEnergy(CTFPlayer *p, CTFWeaponBase *w, Vector start, const QAngle &angles, bool orb)
{
    trace_t tr;
    const Vector hull = orb ? Vector(8, 8, 8) : Vector(1, 1, 1);
    UTIL_TraceHull(p->EyePosition(), start, -hull, hull, MASK_SOLID_BRUSHONLY, p, COLLISION_GROUP_NONE, &tr);
    if (tr.DidHit())
    {
        if (orb)
            return;
        start = p->EyePosition();
    }
    const char *name = orb ? "tf_projectile_mechanicalarmorb" : "sfm_tf_pomson_ring";
    auto *shot = static_cast<CEngineerShot *>(CBaseEntity::Create(name, start, angles, p));
    if (shot)
    {
        Vector forward;
        AngleVectors(angles, &forward);
        shot->Launch(p, w, forward, orb);
    }
}
}

void FirePomson(CTFPlayer *p, CTFWeaponBase *w)
{
    auto *gun = dynamic_cast<CTFWeaponBaseGun *>(w);
    if (!gun)
        return;
    Vector start;
    QAngle angles;
    gun->GetProjectileFireSetup(p, Vector(23.5f, 8.0f, -3.0f), &start, &angles, false);
    start.z -= 13.0f;
    LaunchEnergy(p, w, start, angles, false);
}

void FireShortCircuit(CTFPlayer *p, CTFWeaponBase *w, bool orb)
{
    Vector forward, right, up;
    AngleVectors(p->EyeAngles(), &forward, &right, &up);
    const Vector eye = p->EyePosition();
    if (orb)
    {
        LaunchEnergy(p, w, eye + forward * 40 + right * 15 - up * 10, p->EyeAngles(), true);
        return;
    }

    // Primary is a short hitscan shot. Projectile interception belongs to
    // the alternate orb only.
    p->NoteWeaponFired();
    lagcompensation->StartLagCompensation(p, LAG_COMPENSATE_BOUNDS);
    trace_t tr;
    UTIL_TraceLine(eye, eye + forward * 256, MASK_SHOT, p, COLLISION_GROUP_NONE, &tr);
    EngineerBeam(p->GetTeamNumber(), eye + forward * 16 + right * 7 - up * 9, tr.endpos, 2.5f, 2.0f);
    if (tr.m_pEnt && !tr.m_pEnt->IsWorld() && tr.m_pEnt->m_takedamage)
    {
        int type = DMG_BULLET | DMG_USEDISTANCEMOD;
        if (p->m_Shared.InCond(TF_COND_CRITBOOSTED))
            type |= DMG_CRITICAL;
        CTakeDamageInfo info(p, p, w, GunDamage(w, 10.0f), type);
        info.SetDamagePosition(tr.endpos);
        ClearMultiDamage();
        tr.m_pEnt->DispatchTraceAttack(info, forward, &tr);
        ApplyMultiDamage();
    }
    lagcompensation->FinishLagCompensation(p);
}
}
