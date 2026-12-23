#pragma once
#include <cstdint>

namespace sfm_collision_area_portals {
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    void *handle;
};
enum class Error { funny_lump_size, too_many_area_portals };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t id);
    void (*error)(void *, Error); // Sys_Error, nonreturning
    std::uint8_t *(*allocate)(void *, std::uint32_t bytes, bool clear);
    void (*publish_state_count)(void *, std::uint32_t);
    void (*publish_state_pointer)(void *, std::uint8_t *);
    void (*publish_portal_count)(void *, std::uint32_t);
    void (*publish_portal_pointer)(void *, std::uint8_t *);
    void (*close_lump)(void *, void *handle);
};
// Valid nonoverlapping input and allocations are required. If the normally
// nonreturning error callback returns, exits without helper cleanup.
bool load(const Dependencies &deps);
}
