#include "cbase.h"
#include "weapon_runtime.h"
#include "engineer.h"
#include "tf_weaponbase_gun.h"
#include "tf_fx_shared.h"

namespace SfmTf
{
int EngineerBuildCost(CTFPlayer *player, int type, int baseCost)
{
    if (!player || baseCost <= 0 || !player->IsPlayerClass(TF_CLASS_ENGINEER))
        return baseCost;

    CTFWeaponBase *wrench = SlotWeapon(player, Melee);
    if (type == OBJ_SENTRYGUN && Attr(wrench, "wrench_builds_minisentry"))
        return MAX(0, baseCost - 30);
    if (type == OBJ_TELEPORTER_ENTRANCE || type == OBJ_TELEPORTER_EXIT)
    {
        // The old split entrance/exit scripts predate the 50-metal base cost.
        return int(MIN(baseCost, 50) * Attr(wrench, "mod_teleporter_cost", 1.0f));
    }
    return baseCost;
}

namespace
{
enum EurekaMode { Idle, ChooseDestination, TeleportHome, TeleportExit };

void StartEureka(CTFPlayer *p, CTFWeaponBase *w, bool useExit)
{
    if (!Ready(p, w) || !p->GetGroundEntity() || p->GetWaterLevel() >= WL_Eyes ||
        w->m_iSfmMode >= TeleportHome)
        return;

    const float duration = 2.0f;
    w->m_iSfmMode = useExit ? TeleportExit : TeleportHome;
    w->m_flSfmEnd = gpGlobals->curtime + duration;
    Animate(p, w, duration, ACT_VM_SWINGHARD);
    // This branch takes the fraction of movement left. Its CreateMove
    // subtracts the encoded stun from 1, so zero here immobilizes the user.
    p->m_Shared.StunPlayerMovement(duration, 0.0f);
    p->SetAbsVelocity(vec3_origin);
}

bool EurekaFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    if (w->m_iSfmMode >= TeleportHome)
        return true;
    if ((p->m_afButtonPressed & IN_RELOAD) && Ready(p, w))
    {
        if (w->m_iSfmMode == ChooseDestination)
            w->m_iSfmMode = Idle;
        else
        {
            w->m_iSfmMode = ChooseDestination;
            w->m_flSfmEnd = gpGlobals->curtime + 6.0f;
#ifdef GAME_DLL
            ClientPrint(p, HUD_PRINTCENTER, "Eureka Effect\nPrimary - Spawn    Secondary - Exit\nReload - Cancel");
#endif
        }
        return true;
    }
    if (w->m_iSfmMode != ChooseDestination)
        return false;
    if (p->m_afButtonPressed & (IN_ATTACK | IN_ATTACK2))
        StartEureka(p, w, (p->m_afButtonPressed & IN_ATTACK2) != 0);
    return true;
}

void WranglerFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!w->m_flSfmStart)
        w->m_flSfmStart = gpGlobals->curtime;
    if (gpGlobals->curtime < w->m_flSfmStart + 0.5f || !w->CanAttack())
        return;

    const int buttons = p->m_nButtons & (IN_ATTACK | IN_ATTACK2);
#ifdef GAME_DLL
    // The sentry thinks at 20 Hz. Keep even a one-command click until it runs.
    if (p->GetObjectOfType(OBJ_SENTRYGUN))
        w->m_iSfmMode = w->m_iSfmMode.Get() | buttons;
#endif
    if (buttons && Ready(p, w))
        Animate(p, w, 0.2f);
    else if (!buttons)
        w->WeaponIdle();
}

void ShortCircuitFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    const bool orb = (p->m_nButtons & IN_ATTACK2) != 0;
    if ((!orb && !(p->m_nButtons & IN_ATTACK)) || !Ready(p, w))
    {
        w->WeaponIdle();
        return;
    }
    const int cost = orb ? 65 : int(Attr(w, "mod_ammo_per_shot", 5));
    const float delay = orb ? 0.67f : 0.15f;
    if (p->GetBuildResources() < cost || p->GetWaterLevel() >= WL_Eyes)
    {
        w->PlayEmptySound();
        w->m_flNextPrimaryAttack = w->m_flNextSecondaryAttack = gpGlobals->curtime + delay;
        return;
    }

    p->RemoveAmmo(cost, TF_AMMO_METAL);
    Animate(p, w, delay);
    const char *special = orb ? w->GetShootSound(SPECIAL3) : nullptr;
    w->WeaponSound(special && *special ? SPECIAL3 : SINGLE);
#ifdef GAME_DLL
    FireShortCircuit(p, w, orb);
#endif
}

