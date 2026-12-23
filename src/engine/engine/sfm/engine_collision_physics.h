#pragma once
#include <cstdint>

namespace sfm_collision_physics {
struct Lump {
    const std::uint8_t *data;
    std::uint32_t size;
    void *handle;
};
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t id);
    // Receives the encoded 32-bit address of cmodel.vcollisionData, solid count,
    // payload, combined payload length, and the stock final zero argument.
    void (*vcollide_load)(void *, std::uint32_t, std::uint32_t,
                          const std::uint8_t *, std::uint32_t, std::uint32_t);
    void (*close_lump)(void *, void *handle);
    std::uint32_t models_base_address;
};
// For nonempty input, every header stock would read (including a sentinel at
// exactly size) and every payload supplied to the callback must be accessible.
// Lump size, key sizes, positive data sizes, their sums, and cursor offsets must
// remain in the nonnegative signed 32-bit range. A nonpositive data size ends
// the sequence and may use any signed 32-bit representation.
void load(const Dependencies &deps);
}
