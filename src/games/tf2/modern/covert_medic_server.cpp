#include "cbase.h"
#include "weapon_runtime.h"
#include "covert.h"

#ifdef GAME_DLL
extern ConVar tf_max_health_boost;

namespace SfmTf
{
namespace
{
    // Detached bubbles belong to the recipient. Keep them separate from the
    // two legacy condition bits used by the stock Medi Gun and Kritzkrieg.
    struct Bubble
    {
        float expires;
        float resistance;
    };

    struct Protection
    {
        CHandle<CTFPlayer> player;
        float spawn;
        Bubble bubbles[ResistCount];
    };

    Protection &ProtectionFor(CTFPlayer *player)
    {
        static Protection effects[MAX_PLAYERS + 1] = {};
        Protection &entry = effects[player->entindex()];
        if (entry.player.Get() != player || entry.spawn != player->GetSpawnTime())
        {
            entry = Protection{};
            entry.player = player;
            entry.spawn = player->GetSpawnTime();
        }
        return entry;
    }

    CWeaponMedigun *Beam(CTFPlayer *medic, CTFPlayer *target)
    {
        if (!medic || !medic->IsAlive() || !medic->IsPlayerClass(TF_CLASS_MEDIC))
            return nullptr;
        auto *gun = dynamic_cast<CWeaponMedigun *>(medic->GetActiveTFWeapon());
        return gun && gun->GetHealTarget() == target ? gun : nullptr;
    }

    bool MegaHealing(CWeaponMedigun *gun)
    {
        return gun && gun->IsReleasingCharge() && ChargeKind(gun) == QuickFixCharge;
    }

    float BeamResistance(CWeaponMedigun *gun, int type)
    {
        static const char *const names[] = {
            "medigun_bullet_resist_passive", "medigun_blast_resist_passive", "medigun_fire_resist_passive"
        };
        if (!gun || !gun->GetHealTarget() || gun->m_iSfmMode != type || ChargeKind(gun) != VaccinatorCharge)
            return 0;
        return Attr(gun, names[type], 0.1f);
    }

    float PatientMultiplier(CTFPlayer *patient, const char *name)
    {
        float result = 1.0f;
        for (int i = 0; i < patient->WeaponCount(); ++i)
        {
            auto *weapon = dynamic_cast<CTFWeaponBase *>(patient->GetWeapon(i));
            if (weapon && weapon->m_iSfmDefinition >= 0 &&
                (weapon == patient->GetActiveWeapon() || !Attr(weapon, "provide_on_active")))
                result *= Attr(weapon, name, 1.0f);
        }
        return result;
    }

