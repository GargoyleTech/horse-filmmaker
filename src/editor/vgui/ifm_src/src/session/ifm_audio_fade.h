#pragma once

#include <cstdint>

// Isolated reconstruction of the ordinary, finite-input path in stock
// CDmeSoundClip::GetVolumeFade (ifm.dll 0x104bbd90). Times are integer ticks.
// Caller must ensure each of start + duration, start + fade_in,
// end - fade_out, t - start and end - t fits in signed 32 bits, and that
// each fade divisor is nonzero whenever its respective branch is taken.
// This function assumes the time frame remains unchanged during the call.
// It does not clamp the result. It has not been compared to stock at runtime;
// floating-point rounding can differ from the original x87 implementation.
namespace ifm_audio {
inline float volume_fade(std::int32_t start, std::int32_t duration,
                         std::int32_t fade_in, std::int32_t fade_out,
                         std::int32_t t) {
    const std::int32_t end = start + duration;
    float fade = 1.0f;
    if (t < start + fade_in) {
        fade = static_cast<float>(t - start) / static_cast<float>(fade_in);
    }
    if (t > end - fade_out) {
        const float out = static_cast<float>(end - t) / static_cast<float>(fade_out);
        if (out <= fade) {
            fade = out;
        }
    }
    return fade;
}
} // namespace ifm_audio
