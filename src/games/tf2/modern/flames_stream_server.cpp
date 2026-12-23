#include "cbase.h"
#include "weapon_runtime.h"
#include "flames.h"
#include "tf_weapon_flamethrower.h"
#include "collisionutils.h"

// One server-only stream per firing weapon. The legacy weapon's networked
// firing state continues to drive the client particles and SFM recording.
class CSfmFlameStream : public CBaseEntity
{
    DECLARE_CLASS(CSfmFlameStream, CBaseEntity);
    DECLARE_DATADESC();

    struct Point
    {
        Vector origin, position, velocity, inherited;
        float start, life, lastMove;
        int type;
    };
    struct Contact
    {
        EHANDLE target;
        float lastDamage, heat;
    };
    CUtlVector<Point> points;
    CUtlVector<Contact> contacts;
    CHandle<CTFPlayer> attacker;
    CHandle<CTFFlameThrower> weapon;
    float speed, drag, lift, gravity, spread, lifetime, jitter, startSize, endSize, damage;
    bool backCrit;

public:
    int UpdateTransmitState() override { return SetTransmitState(FL_EDICT_DONTSEND); }

    void Init(CTFPlayer *p, CTFFlameThrower *w)
    {
        using SfmTf::Attr;
        attacker = p;
        weapon = w;
        speed = Attr(w, "flame_speed", 2450.f);
        drag = Attr(w, "flame_drag", 8.5f);
        lift = Attr(w, "flame_up_speed", 50.f);
        gravity = Attr(w, "flame_gravity");
        spread = DEG2RAD(Attr(w, "flame_spread_degree", 2.8f));
        lifetime = Attr(w, "flame_lifetime", 0.6f);
        jitter = Attr(w, "flame_random_life_time_offset", 0.1f);
        startSize = 12.f * Attr(w, "mult_flame_size", 1.f);
        endSize = 12.f * Attr(w, "mult_end_flame_size", 1.f);
        damage = SfmTf::GunDamage(w, 13.f);
        backCrit = Attr(w, "set_flamethrower_back_crit") != 0;
        SetSolid(SOLID_NONE);
        SetMoveType(MOVETYPE_NONE);
        SetThink(&CSfmFlameStream::Advance);
        SetNextThink(gpGlobals->curtime);
    }

    void Emit(const Vector &origin, int type)
    {
        Vector dir, right, up;
        AngleVectors(attacker->EyeAngles(), &dir, &right, &up);
        // Triangular spread inside a disk, as in the SDK's shot manipulator.
        float x, y;
        do
        {
            x = RandomFloat(-0.5f, 0.5f) + RandomFloat(-0.5f, 0.5f);
            y = RandomFloat(-0.5f, 0.5f) + RandomFloat(-0.5f, 0.5f);
        } while (x*x + y*y > 1.f);
        dir += spread * (right * x + up * y);
        Point &pt = points[points.AddToTail()];
        pt.origin = pt.position = origin;
        pt.velocity = dir * speed;
        pt.inherited = attacker->GetAbsVelocity();
        pt.start = pt.lastMove = gpGlobals->curtime;
        pt.life = lifetime + RandomFloat(-jitter, jitter);
        pt.type = type;
    }

    void Hit(CBaseEntity *entity, const Point &pt, float age, const Vector &position)
    {
        CTFPlayer *player = ToTFPlayer(entity);
        if (entity->InSameTeam(attacker.Get()))
        {
            if (player)
                SfmTf::LightArrow(player);
            return;
        }

        // Heat is specific to this weapon and target. Every touching point
        // contributes, but the target can take damage only once per 75 ms.
        const float now = gpGlobals->curtime;
        int index = 0;
        for (; index < contacts.Count(); ++index)
            if (contacts[index].target.Get() == entity)
                break;
        float scale = RemapValClamped(age, 0.f, 0.5f * pt.life, 1.f, 0.5f);
        if (index == contacts.Count())
        {
            Contact &entry = contacts[contacts.AddToTail()];
            entry.target = entity;
            entry.heat = 1.f;
            entry.lastDamage = now;
        }
        else
        {
            Contact &entry = contacts[index];
            entry.heat += RemapValClamped(age, 0.f, 0.02f, 2.f, 1.f);
            if (now - entry.lastDamage < 0.075f)
                return;
            entry.lastDamage = now;
            if (player)
                scale *= RemapValClamped(entry.heat, 10.f, 50.f, 0.5f, 1.f);
        }

        int type = pt.type;
        Vector direction = position - pt.origin;
        VectorNormalize(direction);
        if (player)
        {
            Vector facing;
            AngleVectors(player->GetAbsAngles(), &facing);
            facing.z = 0;
            VectorNormalize(facing);
            if (DotProduct(direction, facing) > 0.8f)
            {
                if (backCrit)
                    type |= DMG_CRITICAL;
                player->HandleAchievement_Pyro_BurnFromBehind(attacker.Get());
            }
        }
        weapon->SetHitTarget();
        CTakeDamageInfo info(weapon.Get(), attacker.Get(), weapon.Get(), MAX(1.f, scale * damage), type, TF_DMG_CUSTOM_BURNING);
        info.SetReportedPosition(attacker->GetAbsOrigin());
        info.SetDamagePosition(position);
        trace_t trace;
        UTIL_TraceLine(position, entity->WorldSpaceCenter(), MASK_SHOT, this, COLLISION_GROUP_NONE, &trace);
        entity->DispatchTraceAttack(info, direction, &trace);
        ApplyMultiDamage();
    }

