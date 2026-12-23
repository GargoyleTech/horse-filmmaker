#pragma once

// Isolated x86 MSVC ABI adapter for the three observed VENGINETOOL003 sound
// slots. The supplied pointer must be the live stock-compatible interface.
// Vector pointers must each address at least three valid floats. This does
// not validate objects, own sounds, or establish backend compatibility.
#if !defined(_MSC_VER) || !defined(_M_IX86)
#error ifm_audio_engine_abi requires the MSVC x86 ABI
#endif

namespace ifm_audio {
struct SoundStart {
    int user_data;
    bool static_sound;
    int entity_index;
    int channel;
    const char* sample;
    float volume;
    int sound_level;
    const float* origin;
    const float* direction;
    int flags;
    int pitch;
    bool update_positions;
    float delay;
    int speaker_entity;
};

inline int start_sound(void* tool, const SoundStart& a) {
    using Function = int (__thiscall *)(void*, int, bool, int, int, const char*,
                                        float, int, const float*, const float*,
                                        int, int, bool, float, int);
    void** table = *static_cast<void***>(tool);
    return reinterpret_cast<Function>(table[15])(
        tool, a.user_data, a.static_sound, a.entity_index, a.channel, a.sample,
        a.volume, a.sound_level, a.origin, a.direction, a.flags, a.pitch,
        a.update_positions, a.delay, a.speaker_entity);
}
inline void stop_sound(void* tool, int id) {
    using Function = void (__thiscall *)(void*, int);
    void** table = *static_cast<void***>(tool);
    reinterpret_cast<Function>(table[16])(tool, id);
}
inline void set_volume(void* tool, int id, float volume) {
    using Function = void (__thiscall *)(void*, int, float);
    void** table = *static_cast<void***>(tool);
    reinterpret_cast<Function>(table[17])(tool, id, volume);
}
} // namespace ifm_audio
