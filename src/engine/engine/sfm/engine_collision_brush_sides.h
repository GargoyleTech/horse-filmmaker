#pragma once
#include <cstdint>
namespace sfm_collision_brush_sides {
struct Lump { const std::uint8_t *data; std::uint32_t size; void *handle; };
struct Brush { std::uint32_t contents; std::uint16_t side_count, first_side; };
struct State { std::uint8_t *sides, *boxes; std::uint32_t side_count, box_count; };
enum class Error { funny_lump_size, too_many_sides, bad_texinfo };
struct Dependencies {
    void *context;
    Lump (*open_lump)(void *, std::uint32_t);
    void (*error)(void *, Error); // Sys_Error, nonreturning
    std::uint8_t *(*allocate)(void *, std::uint32_t bytes, bool clear);
    void (*close_lump)(void *, void *);
    // Called for each recognized box while brush still has its disk first-side.
    void (*build_box)(void *, std::uint8_t *box, const Brush &brush,
                      const std::uint8_t *disk_sides);
    const std::uint8_t *planes; // 20-byte records; type at byte 16
    std::uint32_t planes_address;
    const std::uint8_t *texinfo; // 72-byte records; 32-bit texdata at byte 68
    std::int32_t texinfo_count;
};
// Brushes, all referenced sides, planes and texinfo must be valid; side counts
// must be <= 32767. Allocations must be valid and nonoverlapping with inputs.
bool load(State &, Brush *brushes, std::uint32_t brush_count, const Dependencies &);
}
