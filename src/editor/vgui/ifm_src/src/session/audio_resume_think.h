#pragma once

// Control decisions in stock CMovieDoc::SoundThink (ifm.dll 0x102a05c0).
// Fields retain their observed offsets: their user-facing meanings are unknown.
// The caller supplies the already-computed signed timeline delta and the result
// of comparing document +0x6a0 with the stock constant at 0x10a8a56c.
namespace ifm_audio_resume {
struct ThinkInputs {
    int delta;
    bool flag_694;
    bool flag_68d;
    bool flag_68e;
    bool flag_2a8;
    bool speed_equals_stock_constant;
};
struct ThinkDecision {
    bool reset_previous;
    bool traverse;
    bool adjust_time_by_delta;
};
inline ThinkDecision decide_think(const ThinkInputs& in) {
    const bool reset = in.flag_694 || in.flag_68d || in.flag_68e ||
        in.delta == 0 || !in.speed_equals_stock_constant || in.flag_2a8;
    const bool traverse = !in.flag_2a8 &&
        (in.delta != 0 || in.flag_68d || in.flag_68e);
    return {reset, traverse, traverse && in.delta < 0};
}
} // namespace ifm_audio_resume
