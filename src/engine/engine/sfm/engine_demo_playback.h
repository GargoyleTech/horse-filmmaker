#pragma once

#include <cstdint>
#include <string>

// Behavioral slice of SFM's local CDemoPlayer. This is not its binary layout
// or a DEM reader. The host must maintain the clock, loaded state and filename.
namespace sfm_demo_playback {
struct State {
    std::string filename;
    std::int32_t start_tick = 0;
    std::int32_t total_ticks = 0;
    std::int32_t skip_tick = -1;
    std::int32_t pause_gate = -1;
    float time_scale = 1.0f;
    float pause_until = 0.0f;
    bool playing = false;
    bool paused = false;
    bool time_demo = false;
};

using Restart = void (*)(void *context, const char *filename, bool time_demo);

std::int32_t playback_tick(const State &state, std::int32_t engine_tick);
bool is_skipping(const State &state);
bool is_playback_paused(const State &state);
void pause(State &state, float seconds, double platform_time);
void resume(State &state);
// Backward seeking invokes restart with a stable filename before setting the
// skip target. The required callback is responsible for actual playback startup.
void skip_to_tick(State &state, std::int32_t engine_tick, std::int32_t tick,
                  bool relative, bool pause_after, Restart restart, void *context);
}

