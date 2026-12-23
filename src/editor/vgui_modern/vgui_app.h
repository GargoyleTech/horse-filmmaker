#pragma once
#include <cstdint>
#include <string>

namespace sfm_vgui {

// Minimal entry points bridging ABI v2 / EditorController to the VGUI2 UI tree.
bool startVguiApp(void *engineFactory, void *engineTool);
void stopVguiApp();
bool isVguiAppReady();

} // namespace sfm_vgui
