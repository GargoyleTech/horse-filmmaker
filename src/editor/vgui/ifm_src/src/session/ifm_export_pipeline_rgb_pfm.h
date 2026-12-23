// Isolated reconstruction of the mode-3 RGB PFM serialization in
// ifm.dll:0x102b6610. No engine, Qt, or material-system dependencies.
#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <ostream>
#include <string>

namespace ifm_rendering {
// Pixels are tightly packed 16-byte readback records in traversal order.
// The first three components must already be little-endian float bytes.
// The caller supplies a binary-mode stream and the dimensions of the buffer.
// Returns false for invalid dimensions, a short buffer, or stream failure.
inline bool WriteRgbPfm(std::ostream& out, const std::uint8_t* pixels,
                        std::size_t bytes, int width, int height) {
    if (!pixels || width <= 0 || height <= 0) return false;
    const auto w = static_cast<std::size_t>(width);
    const auto h = static_cast<std::size_t>(height);
    if (w > std::numeric_limits<std::size_t>::max() / h) return false;
    const auto count = w * h;
    if (count > bytes / 16) return false;
    // Avoid locale-dependent grouping while retaining the stock scale spelling.
    const std::string header = "PF\n" + std::to_string(width) + " " +
                               std::to_string(height) + "\n-1.000000\n";
    out.write(header.data(), static_cast<std::streamsize>(header.size()));
    for (std::size_t i = 0; i < count && out; ++i)
        out.write(reinterpret_cast<const char*>(pixels + i * 16), 12);
    return static_cast<bool>(out);
}
} // namespace ifm_rendering
