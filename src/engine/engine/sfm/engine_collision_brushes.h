#pragma once
#include <cstdint>

namespace sfm_collision_brushes {
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    void *handle;
};
// Stock 32-bit collision brush layout, independent of native engine ABI.
struct Brush {
    std::uint32_t contents;
    std::uint16_t side_count;
    std::uint16_t first_side;
};
enum class Error { funny_lump_size, too_many_brushes };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t id);
    void (*error)(void *, Error); // Sys_Error, nonreturning
    Brush *(*allocate)(void *, std::uint32_t bytes, bool clear);
    void (*publish)(void *, Brush *, std::uint32_t count);
    void (*close_lump)(void *, void *handle);
};
// Source and allocation must be valid, little-endian, and nonoverlapping.
// If the normally nonreturning error callback returns, exits without cleanup.
bool load(const Dependencies &deps);
}
