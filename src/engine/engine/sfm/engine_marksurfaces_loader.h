#pragma once

#include "engine_marksurfaces.h"

#include <cstddef>
#include <cstdint>

namespace sfm_marksurfaces {
constexpr std::uint32_t lump_id = 16;

struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    const char *map_path;
    const char *load_name;
    void *handle;
};
struct World {
    std::uint8_t *surfaces;
    std::int32_t surface_count;
    std::uint8_t *leaves;
    std::int32_t leaf_count;
};
enum class Error { funny_lump_size, bad_surface_number };
struct LoaderDependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t);
    // Models Host_Error, which does not return in stock.
    void (*error)(void *, Error, const char *map_path);
    // Both allocators return count pointer slots. Native x86 temporary array
    // allocation requests count*4 bytes, saturating to UINT32_MAX on overflow;
    // hunk allocation requests count*4 bytes with 32-bit arithmetic.
    std::uint8_t **(*allocate_temporary)(void *, std::uint32_t count);
    std::uint8_t **(*allocate_permanent)(void *, std::uint32_t count,
                                         const char *load_name);
    void (*publish_map)(void *, std::uint8_t **list, std::uint32_t count);
    void (*delete_temporary)(void *, std::uint8_t **list);
    void (*close_lump)(void *, void *handle);
};

// Buffers, callbacks, allocation results, and leaf ranges must be valid. Like
// stock, allocation uses the count of retained disk entries, and assumes leaf
// ranges do not cause more entries to be copied than that count. The permanent
// allocator should name its allocation "%s [surfacehandle]" using load_name.
// On fatal error callbacks that return, stop without cleanup, as surfedges does.
bool load(const LoaderDependencies &deps, const World &world);
}
