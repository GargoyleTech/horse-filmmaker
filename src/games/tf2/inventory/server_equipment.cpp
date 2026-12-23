#include "cbase.h"
#include "tf_player.h"
#include "tf_weaponbase.h"
#include "local_session.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "server_equipment.h"
#include "paint/binding.h"
#include "igamesystem.h"
#include "entitylist.h"
#include "weapon_runtime.h"
#include "support.h"
#include "particle_parse.h"
#include "particles/particles.h"
#include "ammodef.h"
#include "weapon_sounds.h"
#include "diagnostics.h"

namespace SfmTf
{
namespace
{
    class PaintBindings : public CAutoGameSystem, public IEntityListener
    {
        void LevelInitPreEntity() override { gEntList.AddListenerEntity(this); }
        void LevelShutdownPreEntity() override
        {
            gEntList.RemoveListenerEntity(this);
            ClearEntityPaints();
        }
        void OnEntityDeleted(CBaseEntity *entity) override
        {
            if (entity->IsBaseCombatWeapon() || entity->ClassMatches("tf_ammo_pack"))
                BindPaint(entity, {}, false);
        }
    } paintBindings;

    CHandle<CTFPlayer> wearer;
    struct Wearable
    {
        CHandle<CBaseAnimating> prop;
        CHandle<CBaseAnimating> banner;
        bool deployed = false;
        int exhaust = 0;
    };
    Wearable wearables[SlotCount];

    // Use the same bone-merged props as the ordinary wearables. This puts
    // deployment, retraction and visibility in the recorded take as well.
    CBaseAnimating *attach(CTFPlayer *player, const char *path, int skin, const char *idle)
    {
        auto *prop = static_cast<CBaseAnimating *>(CreateEntityByName("prop_dynamic_ornament"));
        if (!prop) return nullptr;
        prop->SetAbsOrigin(player->GetAbsOrigin());
        prop->KeyValue("model", path);
        prop->KeyValue("solid", "0");
        if (idle) prop->KeyValue("DefaultAnim", idle);
        if (DispatchSpawn(prop) < 0 || prop->IsMarkedForDeletion()) return nullptr;
        prop->SetOwnerEntity(player);
        prop->ChangeTeam(player->GetTeamNumber());
        prop->m_nSkin = skin;
        prop->RemoveEffects(EF_NODRAW);
        prop->FollowEntity(player);
        return prop;
    }

    void animate(CBaseAnimating *prop, const char *change, const char *idle)
    {
        if (!prop || prop->LookupSequence(change) < 0) return;
        variant_t sequence;
        sequence.SetString(MAKE_STRING(idle));
        prop->AcceptInput("SetDefaultAnimation", prop, prop, sequence, 0);
        sequence.SetString(MAKE_STRING(change));
        prop->AcceptInput("SetAnimation", prop, prop, sequence, 0);
    }

    void thrusterEffects(Wearable &wear, int mode)
    {
        const int stage = mode == Support::Flying ? 2 :
            mode == Support::GroundLaunch || mode == Support::AirLaunch ? 1 : 0;
        if (stage == wear.exhaust) return;
        auto *prop = wear.prop.Get();
        if (wear.exhaust && !stage) StopParticleEffects(prop);
        wear.exhaust = stage;
        if (!stage) return;
        const char *name = stage == 1 ? "rocketpack_exhaust" : "rocketpack_exhaust_launch";
        if (!g_pParticleSystemMgr || !g_pParticleSystemMgr->FindParticleSystem(name)) return;
        for (const char *socket : {"charge_LA", "charge_RA"})
        {
            const int index = prop->LookupAttachment(socket);
            if (index > 0) DispatchParticleEffect(name, PATTACH_POINT_FOLLOW, prop, index);
        }
    }

    void visible(CBaseAnimating *prop, bool show)
    {
        if (show) prop->RemoveEffects(EF_NODRAW);
        else prop->AddEffects(EF_NODRAW);
    }
    int wearerModel = -1;
    CUtlVector<int> hiddenGroups;

