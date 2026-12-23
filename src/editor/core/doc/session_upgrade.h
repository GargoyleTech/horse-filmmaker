#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sfm_core {

// Normalize a session mapname (strip leading maps/ and trailing .bsp, normalize slashes).
std::string normalizeLevelName(std::string_view raw);

// Validate binary 5 sfm_session 20 DMX bytes. Returns empty string on success, else error message.
std::string validateSessionBytes(const uint8_t *data, size_t size, std::string &outMap);

// Upgrade non-canonical encodings and older sfm_session revisions (1..20) via sfm_session_convert.exe.
// Returns empty string on success, else error message. Sets converted=true if transformed.
std::string upgradeSessionBytes(std::vector<uint8_t> &bytes, bool &converted);

} // namespace sfm_core
