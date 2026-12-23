#include "cbase.h"
#include "weapon_runtime.h"
#include "weapon_notices.h"
#include "engineer.h"
#include "taunts.h"
#include "tf_obj_sentrygun.h"
#include "tf_weapon_grenade_pipebomb.h"

namespace SfmTf
{
namespace
{
WeaponNotice Named(const char *name)
{
    return {name, name};
}

const char *SentryName(CObjectSentrygun *sentry)
{
    // Shells resolve synchronously. The gun's current controller cannot tell
    // us whether a rocket already in flight was fired manually.
    const auto *control = EngineerSentry(sentry);
    if (control && control->controlled)
    {
        CTFWeaponBase *pointer = sentry->GetBuilder()->GetActiveTFWeapon();
        if (IsItem(pointer, "tf_weapon_laser_pointer") &&
            FStrEq(WeaponStringAttribute(pointer->m_iSfmDefinition, "item_iconname"), "giger_counter"))
            return "giger_counter";
        return "wrangler_kill";
    }
    if (EngineerMini(sentry)) return "obj_minisentry";
    switch (sentry->GetUpgradeLevel())
    {
    case 3: return "obj_sentrygun3";
    case 2: return "obj_sentrygun2";
    default: return "obj_sentrygun";
    }
}

const char *ReflectedRocket(CTFBaseRocket *rocket, int type)
{
    // The arrow implementation changes its launcher to the reflecting
    // Pyro's weapon. Its own ID still distinguishes all three bolt types.
    switch (rocket->GetWeaponID())
    {
    case TF_WEAPON_SNIPERRIFLE:
        return (type & DMG_IGNITE) ? "deflect_huntsman_flyingburn" : "deflect_arrow";
    case TF_WEAPON_SYRINGEGUN_MEDIC: return "deflect_arrow";
    case TF_WEAPON_SHOTGUN_PRIMARY:  return "rescue_ranger_reflect";
    case TF_WEAPON_FLAREGUN:
        return (type & DMG_BLAST) ? "deflect_flare_detonator" : "deflect_flare";
    default: return "deflect_rocket";
    }
}

const char *SpecialHit(CTFWeaponBase *weapon, const CTakeDamageInfo &info, CTFWeaponBaseGrenadeProj *grenade)
{
    const int type = info.GetDamageType();
    if (type & DMG_FALL)
    {
        if (IsItem(weapon, "tf_weapon_rocketpack")) return "rocketpack_stomp";
        if (Attr(weapon, "boots_falling_stomp")) return "mantreads";
    }
    // Both modern bleed thinkers submit this combination with the attacker
    // as inflictor. A cleaver's direct hit has a separate projectile instead.
    const int bleed = DMG_SLASH | DMG_PREVENT_PHYSICS_FORCE | DMG_NEVERGIB;
    if ((type & bleed) == bleed && info.GetInflictor() == info.GetAttacker())
        return "bleed_kill";
    if (grenade)
    {
        if (IsItem(weapon, "tf_weapon_bat_wood")) return "ball";
        // Explode calls RemoveGrenade before applying radius damage.
        // SfmCannonImpact deals its contact damage while the ball is live.
        if (IsItem(weapon, "tf_weapon_cannon") && !grenade->IsEffectActive(EF_NODRAW))
            return "loose_cannon_impact";
    }
    if ((type & DMG_BLAST) && IsItem(weapon, "tf_weapon_stickbomb"))
        return "ullapool_caber_explosion";
    if (IsItem(weapon, "tf_weapon_compound_bow"))
    {
        if (info.GetDamageCustom() == TF_DMG_CUSTOM_BURNING) return "huntsman_burning";
        if ((type & DMG_IGNITE) && info.GetDamageCustom() != TF_DMG_CUSTOM_HEADSHOT)
            return "huntsman_flyingburn";
    }
    return nullptr;
}
}

WeaponNotice NoticeForDamage(const CTakeDamageInfo &info, CBasePlayer *scorer,
                             const char *legacy, int &weaponID)
{
    const int custom = info.GetDamageCustom();
    if (WeaponTauntKillName(custom) || custom == TF_DMG_CUSTOM_SUICIDE)
        return Named(legacy);

    CBaseEntity *inflictor = info.GetInflictor();
    auto *rocket = dynamic_cast<CTFBaseRocket *>(inflictor);
    auto *grenade = dynamic_cast<CTFWeaponBaseGrenadeProj *>(inflictor);
    if (rocket && rocket->GetReflected())
        return Named(ReflectedRocket(rocket, info.GetDamageType()));
    if (grenade && grenade->GetReflected())
    {
        if (FClassnameIs(grenade, "sfm_tf_thrown_projectile"))
        {
            auto *source = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
            if (IsItem(source, "tf_weapon_bat_wood") || IsItem(source, "tf_weapon_bat_giftwrap"))
                return Named("deflect_ball");
            return Named("deflect_promode");
        }
        auto *launcher = dynamic_cast<CTFWeaponBase *>(grenade->GetLauncher());
        if (IsItem(launcher, "tf_weapon_cannon")) return Named("loose_cannon_reflect");
        return Named(legacy);
    }
    if (dynamic_cast<CTFProjectile_SentryRocket *>(inflictor)) return Named("obj_sentrygun3");
    if (auto *sentry = dynamic_cast<CObjectSentrygun *>(inflictor)) return Named(SentryName(sentry));
    if (!scorer || scorer != info.GetAttacker() || (inflictor && inflictor->IsBaseObject()))
        return Named(legacy);

    // Use the same weapon handle as BeforeDamage/OnKill. An afterburn tick,
    // bleed or projectile may arrive after the attacker changes slots.
    auto *weapon = dynamic_cast<CTFWeaponBase *>(info.GetWeapon());
    if (!weapon) weapon = dynamic_cast<CTFWeaponBase *>(inflictor);
    if (!weapon && rocket) weapon = dynamic_cast<CTFWeaponBase *>(rocket->GetLauncher());
    // Thrown items deliberately clear their damage weapon on a loadout change.
    if (!weapon && grenade && !FClassnameIs(grenade, "sfm_tf_thrown_projectile"))
        weapon = dynamic_cast<CTFWeaponBase *>(grenade->GetLauncher());
    if (!weapon || weapon->m_iSfmDefinition < 0) return Named(legacy);

    if (!grenade || weaponID == TF_WEAPON_NONE)
        weaponID = weapon->GetWeaponID();
    if (const char *special = SpecialHit(weapon, info, grenade))
        return Named(special);

    const int definition = weapon->m_iSfmDefinition;
    const char *icon = WeaponStringAttribute(definition, "item_iconname");
    const char *log = WeaponStringAttribute(definition, "item_logname");
    // These families have dedicated SDK names even without an item icon.
    if (IsItem(weapon, "tf_weapon_rocketlauncher_directhit")) legacy = "rocketlauncher_directhit";
    else if (IsItem(weapon, "tf_weapon_crossbow")) legacy = "crusaders_crossbow";
    else if (IsItem(weapon, "tf_weapon_compound_bow")) legacy = "huntsman";
    else if (IsItem(weapon, "tf_weapon_rocketlauncher_fireball")) legacy = "dragons_fury";
    else if (IsItem(weapon, "tf_weapon_sword")) legacy = "sword";
    else if (IsItem(weapon, "tf_weapon_shovel"))
    {
        const float mode = Attr(weapon, "set_weapon_mode");
        if (mode == 1 || mode == 2) legacy = "pickaxe";
    }
    else if (grenade && weaponID == TF_WEAPON_GRENADE_PIPEBOMB && Attr(weapon, "set_detonate_mode") == 1)
    {
        auto *sticky = dynamic_cast<CTFGrenadePipebombProjectile *>(grenade);
        if (sticky && sticky->m_bTouched) legacy = "sticky_resistance";
    }
    return {*icon ? icon : legacy, *log ? log : legacy};
}
}
