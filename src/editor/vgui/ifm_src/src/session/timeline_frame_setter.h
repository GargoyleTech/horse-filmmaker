#pragma once
#include <cmath>
#include <cstdint>

namespace ifm_timeline_setter {
// Win32 stock SetHeadTimeInFrames arithmetic for an already classified rate.
// Preconditions: N,D > 0, finite intermediate seconds, and the rounded tick
// result is representable in int32. Assumes default IEEE round-to-nearest FP
// environment. Does not model frame-rate classification or document state.
inline float frames_per_second(std::uint16_t numerator, std::uint16_t denominator) {
    return static_cast<float>((10000.0 * numerator) / denominator);
}
inline std::int32_t seconds_to_ticks(float seconds) {
    // Explicit stores preserve the stock SSE scalar-float rounding points.
    volatile float product = seconds * 10000.0f;
    volatile float biased = product + 0.5f;
    return static_cast<std::int32_t>(std::floor(biased));
}
inline std::int32_t frame_to_ticks(std::int32_t frame, std::uint16_t numerator,
                                   std::uint16_t denominator) {
    const float fps = frames_per_second(numerator, denominator);
    volatile float frameFloat = static_cast<float>(frame);
    volatile float seconds = frameFloat / fps;
    return seconds_to_ticks(seconds);
}
}
