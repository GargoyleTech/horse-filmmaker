#include "catalog.h"
#include "diagnostics.h"
#include "transport.h"
#include <chrono>
#include <atomic>
#include <mutex>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace SfmTf
{
namespace
{
    using Clock = std::chrono::steady_clock;
    std::recursive_mutex inventoryMutex;
    using Guard = std::lock_guard<std::recursive_mutex>;
    std::atomic<int> localPlayer{0};
    Catalog catalog;
    Loadout local;
    struct WearableTintInfo { int entity, model; uint32_t color; };
    std::array<WearableTintInfo, SlotCount> tints{};
    std::filesystem::path config;
    Status status = Status::Closed;
    uint64_t owner = 0;
    uint32_t application = 0;
    unsigned revision = 0;
    Clock::time_point nextAttempt{};
    Clock::time_point nextCheck{};

    // Game Mode can ask for stock metadata before Open, including with -nosteam.
    // Load once under inventoryMutex. Backpack updates and Shutdown replace only
    // the loadout, so callers can safely retain entity and attribute strings.
    bool ensureCatalog(bool retry = false)
    {
        if (!catalog.definitions.empty()) return true;
        static bool attempted = false;
        if (attempted && !retry) return false;
        // Queries before the TF mount is established must not cache a miss.
        const DWORD capacity = GetEnvironmentVariableW(L"SFM_TF2_CONTENT", nullptr, 0);
        if (!capacity) return false;
        std::wstring content(capacity, L'\0');
        const DWORD size = GetEnvironmentVariableW(L"SFM_TF2_CONTENT", content.data(), capacity);
        if (!size || size >= content.size()) return false;
        content.resize(size);
        attempted = true;
        return catalog.load(std::filesystem::path(content) / "scripts/items/items_game.txt", nullptr);
    }

    void change(Status next)
    {
        if (status == next) return;
        status = next;
        TraceInventory("state", static_cast<unsigned>(next));
        ++revision;
    }

#ifdef SFM_TF_SDK
    Status received(const char *body, int length, uint64_t account)
    {
        Guard lock(inventoryMutex);
        if (!owner || account != owner) return Status::Denied;
        Snapshot snapshot;
        Status result = ParseResponse(body, length, account, snapshot);
        if (result != Status::Ready) return result;
        if (!local.install(catalog, std::move(snapshot), config)) return Status::Failed;
        TraceInventory("items", static_cast<unsigned>(local.snapshot.items.size()));
        unsigned painted = 0;
        for (const auto &item : local.snapshot.items)
            if (item.redPaint) ++painted;
        TraceInventory("painted items", painted);
        unsigned equipped = 0;
        for (const auto &slots : local.equipped)
            for (const auto item : slots)
                if (item) ++equipped;
        TraceInventory("equipped", equipped);
        return Status::Ready;
    }
#endif
}

void Open(const char *gameDirectory, bool offline, uint32_t appId, const char *language)
{
    Guard lock(inventoryMutex);
    if (status == Status::Requesting) return;
    TraceInventory("application", appId);
    if (!ensureCatalog(true)) return change(Status::NoContent);
    catalog.localize(language);
    if (offline || !appId)
    {
        if (owner) Shutdown();
        return change(Status::Offline);
    }
#ifdef SFM_TF_SDK
    const uint64_t account = CurrentOwner(appId);
    if (owner && (owner != account || application != appId)) Shutdown();
    if (!account) return change(Status::Offline);
    if (Clock::now() < nextAttempt) return;
    if (!gameDirectory || !*gameDirectory) return change(Status::Failed);
    config = std::filesystem::path(gameDirectory) / "cfg/sfm_tf" / (std::to_string(account) + ".txt");
    application = appId;
    owner = account;
    local = {};
    nextAttempt = Clock::now() + std::chrono::seconds(10);
    change(Request(appId, account, received) ? Status::Requesting : Status::NoTicket);
#else
    change(Status::NoSdk);
#endif
}

void Tick()
{
#ifdef SFM_TF_SDK
    Guard lock(inventoryMutex);
    if (!owner) return;
    if (Clock::now() >= nextCheck)
    {
        nextCheck = Clock::now() + std::chrono::seconds(1);
        if (CurrentOwner(application) != owner)
        {
            Shutdown();
            return change(Status::Offline);
        }
    }
    if (status == Status::Requesting) change(Poll());
#endif
}

void Shutdown()
{
    Guard lock(inventoryMutex);
#ifdef SFM_TF_SDK
    Cancel();
#endif
    local = {};
    tints = {};
    ClearEntityPaints();
    owner = 0;
    application = 0;
    config.clear();
    nextAttempt = {};
    nextCheck = {};
    change(Status::Closed);
}

Status State() { Guard lock(inventoryMutex); return status; }
void SetLocalPlayerIndex(int index) { localPlayer.store(index); }
int LocalPlayerIndex() { return localPlayer.load(); }
unsigned Revision() { Guard lock(inventoryMutex); return revision; }
int Count()
{
    Guard lock(inventoryMutex);
    return status == Status::Ready ? static_cast<int>(local.snapshot.items.size()) : 0;
}

bool CanRefresh()
{
    Guard lock(inventoryMutex);
    return status != Status::Requesting && status != Status::NoSdk && Clock::now() >= nextAttempt;
}

bool Stock(int playerClass, int slot, ItemView &view)
{
    Guard lock(inventoryMutex);
    if (!ValidSlot(playerClass, slot) || slot >= Cosmetic1 || !ensureCatalog()) return false;
    Item item;
    item.definition = catalog.stock[playerClass][slot];
    return item.definition != UINT32_MAX && local.view(catalog, item, playerClass, view);
}

bool ViewDefinition(uint32_t definition, int playerClass, ItemView &view)
{
    Guard lock(inventoryMutex);
    if (!ensureCatalog() || !catalog.find(definition)) return false;
    Item item;
    item.definition = definition;
    return local.view(catalog, item, playerClass, view);
}

bool SceneWeapon(uint32_t definition, int playerClass, int slot, ItemView &view)
{
    Guard lock(inventoryMutex);
    if (!ValidSlot(playerClass, slot) || slot > Melee || !ensureCatalog()) return false;
    const auto *def = catalog.find(definition);
    if (!def || def->slots[playerClass] != slot) return false;
    Item item;
    item.definition = definition;
    return Loadout{}.view(catalog, item, playerClass, view);
}

bool SceneWearable(uint32_t definition, int playerClass, uint32_t redPaint, uint32_t bluePaint, ItemView &view)
{
    Guard lock(inventoryMutex);
    if (!ValidSlot(playerClass, Cosmetic1) || !ensureCatalog()) return false;
    const auto *def = catalog.find(definition);
    if (!def || def->slots[playerClass] != Cosmetic1) return false;
    Item item;
    item.definition = definition;
    item.redPaint = redPaint & 0xFFFFFF;
    item.bluePaint = (bluePaint ? bluePaint : redPaint) & 0xFFFFFF;
    return Loadout{}.view(catalog, item, playerClass, view);
}

float WeaponAttribute(uint32_t definition, const char *attributeClass, float fallback)
{
    Guard lock(inventoryMutex);
    return ensureCatalog() ? catalog.weaponAttribute(definition, attributeClass, fallback) : fallback;
}

const char *WeaponStringAttribute(uint32_t definition, const char *attributeClass)
{
    Guard lock(inventoryMutex);
    return ensureCatalog() ? catalog.weaponStringAttribute(definition, attributeClass) : "";
}

const char *WeaponEntity(uint32_t definition)
{
    Guard lock(inventoryMutex);
    return ensureCatalog() ? catalog.weaponEntity(definition) : "";
}

bool Inspect(int index, int playerClass, ItemView &view)
{
    Guard lock(inventoryMutex);
    return index >= 0 && index < Count() && local.view(catalog, local.snapshot.items[index], playerClass, view);
}

bool Fits(int index, int playerClass, int slot)
{
    Guard lock(inventoryMutex);
    return index >= 0 && index < Count() && local.fits(catalog, local.snapshot.items[index], playerClass, slot);
}

static bool updateSelection(int playerClass, int slot, uint64_t id, bool restore)
{
    Guard lock(inventoryMutex);
    if (status != Status::Ready || !ValidSlot(playerClass, slot)) return false;
#ifdef SFM_TF_SDK
    if (!owner || CurrentOwner(application) != owner) return false;
#endif
    const auto previous = local.equipped;
    if (restore) local.restoreClass(catalog, playerClass);
    else if (!local.select(catalog, id, playerClass, slot)) return false;
    if (!local.save(config))
    {
        local.equipped = previous;
        return false;
    }
    ++revision;
    return true;
}

bool Select(uint64_t id, int playerClass, int slot)
{
    return updateSelection(playerClass, slot, id, false);
}

bool RestoreClass(int playerClass)
{
    return updateSelection(playerClass, Primary, 0, true);
}

bool Equipped(uint64_t account, int playerClass, int slot, ItemView &view)
{
    Guard lock(inventoryMutex);
    if (!ValidSlot(playerClass, slot) || status != Status::Ready || !owner || (account && owner != account))
        return false;
    const Item *item = local.find(local.equipped[playerClass][slot]);
    return item && local.fits(catalog, *item, playerClass, slot) && local.view(catalog, *item, playerClass, view);
}

bool HidesBodygroup(uint32_t definition, const char *name)
{
    Guard lock(inventoryMutex);
    const auto *def = catalog.find(definition);
    if (!name || !*name || !def) return false;
    for (const auto &group : def->hiddenBodygroups)
        if (!_stricmp(group.c_str(), name)) return true;
    return false;
}

// Match the actual prop on this local server. The user can have several
// copies of one cosmetic, and a new choice may still be waiting for respawn.
// Scene wearables (sfm_tf_scene_wearables) are painted offline too, so the table,
// not the backpack owner, decides: RemoveWearables and Shutdown clear it.
void SetWearableTint(int slot, int entity, int model, uint32_t color)
{
    Guard lock(inventoryMutex);
    if (slot >= 0 && slot < SlotCount) tints[slot] = {entity, model, color};
}

uint32_t WearableTint(int entity, int model)
{
    Guard lock(inventoryMutex);
    if (entity <= 0 || model <= 0) return 0;
    for (const auto &tint : tints)
        if (tint.entity == entity && tint.model == model) return tint.color;
    return 0;
}

// Keep a copy per live server entity. A pending loadout or backpack refresh
// must leave both the current weapon and previously dropped copies alone.
namespace
{
    struct AppliedPaint { int serial, player; WeaponPaint paint; bool blue; };
    std::unordered_map<int, AppliedPaint> entityPaints;
}

void SetEntityPaint(int entity, int serial, const WeaponPaint &paint, bool blue)
{
    Guard lock(inventoryMutex);
    const int player = LocalPlayerIndex();
    if (paint.kit >= 0 && player > 0)
        entityPaints[entity] = {serial, player, paint, blue};
    else if (const auto it = entityPaints.find(entity); it != entityPaints.end() && it->second.serial == serial)
        entityPaints.erase(it);
}

bool GetEntityPaint(int entity, int serial, WeaponPaint &paint, bool &blue)
{
    Guard lock(inventoryMutex);
    const auto it = entityPaints.find(entity);
    if (it == entityPaints.end() || it->second.serial != serial || it->second.player != LocalPlayerIndex())
        return false;
    paint = it->second.paint;
    blue = it->second.blue;
    return true;
}

void ClearEntityPaints()
{
    Guard lock(inventoryMutex);
    entityPaints.clear();
}

bool ActivityOverride(int playerClass, const char *model, const char *activity, char (&name)[96])
{
    Guard lock(inventoryMutex);
    if (!model || !activity || status != Status::Ready || !ValidSlot(playerClass, Primary)) return false;
    for (int slot = Primary; slot < Cosmetic1; ++slot)
    {
        const auto *item = local.find(local.equipped[playerClass][slot]);
        if (!item) continue;
        const auto *def = catalog.find(item->definition);
        if (!def || def->activities.empty()) continue;
        auto found = def->activities.find(activity);
        if (found == def->activities.end()) continue;
        ItemView view{};
        if (local.view(catalog, *item, playerClass, view) && view.model[0] && !_stricmp(model, view.model + 7))
            return strncpy_s(name, found->second.c_str(), _TRUNCATE) == 0;
    }
    return false;
}
}
