#include "cbase.h"
#include "weapon_runtime.h"
#include "support.h"
#include "tf_gamerules.h"
#ifdef GAME_DLL
#include "melee.h"
#include "ordnance.h"
#include "server_equipment.h"
#endif

namespace SfmTf
{
namespace Support
{
Banner BannerType(const CTFWeaponBase *w)
{
    // The parachute also has set_buff_type, and the sniper and pyro use rage.
    if (!w || !IsItem(w, "tf_weapon_buff_item")) return NoBanner;
    const int type = static_cast<int>(Attr(w, "set_buff_type"));
    return type >= Offense && type <= Concheror ? static_cast<Banner>(type) : NoBanner;
}

float RechargeTime(const CTFWeaponBase *w)
{
    const float duration = Attr(w, "item_meter_charge_rate", 30.0f);
    return MAX(1.0f, duration);
}

static void RaiseFlag(CTFPlayer *p, CTFWeaponBase *w, Banner type)
{
    const int pulses = static_cast<int>(10.0f * Attr(w, "mod_buff_duration", 1.0f));
    w->m_iSfmMode = Draining;
    w->m_iSfmCount = MAX(1, pulses);
    w->m_flSfmStart = 0;
    w->m_flSfmEnd = gpGlobals->curtime + w->m_iSfmCount;
    w->m_flSfmNext = gpGlobals->curtime + 1.0f;
#ifdef GAME_DLL
    Play(p, "Weapon_BuffBanner.Flag");
    Pulse(p, w, type);
#endif
    p->SelectLastItem();
}

static void BannerFrame(CTFPlayer *p, CTFWeaponBase *w, Banner type)
{
    const float now = gpGlobals->curtime;
    if (w->m_iSfmMode == Raising && now >= w->m_flSfmStart + 0.22f)
    {
        w->m_iSfmMode = Sounded;
#ifdef GAME_DLL
        const bool blue = p->GetTeamNumber() == TF_TEAM_BLUE;
        if (type == Concheror) Play(p, "Samurai.Conch");
        else if (type == Defense) Play(p, blue ? "Weapon_BattalionsBackup.HornBlue" : "Weapon_BattalionsBackup.HornRed");
        else Play(p, blue ? "Weapon_BuffBanner.HornBlue" : "Weapon_BuffBanner.HornRed");
#endif
    }

    // TF raises the flag on the return to idle. Holding attack delays the release.
    if (w->m_iSfmMode == Sounded && now >= w->m_flSfmReady && !(p->m_nButtons & IN_ATTACK))
    {
        RaiseFlag(p, w, type);
        return;
    }
    if (w->m_iSfmMode == Raising || w->m_iSfmMode == Sounded) return;

    if (type && w->m_iSfmMode == Gathering && w->m_flSfmMeter >= 100.0f &&
        (p->m_nButtons & IN_ATTACK) && Ready(p, w))
    {
        w->m_iSfmMode = Raising;
        w->m_flSfmStart = now;
        Animate(p, w, 0.22f, ACT_VM_SECONDARYATTACK);
        // The fallback shotgun hands may have no bugle animation.
        const float duration = p->GetViewModel() ? w->GetViewModelSequenceDuration() : 0.0f;
        w->m_flSfmReady = now + (duration >= 0.5f && duration <= 3.0f ? duration : 1.0f);
    }
    else w->WeaponIdle();
}

static void BannerTick(CTFPlayer *p, CTFWeaponBase *w)
{
    if (w->m_iSfmMode != Draining)
    {
        if (p->GetActiveWeapon() != w) w->m_iSfmMode = Gathering;
        return;
    }

    const float now = gpGlobals->curtime;
    // Initial pulse at activation, then once per second, including the final
    // pulse at zero rage. Only deliver the latest pulse after skipped commands.
    if (now >= w->m_flSfmNext && w->m_flSfmNext <= w->m_flSfmEnd)
    {
        const float elapsed = now - w->m_flSfmNext;
        w->m_flSfmNext += 1.0f + floorf(elapsed);
#ifdef GAME_DLL
        if (now < w->m_flSfmEnd + 1.2f) Pulse(p, w, BannerType(w));
#endif
    }
    if (now >= w->m_flSfmEnd)
    {
        w->m_iSfmMode = Gathering;
        w->m_flSfmMeter = 0.0f;
        w->m_iSfmCount = 0;
        return;
    }
    w->m_flSfmMeter = 100.0f * (w->m_flSfmEnd - now) / MAX(1, w->m_iSfmCount.Get());
}

// Shared by the open B.A.S.E. Jumper and the initial pop of the rocket pack.
static void LimitDescent(CTFPlayer *p)
{
    Vector v = p->GetAbsVelocity();
    if (v.z >= 0 || p->GetWaterLevel() >= WL_Waist || p->GetMoveType() != MOVETYPE_WALK) return;
    v.z = MAX(v.z, -100.0f);
    for (int i = 0; i < 2; ++i)
    {
        const float excess = fabsf(v[i]) - 300.0f;
        if (excess > 0.0f)
        {
            const float limit = 300.0f + excess / 3.0f - 10.0f;
            v[i] = clamp(v[i], -limit, limit);
        }
    }
    p->SetAbsVelocity(v);
}

static void ChuteTick(CTFPlayer *p, CTFWeaponBase *w)
{
    const bool airborne = !p->GetGroundEntity() && p->GetMoveType() == MOVETYPE_WALK &&
                          p->GetWaterLevel() < WL_Waist;
    const bool open = w->m_iSfmMode == Open;
    if (!airborne) w->m_iSfmMode = Packed;
    // Don't count the take-off jump if WeaponTick follows movement this command.
    else if (w->m_iSfmCount && (p->m_afButtonPressed & IN_JUMP))
    {
        if (open) w->m_iSfmMode = Spent;
        else if (w->m_iSfmMode == Packed && !p->m_Shared.InCond(TF_COND_TAUNTING))
            w->m_iSfmMode = Open;
    }
    w->m_iSfmCount = airborne ? 1 : 0;
#ifdef GAME_DLL
    if (open != (w->m_iSfmMode == Open)) Play(p, open ? "Parachute_close" : "Parachute_open");
#endif
    if (w->m_iSfmMode == Open) LimitDescent(p);
}

static bool Prelaunch(const CTFWeaponBase *w)
{
    return w->m_iSfmMode == GroundLaunch || w->m_iSfmMode == AirLaunch;
}

bool Parachuting(CTFPlayer *p)
{
    if (!p->IsPlayerClass(TF_CLASS_SOLDIER) && !p->IsPlayerClass(TF_CLASS_DEMOMAN) &&
        !p->IsPlayerClass(TF_CLASS_PYRO)) return false;
    CTFWeaponBase *w = SlotWeapon(p, p->IsPlayerClass(TF_CLASS_DEMOMAN) ? Primary : Secondary);
    if (!w || w->m_iSfmDefinition < 0) return false;
    return (IsItem(w, "tf_weapon_parachute") && w->m_iSfmMode == Open) ||
           (IsItem(w, "tf_weapon_rocketpack") && Prelaunch(w));
}

static void PackTick(CTFPlayer *p, CTFWeaponBase *w)
{
    const float now = gpGlobals->curtime;
    if (w->m_iSfmMode == Uninitialized)
    {
        w->m_iSfmMode = Standby;
        w->m_flSfmMeter = 100.0f;
    }
    if (w->m_flSfmMeter < 100.0f)
    {
        const float charge = w->m_flSfmMeter + gpGlobals->frametime * 100.0f / RechargeTime(w);
#ifdef GAME_DLL
        if (charge >= 100.0f) Play(p, "TFPlayer.ReCharged");
#endif
        w->m_flSfmMeter = MIN(100.0f, charge);
    }
    w->m_iSfmCount = static_cast<int>(w->m_flSfmMeter / 50.0f);

    if (p->GetActiveWeapon() != w)
    {
        w->m_flSfmStart = 0;
        if (w->m_iSfmMode == Igniting || Prelaunch(w)) w->m_iSfmMode = Standby;
        // This branch switches models immediately. Account for the pack's
        // retraction once the replacement has installed its deploy timer.
        if (w->m_flSfmNext > 0.0f)
        {
            if (p->GetActiveWeapon() && w->m_flSfmNext > now)
            {
                p->SetNextAttack(MAX(p->GetNextAttack(), now) + w->m_flSfmNext - now);
#ifdef GAME_DLL
                Play(p, "Weapon_RocketPack.BoostersRetract");
#endif
            }
            w->m_flSfmNext = 0.0f;
        }
    }
    else if (!w->m_flSfmStart)
    {
        w->m_flSfmNext = 0.0f;
        w->m_flSfmStart = MAX(now, 0.001f);
        if (w->m_flSfmReady < now + 1.0f) w->m_flSfmReady = now + 1.0f;
#ifdef GAME_DLL
        Play(p, "Weapon_RocketPack.BoostersExtend");
#endif
    }
    if (Prelaunch(w)) LimitDescent(p);
    if (w->m_iSfmMode == Flying && p->GetGroundEntity() && now >= w->m_flSfmEnd)
    {
        w->m_iSfmMode = Standby;
#ifdef GAME_DLL
        Play(p, "Weapon_RocketPack.BoostersShutdown");
        Play(p, "Weapon_RocketPack.Land");
#endif
    }
}

static void FirePack(CTFPlayer *p, CTFWeaponBase *w)
{
    // Sample aim and movement at the end of the launch delay, as in CalcRocketForceFromPlayer.
    const QAngle aim = p->EyeAngles();
    const bool level = w->m_iSfmMode == GroundLaunch && fabsf(aim.x) <= 15.0f;
    Vector dir;
    AngleVectors(aim, &dir);
    if ((p->m_nButtons & IN_BACK) && !(p->m_nButtons & IN_FORWARD)) dir.Negate();
    if (level && dir.z < 0.0f) dir.z = 0.0f;
    VectorNormalize(dir);
    Vector velocity = dir * (450.0f * 1.8f);
    velocity.z += 450.0f * (level ? 0.7f : 0.25f);

    w->m_iSfmMode = Flying;
    w->m_flSfmEnd = gpGlobals->curtime + 0.5f;
    w->m_flSfmMeter -= 50.0f;
    w->m_iSfmCount = static_cast<int>(w->m_flSfmMeter / 50.0f);
    p->SetGroundEntity(NULL);
    p->SetAbsVelocity(velocity);
#ifdef GAME_DLL
    Launch(p, velocity);
#endif
}

static void PackFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    const float now = gpGlobals->curtime;
    if (w->m_iSfmMode == Igniting)
    {
        if (p->m_afButtonPressed & IN_JUMP)
        {
            w->m_iSfmMode = Standby;
            w->m_flSfmReady = now + 0.65f;
            return;
        }
        w->m_iSfmMode = p->GetGroundEntity() ? GroundLaunch : AirLaunch;
        w->m_flSfmReady = now + 1.2f;
        w->m_flSfmEnd = now + 0.65f;
        Animate(p, w, 1.2f);
        Vector v = p->GetAbsVelocity();
        v.z = MAX(0.0f, v.z) + 350.0f;
        p->SetGroundEntity(NULL);
        p->SetAbsVelocity(v);
    }
    else if (Prelaunch(w))
    {
        if (now >= w->m_flSfmEnd) FirePack(p, w);
    }
    else if ((p->m_afButtonPressed & (IN_ATTACK | IN_ATTACK2)) && w->m_iSfmMode == Standby &&
             now >= w->m_flSfmReady && w->m_flSfmMeter >= 50.0f && Ready(p, w) &&
             p->GetMoveType() == MOVETYPE_WALK && !p->m_Shared.InCond(TF_COND_TAUNTING) &&
             TFGameRules() && TFGameRules()->State_Get() != GR_STATE_PREROUND)
    {
        w->m_iSfmMode = Igniting;
#ifdef GAME_DLL
        Play(p, "Weapon_RocketPack.BoostersCharge");
#endif
    }
    else w->WeaponIdle();
}
} // namespace Support

