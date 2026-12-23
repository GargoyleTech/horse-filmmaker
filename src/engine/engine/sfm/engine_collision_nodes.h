#pragma once
#include <cstdint>

namespace sfm_collision_nodes {
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    void *handle;
};
// Encoded 32-bit stock addresses and children, independent of host pointer size.
struct Node {
    std::uint32_t plane_address;
    std::uint32_t children[2];
};
enum class Error { funny_lump_size, no_nodes, too_many_nodes };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t id);
    void (*error)(void *, Error); // Sys_Error, nonreturning
    Node *(*allocate)(void *, std::uint32_t bytes, bool clear);
    void (*publish)(void *, Node *, std::uint32_t count); // nodes, count, root
    void (*close_lump)(void *, void *handle);
    std::uint32_t plane_base_address;
};
// Source and allocation must be valid and nonoverlapping. The allocation must
// accommodate count + 6 nodes. If error returns, exits without helper cleanup.
bool load(const Dependencies &deps);
}
