#include "cbase.h"
#include "weapon_runtime.h"
#include "archery.h"
#include "throwables.h"
#include "action.h"
#include "tf_weaponbase_grenadeproj.h"
#include "igamesystem.h"

// Implemented by the legacy server in tf_player.cpp.
extern float DamageForce(const Vector &size, float damage, float scale);
extern ConVar tf_damageforcescale_other;

namespace SfmTf
{
namespace Throwables
{
    // The legacy TF_COND array has no entries for the modern coatings. Keep
    // these off the shared condition bitfield and scope each to one life.
    struct Effects
    {
        CHandle<CTFPlayer> player;
        float spawnTime = 0;
        bool spawnCounter = false;
        float jar = 0, milk = 0, gas = 0, water = 0, mark = 0;
        float dodged = 0, burning = 0, nextBurn = 0;
        CHandle<CTFPlayer> gasOwner;
        CHandle<CTFWeaponBase> gasWeapon;
        CHandle<CTFPlayer> burnOwner;
        CHandle<CTFWeaponBase> burnWeapon;
        CHandle<CTFWeaponBase> lastWeapon;
        float lastAttack = 0;
        float nextReveal = 0;
        int drips = 0;
    };

    struct Wound
    {
        CHandle<CTFPlayer> victim, attacker;
        CHandle<CTFWeaponBase> weapon;
        float spawnTime;
        bool spawnCounter;
        float next, end;
    };

    static Effects players[MAX_PLAYERS + 1];
    static CUtlVector<Wound> wounds;

    // The loadout code clears weapon fields on death. Gas, unlike the other
    // consumables, retains the earned fraction and never charges while dead.
    struct GasReserve
    {
        CHandle<CTFPlayer> player;
        int definition = -1;
        float remaining = 0.f;
    };
    static GasReserve reserves[MAX_PLAYERS + 1];

    void RestoreGas(CTFPlayer *p, CTFWeaponBase *w)
    {
        const auto &reserve = reserves[p->entindex()];
        if (reserve.player.Get() != p || reserve.definition != w->m_iSfmDefinition) return;
        if (reserve.remaining <= 0.f) Refill(w);
        else w->m_flSfmReady = gpGlobals->curtime + reserve.remaining;
    }

    static void SaveGas(CTFPlayer *p)
    {
        auto &reserve = reserves[p->entindex()];
        auto *w = p->IsPlayerClass(TF_CLASS_PYRO) ? SlotWeapon(p, Secondary) : nullptr;
        if (!IsItem(w, "tf_weapon_jar_gas"))
        {
            reserve.definition = -1;
            return;
        }
        if (!w->m_iSfmCount && w->m_flSfmReady == 0.f) return;
        reserve.player = p;
        reserve.definition = w->m_iSfmDefinition;
        reserve.remaining = MAX(0.f, w->m_flSfmReady - gpGlobals->curtime);
    }

    static void SetDrips(CTFPlayer *p, Effects &s, int mask)
    {
        int changed = s.drips ^ mask;
        if (changed & 1) Drips(p, Kind::Jar, (mask & 1) != 0);
        if (changed & 2) Drips(p, Kind::Milk, (mask & 2) != 0);
        if (changed & 4) Drips(p, Kind::Gas, (mask & 4) != 0);
        s.drips = mask;
    }

    static Effects &PlayerEffects(CTFPlayer *p)
    {
        Effects &s = players[p->entindex()];
        if (s.player.Get() != p || s.spawnTime != p->GetSpawnTime() || s.spawnCounter != p->m_iSpawnCounter)
        {
            if (s.player.Get() == p) SetDrips(p, s, 0);
            s = Effects{};
            s.player = p;
            s.spawnTime = p->GetSpawnTime();
            s.spawnCounter = p->m_iSpawnCounter;
        }
        return s;
    }

    static Kind Buff(CTFPlayer *p)
    {
        if (!p) return Kind::None;
        CTFWeaponBase *w = SlotWeapon(p, Secondary);
        return w && w->m_flSfmEnd > gpGlobals->curtime ? Identify(w) : Kind::None;
    }

    bool Phased(CTFPlayer *p)
    {
        return Buff(p) == Kind::Bonk;
    }

    void BeginDrink(CTFPlayer *p, Kind k)
    {
        Effects &s = PlayerEffects(p);
        s.dodged = 0;
        s.lastWeapon = nullptr;
        if (k == Kind::Bonk && p->HasTheFlag()) p->DropFlag();
        SplashEffect(p, k);
    }