bool SupportFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!p || !w || w->m_iSfmDefinition < 0) return false;
    if (IsItem(w, "tf_weapon_buff_item"))
        Support::BannerFrame(p, w, Support::BannerType(w));
    else if (IsItem(w, "tf_weapon_rocketpack"))
        Support::PackFrame(p, w);
    else return false;
    return true;
}

void SupportTick(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!p || !w || w->m_iSfmDefinition < 0 || !p->IsAlive()) return;
    if (IsItem(w, "tf_weapon_parachute")) Support::ChuteTick(p, w);
    else if (IsItem(w, "tf_weapon_buff_item")) Support::BannerTick(p, w);
    else if (IsItem(w, "tf_weapon_rocketpack")) Support::PackTick(p, w);
    else if (w->m_iSfmSlot == Secondary && IsItem(w, "tf_wearable_razorback"))
    {
        const float remaining = w->m_flSfmReady - gpGlobals->curtime;
        w->m_iSfmMode = remaining > 0.0f ? 1 : 0;
        w->m_flSfmMeter = 100.0f * clamp(1.0f - remaining / Support::RechargeTime(w), 0.0f, 1.0f);
#ifdef GAME_DLL
        // Modern beams honor this directly. Stock beams still use the legacy overheal cap.
        if (p->m_Shared.InCond(TF_COND_HEALTH_BUFF) && p->GetHealth() > p->GetMaxHealth() &&
            Attr(w, "mult_patient_overheal_penalty", 1.0f) == 0.0f)
            p->SetHealth(p->GetMaxHealth());
#endif
    }
    else if (w->m_iSfmSlot == Secondary && IsItem(w, "tf_wearable"))
    {
        if (Attr(w, "mod_air_control_blast_jump"))
        {
            // Practice rockets can launch the owner without a damage event.
#ifdef GAME_DLL
            if (OrdnanceBlastJumping(p)) w->m_iSfmMode = 1;
#endif
            if ((p->GetGroundEntity() && p->GetAbsVelocity().z <= 0.0f) || p->GetWaterLevel() != WL_NotInWater)
                w->m_iSfmMode = 0;
        }
#ifdef GAME_DLL
        if (p->m_Shared.InCond(TF_COND_BURNING) && Attr(w, "afterburn_immunity"))
            p->m_Shared.RemoveCond(TF_COND_BURNING);
#endif
    }
