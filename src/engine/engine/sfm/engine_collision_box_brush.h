#pragma once
#include <cstdint>
namespace sfm_collision_box_brush {
// Reconstructs the stock 48-byte box in place; untouched bytes retain their
// prior contents. Six disk sides beginning at first_side must be readable.
// Plane types must be 0..2; all referenced planes and nonnegative texinfo
// indices must be valid. Buffers must not overlap. Little-endian IEEE-754.
void extract(std::uint8_t *box, std::uint16_t first_side,
             const std::uint8_t *disk_sides, const std::uint8_t *planes,
             const std::uint8_t *texinfo);
}
