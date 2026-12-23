#pragma once
#include <cstdint>
namespace sfm_collision_texinfo {
// Collision surfaces contain 8-byte entries; texinfo contains 72-byte entries.
// Input/output buffers must be valid and nonoverlapping. If texinfo_count is
// positive, at least one surface must exist, even when surface_count is zero.
void load(std::uint8_t *surfaces, std::int32_t surface_count,
          const std::uint8_t *texinfo, std::int32_t texinfo_count);
}
