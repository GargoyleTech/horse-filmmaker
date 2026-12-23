#pragma once

#include <cstddef>
#include <cstdint>

// Offline parsing of the fixed stock JSAV prefix only. This is not a stock
// interface, a save-file loader, or a validator of subsequent data.
namespace sfm_save_header {

constexpr std::uint32_t stock_version = 0x73u;
constexpr std::size_t prefix_size = 20u;

struct Header {
    std::uint32_t version;
    std::uint32_t data_size_word;
    std::uint32_t token_count_word;
    std::uint32_t token_bytes_word;
};

enum class Result {
    ok,
    truncated,
    invalid_magic,
    unsupported_version,
};

// Reads but never modifies data. On failure, output remains unchanged.
// Size/count words are returned raw: their validity and the availability of
// the token/data payload are deliberately not established by this function.
Result parse_stock_prefix(const std::uint8_t *data, std::size_t length, Header &output);

} // namespace sfm_save_header
