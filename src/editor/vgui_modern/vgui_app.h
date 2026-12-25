#pragma once
#include <cstdint>
#include <string>

namespace sfm_vgui {

// Minimal entry points bridging ABI v2 / EditorController to the VGUI2 UI tree.
bool startVguiApp(void *engineFactory, void *engineTool);
void stopVguiApp();
bool isVguiAppReady();

// Called by ~VguiWorkspace. The engine deletes the workspace along with its tools root
// panel, which happens before the frontend is stopped.
class VguiWorkspace;
void onWorkspaceDeleted(VguiWorkspace *workspace);

} // namespace sfm_vgui
