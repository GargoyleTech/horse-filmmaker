#pragma once

#include <stddef.h>
#include <stdint.h>

namespace sfm_engine {

// Observed x86 storage only. This projection is not a complete source class
// and does not construct or own an audio source or its virtual tables.
struct WaveStreamSecondary {
    uint32_t vtable;
};
struct WaveSourceProjection {
    uint8_t unknown00[4];
    int32_t bits;                  // +0x04
    uint8_t unknown08[4];
    int32_t channels;              // +0x0c
    int32_t format;                // +0x10
    uint8_t unknown14[4];
    int32_t loop_start;            // +0x18
    int32_t sample_count;          // +0x1c
    uint8_t unknown20[0x28];
    uint16_t loop_block;           // +0x48
    uint16_t leading_samples;      // +0x4a
    uint16_t trailing_samples;     // +0x4c
    uint16_t quality;              // +0x4e
    uint8_t unknown50[8];
    WaveStreamSecondary stream;    // +0x58
};

// Input is the secondary subobject, not the primary source pointer. These are
// ordinary functions, not drop-in thiscall vtable entries. Valid source state,
// sample positions, and a sufficiently large sample buffer are caller duties.
int32_t WaveStreamLoopPosition(const WaveStreamSecondary* stream, int32_t position);
void WaveStreamConvertSamples(const WaveStreamSecondary* stream, uint8_t* data, int32_t sample_count);
int32_t WaveStreamLoopingInfo(const WaveStreamSecondary* stream, int32_t* loop_block,
                              int32_t* leading_samples, int32_t* trailing_samples);
int32_t WaveSourceQuality(const WaveSourceProjection* source);

} // namespace sfm_engine