// Both variants still use the shotgun's predicted pellets and server lag
// compensation. Pay before dispatch so a full metal pool can accept refunds.
bool SpecialShotgun(CTFPlayer *p, CTFWeaponBase *w, bool widow)
{
    if (!(p->m_nButtons & IN_ATTACK) || !Ready(p, w))
    {
        if (widow)
            w->WeaponIdle();
        return widow;
    }

    CTFWeaponBaseGun *gun = dynamic_cast<CTFWeaponBaseGun *>(w);
    if (!gun)
        return false;
    if (widow)
    {
        int cost = int(Attr(w, "mod_ammo_per_shot", 30));
        if (p->GetBuildResources() < cost)
        {
            w->PlayEmptySound();
            w->m_flNextPrimaryAttack = gpGlobals->curtime + 0.2f;
            return true;
        }
        p->RemoveAmmo(cost, TF_AMMO_METAL);
    }
    else
    {
        if (w->Clip1() <= 0)
            return false;
        w->AbortReload();
        --w->m_iClip1;
        --w->m_iSfmCount;
    }

    w->CalcIsAttackCritical();
    const bool crit = !widow || w->IsCurrentAttackACrit();
    const WeaponData_t &data = w->GetTFWpnData().GetWeaponData(TF_WEAPON_PRIMARY_MODE);
    Animate(p, w, FireDelay(w, data.m_flTimeFireDelay));
    w->WeaponSound(crit ? BURST : SINGLE);
#ifdef GAME_DLL
    if (widow)
        w->m_iSfmMode = 1;
#endif
    FX_FireBullets(p->entindex(), p->Weapon_ShootPosition(), p->EyeAngles() + p->GetPunchAngle(),
                   w->GetWeaponID(), TF_WEAPON_PRIMARY_MODE, CBaseEntity::GetPredictionRandomSeed() & 255,
                   gun->GetWeaponSpread(), gun->GetProjectileDamage(), crit);
#ifdef GAME_DLL
    if (widow)
    {
        w->m_iSfmMode = 0;
        FinishWidowShot(p, w);
    }
#endif
    gun->DoFireEffects();
    gun->UpdatePunchAngles(p);
    return true;
}

void PomsonFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    // Twenty energy, five per shot/reload. Mirror it in the backing shotgun's
    // clip for the legacy HUD, without drawing from the Engineer's reserves.
    const int capacity = 4;
    if (!w->m_iSfmMode)
    {
        w->m_iSfmMode = 1;
        w->m_iSfmCount = capacity;
    }
    const float now = gpGlobals->curtime;
    if (w->m_flSfmNext > 0 && now >= w->m_flSfmNext)
    {
        if (w->m_iSfmCount < capacity)
            ++w->m_iSfmCount;
        w->m_flSfmNext = 0;
    }
    w->m_iClip1 = w->m_iSfmCount.Get();
    if (!Ready(p, w))
        return;

    if ((p->m_nButtons & IN_ATTACK) && w->m_iSfmCount > 0)
    {
        w->m_flSfmNext = 0;
        --w->m_iSfmCount;
        w->m_iClip1 = w->m_iSfmCount.Get();
        w->CalcIsAttackCritical();
        Animate(p, w, FireDelay(w, 0.8f));
        w->WeaponSound(w->IsCurrentAttackACrit() ? BURST : SINGLE);
#ifdef GAME_DLL
        FirePomson(p, w);
#endif
    }
    else if (w->m_iSfmCount < capacity && !w->m_flSfmNext)
    {
        w->m_flSfmNext = now + ReloadTime(w, 0.83f);
        w->SendWeaponAnim(ACT_VM_RELOAD);
        w->WeaponSound(RELOAD);
    }
    else if (!w->m_flSfmNext)
        w->WeaponIdle();
}
}

bool EngineerFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!p->IsPlayerClass(TF_CLASS_ENGINEER) || w->m_iSfmDefinition < 0)
        return false;
    if (w->m_iSfmSlot == Secondary)
    {
        if (IsItem(w, "tf_weapon_laser_pointer"))
            WranglerFrame(p, w);
        else if (IsItem(w, "tf_weapon_mechanical_arm"))
            ShortCircuitFrame(p, w);
        else
            return false;
        return true;
    }
    if (w->m_iSfmSlot == Primary)
    {
        if (IsItem(w, "tf_weapon_drg_pomson"))
        {
            PomsonFrame(p, w);
            return true;
        }
        if (Attr(w, "mod_use_metal_ammo_type") && Attr(w, "add_onhit_addammo"))
            return SpecialShotgun(p, w, true);
        if (w->m_iSfmCount > 0 && Attr(w, "sentry_killed_revenge"))
            return SpecialShotgun(p, w, false);
    }
    if (w->m_iSfmSlot == Melee && Attr(w, "alt_fire_teleport_to_spawn"))
        return EurekaFrame(p, w);
    return false;
}

void EngineerTick(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!p->IsPlayerClass(TF_CLASS_ENGINEER) || w->m_iSfmDefinition < 0)
        return;
    const bool active = p->IsAlive() && p->GetActiveWeapon() == w;
    if (IsItem(w, "tf_weapon_laser_pointer"))
    {
        if (!active)
        {
            w->m_iSfmMode = 0;
            w->m_flSfmStart = 0;
        }
        else if (!w->m_flSfmStart)
            w->m_flSfmStart = gpGlobals->curtime;
        return;
    }
    if (!active && IsItem(w, "tf_weapon_drg_pomson"))
        w->m_flSfmNext = 0;
    if (w->m_iSfmSlot != Melee || !w->m_iSfmMode || !Attr(w, "alt_fire_teleport_to_spawn"))
        return;
    if (!active || gpGlobals->curtime >= w->m_flSfmEnd)
    {
#ifdef GAME_DLL
        if (active && w->m_iSfmMode >= TeleportHome)
            FinishEureka(p, w->m_iSfmMode == TeleportExit);
#endif
        w->m_iSfmMode = Idle;
        w->m_flSfmEnd = 0;
    }
}

#ifdef GAME_DLL
CON_COMMAND(eureka_teleport, "Eureka Effect destination (0 = spawn, 1 = teleporter exit)")
{
    CTFPlayer *p = ToTFPlayer(UTIL_GetCommandClient());
    if (!p || !p->IsAlive() || !p->IsPlayerClass(TF_CLASS_ENGINEER))
        return;
    CTFWeaponBase *w = p->GetActiveTFWeapon();
    if (w && w->m_iSfmSlot == Melee && Attr(w, "alt_fire_teleport_to_spawn"))
        StartEureka(p, w, args.ArgC() == 2 && atoi(args[1]) == 1);
}
#endif
}
