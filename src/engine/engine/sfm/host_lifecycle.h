#pragma once

// State-only reconstruction of the SFM engine host lifecycle. This is not the
// binary layout of CHostState; engine operations remain caller-supplied.
namespace sfm_host_lifecycle {

enum State { NewGame = 0, LoadGame, ChangeLevelSP, ChangeLevelMP,
             Run, GameShutdown, Shutdown, Restart };

struct Machine {
    int current = Run;
    int next = Run;
};

struct Operations {
    virtual ~Operations() = default;
    virtual void begin_map_load() = 0;
    // Each state callback implements its complete stock state body, except
    // game_shutdown, whose final state transition is performed here.
    virtual void new_game(Machine&) = 0;
    virtual void load_game(Machine&) = 0;
    virtual void change_level_sp(Machine&) = 0;
    virtual void change_level_mp(Machine&) = 0;
    virtual void run_frame(Machine&, float) = 0;
    virtual void game_shutdown(Machine&) = 0;
    virtual void begin_loading_plaque() = 0;
    virtual void end_movie() = 0;
    virtual void set_engine_state(int) = 0;
    virtual void set_short_frame_sp() = 0;
    virtual void set_short_frame_mp() = 0;
};

// Only the two state fields of Init are represented.
void init_states(Machine& machine);
void request(Machine& machine, State state);
bool is_game_shutting_down(const Machine& machine);
void after_run(Machine& machine, Operations& operations);
void after_game_shutdown(Machine& machine);
// Models the ordinary path after __setjmp3. The caller owns the longjmp path,
// the frame-active flag and the other fields reset by the actual Init.
void frame_update(Machine& machine, Operations& operations, float time);

}
