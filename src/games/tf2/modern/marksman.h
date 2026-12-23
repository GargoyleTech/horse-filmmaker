#pragma once

#include "weapon_runtime.h"

namespace SfmTf
{
    // The shared FX loop calls this after seeding and before building the direction.
    void MarksmanPellet(CTFWeaponBase *weapon, int pellet, int count, float &x, float &y);
    void MarksmanShot(CTFPlayer *player, CTFWeaponBase *weapon);
    float MarksmanSpread(CTFWeaponBase *weapon, float spread);
    bool Shortstop(const CTFWeaponBase *weapon);
    bool ClassicRifle(const CTFWeaponBase *weapon);
    bool RifleFocus(const CTFWeaponBase *weapon);
    float RifleChargeRate(CTFWeaponBase *weapon, float base);

#ifdef CLIENT_DLL
    float RifleDotStrength(CTFPlayer *player, float lifetime, float fallback);
#endif

#ifdef GAME_DLL
    void MarksmanPush(CTFPlayer *player, CTFWeaponBase *weapon);
    void MarksmanPlayerTick(CTFPlayer *player);
    void MarksmanRifleShot(CTFPlayer *player, CTFWeaponBase *weapon, float damage, float range,
                           bool charged);
#endif
}
