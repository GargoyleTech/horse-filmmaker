#pragma once

// Optional client extension. Recorded temporary models advance once per
// movie frame, independently of the number of host frames or camera passes.
#define SFM_MOVIE_EFFECTS "SfmMovieEffects002"
struct ISfmMovieEffects {
    virtual void Advance(int ticks) = 0;
    virtual void Reset() = 0;
    // Forgets whatever the replayed events started, except their decals. For
    // the events of shots that are not drawn.
    virtual void KeepDecalsOnly() = 0;
};
