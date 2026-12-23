#pragma once
#include <cstdint>
namespace sfm_world_submodels {
struct Lump { const std::uint8_t *data; std::uint32_t size; void *handle; };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t);
    void (*error_bad_size)(void *); // Host_Error, nonreturning
    void (*clear_vector_count)(void *);
    std::uint8_t *(*resize_vector)(void *, std::uint32_t count);
    void (*publish_count)(void *, std::uint32_t count);
    void (*close_lump)(void *, void *);
};
// 48-byte little-endian disk records, 52-byte output records. Buffers must be
// valid and nonoverlapping. Uses IEEE-754 floats and host floating arithmetic.
bool load(const Dependencies &deps);
}
