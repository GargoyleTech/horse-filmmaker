#include "cbase.h"
#include "weapon_runtime.h"
#include "archery.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

namespace SfmTf
{
namespace
{
    enum BowState { Idle, Drawing, Drawn, Shaking, Tired, Cancelled };

    void PlaySoundAtPlayer(CTFPlayer *player, const char *name)
    {
        CSoundParameters params;
        if (!CBaseEntity::GetParametersForSound(name, params, nullptr)) return;
        CPASAttenuationFilter filter(player, params.soundlevel);
        filter.UsePredictionRules();
        CBaseEntity::EmitSound(filter, player->entindex(), name);
    }

    // The retail hand model registers these activities by name. The original
    // SFM activity enum only has a pullback, idle and dry fire for item2.
    bool BowAnimation(CTFWeaponBase *weapon, const char *name)
    {
        if (weapon->m_iSfmHandRole < 0) return false;
        const int activity = weapon->LookupActivity(name);
        return activity > 0 && weapon->SendWeaponAnim(activity);
    }

    float BowTime(CTFWeaponBase *weapon, float seconds)
    {
        const float time = FireDelay(weapon, seconds) * Attr(weapon, "fast_reload", 1.0f);
        return MAX(0.01f, time);
    }

    void LowerBow(CTFPlayer *player, CTFWeaponBase *weapon, bool cancel)
    {
        player->m_Shared.RemoveCond(TF_COND_AIMING);
        player->TeamFortress_SetSpeed();
        weapon->m_flSfmStart = 0;
        weapon->m_flSfmMeter = 0;
        weapon->m_iSfmMode = cancel ? Cancelled : Idle;
        if (cancel)
        {
            weapon->m_flNextPrimaryAttack = gpGlobals->curtime + 1.0f;
            weapon->SetWeaponIdleTime(weapon->m_flNextPrimaryAttack);
            weapon->SendWeaponAnim(ACT_VM_DRYFIRE);
        }
    }

    void EmptyClick(CTFWeaponBase *weapon)
    {
        weapon->WeaponSound(EMPTY);
        weapon->m_flNextPrimaryAttack = gpGlobals->curtime + 0.5f;
    }

    bool Fire(CTFPlayer *player, CTFWeaponBase *weapon, ArcheryKind kind, float delay,
              float charge = 0.0f, bool tired = false)
    {
        weapon->CalcIsAttackCritical();
        // The backing sniper rifle rejects unscoped crits, including boosted
        // shots. The bow can always crit while boosted and never rolls a crit.
        const bool critical = player->m_Shared.InCond(TF_COND_CRITBOOSTED) || weapon->IsCurrentAttackACrit();
#ifdef GAME_DLL
        if (!LaunchArrow(player, weapon, kind, charge, tired, critical)) return false;
#endif
        weapon->m_iClip1 = weapon->Clip1() - 1;
        Animate(player, weapon, delay);
        if (kind == ArcheryKind::Bow)
        {
            weapon->m_iSfmCount = 0; // Consume the Pyro's LightArrow flag with the shot.
            PlaySoundAtPlayer(player, critical ? "Weapon_CompoundBow.SingleCrit" : "Weapon_CompoundBow.Single");
        }
        else weapon->WeaponSound(critical ? BURST : SINGLE);
        return true;
    }

    // The bow can also get AE_WPN_INCREMENTAMMO from the hand model. Only
    // transfer a round if the animation didn't already fill the chamber.
    void LoadRound(CTFPlayer *player, CTFWeaponBase *weapon)
    {
        if (gpGlobals->curtime < weapon->m_flSfmReady) return;
        weapon->m_flSfmReady = 0;
        const int ammo = weapon->GetPrimaryAmmoType();
        if (weapon->Clip1() <= 0 && ammo >= 0 && player->GetAmmoCount(ammo) > 0)
        {
            player->RemoveAmmo(1, ammo);
            weapon->m_iClip1 = 1;
        }
    }

