// Modern VGUI2 frontend DLL entry point (/MT, zero Qt6).
// Binds sfm_core::EditorController over ABI v2 and brings up VguiWorkspace in PANEL_TOOLS.
#include "editor_abi.h"
#include "viewmodel/editor_controller.h"
#include "vgui_app.h"

static void (*g_origStop)() = nullptr;
static void (*g_origStart)(void *, char const *, char const *, int, double, int) = nullptr;
static void (*g_origStartHome)() = nullptr;
static void *g_engineFactory = nullptr;
static void *g_engineTool = nullptr;

static void Vgui_Start(void *film, char const *session, char const *map, int count, double fps, int frame) {
    sfm_vgui::startVguiApp(g_engineFactory, g_engineTool);
    if (g_origStart) g_origStart(film, session, map, count, fps, frame);
}

static void Vgui_StartHome() {
    sfm_vgui::startVguiApp(g_engineFactory, g_engineTool);
    if (g_origStartHome) g_origStartHome();
}

static void Vgui_Stop() {
    if (g_origStop) g_origStop();
    sfm_vgui::stopVguiApp();
}

extern "C" __declspec(dllexport) bool SfmFrontendBind(uint32_t abiVersion,
                                                       const EditorHostApi *host,
                                                       EditorFrontendApi *out) {
    if (!sfm_core::EditorController::bindFrontend(abiVersion, host, out)) {
        return false;
    }
    g_engineFactory = host->engineFactory;
    g_engineTool = host->engineTool;
    g_origStart = out->QtStart;
    g_origStartHome = out->QtStartHome;
    g_origStop = out->QtStop;
    out->QtStart = &Vgui_Start;
    out->QtStartHome = &Vgui_StartHome;
    out->QtStop = &Vgui_Stop;
    return true;
}
