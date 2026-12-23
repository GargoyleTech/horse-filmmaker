#include "cbase.h"
#include "weapon_runtime.h"
#include "melee.h"
#include "covert.h"
#include "ordnance.h"
#include "throwables.h"
#include "igamesystem.h"
#include "tf_gamerules.h"
#include "tf_fx.h"
#include "tf_obj.h"
#include "tf_weapon_medigun.h"
#include "usermessages.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"

#ifdef CreateEvent
#undef CreateEvent
#endif

namespace SfmTf
{
namespace
{
// The old player condition mask has no slots for marks, bleeds or speed
// boosts. Keep these on the victim, including victims with all-stock gear.
struct PlayerEffects
{
    CHandle<CTFPlayer> player;
    CHandle<CTFPlayer> markedBy;
    float spawn = 0;
    float markEnd = 0;
    float speedEnd = 0;
    float burnEnd = 0;
    int heads = 0;
    float chargeBeforeDamage = 0;
    float savedCharge = 0;
};

struct Bleed
{
    CHandle<CTFPlayer> victim, attacker;
    CHandle<CTFWeaponBase> weapon;
    float spawn, next, end;
};

class MeleeEffects : public CAutoGameSystemPerFrame
{
public:
    MeleeEffects() : CAutoGameSystemPerFrame("SfmTfMelee") {}
    PlayerEffects players[MAX_PLAYERS + 1];
    CUtlVector<Bleed> bleeds;
    bool missingNotice[MeleeFeed::KindCount] = {};

    void LevelShutdownPostEntity() override
    {
        bleeds.Purge();
        for (bool &missing : missingNotice)
            missing = false;
        for (int i = 0; i <= MAX_PLAYERS; ++i)
            players[i] = PlayerEffects();
    }

