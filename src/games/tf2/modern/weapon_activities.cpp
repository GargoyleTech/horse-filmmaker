#include "cbase.h"
#include "weapon_runtime.h"
#include "activitylist.h"
#include "animation.h"
#include "datacache/imdlcache.h"

extern ConVar mp_forceactivityset;

namespace
{
    // The hand role uses SFM's smaller set of tables. Recover the third-person
    // role from the equipped definition, including when hand setup failed.
    const char *roleActivity(Activity base, const char *slot, char (&name)[96])
    {
        if (!*slot) return nullptr;
        const bool deployed = base == ACT_MP_DEPLOYED || base == ACT_MP_DEPLOYED_IDLE ||
                              base == ACT_MP_CROUCH_DEPLOYED || base == ACT_MP_CROUCH_DEPLOYED_IDLE;
        const bool reload = base >= ACT_MP_RELOAD_STAND && base <= ACT_MP_RELOAD_AIRWALK_END;
        const char *role;
        bool alt = false;
        if (!Q_stricmp(slot, "primary2"))
        {
            // Primary2 keeps primary locomotion, airborne fire and the last two swim reload phases.
            if (base == ACT_MP_CROUCH_DEPLOYED) return "ACT_MP_CROUCHWALK_DEPLOYED";
            alt = base == ACT_MP_ATTACK_STAND_PRIMARYFIRE || base == ACT_MP_ATTACK_CROUCH_PRIMARYFIRE ||
                  base == ACT_MP_ATTACK_SWIM_PRIMARYFIRE ||
                  (reload && base != ACT_MP_RELOAD_SWIM_LOOP && base != ACT_MP_RELOAD_SWIM_END);
            if (!alt) return nullptr;
            role = "PRIMARY";
        }
        else if (!Q_stricmp(slot, "secondary2"))
        {
            if (deployed || base == ACT_MP_ATTACK_STAND_SECONDARYFIRE ||
                base == ACT_MP_ATTACK_CROUCH_SECONDARYFIRE || base == ACT_MP_ATTACK_SWIM_SECONDARYFIRE ||
                base == ACT_MP_ATTACK_AIRWALK_SECONDARYFIRE) return nullptr;
            role = "SECONDARY2";
        }
        else if (reload) return nullptr;
        else if (!Q_stricmp(slot, "item3")) role = "ITEM3";
        else if (!Q_stricmp(slot, "item4")) role = "ITEM4";
        // SFM's Item1/2 tables omit the deployed poses used when drawing the Huntsman.
        else if (deployed && !Q_stricmp(slot, "item1")) role = "ITEM1";
        else if (deployed && !Q_stricmp(slot, "item2")) role = "ITEM2";
        else
        {
            if (deployed || base == ACT_MP_ATTACK_STAND_SECONDARYFIRE ||
                base == ACT_MP_ATTACK_CROUCH_SECONDARYFIRE) return nullptr;
            const bool passtime = !Q_stricmp(slot, "passtime_ball");
            if (!passtime && Q_stricmp(slot, "melee_allclass")) return nullptr;
            // PASS Time shares all but three poses with all-class melee.
            role = passtime && (base == ACT_MP_STAND_IDLE || base == ACT_MP_RUN || base == ACT_MP_CROUCHWALK)
                ? "PASSTIME" : "MELEE_ALLCLASS";
        }

        const char *stem;
        const char *phase = "";
        switch (base)
        {
        case ACT_MP_STAND_IDLE: stem = "STAND"; break;
        case ACT_MP_CROUCH_IDLE: stem = "CROUCH"; break;
        case ACT_MP_RUN: stem = "RUN"; break;
        case ACT_MP_WALK: stem = "WALK"; break;
        case ACT_MP_AIRWALK: stem = "AIRWALK"; break;
        case ACT_MP_CROUCHWALK: stem = "CROUCHWALK"; break;
        case ACT_MP_JUMP: stem = "JUMP"; break;
        case ACT_MP_JUMP_START: stem = "JUMP_START"; break;
        case ACT_MP_JUMP_FLOAT: stem = "JUMP_FLOAT"; break;
        case ACT_MP_JUMP_LAND: stem = "JUMP_LAND"; break;
        case ACT_MP_SWIM: stem = "SWIM"; break;
        case ACT_MP_DEPLOYED: stem = "DEPLOYED"; break;
        case ACT_MP_DEPLOYED_IDLE: stem = "DEPLOYED_IDLE"; break;
        case ACT_MP_CROUCH_DEPLOYED: stem = "CROUCHWALK_DEPLOYED"; break;
        case ACT_MP_CROUCH_DEPLOYED_IDLE: stem = "CROUCH_DEPLOYED_IDLE"; break;
        case ACT_MP_ATTACK_STAND_PRIMARYFIRE: stem = "ATTACK_STAND"; break;
        case ACT_MP_ATTACK_CROUCH_PRIMARYFIRE: stem = "ATTACK_CROUCH"; break;
        case ACT_MP_ATTACK_STAND_SECONDARYFIRE: stem = "ATTACK_STAND"; phase = "_SECONDARY"; break;
        case ACT_MP_ATTACK_CROUCH_SECONDARYFIRE: stem = "ATTACK_CROUCH"; phase = "_SECONDARY"; break;
        case ACT_MP_ATTACK_SWIM_PRIMARYFIRE:
        case ACT_MP_ATTACK_SWIM_SECONDARYFIRE: stem = "ATTACK_SWIM"; break;
        case ACT_MP_ATTACK_AIRWALK_PRIMARYFIRE:
        case ACT_MP_ATTACK_AIRWALK_SECONDARYFIRE: stem = "ATTACK_AIRWALK"; break;
        case ACT_MP_RELOAD_STAND: stem = "RELOAD_STAND"; break;
        case ACT_MP_RELOAD_STAND_LOOP: stem = "RELOAD_STAND"; phase = "_LOOP"; break;
        case ACT_MP_RELOAD_STAND_END: stem = "RELOAD_STAND"; phase = "_END"; break;
        case ACT_MP_RELOAD_CROUCH: stem = "RELOAD_CROUCH"; break;
        case ACT_MP_RELOAD_CROUCH_LOOP: stem = "RELOAD_CROUCH"; phase = "_LOOP"; break;
        case ACT_MP_RELOAD_CROUCH_END: stem = "RELOAD_CROUCH"; phase = "_END"; break;
        case ACT_MP_RELOAD_SWIM: stem = "RELOAD_SWIM"; break;
        case ACT_MP_RELOAD_SWIM_LOOP: stem = "RELOAD_SWIM"; phase = "_LOOP"; break;
        case ACT_MP_RELOAD_SWIM_END: stem = "RELOAD_SWIM"; phase = "_END"; break;
        case ACT_MP_RELOAD_AIRWALK: stem = "RELOAD_AIRWALK"; break;
        case ACT_MP_RELOAD_AIRWALK_LOOP: stem = "RELOAD_AIRWALK"; phase = "_LOOP"; break;
        case ACT_MP_RELOAD_AIRWALK_END: stem = "RELOAD_AIRWALK"; phase = "_END"; break;
        default: return nullptr;
        }

        V_snprintf(name, sizeof(name), "ACT_MP_%s_%s%s%s", stem, role, phase, alt ? "_ALT" : "");
        return name;
    }

