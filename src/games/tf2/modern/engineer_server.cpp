#include "cbase.h"
#include "weapon_runtime.h"
#include "engineer.h"
#include "throwables.h"
#include "tf_obj.h"
#include "tf_weapon_medigun.h"
#include "gameeventlistener.h"
#include "igamesystem.h"
#include "itempents.h"
#include "recipientfilter.h"

namespace SfmTf
{
namespace
{
int beamModel;

struct WidowHit
{
    CHandle<CTFWeaponBase> weapon;
    EHANDLE victim;
    int health;
    int afterHit;
};
CUtlVector<WidowHit> pendingHits;

// One ordinary or mini sentry per Engineer. Placement previews never enter
// this table. Validate the entity serial as well as the owner's player slot.
class EngineerBuildings : public CAutoGameSystem, public CGameEventListener
{
public:
    SentryControl control[MAX_PLAYERS + 1];

    void LevelInitPostEntity() override
    {
        ListenForGameEvent("player_death");
        ListenForGameEvent("player_hurt");
    }

    void LevelShutdownPreEntity() override
    {
        StopListeningForAllEvents();
        pendingHits.Purge();
        for (auto &entry : control)
            entry = SentryControl();
    }

    void FireGameEvent(IGameEvent *event) override
    {
        if (!Q_strcmp(event->GetName(), "player_hurt"))
        {
            // OnTakeDamage_Alive fires this after crits and falloff, before
            // Event_Killed clamps negative player health to zero. A lethal
            // Widowmaker shot still refunds its full damage.
            if (pendingHits.Count())
            {
                CBasePlayer *hurt = UTIL_PlayerByUserId(event->GetInt("userid"));
                for (int i = 0; hurt && i < pendingHits.Count(); ++i)
                    if (pendingHits[i].victim.Get() == hurt)
                        pendingHits[i].afterHit = hurt->GetHealth();
            }
            return;
        }
        CBasePlayer *victim = UTIL_PlayerByUserId(event->GetInt("userid"));
        if (!victim)
            return;

        // Legacy GameRules counts sentry kills, but only sends assists in
        // player_death. Credit the assister's gun only for a recent gun hit.
        int assister = event->GetInt("assister", -1);
        for (auto &entry : control)
        {
            float &until = entry.hitUntil[victim->entindex()];
            if (entry.sentry && until > 0 && until >= gpGlobals->curtime)
            {
                CTFPlayer *builder = entry.sentry->GetBuilder();
                if (builder && builder->GetUserID() == assister)
                    ++entry.assists;
            }
            until = 0;
        }
    }
} buildings;

class LaserFilter : public CTraceFilterSimple
{
public:
    explicit LaserFilter(CTFPlayer *p) : CTraceFilterSimple(p, COLLISION_GROUP_NONE), team(p->GetTeamNumber()) {}
    bool ShouldHitEntity(IHandleEntity *handle, int mask) override
    {
        CBaseEntity *e = EntityFromEntityHandle(handle);
        if (e && (e->IsPlayer() || e->IsBaseObject()) && e->GetTeamNumber() == team)
            return false;
        return CTraceFilterSimple::ShouldHitEntity(handle, mask);
    }
private:
    int team;
};

float WidowDamage(CTFPlayer *owner, CTFWeaponBase *weapon, CBaseEntity *victim, float damage)
{
    if (!owner || !weapon || owner->GetActiveWeapon() != weapon || !weapon->m_iSfmMode ||
        !Attr(weapon, "add_onhit_addammo") || !Attr(weapon, "mod_use_metal_ammo_type"))
        return damage;

    SentryControl *state = EngineerSentry(owner->GetObjectOfType(OBJ_SENTRYGUN));
    if (state && state->target.Get() == victim)
        damage *= Attr(weapon, "mult_dmg_bullet_vs_sentry_target", 1.0f);

    CTFPlayer *player = ToTFPlayer(victim);
    if (player && player->IsPlayerClass(TF_CLASS_SPY) && player->m_Shared.InCond(TF_COND_DISGUISED) &&
        player->m_Shared.GetDisguiseTeam() != player->GetTeamNumber() &&
        !player->m_Shared.InCond(TF_COND_STEALTHED) && !player->m_Shared.InCond(TF_COND_STEALTHED_BLINK))
        return damage;

    // MultiDamage can flush more than once if pellets alternate targets.
    for (int i = 0; i < pendingHits.Count(); ++i)
        if (pendingHits[i].weapon == weapon && pendingHits[i].victim.Get() == victim)
            return damage;
    WidowHit &hit = pendingHits[pendingHits.AddToTail()];
    hit.weapon = weapon;
    hit.victim = victim;
    hit.health = hit.afterHit = victim->GetHealth();
    return damage;
}
}

void PrecacheEngineer()
{
    // Already part of the legacy weapon precache. No retail-only particle
    // manifests, material dependencies or additional client entity classes.
    beamModel = CBaseEntity::PrecacheModel("sprites/laserbeam.vmt");
}

int EngineerMetalPickup(CTFPlayer *player, int amount)
{
    if (!player || amount <= 0 || !player->IsPlayerClass(TF_CLASS_ENGINEER))
        return amount;
    return int(amount * Attr(SlotWeapon(player, Melee), "mult_metal_pickup", 1.0f));
}

void EngineerBeam(int team, const Vector &start, const Vector &end, float width, float noise)
{
    if (beamModel <= 0 || !te)
        return;
    CPVSFilter filter(start);
    filter.AddRecipientsByPVS(end);
    bool blue = team == TF_TEAM_BLUE;
    te->BeamPoints(filter, 0, &start, &end, beamModel, 0, 0, 0, 0.1f, width, width,
                   0, noise, blue ? 90 : 255, blue ? 190 : 85, blue ? 255 : 55, 230, 0);
}

SentryControl *EngineerSentry(CBaseObject *sentry)
{
    if (!sentry || sentry->ObjectType() != OBJ_SENTRYGUN || sentry->IsPlacing())
        return nullptr;
    CTFPlayer *p = sentry->GetBuilder();
    if (!p || p->entindex() < 1 || p->entindex() > MAX_PLAYERS)
        return nullptr;
    SentryControl &state = buildings.control[p->entindex()];
    if (state.sentry.Get() != sentry)
    {
        state = SentryControl();
        state.sentry = sentry;
    }
    return &state;
}

bool EngineerShielded(CBaseObject *sentry)
{
    SentryControl *state = EngineerSentry(sentry);
    return state && state->shieldUntil > gpGlobals->curtime;
}

bool EngineerMini(CBaseObject *building)
{
    // Size belongs to the built object. Its owner can change loadouts.
    return building && building->ObjectType() == OBJ_SENTRYGUN && building->GetModelScale() == 0.75f;
}

void UpdateWrangler(CBaseObject *sentry, SentryControl &state, bool canTrack)
{
    CTFPlayer *builder = sentry->GetBuilder();
    CTFWeaponBase *w = builder->GetActiveTFWeapon();
    const float now = gpGlobals->curtime;
    state.controlled = false;
    state.shells = state.rockets = false;
    if (beamModel > 0 && te && now < state.shieldUntil && now >= state.nextShield && !sentry->HasSapper())
    {
        const Vector center = sentry->EyePosition();
        CPVSFilter recipients(center);
        const float size = EngineerMini(sentry) ? 62.0f : 88.0f;
        const bool blue = sentry->GetTeamNumber() == TF_TEAM_BLUE;
        const int alpha = int(140 * MIN(state.shieldUntil - now, 1.0f));
        te->BeamRingPoint(recipients, 0, center, size, size + 1, beamModel, 0, 0, 0,
                          0.2f, 3.0f, 0, 0, blue ? 90 : 255, blue ? 190 : 85, blue ? 255 : 55, alpha, 0);
        state.nextShield = now + 0.18f;
    }
    if (!canTrack || !builder->IsAlive() || !IsItem(w, "tf_weapon_laser_pointer") ||
        !w->m_flSfmStart || now < w->m_flSfmStart + 0.5f)
    {
        state.lock = nullptr;
        state.shellQueued = false;
        if (IsItem(w, "tf_weapon_laser_pointer"))
            w->m_iSfmMode = 0;
        return;
    }

    state.shieldUntil = now + 3.0f;
    const Vector eye = builder->Weapon_ShootPosition();
    Vector forward;
    builder->EyeVectors(&forward);
    LaserFilter filter(builder);
    trace_t tr;
    UTIL_TraceLine(eye, eye + forward * MAX_TRACE_LENGTH, MASK_SOLID, &filter, &tr);
    state.aim = tr.endpos;
    if (tr.m_pEnt && tr.m_pEnt->IsPlayer())
    {
        state.lock = tr.m_pEnt;
        state.lockUntil = now + 0.2f;
    }
    if (state.lock && state.lockUntil > now && state.lock->IsAlive())
    {
        trace_t lockTrace;
        UTIL_TraceLine(sentry->EyePosition(), state.lock->WorldSpaceCenter(), MASK_SOLID, &filter, &lockTrace);
        if (lockTrace.m_pEnt == state.lock.Get())
            state.aim = state.lock->WorldSpaceCenter();
        else
            state.lock = nullptr;
    }
    else
        state.lock = nullptr;

    state.controlled = state.aim.DistToSqr(sentry->EyePosition()) > 30.0f * 30.0f;
    if (state.controlled && w->CanAttack())
    {
        // A single primary click survives turning and the shell cooldown.
        if (w->m_iSfmMode & IN_ATTACK)
            state.shellQueued = true;
        state.rockets = (w->m_iSfmMode & IN_ATTACK2) != 0;
    }
    else
        state.shellQueued = false;
    w->m_iSfmMode = 0;
    if (now >= state.nextBeam)
    {
        state.nextBeam = now + 0.08f;
        Vector start = sentry->EyePosition();
        trace_t laser;
        UTIL_TraceLine(start, state.aim, MASK_SHOT, &filter, &laser);
        EngineerBeam(sentry->GetTeamNumber(), start, laser.endpos, 1.0f);
        if (tr.DidHit() && !(tr.surface.flags & SURF_SKY))
            EngineerBeam(sentry->GetTeamNumber(), tr.endpos, tr.endpos + tr.plane.normal * 2, 5.0f);
    }
}

void SentryDestroyed(CBaseObject *sentry)
{
    SentryControl *state = EngineerSentry(sentry);
    if (!state)
        return;
    CTFPlayer *builder = sentry->GetBuilder();
    CTFWeaponBase *gun = SlotWeapon(builder, Primary);
    if (builder->IsAlive() && Attr(gun, "sentry_killed_revenge"))
        gun->m_iSfmCount = MIN(35, gun->m_iSfmCount.Get() + sentry->GetKills() * 2 + state->assists);
    *state = SentryControl();
}

void FinishWidowShot(CTFPlayer *player, CTFWeaponBase *weapon)
{
    int damage = 0;
    for (int i = pendingHits.Count() - 1; i >= 0; --i)
    {
        WidowHit &hit = pendingHits[i];
        if (hit.weapon.Get() != weapon)
            continue;
        if (hit.victim)
            hit.afterHit = MIN(hit.afterHit, hit.victim->GetHealth());
        damage += MAX(0, hit.health - hit.afterHit);
        pendingHits.FastRemove(i);
    }
    if (damage > 0 && player->IsAlive())
    {
        int refund = int(damage * Attr(weapon, "add_onhit_addammo") * 0.01f);
        player->GiveAmmo(EngineerMetalPickup(player, refund), TF_AMMO_METAL, true);
    }
}

float EngineerBuildingDamage(CBaseObject *building, const CTakeDamageInfo &info, float damage)
{
    auto *weapon = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
    if (weapon && (info.GetDamageType() & (DMG_BULLET | DMG_BUCKSHOT)))
        return WidowDamage(ToTFPlayer(info.GetAttacker()), weapon, building, damage);
    return damage;
}

void EngineerDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, CTakeDamageInfo &info)
{
    if (!attacker || attacker->InSameTeam(victim) || info.GetDamage() <= 0 ||
        victim->m_Shared.InCond(TF_COND_INVULNERABLE))
        return;

    CBaseEntity *inflictor = info.GetInflictor();
    if (inflictor && !inflictor->IsBaseObject())
        inflictor = inflictor->GetOwnerEntity();
    if (inflictor && inflictor->IsBaseObject())
    {
        auto *building = static_cast<CBaseObject *>(inflictor);
        SentryControl *state = EngineerSentry(building);
        if (state)
        {
            state->hitUntil[victim->entindex()] = gpGlobals->curtime + TF_TIME_ASSIST_KILL;
            // This branch computes player knockback from damage independently
            // of FireBulletsInfo_t::m_flDamageForceScale.
            if (EngineerMini(building) && (info.GetDamageType() & DMG_BULLET))
                info.AddDamageType(DMG_PREVENT_PHYSICS_FORCE);
        }
        return;
    }
    if (!source || source->m_iSfmDefinition < 0 || !attacker->IsPlayerClass(TF_CLASS_ENGINEER))
        return;
    if ((info.GetDamageType() & DMG_CLUB) && source->GetWeaponID() == TF_WEAPON_WRENCH &&
        Attr(source, "bleeding_duration") > 0)
        Throwables::Bleed(victim, attacker, source);
    if (info.GetDamageType() & (DMG_BULLET | DMG_BUCKSHOT))
        info.SetDamage(WidowDamage(attacker, source, victim, info.GetDamage()));

    if (!IsItem(source, "tf_weapon_drg_pomson"))
        return;
    // The SDK uses squared distance here and truncates the drained percent.
    float fraction = RemapValClamped(victim->GetAbsOrigin().DistToSqr(attacker->GetAbsOrigin()),
                                     512.f * 512.f, 1536.f * 1536.f, 1.f, 0.f);
    if (victim->IsPlayerClass(TF_CLASS_MEDIC))
    {
        auto *gun = dynamic_cast<CWeaponMedigun *>(victim->Weapon_OwnsThisID(TF_WEAPON_MEDIGUN));
        float drain = int(Attr(source, "subtract_victim_medigun_charge_onhit") * fraction) * 0.01f;
        if (gun && !gun->IsReleasingCharge())
            gun->AddCharge(-MIN(gun->GetChargeLevel(), drain));
    }
    else if (victim->IsPlayerClass(TF_CLASS_SPY))
    {
        int drain = int(Attr(source, "subtract_victim_cloak_on_hit") * fraction);
        victim->m_Shared.SetSpyCloakMeter(MAX(0.0f, victim->m_Shared.GetSpyCloakMeter() - drain));
    }
}
}
