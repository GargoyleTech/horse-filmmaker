#pragma once

// Dependency-free adaptation of the Source SDK CDmeTimeFrame arithmetic.
// Times are signed tenths of a millisecond. Callers must provide nonnegative
// duration, a nonzero finite scale for inverse conversion, and values whose
// arithmetic and rounded results fit in int32. This is not a stock ABI.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ifm_timeline {
using Time = std::int32_t;

struct TimeFrame {
    Time start = 0;
    Time duration = 0;
    Time offset = 0;
    float scale = 1.0f;

    // SDK DmeTime_t multiplication/division rounds with floor(x + 0.5f),
    // including negative half values. Preserve the float intermediates.
    static Time round_scaled(float value) {
        return static_cast<Time>(std::floor(value + 0.5f));
    }
    Time to_child(Time parent, bool clamp = true) const {
        Time relative = parent - start;
        if (clamp) relative = std::max<Time>(0, std::min(relative, duration));
        return round_scaled(static_cast<float>(relative + offset) * scale);
    }
    Time from_child(Time child, bool clamp = true) const {
        Time relative = round_scaled(static_cast<float>(child) / scale) - offset;
        if (clamp) relative = std::max<Time>(0, std::min(relative, duration));
        return relative + start;
    }
    Time to_child_duration(Time value) const {
        return round_scaled(static_cast<float>(value) * scale);
    }
    Time from_child_duration(Time value) const {
        return round_scaled(static_cast<float>(value) / scale);
    }
    void set_duration(Time value) { duration = std::max<Time>(0, value); }
    void set_end(Time end, bool change_duration) {
        if (change_duration) duration = end - start;
        else start = end - duration;
    }
};
} // namespace ifm_timeline
