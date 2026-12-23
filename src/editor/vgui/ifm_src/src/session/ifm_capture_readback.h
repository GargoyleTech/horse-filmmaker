#pragma once

#include "render_resume_accumulation.h"
#include <cstddef>
#include <cstdint>
#include <limits>

namespace ifm_rendering {

// Frame-writer helper 0x10276c70. The width crop truncates; the height
// crop rounds to nearest before the centering offset is truncated.
inline bool GetCaptureReadRect(int captureWidth, int captureHeight,
                               int outputWidth, int outputHeight, render_resume::Rect& result) {
    if (captureWidth <= 0 || captureHeight <= 0 || outputWidth <= 0 || outputHeight <= 0)
        return false;
    const float aspect = static_cast<float>(outputWidth) / static_cast<float>(outputHeight);
    const float sourceAspect = static_cast<float>(captureWidth) / static_cast<float>(captureHeight);
    render_resume::Rect rect{0, 0, captureWidth, captureHeight};
    if (sourceAspect > aspect) {
        const float width = static_cast<float>(captureHeight) * aspect;
        if (width >= 2147483648.0f) return false;
        rect.width = static_cast<int>(width);
        rect.x = static_cast<int>(static_cast<float>(captureWidth - rect.width) * 0.5f);
    } else {
        const float height = static_cast<float>(captureWidth) / aspect + 0.5f;
        if (height >= 2147483648.0f) return false;
        rect.height = static_cast<int>(height);
        rect.y = static_cast<int>(static_cast<float>(captureHeight - rect.height) * 0.5f);
    }
    result = rect;
    return true;
}

#if defined(_M_IX86)
// The caller binds the final LDR target. GetRenderContext returns an owned
// reference in stock; IFM pairs BeginRender/EndRender around the read and
// later releases that reference. The void readback has no GPU error result.
inline bool ReadCaptureBgr888(void* materialSystem, int captureWidth, int captureHeight,
                              int outputWidth, int outputHeight, std::uint8_t* pixels,
                              std::size_t bytes) {
    render_resume::Rect source;
    if (!materialSystem || !pixels ||
        !GetCaptureReadRect(captureWidth, captureHeight, outputWidth, outputHeight, source) ||
        source.width <= 0 || source.height <= 0 ||
        outputWidth > (std::numeric_limits<int>::max)() / 3 ||
        static_cast<unsigned>(outputWidth) > bytes / 3 / static_cast<unsigned>(outputHeight))
        return false;

    using GetContext = void* (__thiscall*)(void*);
    using Render = void (__thiscall*)(void*);
    using Release = int (__thiscall*)(void*);
    using Read = void (__thiscall*)(void*, const render_resume::Rect*, const render_resume::Rect*,
                                   std::uint8_t*, int, int);
    auto materialTable = *static_cast<void***>(materialSystem);
    void* context = reinterpret_cast<GetContext>(materialTable[0x19c / 4])(materialSystem);
    if (!context) return false;
    auto table = *static_cast<void***>(context);
    const render_resume::Rect destination{0, 0, outputWidth, outputHeight};
    reinterpret_cast<Render>(table[8 / 4])(context);
    reinterpret_cast<Read>(table[0x194 / 4])(context, &source, &destination, pixels, 3, 3 * outputWidth);
    reinterpret_cast<Render>(table[0xc / 4])(context);
    reinterpret_cast<Release>(table[4 / 4])(context);
    return true;
}
#endif

} // namespace ifm_rendering
