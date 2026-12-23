#include "cbase.h"
#include "weapon_runtime.h"
#include "throwables.h"
#ifdef GAME_DLL
#include "sceneentity.h"
#endif

namespace SfmTf
{
namespace Throwables
{
    Kind Identify(const CTFWeaponBase *w)
    {
        if (!w || w->m_iSfmDefinition < 0) return Kind::None;
        if (w->m_iSfmSlot == Melee)
        {
            if (IsItem(w, "tf_weapon_bat_wood")) return Kind::Baseball;
            if (IsItem(w, "tf_weapon_bat_giftwrap")) return Kind::Ornament;
            return Kind::None;
        }
        if (w->m_iSfmSlot != Secondary) return Kind::None;
        if (IsItem(w, "tf_weapon_jar")) return Kind::Jar;
        if (IsItem(w, "tf_weapon_jar_milk")) return Kind::Milk;
        if (IsItem(w, "tf_weapon_jar_gas")) return Kind::Gas;
        if (IsItem(w, "tf_weapon_cleaver")) return Kind::Cleaver;
        if (IsItem(w, "tf_weapon_lunchbox_drink"))
            return int(Attr(w, "set_weapon_mode")) == 2 ? Kind::Cola : Kind::Bonk;
        if (IsItem(w, "tf_weapon_lunchbox"))
        {
            int mode = int(Attr(w, "set_weapon_mode"));
            return mode >= 0 && mode <= 7 ? Kind(int(Kind::Sandwich) + mode) : Kind::Sandwich;
        }
        return Kind::None;
    }

    float Recharge(const CTFWeaponBase *w, Kind k)
    {
        if (Food(k) || k == Kind::Gas)
        {
            float base = k == Kind::Gas ? 60.f : (Bar(k) || k == Kind::Banana ? 10.f : 30.f);
            return MAX(0.1f, Attr(w, "item_meter_charge_rate", base) * Attr(w, "mult_item_meter_charge_rate", 1.f));
        }
        float base = Ball(k) ? 10.f : (Drink(k) ? 30.f : (k == Kind::Cleaver ? 5.1f : 20.1f));
        return MAX(0.1f, base * Attr(w, "effectbar_recharge_rate", k == Kind::Ornament ? 0.75f : 1.f));
    }

    // Independent one-shot reserves. The same Scout can carry a bat and a
    // cleaver, and neither can use the disposable pistol's clip or reserve.
    void Refill(CTFWeaponBase *w)
    {
        w->m_flSfmReady = 0.f;
        w->m_flSfmMeter = 100.f;
        w->m_iSfmCount = 1;
        if (w->m_iSfmSlot == Secondary && w->GetMaxClip1() == 1) w->m_iClip1 = 1;
    }

    void Spend(CTFWeaponBase *w, Kind k)
    {
        w->m_flSfmReady = gpGlobals->curtime + Recharge(w, k);
        w->m_flSfmMeter = 0.f;
        w->m_iSfmCount = 0;
        if (w->m_iSfmSlot == Secondary && w->GetMaxClip1() == 1) w->m_iClip1 = 0;
    }

    static void UpdateMeter(CTFWeaponBase *w, Kind k)
    {
        if (w->m_iSfmCount > 0) return;
        if (k == Kind::Gas)
        {
            // GiveDefaultAmmo runs at cabinets, but the can denies resupply.
            if (w->m_flSfmReady == 0.f) Spend(w, k);
            if (w->Clip1() > 0) w->m_iClip1 = 0;
        }
        else if (!Ball(k) && w->Clip1() > 0 && w->GetMaxClip1() == 1)
        {
            Refill(w);
            return;
        }
        float left = w->m_flSfmReady - gpGlobals->curtime;
        if (left <= 0.f)
            Refill(w);
        else
            w->m_flSfmMeter = clamp(100.f * (1.f - left / Recharge(w, k)), 0.f, 100.f);
    }

