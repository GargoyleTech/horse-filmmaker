// Isolated reconstruction of the fourth-component PFM serialization in
// ifm.dll:0x102b75c0. No engine, Qt, or material-system dependencies.
#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <ostream>
#include <string>

namespace ifm_rendering {
// Pixels must be tightly packed 16-byte records in the readback traversal
// order. Their fourth components must already be little-endian float bytes.
// Returns false for invalid dimensions, a short buffer, or a stream failure.
inline bool WriteDepthPfm(std::ostream& out, const std::uint8_t* pixels,
                          std::size_t bytes, int width, int height) {
    if (!pixels || width <= 0 || height <= 0) return false;
    const auto w = static_cast<std::size_t>(width);
    const auto h = static_cast<std::size_t>(height);
    if (w > std::numeric_limits<std::size_t>::max() / h) return false;
    const auto count = w * h;
    if (count > bytes / 16) return false;
    // to_string avoids locale-dependent grouping in the PFM header.
    const std::string header = "Pf\n" + std::to_string(width) + " " +
                               std::to_string(height) + "\n-1\n";
    out.write(header.data(), static_cast<std::streamsize>(header.size()));
    for (std::size_t i = 0; i < count && out; ++i)
        out.write(reinterpret_cast<const char*>(pixels + i * 16 + 12), 4);
    return static_cast<bool>(out);
}
} // namespace ifm_rendering
