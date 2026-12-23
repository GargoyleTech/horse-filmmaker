#pragma once

#include <string>

namespace ifm_camera {

struct ViewportRect { int x, y, width, height; };

// Returns false for nonpositive dimensions, which stock callers must avoid.
// force_fit corresponds to the flag at CQViewportArea + 0x504.
bool CalculateViewportRect(int area_width, int area_height,
                           int capture_width, int capture_height,
                           bool force_fit, ViewportRect& result);

// Stock maps any out-of-range index to the last available result.
// A positive count is a precondition in stock; return -1 for an empty list.
int SelectResultIndex(int requested, int count);
std::string ResultTextureName(int index);

}  // namespace ifm_camera
