#pragma once

#include "weapon_runtime.h"

namespace SfmTf
{
    // Use for the wishspd limit in CGameMovement::AirAccelerate on both sides.
    float SupportAirSpeedCap(CTFPlayer *player, float cap);
    // Check before switching away from the active weapon, before clearing its start time.
    bool SupportCanHolster(CTFPlayer *player, CTFWeaponBase *weapon);

#ifdef GAME_DLL
    // OnTakeDamage_Alive computes its own impulse independently of info.GetDamageForce().
    // Call immediately before ApplyAbsVelocityImpulse(vecForce).
    void SupportDamageForce(CTFPlayer *victim, const CTakeDamageInfo &info, Vector &force);
    // Guard the damage punch in CTFPlayer::OnTakeDamage.
    bool SupportBlockPunch(CTFPlayer *victim);
    // For a compression blast, before applying the push to a player.
    void SupportAirblast(CTFPlayer *target, Vector &force);
#endif

    namespace Support
    {
        enum Banner { NoBanner, Offense, Defense, Concheror };
        enum BannerMode { Gathering, Raising, Sounded, Draining };
        enum PackMode { Uninitialized, Standby, Igniting, GroundLaunch, AirLaunch, Flying };
        enum ChuteMode { Packed, Open, Spent };

        Banner BannerType(const CTFWeaponBase *weapon);
        bool Parachuting(CTFPlayer *player);
        float RechargeTime(const CTFWeaponBase *weapon);

#ifdef GAME_DLL
        void Play(CTFPlayer *player, const char *sound);
        void Pulse(CTFPlayer *player, CTFWeaponBase *weapon, Banner type);
        void Launch(CTFPlayer *player, const Vector &velocity);
        bool SpeedBoosted(CTFPlayer *player);
        bool KnifeBlocked(CTFPlayer *player);
#endif
    }
}
