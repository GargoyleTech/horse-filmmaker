#pragma once

#include "weapon_runtime.h"

namespace SfmTf
{
    enum class ArcheryKind { Bow, Crossbow, Ranger };

    // Equipped-weapon tick and movement hooks, independent of ItemPostFrame.
    void ArcheryTick(CTFPlayer *player, CTFWeaponBase *weapon);
    bool ArcheryCanJump(CTFPlayer *player);

#ifdef GAME_DLL
    bool LaunchArrow(CTFPlayer *player, CTFWeaponBase *weapon, ArcheryKind kind,
                     float charge, bool tired, bool critical);
    // Include in the existing mini-crit decision so multiple marks don't stack.
    bool RangerMarked(CTFPlayer *victim);
#endif
}
