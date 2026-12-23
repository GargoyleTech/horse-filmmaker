#pragma once

#include "filesystem.h"
#include "particles/particles.h"
#include "tier0/icommandline.h"
#include "tier1/strtools.h"

// The x64 particle library preserves existing definitions, including children.
// A normal ReadParticleConfigFile would delete matching SFM definitions.
extern bool ImportMovieParticleFile(const char *file);

namespace SfmTf
{
inline void LoadWeaponParticles(const CUtlVector<CUtlString> *manifest = nullptr)
{
    // Load in every editor mode: CParticleMgr::Init always parses the manifests now,
    // and the server must register these names for networking either way.
    if (!g_pFullFileSystem) return;

    // Only supplement packs omitted by the movie manifest. Never use the '!'
    // prefix here. The normal weapon precaches register individual network names.
    static const struct
    {
        const char *file;
        const char *effects[5];
    } packs[] = {
#ifdef CLIENT_DLL
        // w_cannonball.mdl requests fuse_sparks directly. The server already
        // precaches model events and doesn't need to import the Halloween pack.
        { "particles/halloween.pcf", { "fuse_sparks" } },
        { "particles/items_demo.pcf", { "loose_cannon_sparks", "loose_cannon_buildup_smoke3" } },
#endif
        { "particles/firstperson_weapon_fx.pcf", { "critgun_weaponmodel_red", "critgun_weaponmodel_blu" } },
        { "particles/soldierbuff.pcf", { "soldierbuff_red_soldier", "soldierbuff_blue_soldier" } },
        { "particles/rocketpack.pcf", { "rocketpack_exhaust", "rocketpack_exhaust_launch" } },
        { "particles/items_engineer.pcf", { "repair_claw_heal_red", "repair_claw_heal_blue" } },
        { "particles/xms.pcf", { "xms_ornament_glitter", "xms_ornament_smash_red", "xms_ornament_smash_blue" } },
        { "particles/class_fx.pcf", { "heavy_ring_of_fire" } },
        { "particles/drg_pyro.pcf", { "drg_manmelter_projectile", "drg_manmelter_impact",
            "drg_manmelter_vacuum_flames", "drg_phlo_stream", "drg_phlo_stream_crit" } },
        { "particles/explosion_high.pcf", { "ExplosionCore_MidAir_Flare" } }
    };

    for (const auto &pack : packs)
    {
        bool listed = false;
        for (int i = 0; manifest && i < manifest->Count(); ++i)
        {
            const char *entry = (*manifest)[i].String();
            char path[MAX_PATH];
            Q_strncpy(path, *entry == '!' ? entry + 1 : entry, sizeof(path));
            Q_FixSlashes(path, '/');
            if (!Q_stricmp(path, pack.file))
            {
                listed = true;
                break;
            }
        }
        if (listed) continue;

        for (const char *name : pack.effects)
        {
            if (!name) break;
            if (g_pParticleSystemMgr->FindParticleSystem(name)) continue;
            if (g_pFullFileSystem->FileExists(pack.file, "GAME"))
                ImportMovieParticleFile(pack.file);
            break;
        }
    }
}
}