    void hideBodygroups(CTFPlayer *player, const ItemView &item)
    {
        if (!player->GetModelPtr()) return;
        const int count = player->GetNumBodyGroups();
        for (int group = 0; group < count; ++group)
        {
            // Leave bodygroups already changed by the game or another wearable alone.
            if (player->GetBodygroupCount(group) < 2 || player->GetBodygroup(group) != 0 ||
                !HidesBodygroup(item.definition, player->GetBodygroupName(group))) continue;
            player->SetBodygroup(group, 1);
            hiddenGroups.AddToTail(group);
        }
    }

    bool isWearable(const ItemView &item)
    {
        return !Q_strnicmp(item.entity, "tf_wearable", 11) || !Q_stricmp(item.entity, "tf_weapon_parachute");
    }

    constexpr const char *gunslingerHands = SFM_TF2_MODEL_PREFIX "weapons/c_models/c_engineer_gunslinger.mdl";
    const char *handModels[] = {
        nullptr,
        SFM_TF2_MODEL_PREFIX "weapons/c_models/c_scout_arms.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/c_models/c_sniper_arms.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/c_models/c_soldier_arms.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/c_models/c_demo_arms.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/c_models/c_medic_arms.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/c_models/c_heavy_arms.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/c_models/c_pyro_arms.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/c_models/c_spy_arms.mdl",
        SFM_TF2_MODEL_PREFIX "weapons/c_models/c_engineer_arms.mdl"
    };

    const char *handModel(int playerClass)
    {
        return playerClass > 0 && playerClass < ARRAYSIZE(handModels) ? handModels[playerClass] : nullptr;
    }

    int modelIndex(const ItemView &item, char (&path)[MAX_PATH])
    {
        if (Q_strnicmp(item.model, "models/", 7)) return -1;
        int size = V_snprintf(path, sizeof(path), SFM_TF2_MODEL_PREFIX "%s", item.model + 7);
        if (size <= 0 || size >= MAX_PATH - 1 || !filesystem->FileExists(path, "GAME")) return -1;
        const bool allow = CBaseEntity::IsPrecacheAllowed();
        CBaseEntity::SetAllowPrecache(true);
        const int index = CBaseEntity::PrecacheModel(path);
        CBaseEntity::SetAllowPrecache(allow);
        return index;
    }

    int animationRole(const ItemView *item, int fallback)
    {
        if (!item || !item->attachToHands) return -1;
        if (!item->animation[0]) return fallback;
        if (!Q_stricmp(item->animation, "primary") || !Q_stricmp(item->animation, "primary2")) return TF_WPN_TYPE_PRIMARY;
        if (!Q_stricmp(item->animation, "secondary") || !Q_stricmp(item->animation, "secondary2")) return TF_WPN_TYPE_SECONDARY;
        if (!Q_stricmp(item->animation, "melee") || !Q_stricmp(item->animation, "melee_allclass")) return TF_WPN_TYPE_MELEE;
        if (!Q_stricmp(item->animation, "item1")) return TF_WPN_TYPE_ITEM1;
        if (!Q_stricmp(item->animation, "item2")) return TF_WPN_TYPE_ITEM2;
        if (!Q_stricmp(item->animation, "item3") || !Q_stricmp(item->animation, "item4")) return TF_WPN_TYPE_ITEM1;
        if (!Q_stricmp(item->animation, "pda")) return TF_WPN_TYPE_PDA;
        if (!Q_stricmp(item->animation, "building")) return TF_WPN_TYPE_BUILDING;
        return -1;
    }
}

void PrecacheHands(int playerClass)
{
    const char *model = handModel(playerClass);
    if (model && filesystem->FileExists(model, "GAME")) CBaseEntity::PrecacheModel(model);
    if (playerClass == TF_CLASS_ENGINEER && filesystem->FileExists(gunslingerHands, "GAME"))
        CBaseEntity::PrecacheModel(gunslingerHands);
}

bool IsLocalPlayer(CTFPlayer *player)
{
    if (!player || player->entindex() != LocalPlayerIndex() || player->IsFakeClient() || engine->IsDedicatedServer())
        return false;
    return LocalChannel(engine->GetPlayerNetInfo(player->entindex()));
}

bool IsSoloMovieMap(CTFPlayer *player)
{
    if (gEntList.FindEntityByClassname(nullptr, "func_respawnroom")) return false;
    for (int index = 1; index <= gpGlobals->maxClients; ++index)
    {
        CBasePlayer *other = UTIL_PlayerByIndex(index);
        if (other && other != player && !other->IsFakeClient()) return false;
    }
    return true;
}

namespace
{
    // Like sfm_tf_action: an opt-in override for the local movie session only. It is never
    // saved as a backpack item or reported to Steam, and also works offline (-nosteam).
    ConVar sceneWeapons("sfm_tf_scene_weapons", "",
        FCVAR_NONE, "Movie scene weapons: item definitions for the primary, secondary and melee slots "
        "(-1 keeps the loadout), e.g. \"-1 222\" gives the Scout Mad Milk. Applies at the next spawn or resupply.");

