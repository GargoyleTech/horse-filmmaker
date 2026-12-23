#pragma once
#include <cstdint>

namespace sfm_engine_compression {
// These functions require a readable complete stock header when input is non-null.
std::uint32_t lzss_actual_size(const std::uint8_t *input);
std::uint32_t lzma_actual_size(const std::uint8_t *input);
// Stock decoder: caller must supply a valid complete compressed stream and a
// sufficiently large output buffer, including valid back-reference history.
std::uint32_t lzss_uncompress(const std::uint8_t *input, std::uint8_t *output);
// Stock compressor: input_length must fit in a signed int, window_size must be
// a positive power of two no larger than 4096 for representable distances,
// and output must hold input_length bytes. Returns null on failure, possibly
// after writing. Scratch storage is allocated here.
std::uint8_t *lzss_compress_no_alloc(const std::uint8_t *input, std::uint32_t input_length,
                                     std::uint8_t *output, std::uint32_t *output_size,
                                     std::uint32_t window_size = 4096);
}
