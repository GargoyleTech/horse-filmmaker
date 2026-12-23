#include "cbase.h"
#include "weapon_runtime.h"
#include "weapon_notices.h"
#include "filesystem.h"
#include "filesystem/sfm_tf2_model.h"
#include "hud.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/materialsystemutil.h"
#include "tier1/KeyValues.h"
#include "tier1/utldict.h"
#include <initializer_list>

namespace SfmTf
{
namespace
{
constexpr int sheetWidth = 512, sheetHeight = 1024;
struct NoticeSprite
{
    const char *normal, *inverted;
    int x, y, width, height;
};

struct NoticeAtlas
{
    CUtlDict<NoticeSprite, int> sprites;

    NoticeAtlas()
    {
        // The unsuffixed paths can resolve to SFM's older, incompatible art.
        static const struct { const char *normal, *inverted; } sheets[] = {
            {"HUD/d_images_v2", "HUD/dneg_images_v2"},
            {"HUD/d_images_v3", "HUD/dneg_images_v3"}
        };
        KeyValues::AutoDelete script("");
        if (!script->LoadFromFile(filesystem, SFM_TF2_WEAPON_ICONS, "GAME")) return;
        KeyValues *data = script->FindKey("TextureData");
        if (!data) return;

        // Only keep death rectangles. Never import TextureFileRefs, font
        // entries or any of the script's names into SFM's global HUD table.
        for (KeyValues *row = data->GetFirstTrueSubKey(); row; row = row->GetNextTrueSubKey())
        {
            const char *file = row->GetString("dfile", "");
            for (const auto &sheet : sheets)
            {
                if (Q_stricmp(file, sheet.normal)) continue;
                const char *negative = row->GetString("dnegfile", "");
                NoticeSprite sprite = {sheet.normal, Q_stricmp(negative, sheet.inverted) ? nullptr : sheet.inverted,
                    row->GetInt("x", -1), row->GetInt("y", -1), row->GetInt("width"), row->GetInt("height")};
                if (sprite.x >= 0 && sprite.y >= 0 &&
                    sprite.width > 0 && sprite.width <= sheetWidth - sprite.x &&
                    sprite.height > 0 && sprite.height <= sheetHeight - sprite.y &&
                    sprites.Find(row->GetName()) == sprites.InvalidIndex())
                    sprites.Insert(row->GetName(), sprite);
                break;
            }
        }
    }
};

CHudTexture *SpriteFromSheet(const NoticeSprite &sprite, const char *path)
{
    CMaterialReference material;
    material.Init(path, TEXTURE_GROUP_VGUI, false);
    if (!material.IsValid() || material->IsErrorMaterial() ||
        material->GetMappingWidth() != sheetWidth || material->GetMappingHeight() != sheetHeight)
        return nullptr;

    CHudTexture texture;
    Q_strncpy(texture.szTextureFile, path, sizeof(texture.szTextureFile));
    texture.rc.left = sprite.x;
    texture.rc.top = sprite.y;
    texture.rc.right = sprite.x + sprite.width;
    texture.rc.bottom = sprite.y + sprite.height;
    return HudIcons().AddUnsearchableHudIconToList(texture);
}
}

CHudTexture *NoticeAtlasIcon(const char *icon, bool inverted)
{
    if (!filesystem || !icon || Q_strnicmp(icon, "d_", 2) || !icon[2]) return nullptr;
    static const NoticeAtlas atlas;
    const int index = atlas.sprites.Find(icon + 2);
    if (index == atlas.sprites.InvalidIndex()) return nullptr;

    const NoticeSprite &sprite = atlas.sprites[index];
    if (inverted && sprite.inverted)
        if (CHudTexture *negative = SpriteFromSheet(sprite, sprite.inverted)) return negative;
    return SpriteFromSheet(sprite, sprite.normal);
}

CHudTexture *NoticeItemIcon(const char *weapon, int attackerIndex)
{
    // The SFM event has no definition index. Only use art for an equipped
    // definition whose schema icon matches the name sent with this kill.
    if (!weapon || !*weapon || attackerIndex <= 0) return nullptr;
    CTFPlayer *player = ToTFPlayer(UTIL_PlayerByIndex(attackerIndex));
    if (!player || player->IsDormant()) return nullptr;

    for (int i = 0; i < player->WeaponCount(); ++i)
    {
        auto *source = dynamic_cast<CTFWeaponBase *>(player->GetWeapon(i));
        if (!source || source->m_iSfmDefinition < 0) continue;
        const int definition = source->m_iSfmDefinition;
        if (Q_stricmp(weapon, WeaponStringAttribute(definition, "item_iconname"))) continue;

        ItemView item{};
        CHudTexture texture;
        if (!ViewDefinition(definition, player->GetPlayerClass()->GetClassIndex(), item) ||
            !item.icon[0] || Q_strlen(item.icon) >= sizeof(texture.szTextureFile))
            return nullptr;

        CMaterialReference material;
        material.Init(item.icon, TEXTURE_GROUP_VGUI, false);
        if (!material.IsValid() || material->IsErrorMaterial()) return nullptr;
        texture.rc.right = material->GetMappingWidth();
        texture.rc.bottom = material->GetMappingHeight();
        if (texture.rc.right <= 0 || texture.rc.bottom <= 0 || texture.rc.right > 3 * texture.rc.bottom)
            return nullptr;

        // Reuse the HUD's file/rectangle cache and normal line-height scaling.
        // Never register a backpack image under a real d_ or dneg_ name.
        Q_strncpy(texture.szTextureFile, item.icon, sizeof(texture.szTextureFile));
        return HudIcons().AddUnsearchableHudIconToList(texture);
    }
    return nullptr;
}

const char *NoticeFallback(const char *weapon, int id)
{
    // object_destroyed omits weaponid on the original SFM event table.
    // Use the server's name for special attacks and for those older tables.
    const auto is = [weapon](std::initializer_list<const char *> names)
    {
        for (const char *name : names)
            if (!Q_stricmp(weapon, name)) return true;
        return false;
    };

    if (is({"deflect_sticky"})) return "d_deflect_sticky";
    if (is({"deflect_promode", "deflect_ball", "loose_cannon_reflect"})) return "d_deflect_promode";
    if (!Q_strnicmp(weapon, "deflect_", 8) || is({"rescue_ranger_reflect"})) return "d_deflect_rocket";
    if (is({"obj_sentrygun2", "obj_sentrygun3", "obj_minisentry", "wrangler_kill", "giger_counter",
            "tf_projectile_sentryrocket"})) return "d_obj_sentrygun";
    if (is({"recorder", "psapper", "snack_attack"})) return "d_obj_attachment_sapper";
    if (is({"taunt_pyro", "armageddon", "gas_blast", "dragons_fury_bonus"})) return "d_flamethrower";
    if (is({"taunt_scout", "ball", "wrap_assassin"})) return "d_bat";
    if (is({"taunt_heavy", "robot_arm_blender_kill", "robot_arm_combo_kill"})) return "d_fists";
    if (is({"taunt_spy", "guillotine"})) return "d_knife";
    if (is({"taunt_medic"})) return "d_ubersaw";
    if (is({"taunt_demoman", "sword"})) return "d_bottle";
    if (is({"taunt_sniper", "huntsman", "huntsman_burning", "huntsman_flyingburn"})) return "d_sniperrifle";
    if (is({"taunt_soldier", "taunt_soldier_lumbricus", "ullapool_caber_explosion"})) return "d_tf_projectile_pipe";
    if (is({"taunt_guitar_kill", "taunt_trickshot"})) return "d_wrench";
    if (is({"demoshield", "splendid_screen", "tide_turner", "mantreads", "rocketpack_stomp"}))
        return "d_skull_tf";
    if (is({"righteous_bison", "short_circuit"})) return "d_pistol";
    if (is({"rocketlauncher_directhit", "rocketlauncher", "airstrike", "blackbox", "liberty_launcher",
            "cow_mangler", "dumpster_device", "quake_rl"}) || id == TF_WEAPON_ROCKETLAUNCHER)
        return "d_tf_projectile_rocket";
    if (is({"loose_cannon_explosion", "loose_cannon_impact", "iron_bomber", "loch_n_load", "grenadelauncher"}) ||
        id == TF_WEAPON_GRENADELAUNCHER || id == TF_WEAPON_GRENADE_DEMOMAN) return "d_tf_projectile_pipe";
    if (is({"sticky_resistance", "quickiebomb_launcher", "pipebomblauncher"}) ||
        id == TF_WEAPON_PIPEBOMBLAUNCHER || id == TF_WEAPON_GRENADE_PIPEBOMB) return "d_tf_projectile_pipe_remote";

    // Prefer the real backing slot for multi-class weapons such as the Pan.
    switch (id)
    {
    case TF_WEAPON_BAT: return "d_bat";
    case TF_WEAPON_BOTTLE: return "d_bottle";
    case TF_WEAPON_FIREAXE: return "d_fireaxe";
    case TF_WEAPON_CLUB: return "d_club";
    case TF_WEAPON_KNIFE: return "d_knife";
    case TF_WEAPON_FISTS: return "d_fists";
    case TF_WEAPON_SHOVEL: return "d_shovel";
    case TF_WEAPON_WRENCH: return "d_wrench";
    case TF_WEAPON_BONESAW: return "d_bonesaw";
    case TF_WEAPON_SHOTGUN_PRIMARY: return "d_shotgun_primary";
    case TF_WEAPON_SHOTGUN_SOLDIER: return "d_shotgun_soldier";
    case TF_WEAPON_SHOTGUN_HWG: return "d_shotgun_hwg";
    case TF_WEAPON_SHOTGUN_PYRO: return "d_shotgun_pyro";
    case TF_WEAPON_SCATTERGUN: return "d_scattergun";
    case TF_WEAPON_SNIPERRIFLE: return "d_sniperrifle";
    case TF_WEAPON_MINIGUN: return "d_minigun";
    case TF_WEAPON_SMG: return "d_smg";
    case TF_WEAPON_SYRINGEGUN_MEDIC: return "d_syringegun_medic";
    case TF_WEAPON_FLAMETHROWER: return "d_flamethrower";
    case TF_WEAPON_FLAREGUN: return "d_flaregun";
    case TF_WEAPON_PISTOL: return "d_pistol";
    case TF_WEAPON_PISTOL_SCOUT: return "d_pistol_scout";
    case TF_WEAPON_REVOLVER: return "d_revolver";
    case TF_WEAPON_BUILDER: return "d_obj_attachment_sapper";
    case TF_WEAPON_SENTRY_BULLET:
    case TF_WEAPON_SENTRY_ROCKET: return "d_obj_sentrygun";
    }

    if (is({"soda_popper", "pep_brawlerblaster", "back_scatter", "force_a_nature"})) return "d_scattergun";
    if (is({"backburner", "phlogistinator", "rainblower", "dragons_fury", "ai_flamethrower"})) return "d_flamethrower";
    if (is({"scorch_shot", "detonator", "manmelter"})) return "d_flaregun";
    if (is({"tomislav", "natascha", "iron_curtain", "long_heatmaker", "brass_beast"})) return "d_minigun";
    if (is({"frontier_kill", "widowmaker", "pomson", "rescue_ranger", "panic_attack", "reserve_shooter",
            "family_business"})) return "d_shotgun_primary";
    if (is({"crusaders_crossbow", "blutsauger", "proto_syringe", "tf_projectile_syringe"})) return "d_syringegun_medic";
    if (is({"machina", "sydney_sleeper", "pro_rifle", "bazaar_bargain", "shooting_star", "the_classic"}))
        return "d_sniperrifle";
    if (is({"pro_smg"})) return "d_smg";
    if (is({"ambassador", "samrevolver", "diamondback", "enforcer"})) return "d_revolver";
    if (is({"the_winger", "the_capper", "maxgun", "pep_pistol"})) return "d_pistol";
    if (is({"big_earner", "sharp_dresser", "black_rose", "spy_cicle", "kunai"})) return "d_knife";
    if (is({"southern_comfort_kill", "robot_arm_kill", "wrench_jag", "eureka_effect", "wrench_golden"})) return "d_wrench";
    if (is({"solemn_vow", "amputator", "battleneedle"})) return "d_bonesaw";
    if (is({"axtinguisher", "annihilator", "back_scratcher", "lollichop", "thirddegree", "mailbox", "the_maul",
            "hot_hand", "lava_axe", "sledgehammer"})) return "d_fireaxe";
    if (is({"gloves", "gloves_running_urgently", "apocofists", "holiday_punch", "eviction_notice", "steel_fists",
            "bread_bite", "warrior_spirit"})) return "d_fists";
    if (is({"market_gardener", "disciplinary_action", "paintrain", "pickaxe"})) return "d_shovel";
    if (is({"ullapool_caber", "scotland_shard", "headtaker", "battleaxe", "persian_persuader", "claidheamohmor",
            "demokatana", "nessieclub"})) return "d_bottle";
    if (is({"bushwacka", "shahanshah", "tribalkukri"})) return "d_club";
    if (is({"atomizer", "boston_basher", "candy_cane", "scout_sword", "warfan", "sandman", "lava_bat",
            "unarmed_combat", "batsaber"})) return "d_bat";
    return nullptr;
}
}
