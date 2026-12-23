#include "catalog.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include "tier1/KeyValues.h"
#include "tier1/strtools.h"

namespace SfmTf
{
namespace
{
    constexpr const char *classNames[] = {
        "", "scout", "sniper", "soldier", "demoman", "medic", "heavy", "pyro", "spy", "engineer"
    };

    int slotFor(const char *slot)
    {
        if (!_stricmp(slot, "primary")) return Primary;
        if (!_stricmp(slot, "secondary")) return Secondary;
        if (!_stricmp(slot, "melee")) return Melee;
        if (!_stricmp(slot, "utility")) return Utility;
        if (!_stricmp(slot, "building")) return Building;
        if (!_stricmp(slot, "pda")) return Pda;
        if (!_stricmp(slot, "pda2")) return Pda2;
        if (!_stricmp(slot, "head") || !_stricmp(slot, "misc")) return Cosmetic1;
        return -1;
    }

    std::string asset(std::string path, bool model)
    {
        std::replace(path.begin(), path.end(), '\\', '/');
        if (path.empty() || path.size() >= 240 || path.front() == '/' ||
            path.find("..") != path.npos || path.find_first_of(":*?\"<>|%\r\n") != path.npos)
            return {};
        if (model && (_strnicmp(path.c_str(), "models/", 7) || path.size() < 11 ||
                      _stricmp(path.c_str() + path.size() - 4, ".mdl")))
            return {};
        return path;
    }

    struct Layers
    {
        std::vector<KeyValues *> keys;

        void add(KeyValues *data, KeyValues *prefabs, unsigned depth = 0)
        {
            if (!data || depth > 16 || keys.size() >= 64) return;
            keys.push_back(data);
            std::istringstream names(data->GetString("prefab"));
            std::string name;
            while (names >> name)
                add(prefabs->FindKey(name.c_str()), prefabs, depth + 1);
        }

        KeyValues *lookup(const char *key) const
        {
            for (auto *layer : keys)
                if (auto *value = layer->FindKey(key)) return value;
            return nullptr;
        }

        const char *get(const char *key, const char *fallback = "") const
        {
            auto *value = lookup(key);
            return value ? value->GetString() : fallback;
        }
    };

    using Conflicts = std::unordered_map<std::string, std::vector<std::string>>;
    using Names = std::unordered_map<std::string, std::string>;

    std::string lower(std::string name)
    {
        for (char &letter : name)
            if (letter >= 'A' && letter <= 'Z') letter += 'a' - 'A';
        return name;
    }

    struct AttributeInfo
    {
        std::string attributeClass;
        bool isString;
    };
    using AttributeSchema = std::unordered_map<std::string, AttributeInfo>;

    AttributeSchema readAttributeSchema(KeyValues *attributes)
    {
        AttributeSchema attributeIndex;
        if (!attributes) return attributeIndex;
        for (auto *key = attributes->GetFirstTrueSubKey(); key; key = key->GetNextTrueSubKey())
        {
            const char *name = key->GetString("name");
            if (!*name) continue;
            // Some strings (notably meter_label) have a name but no class.
            AttributeInfo info{key->GetString("attribute_class", name),
                !_stricmp(key->GetString("attribute_type"), "string")};
            attributeIndex.emplace(lower(name), info);
            attributeIndex.emplace(key->GetName(), std::move(info));
        }
        return attributeIndex;
    }

