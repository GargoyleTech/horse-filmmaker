#pragma once
#include <cstdint>

namespace sfm_vertex_normals {
enum class Kind { normals, indices };
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    const char *map_path;
    const char *load_name;
    void *handle;
};
struct World {
    const std::uint8_t *surfaces; // 32-byte stock records, vertex count at byte 3
    std::int32_t surface_count;
    std::uint32_t *first_normal; // one 32-bit slot per surface
};
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t);
    void (*error)(void *, const char *map_path); // Host_Error, nonreturning
    void *(*allocate)(void *, std::uint32_t bytes, const char *load_name,
                      const char *tag); // "%s [%s]"
    void (*publish_map)(void *, Kind, void *, std::uint32_t count);
    void (*close_lump)(void *, void *handle);
};
// For indices, world surface records and first_normal slots must be valid.
// Data and allocation must be valid and nonoverlapping. If error returns,
// loading stops without helper cleanup, matching the other isolated adapters.
bool load(const Dependencies &deps, Kind kind, const World &world);
}
