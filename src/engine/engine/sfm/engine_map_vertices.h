#pragma once
#include <cstdint>

namespace sfm_map_vertices {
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
    void (*error)(void *, const char *map_path); // nonreturning Host_Error
    // Native name is "%s [vertexes]", load_name.
    void *(*allocate)(void *, std::uint32_t bytes, const char *load_name);
    void (*publish_map)(void *, void *vertices, std::uint32_t count);
    void (*close_lump)(void *, void *handle);
};
// Allocation, lump buffer and callbacks must be valid and nonoverlapping.
// If the fatal error callback returns, return false without helper cleanup.
bool load(const Dependencies &deps);
}
