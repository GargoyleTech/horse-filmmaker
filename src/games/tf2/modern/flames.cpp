#include "cbase.h"
#include "weapon_runtime.h"
#include "flames.h"
#include "tf_weapon_flamethrower.h"
#include "tf_weapon_minigun.h"
#include "particles/particles.h"

namespace SfmTf
{
bool FlameParticle(const char *name)
{
    return g_pParticleSystemMgr && g_pParticleSystemMgr->FindParticleSystem(name);
}

// Pressure continues to build when the weapon is put away. The deadline
// controls both attacks and the meter is derived from it for prediction.
void BeginPressureRecharge(CTFWeaponBase *w, bool airblast)
{
    const float interval = MAX(0.01f, Attr(w, "item_meter_charge_rate", 0.8f));
    w->m_iSfmMode = airblast ? 3 : 1;
    w->m_flSfmMeter = 0;
    w->m_flSfmEnd = airblast ? interval * 2.0f : interval;
    w->m_flSfmReady = gpGlobals->curtime + w->m_flSfmEnd;
    w->m_flNextPrimaryAttack = w->m_flSfmReady;
    w->m_flNextSecondaryAttack = w->m_flSfmReady;
}

#ifdef GAME_DLL
void AcceleratePressure(CTFWeaponBase *w)
{
    // Only the first hit of each shot speeds up the remaining charge.
    if (w->m_iSfmMode != 1 || w->m_flSfmReady <= gpGlobals->curtime)
        return;

    const float oldReady = w->m_flSfmReady;
    w->m_iSfmMode = 2;
    w->m_flSfmEnd /= 1.5f;
    w->m_flSfmReady = gpGlobals->curtime + (oldReady - gpGlobals->curtime) / 1.5f;
    // Preserve any longer lock imposed by a weapon switch.
    if (w->m_flNextPrimaryAttack <= oldReady)
        w->m_flNextPrimaryAttack = w->m_flSfmReady;
    if (w->m_flNextSecondaryAttack <= oldReady)
        w->m_flNextSecondaryAttack = w->m_flSfmReady;
}
#endif

static void FireballFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    const float now = gpGlobals->curtime;
    const int buttons = p->m_nButtons;
    if (!(buttons & (IN_ATTACK | IN_ATTACK2)))
    {
        if (!w->ReloadOrSwitchWeapons())
            w->WeaponIdle();
        return;
    }
    if (w->m_flSfmReady > now || !Ready(p, w))
        return;
    if (buttons & IN_ATTACK2)
    {
        // The flamethrower handles cost, the deflection and the pressure
        // penalty together, so a failed airblast never consumes pressure.
        w->SecondaryAttack();
        return;
    }
    if (p->GetWaterLevel() == WL_Eyes || p->GetAmmoCount(w->GetPrimaryAmmoType()) <= 0)
    {
        w->WeaponSound(EMPTY);
        w->m_flNextPrimaryAttack = now + 0.2f;
        return;
    }

    Animate(p, w, Attr(w, "item_meter_charge_rate", 0.8f));
    p->RemoveAmmo(1, w->GetPrimaryAmmoType());
    BeginPressureRecharge(w, false);
#ifdef GAME_DLL
    const char *sound = p->m_Shared.InCond(TF_COND_CRITBOOSTED) ? "Weapon_DragonsFury.SingleCrit" : "Weapon_DragonsFury.Single";
    if (!FlameSound(w, sound))
        w->WeaponSound(SINGLE);
    p->NoteWeaponFired();
    LaunchFireball(p, w);
#endif
}

#ifdef GAME_DLL
static void IgnitePhlog(CTFPlayer *p, CTFWeaponBase *w)
{
    if (p->GetWaterLevel() == WL_Eyes || !p->GetGroundEntity() || w->m_iSfmMode != 0 ||
        w->m_flSfmMeter < 100.0f || w->m_flSfmReady > gpGlobals->curtime)
        return;

    // Use the existing Pyro scene. Some SFM content sets have no voice
    // response for the equipped weapon, so retain a timed charge in that case.
    if (!p->IsTaunting())
        p->Taunt();
    w->m_iSfmMode = 1;
    w->m_flSfmEnd = p->IsTaunting() ? 0.0f : gpGlobals->curtime + 2.0f;
    w->m_flNextSecondaryAttack = gpGlobals->curtime + 1.0f;
    p->SetAbsVelocity(vec3_origin);
    if (!p->m_Shared.InCond(TF_COND_INVULNERABLE))
        p->m_Shared.AddCond(TF_COND_INVULNERABLE, 0.25f);
}

static void PhlogTick(CTFPlayer *p, CTFWeaponBase *w)
{
    const float now = gpGlobals->curtime;
    if (w->m_iSfmMode == 0)
    {
        if (p->GetActiveTFWeapon() == w && p->IsTaunting())
            IgnitePhlog(p, w);
        return;
    }
    if (w->m_iSfmMode == 1)
    {
        if (p->IsTaunting() || now < w->m_flSfmEnd)
        {
            // Never shorten an existing Medic charge.
            const float remaining = p->m_Shared.GetConditionDuration(TF_COND_INVULNERABLE);
            if (remaining >= 0 && remaining < 0.1f)
                p->m_Shared.AddCond(TF_COND_INVULNERABLE, 0.25f);
            return;
        }
        w->m_iSfmMode = 2;
        w->m_flSfmEnd = now + 10.0f;
        w->m_flSfmReady = w->m_flSfmEnd + 0.6f;
    }
    // The crit bonus belongs to the primary weapon only.
    w->m_flSfmMeter = clamp((w->m_flSfmEnd - now) * 10.0f, 0.0f, 100.0f);
    if (now >= w->m_flSfmEnd)
        w->m_iSfmMode = 0;
}
#endif

