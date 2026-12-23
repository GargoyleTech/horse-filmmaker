#pragma once
#include <cstdint>

namespace ifm_timeline {
// Stock GetHeadTimeInFrames helper, nearest mode (0x1097af20). Rate is the
// stored 16-bit numerator and denominator in frames per 0.1 ms tick. The
// denominator must be nonzero. Division uses C++ truncation towards zero.
inline std::int32_t nearest_frame(std::int32_t ticks, std::uint16_t numerator,
                                  std::uint16_t denominator) {
    const std::int64_t product = std::int64_t(ticks) * numerator;
    const std::int64_t adjusted = ticks < 0
        ? product - denominator / 2 + numerator
        : product + denominator / 2;
    return static_cast<std::int32_t>(adjusted / denominator);
}
} // namespace ifm_timeline
