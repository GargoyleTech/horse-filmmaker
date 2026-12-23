#pragma once

#include <cstddef>
#include <cstdint>

// Dependency-injected reconstruction of stock Mod_LoadSurfedges (0x100e5090).
namespace sfm_surfedges {
constexpr std::uint32_t lump_id = 13;
constexpr std::uint32_t max_count_exclusive = 0x7d000;

struct Edge { std::uint16_t vertex[2]; };
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    const char *map_path;
    const char *load_name;
    void *handle;
};
struct MapOutput {
    std::uint16_t *vertices;
    std::uint32_t count;
};
enum class Error { funny_lump_size, bad_surfedges_count };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *context, std::uint32_t id);
    // Models stock Host_Error; expected not to return. If it does, load stops.
    void (*error)(void *context, Error error, const char *map_path,
                  std::uint32_t count);
    // The native allocator should use the name "%s [surfedges]", load_name.
    void *(*allocate)(void *context, std::size_t bytes, const char *load_name);
    // Publish pointer and count to the native world map before conversion.
    void (*publish_map)(void *context, std::uint16_t *vertices, std::uint32_t count);
    void (*delete_edges)(void *context, Edge *edges);
    void (*close_lump)(void *context, void *handle);
};

// Inputs and callbacks must be valid; each edge index after stock 32-bit byte
// offset arithmetic must refer to an available edge. Stock does not validate
// the indices or allocation.
// Output is assigned before conversion, matching stock ordering. On success
// this consumes edges and closes a non-null lump handle. Fatal-error callbacks normally do
// not return; if one does, this returns false without releasing either object.
bool load(const Dependencies &deps, Edge *edges, MapOutput &map);
}

