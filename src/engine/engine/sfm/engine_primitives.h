#pragma once

#include <cstdint>

// Isolated logical adapters for stock primitive lump loaders, not native ABI.
namespace sfm_primitives {
enum class Kind { primitives, vertices, indices };
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    const char *map_path;
    const char *load_name;
    void *handle;
};
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t id);
    // Models the nonreturning Host_Error; kind identifies the stock message.
    void (*error)(void *, Kind, const char *map_path);
    // Native allocation name is "%s [%s]", load_name, allocation_tag.
    void *(*allocate)(void *, std::uint32_t bytes, const char *load_name,
                      const char *allocation_tag);
    void (*publish_map)(void *, Kind, void *data, std::uint32_t count);
    void (*close_lump)(void *, void *handle);
};
// Native x86 allocation byte arithmetic wraps at 32 bits. Caller supplies valid
// nonoverlapping input/output, callbacks and successful allocations, and sizes
// for which that allocation is large enough for every converted record.
// If error unexpectedly returns, this returns false without closing the lump.
bool load(const Dependencies &deps, Kind kind);
}
