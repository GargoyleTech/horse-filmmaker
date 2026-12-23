#include "cbase.h"
#include "sfm_material_state.h"
#include "inventory.h"
#include "diagnostics.h"

// Inventory paint for the shared ItemTintColor proxy
// (game/client/sfm/game_material_proxies.cpp). Only the local player's
// wearables carry inventory paint; everything else falls back to the
// proxy's neutral "unpainted" value.
namespace
{
class InventoryMaterialState : public CSfmMaterialStateSource
{
public:
    bool GetItemTint(C_BaseEntity *entity, Vector &color) override
    {
        auto *owner = entity->GetOwnerEntity();
        if (!owner || owner->entindex() != SfmTf::LocalPlayerIndex()) return false;
        const uint32_t rgb = SfmTf::WearableTint(entity->entindex(), entity->GetModelIndex());
        if (!rgb) return false;
        static thread_local bool reported = false;
        if (!reported)
        {
            SfmTf::TraceInventory("painted wearable bound", 1);
            reported = true;
        }
        color.Init((rgb >> 16) / 255.f, ((rgb >> 8) & 255) / 255.f, (rgb & 255) / 255.f);
        return true;
    }
};
InventoryMaterialState inventoryMaterialState;
}
