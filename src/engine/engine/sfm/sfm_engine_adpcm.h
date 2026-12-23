#pragma once

#include <stddef.h>
#include <stdint.h>

namespace sfm_engine {

struct AdpcmCoefficient {
    int16_t first;
    int16_t second;
};

// Decode one complete or partial Microsoft ADPCM block. frames includes the two
// header frames; output is interleaved signed 16-bit PCM. The caller owns all
// buffers and supplies the coefficient table from the WAV format extension.
// Returns false for an invalid header, predictor, buffer size, or channel count.
bool DecodeAdpcmBlock(const uint8_t* input, size_t input_bytes,
                      unsigned channels, size_t frames,
                      const AdpcmCoefficient* coefficients, size_t coefficient_count,
                      int16_t* output, size_t output_samples);

} // namespace sfm_engine
