#pragma once

#include "filesystem/sfm_tf2_model.h"
#include "inventory.h"
#include "activitylist.h"

namespace SfmTf
{
    inline const char *WeaponModel(int index)
    {
        if (index <= 0) return nullptr;
        const model_t *world = modelinfo->GetModel(index);
        const char *name = world ? modelinfo->GetModelName(world) : nullptr;
        if (!name || Q_strnicmp(name, SFM_TF2_MODEL_PREFIX, sizeof(SFM_TF2_MODEL_PREFIX) - 1)) return nullptr;
        return name;
    }

    inline Activity HandActivity(CTFWeaponBase *weapon, Activity base)
    {
        if (base < 0 || weapon->m_iSfmDefinition < 0) return ACT_INVALID;
        const char *requested = ActivityList_NameForIndex(base);
        if (!requested) return ACT_INVALID;
        // Resolve from the live entity, even if another loadout is pending.
        const int def = weapon->m_iSfmDefinition;
        const char *name = WeaponStringAttribute(def, requested);
        char replacement[96]{};
        if (!*name)
        {
            // Mounted hand models include activity groups added after SFM's
            // fixed role tables. Missing activities fall back to those tables.
            const char *slot = WeaponStringAttribute(def, "anim_slot");
            auto *player = weapon->GetTFPlayerOwner();
            if (weapon->m_iSfmSlot == Melee && player && player->IsPlayerClass(TF_CLASS_DEMOMAN) &&
                Q_stricmp(slot, "melee_allclass") && !Q_strncmp(requested, "ACT_VM_", 7) &&
                WeaponAttribute(def, "is_a_sword", 0) > 0)
            {
                // Demoman holds swords differently from Soldier, including the shared katana.
                if (base == ACT_VM_SECONDARYATTACK) requested = "ACT_VM_PRIMARYATTACK";
                V_snprintf(replacement, sizeof(replacement), "%s_SPECIAL", requested);
                name = replacement;
            }
            else if (!Q_stricmp(slot, "primary2"))
            {
                if (base == ACT_VM_RELOAD) name = "ACT_PRIMARY_VM_RELOAD_3";
                else if (base == ACT_RELOAD_START) name = "ACT_PRIMARY_RELOAD_START_3";
                else if (base == ACT_RELOAD_FINISH) name = "ACT_PRIMARY_RELOAD_FINISH_3";
                else return ACT_INVALID;
            }
            else
            {
                if (Q_strncmp(requested, "ACT_VM_", 7) && base != ACT_RELOAD_START && base != ACT_RELOAD_FINISH)
                    return ACT_INVALID;
                const char *group = nullptr;
                if (!Q_stricmp(slot, "melee_allclass")) group = "MELEE_ALLCLASS";
                else if (!Q_stricmp(slot, "secondary2")) group = "SECONDARY2";
                else if (!Q_stricmp(slot, "item3")) group = "ITEM3";
                else if (!Q_stricmp(slot, "item4")) group = "ITEM4";
                else if (base == ACT_VM_HITCENTER || base == ACT_VM_SWINGHARD)
                {
                    // Melee swings: SFM's role tables stop at draw/idle/attack and its activity
                    // list has no per-role swing names, so only the hand model knows them.
                    if (weapon->m_iSfmHandRole == TF_WPN_TYPE_MELEE) group = "MELEE";
                    else if (weapon->m_iSfmHandRole == TF_WPN_TYPE_ITEM1) group = "ITEM1";
                    else if (weapon->m_iSfmHandRole == TF_WPN_TYPE_ITEM2) group = "ITEM2";
                    else return ACT_INVALID;
                }
                else return ACT_INVALID;
                V_snprintf(replacement, sizeof(replacement), "ACT_%s_%s", group, requested + 4);
                name = replacement;
            }
        }
        const int activity = weapon->LookupActivity(name);
        return activity > 0 ? static_cast<Activity>(activity) : ACT_INVALID;
    }
}
