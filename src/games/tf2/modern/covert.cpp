#include "cbase.h"
#include "weapon_runtime.h"
#include "covert.h"
#include "tf_gamerules.h"

extern ConVar tf_spy_cloak_consume_rate;
extern ConVar tf_spy_cloak_regen_rate;
extern ConVar tf_spy_invis_unstealth_time;

namespace SfmTf
{
namespace
{
    enum WatchType { NormalWatch, DeadRinger, MotionWatch };

    CTFWeaponBase *Watch(CTFPlayer *player)
    {
        return player->Weapon_OwnsThisID(TF_WEAPON_INVIS);
    }

    int WatchMode(CTFWeaponBase *watch)
    {
        return watch ? int(Attr(watch, "set_weapon_mode")) : NormalWatch;
    }

    void LowerWatch(CTFPlayer *player, CTFWeaponBase *watch)
    {
        watch->m_iSfmMode = 0;
        player->HolsterOffHandWeapon();
        CTFWeaponBase *active = player->GetActiveTFWeapon();
        if (active)
            active->m_flNextPrimaryAttack = MAX(active->m_flNextPrimaryAttack.Get(), gpGlobals->curtime + 0.1f);
    }

    bool SpeedBoost(CTFWeaponBase *weapon)
    {
        return weapon && weapon->m_flSfmEnd > gpGlobals->curtime &&
            (weapon->GetWeaponID() == TF_WEAPON_INVIS || Attr(weapon, "speed_boost_on_kill") > 0);
    }
}

bool CovertFeignReady(CTFPlayer *player)
{
    if (!player->IsPlayerClass(TF_CLASS_SPY))
        return false;
    CTFWeaponBase *watch = Watch(player);
    return watch && watch->m_iSfmMode == 1 && WatchMode(watch) == DeadRinger;
}

bool CovertClassSkill(CTFPlayer *player)
{
    CTFWeaponBase *watch = Watch(player);
    if (WatchMode(watch) != DeadRinger || player->m_Shared.InCond(TF_COND_STEALTHED))
        return false;

    // Consume even unsuccessful attempts, otherwise a partial meter would cloak normally.
    if (watch->m_flSfmReady > gpGlobals->curtime ||
        ((player->m_nButtons & IN_ATTACK2) && !(player->m_afButtonPressed & IN_ATTACK2)))
        return true;
    if (watch->m_iSfmMode == 1)
        LowerWatch(player, watch);
    else if (player->m_Shared.GetSpyCloakMeter() >= 100.0f && player->CanGoInvisible())
    {
        watch->m_iSfmMode = 1;
        player->SetOffHandWeapon(watch);
    }
    watch->m_flSfmReady = gpGlobals->curtime + 0.5f;
    player->m_Shared.SetNextStealthTime(watch->m_flSfmReady);
    return true;
}

float CovertCloakPickup(CTFPlayer *player, float amount)
{
    if (amount <= 0 || !player->IsPlayerClass(TF_CLASS_SPY))
        return amount;
    CTFWeaponBase *watch = Watch(player);
    if (!watch)
        return amount;
    // Ammo also refreezes the Spy-cicle, even with a watch that cannot collect it.
    CTFWeaponBase *knife = SlotWeapon(player, Melee);
    if (knife && knife->m_flSfmReady > gpGlobals->curtime && Attr(knife, "melts_in_fire") > 0)
        knife->m_flSfmReady = MAX(gpGlobals->curtime, knife->m_flSfmReady - amount * 0.005f * Attr(knife, "melts_in_fire"));
    if (Attr(watch, "mod_cloak_no_regen_from_items") ||
        (player->m_Shared.InCond(TF_COND_STEALTHED) && Attr(watch, "NoCloakWhenCloaked")))
        return 0;
    return amount * Attr(watch, "ReducedCloakFromAmmo", 1.0f);
}

bool CovertCloakThink(CTFPlayer *player)
{
    CTFWeaponBase *watch = Watch(player);
    if (!watch || !player->IsAlive())
        return false;

    const int mode = WatchMode(watch);
    float factor = Attr(watch, "mult_cloak_meter_consume_rate", 1.0f);
    for (int slot = Secondary; slot <= Melee; ++slot)
    {
        CTFWeaponBase *weapon = SlotWeapon(player, slot);
        if (weapon)
            factor *= Attr(weapon, "mult_cloak_meter_consume_rate", 1.0f);
    }
    if (mode == NormalWatch && factor == 1.0f)
        return false;

    // The schema expresses longer durations as 1 - bonus. Convert to a drain rate.
    if (factor < 1.0f)
        factor = 1.0f / (2.0f - factor);
    const float regen = tf_spy_cloak_regen_rate.GetFloat() * Attr(watch, "mult_cloak_meter_regen_rate", 1.0f);
    const bool hidden = player->m_Shared.InCond(TF_COND_STEALTHED);
    float rate = hidden ? -tf_spy_cloak_consume_rate.GetFloat() * factor : regen;
    if (hidden && mode == MotionWatch)
    {
        const float speedSq = player->GetAbsVelocity().LengthSqr();
        const float maxSpeed = MAX(player->MaxSpeed(), 1.0f);
        if (speedSq > 0)
            rate *= 1.5f * MIN(speedSq / (maxSpeed * maxSpeed), 1.0f);
        else
            rate = gpGlobals->curtime - player->m_Shared.GetLastStealthExposedTime() > 1.0f ? regen : 0.0f;
    }

    const float meter = clamp(player->m_Shared.GetSpyCloakMeter() + rate * gpGlobals->frametime, 0.0f, 100.0f);
    player->m_Shared.SetSpyCloakMeter(meter);
    if (hidden && meter <= 0.0f)
    {
        if (mode != MotionWatch)
            player->m_Shared.FadeInvis(tf_spy_invis_unstealth_time.GetFloat());
        else if (rate < 0 && !player->m_Shared.InCond(TF_COND_STEALTHED_BLINK))
            player->m_Shared.OnSpyTouchedByEnemy();
    }
    if (mode == DeadRinger)
    {
        if (watch->m_iSfmMode == 1 && (meter < 100.0f || player->HasTheFlag()))
            LowerWatch(player, watch);
        if (hidden && watch->m_flSfmEnd > gpGlobals->curtime && player->m_Shared.InCond(TF_COND_STEALTHED_BLINK))
            player->m_Shared.RemoveCond(TF_COND_STEALTHED_BLINK);
    }
    return true;
}

int ChargeKind(const CWeaponMedigun *gun)
{
    return int(Attr(gun, "set_charge_type"));
}

float ChargeThreshold(const CWeaponMedigun *gun)
{
    return ChargeKind(gun) == VaccinatorCharge ? 0.25f : 1.0f;
}

float ChargeRate(const CWeaponMedigun *gun, CTFPlayer *patient)
{
    float rate = Attr(gun, "mult_medigun_uberchargerate", 1.0f);
    if (gun->m_iSfmDefinition < 0)
        return rate;
#ifdef GAME_DLL
    if (TFGameRules()->InSetup() && TFGameRules()->GetActiveRoundTimer())
        return 3.0f * rate;
#endif
    if (patient->GetHealth() >= patient->GetMaxHealth() && !TFGameRules()->InSetup())
        rate *= Attr(gun, "mult_medigun_overheal_uberchargerate", 1.0f);
    return rate;
}

#ifdef CLIENT_DLL
bool DeployResistance(CWeaponMedigun *, CTFPlayer *medic, CTFPlayer *)
{
    // Predict the leading edge only. The server checks both recipients before
    // spending another charge on a new patient or on expiry while holding M2.
    return (medic->m_afButtonPressed & IN_ATTACK2) != 0;
}
#endif

float CovertSpeed(CTFPlayer *player, float speed)
{
    if (player->IsPlayerClass(TF_CLASS_SPY))
    {
        if (SpeedBoost(Watch(player)) || SpeedBoost(SlotWeapon(player, Melee)))
            speed += MIN(0.4f * speed, 105.0f);
    }
    else if (player->IsPlayerClass(TF_CLASS_MEDIC))
    {
        CTFWeaponBase *active = player->GetActiveTFWeapon();
        CWeaponMedigun *gun = dynamic_cast<CWeaponMedigun *>(player->Weapon_OwnsThisID(TF_WEAPON_MEDIGUN));
        if (gun && active == gun && gun->m_iSfmDefinition >= 0)
        {
            CTFPlayer *patient = ToTFPlayer(gun->GetHealTarget());
            if (patient && patient->IsAlive() && !dynamic_cast<CWeaponMedigun *>(patient->GetActiveTFWeapon()))
                speed = MAX(speed, patient->MaxSpeed());
        }
        else if (gun && active && active->GetWeaponID() == TF_WEAPON_SYRINGEGUN_MEDIC)
        {
            const float maximum = Attr(active, "mult_player_movespeed_resource_level", 1.0f);
            speed *= RemapValClamped(gun->GetChargeLevel(), 0.0f, 1.0f, 1.0f, maximum);
        }
    }
    return speed;
}

bool CovertFrame(CTFPlayer *player, CTFWeaponBase *weapon)
{
    if (weapon->GetWeaponID() == TF_WEAPON_MEDIGUN && (player->m_afButtonPressed & IN_RELOAD) &&
        Attr(weapon, "set_charge_type") == VaccinatorCharge && weapon->CanAttack())
    {
        weapon->m_iSfmMode = (weapon->m_iSfmMode + 1) % ResistCount;
    }
    // Keep the beam, auto-heal, secondary and idle logic in the stock medigun.
    return weapon->GetWeaponID() == TF_WEAPON_KNIFE && weapon->m_flSfmReady > gpGlobals->curtime;
}

void CovertTick(CTFPlayer *player, CTFWeaponBase *weapon)
{
    if (player->IsPlayerClass(TF_CLASS_SPY))
    {
        if (weapon->GetWeaponID() == TF_WEAPON_INVIS && CovertFeignReady(player))
            player->m_nButtons &= ~IN_ATTACK;
        if ((weapon->GetWeaponID() == TF_WEAPON_INVIS || weapon->GetWeaponID() == TF_WEAPON_KNIFE) &&
            weapon->m_flSfmEnd > 0 && gpGlobals->curtime >= weapon->m_flSfmEnd)
        {
            weapon->m_flSfmEnd = 0;
            player->TeamFortress_SetSpeed();
        }
#ifdef GAME_DLL
        if (weapon->GetWeaponID() == TF_WEAPON_KNIFE)
            CovertKnifeTick(player, weapon);
        else if (weapon->m_iSfmSlot == Building || Attr(weapon, "sapper_kills_collect_crits"))
            CovertSapperTick(player, weapon);
#endif
    }
    else if (player->IsPlayerClass(TF_CLASS_MEDIC))
    {
#ifdef GAME_DLL
        if (auto *gun = dynamic_cast<CWeaponMedigun *>(weapon))
            CovertMedicTick(player, gun);
#endif
        // Either the charge or the patient can change speed without a deployment.
        if (weapon->GetWeaponID() == TF_WEAPON_MEDIGUN ||
            (weapon->GetWeaponID() == TF_WEAPON_SYRINGEGUN_MEDIC &&
             Attr(weapon, "mult_player_movespeed_resource_level") > 0))
            player->TeamFortress_SetSpeed();
    }
}
}
