#pragma once

#include "ifm_audio_transition.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <emmintrin.h>

namespace ifm_audio {

// The name (+0x14) is used by the restart filter. The sample (+0x5c) is
// passed to StartSound. Supply null for a stock invalid-string sentinel.
struct GameSound {
    const char* name;
    const char* sample;
    int pitch;
    bool static_sound;
    int channel;
    int sound_level;
    int flags;
    const float* origin;
    const float* direction;
};

struct ClipStartTime {
    std::int32_t time;
    std::int32_t clip_start;
    std::int32_t clip_offset;
    float clip_scale;
    float parent_scale;
};

inline SoundStart prepare_clip_start(const GameSound& sound, const ClipStartTime& time,
                                     float volume) {
    // The stock negative playhead offset wraps before DmeTime_t divides it.
    const std::uint32_t raw_delay = static_cast<std::uint32_t>(time.clip_start)
        - static_cast<std::uint32_t>(time.time) - static_cast<std::uint32_t>(time.clip_offset);
    std::int32_t delay;
    std::memcpy(&delay, &raw_delay, sizeof delay);
    const float divisor = time.parent_scale == 0.0f ? 1.0f : time.parent_scale;
    const float delay_float = std::floor(static_cast<float>(delay) / divisor + 0.5f);
    delay = _mm_cvttss_si32(_mm_set_ss(delay_float));

    const float pitch_scale = time.clip_scale * time.parent_scale;
    const float scaled_pitch = static_cast<float>(sound.pitch) * pitch_scale;
    const int pitch = _mm_cvttss_si32(_mm_set_ss(scaled_pitch + 0.5f));
    const float clamped = volume > 1.0f ? 1.0f : (volume < 0.0f ? 0.0f : volume);
    return {0, sound.static_sound, -1, sound.channel, sound.sample ? sound.sample : "",
            clamped, sound.sound_level, sound.origin, sound.direction, sound.flags,
            pitch, false, static_cast<float>(delay) * 0.0001f, -1};
}

// A qualified clip has already passed the type, mute and interval checks.
template<class RecordActive>
bool visit_clip_sound(void* engine, SoundAttributes& state, bool old_volume_is_float,
                      bool reset, const GameSound& sound, const ClipStartTime& time,
                      float volume, RecordActive record_active) {
    SoundStart start{};
    if (state.engine_id == 0) {
        if (reset && sound.name && std::strstr(sound.name, ".mp3"))
            return false;
        start = prepare_clip_start(sound, time, volume);
    }
    return visit_qualified_sound(engine, state, old_volume_is_float, true,
                                 start, volume, record_active);
}

} // namespace ifm_audio
