#pragma once
#include <cstdint>
namespace ifm_audio {
// Returns raw DmeTime tick bits from a resolved timeframe. Stock uses x86
// 32-bit addition; unsigned arithmetic preserves its wraparound bit pattern.
inline std::uint32_t clip_end_ticks(bool has_timeframe, std::uint32_t start_ticks,
                                    std::uint32_t duration_ticks) {
    return has_timeframe ? start_ticks + duration_ticks : 0u;
}
}