    Activity modelActivity(CStudioHdr *studio, const char *name)
    {
        if (!name || Q_strncmp(name, "ACT_MP_", 7)) return ACT_INVALID;
        // The listen server can index private activities on the shared model
        // without adding them to the client's own activity list.
        int id = ActivityList_IndexForName(name);
        if (id < 0) id = ::LookupActivity(studio, name);
        return id > 0 && studio->HaveSequenceForActivity(id) ? static_cast<Activity>(id) : ACT_INVALID;
    }
}

Activity CTFWeaponBase::ActivityOverride(Activity baseAct, bool *pRequired)
{
    const Activity legacy = BaseClass::ActivityOverride(baseAct, pRequired);
    if (baseAct < ACT_MP_STAND_IDLE || baseAct > ACT_MP_RELOAD_AIRWALK_END ||
        m_iSfmDefinition < 0 || m_iSfmHandRole == -2 || mp_forceactivityset.GetInt() >= 0)
        return legacy;

    CTFPlayer *player = GetTFPlayerOwner();
    if (!player) return legacy;
#ifdef CLIENT_DLL
    HACK_GETLOCALPLAYER_GUARD("CTFWeaponBase::ActivityOverride");
    if (player->m_Shared.InCond(TF_COND_DISGUISED) && player->IsEnemyPlayer()) return legacy;
#endif

    const int definition = m_iSfmDefinition;
    char name[96];
    const char *role = roleActivity(baseAct, SfmTf::WeaponStringAttribute(definition, "anim_slot"), name);
    const char *replacement = "";
    if (baseAct >= ACT_MP_ATTACK_STAND_PRIMARYFIRE)
    {
        // TF applies item replacements after role translation (e.g. Hot Hand
        // MELEE_ALLCLASS attacks become ITEM3). Some items key the generic event.
        const char *translated = role ? role : ActivityList_NameForIndex(legacy);
        if (translated) replacement = SfmTf::WeaponStringAttribute(definition, translated);
        if (!*replacement && (role || legacy != baseAct))
        {
            const char *event = ActivityList_NameForIndex(baseAct);
            if (event) replacement = SfmTf::WeaponStringAttribute(definition, event);
        }
    }
    if (!role && !*replacement) return legacy;

    MDLCACHE_CRITICAL_SECTION();
    CStudioHdr *studio = player->GetModelPtr();
    if (!studio || !studio->SequencesAvailable()) return legacy;
    VerifySequenceIndex(studio);
    Activity result = modelActivity(studio, replacement);
    if (result == ACT_INVALID) result = modelActivity(studio, role);
    if (result == ACT_INVALID) return legacy;
    if (pRequired) *pRequired = false;
    return result;
}
