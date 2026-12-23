#pragma once

#include <cstddef>
#include <cstdint>

// Standalone math only; these types are not stock engine ABI declarations.
namespace sfm_color {

struct Rgb {
    float r;
    float g;
    float b;
};

// Packed table layout is RGB, with red varying fastest, then green, then blue.
struct Rgb8 {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};
static_assert(sizeof(Rgb8) == 3, "Lookup entries must be three bytes");

// `table` contains 256 floats when enabled. Bits 0, 1, 2 select RGB.
// Inputs must be finite normalized values in [0, 1]. Blend is not clamped.
// Disabled operations return the input without dereferencing table.
Rgb apply_levels_or_curves(Rgb input, const float *table,
                           unsigned int channel_mask, float blend, bool enabled);

// When enabled and table is non-null, resolution is positive and table points
// to at least resolution cubed entries. That count and its offsets must fit size_t.
// Inputs must be finite normalized values in [0, 1]. Blend is not clamped.
// A null table or disabled operation returns input without reading the table.
Rgb apply_lookup(Rgb input, const Rgb8 *table, int resolution,
                 float blend, bool enabled);

} // namespace sfm_color

