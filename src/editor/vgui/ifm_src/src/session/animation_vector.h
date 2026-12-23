#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

// A restricted, independent vector-layer evaluator. Stock ifm.dll SHA-256:
// 12504c248047e181d31a8500fb6693d1a2d3c805e841fc2227e41aa4e2d2b47e
// Preferred image base 0x10000000. Vector layer factory registration at
// 0x10a6d2a0, factory 0x10eb327c, creator 0x105b7a40, constructor
// 0x105b7270, vtable 0x10b9211c. Vtable slot +0x84 = 0x10578fe0,
// which calls the vector layer evaluator 0x1054f560. Its no-curve branch
// finds the last key <= time (0x105166e0), holds the first/last key at the
// ends, obtains a float fraction using 0x1097b780, then computes each
// component as (1-f)*left + f*right at 0x1054f6f6..0x1054f755.
//
// This operates on already-extracted, uncompressed arrays in native time
// ticks. It deliberately does not read DataModel attributes, select a layer,
// interpret a log default, resolve clip time, or support curve info. Caller
// must establish that the owner log has no curve info; an empty curvetypes
// array alone does not prove that. Compressed layers and empty layers are
// outside this slice. Stock execution has not been compared at runtime.
namespace sfm_animation_vector {
struct Vec3 { float x, y, z; };

inline bool Evaluate(const std::int32_t* times, const Vec3* values,
                     std::size_t count, std::int32_t time, Vec3& out) {
    if (!times || !values || count == 0) return false;
    for (std::size_t i = 1; i < count; ++i) {
        if (times[i] < times[i - 1]) return false;
    }
    if (time < times[0]) { out = values[0]; return true; }
    std::size_t i = 0;
    while (i + 1 < count && time >= times[i + 1]) ++i;
    if (i + 1 == count) { out = values[i]; return true; }
    const std::int64_t duration = static_cast<std::int64_t>(times[i + 1]) - times[i];
    const std::int64_t elapsed = static_cast<std::int64_t>(time) - times[i];
    // Stock subtracts signed 32-bit times. Reject inputs outside that domain.
    if (duration <= 0 || duration > (std::numeric_limits<std::int32_t>::max)()) return false;
    const float f = static_cast<float>(elapsed) / static_cast<float>(duration);
    const float inv = 1.0f - f;
    out = {inv * values[i].x + f * values[i + 1].x,
           inv * values[i].y + f * values[i + 1].y,
           inv * values[i].z + f * values[i + 1].z};
    return true;
}
} // namespace sfm_animation_vector