    void FinishBonk(CTFPlayer *p)
    {
        Effects &s = PlayerEffects(p);
        if (s.dodged > 0)
        {
            float slow = RemapValClamped(s.dodged, 10.f, 200.f, 0.25f, 0.5f);
            // Legacy StunPlayerMovement takes the fraction of speed retained.
            p->m_Shared.StunPlayerMovement(5.f, 1.f - slow);
            s.dodged = 0;
        }
    }

    void Coat(CTFPlayer *p, CTFPlayer *owner, CTFWeaponBase *launcher, Kind k)
    {
        if (!p->IsAlive() || p->GetWaterLevel() >= WL_Waist ||
            p->m_Shared.InCond(TF_COND_INVULNERABLE) || Phased(p)) return;
        Effects &s = PlayerEffects(p);
        const float end = gpGlobals->curtime + 10.f;
        if (k == Kind::Jar) s.jar = end;
        if (k == Kind::Milk) s.milk = end;
        if (k == Kind::Gas)
        {
            s.gas = end;
            s.gasOwner = owner;
            s.gasWeapon = launcher;
        }
        SplashEffect(p, k);
    }

    void Bleed(CTFPlayer *p, CTFPlayer *owner, CTFWeaponBase *launcher)
    {
        // Subsequent hits from this same weapon refresh the expiry. Different
        // sources (including one Scout's ornament and cleaver) stack.
        const float now = gpGlobals->curtime;
        const float end = now + Attr(launcher, "bleeding_duration", 5.f);
        FOR_EACH_VEC(wounds, i)
        {
            Wound &b = wounds[i];
            if (b.victim.Get() == p && b.attacker.Get() == owner && b.weapon.Get() == launcher &&
                b.spawnTime == p->GetSpawnTime() && b.spawnCounter == p->m_iSpawnCounter)
            {
                b.end = end;
                return;
            }
        }
        Wound &b = wounds[wounds.AddToTail()];
        b.victim = p;
        b.attacker = owner;
        b.weapon = launcher;
        b.spawnTime = p->GetSpawnTime();
        b.spawnCounter = p->m_iSpawnCounter;
        b.next = now;
        b.end = end;
    }

    bool StopBleeding(CTFPlayer *p)
    {
        bool removed = ActionStopBleeding(p);
        for (int i = wounds.Count() - 1; i >= 0; --i)
        {
            if (wounds[i].victim.Get() != p) continue;
            wounds.FastRemove(i);
            removed = true;
        }
        return removed;
    }

    static void UpdateWounds()
    {
        const float now = gpGlobals->curtime;
        for (int i = wounds.Count() - 1; i >= 0; --i)
        {
            if (i >= wounds.Count()) continue;
            Wound &b = wounds[i];
            CTFPlayer *p = b.victim.Get();
            if (!p || !p->IsAlive() || !b.attacker.Get() || b.spawnTime != p->GetSpawnTime() ||
                b.spawnCounter != p->m_iSpawnCounter || now >= b.end || p->m_Shared.InCond(TF_COND_INVULNERABLE))
            {
                wounds.FastRemove(i);
                continue;
            }
            if (p->m_Shared.GetNumHealers()) b.end -= 2.f * gpGlobals->frametime;
            if (now < b.next) continue;
            b.next += 0.5f;
            CTakeDamageInfo tick(b.attacker.Get(), b.attacker.Get(), b.weapon.Get(), 4.f,
                                 DMG_SLASH | DMG_PREVENT_PHYSICS_FORCE | DMG_NEVERGIB);
            tick.SetDamagePosition(p->WorldSpaceCenter());
            p->TakeDamage(tick);
        }
    }

    static void Ignite(CTFPlayer *p, Effects &s)
    {
        s.gas = 0;
        s.burnOwner = s.gasOwner.Get() ? s.gasOwner.Get() : p;
        s.burnWeapon = s.gasWeapon;
        s.burning = gpGlobals->curtime + 10.f;
        s.nextBurn = gpGlobals->curtime;
        p->m_Shared.Burn(s.burnOwner.Get(), s.burnWeapon.Get());
    }

    static void UpdateBurn(CTFPlayer *p, Effects &s)
    {
        if (s.burning <= 0.f) return;
        const float now = gpGlobals->curtime;
        if (!p->m_Shared.InCond(TF_COND_BURNING) || p->GetWaterLevel() >= WL_Waist ||
            p->m_Shared.InCond(TF_COND_INVULNERABLE) || !s.burnOwner.Get() || now >= s.burning)
        {
            s.burning = 0.f;
            return;
        }
        // The stock burn think explicitly skips Pyros and gives them only a
        // brief flame visual. Gas is the exception. Keep its fire extinguishable.
        if (!p->IsPlayerClass(TF_CLASS_PYRO)) return;
        if (p->m_Shared.GetNumHealers()) s.burning -= 2.f * gpGlobals->frametime;
        p->m_Shared.Burn(s.burnOwner.Get(), s.burnWeapon.Get());
        if (now < s.nextBurn) return;
        s.nextBurn += 0.5f;
        p->TakeDamage(CTakeDamageInfo(s.burnOwner.Get(), s.burnOwner.Get(), s.burnWeapon.Get(),
                      4.f, DMG_BURN | DMG_PREVENT_PHYSICS_FORCE, TF_DMG_CUSTOM_BURNING));
    }