    bool sceneWeapon(CTFPlayer *player, int slot, ItemView &item)
    {
        if (slot < Primary || slot > Melee) return false;
        const char *text = sceneWeapons.GetString();
        int definition = -1;
        for (int index = 0; index <= slot && text && *text; ++index)
        {
            char *end = nullptr;
            const long value = strtol(text, &end, 10);
            if (end == text) return false;
            if (index == slot) definition = int(value);
            text = end;
        }
        return definition >= 0 &&
            SceneWeapon(uint32_t(definition), player->GetPlayerClass()->GetClassIndex(), slot, item);
    }

    // The cosmetic counterpart, with the paint a backpack item carries as 'set item tint RGB'.
    ConVar sceneWearables("sfm_tf_scene_wearables", "",
        FCVAR_NONE, "Movie scene cosmetics: item definitions for the three cosmetic slots (-1 keeps the "
        "loadout), each optionally painted as <definition>:<rgb>[:<blue rgb>] with decimal or 0x hex RGB, "
        "e.g. \"107:0xE7B53B\" gives the Scout an Australium Gold Ye Olde Baker Boy. Applies at the next "
        "spawn or resupply.");

    uint32_t paintValue(const char *&text)
    {
        if (*text != ':') return 0;
        ++text;
        const bool hex = text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
        char *end = nullptr;
        const unsigned long value = strtoul(text, &end, hex ? 16 : 10);
        text = end;
        return uint32_t(value) & 0xFFFFFF;
    }