    bool Move(Point &pt)
    {
        const float now = gpGlobals->curtime;
        const float age = now - pt.start;
        if (age >= pt.life)
            return false;
        const float dt = now - pt.lastMove;
        if (dt <= 0)
            return true;
        pt.lastMove = now;
        const float radius = RemapValClamped(age, 0.f, pt.life, startSize, endSize);
        const Vector box(radius, radius, radius);
        Vector dir = pt.velocity;
        VectorNormalize(dir);
        Vector movement = pt.velocity + dir * DotProduct(pt.inherited, dir);
        movement.z += lift + gravity * dt;
        Vector end = pt.position + movement * dt;
        trace_t wall;
        UTIL_TraceHull(pt.position, end, -box, box, MASK_SOLID_BRUSHONLY, this, COLLISION_GROUP_DEBRIS, &wall);
        if (wall.startsolid || (wall.surface.flags & SURF_SKY))
            return false;
        if (wall.fraction < 1.f)
        {
            // Fire slides along a wall. Discard inherited momentum on impact.
            pt.velocity = movement - wall.plane.normal * DotProduct(wall.plane.normal, movement);
            pt.inherited.Init();
            end = wall.endpos + wall.plane.normal * 0.1f;
        }
        if (UTIL_PointContents(end, MASK_WATER) & MASK_WATER)
            return false;

        Vector mins, maxs;
        VectorMin(pt.position, end, mins);
        VectorMax(pt.position, end, maxs);
        CBaseEntity *targets[64];
        const int count = UTIL_EntitiesInBox(targets, ARRAYSIZE(targets), mins - box, maxs + box, FL_CLIENT | FL_OBJECT);
        Ray_t sweep;
        sweep.Init(pt.position, end, -box, box);
        for (int i = 0; i < count; ++i)
        {
            CBaseEntity *target = targets[i];
            if (target == attacker.Get() || !target->IsAlive() || (!target->IsPlayer() && !target->IsBaseObject()))
                continue;
            CBaseTrace hit;
            if (!IntersectRayWithBox(sweep, target->GetAbsOrigin() + target->WorldAlignMins(),
                                     target->GetAbsOrigin() + target->WorldAlignMaxs(), 0, &hit))
                continue;
            Hit(target, pt, age, end);
        }
        const float retain = clamp(1.f - dt * drag, 0.f, 1.f);
        pt.velocity *= retain;
        pt.velocity.z += gravity * dt;
        pt.inherited *= retain;
        pt.position = end;
        return true;
    }

    void Advance()
    {
        if (!attacker.Get() || !weapon.Get() || weapon->GetOwner() != attacker.Get())
        {
            UTIL_Remove(this);
            return;
        }
        // Test newer points first so lingering flames cannot prevent a fresh
        // close-range hit. Preserve emission order as old points expire.
        for (int i = points.Count() - 1; i >= 0; --i)
            if (!Move(points[i]))
                points.Remove(i);
        for (int i = contacts.Count() - 1; i >= 0; --i)
        {
            Contact &entry = contacts[i];
            if (!entry.target.Get() || gpGlobals->curtime - entry.lastDamage > 0.075f)
                contacts.FastRemove(i);
            else
                entry.heat = MAX(0.f, entry.heat - 1.25f);
        }
        if (points.Count() == 0)
            UTIL_Remove(this);
        else
            SetNextThink(gpGlobals->curtime);
    }
};

LINK_ENTITY_TO_CLASS(sfm_tf_flame_stream, CSfmFlameStream);
BEGIN_DATADESC(CSfmFlameStream)
    DEFINE_THINKFUNC(Advance),
END_DATADESC()

namespace SfmTf
{
void EmitFlame(CTFPlayer *p, CTFWeaponBase *w, EHANDLE &stream, const Vector &origin, int damageType)
{
    auto *manager = static_cast<CSfmFlameStream *>(stream.Get());
    if (!manager || manager->IsMarkedForDeletion())
    {
        manager = static_cast<CSfmFlameStream *>(CBaseEntity::Create("sfm_tf_flame_stream", origin, vec3_angle, w));
        if (!manager)
            return;
        manager->Init(p, static_cast<CTFFlameThrower *>(w));
        stream = manager;
    }
    manager->Emit(origin, damageType);
}
}