bool FlamesFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    if (w->m_iSfmDefinition < 0)
        return false;
    if (IsFireball(w))
    {
        FireballFrame(p, w);
        return true;
    }
    if (IsPhlog(w))
    {
#ifdef GAME_DLL
        if ((p->m_nButtons & IN_ATTACK2) && w->CanAttack() && w->m_flNextSecondaryAttack <= gpGlobals->curtime)
            IgnitePhlog(p, w);
#endif
        // Let ItemPostFrame wind down the old flame loop as the taunt starts.
        return false;
    }
    if (!IsItem(w, "tf_weapon_flaregun_revenge"))
        return false;

    // The Manmelter is an energy weapon. Do not let the stock ammo and
    // auto-switch checks prevent firing or extinguishing with empty reserves.
    if ((p->m_nButtons & IN_ATTACK2) && w->CanAttack())
    {
        if (w->m_flSfmStart == 0)
        {
            w->m_flSfmStart = MAX(gpGlobals->curtime, 0.001f);
            w->SendWeaponAnim(ACT_VM_SECONDARYATTACK);
        }
#ifdef GAME_DLL
        if (gpGlobals->curtime >= w->m_flSfmNext)
            AbsorbFlames(p, w);
#endif
    }
    else
    {
        w->m_flSfmStart = 0;
        if ((p->m_nButtons & IN_ATTACK) && Ready(p, w))
            w->PrimaryAttack();
        else
            w->WeaponIdle();
    }
    return true;
}

static void MinigunSpin(CTFPlayer *p, CTFWeaponBase *w, bool spinning)
{
    const float now = gpGlobals->curtime;
    if (!spinning || p->GetAmmoCount(w->GetPrimaryAmmoType()) <= 0)
    {
        w->m_flSfmNext = 0;
        return;
    }
    if (w->m_flSfmNext == 0)
    {
        w->m_flSfmReady = now;
        w->m_flSfmNext = now + 0.5f;
    }
    if (now >= w->m_flSfmNext)
    {
#ifdef GAME_DLL
        const float damage = Attr(w, "ring_of_fire_while_aiming");
        if (damage > 0)
            RingOfFire(p, w, damage);
#endif
        w->m_flSfmNext = now + 0.5f;
    }
    // Fractional drain survives short changes between firing and spinning.
    const float drain = Attr(w, "uses_ammo_while_aiming") * MAX(0.0f, now - w->m_flSfmReady);
    w->m_flSfmReady = now;
    w->m_flSfmMeter += drain;
    const int whole = int(w->m_flSfmMeter);
    if (whole > 0)
    {
        p->RemoveAmmo(whole, w->GetPrimaryAmmoType());
        w->m_flSfmMeter -= whole;
    }
}

static void FinishFastSwitch(CTFPlayer *p, CTFWeaponBase *from)
{
    CTFWeaponBase *next = p->GetActiveTFWeapon();
    const int target = from->m_iSfmCount;
    from->m_iSfmCount = 0;
    if (!next || next->entindex() != target)
        return;
    const float start = from->m_flSfmNext;
    const float deployed = next->m_flNextPrimaryAttack;
    if (deployed <= start || deployed <= from->m_flSfmReady || p->GetNextAttack() != deployed)
        return;
    const float draw = (deployed - start) * Attr(from, "mult_switch_from_wep_deploy_time", 1.f);
    const float ready = MAX(start + draw, from->m_flSfmReady.Get());
    next->m_flNextPrimaryAttack = ready;
    if (next->m_flNextSecondaryAttack == deployed)
        next->m_flNextSecondaryAttack = MAX(ready, from->m_flSfmEnd.Get());
    p->SetNextAttack(ready);
}

void FlamesTick(CTFPlayer *p, CTFWeaponBase *w)
{
    if (w->m_iSfmDefinition < 0 || !p->IsAlive())
        return;
    if (w->m_iSfmSlot != Primary)
        return;
    if (w->m_iSfmCount > 0 && IsItem(w, "tf_weapon_flamethrower"))
        FinishFastSwitch(p, w);
    if (IsItem(w, "tf_weapon_minigun") && Attr(w, "ring_of_fire_while_aiming") != 0)
    {
        auto *gun = dynamic_cast<CTFMinigun *>(w);
        MinigunSpin(p, w, gun && p->GetActiveTFWeapon() == w && gun->SfmSpunUp());
    }
    else if (IsFireball(w))
    {
        const float remaining = w->m_flSfmReady - gpGlobals->curtime;
        if (remaining > 0 && w->m_flSfmEnd > 0)
            w->m_flSfmMeter = clamp(100.0f * (1.0f - remaining / w->m_flSfmEnd), 0.0f, 100.0f);
        else
        {
            w->m_flSfmMeter = 100;
            w->m_iSfmMode = 0;
        }
        auto *gun = dynamic_cast<CTFFlameThrower *>(w);
        if (gun)
            gun->SfmResetBurst();
    }
#ifdef GAME_DLL
    else if (IsPhlog(w))
        PhlogTick(p, w);
#endif
}
}
