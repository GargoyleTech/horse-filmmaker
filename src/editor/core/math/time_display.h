#pragma once
#include <cstdint>
#include <string>

namespace sfm_core::TimeDisplay {

enum Mode { Seconds, Frames, HMS, Timecode };
// FormatTime's bStripLeadingZeroes and bAlwaysShowFraction.
enum Flag { StripLeadingZeroes = 1, AlwaysShowFraction = 2 };

std::string format(int64_t ticks, double fps, int mode, bool fractional = false, int flags = 0);
std::string fromFrame(double frame, double fps, int mode, bool fractional = false);

} // namespace sfm_core::TimeDisplay
