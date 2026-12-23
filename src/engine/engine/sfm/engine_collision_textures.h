#pragma once
#include <cstdint>
namespace sfm_collision_textures {
struct Lump { const std::uint8_t *data; std::uint32_t size; void *handle; };
struct Allocation { std::uint8_t *data; std::uint32_t stock_address; };
struct State { std::uint8_t *surfaces; std::uint32_t count; Allocation names; };
enum class Error { funny_table_size, funny_texture_size, no_textures, too_many_textures };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t);
    void (*error)(void *, Error); // Sys_Error, nonreturning
    Allocation (*allocate_surfaces)(void *, std::uint32_t bytes, bool clear);
    Allocation (*allocate_names)(void *, std::uint32_t bytes);
    // Performs stock FindMaterial, error-material check, FindVar and, if found,
    // GetStringValue/GetSurfaceIndex. Returns zero when no property is found.
    std::uint16_t (*surface_property)(void *, const char *name);
    void (*close_lump)(void *, void *handle);
};
// All indices, offsets and NUL-terminated names must designate valid input
// and copied name buffers. Buffers must be valid and nonoverlapping.
bool load(State &, const Dependencies &);
}
