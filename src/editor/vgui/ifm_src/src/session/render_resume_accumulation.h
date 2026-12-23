// Restricted reconstruction of ifm.dll:0x102c2770 when its composite flag is false.
#pragma once

namespace render_resume {
struct Rect { int x, y, width, height; };
struct AccumulationBinding {
    void* sample;
    void* previous;
    float weight;
    bool clear;
};

// Methods are synchronous. Bind must consume the binding before returning;
// its address is stack-owned, as in stock. Handles are borrowed.
struct Backend {
    virtual ~Backend() = default;
    virtual void BindAccumulation(void* material, const AccumulationBinding& data) = 0;
    virtual void PushTarget(void* texture, const Rect& viewport) = 0;
    virtual void DrawCaptureQuad(int width, int height) = 0;
    virtual void PopTarget() = 0;
};
struct Accumulator {
    void* sample;
    void* pingPong[2];
    void* material;
    int index; // next destination, initially zero after resource setup
};

// On success the last written texture is pingPong[1-index]. Invalid input
// causes no backend calls. Backend operations must not throw or fail silently.
inline bool AccumulateWithoutComposite(Backend& backend, Accumulator& state,
                                       int sampleIndex, const Rect& viewport) {
    if (state.index < 0 || state.index > 1 || sampleIndex < 0 ||
        viewport.width <= 0 || viewport.height <= 0 || !state.sample ||
        !state.pingPong[0] || !state.pingPong[1] || !state.material)
        return false;
    const int current = state.index;
    const int previous = 1 - current;
    const AccumulationBinding binding{state.sample, state.pingPong[previous],
                                      1.0f / (static_cast<float>(sampleIndex) + 1.0f), false};
    backend.BindAccumulation(state.material, binding);
    backend.PushTarget(state.pingPong[current], viewport);
    backend.DrawCaptureQuad(viewport.width, viewport.height);
    backend.PopTarget();
    state.index = previous;
    return true;
}
} // namespace render_resume