    void FrameUpdatePostEntityThink() override
    {
        const float now = gpGlobals->curtime;
        for (int i = 1; i <= gpGlobals->maxClients; ++i)
        {
            PlayerEffects &s = players[i];
            if (s.speedEnd > 0 && s.speedEnd <= now)
            {
                s.speedEnd = 0;
                if (s.player && s.player->IsAlive())
                    s.player->TeamFortress_SetSpeed();
            }
        }
        for (int i = bleeds.Count() - 1; i >= 0; --i)
        {
            if (i >= bleeds.Count())
                continue;
            Bleed &b = bleeds[i];
            CTFPlayer *victim = b.victim.Get();
            if (!victim || !victim->IsAlive() || victim->GetSpawnTime() != b.spawn ||
                !b.attacker || now >= b.end || victim->m_Shared.InCond(TF_COND_INVULNERABLE))
            {
                bleeds.FastRemove(i);
                continue;
            }
            if (victim->m_Shared.GetNumHealers())
                b.end -= 2.0f * gpGlobals->frametime;
            if (now < b.next)
                continue;
            b.next += 0.5f;
            CTakeDamageInfo info(b.attacker.Get(), b.attacker.Get(), b.weapon.Get(), 4.0f,
                                 DMG_SLASH | DMG_PREVENT_PHYSICS_FORCE | DMG_NEVERGIB);
            info.SetDamagePosition(victim->WorldSpaceCenter());
            victim->TakeDamage(info);
        }
    }
};
MeleeEffects effects;

PlayerEffects &Effects(CTFPlayer *p)
{
    PlayerEffects &s = effects.players[p->entindex()];
    if (s.player.Get() != p)
    {
        s = PlayerEffects();
        s.player = p;
    }
    if (s.spawn != p->GetSpawnTime())
    {
        s.spawn = p->GetSpawnTime();
        s.markEnd = s.speedEnd = s.burnEnd = 0;
        s.heads = 0;
        s.savedCharge = p->IsPlayerClass(TF_CLASS_MEDIC) ? s.chargeBeforeDamage : 0;
        s.chargeBeforeDamage = 0;
    }
    return s;
}

void StartBleed(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *w)
{
    const float duration = Attr(w, "bleeding_duration");
    if (duration <= 0 || !victim->IsAlive() || victim->m_Shared.InCond(TF_COND_INVULNERABLE))
        return;
    const float now = gpGlobals->curtime;
    for (int i = 0; i < effects.bleeds.Count(); ++i)
    {
        Bleed &b = effects.bleeds[i];
        if (b.victim.Get() == victim && b.attacker.Get() == attacker && b.weapon.Get() == w &&
            b.spawn == victim->GetSpawnTime() && b.end > now)
        {
            b.end = now + duration;
            return;
        }
    }
    Bleed &b = effects.bleeds[effects.bleeds.AddToTail()];
    b.victim = victim;
    b.attacker = attacker;
    b.weapon = w;
    b.spawn = victim->GetSpawnTime();
    b.next = now;
    b.end = now + duration;
}

void SpeedBoost(CTFPlayer *p, float duration)
{
    if (duration <= 0 || !p->IsAlive())
        return;
    PlayerEffects &s = Effects(p);
    s.speedEnd = MAX(s.speedEnd, gpGlobals->curtime + duration);
    p->TeamFortress_SetSpeed();
}

void Mark(CTFPlayer *victim, CTFPlayer *attacker)
{
    for (int i = 1; i <= gpGlobals->maxClients; ++i)
        if (effects.players[i].markedBy.Get() == attacker)
            effects.players[i].markEnd = 0;
    PlayerEffects &s = Effects(victim);
    s.markedBy = attacker;
    s.markEnd = gpGlobals->curtime + 15.0f;
}

CWeaponMedigun *Medigun(CTFPlayer *p)
{
    return dynamic_cast<CWeaponMedigun *>(SlotWeapon(p, Secondary));
}
}

void MeleeStopBleeding(CTFPlayer *p)
{
    for (int i = effects.bleeds.Count() - 1; i >= 0; --i)
        if (effects.bleeds[i].victim.Get() == p)
            effects.bleeds.FastRemove(i);
}

float MeleeBoostSpeed(CTFPlayer *p, float speed)
{
    if (!p || p->entindex() <= 0 || p->entindex() > MAX_PLAYERS)
        return speed;
    return Effects(p).speedEnd > gpGlobals->curtime ? speed + MIN(105.0f, speed * 0.4f) : speed;
}

void MeleeBurnTime(CTFPlayer *p, float endTime)
{
    if (p)
        Effects(p).burnEnd = endTime;
}

void MeleeCleanse(CTFPlayer *p)
{
    ThrowableCleanse(p);
    if (p->m_Shared.InCond(TF_COND_BURNING))
        p->m_Shared.RemoveCond(TF_COND_BURNING);
    PlayerEffects &s = Effects(p);
    s.burnEnd = s.markEnd = 0;
    MeleeStopBleeding(p);
}

float MeleePackHeal(CTFPlayer *p, float amount)
{
    if (p && amount > 0 && p->GetHealth() < p->GetMaxHealth())
        MeleeStopBleeding(p);
    CTFWeaponBase *w = p ? SlotWeapon(p, Melee) : NULL;
    return IsModernMelee(w) ? amount * Attr(w, "mult_health_frompacks", 1) : amount;
}

float MeleeHealRate(CTFPlayer *p, float amount, bool dispenser)
{
    CTFWeaponBase *w = p ? SlotWeapon(p, Melee) : NULL;
    if (!IsModernMelee(w))
        return amount;
    amount *= Attr(w, "mult_health_fromhealers", 1);
    if (w == p->GetActiveWeapon())
    {
        amount *= Attr(w, "mult_health_fromhealers_penalty_active", 1);
        if (!dispenser)
            amount *= Attr(w, "mult_healing_from_medics", 1);
    }
    return amount;
}

float MeleeOverheal(CTFPlayer *p, float ratio)
{
    CTFWeaponBase *w = p ? p->GetActiveTFWeapon() : NULL;
    if (IsModernMelee(w) && ratio > 1)
        return 1 + (ratio - 1) * Attr(w, "mult_patient_overheal_penalty_active", 1);
    return ratio;
}

int MeleeCaptureBonus(CTFPlayer *p)
{
    CTFWeaponBase *w = p ? SlotWeapon(p, Melee) : NULL;
    return IsModernMelee(w) ? int(Attr(w, "add_player_capturevalue")) : 0;
}

bool MeleeAmmoPickup(CTFPlayer *p, float ratio)
{
    CTFWeaponBase *shield = MeleeShield(p);
    if (!shield || ratio <= 0 || shield->m_flSfmMeter >= 100)
        return false;
    CTFWeaponBase *blade = SlotWeapon(p, Melee);
    if (!blade || !Attr(blade, "ammo_gives_charge"))
        return false;
    MeleeRefill(shield, ratio);
    return true;
}

void MeleeBash(CTFPlayer *p, CTFWeaponBase *shield, trace_t &trace, float damage, const Vector &forward)
{
    CTakeDamageInfo info(shield, p, shield, forward * damage, trace.endpos, damage, DMG_CLUB);
    trace.m_pEnt->DispatchTraceAttack(info, forward, &trace);
    ApplyMultiDamage();
}

static int spentCaber = -1;

void PrecacheMelee()
{
    const char *path = SFM_TF2_MODEL_PREFIX "workshop/weapons/c_models/c_caber/c_caber_exploded.mdl";
    spentCaber = filesystem->FileExists(path, "GAME") ? CBaseEntity::PrecacheModel(path) : -1;
}

void MeleeDetonate(CTFPlayer *p, CTFWeaponBase *w, bool critical)
{
    if (spentCaber > 0) w->m_iWorldModelIndex = spentCaber;
    else if (w->m_iSfmHandRole >= 0) w->m_nBody = 1;
    const Vector origin = p->Weapon_ShootPosition();
    CPVSFilter filter(origin);
    TE_TFExplosion(filter, 0, origin, Vector(0, 0, 1), TF_WEAPON_GRENADELAUNCHER, p->entindex());
    const int type = DMG_BLAST | DMG_USEDISTANCEMOD | (critical ? DMG_CRITICAL : 0);
    CTakeDamageInfo info(p, p, w, vec3_origin, origin, 75.0f * Attr(w, "mult_dmg", 1), type);
    TFGameRules()->RadiusDamage(info, origin, 100.0f * Attr(w, "mult_explosion_radius", 1), CLASS_NONE, NULL);
}

namespace
{
class SapperFilter : public CTraceFilterSimple
{
public:
    explicit SapperFilter(CTFPlayer *p) : CTraceFilterSimple(p, COLLISION_GROUP_NONE) {}
    bool ShouldHitEntity(IHandleEntity *handle, int mask) override
    {
        CBaseEntity *ent = EntityFromEntityHandle(handle);
        return ent && !ent->IsPlayer() && CTraceFilterSimple::ShouldHitEntity(handle, mask);
    }
};

void AddPatient(CUtlVector<CTFPlayer *> &queue, CTFPlayer *p)
{
    if (p && p->IsAlive() && !queue.HasElement(p))
        queue.AddToTail(p);
}

// Capture the whole healing chain before the first death severs a beam.
// Each extra hit is a damage event, not another melee swing.
void HitConnected(CTFPlayer *first, const CTakeDamageInfo &info)
{
    CUtlVector<CTFPlayer *> queue;
    AddPatient(queue, first);
    for (int i = 0; i < queue.Count(); ++i)
    {
        CTFPlayer *p = queue[i];
        AddPatient(queue, ToTFPlayer(p->MedicGetHealTarget()));
        for (int j = 0; j < p->m_Shared.GetNumHealers(); ++j)
            AddPatient(queue, ToTFPlayer(p->m_Shared.GetHealerByIndex(j)));
    }
    for (int i = 1; i < queue.Count(); ++i)
        if (queue[i]->IsAlive() && queue[i]->GetTeamNumber() == first->GetTeamNumber())
            queue[i]->TakeDamage(info);
}

bool Behind(CTFPlayer *p, CTFPlayer *target)
{
    Vector forward;
    AngleVectors(target->EyeAngles(), &forward);
    Vector delta = target->GetAbsOrigin() - p->GetAbsOrigin();
    VectorNormalize(delta);
    return DotProduct(delta, forward) > 0.7071f;
}

bool Marked(CTFPlayer *p)
{
    if (Effects(p).markEnd > gpGlobals->curtime)
        return true;
    CTFWeaponBase *melee = SlotWeapon(p, Melee);
    return IsModernMelee(melee) && Attr(melee, "self_mark_for_death") &&
           (p->GetActiveWeapon() == melee || melee->m_flSfmEnd > gpGlobals->curtime);
}
}

bool MeleeSapperTrace(CTFPlayer *p, CTFWeaponBase *w, const Vector &start,
                      const Vector &end, const Vector &mins, const Vector &maxs, trace_t &trace)
{
    if (!IsModernMelee(w) || !Attr(w, "set_dmg_apply_to_sapper"))
        return false;
    SapperFilter filter(p);
    UTIL_TraceLine(start, end, MASK_SOLID, &filter, &trace);
    if (trace.fraction >= 1)
        UTIL_TraceHull(start, end, mins, maxs, MASK_SOLID, &filter, &trace);
    CBaseObject *building = dynamic_cast<CBaseObject *>(trace.m_pEnt);
    if (!building || building->GetTeamNumber() != p->GetTeamNumber() || !building->HasSapper())
        return false;
    CBaseObject *sapper = building->GetObjectOfTypeOnMe(OBJ_ATTACHMENT_SAPPER);
    if (!sapper)
        return false;
    trace.m_pEnt = sapper;
    return true;
}

void MeleeStrike(CTFPlayer *p, CTFWeaponBase *w, CBaseEntity *target, CTakeDamageInfo &info)
{
    if (!IsModernMelee(w))
        return;
    if (target->IsBaseObject() && Attr(w, "set_dmg_apply_to_sapper"))
    {
        CBaseObject *object = dynamic_cast<CBaseObject *>(target);
        if (object && object->GetType() == OBJ_ATTACHMENT_SAPPER)
            info.SetDamageCustom(TF_DMG_WRENCH_FIX);
    }

    CTFPlayer *victim = ToTFPlayer(target);
    if (!victim || !victim->IsAlive())
        return;
    const bool ally = victim->GetTeamNumber() == p->GetTeamNumber();
    const bool disguised = victim->m_Shared.InCond(TF_COND_DISGUISED) &&
                           victim->m_Shared.GetDisguiseTeam() == p->GetTeamNumber();
    if ((ally || disguised) && Attr(w, "speed_buff_ally"))
    {
        SpeedBoost(victim, 2.0f);
        SpeedBoost(p, 3.6f);
    }
    if (ally || Throwables::Phased(victim))
        return;
    if (Attr(w, "crit_from_behind") && Behind(p, victim))
        info.AddDamageType(DMG_CRITICAL);
    const bool critical = (info.GetDamageType() & DMG_CRITICAL) != 0;
    CTFWeaponBase *held = victim->GetActiveTFWeapon();
    if ((critical && Attr(w, "crit_forces_victim_to_laugh")) ||
        (held && held->m_iSfmDefinition == w->m_iSfmDefinition && Attr(w, "tickle_enemies_wielding_same_weapon")))
    {
        // SFM's older taunt API has no selectable laugh concept.
        if (!victim->IsTaunting() && victim->GetGroundEntity())
            victim->Taunt();
    }
    if (critical && Attr(w, "crit_does_no_damage"))
        info.SetDamage(0);
    if (victim->m_Shared.InCond(TF_COND_INVULNERABLE) || info.GetDamage() <= 0)
        return;
    if (critical && Attr(w, "crit_kill_will_gib"))
        info.SetDamageType((info.GetDamageType() & ~DMG_NEVERGIB) | DMG_ALWAYSGIB);
    if (Attr(w, "set_dmgtype_ignite"))
        info.AddDamageType(DMG_IGNITE);
    if ((Attr(w, "minicrits_become_crits") && Marked(victim)) ||
        (Attr(w, "or_crit_vs_playercond") && victim->m_Shared.InCond(TF_COND_BURNING)) ||
        (Attr(w, "crit_vs_wet_players") && ThrowableWet(victim)) ||
        (Attr(w, "crit_while_airborne") && (p->RocketJumped() || OrdnanceBlastJumping(p)) && !(p->GetFlags() & FL_ONGROUND) &&
         p->GetWaterLevel() == WL_NotInWater))
        info.AddDamageType(DMG_CRITICAL);
    if ((info.GetDamageType() & DMG_CRITICAL) && w->m_iSfmHandRole >= 0 &&
        IsItem(w, "tf_weapon_breakable_sign"))
        w->m_nBody = 1;
    if (Attr(w, "damage_all_connected"))
        HitConnected(victim, info);
    if (Attr(w, "ubercharge_preserved_on_spawn_max") > 0)
        ++w->m_iSfmCount;
    MeleeRefill(MeleeShield(p), Attr(w, "charge_meter_on_hit"));
}

void MeleeAfterStrike(CTFPlayer *p, CTFWeaponBase *w, CBaseEntity *target)
{
    if (!IsModernMelee(w))
        return;
    CTFPlayer *victim = ToTFPlayer(target);
    if (!victim || victim->GetTeamNumber() == p->GetTeamNumber() ||
        victim->m_Shared.InCond(TF_COND_INVULNERABLE) || Throwables::Phased(victim))
        return;
    SpeedBoost(p, Attr(w, "speed_boost_on_hit") + Attr(w, "speed_boost_on_hit_enemy"));
    // The first Fan O'War hit marks after damage. Subsequent hits can crit.
    if (victim->IsAlive() && Attr(w, "mark_for_death"))
        Mark(victim, p);
    if (!CovertFeignedHit(victim, w)) StartBleed(victim, p, w);
}

// Called from AfterDamage, once the server has accepted damage. A lethal
// strike has already sent its real player_death and awarded any kill credit.
void MeleeNotice(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, const CTakeDamageInfo &info)
{
    using namespace MeleeFeed;
    if (!attacker || !IsModernMelee(source) || !(info.GetDamageType() & DMG_CLUB) ||
        victim->InSameTeam(attacker))
        return;

    Kind kind;
    if (IsItem(source, "tf_weapon_bat_fish"))
        kind = Attr(source, "fish_damage_override") ? Arm : Fish;
    else if (IsItem(source, "tf_weapon_slap"))
        kind = Slap;
    else
        return;

    const bool killed = victim->GetHealth() <= 0;
    if (!killed && victim->m_Shared.InCond(TF_COND_DISGUISED) &&
        victim->m_Shared.GetDisguiseTeam() == attacker->GetTeamNumber())
        return;

    CBaseEntity *inflictor = info.GetInflictor();
    CBasePlayer *assister = TFGameRules()->GetAssister(victim, attacker, inflictor);
    const int assistID = assister && assister != attacker ? assister->GetUserID() : -1;
    const Notice &notice = notices[kind];
    if (!effects.missingNotice[kind])
    {
        // Force creation to distinguish a missing descriptor from no listeners.
        if (IGameEvent *event = gameeventmanager->CreateEvent(notice.event, true))
        {
            event->SetInt("userid", victim->GetUserID());
            event->SetInt("victim_entindex", victim->entindex());
            event->SetInt("attacker", attacker->GetUserID());
            event->SetInt("assister", assistID);
            event->SetInt("inflictor_entindex", inflictor ? inflictor->entindex() : -1);
            event->SetString("weapon", notice.weapon);
            event->SetString("weapon_logclassname", notice.weapon);
            event->SetInt("weaponid", kind == Slap ? SlapID : BatFishID);
            event->SetInt("damagebits", info.GetDamageType());
            event->SetInt("customkill", killed ? (kind == Slap ? SlapKill : FishKill) : info.GetDamageCustom());
            event->SetInt("death_flags", killed ? victim->GetDeathFlags() : 0);
            event->SetInt("priority", 7);
            gameeventmanager->FireEvent(event);
            return;
        }
        effects.missingNotice[kind] = true;
    }

    // Older ModEvents.res lacks these notices. The fallback only updates
    // the HUD and must never go through PlayerKilled or a death/stat event.
    if (!usermessages || usermessages->LookupUserMessage("SfmMeleeNotice") < 0)
        return;
    CBroadcastRecipientFilter recipients;
    recipients.MakeReliable();
    UserMessageBegin(recipients, "SfmMeleeNotice");
    WRITE_BYTE(kind);
    WRITE_BYTE(killed);
    WRITE_SHORT(attacker->GetUserID());
    WRITE_SHORT(victim->GetUserID());
    WRITE_SHORT(assistID);
    MessageEnd();
}

void MeleeMiss(CTFPlayer *p, CTFWeaponBase *w, float damage)
{
    if (!p->IsAlive() || p->m_Shared.InCond(TF_COND_INVULNERABLE))
        return;
    CTakeDamageInfo info(p, p, w, damage, DMG_CLUB | DMG_NEVERGIB);
    info.SetDamagePosition(p->Weapon_ShootPosition());
    p->TakeDamage(info);
    StartBleed(p, p, w);
}

namespace
{
// CTFPlayer::Event_Killed resets the victim's weapons before the attacker's
// Event_KilledOther callback. Read the old life while those counters exist.
void SnapshotVictim(CTFPlayer *p, PlayerEffects &s)
{
    s.heads = 0;
    s.chargeBeforeDamage = 0;
    if (!p->IsPlayerClass(TF_CLASS_DEMOMAN) && !p->IsPlayerClass(TF_CLASS_MEDIC) && !p->IsPlayerClass(TF_CLASS_SNIPER))
        return;
    CTFWeaponBase *w = SlotWeapon(p, Melee);
    const float limit = Attr(w, "ubercharge_preserved_on_spawn_max");
    if (limit > 0)
    {
        s.heads = w->m_iSfmCount;
        CWeaponMedigun *gun = Medigun(p);
        if (gun)
            s.chargeBeforeDamage = MIN(gun->GetChargeLevel(), MIN(limit, s.heads * 0.15f));
    }
    else if (IsItem(w, "tf_weapon_sword") && Attr(w, "decapitate_type"))
        s.heads = w->m_iSfmCount;
    else if (p->IsPlayerClass(TF_CLASS_SNIPER))
    {
        w = SlotWeapon(p, Primary);
        if (IsItem(w, "tf_weapon_sniperrifle_decap"))
            s.heads = w->m_iSfmCount;
    }
}
}

void MeleeDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, WeaponDamage &info)
{
    if (!victim || info.GetDamage() <= 0 || victim->m_Shared.InCond(TF_COND_INVULNERABLE))
        return;
    PlayerEffects &s = Effects(victim);
    SnapshotVictim(victim, s);
    const int type = info.GetDamageType();
    CTFWeaponBase *held = victim->GetActiveTFWeapon();
    if (IsModernMelee(held) && !Attr(source, "mod_pierce_resists_absorbs"))
    {
        if (type & DMG_CLUB)
            info.ScaleDamage(Attr(held, "dmg_from_melee", 1));
        else if (type & (DMG_BLAST | DMG_BULLET | DMG_BUCKSHOT | DMG_IGNITE | DMG_SONIC))
            info.ScaleDamage(Attr(held, "dmg_from_ranged", 1));
    }
    if (attacker && attacker != victim && attacker->GetTeamNumber() != victim->GetTeamNumber())
    {
        const float now = gpGlobals->curtime;
        bool mini = Marked(victim);

        if ((type & DMG_CLUB) && source && source->m_iSfmSlot == Melee)
        {
            if (MeleeChargeMiniCrit(attacker) || (Attr(source, "air_dash_count") &&
                !(attacker->GetFlags() & FL_ONGROUND) && attacker->GetWaterLevel() == WL_NotInWater))
                mini = true;
            if (Attr(source, "attack_minicrits_and_consumes_burning"))
            {
                source->m_iSfmMode = 0;
                if (victim->m_Shared.InCond(TF_COND_BURNING))
                {
                    const float bonus = RemapValClamped(s.burnEnd - now, 0.5f, 10.0f, 20.0f, 80.0f);
                    info.SetDamage(info.GetDamage() + bonus);
                    victim->m_Shared.RemoveCond(TF_COND_BURNING);
                    source->m_iSfmMode = victim->entindex();
                    s.burnEnd = 0;
                    mini = true;
                }
            }
        }
        if (mini) info.miniCrit = true;
    }
    CTFWeaponBase *shield = MeleeShield(victim);
    if (MeleeCharging(shield) && attacker != victim && !(type & DMG_FALL))
    {
        const float loss = Attr(shield, "lose_demo_charge_on_damage_when_charging") * info.GetDamage();
        shield->m_flSfmMeter = MAX(0.0f, shield->m_flSfmMeter - loss);
    }
}

