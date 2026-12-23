#pragma once
#include <cstdint>

namespace sfm_collision_planes {
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    void *handle;
};
enum class Error { funny_lump_size, no_planes, too_many_planes };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t id);
    void (*error)(void *, Error); // Sys_Error, nonreturning
    std::uint8_t *(*allocate)(void *, std::uint32_t bytes, bool clear);
    void (*publish)(void *, std::uint8_t *, std::uint32_t count);
    void (*close_lump)(void *, void *handle);
};
// Input uses little-endian IEEE-754 floats; allocation and input must be
// valid and nonoverlapping. The allocator owns the two padding bytes per plane.
// If a normally nonreturning error callback returns, exits without cleanup.
bool load(const Dependencies &deps);
}