    static bool ReleasePoint(CTFPlayer *p, Kind k, Vector &point)
    {
        if (p->GetWaterLevel() == WL_Eyes) return false;
        Vector forward, right, up;
        AngleVectors(p->EyeAngles(), &forward, &right, &up);
        Vector start = p->EyePosition();
        Vector end = p->Weapon_ShootPosition() + forward * 16.f + right * 8.f - up * 6.f;
        if (Ball(k))
        {
            start = p->GetAbsOrigin() + Vector(0, 0, 50);
            end = start + forward * 32.f;
        }
        const Vector size(8, 8, 8);
        trace_t tr;
        UTIL_TraceHull(start, end, -size, size, MASK_SOLID_BRUSHONLY, p, COLLISION_GROUP_NONE, &tr);
        point = tr.endpos;
        return !tr.startsolid && (!Ball(k) || !tr.DidHit());
    }

    static void SwitchAfterUse(CTFPlayer *p, CTFWeaponBase *w, bool forceMelee)
    {
#ifdef GAME_DLL
        if (p->IsTaunting() || (!forceMelee && p->GetActiveWeapon() != w)) return;
        CTFWeaponBase *next = forceMelee ? nullptr : SlotWeapon(p, Primary);
        if (!next || Passive(next) || !next->HasAnyAmmo()) next = SlotWeapon(p, Melee);
        if (next && next != p->GetActiveWeapon()) p->Weapon_Switch(next);
#endif
    }

    static void Release(CTFPlayer *p, CTFWeaponBase *w, Kind k)
    {
        Vector point;
        bool fired = ReleasePoint(p, k, point);
#ifdef GAME_DLL
        if (fired) fired = Launch(p, w, k, point);
#endif
        w->m_iSfmMode = Idle;
        if (!fired)
        {
            Refill(w);
            return;
        }
        if (Ball(k))
            Spend(w, k);
        else
        {
            w->m_iSfmMode = Recovering;
            w->m_flSfmNext = gpGlobals->curtime + 0.4f;
        }
    }

    static void StartMeal(CTFPlayer *p, CTFWeaponBase *w, Kind k)
    {
        const bool drink = Drink(k);
        const float duration = drink ? 0.9f : 4.3f;
        w->m_iSfmMode = drink ? Drinking : Bite1;
        w->m_flSfmStart = gpGlobals->curtime;
        w->m_flSfmNext = gpGlobals->curtime + (drink ? 0.9f : 1.f);
        if (drink || Bar(k) || k == Kind::Steak || p->GetHealth() < p->GetMaxHealth())
            Spend(w, k);

        Animate(p, w, duration);
#ifdef GAME_DLL
        if (drink)
        {
            // The class slot is backed by a pistol, so normal Taunt() would
            // choose a pistol response. Use the retail WeaponIsLunchboxDrink
            // response only when the mounted profile has cached that scene.
            const char *scene = "scenes/player/scout/low/taunt04_v1.vcd";
            if (GetSceneDuration(scene) > 0.f) p->PlayScene(scene);
        }
        else if (!p->IsTaunting() && GetSceneDuration("scenes/player/heavy/low/taunt04.vcd") > 0.f)
            p->Taunt();
        // The legacy Heavy taunt schedules its own repeating 30 HP heal.
        if (p->m_iTauntAttack == TAUNTATK_HEAVY_EAT)
        {
            p->m_iTauntAttack = TAUNTATK_NONE;
            p->m_flTauntAttackTime = 0.f;
        }
        p->SetAbsVelocity(vec3_origin);
#endif
        p->TeamFortress_SetSpeed();
    }

