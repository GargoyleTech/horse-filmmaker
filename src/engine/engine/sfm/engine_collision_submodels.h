#pragma once
#include <cstdint>

namespace sfm_collision_submodels {
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    void *handle;
};
enum class Error { funny_lump_size, no_models, too_many_models };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t id);
    void (*error)(void *, Error); // Sys_Error, nonreturning
    std::uint8_t *(*allocate)(void *, std::uint32_t bytes, bool clear);
    void (*publish)(void *, std::uint8_t *, std::uint32_t count);
    void (*close_lump)(void *, void *handle);
};
// Little-endian IEEE-754 floats; source and allocation valid and nonoverlapping.
// On an unexpectedly returning error callback, exits without helper cleanup.
bool load(const Dependencies &deps);
}
