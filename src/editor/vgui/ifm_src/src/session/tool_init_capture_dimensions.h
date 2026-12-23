#pragma once

namespace ifm_tool_init {
// Stock CIFMTool::Init resolution and guard-band choice, for normal-sized
// command-line values representable in the integer conversions below.
struct CaptureDimensions {
    int width, height;
    int guardWidth, guardHeight;
    int guardLeft, guardTop;
};
inline CaptureDimensions ChooseCaptureDimensions(int requestedHeight = 720,
                                                 int guardHeight = 36) {
    int height = requestedHeight < 1080 ? 720 : requestedHeight < 2160 ? 1080 : 2160;
    int width = height == 720 ? 1280 : height == 1080 ? 1920 : 3840;
    float aspect = static_cast<float>(width) / static_cast<float>(height);
    int guardWidth = static_cast<int>(static_cast<float>(guardHeight) * aspect + 0.5f);
    return {width, height, guardWidth, guardHeight, guardWidth / 2, guardHeight / 2};
}
} // namespace ifm_tool_init