    static void Bite(CTFPlayer *p, CTFWeaponBase *w, Kind k)
    {
        if (k == Kind::Steak)
        {
            w->m_flSfmEnd = gpGlobals->curtime + 16.f;
            return;
        }
        if (Bar(k)) w->m_flSfmEnd = gpGlobals->curtime + 30.f;
#ifdef GAME_DLL
        const int amount = int((Bar(k) ? 25.f : 75.f) * Attr(w, "lunchbox_healing_scale", k == Kind::Banana ? 0.67f : 1.f));
        if (Bar(k)) p->SetMaxHealth(p->GetMaxHealth());
        p->TakeHealth(amount, DMG_GENERIC);
        if (k == Kind::Ammo) p->GiveAmmo(p->GetMaxAmmo(TF_AMMO_PRIMARY) / 4, TF_AMMO_PRIMARY, true);
#endif
    }

    static void UpdateMeal(CTFPlayer *p, CTFWeaponBase *w, Kind k)
    {
        if (p->GetActiveWeapon() != w || p->GetWaterLevel() == WL_Eyes || !p->GetGroundEntity())
        {
            w->m_iSfmMode = Idle;
            w->m_flSfmStart = 0.f;
            p->TeamFortress_SetSpeed();
            return;
        }
        if (gpGlobals->curtime < w->m_flSfmNext) return;
        if (w->m_iSfmMode == Drinking)
        {
            w->m_flSfmEnd = gpGlobals->curtime + 8.f;
#ifdef GAME_DLL
            BeginDrink(p, k);
#endif
        }
        else if (w->m_iSfmMode != Finishing)
        {
            Bite(p, w, k);
            w->m_iSfmMode += 1;
            w->m_flSfmNext += w->m_iSfmMode == Finishing ? 0.3f : 1.f;
            return;
        }
        if (p->IsTaunting())
        {
            w->m_iSfmMode = Finishing;
            return;
        }
        w->m_iSfmMode = Idle;
        w->m_flSfmStart = 0.f;
        p->TeamFortress_SetSpeed();
        if (w->m_iSfmCount == 0 || k == Kind::Steak)
            SwitchAfterUse(p, w, k == Kind::Steak);
    }

