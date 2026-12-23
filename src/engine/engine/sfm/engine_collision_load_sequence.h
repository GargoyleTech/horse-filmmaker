#pragma once
#include <cstdint>
namespace sfm_collision_load_sequence {
enum class Stage { textures, texinfo, leafs, leaf_brushes, planes, brushes,
    brush_sides, submodels, nodes, areas, area_portals, visibility,
    entity_string, physics, displacement };
struct Dependencies {
    void *context;
    // Must perform the stock bounded copy into the collision map name field.
    void (*copy_path)(void *, const char *path, std::uint32_t capacity);
    void (*timestamp)(void *, const char *message);
    // Runs the stage against the same collision state and texinfo arguments.
    // Stock stages report fatal errors through their own nonreturning handlers.
    void (*run_stage)(void *, Stage, const void *texinfo, std::int32_t texinfo_count);
};
bool load(const char *path, const void *texinfo, std::int32_t texinfo_count,
          const Dependencies &deps);
}
