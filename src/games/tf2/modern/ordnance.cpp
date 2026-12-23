#include "cbase.h"
#include "weapon_runtime.h"
#include "ordnance.h"
#include "tf_weapon_rocketlauncher.h"
#include "tf_weapon_grenadelauncher.h"
#include "tf_weapon_pipebomblauncher.h"

namespace SfmTf
{
namespace
{
    const int EnergyShots = 4; // 20 energy, 5 per shot or reload step.

    void SetEnergy(CTFWeaponBase *w, int shots)
    {
        // The stock Soldier shotgun has a larger clip. Keep the actual charge
        // separate so reserve ammo and stock reload events cannot refill it.
        w->m_iSfmCount = clamp(shots, 0, EnergyShots);
        w->m_iClip1 = w->m_iSfmCount.Get();
        w->m_flSfmMeter = 100.f * w->Clip1() / EnergyShots;
    }

    void EndPlasmaCharge(CTFPlayer *p, CTFWeaponBase *w)
    {
        w->m_iSfmMode = OrdnanceIdle;
        w->m_flSfmStart = 0.f;
        w->m_flSfmEnd = 0.f;
        p->m_Shared.RemoveCond(TF_COND_AIMING);
        p->TeamFortress_SetSpeed();
    }

    void ReloadStep(CTFPlayer *p, CTFWeaponBase *w, float duration, bool first)
    {
        w->m_flSfmNext = gpGlobals->curtime + duration;
        w->SendWeaponAnim(ACT_VM_RELOAD);
        p->DoAnimationEvent(first ? PLAYERANIMEVENT_RELOAD : PLAYERANIMEVENT_RELOAD_LOOP);
        w->WeaponSound(RELOAD);
    }

    void EnergyFrame(CTFPlayer *p, CTFWeaponBaseGun *w, bool mangler)
    {
        const float now = gpGlobals->curtime;
        const bool primary = (p->m_nButtons & IN_ATTACK) != 0;
        const bool secondary = mangler && (p->m_nButtons & IN_ATTACK2);
        if (w->Clip1() != w->m_iSfmCount)
            w->m_iClip1 = w->m_iSfmCount.Get();
        if (w->m_iSfmMode == ChargingPlasma)
        {
            if (!w->CanAttack() || !p->IsAlive())
            {
                EndPlasmaCharge(p, w);
                return;
            }
            if (now >= w->m_flSfmEnd && Ready(p, w))
            {
                // Fire before clearing the charge. The flying rocket keeps its
                // own copy even if the owner switches weapons or starts reloading.
                w->PrimaryAttack();
                SetEnergy(w, 0);
                EndPlasmaCharge(p, w);
            }
            return;
        }

        if (!Ready(p, w))
            return;

        const bool reload = w->m_iSfmMode == Recharging;
        if (reload && now >= w->m_flSfmNext)
        {
            SetEnergy(w, w->m_iSfmCount + 1);
            if (w->Clip1() == EnergyShots)
            {
                w->m_iSfmMode = OrdnanceIdle;
                w->SendWeaponAnim(ACT_RELOAD_FINISH);
                p->DoAnimationEvent(PLAYERANIMEVENT_RELOAD_END);
            }
        }

        if (secondary && w->Clip1() == EnergyShots)
        {
            w->m_iSfmMode = ChargingPlasma;
            w->m_flSfmStart = now;
            w->m_flSfmEnd = now + 2.f;
            w->SendWeaponAnim(ACT_VM_PULLBACK);
            w->WeaponSound(SPECIAL1);
            p->m_Shared.AddCond(TF_COND_AIMING);
            p->TeamFortress_SetSpeed();
            return;
        }

        if (primary && w->Clip1() > 0 && !secondary)
        {
            w->m_iSfmMode = OrdnanceIdle;
            if (mangler)
            {
                w->PrimaryAttack();
            }
            else
            {
                w->CalcIsAttackCritical();
                w->PlayWeaponShootSound();
                Animate(p, w, FireDelay(w, 0.8f));
                w->DoFireEffects();
#ifdef GAME_DLL
                FireBison(p, w);
#endif
            }
            SetEnergy(w, w->m_iSfmCount - 1);
            return;
        }

        // Reload only while equipped. A partial recharge may be interrupted
        // as soon as there is enough energy to fire one shot.
        if (w->Clip1() < EnergyShots)
        {
            if (!reload || now >= w->m_flSfmNext)
            {
                const float step = mangler ? 0.8f : 0.5f;
                const float start = mangler ? 0.12f : 0.53f;
                w->m_iSfmMode = Recharging;
                ReloadStep(p, w, ReloadTime(w, step + (reload ? 0.f : start)), !reload);
            }
        }
        else if (!reload)
        {
            w->WeaponIdle();
        }
    }

