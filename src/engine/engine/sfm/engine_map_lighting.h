#pragma once
#include <cstdint>

namespace sfm_map_lighting {
struct Lump {
    const void *data;
    std::uint32_t size;
};
struct Dependencies {
    void *context;
    // Performs the stock allocation policy and publishes the resulting world
    // lightdata pointer; returns that same pointer, possibly null.
    void *(*allocate_and_publish)(void *, std::uint32_t size);
    void (*clear_lightdata)(void *);
};
// Reconstructs stock 0x100e35c0 after the caller has opened its chosen lump.
// Nonempty source and destination buffers must be valid and nonoverlapping.
void load(const Dependencies &deps, const Lump &lump);
}