#ifdef GAME_DLL
    UpdateSupportWearable(p, w);
#endif
}

float SupportSpeed(CTFPlayer *p, float speed)
{
    if (!p || speed <= 0.0f) return speed;
#ifdef GAME_DLL
    // The Disciplinary Action and the Concheror give the same condition.
    if (Support::SpeedBoosted(p) && MeleeBoostSpeed(p, speed) == speed)
        speed += MIN(speed * 0.4f, 105.0f);
#endif
    // MeleeSpeed applies the Demoman boots modifier alongside the shield charge.
    return speed;
}

float SupportAirSpeedCap(CTFPlayer *p, float cap)
{
    if (!p) return cap;
    if (Support::Parachuting(p)) return cap * 2.5f;
    CTFWeaponBase *w = SlotWeapon(p, Secondary);
    if (w && w->m_iSfmDefinition >= 0)
    {
        if (IsItem(w, "tf_weapon_rocketpack") && w->m_iSfmMode == Support::Flying)
            return gpGlobals->curtime < w->m_flSfmEnd ? 0.0f : cap * 0.5f;
        if (w->m_iSfmMode && IsItem(w, "tf_wearable"))
            return cap * Attr(w, "mod_air_control_blast_jump", 1.0f);
    }
    return cap;
}

bool SupportCanHolster(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!p || !w || !p->IsAlive()) return true;
    if (IsItem(w, "tf_weapon_buff_item"))
        return w->m_iSfmMode != Support::Raising && w->m_iSfmMode != Support::Sounded;
    if (IsItem(w, "tf_weapon_rocketpack"))
    {
        if (Support::Prelaunch(w)) return false;
        w->m_flSfmNext = gpGlobals->curtime + Attr(w, "holster_anim_time", 0.8f);
    }
#ifdef GAME_DLL
    if (w->GetWeaponID() == TF_WEAPON_KNIFE && Support::KnifeBlocked(p))
        return Attr(w, "melts_in_fire") > 0 && w->m_flSfmReady > gpGlobals->curtime;
#endif
    return true;
}
} // namespace SfmTf
