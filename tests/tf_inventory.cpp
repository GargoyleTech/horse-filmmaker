#include "catalog.h"
#include "../src/games/common/paint/composite.h"
#include "../src/games/common/paint/recipe.h"
#include "toolframework/isfmweaponpaint.h"
#include "inventory.pb.h"
#include <fstream>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <windows.h>
#include <wincrypt.h>

using namespace SfmTf;

namespace
{
constexpr uint64_t owner = 76561198000000001ULL;
constexpr uint64_t weapon = 0x20000000000001ULL;
constexpr uint64_t hat = weapon + 1;

void check(bool value, const char *name)
{
    if (!value) throw std::runtime_error(name);
}

void checkWeapons(const Catalog &catalog)
{
    auto number = [&](uint32_t definition, const char *key) {
        return catalog.weaponAttribute(definition, key, -37.5f);
    };
    auto text = [&](uint32_t definition, const char *key) {
        return std::string_view(catalog.weaponStringAttribute(definition, key));
    };
    check(std::string_view(catalog.weaponEntity(0)) == "tf_weapon_bat" &&
          std::string_view(catalog.weaponEntity(1190)) == "tf_weapon_lunchbox" &&
          std::string_view(catalog.weaponEntity(1127)) == "saxxy", "stock, prefab and shared item classes");
    check(text(61, "item_logname") == "ambassador" && text(1104, "item_iconname") == "airstrike" &&
          text(18, "item_iconname").empty(), "kill feed metadata inherits the weapon prefab");
    check(number(997, "building_teleporting_pickup") == 100, "Rescue Ranger remote pickup cost");
    check(number(127, "mult_dmg") == 1.25f && number(127, "mult_projectile_speed") == 1.8f &&
          number(127, "mult_explosion_radius") == 0.3f && number(1153, "mult_dmg") == 0.8f,
          "Direct Hit and Panic Attack damage aliases use raw multipliers");
    check(number(220, "damage_force_reduction") == 1.2f && number(220, "mult_reload_time_hidden") == 1.5f &&
          number(220, "weapon_allow_inspect") == 1, "Shortstop duplicate class and multiple prefabs");
    check(number(1190, "item_meter_charge_rate") == 10 && number(42, "item_meter_charge_rate") == 30 &&
          number(1190, "item_meter_charge_type") == 1 && number(1190, "set_weapon_mode") == 6 &&
          text(1190, "meter_label") == "#TF_Sandwich", "Second Banana overrides only part of the Sandvich prefab");
    check(number(1178, "mult_maxammo_primary") == 0.2f && number(1178, "mult_airblast_cost") == 0.25f &&
          text(1178, "meter_label") == "#TF_Pressure", "Dragon's Fury static attribute names resolve through metadata");
    check(number(1150, "sticky_arm_time") == -0.2f && number(810, "mult_sapper_damage") == 0 &&
          number(831, "sapper_degenerates_buildings") == 0.5f, "negative, zero and promo weapon values");
    check(number(405, "add_maxhealth") == 25 && number(1152, "override_projectile_type") == 26,
          "weapon-slot wearables and action weapons");
    check(text(129, "extra_wearable") == "models/weapons/c_models/c_buffpack/c_buffpack.mdl" &&
          text(1101, "extra_wearable").find("c_paratrooper_pack.mdl") != std::string_view::npos &&
          text(18, "extra_wearable").empty(), "separate banner pack and parachute models");
    check(catalog.weaponAttribute(37, "special_taunt", 0) == 1 &&
          catalog.weaponAttribute(1003, "special_taunt", 0) == 1 &&
          catalog.weaponAttribute(304, "special_taunt", 0) == 1, "Medic alternate-fire taunts");
    check(text(142, "ACT_MELEE_VM_INSPECT_START") == "ACT_ITEM2_VM_INSPECT_START", "Gunslinger inspection");
    check(text(441, "anim_slot") == "primary2" && text(1180, "ACT_VM_PRIMARYATTACK") == "ACT_ITEM2_VM_FIRE" &&
          text(5, "ACT_VM_DRAW") == "ACT_FISTS_VM_DRAW", "hand animation roles and stock activity overrides");
    check(number(21, "flame_speed") == 2450 && number(21, "flame_drag") == 8.5f &&
          number(21, "flame_gravity") == 0, "stock flamethrower prefab values");
    check(text(1151, "custom_projectile_model") ==
          "models/workshop/weapons/c_models/c_quadball/w_quadball_grenade.mdl" &&
          text(1103, "min_viewmodel_offset") == "10 0 -10", "projectile and overridden viewmodel strings");
    check(text(220, "sound_single_shot") == "Weapon_Short_Stop.Single" &&
          text(220, "sound_reload") == "Weapon_Short_Stop.Reload" &&
          text(228, "sound_special1") == "Weapon_RPG_BlackBox.Explode" &&
          text(638, "sound_melee_hit") == "Weapon_Assassin_Knife.HitFlesh", "weapon visuals sounds");
    check(text(30665, "sound_burst") == "Weapon_ShootingStar.SingleCrit" &&
          text(526, "sound_burst") == "Weapon_SniperRailgun_Large.SingleCrit" &&
          text(18, "sound_single_shot").empty(), "item sound overrides and no MvM boss sound leakage");
    check(text(1100, "min_viewmodel_offset") == "15 0 -12" && number(1100, "limited_quantity_item") == 1 &&
          text(811, "sound_double_shot") == "Dragon_Minigun.Fire", "repeated static_attrs and visuals blocks");
    check(number(127, "mult_dmg_missing") == -37.5f && number(127, nullptr) == -37.5f &&
          number(1178, "meter_label") == -37.5f && number(UINT32_MAX, "mult_dmg") == -37.5f &&
          text(127, "mult_dmg").empty() && text(220, "").empty() && text(220, nullptr).empty() &&
          text(UINT32_MAX, "sound_burst").empty() && !*catalog.weaponEntity(UINT32_MAX), "typed lookup fallbacks");

    auto slot = [&](uint32_t definition, int playerClass) {
        return catalog.definitions.at(definition).slots[playerClass];
    };
    check(catalog.stock[3][Utility] == 1155 && slot(1153, 9) == Primary && slot(1153, 7) == Secondary &&
          slot(1101, 3) == Secondary && slot(1101, 4) == Primary, "utility and per-class weapon slots");
    check(catalog.stock[4][Primary] == 19 && catalog.stock[4][Secondary] == 20 &&
          slot(996, 4) == Primary && slot(130, 4) == Secondary && number(130, "mult_maxammo_secondary") == 1.5f,
          "Demoman launcher slots and Scottish Resistance reserve");
    check(slot(810, 8) == Building && slot(638, 8) == Melee && slot(947, 8) == Pda2 &&
          slot(810, 9) == -1, "owned Spy weapons with disabled prefabs");
}

std::string response(uint64_t account, const sfm_tf_wire::Item *extra = nullptr)
{
    sfm_tf_wire::Cache cache;
    cache.set_version(123);
    cache.mutable_owner_soid()->set_id(account);
    auto *group = cache.add_objects();
    group->set_type_id(1);
    for (unsigned index = 0; index < 3; ++index)
    {
        sfm_tf_wire::Item item;
        item.set_account(static_cast<uint32_t>(account));
        item.set_id(weapon + index);
        item.set_definition(index == 0 ? 127 : 378);
        item.set_position(0x40000000 | (index + 1));
        if (index)
        {
            const float red = index == 1 ? 0xabcdef : 1;
            auto *paint = item.add_attributes();
            paint->set_definition(142);
            paint->set_value_bytes(&red, sizeof(red));
            if (index == 1)
            {
                const float blue = 0x123456;
                auto *secondary = item.add_attributes();
                secondary->set_definition(261);
                secondary->set_value_bytes(&blue, sizeof(blue));
            }
        }
        if (index != 2)
        {
            auto *slot = item.add_equipped();
            slot->set_player_class(3);
            slot->set_slot(index ? 7 : 0);
        }
        group->add_data(item.SerializeAsString());
    }
    if (extra) group->add_data(extra->SerializeAsString());
    auto bytes = cache.SerializeAsString();
    char encoded[2048];
    DWORD count = sizeof(encoded);
    check(CryptBinaryToStringA(reinterpret_cast<const BYTE *>(bytes.data()), (DWORD)bytes.size(),
        CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, encoded, &count), "encode");
    return std::string(R"({"result":1,"steamID":"76561198000000001","version":"123","msg":")") + encoded + "\"}";
}

void checkCompositing(const std::filesystem::path &schema)
{
    using namespace SfmTf::Paint;
    check(wearCategory(0.2f) == 1 && wearCategory(0.4f) == 2 && wearCategory(0.6f) == 3 &&
          wearCategory(0.8f) == 4 && wearCategory(0.81f) == 5, "inclusive paint wear boundaries");
    check(patternSeed(3) != patternSeed(0x100000003ULL), "upper seed half influences pattern");
    unsigned fields[5];
    check(MovieWeaponPaint::parse("sfm_tf/warpaint/0_15013_1_123_0", fields) &&
          fields[1] == 15013 && fields[3] == 123 &&
          !MovieWeaponPaint::valid("sfm_tf/warpaint/0_15013_6_123_0") &&
          !MovieWeaponPaint::valid("sfm_tf/warpaint/0_15013_1_4294967296_0") &&
          !MovieWeaponPaint::valid("sfm_tf/warpaint/0_15013_1_123_0.vtf"), "recorded finish format");
    std::vector<Image> mips{{2, 2, {{255,0,0,255}, {0,0,0,0}, {255,0,0,255}, {0,0,0,0}}}};
    buildMipChain(mips);
    check(mips.size() == 2 && mips.back().pixels[0].r == 188 && mips.back().pixels[0].a == 128,
          "linear-light mip filtering");

    // Exercise raw DXT group quantization, linear-light mixing and the
    // specular channel independently of the GPU and Steam.
    auto read = [](const std::string &name, Image &image, void *) {
        Pixel p{};
        if (name == "red") p = {255,0,0,48};
        else if (name == "blue") p = {0,0,255,72};
        else if (name == "steel") p = {0,0,0,0};
        else if (name == "groups")
        {
            image = {2, 1, {{49,0,0,255}, {0,48,0,255}}};
            return true;
        }
        else if (name == "decal") p = {255,255,255,128};
        else if (name == "decal_s") p = {255,255,255,255};
        else return false;
        image = {1, 1, {p}};
        return true;
    };
    Stage root, steel, team, mask;
    root.op = Operation::Lerp;
    steel.texture = "steel";
    team.textureRed = "red";
    team.textureBlue = "blue";
    mask.op = Operation::Select;
    mask.groups = "groups";
    mask.select = {"48", "0"};
    root.children = {steel, team, mask};
    Image out;
    std::string missing;
    Finish f{0,15013,1,123,false};
    auto bake = [&] { return composite(root, f, 2, 1, read, nullptr, out, missing); };
    check(bake() && out.pixels[0].r == 255 && out.pixels[0].a == 48 && out.pixels[1].a == 0,
          "select quantized red and ignore zero");
    f.blue = true;
    check(bake() && out.pixels[0].b == 255 && out.pixels[0].a == 72, "team texture selection");
    root.op = Operation::Sticker;
    root.children = {steel};
    root.stickers = {{"decal", "", "1"}};
    check(bake() && out.pixels[0].r == 188 && out.pixels[0].a == 128, "linear decal and specular blend");
    root.children[0].texture = "missing";
    check(!bake() && out.pixels.empty() && missing == "missing", "no partial finish on missing input");

    std::ifstream file(schema.parent_path().parent_path() / "protodefs/proto_defs.vpd", std::ios::binary);
    if (!file) return;
    std::string bytes((std::istreambuf_iterator<char>(file)), {});
    Recipes recipes;
    check(recipes.load(bytes.data(), bytes.size()), "installed paint recipes");
    check(recipes.resolve(0, 15013, 1, root) && root.op == Operation::Multiply && root.children.size() == 4,
          "legacy pistol paint recipe");
    check(recipes.resolve(200, 200, 5, root) && !root.children.empty(), "modern scattergun template");
    check(!recipes.resolve(-1, 200, 5, root) && !recipes.resolve(0, 200, 1, root),
          "reject missing kit and unsupported item");
}

void checkWeaponPaint(const Catalog &catalog)
{
    static_assert(std::is_aggregate_v<WeaponPaint> && std::is_aggregate_v<ItemView>);
    static_assert(std::is_trivially_copyable_v<ItemView> && ItemView{}.paint.kit == -1);

    Loadout state;
    ItemView view{};
    Item legacy;
    legacy.id = weapon;
    legacy.definition = 15000;
    check(state.view(catalog, legacy, 2, view) && view.paint.kit == 14 && view.paint.item == 15000 &&
          view.paint.wear == 0.6f && view.paint.seed == legacy.id, "fixed kit and inherited wear");
    legacy.id = 0;
    check(state.view(catalog, legacy, 2, view) && view.paint.kit == -1 && view.paint.item == 0 &&
          view.paint.wear == 0 && view.paint.seed == 0, "bare definition clears owned paint");
    legacy.id = weapon;
    legacy.definition = 15013;
    check(state.view(catalog, legacy, 1, view) && view.paint.kit == 0, "fixed kit zero");
    legacy.definition = 16102;
    check(state.view(catalog, legacy, 0, view) && view.paint.kit == 102 && view.paint.item == 9536,
          "War Paint tool remaps by internal definition name");

    sfm_tf_wire::Item source;
    source.set_account(static_cast<uint32_t>(owner));
    source.set_id(weapon + 3);
    source.set_definition(205);
    auto read = [&] {
        const auto json = response(owner, &source);
        Snapshot result;
        check(ParseResponse(json.data(), static_cast<int>(json.size()), owner, result) == Status::Ready &&
              result.items.size() == 4 && state.view(catalog, result.items.back(), 3, view), "owned paint decode");
        return view.paint;
    };
    auto add = [&](uint32_t index) {
        auto *attr = source.add_attributes();
        attr->set_definition(index);
        return attr;
    };
    add(749)->set_value(0x3f000000); // 0.5f in the legacy raw bits field
    check(read().kit == -1, "wear alone is not a kit");
    const uint32_t kit = 102;
    add(834)->set_value_bytes(&kit, sizeof(kit));
    auto paint = read();
    check(paint.kit == 102 && paint.item == 205 && paint.wear == 0.5f && paint.seed == source.id(),
          "dynamic kit with default wear and current seed");
    source.set_original_id(weapon);
    const float wear = 0.1734567f;
    add(725)->set_value_bytes(&wear, sizeof(wear));
    auto *high = add(867);
    high->set_value(0xf2345678u);
    paint = read();
    check(paint.wear == wear && paint.seed == source.original_id(), "raw wear and incomplete seed");
    const uint32_t low = 0x89abcdefu;
    auto *half = add(866);
    half->set_value_bytes(&low, 2);
    check(read().seed == source.original_id(), "ignore malformed seed half");
    half->set_value_bytes(&low, sizeof(low));
    check(read().seed == 0xf234567889abcdefULL, "combine unsigned seed halves");
    source.clear_attributes();
    source.set_definition(15000);
    for (auto index : {834, 725, 866, 867}) add(index)->set_value(0);
    paint = read();
    check(paint.kit == 0 && paint.wear == 0 && paint.seed == 0, "explicit zero overrides");
}
}

