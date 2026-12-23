#pragma once

#include <cstddef>
#include <cstdint>

// Logical adapter for stock Mod_LoadMarksurfaces (engine.dll 0x100e4e10).
// Pointers in these arrays are host pointers, not serialized 32-bit handles.
namespace sfm_marksurfaces {
constexpr std::size_t surface_stride = 32;
constexpr std::size_t leaf_stride = 64;
constexpr std::size_t leaf_first_offset = 52;
constexpr std::size_t leaf_count_offset = 54;
constexpr std::size_t leaf_node_count_offset = 56;

bool valid_lump_size(std::size_t bytes);

// Converts little-endian 16-bit disk indices to pointers into the stock surface
// array, and counts surfaces with neither flag 0x800 nor 0x10. Returns false
// at the first index >= surface_count; earlier temporary entries remain set.
// The caller supplies count pointer slots. Stock Host_Error does not return.
bool prepare(const std::uint8_t *disk, std::size_t count,
             std::uint8_t *surfaces, std::size_t surface_count,
             std::uint8_t **temporary, std::size_t &real_count);

// Caller allocates real_count pointer slots. Leaf ranges must refer to valid
// temporary entries, as stock assumes. Updates the three 16-bit leaf fields,
// including stock's truncation, and returns the actual number of pointers used.
std::size_t compact(std::uint8_t *leaves, std::size_t leaf_count,
                    std::uint8_t *const *temporary, std::uint8_t **output);
}
