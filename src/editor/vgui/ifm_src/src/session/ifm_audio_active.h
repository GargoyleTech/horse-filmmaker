#pragma once

#include "audio_resume_think.h"
#include <cstdint>
#include <set>

namespace ifm_audio {

// Value view of the stock record at tree node +8. The owner of the graph
// supplies live DataModel handles and resolves the clip when stopping a sound.
struct ActiveSound {
    int engine_id;
    std::int32_t sound_clip;
    std::int32_t film_clip;
};

struct ActiveSoundLess {
    bool operator()(const ActiveSound& left, const ActiveSound& right) const {
        if (left.sound_clip != right.sound_clip)
            return left.sound_clip < right.sound_clip;
        return left.film_clip < right.film_clip;
    }
};

using ActiveSounds = std::multiset<ActiveSound, ActiveSoundLess>;

struct SoundThinkState {
    std::uint32_t previous_tick; // document +0x688
    bool flag_694;
    bool flag_68d;
    bool flag_68e;
    bool flag_2a8;
    float playback_speed; // +0x6a0
    std::uint32_t flag_68e_start; // +0x690
    ActiveSounds active;
};

// Compare raw x86 tick bits in signed order without overflowing signed C++.
inline bool signed_tick_less(std::uint32_t left, std::uint32_t right) {
    return (left ^ 0x80000000u) < (right ^ 0x80000000u);
}

// Implements the collection and clock portion of CMovieDoc::SoundThink.
// traverse populates this pass's collection. stop receives the old record
// so it can stop its GUID even when the original sound no longer resolves.
template<class Traverse, class Stop, class EngineFrame>
void sound_think(SoundThinkState& state, std::uint32_t current_tick,
                 Traverse traverse, Stop stop, EngineFrame engine_frame) {
    const std::uint32_t delta = current_tick - state.previous_tick;
    state.previous_tick = current_tick;
    const int direction = delta == 0 ? 0 : (signed_tick_less(delta, 0) ? -1 : 1);
    const auto decision = [&] {
        return ifm_audio_resume::decide_think({direction, state.flag_694,
            state.flag_68d, state.flag_68e, state.flag_2a8, state.playback_speed == 1.0f});
    };
    const bool reset = decision().reset_previous;
    if (reset) {
        for (const auto& entry : state.active)
            stop(entry);
        state.active.clear();
    }

    // Stock reads the traversal flags again after calling stop.
    const auto traversal = decision();
    if (!traversal.traverse)
        return;

    {
        ActiveSounds current;
        traverse(current, traversal.adjust_time_by_delta ? current_tick + delta : current_tick, reset);
        for (const auto& entry : state.active) {
            if (current.find(entry) == current.end())
                stop(entry);
        }
        state.active.swap(current);
    }

    if (state.flag_68e) {
        const auto frame = static_cast<std::uint32_t>(engine_frame());
        if (signed_tick_less(state.flag_68e_start + 2u, frame))
            state.flag_68e = false;
    }
}

} // namespace ifm_audio
