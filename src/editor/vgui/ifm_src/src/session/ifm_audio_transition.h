#pragma once
#include "ifm_audio_engine_abi.h"

// Bounded transition slice for one already-qualified sound element. Caller
// supplies fully prepared StartSound arguments, the computed update volume,
// valid mutable attributes, and the stock collection insertion operation.
// It does not select clips, compute start parameters, or model notifications.
namespace ifm_audio {
struct SoundAttributes { int engine_id; float old_volume; };

template<class RecordActive>
inline bool visit_qualified_sound(void* engine, SoundAttributes& state,
                                  bool old_volume_is_float, bool allow_start,
                                  const SoundStart& start, float update_volume,
                                  RecordActive record_active) {
    if (state.engine_id == 0) {
        if (!allow_start) return false;
        const int id = start_sound(engine, start);
        record_active(id); // stock collects before storing the attributes
        state.engine_id = id;
        state.old_volume = update_volume;
    } else {
        const int id = state.engine_id;
        if (old_volume_is_float && update_volume != state.old_volume) {
            set_volume(engine, id, update_volume);
            state.old_volume = update_volume;
        }
        record_active(id);
    }
    return true;
}
// Call only for an old active-collection entry selected for removal. id is
// the collection's stored ID; stock stops even when it happens to be zero.
inline void remove_active_sound(void* engine, int id, SoundAttributes* state) {
    stop_sound(engine, id);
    if (state) { state->engine_id = 0; state->old_volume = 0.0f; }
}
} // namespace ifm_audio