namespace
{
void HealAboveMax(CTFPlayer *p, int health)
{
    const int available = p->m_Shared.GetMaxBuffedHealth() - p->GetHealth();
    if (available > 0)
        p->TakeHealth(MIN(health, available), DMG_IGNORE_MAXHEALTH);
}

void DropSmallKit(CTFPlayer *victim)
{
    CBaseEntity *kit = CBaseEntity::CreateNoSpawn("item_healthkit_small", victim->WorldSpaceCenter(), vec3_angle);
    if (!kit)
        return;
    kit->AddSpawnFlags(SF_NORESPAWN);
    if (DispatchSpawn(kit) < 0)
        return;
    kit->SetMoveType(MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_BOUNCE);
    kit->SetAbsVelocity(Vector(0, 0, 100));
    kit->SetThink(&CBaseEntity::SUB_Remove);
    kit->SetNextThink(gpGlobals->curtime + 30.0f);
}
}

void MeleeKill(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source)
{
    if (!victim)
        return;
    PlayerEffects &s = Effects(victim);
    s.speedEnd = s.markEnd = s.burnEnd = s.savedCharge = 0;
    if (!attacker || victim == attacker || attacker->GetTeamNumber() == victim->GetTeamNumber())
        return;
    CTFWeaponBase *blade = SlotWeapon(attacker, Melee);
    if (Attr(blade, "drop_health_pack_on_kill"))
        DropSmallKit(victim);
    if (!source || !attacker->IsAlive())
        return;

    CTFWeaponBase *shield = MeleeShield(attacker);
    if (shield && (source == blade || source == shield))
    {
        float refill = Attr(shield, "kill_refills_meter") + Attr(SlotWeapon(attacker, Primary), "kill_refills_meter");
        if (blade && attacker->GetActiveWeapon() == blade)
            refill += Attr(blade, "kill_refills_meter");
        MeleeRefill(shield, refill);
    }
    if (!IsModernMelee(source))
        return;
    if (IsItem(source, "tf_weapon_sword") && Attr(source, "decapitate_type") && attacker->IsPlayerClass(TF_CLASS_DEMOMAN))
    {
        source->m_iSfmCount += 1 + s.heads;
        attacker->TeamFortress_SetSpeed();
        attacker->SetMaxHealth(attacker->GetMaxHealth());
        HealAboveMax(attacker, 15);
    }
    if (Attr(source, "honorbound") || IsItem(source, "tf_weapon_slap"))
        ++source->m_iSfmCount;
    const float restore = Attr(source, "restore_health_on_kill");
    if (restore > 0)
        HealAboveMax(attacker, int(restore * 0.01f * attacker->GetMaxHealth()) + 1);
    if (Attr(source, "attack_minicrits_and_consumes_burning") && source->m_iSfmMode == victim->entindex())
        SpeedBoost(attacker, 3);
}

