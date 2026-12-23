#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace sfm::migration_v19 {

// Restricted implementation of stock IFM 0x10a42030. Inputs must describe
// finite values and equally sized, nonempty time arrays. Values are scanned in
// original order, including duplicates and nonmonotonic sequences.
// Returns false for unsupported input; the caller must not commit a migration.
// Times and the target are DataModel ticks (1/10000 second).
inline bool InverseTime(std::int32_t targetTicks, const float* values,
                        const std::int32_t* times, std::size_t count,
                        std::int32_t& result) {
    if (!values || !times || !count) return false;
    for (std::size_t i = 0; i < count; ++i) {
        if (!std::isfinite(values[i])) return false;
    }
    const float target = static_cast<float>(targetTicks) * 0.0001f;
    for (std::size_t i = 0; i < count; ++i) {
        if (values[i] > target) {
            if (!i) { result = times[0]; return true; }
            const float numerator = target - values[i - 1];
            const float denominator = values[i] - values[i - 1];
            if (!std::isfinite(numerator) || !std::isfinite(denominator)) return false;
            const float fraction = numerator / denominator;
            const float complement = 1.0f - fraction;
            const double interpolated = static_cast<double>(complement) * times[i - 1]
                                      + static_cast<double>(fraction) * times[i];
            if (!std::isfinite(interpolated) ||
                interpolated < std::numeric_limits<std::int32_t>::min() ||
                interpolated > std::numeric_limits<std::int32_t>::max()) return false;
            result = static_cast<std::int32_t>(interpolated);
            return true;
        }
    }
    result = times[count - 1];
    return true;
}

} // namespace sfm::migration_v19