    void BazookaFrame(CTFPlayer *p, CTFRocketLauncher *w)
    {
        const float now = gpGlobals->curtime;
        const bool held = (p->m_nButtons & IN_ATTACK) != 0;
        const int ammo = w->GetPrimaryAmmoType();
        const int reserve = p->GetAmmoCount(ammo);
        if (!Ready(p, w))
            return;

        if (w->Clip1() > 0 && (!held || w->m_iSfmMode == FiringSalvo))
        {
            w->m_iSfmMode = FiringSalvo;
            w->PrimaryAttack(); // Stock firing takes one rocket and applies mult_postfiredelay.
            if (w->Clip1() <= 0)
                w->m_iSfmMode = OrdnanceIdle;
            return;
        }

        const WeaponData_t &data = w->GetTFWpnData().GetWeaponData(TF_WEAPON_PRIMARY_MODE);
        const float interval = ReloadTime(w, data.m_flTimeReload > 0.f ? data.m_flTimeReload : 0.8f);
        if (w->m_iSfmMode == OrdnanceIdle)
        {
            if (!held || reserve <= 0)
            {
                w->WeaponIdle();
                return;
            }
            w->m_iSfmMode = LoadingRockets;
            ReloadStep(p, w, interval, true);
            return;
        }
        if (now < w->m_flSfmNext)
            return;

        if (w->Clip1() > 0 && (w->m_iSfmMode == Overloading || w->Clip1() >= w->GetMaxClip1() || !reserve))
        {
            // Holding past the last available shell misfires one loaded
            // rocket each reload cycle. Releasing still fires the remainder.
            w->m_iSfmMode = Overloading;
            w->CalcIsAttackCritical();
            CBaseEntity *projectile = w->FireProjectile(p);
#ifdef GAME_DLL
            if (CTFBaseRocket *rocket = dynamic_cast<CTFBaseRocket *>(projectile))
            {
                trace_t tr;
                UTIL_TraceLine(rocket->GetAbsOrigin(), p->EyePosition(), MASK_SOLID, rocket, COLLISION_GROUP_NONE, &tr);
                rocket->Explode(&tr, p);
            }
#else
            (void)projectile;
#endif
            if (w->Clip1() == 0)
            {
                w->m_iSfmMode = OrdnanceIdle;
                return;
            }
        }
        else if (reserve > 0)
        {
            p->RemoveAmmo(1, ammo);
            w->m_iClip1 += 1;
            if (!held)
            {
                w->m_iSfmMode = FiringSalvo;
                return;
            }
        }
        else
        {
            w->m_iSfmMode = OrdnanceIdle;
            return;
        }
        ReloadStep(p, w, interval, false);
    }