namespace
{
void DrainGloves(CTFPlayer *p, CTFWeaponBase *w, bool active, float rate)
{
    // Keep both the maximum and actual health fractional across commands.
    // Using the health percentage avoids turning glove switches into healing.
    const int before = p->GetMaxHealth();
    const int oldDrain = w->m_iSfmCount;
    const int limit = MAX(0, before + oldDrain - 100);
    const float deployCost = active && !w->m_iSfmMode ? 20.0f : 0.0f;
    w->m_iSfmMode = active ? 1 : 0;
    const float change = gpGlobals->frametime * rate * (active ? 1 : -1);
    w->m_flSfmMeter = clamp(w->m_flSfmMeter + change + deployCost, 0.0f, float(limit));
    const int drain = int(w->m_flSfmMeter);
    if (drain == oldDrain || before <= 0)
        return;
    w->m_iSfmCount = drain;
    const int after = p->GetMaxHealth();
    const float scaled = (p->GetHealth() + w->m_flSfmReady) * float(after) / before;
    const int hp = clamp(int(scaled + 0.5f), 1, int(after * 1.5f));
    w->m_flSfmReady = drain && scaled >= 1 ? scaled - hp : 0;
    p->SetMaxHealth(after);
    p->SetHealth(hp);
}

void PulseAmputator(CTFPlayer *medic, CTFWeaponBase *w)
{
    const float now = gpGlobals->curtime;
    if (now < w->m_flSfmNext)
        return;
    const float interval = 0.2f;
    w->m_flSfmNext = now + interval;
    for (int i = 1; i <= gpGlobals->maxClients; ++i)
    {
        CTFPlayer *patient = ToTFPlayer(UTIL_PlayerByIndex(i));
        if (!patient || !patient->IsAlive() || patient == medic || patient->GetHealth() >= patient->GetMaxHealth())
            continue;
        if (patient->GetTeamNumber() != medic->GetTeamNumber() &&
            !(patient->m_Shared.InCond(TF_COND_DISGUISED) && patient->m_Shared.GetDisguiseTeam() == medic->GetTeamNumber()))
            continue;
        const Vector start = medic->WorldSpaceCenter();
        const Vector end = patient->WorldSpaceCenter();
        if ((start - end).LengthSqr() > 450 * 450)
            continue;
        trace_t trace;
        UTIL_TraceLine(start, end, MASK_SOLID_BRUSHONLY, medic, COLLISION_GROUP_NONE, &trace);
        if (trace.fraction < 1)
            continue;
        const float scale = RemapValClamped(now - patient->GetLastDamageTime(), 10, 15, 1, 3);
        const float amount = MeleeHealRate(patient, 25.0f * interval * scale, false);
        patient->TakeHealth(amount, DMG_GENERIC);
    }
}
}

void MeleeServerTick(CTFPlayer *p, CTFWeaponBase *w, bool active)
{
    const float drain = Attr(w, "mod_maxhealth_drain_rate");
    if (drain > 0 && (active || w->m_iSfmMode || w->m_flSfmMeter > 0))
        DrainGloves(p, w, active, drain);
    if (active && p->IsTaunting() && Attr(w, "enables_aoe_heal"))
        PulseAmputator(p, w);
    if (Attr(w, "ubercharge_preserved_on_spawn_max"))
    {
        PlayerEffects &s = Effects(p);
        s.chargeBeforeDamage = 0; // Survived the previous hit.
        if (s.savedCharge > 0)
        {
            CWeaponMedigun *gun = Medigun(p);
            if (gun)
            {
                if (gun->GetChargeLevel() < s.savedCharge)
                    gun->AddCharge(s.savedCharge - gun->GetChargeLevel());
                s.savedCharge = 0;
            }
        }
    }
}
}
