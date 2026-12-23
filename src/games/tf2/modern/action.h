#pragma once

#ifdef GAME_DLL
class CTFPlayer;

namespace SfmTf
{
    void PrecacheActions();
    // Pass the local action definition (-1 for none) and the current level
    // of +use_action_slot_item on every live command, including releases.
    void ActionTick(CTFPlayer *player, int definition, bool held);
    void ActionReset(CTFPlayer *player);
    // Call from CTFPlayer::Regenerate after InitClass. Equipment changes
    // alone must not replenish a partly spent canteen.
    void ActionResupply(CTFPlayer *player);

    // Server equivalents of the grapple conditions absent in legacy TF.
    // Cleansing one victim leaves attachments and unrelated wounds intact.
    bool ActionStopBleeding(CTFPlayer *victim);
    bool ActionHookedToPlayer(CTFPlayer *player);
    bool ActionBlocksBackstab(CTFPlayer *attacker, CTFPlayer *victim);
    bool ActionPreventFallDamage(CTFPlayer *player);
}
#endif
