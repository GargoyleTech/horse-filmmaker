#pragma once

#include "inventory.h"

class CTFPlayer;
class CTFWeaponBase;

namespace SfmTf
{
    void PrecacheHands(int playerClass);
    void ClearAction(CTFPlayer *player);
    void EquipAction(CTFPlayer *player);
    void UseAction(CTFPlayer *player, bool held);
    void ProcessAction(CTFPlayer *player);
    bool IsLocalPlayer(CTFPlayer *player);
    bool IsSoloMovieMap(CTFPlayer *player);
    bool LocalEquipment(CTFPlayer *player, int slot, ItemView &item);
    void ApplyWeapon(CTFWeaponBase *weapon, int slot, const ItemView *item);
    void ApplyWearables(CTFPlayer *player);
    void UpdateSupportWearable(CTFPlayer *player, CTFWeaponBase *weapon);
    void RemoveWearables(CTFPlayer *player);
}
