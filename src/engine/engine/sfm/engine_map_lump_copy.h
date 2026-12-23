#pragma once
#include <cstdint>

namespace sfm_map_lump_copy {
struct Lump {
    const std::uint8_t *data;
    std::int32_t size;
    void *handle;
};
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::int32_t id);
    // Stock Host_Error("Mod_LoadLump: funny lump size in %s", model_path).
    // This callback is expected not to return.
    void (*error)(void *, const char *model_path);
    void *(*allocate)(void *, std::int32_t bytes, const char *allocation_name);
    void (*close_lump)(void *, void *handle);
};
// A logical adapter for stock 0x100e4050, not the native ABI. element_size
// must be positive, the lump size nonnegative, and the allocated buffer valid
// and nonoverlapping with lump data. Writes count before allocating, and data
// before copying, just like stock. On a returning fatal callback, no cleanup.
bool load(const Dependencies &deps, const char *model_path, std::int32_t lump_id,
          const char *allocation_name, std::int32_t element_size,
          void *&data, std::int32_t &count);
}
