#pragma once
#include <cstdint>

namespace sfm_map_feature_flags {
struct Lump { const std::uint8_t *data; void *handle; };
struct Dependencies {
    void *context;
    // Returns the effective selected lump size, including external overrides.
    std::int32_t (*lump_size)(void *, std::uint32_t id);
    Lump (*open_lump)(void *, std::uint32_t id);
    void (*set_has_baked_prop_lighting)(void *, bool);
    void (*set_no_separate_hdr)(void *, bool);
    void (*close_lump)(void *, void *handle);
};
// When the effective lump size is positive stock reads a full 32-bit flags
// word without checking for at least four bytes; caller must provide it.
void check(const Dependencies &deps);
}
