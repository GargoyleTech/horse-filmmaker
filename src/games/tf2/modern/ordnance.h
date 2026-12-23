#pragma once

#include "weapon_runtime.h"

#ifdef GAME_DLL
class CTFBaseRocket;
class CTFGrenadePipebombProjectile;
class CTFRocketLauncher;
#endif

namespace SfmTf
{
    // m_iSfmMode on the two energy weapons and the Beggar's Bazooka.
    enum OrdnanceMode
    {
        OrdnanceNew, OrdnanceIdle, LoadingRockets, FiringSalvo, Overloading,
        Recharging, ChargingPlasma
    };

#ifdef GAME_DLL
    // Includes practice rockets and stickies, whose impulse deals no damage.
    bool OrdnanceBlastJumping(CTFPlayer *player);
    void ConfigureRocket(CTFPlayer *player, CTFRocketLauncher *weapon, CTFBaseRocket *rocket);
    void ConfigurePipe(CTFGrenadePipebombProjectile *pipe, CTFWeaponBase *weapon);
    void FireBison(CTFPlayer *player, CTFWeaponBase *weapon);
    void OrdnanceBlast(const CTakeDamageInfo &info, float radius, CBaseEntity *direct, bool charged);
#endif
}
