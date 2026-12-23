#include "cbase.h"
#include "weapon_runtime.h"
#include "server_equipment.h"
#include "action.h"

namespace SfmTf
{
namespace
{
    // These base definitions normally come from the game mode. The opt-in
    // override is confined to the local movie session and never saved as a
    // backpack item or reported to Steam.
    ConVar sceneAction("sfm_tf_action", "0", FCVAR_NONE,
        "Movie scene action: 0 loadout, 1 grappling hook, 2 spellbook, 3 canteen, 4 PASS Time.",
        true, 0, true, 4);
    CHandle<CTFPlayer> actionOwner;
    int equippedAction = -1;
    int lastAction = -1;
    bool actionHeld = false;

    int currentAction()
    {
        switch (sceneAction.GetInt())
        {
        case 1: return 1152;
        case 2: return 1132;
        case 3: return 1163;
        case 4: return 1155;
        default: return equippedAction;
        }
    }
}

void ClearAction(CTFPlayer *player)
{
    if (actionOwner.Get() != player) return;
    if (player) ActionReset(player);
    actionOwner = nullptr;
    actionHeld = false;
    equippedAction = -1;
    lastAction = -1;
}

void EquipAction(CTFPlayer *player)
{
    ClearAction(actionOwner.Get());
    if (!IsLocalPlayer(player)) return;
    actionOwner = player;
    ItemView selected{};
    if (LocalEquipment(player, Utility, selected) &&
        (!Q_stricmp(selected.entity, "tf_weapon_spellbook") || !Q_stricmp(selected.entity, "tf_powerup_bottle")))
        equippedAction = selected.definition;
    lastAction = currentAction();
}

void UseAction(CTFPlayer *player, bool held)
{
    if (player == actionOwner.Get() && IsLocalPlayer(player))
        actionHeld = held && player->IsAlive();
}

void ProcessAction(CTFPlayer *player)
{
    if (player != actionOwner.Get()) return;
    const int definition = currentAction();
    if (definition != lastAction)
    {
        ActionReset(player);
        actionHeld = false;
        lastAction = definition;
    }
    if (definition >= 0) ActionTick(player, definition, actionHeld);
}
}
