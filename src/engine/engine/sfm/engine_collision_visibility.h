#pragma once
#include <cstdint>

namespace sfm_collision_visibility {
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    void *handle;
};
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t id);
    void (*publish_size)(void *, std::uint32_t);
    void (*error_too_large)(void *); // Sys_Error, nonreturning
    std::uint8_t *(*allocate)(void *, std::uint32_t bytes, bool clear);
    void (*publish_pointer)(void *, std::uint8_t *);
    void (*close_lump)(void *, void *handle);
};
// Nonzero input and output buffers must be valid and nonoverlapping.
// If the normally nonreturning error callback returns, exits without cleanup.
bool load(const Dependencies &deps);
}