    void BowFrame(CTFPlayer *player, CTFWeaponBase *weapon)
    {
        const float now = gpGlobals->curtime;
        const bool pull = (player->m_nButtons & IN_ATTACK) != 0;
        const bool cancel = (player->m_nButtons & IN_ATTACK2) != 0;
        LoadRound(player, weapon);
        if (!weapon->HasAnyAmmo() && weapon->ReloadOrSwitchWeapons()) return;
        if (weapon->m_iSfmMode == Cancelled)
        {
            // Keep a cancelled draw un-nocked until both buttons come up.
            if (!pull && !cancel) weapon->m_iSfmMode = Idle;
            weapon->WeaponIdle();
            return;
        }

        if (weapon->m_flSfmStart <= 0)
        {
            if (!pull || cancel || !Ready(player, weapon))
            {
                weapon->WeaponIdle();
                return;
            }
            if (weapon->Clip1() <= 0)
            {
                EmptyClick(weapon);
                return;
            }
            weapon->m_flSfmStart = MAX(now, 0.0001f);
            weapon->m_flSfmMeter = 0;
            weapon->m_iSfmMode = Drawing;
            if (!BowAnimation(weapon, "ACT_ITEM2_VM_CHARGE")) weapon->SendWeaponAnim(ACT_VM_PULLBACK);
            PlaySoundAtPlayer(player, "Weapon_CompoundBow.SinglePull");
            player->m_Shared.AddCond(TF_COND_AIMING);
        }

        if (cancel || !player->CanAttack() || weapon->Clip1() <= 0)
        {
            LowerBow(player, weapon, true);
            return;
        }

        // Legacy TF caps an aiming sniper at 80. A drawn Huntsman allows 160.
        if (player->MaxSpeed() > 1.0f) player->SetMaxSpeed(PlayerSpeed(player, 160.0f));
        const float held = now - weapon->m_flSfmStart;
        const float charge = clamp(held / BowTime(weapon, 1.0f), 0.0f, 1.0f);
        weapon->m_flSfmMeter = charge;
        if (!pull)
        {
            const float delay = BowTime(weapon, 1.94f);
            if (Fire(player, weapon, ArcheryKind::Bow, delay, charge, held >= 5.0f))
            {
                weapon->m_flSfmReady = now + delay;
                weapon->SetWeaponIdleTime(now + delay + 0.5f);
            }
            LowerBow(player, weapon, false);
        }
        else if (held >= 5.0f && weapon->m_iSfmMode < Shaking)
        {
            weapon->m_iSfmMode = Shaking;
            BowAnimation(weapon, "ACT_ITEM2_VM_CHARGE_IDLE_3");
        }
        else if (weapon->m_iSfmMode == Shaking && weapon->IsViewModelSequenceFinished())
        {
            weapon->m_iSfmMode = Tired;
            BowAnimation(weapon, "ACT_ITEM2_VM_IDLE_3");
        }
        else if (charge >= 1.0f && weapon->m_iSfmMode == Drawing)
        {
            weapon->m_iSfmMode = Drawn;
            BowAnimation(weapon, "ACT_ITEM2_VM_IDLE_2");
        }
    }

