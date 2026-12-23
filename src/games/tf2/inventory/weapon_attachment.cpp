#include "cbase.h"
#include "c_baseviewmodel.h"
#include "c_tf_player.h"
#include "tf_weaponbase.h"
#include "igamesystem.h"
#include "toolframework/itoolframework.h"
#include "diagnostics.h"
#include "weapon_models.h"
#include "weapon_attachment.h"
#include "weapon_runtime.h"
#include "particles/particles.h"

namespace
{
class FirstPersonWeapon : public C_BaseAnimating
{
public:
    bool IsViewModelOrAttachment() const override { return true; }

    void FormatViewModelAttachment(int index, matrix3x4_t &world) override
    {
        if (auto *hands = dynamic_cast<C_BaseViewModel *>(GetMoveParent()))
            hands->FormatViewModelAttachment(index, world);
    }

    void GetToolRecordingState(KeyValues *message) override
    {
        C_BaseAnimating::GetToolRecordingState(message);
        auto *state = static_cast<BaseEntityRecordingState_t *>(message->GetPtr("baseentity"));
        auto *hands = GetMoveParent();
        if (!state || !hands || hands->IsDormant() || hands->IsEffectActive(EF_NODRAW)) return;
        // EF_NODRAW keeps this model out of the world pass. The viewmodel
        // pass renders it explicitly, so it belongs in the recorded take.
        state->m_fEffects &= ~EF_NODRAW;
        state->m_bVisible = true;
    }
};

class WeaponAttachment : public CAutoGameSystemPerFrame
{
    CHandle<C_BaseAnimating> model;
    CHandle<C_BaseViewModel> view;
    CHandle<C_TFWeaponBase> weapon;
    bool firstDraw = false;

    void clear()
    {
        if (model.Get()) model->Release();
        model = nullptr;
        view = nullptr;
        weapon = nullptr;
    }

public:
    WeaponAttachment() : CAutoGameSystemPerFrame("SFM TF weapon attachment") {}

    void Update(float) override
    {
        auto *player = C_TFPlayer::GetLocalTFPlayer();
        auto *active = player ? player->GetActiveTFWeapon() : nullptr;
        if (!active || active->m_iSfmHandRole < 0 || active->m_iWorldModelIndex <= 0)
            return clear();
        auto *hands = player->GetViewModel(active->m_nViewModelIndex);
        if (!hands || hands->GetOwningWeapon() != active) return clear();
        if (!model.Get() || weapon.Get() != active || view.Get() != hands ||
            model->GetModelIndex() != active->m_iWorldModelIndex)
        {
            clear();
            const char *path = SfmTf::WeaponModel(active->m_iWorldModelIndex);
            if (!path) return;
            auto *attachment = new FirstPersonWeapon;
            if (!attachment->InitializeAsClientEntity(path, false))
            {
                attachment->Release();
                return;
            }
            model = attachment;
            view = hands;
            weapon = active;
            model->AddEffects(EF_BONEMERGE | EF_BONEMERGE_FASTCULL | EF_NODRAW | EF_NOSHADOW);
            model->SetOwnerEntity(active);
            model->SetParent(hands);
            model->SetLocalOrigin(vec3_origin);
            model->SetLocalAngles(vec3_angle);
            model->UpdatePartitionListEntry();
            model->CollisionProp()->UpdatePartition();
            model->UpdateVisibility();
            firstDraw = true;
        }
        model->SetSkin(active->GetSkin());
        // Broken melee bodygroups belong to the item, never the arms.
        if (active->m_iSfmSlot == SfmTf::Melee)
            model->SetBody(active->GetBody());
    }

    C_BaseAnimating *attached(C_BaseViewModel *hands) const
    {
        if (view.Get() != hands || !weapon.Get() || weapon.Get() != hands->GetOwningWeapon() ||
            !model.Get() || model->GetModelIndex() != weapon->m_iWorldModelIndex) return nullptr;
        return model.Get();
    }

    void draw(C_BaseViewModel *hands, int flags, const RenderableInstance_t &instance)
    {
        if (!attached(hands)) return;
        model->RemoveEffects(EF_NODRAW);
        int result = model->DrawModel(flags, instance);
        model->AddEffects(EF_NODRAW);
        if (firstDraw)
        {
            SfmTf::TraceInventory("first person weapon drawn", result > 0);
            firstDraw = false;
        }
    }

    void LevelShutdownPreEntity() override { clear(); }
    void Shutdown() override { clear(); }
} attachment;
}

const char *SfmTf::DrinkParticle(C_BaseViewModel *hands)
{
    const auto *weapon = dynamic_cast<CTFWeaponBase *>(hands->GetOwningWeapon());
    const char *name = nullptr;
    if (IsItem(weapon, "tf_weapon_jar_milk")) name = "energydrink_milk_splash";
    else if (IsItem(weapon, "tf_weapon_lunchbox_drink") && Attr(weapon, "set_weapon_mode") == 2)
        name = "energydrink_cola_splash";
    return name && g_pParticleSystemMgr && g_pParticleSystemMgr->FindParticleSystem(name) ? name : nullptr;
}

// The arms and the weapon each number their own attachments from one.
// Append named weapon points after the hands, leaving numeric arm events
// and control points unchanged. These indices are local to the viewmodel.
int SfmTf::WeaponAttachmentIndex(C_BaseViewModel *hands, const char *name)
{
    auto *item = attachment.attached(hands);
    if (!item) return 0;
    const int index = item->LookupAttachment(name);
    auto *hdr = hands->GetModelPtr();
    return hdr && index > 0 ? hdr->GetNumAttachments() + index : 0;
}

C_BaseAnimating *SfmTf::WeaponAttachmentOwner(C_BaseViewModel *hands, int &index)
{
    auto *item = attachment.attached(hands);
    if (!item) return nullptr;
    auto *hdr = hands->GetModelPtr();
    if (!hdr || index <= hdr->GetNumAttachments()) return nullptr;
    index -= hdr->GetNumAttachments();
    return item;
}

void SfmTf::DrawWeapon(C_BaseViewModel *hands, int flags, const RenderableInstance_t &instance)
{
    attachment.draw(hands, flags, instance);
}
