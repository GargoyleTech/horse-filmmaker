// TF Game Mode: the equipped War Paint of the local loadout, drawn live and written into new
// recordings by the common renderer (sfm_weapon_paint.h). Playback never comes through here.
#include "cbase.h"
#include "weapon_runtime.h"
#include "binding.h"
#include "sfm_weapon_paint.h"
#include "paint/composite.h"

namespace SfmTf
{
namespace Paint
{
namespace
{
class EquippedPaint final : public LiveSource
{
public:
    EquippedPaint() { SetLiveSource(this); }
    ~EquippedPaint() { SetLiveSource(nullptr); }

    bool Find(C_BaseAnimating *entity, Finish &finish) override
    {
        // The first-person prop belongs to the real weapon. Never substitute
        // the same texture on the neighbouring arms or on the player model.
        if (entity->IsViewModel()) return false;
        C_BaseEntity *source = entity;
        if (entity->IsViewModelOrAttachment())
            source = dynamic_cast<CTFWeaponBase *>(entity->GetOwnerEntity());
        WeaponPaint paint;
        bool blue;
        if (!BoundPaint(source, paint, blue)) return false;
        finish = {paint.kit, paint.item, wearCategory(paint.wear), patternSeed(paint.seed), blue};
        return true;
    }

    bool Drawable(C_BaseAnimating *entity) override
    {
        auto *owner = dynamic_cast<CTFPlayer *>(entity->GetOwnerEntity());
        return !owner || !owner->m_Shared.InCond(TF_COND_INVULNERABLE);
    }
};
EquippedPaint equipped;
}
}
}
