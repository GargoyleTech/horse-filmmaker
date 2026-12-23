#include "cbase.h"
#include "death_effects.h"
#include "weapon_runtime.h"
#include "tf_weaponbase_rocket.h"

namespace SfmTf
{
DeathEffect GetDeathEffect(const CTakeDamageInfo &info)
{
    // A projectile or afterburn can outlive the attacker's weapon selection.
    auto *weapon = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
    if (!weapon || weapon->m_iSfmDefinition < 0) return DeathNone;

    if (info.GetDamageCustom() == TF_DMG_CUSTOM_BACKSTAB && ToTFPlayer(info.GetInflictor()) &&
        Attr(weapon, "freeze_backstab_victim"))
        return DeathIce;
    if (Attr(weapon, "set_turn_to_gold")) return DeathGold;
    if (Attr(weapon, "ragdolls_become_ash")) return DeathAsh;
    if (Attr(weapon, "ragdolls_plasma_effect")) return DeathPlasma;

    // This branch predates TF_DMG_CUSTOM_PLASMA and TF_DMG_CUSTOM_PLASMA_CHARGED.
    // Only the rocket blast carries the charge. Subsequent fire damage does not.
    const int type = info.GetDamageType();
    if ((type & DMG_BLAST) && IsItem(weapon, "tf_weapon_particle_cannon"))
    {
        auto *rocket = dynamic_cast<CTFBaseRocket *>(info.GetInflictor());
        if (rocket) return rocket->m_bSfmChargedShot ? DeathPlasmaCharged : DeathPlasma;
    }
    if ((type & DMG_BULLET) && (IsItem(weapon, "tf_weapon_raygun") || IsItem(weapon, "tf_weapon_drg_pomson")))
        return DeathPlasma;
    if ((type & (DMG_BULLET | DMG_SHOCK)) && IsItem(weapon, "tf_weapon_mechanical_arm"))
        return DeathPlasma;

    return DeathNone;
}
}
