#pragma once
#include <cstdint>
namespace sfm_collision_leafs {
struct Lump { const std::uint8_t *data; std::uint32_t size, version; void *handle; };
struct State {
    std::uint8_t *leafs;
    std::uint32_t count, empty_leaf, solid_leaf, clusters, all_contents;
};
enum class Error { funny_lump_size, no_leafs, too_many_leafs, leaf_zero_not_solid, unknown_version };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t);
    void (*error)(void *, Error); // Sys_Error or Error, normally nonreturning
    std::uint8_t *(*allocate)(void *, std::uint32_t, bool clear);
    void (*close_lump)(void *, void *);
};
// The state is an adapter, not the stock structure layout. Buffers must be
// valid and nonoverlapping. Normally nonreturning errors stop the conversion.
bool load(State &state, const Dependencies &deps);
}
