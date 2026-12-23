#include "cbase.h"
#include "weapon_input.h"
#include "weapon_runtime.h"

namespace
{
    enum InspectStage { Lowered, Start, Holding, Finish };

    int inspectActivity(CTFWeaponBase *weapon, InspectStage stage)
    {
        const char *slot = nullptr;
        switch (weapon->m_iSfmSlot)
        {
        case SfmTf::Primary: slot = "PRIMARY"; break;
        case SfmTf::Secondary: slot = "SECONDARY"; break;
        case SfmTf::Melee: slot = "MELEE"; break;
        case SfmTf::Building: slot = "BUILDING"; break;
        default: return ACT_INVALID;
        }

        const char *suffix = stage == Start ? "START" : stage == Holding ? "IDLE" : "END";
        char name[96];
        V_snprintf(name, sizeof(name), "ACT_%s_VM_INSPECT_%s", slot, suffix);
        // The Gunslinger and other overrides have their own set of inspect poses.
        const char *replacement = SfmTf::WeaponStringAttribute(weapon->m_iSfmDefinition, name);
        if (*replacement)
        {
            const int activity = weapon->LookupActivity(replacement);
            if (activity > 0) return activity;
        }
        return weapon->LookupActivity(name);
    }
}

void CTFWeaponBase::HandleSfmInspect(CTFPlayer *owner)
{
    const bool pressed = (owner->m_afButtonPressed & SfmTf::InspectButton) != 0;
    const bool held = (owner->m_nButtons & SfmTf::InspectButton) != 0;
    if (!pressed && !m_iSfmInspectStage) return;

    if (m_iSfmDefinition < 0 || m_iSfmHandRole < 0 || m_bLowered || m_bInReload ||
        m_iReloadMode != TF_RELOAD_START || (owner->m_nButtons & (IN_ATTACK | IN_ATTACK2 | IN_RELOAD)) ||
        owner->m_Shared.InCond(TF_COND_ZOOMED) || owner->m_Shared.InCond(TF_COND_AIMING) ||
        owner->m_Shared.InCond(TF_COND_TAUNTING))
    {
        if (m_iSfmInspectStage)
        {
            m_iSfmInspectStage = Lowered;
            SetWeaponIdleTime(gpGlobals->curtime);
        }
        return;
    }

    InspectStage next = Lowered;
    if (pressed && SfmTf::Ready(owner, this)) next = Start;
    else if (m_iSfmInspectStage == Holding && !held) next = Finish;
    else if (!HasWeaponIdleTimeElapsed()) return;
    else if (m_iSfmInspectStage == Start || m_iSfmInspectStage == Holding)
        next = held ? Holding : Finish;
    else if (!m_iSfmInspectStage) return;

    if (next != Lowered)
    {
        const int activity = inspectActivity(this, next);
        // SetIdealActivity selects a sequence and sets the idle time to its duration.
        if (activity > 0 && BaseClass::SendWeaponAnim(activity))
        {
            m_iSfmInspectStage = next;
            return;
        }
    }
    if (m_iSfmInspectStage)
    {
        m_iSfmInspectStage = Lowered;
        SendWeaponAnim(ACT_VM_IDLE);
    }
}
