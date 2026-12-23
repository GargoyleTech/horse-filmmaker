#pragma once

#include <cstddef>
#include <cstdint>

// The record conversion within stock Mod_LoadLeafWaterData (engine.dll
// 0x100e4b90). This is an adapter, not the original engine entry point.
namespace sfm_leaf_water {
constexpr std::size_t record_size = 12;
constexpr std::size_t stock_leaf_size = 64;
constexpr std::size_t stock_leaf_water_id_offset = 50;

bool valid_lump_size(std::size_t size);

// Input and output hold count 12-byte records. Stock leaf records have a signed
// 16-bit water ID at offset 50 and a stride of 64. For count == 1, the first
// nonnegative ID supplies the low 16 bits of its index. For other counts no
// leaf data is read. Buffers must be valid and non-overlapping.
void convert(const std::uint8_t *input, std::size_t count,
             const std::uint8_t *leaves, std::size_t leaf_count,
             std::uint8_t *output);
}