    static void UpdateCola(CTFPlayer *p, Effects &s)
    {
        // Observe the actual attack timer changing, including shots and bat
        // swings that miss. Holding attack through a reload never marks a Scout.
        CTFWeaponBase *w = p->GetActiveTFWeapon();
        if (!w) return;
        const float next = w->m_flNextPrimaryAttack;
        if (w == s.lastWeapon.Get() && next > s.lastAttack && next > gpGlobals->curtime &&
            (p->m_nButtons & IN_ATTACK || (p->m_nButtons & IN_ATTACK2 && Ball(Identify(w)))) &&
            !w->m_bInReload && Buff(p) == Kind::Cola)
        {
            s.mark = gpGlobals->curtime + Attr(SlotWeapon(p, Secondary), "mod_mark_attacker_for_death", 5.f);
        }
        s.lastWeapon = w;
        s.lastAttack = next;
    }

    static void UpdateCoatings(CTFPlayer *p, Effects &s)
    {
        const float now = gpGlobals->curtime;
        if (p->GetWaterLevel() > WL_NotInWater) s.water = now + 5.f;
        if (p->GetWaterLevel() >= WL_Waist || p->m_Shared.InCond(TF_COND_INVULNERABLE))
            s.jar = s.milk = s.gas = 0;
        SetDrips(p, s, (s.jar > now ? 1 : 0) | (s.milk > now ? 2 : 0) | (s.gas > now ? 4 : 0));
        if (!s.drips) return;
        const float extra = gpGlobals->frametime * p->m_Shared.GetNumHealers();
        s.jar -= extra;
        s.milk -= 4.f * extra;
        s.gas -= 4.f * extra;
        if (now >= s.nextReveal)
        {
            if (p->m_Shared.InCond(TF_COND_STEALTHED)) p->m_Shared.OnSpyTouchedByEnemy();
            s.nextReveal = now + 0.25f;
        }
    }

    // Victims need not be equipped with a modern weapon, or even have an
    // active ItemPostFrame. Update each once per game frame, including bots.
    class CThrowableEffects : public CAutoGameSystemPerFrame
    {
    public:
        CThrowableEffects() : CAutoGameSystemPerFrame("SfmTfThrowableEffects") {}
        void LevelShutdownPostEntity() override
        {
            wounds.Purge();
            for (auto &s : players) s = Effects{};
            for (auto &reserve : reserves) reserve = GasReserve{};
        }
        void FrameUpdatePostEntityThink() override
        {
            if (gpGlobals->frametime <= 0.f) return;
            for (int i = 1; i <= gpGlobals->maxClients; ++i)
            {
                CTFPlayer *p = ToTFPlayer(UTIL_PlayerByIndex(i));
                if (!p) continue;
                Effects &s = PlayerEffects(p);
                if (!p->IsAlive())
                {
                    SetDrips(p, s, 0);
                    continue;
                }
                UpdateCoatings(p, s);
                SaveGas(p);
                if (p->IsPlayerClass(TF_CLASS_SCOUT)) UpdateCola(p, s);
                UpdateBurn(p, s);
            }
            UpdateWounds();
        }
    };
    static CThrowableEffects effects;

    static void Dodge(CTFPlayer *p, const CTakeDamageInfo &info)
    {
        PlayerEffects(p).dodged += info.GetDamage();
        CBaseEntity *from = info.GetInflictor();
        if (!from || (info.GetDamageType() & DMG_PREVENT_PHYSICS_FORCE) ||
            from->IsSolidFlagSet(FSOLID_TRIGGER) || p->GetMoveType() != MOVETYPE_WALK) return;
        Vector dir = p->WorldSpaceCenter() - from->WorldSpaceCenter() + Vector(0, 0, 10);
        VectorNormalize(dir);
        float scale = (from->IsBaseObject() && (info.GetDamageType() & DMG_BULLET)) ? 16.f : tf_damageforcescale_other.GetFloat();
        p->ApplyAbsVelocityImpulse(dir * DamageForce(p->WorldAlignSize(), info.GetDamage(), scale));
    }

