#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace ifm_rendering {

// ifm.dll 0x102910b0. Each pass reads one tightly packed BGR888 eye and
// preserves the other half of each scanline in the caller's shared output.
// Source and destination must be disjoint. firstPass is the writer's eye
// flag: true fills the first half; false fills the second and can be sent.
inline bool CopyStereoEye(const std::uint8_t* eye, std::size_t eyeBytes,
                          std::uint8_t* output, std::size_t outputBytes,
                          int width, int height, bool firstPass, bool squashed) {
    if (!eye || !output || width <= 0 || height <= 0)
        return false;

    const std::uint64_t w = static_cast<unsigned>(width);
    const std::uint64_t pixelsToCopy = squashed ? (w + 1) / 2 : w;
    const std::uint64_t sourceStep = squashed ? 6 : 3;
    const std::uint64_t rowBytes = 3 * pixelsToCopy;
    // Stock advances the source continuously across rows. With an odd
    // squashed width it consumes one extra pixel per row. Its destination
    // skips trunc(1.5 * width) bytes, which can split a pixel as well.
    const std::uint64_t sourceStride = sourceStep * pixelsToCopy;
    const std::uint64_t halfGap = squashed ? 3 * w / 2 : 3 * w;
    const std::uint64_t destinationStride = rowBytes + halfGap;
    const std::uint64_t firstByte = firstPass ? 0 : halfGap;
    const std::uint64_t lastRow = static_cast<unsigned>(height - 1);
    // Check with division before computing any cross-row offsets.
    const std::uint64_t lastSourceEnd = sourceStride - sourceStep + 3;
    if (eyeBytes < lastSourceEnd || lastRow > (eyeBytes - lastSourceEnd) / sourceStride)
        return false;
    const std::uint64_t firstRowEnd = firstByte + rowBytes;
    if (outputBytes < firstRowEnd || lastRow > (outputBytes - firstRowEnd) / destinationStride)
        return false;

    for (int row = 0; row < height; ++row) {
        auto* dest = output + static_cast<std::size_t>(firstByte + row * destinationStride);
        const auto* src = eye + static_cast<std::size_t>(row * sourceStride);
        if (squashed) {
            for (std::size_t pixel = 0; pixel < pixelsToCopy; ++pixel)
                std::memcpy(dest + 3 * pixel, src + 6 * pixel, 3);
        } else {
            std::memcpy(dest, src, static_cast<std::size_t>(rowBytes));
        }
    }
    return true;
}

#if defined(_M_IX86)
enum class RecorderFrameResult { skipped, invalidBuffer, waitingForRightEye, submitted };

// Stock frame-writer branch at 0x102b6da3. The caller retains both buffers
// between eye passes and owns the recorder returned by IVideoServices002.
inline RecorderFrameResult SubmitRecorderFrame(int videoTarget, void* recorder,
        std::uint8_t* eye, std::size_t eyeBytes, std::uint8_t* stereo,
        std::size_t stereoBytes, int width, int height, bool leftEye,
        bool stereoscopic, bool stereoSingleFile, bool stereoSquashed) {
    if ((videoTarget != 6 && videoTarget != 7) || !recorder)
        return RecorderFrameResult::skipped;
    if (!eye || width <= 0 || height <= 0 ||
        static_cast<unsigned>(width) > eyeBytes / 3 / static_cast<unsigned>(height))
        return RecorderFrameResult::invalidBuffer;

    auto* frame = eye;
    if (stereoscopic && stereoSingleFile) {
        // The recorder reads the entire combined frame even when the
        // individual copy touches only a subset of it.
        const unsigned pixelBytes = stereoSquashed ? 3u : 6u;
        if (static_cast<unsigned>(width) > stereoBytes / pixelBytes / static_cast<unsigned>(height) ||
            !CopyStereoEye(eye, eyeBytes, stereo, stereoBytes, width, height, leftEye, stereoSquashed))
            return RecorderFrameResult::invalidBuffer;
        if (leftEye) return RecorderFrameResult::waitingForRightEye;
        frame = stereo;
    }
    using AppendVideoFrame = bool (__thiscall*)(void*, const void*, int);
    auto table = *static_cast<void***>(recorder);
    reinterpret_cast<AppendVideoFrame>(table[0x24 / sizeof(void*)])(recorder, frame, 0);
    return RecorderFrameResult::submitted;
}
#endif

} // namespace ifm_rendering
