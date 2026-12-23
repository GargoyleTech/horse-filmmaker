#pragma once

#include <array>
#include <cstdint>
#include <vector>

// Standalone state model. Effects describe work for an adapter; they perform none.
namespace local_signon {
struct Context {
    std::int32_t state = 0;
    std::int32_t server_count = -1;
    std::array<std::uint32_t, 6> direct_connect{};
    std::uint8_t crc_marked = 0;              // +0x18f90
    std::uint32_t resource_handle = 0;        // +0x18f74
    std::uint8_t resource_flags[4]{};          // +0x18f78..7b
    std::int32_t sound_sequence = 0;           // +0x4a4c
    std::int32_t changelevel_value = 0;         // +0x4a50
};
enum class Effect {
    rejection_helper, progress, ui_slot_50, loading_plaque, channel_clear,
    channel_timeout_loading, channel_timeout_full, channel_buffer,
    send_set_convar, start_resource_wait, finish_new, spawn_callbacks,
    fully_connected, full_followup, set_other_clients_full, changelevel_ui,
    framework_event, send_signon, mark_crcs_unverified, prepare_whitelist,
    map_verification_failed, ownership_failed, install_string_tables,
    cache_materials, consistency_check, register_resources, new_followup,
    client_info_and_crash_comment
};
struct Action {
    Effect effect;
    // Values are meaningful only where documented: progress, buffer,
    // loading plaque, framework event, and signon message.
    std::int32_t a = 0, b = 0, c = 0;
};
enum class Rejection { none, state_or_order, count };
struct Result { Rejection rejection = Rejection::none; std::vector<Action> actions; };
struct TransitionInput {
    std::int32_t requested_state;
    std::int32_t count;
    bool base_playback;       // query made by 0x100559d0
    bool new_playback;        // separately queried for accepted state 3
    std::array<std::uint32_t, 6> reset_direct_connect;
    bool framework_present;
    std::int32_t local_client_count;
    std::uint32_t changelevel_message_word; // stock reads message +0x30 for state 7
};
Result transition(Context& context, const TransitionInput& input);
// Called only after the adapter obtains the filesystem wait handle.
void resource_wait_started(Context& context, std::uint32_t handle);
struct FinishInput {
    bool map_verified;
    // True when the conditional ownership check fails, not merely when it runs.
    bool ownership_failed;
    bool channel_present;
};
Result finish_new(Context& context, const FinishInput& input);
}