    void CrossbowFrame(CTFPlayer *player, CTFWeaponBase *weapon)
    {
        const float now = gpGlobals->curtime;
        // Both deadlines survive a switch. Re-equipping after the reload
        // deadline chambers the bolt silently, even if no frame ran meanwhile.
        LoadRound(player, weapon);
        if (weapon->m_flSfmReady > now)
        {
            if (weapon->m_flSfmNext > 0 && now >= weapon->m_flSfmNext)
            {
                weapon->m_flSfmNext = 0;
                if (player->GetAmmoCount(weapon->GetPrimaryAmmoType()) > 0)
                {
                    weapon->SendWeaponAnim(ACT_VM_RELOAD);
                    weapon->SendReloadEvents();
                }
            }
            return;
        }
        if (!weapon->HasAnyAmmo() && weapon->ReloadOrSwitchWeapons()) return;
        if (!(player->m_nButtons & IN_ATTACK) || !Ready(player, weapon))
        {
            weapon->WeaponIdle();
            return;
        }
        if (weapon->Clip1() <= 0)
        {
            EmptyClick(weapon);
            return;
        }
        const float shot = FireDelay(weapon, 0.1f);
        const float delay = shot + ReloadTime(weapon, 1.5f);
        if (Fire(player, weapon, ArcheryKind::Crossbow, delay))
        {
            weapon->m_flSfmNext = now + shot;
            weapon->m_flSfmReady = now + delay;
            weapon->SetWeaponIdleTime(now + delay);
        }
    }

    void RangerFrame(CTFPlayer *player, CTFWeaponBase *weapon)
    {
        // Hauling is dispatched before the individual weapon frames, including stock.
        if (player->m_afButtonPressed & IN_ATTACK2) return;
        if (!Ready(player, weapon)) return;
        const bool fire = (player->m_nButtons & IN_ATTACK) != 0;
        if (fire && weapon->Clip1() > 0)
        {
            if (weapon->m_flSfmStart > 0) weapon->AbortReload();
            weapon->m_flSfmStart = 0;
            Fire(player, weapon, ArcheryKind::Ranger, FireDelay(weapon, 0.625f));
            return;
        }

        // Keep the shotgun's interruptible per-shell reload, including its
        // animation events, reserve accounting and shared reload attributes.
        const int reserve = player->GetAmmoCount(weapon->GetPrimaryAmmoType());
        if (weapon->m_flSfmStart > 0 || (reserve > 0 && weapon->Clip1() < weapon->GetMaxClip1()))
        {
            if (weapon->Reload())
            {
                weapon->m_flSfmStart = MAX(gpGlobals->curtime, 0.0001f);
                return;
            }
            weapon->m_flSfmStart = 0;
        }
        if (fire && !reserve) EmptyClick(weapon);
        else weapon->WeaponIdle();
    }
}

bool ArcheryFrame(CTFPlayer *player, CTFWeaponBase *weapon)
{
    if (!player || !weapon || weapon->m_iSfmDefinition < 0 || weapon->m_iSfmSlot != Primary) return false;
    if (IsItem(weapon, "tf_weapon_compound_bow")) BowFrame(player, weapon);
    else if (IsItem(weapon, "tf_weapon_crossbow")) CrossbowFrame(player, weapon);
    else if (IsItem(weapon, "tf_weapon_shotgun_building_rescue")) RangerFrame(player, weapon);
    else return false;
    return true;
}

bool ArcheryCanJump(CTFPlayer *player)
{
    auto *weapon = player ? player->GetActiveTFWeapon() : nullptr;
    return !IsItem(weapon, "tf_weapon_compound_bow") || weapon->m_flSfmStart <= 0;
}

void ArcheryTick(CTFPlayer *player, CTFWeaponBase *weapon)
{
    if (!player || !weapon || weapon->m_iSfmSlot != Primary || player->GetActiveWeapon() == weapon) return;
    if (IsItem(weapon, "tf_weapon_compound_bow"))
    {
        // Holster clears the draw timer. Also clear the lit arrow and any
        // pending cancel or hand animation state on the prediction side.
        if (weapon->m_iSfmMode >= Drawing && weapon->m_iSfmMode <= Tired)
            LowerBow(player, weapon, false);
        weapon->m_iSfmMode = Idle;
        weapon->m_iSfmCount = 0;
        weapon->m_flSfmMeter = 0;
    }
    else if (IsItem(weapon, "tf_weapon_crossbow") && weapon->m_flSfmReady > 0)
    {
        weapon->m_flSfmNext = 0;
        LoadRound(player, weapon);
    }
}
}
