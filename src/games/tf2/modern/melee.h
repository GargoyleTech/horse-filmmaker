#pragma once

#include "weapon_runtime.h"

namespace SfmTf
{
    // These are SDK event values, not indices into the legacy weapon tables.
    namespace MeleeFeed
    {
        enum Kind { Fish, Arm, Slap, KindCount };
        enum { BatFishID = 72, SlapID = 106, FishKill = 39, SlapKill = 80, FeignDeath = 0x0020 };
        struct Notice
        {
            const char *event;
            const char *weapon;
            const char *token;
            const wchar_t *fallback;
        };
        constexpr Notice notices[KindCount] = {
            { "fish_notice",      "holymackerel",   "#Humiliation_Kill",      L"FISH KILL!" },
            { "fish_notice__arm", "unarmed_combat", "#Humiliation_Kill_Arm",  L"ARM KILL!" },
            { "slap_notice",      "hot_hand",       "#Humiliation_Kill_Slap", L"SLAP KILL!" }
        };
    }

    // DeployTime passes the shared modifier to this per-item hook. Holster
    // handles the outgoing weapon before the new weapon reads its timers.
    float MeleeDeployTime(CTFWeaponBase *weapon, float time);
    bool MeleeHolster(CTFPlayer *player, CTFWeaponBase *weapon, CBaseCombatWeapon *next);
    bool MeleeSwing(CTFPlayer *player, CTFWeaponBase *weapon);
    float MeleeDelay(CTFWeaponBase *weapon, float delay);
    float MeleeRange(CTFPlayer *player, CTFWeaponBase *weapon, float &bounds);
    float MeleeBaseDamage(CTFPlayer *player, CTFWeaponBase *weapon, CBaseEntity *target, float damage);
    float MeleeRandomCrit(CTFWeaponBase *weapon, float chance);
    bool MeleeSecondSlap(CTFWeaponBase *weapon);
    void MeleeImpact(CTFPlayer *player, CTFWeaponBase *weapon, CBaseEntity *target, bool critical);

#ifdef GAME_DLL
    // These need the caller's original source of healing or pickup size.
    float MeleePackHeal(CTFPlayer *player, float amount);
    float MeleeHealRate(CTFPlayer *player, float amount, bool dispenser);
    float MeleeOverheal(CTFPlayer *player, float ratio);
    bool MeleeAmmoPickup(CTFPlayer *player, float ratio);
    void MeleeBurnTime(CTFPlayer *player, float endTime);
    int MeleeCaptureBonus(CTFPlayer *player);

    bool MeleeSapperTrace(CTFPlayer *player, CTFWeaponBase *weapon, const Vector &start,
                          const Vector &end, const Vector &mins, const Vector &maxs, trace_t &trace);
    void MeleeStrike(CTFPlayer *player, CTFWeaponBase *weapon, CBaseEntity *target, CTakeDamageInfo &info);
    void MeleeAfterStrike(CTFPlayer *player, CTFWeaponBase *weapon, CBaseEntity *target);
    void MeleeNotice(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, const CTakeDamageInfo &info);
    void MeleeMiss(CTFPlayer *player, CTFWeaponBase *weapon, float damage);
    void MeleeServerTick(CTFPlayer *player, CTFWeaponBase *weapon, bool active);
    void MeleeCleanse(CTFPlayer *player);
    void MeleeStopBleeding(CTFPlayer *player);
    float MeleeBoostSpeed(CTFPlayer *player, float speed);
    void MeleeBash(CTFPlayer *player, CTFWeaponBase *shield, trace_t &trace, float damage, const Vector &forward);
    void PrecacheMelee();
    void MeleeDetonate(CTFPlayer *player, CTFWeaponBase *weapon, bool critical);
#endif

    bool IsModernMelee(const CTFWeaponBase *weapon);
    CTFWeaponBase *MeleeShield(CTFPlayer *player);
    void MeleeRefill(CTFWeaponBase *shield, float fraction);
    bool MeleeCharging(CTFWeaponBase *shield);
    bool MeleeChargeMiniCrit(CTFPlayer *player);
}