    static bool Busy(const CTFWeaponBase *w)
    {
        return w && w->m_iSfmMode >= Drinking && w->m_iSfmMode <= Finishing;
    }
}

using namespace Throwables;

float ThrowableSpeed(CTFPlayer *p, float speed)
{
    CTFWeaponBase *w = SlotWeapon(p, Secondary);
    Kind k = Identify(w);
    if ((Food(k) || Drink(k)) && Busy(w)) return 1.f;
    if (k == Kind::Steak && w->m_flSfmEnd > gpGlobals->curtime)
        return MIN(speed * 1.3f, p->GetPlayerClass()->GetMaxSpeed() * 1.35f);
    return speed;
}

#ifdef GAME_DLL
int ThrowableHealth(CTFPlayer *p, int health)
{
    CTFWeaponBase *w = SlotWeapon(p, Secondary);
    return Bar(Identify(w)) && w->m_flSfmEnd > gpGlobals->curtime ? health + 50 : health;
}
#endif

void ThrowableTick(CTFPlayer *p, CTFWeaponBase *w)
{
    Kind k = Identify(w);
    if (k == Kind::None || !p || !p->IsAlive()) return;
#ifdef GAME_DLL
    if (k == Kind::Gas && !w->m_iSfmCount && w->m_flSfmReady == 0.f) RestoreGas(p, w);
#endif
    UpdateMeter(w, k);
    if (w->m_iSfmMode == WindingUp && gpGlobals->curtime >= w->m_flSfmNext)
        Release(p, w, k);
    else if (w->m_iSfmMode == Recovering && gpGlobals->curtime >= w->m_flSfmNext)
    {
        w->m_iSfmMode = Idle;
        SwitchAfterUse(p, w, false);
    }
    if (!Food(k) && !Drink(k)) return;

#ifdef GAME_DLL
    // A manual taunt with a lunchbox must obey the same ammo and healing rules.
    if (Food(k) && p->GetActiveWeapon() == w && p->m_iTauntAttack == TAUNTATK_HEAVY_EAT)
    {
        p->m_iTauntAttack = TAUNTATK_NONE;
        p->m_flTauntAttackTime = 0.f;
        if (p->IsTaunting() && w->m_iSfmMode == Idle && w->m_iSfmCount) StartMeal(p, w, k);
    }
#endif
    if (Busy(w)) UpdateMeal(p, w, k);

    if (w->m_flSfmEnd <= 0.f) return;
    // Stock weapons skip WeaponFrame. Suppress their ItemPostFrame too,
    // without keeping the Scout locked if the drink is unequipped.
    if (k == Kind::Bonk && w->m_flSfmEnd > gpGlobals->curtime && p->GetNextAttack() <= gpGlobals->curtime)
        p->SetNextAttack(gpGlobals->curtime + gpGlobals->interval_per_tick);
    if (w->m_flSfmEnd <= gpGlobals->curtime)
    {
        w->m_flSfmEnd = 0.f;
        if (k == Kind::Steak) p->TeamFortress_SetSpeed();
#ifdef GAME_DLL
        if (Bar(k)) p->SetMaxHealth(p->GetMaxHealth());
        if (k == Kind::Bonk) FinishBonk(p);
#endif
    }
    else if (k == Kind::Steak && !Busy(w))
        SwitchAfterUse(p, w, true);
}

bool ThrowableFrame(CTFPlayer *p, CTFWeaponBase *w)
{
    if (!p || !w || !p->IsAlive()) return false;
    if (p->IsPlayerClass(TF_CLASS_SCOUT) || p->IsPlayerClass(TF_CLASS_HEAVYWEAPONS))
    {
        // A boosted Scout or Heavy normally has another weapon out by now.
        CTFWeaponBase *item = SlotWeapon(p, Secondary);
        Kind effect = Identify(item);
        if ((Food(effect) || Drink(effect)) && Busy(item)) return true;
        if (item && item->m_flSfmEnd > gpGlobals->curtime &&
            (effect == Kind::Bonk || (effect == Kind::Steak && w != SlotWeapon(p, Melee))))
            return true;
    }

    Kind k = Identify(w);
    if (k == Kind::None) return false;
    const bool secondary = (p->m_nButtons & IN_ATTACK2) != 0;
    const bool primary = (p->m_nButtons & IN_ATTACK) != 0;
    if (Ball(k) && !secondary) return false;

    UpdateMeter(w, k);
    if (p->IsTaunting() || w->m_iSfmMode != Idle || !w->m_iSfmCount || !Ready(p, w))
        return !Ball(k) || w->m_iSfmMode == WindingUp;

    if (Food(k) && secondary)
    {
#ifdef GAME_DLL
        if (!DropFood(p, w, k)) return true;
#endif
        Spend(w, k);
        Animate(p, w, 0.5f);
        SwitchAfterUse(p, w, false);
        return true;
    }
    if (Drink(k) || Food(k))
    {
        if (primary && p->GetGroundEntity() && p->GetWaterLevel() != WL_Eyes &&
            (k != Kind::Bonk || !p->HasItem()))
            StartMeal(p, w, k);
        else
            w->WeaponIdle();
        return true;
    }
    if (!Ball(k) && !primary && !(k == Kind::Cleaver && secondary))
    {
        w->WeaponIdle();
        return true;
    }
    Vector point;
    if (!ReleasePoint(p, k, point)) return !Ball(k);
    w->m_iSfmMode = WindingUp;
    w->m_flSfmNext = gpGlobals->curtime + 0.1f;
    if (!Ball(k)) Spend(w, k);
    Animate(p, w, Ball(k) ? 0.25f : 0.5f, Ball(k) ? ACT_VM_SECONDARYATTACK : ACT_VM_PRIMARYATTACK);
    return true;
}
}
