#include "time_display.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace sfm_core::TimeDisplay {

static std::string fixedDouble(double value, int decimals, int minWidth = 0, bool zeroPad = false) {
    char fmt[32]{};
    if (zeroPad && minWidth > 0) {
        std::snprintf(fmt, sizeof(fmt), "%%0%d.%df", minWidth, decimals);
    } else if (minWidth > 0) {
        std::snprintf(fmt, sizeof(fmt), "%%%d.%df", minWidth, decimals);
    } else {
        std::snprintf(fmt, sizeof(fmt), "%%.%df", decimals);
    }
    char buf[64]{};
    std::snprintf(buf, sizeof(buf), fmt, value);
    return buf;
}

static std::string padInt(uint64_t value, int width) {
    char fmt[16]{};
    std::snprintf(fmt, sizeof(fmt), "%%0%dllu", width);
    char buf[64]{};
    std::snprintf(buf, sizeof(buf), fmt, static_cast<unsigned long long>(value));
    return buf;
}

std::string format(int64_t ticks, double fps, int mode, bool fractional, int flags) {
    if (!(fps > 0) || !std::isfinite(fps)) fps = 24.0;
    const uint64_t magnitude = ticks < 0 ? (uint64_t(0) - uint64_t(ticks)) : uint64_t(ticks);
    auto signedText = [&](std::string text, bool zero) -> std::string {
        return (ticks < 0 && !zero) ? ("-" + text) : text;
    };
    if (mode == Seconds) {
        std::string text = fixedDouble(double(magnitude) / 10000.0, 3);
        return signedText(text, text == "0.000");
    }
    auto hasFraction = [&](double f) {
        return fractional && std::abs(f - double(std::llround(f))) > fps * .0001 + 1e-9;
    };
    const bool always = fractional && (flags & AlwaysShowFraction);
    if (mode == Frames) {
        const double f = double(magnitude) * fps / 10000.0;
        if (always || hasFraction(f)) {
            std::string text = fixedDouble(f, 2);
            return signedText(text, text == "0.00");
        }
        // "%02.0f" counts the sign in the field width: -3 stays "-3".
        const int64_t whole = std::llround(f);
        if (ticks < 0 && whole) return "-" + std::to_string(whole);
        return padInt(uint64_t(whole), fractional ? 2 : 1);
    }
    uint64_t seconds = magnitude / 10000;
    std::string tail;
    bool zero = false;
    if (mode == HMS) {
        tail = "." + padInt((magnitude / 10) % 1000, 3);
        zero = magnitude < 10;
    } else {
        const double f = double(magnitude % 10000) * fps / 10000.0;
        if ((always || hasFraction(f)) && std::llround(f * 100.0) < std::llround(fps * 100.0)) {
            // bAlwaysShowFraction uses "%05.02f", so whole frames read "03.00".
            tail = ":" + (always ? fixedDouble(f, 2, 5, true) : fixedDouble(f, 2));
            zero = !seconds && std::llround(f * 100.0) == 0;
        } else {
            int frame = int(std::llround(f));
            if (frame >= std::max(1, int(std::llround(fps)))) {
                ++seconds;
                frame = 0;
            }
            tail = always ? (":" + fixedDouble(double(frame), 2, 5, true))
                          : (":" + padInt(uint64_t(frame), 2));
            zero = !seconds && !frame;
        }
    }
    std::string clock = padInt(seconds / 3600, 2) + ":" +
                        padInt((seconds / 60) % 60, 2) + ":" +
                        padInt(seconds % 60, 2);
    // FormatTime drops "00:" or "00:00:" when there are no hours.
    if ((flags & StripLeadingZeroes) && seconds < 3600) {
        clock.erase(0, seconds >= 60 ? 3 : 6);
    }
    return signedText(clock + tail, zero);
}

std::string fromFrame(double frame, double fps, int mode, bool fractional) {
    if (!(fps > 0) || !std::isfinite(fps)) fps = 24.0;
    return format(std::llround(frame * 10000.0 / fps), fps, mode, fractional);
}

} // namespace sfm_core::TimeDisplay