    float HealCap(CWeaponMedigun *gun, CTFPlayer *patient)
    {
        float bonus = tf_max_health_boost.GetFloat() - 1.0f;
        bonus *= Attr(gun, "mult_medigun_overheal_amount", 1.0f);
        bonus *= PatientMultiplier(patient, "mult_patient_overheal_penalty");
        bonus *= Attr(patient->GetActiveTFWeapon(), "mult_patient_overheal_penalty_active", 1.0f);
        return 1.0f + MAX(0.0f, bonus);
    }
}

void UpdateHealing(CWeaponMedigun *gun, CTFPlayer *medic, CTFPlayer *patient, bool attached)
{
    float rate = gun->GetHealRate() * PatientMultiplier(patient, "mult_health_fromhealers");
    CTFWeaponBase *held = patient->GetActiveTFWeapon();
    rate *= Attr(held, "mult_health_fromhealers_penalty_active", 1.0f);
    rate *= Attr(held, "mult_healing_from_medics", 1.0f);
    if (patient->GetHealth() > patient->GetMaxHealth())
        rate *= Attr(gun, "overheal_fill_rate", 1.0f);
    if (MegaHealing(gun))
        rate *= 3.0f;

    float cap = HealCap(gun, patient);
    if (cap > 1.0f && ChargeKind(gun) == QuickFixCharge && patient->GetHealth() >= patient->GetMaxHealth() * cap)
    {
        // Keep an existing overheal alive without building more above the Quick-Fix cap.
        rate = 0;
        cap = tf_max_health_boost.GetFloat();
    }

    // Heal() snapshots these values on attach. Refresh only at a rate/cap
    // transition, otherwise StopHealing would reset fractional healing every frame.
    if (!attached && gun->m_flSfmMeter == rate && gun->m_flSfmStart == cap)
        return;
    if (patient->m_Shared.FindHealerIndex(medic) >= 0)
        patient->m_Shared.StopHealing(medic);
    patient->m_Shared.Heal(medic, rate, cap, Attr(gun, "mult_medigun_overheal_decay", 1.0f));
    gun->m_flSfmMeter = rate;
    gun->m_flSfmStart = cap;
}

void UpdateQuickFixOwner(CWeaponMedigun *gun, CTFPlayer *medic, bool releasing)
{
    if (!medic || ChargeKind(gun) != QuickFixCharge)
        return;
    const bool healing = medic->m_Shared.FindHealerIndex(medic) >= 0;
    if (releasing && !healing && medic->IsAlive())
        medic->m_Shared.Heal(medic, gun->GetHealRate() * 3.0f, HealCap(gun, medic), 1.0f);
    else if (!releasing && healing)
        medic->m_Shared.StopHealing(medic);
}

bool DeployResistance(CWeaponMedigun *gun, CTFPlayer *medic, CTFPlayer *patient)
{
    static const char *const names[] = {
        "medigun_bullet_resist_deployed", "medigun_blast_resist_deployed", "medigun_fire_resist_deployed"
    };
    const int type = clamp(gun->m_iSfmMode.Get(), 0, ResistCount - 1);
    Bubble &owner = ProtectionFor(medic).bubbles[type];
    Bubble *target = patient && patient->IsAlive() ? &ProtectionFor(patient).bubbles[type] : nullptr;
    if (owner.expires > gpGlobals->curtime && (!target || target->expires > gpGlobals->curtime))
        return false;

    owner.expires = gpGlobals->curtime + 3.0f + Attr(gun, "add_uber_time");
    owner.resistance = Attr(gun, names[type], 0.75f);
    if (target)
        *target = owner;
    gun->m_flSfmEnd = owner.expires;
    return true;
}

bool CovertMegaHeal(CTFPlayer *player)
{
    if (MegaHealing(dynamic_cast<CWeaponMedigun *>(player->GetActiveTFWeapon())))
        return true;
    for (int i = 0; i < player->m_Shared.GetNumHealers(); ++i)
    {
        if (MegaHealing(Beam(ToTFPlayer(player->m_Shared.GetHealerByIndex(i)), player)))
            return true;
    }
    return false;
}

void CovertMedicTick(CTFPlayer *medic, CWeaponMedigun *gun)
{
    const int kind = ChargeKind(gun);
    if (kind == QuickFixCharge && gun->m_iSfmCount > 0)
    {
        CTFPlayer *patient = ToTFPlayer(gun->GetHealTarget());
        if (patient && patient->entindex() == gun->m_iSfmCount && patient->IsAlive())
        {
            Vector velocity = patient->GetAbsVelocity();
            const float speed = velocity.NormalizeInPlace();
            medic->SetGroundEntity(nullptr);
            medic->ApplyAbsVelocityImpulse(velocity * MIN(speed, 900.0f));
        }
        gun->m_iSfmCount = 0;
    }
    else if (kind == CriticalCharge && Attr(gun, "special_taunt"))
    {
        // The old taunt dispatcher has no Medic inhale. Follow its taunting
        // condition so a weapon switch or interrupted taunt cancels the heal.
        if (medic->GetActiveWeapon() != gun || !medic->m_Shared.InCond(TF_COND_TAUNTING))
        {
            gun->m_flSfmNext = 0;
            return;
        }
        if (gun->m_flSfmNext == 0)
        {
            gun->m_flSfmNext = gpGlobals->curtime + 0.8f;
            gun->m_flSfmEnd = gpGlobals->curtime + 1.8f;
        }
        if (gpGlobals->curtime >= gun->m_flSfmNext && gpGlobals->curtime < gun->m_flSfmEnd)
        {
            medic->TakeHealth(1, DMG_GENERIC);
            gun->m_flSfmNext += 0.1f;
        }
    }
}

void CovertMedicDamage(CTFPlayer *victim, CTFPlayer *attacker, CTFWeaponBase *source, CTakeDamageInfo &info)
{
    const int bits = info.GetDamageType();
    const bool selfBlast = attacker == victim && (bits & DMG_BLAST);
    if (selfBlast && !(victim->GetFlags() & (FL_ONGROUND | FL_INWATER)) &&
        (victim->IsPlayerClass(TF_CLASS_SOLDIER) || victim->IsPlayerClass(TF_CLASS_DEMOMAN) ||
         victim->IsPlayerClass(TF_CLASS_PYRO)))
    {
        // BeforeDamage runs before the patient receives the impulse. Sample
        // their resulting velocity on the next command for each attached Medic.
        for (int i = 0; i < victim->m_Shared.GetNumHealers(); ++i)
        {
            CWeaponMedigun *gun = Beam(ToTFPlayer(victim->m_Shared.GetHealerByIndex(i)), victim);
            if (gun && ChargeKind(gun) == QuickFixCharge)
                gun->m_iSfmCount = victim->entindex();
        }
    }

    if (attacker != victim && CovertMegaHeal(victim))
        info.AddDamageType(DMG_PREVENT_PHYSICS_FORCE);

    // Legacy Smack sets DMG_BULLET on melee attacks too.
    if (selfBlast || (bits & (DMG_CLUB | DMG_SLASH)) || Attr(source, "mod_pierce_resists_absorbs"))
        return;
    const int type = (bits & (DMG_BURN | DMG_IGNITE)) ? FireResist :
                     (bits & DMG_BLAST) ? BlastResist :
                     (bits & (DMG_BULLET | DMG_BUCKSHOT)) ? BulletResist : -1;
    if (type < 0)
        return;

    const Bubble &bubble = ProtectionFor(victim).bubbles[type];
    const bool deployed = bubble.expires > gpGlobals->curtime;
    float resistance = deployed ? bubble.resistance : 0.0f;
    if (!deployed)
    {
        resistance = BeamResistance(dynamic_cast<CWeaponMedigun *>(victim->GetActiveTFWeapon()), type);
        for (int i = 0; i < victim->m_Shared.GetNumHealers(); ++i)
        {
            CWeaponMedigun *gun = Beam(ToTFPlayer(victim->m_Shared.GetHealerByIndex(i)), victim);
            const float passive = BeamResistance(gun, type);
            resistance = MAX(resistance, passive);
        }
    }
    if (resistance <= 0)
        return;
    if (deployed)
        info.SetDamageType(info.GetDamageType() & ~DMG_CRITICAL);
    else if (bits & DMG_CRITICAL)
        resistance /= TF_DAMAGE_CRIT_MULTIPLIER; // Passive resistance only reduces the base portion.
    info.ScaleDamage(clamp(1.0f - resistance, 0.0f, 1.0f));
}
}
#endif