    void readAttribute(Definition &def, KeyValues *entry, const AttributeSchema &attributeIndex)
    {
        const bool nested = entry->GetDataType() == KeyValues::TYPE_NONE;
        auto *value = nested ? entry->FindKey("value") : entry;
        if (!value || value->GetDataType() == KeyValues::TYPE_NONE) return;

        const auto found = attributeIndex.find(lower(entry->GetName()));
        const auto *info = found == attributeIndex.end() ? nullptr : &found->second;
        const char *alias = nested ? entry->GetString("attribute_class") : "";
        const char *name = info ? info->attributeClass.c_str() : (*alias ? alias : entry->GetName());
        // KeyValues parses numeric literals at load time. Avoid GetString on
        // floats (rounding) and GetFloat on strings (spurious zero).
        if (info ? info->isString : value->GetDataType() == KeyValues::TYPE_STRING)
            def.attributes[name] = std::string(value->GetString());
        else
        {
            if (value->GetDataType() == KeyValues::TYPE_STRING) return;
            const float number = value->GetFloat();
            if (!std::isfinite(number)) return;
            def.attributes[name] = number;
        }
        if (*alias && strcmp(alias, name))
            def.attributes[alias] = def.attributes[name];
    }

    void readAttributes(Definition &def, const Layers &layers, const AttributeSchema &attributeIndex)
    {
        // Apply the rightmost prefab first, then overlay individual keys. For
        // aliases of one class the last value wins, including within a layer.
        for (auto layer = layers.keys.rbegin(); layer != layers.keys.rend(); ++layer)
        {
            // A single layer can repeat a block (Bread Bite, Huo-Long Heater).
            for (auto *block = (*layer)->GetFirstTrueSubKey(); block; block = block->GetNextTrueSubKey())
            {
                if (!_stricmp(block->GetName(), "static_attrs") || !_stricmp(block->GetName(), "attributes"))
                {
                    for (auto *entry = block->GetFirstSubKey(); entry; entry = entry->GetNextKey())
                        readAttribute(def, entry, attributeIndex);
                }
                else if (!_stricmp(block->GetName(), "visuals"))
                {
                    // Only the normal visuals apply without a team or MvM context.
                    for (auto *key = block->GetFirstValue(); key; key = key->GetNextValue())
                        if (!_strnicmp(key->GetName(), "sound_", 6))
                            def.attributes[key->GetName()] = std::string(key->GetString());
                }
            }
        }
    }

    template <typename T>
    const T *attribute(const Definition *def, const char *attributeClass)
    {
        if (!def || !attributeClass || !*attributeClass) return nullptr;
        auto it = def->attributes.find(attributeClass);
        return it == def->attributes.end() ? nullptr : std::get_if<T>(&it->second);
    }

    void loadNames(Names &names, const std::filesystem::path &resource, const std::string &language)
    {
        if (language.empty() || language.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != language.npos)
            return;
        std::ifstream input(resource / ("tf_" + language + ".txt"), std::ios::binary | std::ios::ate);
        if (!input || input.tellg() <= 2 || input.tellg() > 32 * 1024 * 1024) return;
        std::wstring text(static_cast<size_t>(input.tellg()) / sizeof(wchar_t), 0);
        input.seekg(0);
        if (!input.read(reinterpret_cast<char *>(text.data()), text.size() * sizeof(wchar_t)) || text[0] != 0xfeff)
            return;
        std::string utf8(text.size() * 3 + 1, 0);
        V_UnicodeToUTF8(text.c_str() + 1, utf8.data(), utf8.size());
        utf8.resize(strlen(utf8.c_str()));
        std::istringstream lines(utf8);
        std::string line, token, translation;
        while (std::getline(lines, line))
        {
            const size_t first = line.find_first_not_of(" \t");
            if (first == line.npos || line[first] != '"') continue;
            std::istringstream entry(line);
            if (entry >> std::quoted(token) >> std::quoted(translation) && !translation.empty())
                names[lower(token)] = translation;
        }
    }

    std::string playerModel(const Layers &layers, int playerClass)
    {
        const char *name = classNames[playerClass];
        std::string path = layers.get((std::string("model_player_per_class/") + name).c_str(),
            layers.get("model_player_per_class/basename", layers.get("model_player")));
        const char *modelClass = playerClass == 4 ? "demo" : name;
        for (size_t pos = path.find("%s"); pos != path.npos; pos = path.find("%s"))
            path.replace(pos, 2, modelClass);
        return asset(path, true);
    }

