#pragma once

#include "weapon_runtime.h"

#ifdef GAME_DLL
class CTFWeaponBuilder;
class CBaseObject;
#endif

namespace SfmTf
{
    // Only the Engineer's builder owns this flag. Never borrow a firing
    // weapon's mode or timer, especially the Frontier Justice revenge count.
    inline bool IsHauling(CTFPlayer *player)
    {
        CTFWeaponBase *active = player ? player->GetActiveTFWeapon() : nullptr;
        return active && active->GetWeaponID() == TF_WEAPON_BUILDER &&
            active->m_iSfmMode == 1 && player->IsPlayerClass(TF_CLASS_ENGINEER);
    }

    inline float HaulingSpeed(CTFPlayer *player, float speed)
    {
        return IsHauling(player) ? speed * 0.9f : speed;
    }

#ifdef GAME_DLL
    // Run before the stock definition check in WeaponFrame.
    bool HaulingFrame(CTFWeaponBase *weapon);
    // CanDeploy and StartPlacement must use the existing object, even at zero metal.
    CBaseObject *HaulingObject(CTFWeaponBuilder *builder);
    bool StopHauling(CTFWeaponBuilder *builder);
    void HaulingDeath(CTFPlayer *player, const CTakeDamageInfo &info);
    bool HaulingBuildThink(CBaseObject *object);
#endif
}
