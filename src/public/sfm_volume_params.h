#pragma once
// Private slots within the RenderParamVector_t capacity, which renderparm.h leaves free.
// The queued context copies each value with the draw. Zero planes = inactive.
enum { SFM_VOLUME_NORMAL = 18, SFM_VOLUME_SLICES = 19 };
