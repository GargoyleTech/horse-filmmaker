#include "catalog.h"
#include <algorithm>
#include <fstream>
#include <limits>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace SfmTf
{
const Item *Loadout::find(uint64_t id) const
{
    auto found = byId.find(id);
    return found == byId.end() ? nullptr : &snapshot.items[found->second];
}

bool Loadout::fits(const Catalog &catalog, const Item &item, int playerClass, int slot) const
{
    if (!ValidSlot(playerClass, slot)) return false;
    auto *def = catalog.find(item.definition);
    if (!def || def->stock || def->slots[playerClass] != (slot >= Cosmetic1 ? Cosmetic1 : slot))
        return false;
    for (int other = 0; other < SlotCount; ++other)
    {
        if (other == slot) continue;
        const auto *current = find(equipped[playerClass][other]);
        if (!current) continue;
        if (current->id == item.id) return false;
        auto *otherDef = catalog.find(current->definition);
        if (!otherDef) continue;
        for (const auto &region : otherDef->regions)
            if (std::find(def->conflicts.begin(), def->conflicts.end(), region) != def->conflicts.end())
                return false;
    }
    return true;
}

bool Loadout::select(const Catalog &catalog, uint64_t id, int playerClass, int slot)
{
    if (!ValidSlot(playerClass, slot)) return false;
    if (id)
    {
        const auto *item = find(id);
        if (!item || !fits(catalog, *item, playerClass, slot)) return false;
    }
    equipped[playerClass][slot] = id;
    return true;
}

void Loadout::restoreClass(const Catalog &catalog, int playerClass)
{
    if (!ValidSlot(playerClass, Primary)) return;
    equipped[playerClass].fill(0);
    for (int slot = 0; slot < SlotCount; ++slot)
        select(catalog, snapshot.defaults[playerClass][slot], playerClass, slot);
}

bool Loadout::view(const Catalog &catalog, const Item &item, int playerClass, ItemView &view) const
{
    if (playerClass < 0 || playerClass >= Classes) return false;
    view = {};
    view.id = item.id;
    view.definition = item.definition;
    view.quality = item.quality;
    view.level = item.level;
    view.quantity = item.quantity;
    view.position = item.position;
    view.redPaint = item.redPaint;
    view.bluePaint = item.bluePaint;
    const auto *def = catalog.find(item.definition);
    if (def)
    {
        // Definitions painted by their schema (no instance attribute), as
        // CEconItemView::GetModifiedRGBValue reads them.
        auto schemaPaint = [&](const char *attribute) {
            const float color = catalog.weaponAttribute(item.definition, attribute, 0);
            return color >= 1 && color <= 0xffffff ? static_cast<uint32_t>(color) : 0u;
        };
        if (!view.redPaint && (view.redPaint = schemaPaint("set_item_tint_rgb")) != 0)
        {
            view.bluePaint = schemaPaint("set_item_tint_rgb_2");
            if (!view.bluePaint) view.bluePaint = view.redPaint;
        }
        view.paint = item.weaponPaint(*def);
        if (view.paint.kit >= 0) strncpy_s(view.paintLabel, catalog.paintLabel(view.paint).c_str(), _TRUNCATE);
        strncpy_s(view.name, def->displayName.c_str(), _TRUNCATE);
        strncpy_s(view.token, def->token.c_str(), _TRUNCATE);
        strncpy_s(view.icon, def->icon.c_str(), _TRUNCATE);
        const std::string *model = &def->models[playerClass];
        view.blueSkin = 1;
        auto style = def->styles.find(item.style);
        if (style != def->styles.end())
        {
            view.redSkin = style->second.redSkin;
            view.blueSkin = style->second.blueSkin;
            if (!style->second.models[playerClass].empty()) model = &style->second.models[playerClass];
        }
        strncpy_s(view.model, model->c_str(), _TRUNCATE);
        view.attachToHands = def->attachToHands;
        strncpy_s(view.animation, def->animation.c_str(), _TRUNCATE);
        strncpy_s(view.entity, def->entity.c_str(), _TRUNCATE);
    }
    else
        sprintf_s(view.name, "Unknown item #%u", item.definition);
    if (!item.customName.empty())
    {
        strncpy_s(view.name, item.customName.c_str(), _TRUNCATE);
        view.token[0] = 0;
    }
    return true;
}

bool Loadout::install(const Catalog &catalog, Snapshot incoming, const std::filesystem::path &file)
{
    *this = {};
    std::stable_sort(incoming.items.begin(), incoming.items.end(), [](const Item &left, const Item &right) {
        return left.position < right.position;
    });
    for (size_t index = 0; index < incoming.items.size(); ++index)
    {
        const uint64_t id = incoming.items[index].id;
        if (!id || id == UINT64_MAX || !byId.emplace(id, index).second)
        {
            byId.clear();
            return false;
        }
    }
    snapshot = std::move(incoming);
    // Compare overrides with defaults this build can actually equip.
    for (int current = 1; current < Classes; ++current)
        restoreClass(catalog, current);
    snapshot.defaults = equipped;
    equipped = {};
    Preset choices = snapshot.defaults;
    std::ifstream input(file);
    int playerClass, slot;
    uint64_t item;
    while (input >> playerClass >> slot >> item)
        if (ValidSlot(playerClass, slot)) choices[playerClass][slot] = item;
    for (int current = 1; current < Classes; ++current)
        for (int position = 0; position < SlotCount; ++position)
            select(catalog, choices[current][position], current, position);
    return true;
}

bool Loadout::save(const std::filesystem::path &file) const
{
    std::error_code error;
    std::filesystem::create_directories(file.parent_path(), error);
    if (error) return false;
    auto temp = file;
    temp += L".tmp";
    std::ofstream output(temp, std::ios::trunc);
    if (!output) return false;
    // Let untouched slots follow future changes to the player's TF2 loadout.
    for (int playerClass = 1; playerClass < Classes; ++playerClass)
        for (int slot = 0; slot < SlotCount; ++slot)
            if (equipped[playerClass][slot] != snapshot.defaults[playerClass][slot])
                output << playerClass << ' ' << slot << ' ' << equipped[playerClass][slot] << '\n';
    output.close();
    return output && MoveFileExW(temp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
}
