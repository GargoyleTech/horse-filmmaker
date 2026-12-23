#include "cbase.h"
#include "weapon_runtime.h"
#include "c_baseviewmodel.h"
#include "tf_weapon_grenade_pipebomb.h"
#include "sfm_material_state.h"

// Modern TF weapon state for the shared material proxies
// (game/client/sfm/game_material_proxies.cpp): community sparkle, sticky bomb
// glow and Rescue Ranger screen (War Paint: paint/live.cpp). The proxies and their neutral
// values are the same in every game; only this state is TF Game Mode.
namespace SfmTf
{
namespace
{
CTFWeaponBase *weaponOf(C_BaseEntity *entity)
{
    if (auto *weapon = dynamic_cast<CTFWeaponBase *>(entity)) return weapon;
    // FirstPersonWeapon is owned by the weapon and parented to the hands.
    if (auto *view = dynamic_cast<C_BaseViewModel *>(entity))
        return dynamic_cast<CTFWeaponBase *>(view->GetOwningWeapon());
    return dynamic_cast<CTFWeaponBase *>(entity->GetOwnerEntity());
}

class WeaponMaterialState : public CSfmMaterialStateSource
{
public:
    bool IsCommunityWeapon(C_BaseEntity *entity, bool &community) override
    {
        auto *weapon = weaponOf(entity);
        auto *owner = weapon ? weapon->GetTFPlayerOwner() : nullptr;
        const int definition = weapon ? weapon->m_iSfmDefinition.Get() : -1;
        if (definition < 0 || !owner || owner != CTFPlayer::GetLocalTFPlayer()) return false;
        constexpr unsigned communityQuality = 7; // AE_COMMUNITY
        ItemView item{};
        community = Equipped(0, owner->GetPlayerClass()->GetClassIndex(), weapon->m_iSfmSlot, item) &&
            item.definition == unsigned(definition) && item.quality == communityQuality;
        return true;
    }

    bool GetStickybombGlowColor(C_BaseEntity *entity, Vector &color) override
    {
        auto *pipe = dynamic_cast<CTFGrenadePipebombProjectile *>(entity);
        auto *launcher = pipe ? dynamic_cast<CTFWeaponBase *>(pipe->GetLauncher()) : nullptr;
        auto *local = CTFPlayer::GetLocalTFPlayer();
        if (!local || !launcher || launcher->GetTFPlayerOwner() != local ||
            Attr(launcher, "set_detonate_mode") != 1.f || !pipe->SfmInView(local))
            return false;
        if (pipe->GetTeamNumber() == TF_TEAM_RED) color.Init(100.f, 0.f, 0.f);
        else color.Init(0.f, 0.f, 100.f);
        return true;
    }

    bool GetBuildingRescueScale(C_BaseEntity *entity, float &scale) override
    {
        auto *weapon = weaponOf(entity);
        auto *owner = weapon ? weapon->GetTFPlayerOwner() : nullptr;
        const int cost = int(Attr(weapon, "building_teleporting_pickup"));
        if (!owner || owner != CTFPlayer::GetLocalTFPlayer() || cost <= 0) return false;
        // Below the remote pickup cost the trace is nearly flat.
        const int metal = owner->GetAmmoCount(TF_AMMO_METAL);
        const int capacity = MAX(1, owner->GetMaxAmmo(TF_AMMO_METAL) - cost);
        scale = metal < cost ? 10.f : 4.f - 3.f * clamp(float(metal - cost) / capacity, 0.f, 1.f);
        return true;
    }
};
WeaponMaterialState weaponMaterialState;
}
}
