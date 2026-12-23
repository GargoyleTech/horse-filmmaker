#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

// Restricted stock ifm.dll 0x104bca70 composition: nonempty, ordered
// outermost-to-innermost frames, finite positive scales, nonnegative durations,
// valid signed tick intermediates. This is arithmetic only, not clip discovery
// or stock DataModel ABI. See animation_compose_stock_probe/README.md.
namespace sfm_animation_compose {
struct Frame { std::int32_t start, duration, offset; float scale; };
struct Result { std::int32_t start, duration, offset; double scale; };
inline bool Signed(std::int64_t v, std::int32_t& out) {
    if (v < (std::numeric_limits<std::int32_t>::min)() || v > (std::numeric_limits<std::int32_t>::max)()) return false;
    out = static_cast<std::int32_t>(v); return true;
}
inline bool Divide(std::int32_t value, float scale, std::int32_t& out) {
    // Stock DmeTime_t division performs float division and floor(x + .5f).
    float divided = static_cast<float>(value) / scale;
    float rounded = std::floor(divided + 0.5f);
    if (!std::isfinite(rounded) || static_cast<double>(rounded) < -2147483648.0 || static_cast<double>(rounded) >= 2147483648.0) return false;
    out = static_cast<std::int32_t>(rounded); return true;
}
inline bool Compose(const Frame* frames, std::size_t count, Result& out) {
    if (!frames || !count) return false;
    for (std::size_t i=0;i<count;++i)
        if (frames[i].duration < 0 || !std::isfinite(frames[i].scale) || frames[i].scale <= 0) return false;
    const Frame& last=frames[count-1];
    Result p{last.start,last.duration,last.offset,last.scale};
    for (std::size_t i=count-1;i>0;) {
        const Frame& f=frames[--i];
        std::int32_t ds, dOffset, dDuration, childStart, childEnd, frameEnd, newOffset, newDuration;
        if (!Divide(p.start,f.scale,ds) || !Divide(p.offset,f.scale,dOffset) || !Divide(p.duration,f.scale,dDuration) ||
            !Signed(static_cast<std::int64_t>(ds)-f.offset,ds) || !Signed(static_cast<std::int64_t>(ds)+f.start,childStart) ||
            !Signed(static_cast<std::int64_t>(childStart)+dDuration,childEnd) || !Signed(static_cast<std::int64_t>(f.start)+f.duration,frameEnd)) return false;
        const std::int32_t newStart=(std::max)(childStart,f.start);
        if (!Signed(static_cast<std::int64_t>(newStart)-childStart,newOffset) ||
            !Signed(static_cast<std::int64_t>(dOffset)+newOffset,newOffset) ||
            !Signed(static_cast<std::int64_t>((std::min)(childEnd,frameEnd))-newStart,newDuration)) return false;
        p.start=newStart; p.offset=newOffset; p.duration=(std::max)(0,newDuration);
        p.scale=static_cast<double>(f.scale)*p.scale;
        if (!std::isfinite(p.scale)) return false;
    }
    out=p; return true;
}
}
