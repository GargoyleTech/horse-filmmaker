#pragma once
#include <cstdint>
namespace sfm_world_texinfo {
struct Lump { const std::uint8_t *data; std::uint32_t size; };
struct Dependencies {
    void *context;
    void (*error_bad_size)(void *); // Host_Error, nonreturning
    std::uint8_t *(*allocate)(void *, std::uint32_t bytes);
    void (*publish)(void *, std::uint8_t *, std::uint32_t count);
    std::uint32_t (*load_material)(void *, std::uint32_t texdata_index);
    void (*negative_texdata)(void *, std::uint32_t index, std::uint32_t count);
    void (*retain_empty_material)(void *);
    std::uint32_t empty_material_address;
    bool load_textures;
};
// Caller owns the already-open helper. Buffers must be valid and nonoverlapping;
// nonnegative texdata indices must be valid for the material callback.
bool load(const Lump &, const Dependencies &);
}
