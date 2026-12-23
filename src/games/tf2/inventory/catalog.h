#pragma once

#include "inventory.h"
#include <array>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace SfmTf
{
    constexpr int Classes = 10;
    using Preset = std::array<std::array<uint64_t, SlotCount>, Classes>;

    struct Style
    {
        int redSkin = 0, blueSkin = 1;
        std::array<std::string, Classes> models;
    };

    struct Definition
    {
        std::string name, token, icon, entity, displayName, animation;
        std::array<int, Classes> slots;
        std::array<std::string, Classes> models;
        std::unordered_map<uint32_t, Style> styles;
        std::unordered_map<std::string, std::string> activities;
        std::map<std::string, std::variant<float, std::string>, std::less<>> attributes;
        std::vector<std::string> regions;
        std::vector<std::string> conflicts;
        std::vector<std::string> hiddenBodygroups;
        bool stock = false;
        bool attachToHands = false;
        int remappedItem = -1;
    };

    struct Item
    {
        uint64_t id = 0;
        uint32_t definition = 0, position = 0, quality = 0, level = 0, quantity = 1, style = 0;
        uint32_t redPaint = 0, bluePaint = 0;
        std::string customName;
        int paintKit = -1;
        std::optional<float> paintWear, defaultWear;
        std::optional<uint64_t> paintSeed;

        WeaponPaint weaponPaint(const Definition &def) const;
    };

    struct Snapshot
    {
        std::vector<Item> items;
        Preset defaults{};
    };

    struct Catalog
    {
        std::unordered_map<uint32_t, Definition> definitions;
        std::array<std::array<uint32_t, Cosmetic1>, Classes> stock{};
        // Passing nullptr defers translation until the UI provides its language.
        bool load(const std::filesystem::path &schema, const char *language = "english");
        void localize(const char *language);
        std::string paintLabel(const WeaponPaint &paint) const;
        const Definition *find(uint32_t index) const;
        float weaponAttribute(uint32_t index, const char *attributeClass, float fallback) const;
        const char *weaponStringAttribute(uint32_t index, const char *attributeClass) const;
        const char *weaponEntity(uint32_t index) const;

    private:
        std::filesystem::path pendingResource;
        std::unordered_map<std::string, std::string> paintNames;
        std::array<std::string, 5> conditions;
    };

    struct Loadout
    {
        Snapshot snapshot;
        Preset equipped{};
        std::unordered_map<uint64_t, size_t> byId;
        const Item *find(uint64_t id) const;
        bool fits(const Catalog &catalog, const Item &item, int playerClass, int slot) const;
        bool select(const Catalog &catalog, uint64_t id, int playerClass, int slot);
        void restoreClass(const Catalog &catalog, int playerClass);
        bool view(const Catalog &catalog, const Item &item, int playerClass, ItemView &view) const;
        bool install(const Catalog &catalog, Snapshot incoming, const std::filesystem::path &file);
        bool save(const std::filesystem::path &file) const;
    };

    inline bool ValidSlot(int playerClass, int slot)
    {
        return playerClass > 0 && playerClass < Classes && slot >= 0 && slot < SlotCount;
    }

#ifdef SFM_TF_SDK
    Status ParseResponse(const char *data, int size, uint64_t expectedOwner, Snapshot &snapshot);
#endif
}