int main(int argc, char **argv)
{
    try
    {
        check(argc == 2, "supply installed tf/scripts/items/items_game.txt");
        Catalog catalog;
        check(catalog.load(argv[1], nullptr), "load installed schema before opening the backpack");
        const char *shortstopSound = catalog.weaponStringAttribute(220, "sound_single_shot");
        const char *directEntity = catalog.weaponEntity(127);
        checkWeapons(catalog);
        checkWeaponPaint(catalog);
        checkCompositing(argv[1]);
        catalog.localize("english");
        if (std::filesystem::exists(std::filesystem::path(argv[1]).parent_path().parent_path().parent_path() /
                                    "resource/tf_proto_obj_defs_english.txt"))
            check(catalog.paintLabel({390,200,0.2f,1}) == "Dragon Slayer (Factory New)", "localized paint and wear");
        std::cout << "Definitions: " << catalog.definitions.size() << std::endl;
        const auto *captain = catalog.find(378);
        check(captain && captain->name == "The Team Captain" && captain->slots[3] == Cosmetic1 &&
            captain->slots[1] == -1 && captain->models[5] == "models/player/items/medic/medic_officer.mdl", "Team Captain");
        const auto *helmet = catalog.find(106);
        check(helmet && helmet->hiddenBodygroups == std::vector<std::string>{"hat", "headphones"},
              "Bonk Helm hides the Scout cap and headphones");
        const auto *direct = catalog.find(127);
        check(direct && direct->slots[3] == Primary && direct->slots[5] == -1, "Direct Hit");
        check(catalog.stock[1][Primary] == 13 && catalog.stock[1][Secondary] == 23 &&
              catalog.stock[1][Melee] == 0, "Scout stock weapons including hidden entries");
        check(catalog.stock[3][Primary] == 18 && catalog.stock[7][Secondary] == 12, "class-specific stock weapons");
        check(catalog.stock[8][Secondary] == 24 && catalog.stock[8][Building] == 735 &&
              catalog.stock[8][Pda2] == 30 && catalog.stock[9][Pda] == 25, "Spy and Engineer slots");
        check(catalog.find(343) && catalog.find(343)->displayName == "Professor Speks" &&
              catalog.find(1103) && catalog.find(1103)->displayName == "Back Scatter", "modern item names");
        check(catalog.find(220) && catalog.find(220)->attachToHands &&
              catalog.find(220)->animation == "secondary", "Shortstop hand model role");
        check(catalog.find(220)->activities.at("ACT_VM_IDLE") == "ACT_SECONDARY_VM_IDLE_2", "Shortstop activity");
        Snapshot snapshot;
        auto parse = [&](const std::string &json) {
            return ParseResponse(json.c_str(), static_cast<int>(json.size()), owner, snapshot);
        };
        check(parse(R"({"result":15})") == Status::Denied, "access denied");
        check(parse(response(owner + 1)) == Status::Denied, "mismatched cache");
        check(parse(R"({"result":1,"steamID":"76561198000000001","msg":"???"})") == Status::Failed, "malformed body");
        check(parse(response(owner)) == Status::Ready && snapshot.items.size() == 3, "decode");
        check(snapshot.items[1].redPaint == 0xabcdef && snapshot.items[1].bluePaint == 0x123456 &&
              snapshot.items[2].redPaint == 12073019 && snapshot.items[2].bluePaint == 5801378,
              "two-color paint and legacy team paint");
        Loadout state;
        Item drink;
        drink.definition = 163;
        ItemView skin{};
        check(state.view(catalog, drink, 1, skin) && skin.redSkin == 2 && skin.blueSkin == 3, "team style skins");
        auto file = std::filesystem::temp_directory_path() /
            ("sfm_tf_test_" + std::to_string(GetCurrentProcessId()) + ".txt");
        check(!std::filesystem::exists(file), "scratch file exists");
        check(state.install(catalog, snapshot, file), "install");
        check(state.equipped[3][Cosmetic1] == hat && state.equipped[3][Primary] == weapon, "SDK defaults");
        const auto *equipped = state.find(state.equipped[3][Primary]);
        check(equipped && state.view(catalog, *equipped, 3, skin) &&
              std::string_view(skin.entity) == directEntity && catalog.weaponAttribute(skin.definition, "mult_dmg", 1) == 1.25f,
              "SDK default weapon resolves through its item definition");
        check(!state.select(catalog, hat + 1, 3, Cosmetic2), "equip conflict");
        check(!state.select(catalog, hat + 2, 3, Cosmetic1), "unowned");
        check(!state.select(catalog, hat, 1, Cosmetic1), "wrong class");
        check(state.select(catalog, hat + 1, 3, Cosmetic1) && state.save(file), "save instance");
        check(state.install(catalog, snapshot, file) && state.equipped[3][Cosmetic1] == hat + 1, "reload");
        state.restoreClass(catalog, 3);
        check(state.equipped[3][Cosmetic1] == hat && state.save(file) && !std::filesystem::file_size(file),
              "restore class and clear saved overrides");
        check(state.select(catalog, hat + 1, 3, Cosmetic1) && state.save(file), "change one slot");
        snapshot.defaults[3][Primary] = 0;
        check(state.install(catalog, snapshot, file) && !state.equipped[3][Primary] &&
              state.equipped[3][Cosmetic1] == hat + 1, "untouched slots follow Steam");
        snapshot.items.pop_back();
        check(state.install(catalog, snapshot, file) && !state.equipped[3][Cosmetic1], "stale selection");
        check(std::string_view(shortstopSound) == "Weapon_Short_Stop.Single" &&
              std::string_view(directEntity) == "tf_weapon_rocketlauncher_directhit", "stable strings across inventory changes");
        std::filesystem::remove(file);
        snapshot.items.push_back(snapshot.items.front());
        check(!state.install(catalog, snapshot, file), "duplicate ID");
        std::cout << "TF inventory checks passed\n";
        return 0;
    }
    catch (const std::exception &error)
    {
        std::cerr << "Failed: " << error.what() << "\n";
        return 1;
    }
}