    static void ChargeGas(CTFWeaponBase *can, float damage)
    {
        if (can->m_iSfmCount) return;
        const float full = Attr(can, "item_meter_damage_for_full_charge", 750.f) * Attr(can, "mult_item_meter_charge_rate", 1.f);
        if (full <= 0.f) return;
        if (can->m_flSfmReady == 0.f) Spend(can, Kind::Gas);
        can->m_flSfmReady -= Recharge(can, Kind::Gas) * (damage / full);
        if (can->m_flSfmReady <= gpGlobals->curtime) Refill(can);
    }
}

using namespace Throwables;

bool ThrowableWet(CTFPlayer *p)
{
    Effects &s = PlayerEffects(p);
    float now = gpGlobals->curtime;
    return s.jar > now || s.milk > now || s.gas > now || s.water > now || p->GetWaterLevel() > WL_NotInWater;
}

bool ThrowableHealthKit(CTFPlayer *p, bool healed)
{
    bool stopped = StopBleeding(p);
    if (healed || stopped || p->m_Shared.InCond(TF_COND_BURNING)) return stopped;
    CTFWeaponBase *w = SlotWeapon(p, Secondary);
    if (Food(Identify(w)) && p->GetHealth() >= p->GetMaxHealth() && !w->m_iSfmCount)
    {
        Refill(w);
        return true;
    }
    return false;
}

void ThrowableCleanse(CTFPlayer *p)
{
    Effects &s = PlayerEffects(p);
    s.jar = s.milk = s.gas = s.burning = 0.f;
    SetDrips(p, s, 0);
    StopBleeding(p);
}

void ThrowableDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, WeaponDamage &info)
{
    if (!victim || !victim->IsAlive() || info.GetDamage() <= 0.f) return;
    const float now = gpGlobals->curtime;
    Effects &s = PlayerEffects(victim);
    CTFWeaponBase *defense = SlotWeapon(victim, Secondary);
    const Kind kind = Identify(defense);
    if (kind == Kind::Bonk && defense->m_flSfmEnd > now &&
        !(info.GetAttacker() && info.GetAttacker()->ClassMatches("trigger_hurt")))
    {
        Dodge(victim, info);
        info.SetDamage(0.f);
        return;
    }
    if (victim->m_Shared.InCond(TF_COND_INVULNERABLE)) return;

    // Taking a hit during a free full-health lunch puts it on cooldown.
    if (Food(kind) && defense->m_iSfmMode >= Bite1 && defense->m_iSfmMode <= Finishing && defense->m_iSfmCount)
        Spend(defense, kind);

    bool enemy = attacker && attacker != victim && attacker->GetTeamNumber() != victim->GetTeamNumber();
    if (enemy && source && Attr(source, "crit_vs_wet_players") && ThrowableWet(victim))
        info.AddDamageType(DMG_CRITICAL);

    if (s.gas > now && victim->GetWaterLevel() < WL_Waist) Ignite(victim, s);
    if (s.burning > now && info.GetDamageCustom() == TF_DMG_CUSTOM_BURNING &&
        !victim->IsPlayerClass(TF_CLASS_PYRO) && source == s.burnWeapon.Get() && attacker == s.burnOwner.Get())
        info.ScaleDamage(4.f / TF_BURNING_DMG);

    if (!enemy) return;
    Kind boost = Buff(attacker);
    auto *projectile = dynamic_cast<CTFWeaponBaseGrenadeProj *>(info.GetInflictor());
    bool reflected = projectile && projectile->GetReflected() && projectile->ClassMatches("sfm_tf_thrown_projectile");
    const bool mini = reflected || s.jar > now || s.mark > now || RangerMarked(victim) ||
                      boost == Kind::Cola || boost == Kind::Steak;
    if (!(info.GetDamageType() & DMG_CRITICAL))
    {
        if (mini) info.miniCrit = true;
        else if (kind == Kind::Steak && defense->m_flSfmEnd > now)
            info.ScaleDamage(Attr(defense, "energy_buff_dmg_taken_multiplier", 1.2f));
    }
}

void ThrowableDealt(CTFPlayer *victim, CTFPlayer *attacker, float dealt)
{
    const float now = gpGlobals->curtime;
    Effects &s = PlayerEffects(victim);
    if (s.milk > now && attacker->GetHealth() < attacker->GetMaxHealth())
        attacker->TakeHealth(int(0.6f * dealt), DMG_GENERIC);
    CTFWeaponBase *can = SlotWeapon(attacker, Secondary);
    if (Identify(can) == Kind::Gas) ChargeGas(can, dealt);
}
} // namespace SfmTf
