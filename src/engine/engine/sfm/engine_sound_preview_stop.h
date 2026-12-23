#pragma once

namespace sfm_engine_sound {

// Host callbacks implement the stock tool's GUID operations. They must be valid.
// The host owns both context and guid; either callback may change guid.
struct PreviewStopHost {
    void* context;
    bool (*is_playing)(void* context, int guid);
    void (*stop)(void* context, int guid);
};

// Corresponds to IFM 0x1009be80; this is not a binary-compatible interface.
void StopPlayingPreview(const PreviewStopHost& host, int& guid);

}  // namespace sfm_engine_sound