    Definition readDefinition(const Layers &layers, const Conflicts &conflicts, const AttributeSchema &attributeIndex)
    {
        Definition def;
        def.slots.fill(-1);
        def.name = layers.get("name");
        def.token = layers.get("item_name");
        def.displayName = def.name;
        def.entity = layers.get("item_class");
        def.attachToHands = atoi(layers.get("attach_to_hands")) == 1;
        def.animation = layers.get("anim_slot");
        def.icon = asset(layers.get("image_inventory"), false);
        def.stock = atoi(layers.get("baseitem")) != 0;
        int slot = slotFor(layers.get("item_slot"));
        // SFM folds playable action items into its unused utility column.
        // Campaign badges are also in the retail action slot but have no use action.
        if (!def.stock && !_stricmp(layers.get("item_slot"), "action") &&
            (def.entity == "tf_powerup_bottle" || def.entity == "tf_weapon_spellbook" ||
             def.entity == "tf_weapon_grapplinghook"))
            slot = Utility;
        // War Paint tools also carry static kit and wear attributes outside the weapon slots.
        if ((slot >= Primary && slot < Cosmetic1) || !_strnicmp(def.entity.c_str(), "tf_weapon_", 10) ||
            layers.lookup("static_attrs/paintkit_proto_def_index"))
        {
            readAttributes(def, layers, attributeIndex);
            for (const auto *key : {"item_logname", "item_iconname"})
            {
                const char *value = layers.get(key);
                if (*value) def.attributes[key] = std::string(value);
            }
            auto pack = asset(layers.get("extra_wearable"), true);
            if (!pack.empty()) def.attributes["extra_wearable"] = std::move(pack);
        }
        if (slot < 0) return def;
        // Owned weapons such as the Red-Tape Recorder inherit enabled=0.
        // Class usability and the slot still apply to those backpack instances.
        if (!def.stock && (atoi(layers.get("hidden")) ||
            (slot == Cosmetic1 && !atoi(layers.get("enabled", "1"))))) return def;
        if (auto *groups = layers.lookup("visuals/player_bodygroups"))
        {
            for (auto *group = groups->GetFirstValue(); group; group = group->GetNextValue())
                if (group->GetInt() == 1) def.hiddenBodygroups.emplace_back(group->GetName());
        }
        const char *region = layers.get("equip_region");
        if (*region) def.regions.emplace_back(region);
        if (auto *regions = layers.lookup("equip_regions"))
            for (auto *key = regions->GetFirstValue(); key; key = key->GetNextValue())
                if (key->GetInt()) def.regions.emplace_back(key->GetName());
        for (const auto &name : def.regions)
        {
            def.conflicts.push_back(name);
            auto found = conflicts.find(name);
            if (found != conflicts.end())
                def.conflicts.insert(def.conflicts.end(), found->second.begin(), found->second.end());
        }
        for (int playerClass = 1; playerClass < Classes; ++playerClass)
        {
            const char *name = classNames[playerClass];
            auto *stockClasses = def.stock ? layers.lookup("used_by_classes") : nullptr;
            const auto *usage = stockClasses ? stockClasses->GetString(name) :
                layers.get((std::string("used_by_classes/") + name).c_str());
            if (!*usage || !strcmp(usage, "0")) continue;
            const int overrideSlot = slotFor(usage);
            def.slots[playerClass] = overrideSlot < 0 ? slot : overrideSlot;
            def.models[playerClass] = playerModel(layers, playerClass);
            if (slot == Cosmetic1 && def.models[playerClass].empty())
                def.slots[playerClass] = -1;
        }
        if (auto *styles = layers.lookup("visuals/styles"))
        {
            for (auto *entry = styles->GetFirstTrueSubKey(); entry; entry = entry->GetNextTrueSubKey())
            {
                const char *key = entry->GetName();
                const char *end = key + strlen(key);
                uint32_t index;
                auto parsed = std::from_chars(key, end, index);
                if (parsed.ec != std::errc() || parsed.ptr != end) continue;
                auto &style = def.styles[index];
                const int shared = entry->GetInt("skin", -1);
                style.redSkin = std::clamp(entry->GetInt("skin_red", shared < 0 ? 0 : shared), 0, 255);
                style.blueSkin = std::clamp(entry->GetInt("skin_blu", shared < 0 ? 1 : shared), 0, 255);
                Layers variant;
                variant.keys.push_back(entry);
                for (int current = 1; current < Classes; ++current)
                    if (def.slots[current] != -1) style.models[current] = playerModel(variant, current);
            }
        }
        if (auto *activities = layers.lookup("visuals/animation_replacement"))
        {
            for (auto *entry = activities->GetFirstValue(); entry; entry = entry->GetNextValue())
                if (!_strnicmp(entry->GetName(), "ACT_", 4))
                    def.activities[entry->GetName()] = entry->GetString();
        }
        return def;
    }
}

bool Catalog::load(const std::filesystem::path &schemaPath, const char *language)
{
    std::ifstream input(schemaPath, std::ios::binary | std::ios::ate);
    if (!input || input.tellg() <= 0 || input.tellg() > 64 * 1024 * 1024) return false;
    std::string data(static_cast<size_t>(input.tellg()), '\0');
    input.seekg(0);
    if (!input.read(data.data(), data.size())) return false;
    KeyValues::AutoDelete root(new KeyValues("items_game"));
    if (!root->LoadFromBuffer("items_game.txt", data.c_str())) return false;
    auto *items = root->FindKey("items");
    auto *prefabs = root->FindKey("prefabs");
    if (!items || !prefabs) return false;
    const auto attributeSchema = readAttributeSchema(root->FindKey("attributes"));
    Conflicts conflicts;
    if (auto *pairs = root->FindKey("equip_conflicts"))
    {
        for (auto *region = pairs->GetFirstTrueSubKey(); region; region = region->GetNextTrueSubKey())
        {
            for (auto *blocked = region->GetFirstValue(); blocked; blocked = blocked->GetNextValue())
            {
                if (!blocked->GetInt()) continue;
                conflicts[region->GetName()].emplace_back(blocked->GetName());
                conflicts[blocked->GetName()].emplace_back(region->GetName());
            }
        }
    }
    definitions.clear();
    paintNames.clear();
    conditions = {};
    std::unordered_map<std::string, std::vector<uint32_t>> remaps;
    for (auto &slots : stock) slots.fill(UINT32_MAX);
    for (auto *item = items->GetFirstTrueSubKey(); item; item = item->GetNextTrueSubKey())
    {
        const char *key = item->GetName();
        const char *end = key + strlen(key);
        uint32_t index;
        auto parsed = std::from_chars(key, end, index);
        if (parsed.ec != std::errc() || parsed.ptr != end) continue;
        Layers layers;
        layers.add(item, prefabs);
        auto def = readDefinition(layers, conflicts, attributeSchema);
        const char *remap = layers.get("remapped_item_def_index");
        if (*remap) remaps[lower(remap)].push_back(index);
        if (def.stock)
        {
            for (int playerClass = 1; playerClass < Classes; ++playerClass)
            {
                int slot = def.slots[playerClass];
                if (slot >= Primary && slot < Cosmetic1 && index < stock[playerClass][slot])
                    stock[playerClass][slot] = index;
            }
        }
        definitions.emplace(index, std::move(def));
    }
    // GetRemappedItemDefIndex resolves one internal definition name, possibly a forward reference.
    for (const auto &[index, def] : definitions)
    {
        if (remaps.empty()) break;
        const auto found = remaps.find(lower(def.name));
        if (found == remaps.end()) continue;
        for (uint32_t source : found->second)
            definitions.at(source).remappedItem = static_cast<int>(index);
        remaps.erase(found);
    }
    pendingResource = schemaPath.parent_path().parent_path().parent_path() / "resource";
    if (language) localize(language);
    return !definitions.empty();
}

void Catalog::localize(const char *language)
{
    if (pendingResource.empty()) return;
    Names names;
    loadNames(names, pendingResource, "english");
    const auto selected = lower(language ? language : "");
    if (selected != "english") loadNames(names, pendingResource, selected);
    loadNames(paintNames, pendingResource, "proto_obj_defs_english");
    if (!selected.empty() && selected != "english") loadNames(paintNames, pendingResource, "proto_obj_defs_" + selected);
    const char *wear[] = {"factorynew", "minimalwear", "fieldtested", "wellworn", "battlescared"};
    for (size_t i = 0; i < conditions.size(); ++i)
        conditions[i] = names[std::string("tfui_invtooltip_") + wear[i]];
    for (auto &[index, def] : definitions)
    {
        if (def.token.empty() || def.token.front() != '#') continue;
        auto translation = names.find(lower(def.token.substr(1)));
        if (translation == names.end()) continue;
        def.displayName = translation->second;
        def.token.clear();
    }
    pendingResource.clear();
}

std::string Catalog::paintLabel(const WeaponPaint &paint) const
{
    if (paint.kit < 0) return {};
    // DEF_TYPE_PAINTKIT_DEFINITION, field 2 is the localized description.
    auto it = paintNames.find("9_" + std::to_string(paint.kit) + "_field { field_number: 2 }");
    auto label = it == paintNames.end() ? "War Paint #" + std::to_string(paint.kit) : it->second;
    const auto &condition = conditions[wearCategory(paint.wear) - 1];
    if (!condition.empty()) label += " (" + condition + ")";
    return label;
}

const Definition *Catalog::find(uint32_t index) const
{
    auto found = definitions.find(index);
    return found == definitions.end() ? nullptr : &found->second;
}

WeaponPaint Item::weaponPaint(const Definition &def) const
{
    // Stock and bare catalog views have no instance, even for a fixed-kit definition.
    if (!id || id == UINT64_MAX) return {};
    int kit = paintKit;
    if (kit < 0)
    {
        const auto *value = attribute<float>(&def, "paintkit_proto_def_index");
        if (!value || *value < 0 || static_cast<double>(*value) > INT32_MAX || std::trunc(*value) != *value)
            return {};
        kit = static_cast<int>(*value);
    }

    // GetPaintKitWear checks explicit wear before the default, with instance
    // attributes taking priority over static attributes of the same name.
    auto wear = [&] {
        if (paintWear) return *paintWear;
        if (const auto *value = attribute<float>(&def, "set_item_texture_wear")) return *value;
        if (defaultWear) return *defaultWear;
        if (const auto *value = attribute<float>(&def, "texture_wear_default")) return *value;
        return 0.0f;
    };
    return {kit, def.remappedItem >= 0 ? def.remappedItem : static_cast<int>(definition),
        wear(), paintSeed.value_or(id)};
}

float Catalog::weaponAttribute(uint32_t index, const char *attributeClass, float fallback) const
{
    const auto *value = attribute<float>(find(index), attributeClass);
    return value ? *value : fallback;
}

const char *Catalog::weaponStringAttribute(uint32_t index, const char *attributeClass) const
{
    const auto *def = find(index);
    if (!def || !attributeClass) return "";
    if (!strcmp(attributeClass, "anim_slot")) return def->animation.c_str();
    if (!strncmp(attributeClass, "ACT_", 4))
    {
        const auto replacement = def->activities.find(attributeClass);
        return replacement != def->activities.end() ? replacement->second.c_str() : "";
    }
    const auto *value = attribute<std::string>(def, attributeClass);
    return value ? value->c_str() : "";
}

const char *Catalog::weaponEntity(uint32_t index) const
{
    const auto *def = find(index);
    return def ? def->entity.c_str() : "";
}
}