    bool CannonFrame(CTFPlayer *p, CTFGrenadeLauncher *w)
    {
        const bool held = (p->m_nButtons & IN_ATTACK) != 0;
        const float now = gpGlobals->curtime;
        if (w->m_flSfmStart <= 0.f)
        {
            // Retain the real launcher's single-shell reload and idle logic.
            if (!held || !Ready(p, w) || w->Clip1() <= 0)
                return false;
            w->AbortReload();
            w->m_flSfmStart = MAX(now, 0.0001f);
            w->m_flSfmEnd = now + Attr(w, "grenade_launcher_mortar_mode", 1.f);
            w->SendWeaponAnim(ACT_VM_PULLBACK);
            w->WeaponSound(SPECIAL1);
        }
        if (p->m_nButtons & IN_ATTACK2)
            w->SecondaryAttack();
        if (!w->CanAttack() || !held || now >= w->m_flSfmEnd)
        {
            if (Ready(p, w) && w->Clip1() > 0)
                w->PrimaryAttack();
            w->m_flSfmStart = 0.f;
            w->m_flSfmEnd = 0.f;
        }
        return true;
    }
}

void OrdnanceTick(CTFPlayer *p, CTFWeaponBase *w)
{
    if (w->m_iSfmDefinition < 0)
        return;
    const int id = w->GetWeaponID();
    if (id != TF_WEAPON_ROCKETLAUNCHER && id != TF_WEAPON_SHOTGUN_SOLDIER)
        return;
    const bool equipped = p->GetActiveTFWeapon() == w;
    if (IsItem(w, "tf_weapon_particle_cannon") || IsItem(w, "tf_weapon_raygun"))
    {
        if (w->m_iSfmMode == OrdnanceNew)
        {
            SetEnergy(w, EnergyShots);
            w->m_iSfmMode = OrdnanceIdle;
        }
        if (!equipped)
        {
            if (w->m_iSfmMode == ChargingPlasma)
                EndPlasmaCharge(p, w);
            w->m_iSfmMode = OrdnanceIdle;
        }
    }
    else if (id == TF_WEAPON_ROCKETLAUNCHER && Attr(w, "auto_fires_full_clip") != 0.f)
    {
        if (w->m_iSfmMode == OrdnanceNew)
        {
            w->m_iClip1 = 0;
            w->m_iSfmMode = OrdnanceIdle;
        }
        if (!equipped)
            w->m_iSfmMode = w->Clip1() ? FiringSalvo : OrdnanceIdle;
    }
    else if (IsItem(w, "tf_weapon_rocketlauncher_airstrike") && (p->GetFlags() & FL_ONGROUND)
             && gpGlobals->curtime >= w->m_flSfmEnd)
    {
        w->m_flSfmEnd = 0.f;
    }
}

bool OrdnanceFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    if (w->m_iSfmDefinition < 0)
        return false;
    switch (w->GetWeaponID())
    {
    case TF_WEAPON_SHOTGUN_SOLDIER:
        if (!IsItem(w, "tf_weapon_raygun"))
            return false;
        EnergyFrame(p, static_cast<CTFWeaponBaseGun *>(w), false);
        return true;
    case TF_WEAPON_ROCKETLAUNCHER:
        if (IsItem(w, "tf_weapon_particle_cannon"))
            EnergyFrame(p, static_cast<CTFWeaponBaseGun *>(w), true);
        else if (Attr(w, "auto_fires_full_clip") != 0.f)
            BazookaFrame(p, static_cast<CTFRocketLauncher *>(w));
        else
            return false;
        return true;
    case TF_WEAPON_GRENADELAUNCHER:
        return IsItem(w, "tf_weapon_cannon") && CannonFrame(p, static_cast<CTFGrenadeLauncher *>(w));
    case TF_WEAPON_PIPEBOMBLAUNCHER:
    {
        // The legacy base only calls WeaponIdle with *all* buttons up.
        // Releasing a sticky or reaching max charge still works while
        // detonating previous bombs or holding reload.
        auto *launcher = static_cast<CTFPipebombLauncher *>(w);
        const float start = launcher->GetChargeBeginTime();
        if (start <= 0.f || !(p->m_nButtons & (IN_ATTACK2 | IN_RELOAD)) || !Ready(p, w) || w->Clip1() <= 0)
            return false;
        if ((p->m_nButtons & IN_ATTACK) && gpGlobals->curtime - start < launcher->GetChargeMaxTime())
            return false;
        if (p->m_nButtons & IN_ATTACK2)
            launcher->SecondaryAttack();
        if (p->IsAlive())
            launcher->LaunchGrenade();
        return true;
    }
    default:
        return false;
    }
}
}