    bool sceneWearable(CTFPlayer *player, int slot, ItemView &item)
    {
        if (slot < Cosmetic1 || slot >= SlotCount) return false;
        const char *text = sceneWearables.GetString();
        for (int index = Cosmetic1; index <= slot && text && *text; ++index)
        {
            char *end = nullptr;
            const long definition = strtol(text, &end, 10);
            if (end == text) return false;
            text = end;
            const uint32_t red = paintValue(text);
            const uint32_t blue = paintValue(text);
            if (*text && *text != ' ' && *text != '\t') return false;
            if (index == slot)
                return definition >= 0 && SceneWearable(uint32_t(definition),
                    player->GetPlayerClass()->GetClassIndex(), red, blue, item);
        }
        return false;
    }
}

bool LocalEquipment(CTFPlayer *player, int slot, ItemView &item)
{
    if (!IsLocalPlayer(player)) return false;
    if (sceneWeapon(player, slot, item) || sceneWearable(player, slot, item)) return true;
    if (State() != Status::Ready) return false;
    CSteamID identity;
    uint64_t account = 0;
    if (player->GetSteamID(&identity) && identity.BIndividualAccount())
        account = identity.ConvertToUint64();
    return Equipped(account, player->GetPlayerClass()->GetClassIndex(), slot, item);
}

void ApplyWeapon(CTFWeaponBase *weapon, int slot, const ItemView *item)
{
    if (!weapon) return;
    // Selecting stock clears the instance ID, but it still has a schema
    // definition and should use the same mechanics as its reskins.
    ItemView stock{};
    auto *owner = weapon->GetTFPlayerOwner();
    if (!item && owner && Stock(owner->GetPlayerClass()->GetClassIndex(), slot, stock))
        item = &stock;
    const int definition = item ? static_cast<int>(item->definition) : -1;
    if (weapon->m_iSfmDefinition != definition || weapon->m_iSfmSlot != slot)
    {
        // A loadout change can reuse the underlying entity. Never carry over
        // its reload, meter, capacity or a charged attack into the next item.
        weapon->AbortReload();
        weapon->m_iSfmDefinition = definition;
        weapon->m_iSfmSlot = slot;
        const auto &script = weapon->GetTFWpnData();
        if (Attr(weapon, "mod_use_metal_ammo_type"))
            weapon->m_iPrimaryAmmoType = TF_AMMO_METAL;
        else if (script.szAmmo1[0])
            weapon->m_iPrimaryAmmoType = GetAmmoDef()->Index(script.szAmmo1);
        ClearWeaponState(weapon);
        PrecacheWeaponSounds(weapon);
        weapon->GiveDefaultAmmo();
    }

    // The cabinet restores the Caber's charge as well as its intact model.
    if (IsItem(weapon, "tf_weapon_stickbomb"))
    {
        weapon->m_iSfmMode = 0;
        weapon->m_nBody = 0;
    }

    // Shields and boots occupy weapon slots but follow the player's skeleton.
    if (item && isWearable(*item)) item = nullptr;
    char path[MAX_PATH];
    const int model = item ? modelIndex(*item, path) : -1;
    // Spy's offhand watch is a complete viewmodel, not a prop on the main hand.
    const bool watch = IsItem(weapon, "tf_weapon_invis") && model > 0;
    const bool bareHands = IsItem(weapon, "tf_weapon_robot_arm") ||
        (IsItem(weapon, "tf_weapon_fists") && item && !item->model[0]);
    const int worldIndex = watch ? -1 : model;
    if (item) TraceInventory("weapon model available", model > 0 || bareHands);
    const auto &data = weapon->GetTFWpnData();
    int desiredWorld = worldIndex;
    if (desiredWorld <= 0 && *data.szWorldModel) desiredWorld = modelinfo->GetModelIndex(data.szWorldModel);
    if (desiredWorld > 0) weapon->m_iWorldModelIndex = desiredWorld;

    auto *player = owner;
    // Two copies of the same definition can reuse the very same weapon.
    // Refresh on every application, including a switch back to stock.
    const bool blue = player && player->GetTeamNumber() == TF_TEAM_BLUE;
    const bool painted = item && item != &stock && item->paint.kit >= 0 && IsLocalPlayer(player);
    BindPaint(weapon, painted ? item->paint : WeaponPaint{}, blue);
    if (!player) return;
    weapon->m_nSkin = worldIndex > 0 ? (blue ? item->blueSkin : item->redSkin) : int(blue);
    int role = worldIndex > 0 || bareHands ? animationRole(item, data.m_iWeaponType) : -1;
    if (worldIndex > 0 && player->IsPlayerClass(TF_CLASS_DEMOMAN) &&
        IsItem(weapon, "tf_weapon_katana")) role = TF_WPN_TYPE_ITEM1;
    const char *hands = handModel(player->GetPlayerClass()->GetClassIndex());
    if (player->IsPlayerClass(TF_CLASS_ENGINEER))
    {
        ItemView melee{};
        if (LocalEquipment(player, Melee, melee) && !Q_stricmp(melee.entity, "tf_weapon_robot_arm")
            && modelinfo->GetModelIndex(gunslingerHands) > 0)
            hands = gunslingerHands;
    }
    const int handIndex = role >= 0 && hands && *hands ? modelinfo->GetModelIndex(hands) : -1;
    if (handIndex <= 0) role = -1;
    if (watch)
    {
        weapon->m_iSfmHandRole = -2;
        weapon->m_iViewModelIndex = model;
        weapon->SetModel(path);
        return;
    }
    if (role == -1 && weapon->m_iSfmHandRole == -1) return;
    const int stockIndex = *data.szViewModel ? modelinfo->GetModelIndex(data.szViewModel) : -1;
    if (role >= 0)
    {
        weapon->m_iSfmHandRole = role;
        weapon->SetModel(hands);
        const Activity idle = weapon->TranslateViewmodelHandActivityInternal(ACT_VM_IDLE);
        // Spy's mounted sapper hands use the base idle. Engineer's toolbox remaps it in the schema.
        if ((idle == ACT_VM_IDLE && role != TF_WPN_TYPE_BUILDING) ||
            weapon->SelectWeightedSequence(idle) == ACTIVITY_NOT_AVAILABLE)
            role = -1;
        TraceInventory("hand animation available", role >= 0);
    }
    weapon->m_iSfmHandRole = role;
    if (role < 0 && stockIndex > 0) weapon->SetModel(data.szViewModel);
    weapon->m_iViewModelIndex = role >= 0 ? handIndex : MAX(stockIndex, 0);
    if (player->GetActiveWeapon() == weapon)
    {
        weapon->SetViewModel();
        weapon->SendWeaponAnim(ACT_VM_IDLE);
    }
}

void RemoveWearables(CTFPlayer *player)
{
    if (wearer.Get() != player) return;
    if (player && player->GetModelIndex() == wearerModel && player->GetModelPtr())
    {
        FOR_EACH_VEC(hiddenGroups, index)
        {
            int group = hiddenGroups[index];
            if (group < player->GetNumBodyGroups() && player->GetBodygroup(group) == 1)
                player->SetBodygroup(group, 0);
        }
    }
    hiddenGroups.RemoveAll();
    wearerModel = -1;
    for (int slot = 0; slot < SlotCount; ++slot)
    {
        auto &handle = wearables[slot];
        SetWearableTint(slot, 0, 0, 0);
        if (handle.prop.Get()) UTIL_Remove(handle.prop.Get());
        if (handle.banner.Get()) UTIL_Remove(handle.banner.Get());
        handle = Wearable{};
    }
    wearer = nullptr;
}

void UpdateSupportWearable(CTFPlayer *player, CTFWeaponBase *weapon)
{
    const int slot = weapon->m_iSfmSlot;
    if (wearer.Get() != player || slot < Primary || slot > Secondary) return;
    auto &wear = wearables[slot];
    auto *prop = wear.prop.Get();
    if (!prop) return;
    if (IsItem(weapon, "tf_wearable_razorback"))
    {
        visible(prop, weapon->m_flSfmReady <= gpGlobals->curtime);
    }
    else if (IsItem(weapon, "tf_weapon_parachute"))
    {
        const bool open = weapon->m_iSfmMode == Support::Open;
        if (open == wear.deployed) return;
        wear.deployed = open;
        for (auto *part : {prop, wear.banner.Get()})
            animate(part, open ? "deploy" : "retract", open ? "deploy_idle" : "retract_idle");
    }
    else if (IsItem(weapon, "tf_weapon_rocketpack"))
    {
        thrusterEffects(wear, weapon->m_iSfmMode);
        visible(prop, !player->IsTaunting() || player->GetActiveWeapon() != weapon);
        const bool enabled = player->GetActiveWeapon() == weapon || weapon->m_iSfmMode == Support::Flying;
        if (enabled == wear.deployed) return;
        wear.deployed = enabled;
        // The deployed sequence has this spelling in the mounted rocketpack.
        animate(prop, enabled ? "deploy" : "undeploy", enabled ? "delpoyed_idle" : "ref");
    }
    else if (wear.banner.Get())
    {
        const bool raised = weapon->m_iSfmMode == Support::Draining;
        if (wear.deployed == raised) return;
        wear.deployed = raised;
        auto *flag = wear.banner.Get();
        visible(flag, raised);
        const char *name = player->GetTeamNumber() == TF_TEAM_BLUE ? "soldierbuff_blue_soldier" : "soldierbuff_red_soldier";
        if (!raised) StopParticleEffects(flag);
        else if (g_pParticleSystemMgr && g_pParticleSystemMgr->FindParticleSystem(name))
            DispatchParticleEffect(name, PATTACH_ABSORIGIN_FOLLOW, flag);
    }
}

void ApplyWearables(CTFPlayer *player)
{
    if (!IsLocalPlayer(player)) return;
    RemoveWearables(wearer.Get());
    // No backpack gate: LocalEquipment has it, and scene items (sfm_tf_scene_weapons and
    // sfm_tf_scene_wearables) are worn offline as well.
    wearer = player;
    wearerModel = player->GetModelIndex();
    unsigned worn = 0;
    for (int slot = Primary; slot < SlotCount; ++slot)
    {
        ItemView item{};
        char path[MAX_PATH];
        if (!LocalEquipment(player, slot, item)) continue;
        if (slot < Cosmetic1)
        {
            // A bugle or Medi Gun has a second model attached to the torso.
            // The parachute supplies only this model. Sniper backpacks can
            // specify it twice and should still attach just once.
            const char *pack = WeaponStringAttribute(item.definition, "extra_wearable");
            if (*pack) V_strncpy(item.model, pack, sizeof(item.model));
            else if (!isWearable(item))
            {
                hideBodygroups(player, item);
                continue;
            }
        }
        if (modelIndex(item, path) <= 0) continue;
        auto &wear = wearables[slot];
        auto *weapon = slot < Cosmetic1 ? SlotWeapon(player, slot) : nullptr;
        const bool chute = IsItem(weapon, "tf_weapon_parachute");
        const bool thruster = IsItem(weapon, "tf_weapon_rocketpack");
        const bool blue = player->GetTeamNumber() == TF_TEAM_BLUE;
        auto *prop = attach(player, path, blue ? item.blueSkin : item.redSkin,
                            chute ? "retract_idle" : thruster ? "ref" : nullptr);
        if (!prop) continue;
        wear.prop = prop;
        SetWearableTint(slot, prop->entindex(), prop->GetModelIndex(), blue ? item.bluePaint : item.redPaint);
        hideBodygroups(player, item);

        const char *flag = nullptr;
        switch (Support::BannerType(weapon))
        {
        case Support::Offense: flag = "models/weapons/c_models/c_buffbanner/c_buffbanner.mdl"; break;
        case Support::Defense: flag = "models/workshop/weapons/c_models/c_battalion_buffbanner/c_battalion_buffbanner.mdl"; break;
        case Support::Concheror: flag = "models/workshop_partner/weapons/c_models/c_shogun_warbanner/c_shogun_warbanner.mdl"; break;
        default: if (chute) flag = "models/workshop/weapons/c_models/c_paratooper_pack/c_paratrooper_parachute.mdl"; break;
        }
        if (flag)
        {
            V_strncpy(item.model, flag, sizeof(item.model));
            if (modelIndex(item, path) > 0)
            {
                wear.banner = attach(player, path, 0, chute ? "retract_idle" : "idle");
                if (!chute && wear.banner.Get()) visible(wear.banner.Get(), false);
            }
        }
        ++worn;
    }
    TraceInventory("wearables attached", worn);
    TraceInventory("bodygroups hidden", hiddenGroups.Count());
}
}
