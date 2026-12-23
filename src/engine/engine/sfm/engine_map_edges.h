#pragma once
#include "engine_surfedges.h"
#include <cstdint>

namespace sfm_map_edges {
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    const char *map_path;
    void *handle; // null when the helper owns no separately releasable data
};
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t id);
    void (*error)(void *, const char *map_path); // nonreturning Host_Error
    // Native new[] allocation, later consumed/deleted by Mod_LoadSurfedges.
    sfm_surfedges::Edge *(*allocate_edges)(void *, std::uint32_t bytes);
    void (*close_lump)(void *, void *handle);
};
// Input and allocation must be valid and nonoverlapping. The output pointer
// changes only on success; ownership passes to the caller. If Host_Error's
// injected callback returns, this exits false without helper cleanup.
bool load(const Dependencies &deps, sfm_surfedges::Edge *&edges);
}
