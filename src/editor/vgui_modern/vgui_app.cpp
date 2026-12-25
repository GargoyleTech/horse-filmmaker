#include "viewmodel/editor_controller.h"
#include "vgui_app.h"
#include "vgui_workspace.h"
#include "vgui_viewport.h"
#include "ienginevgui.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/IPanel.h"
#include "vgui/IInput.h"
#include <string>
#include "tier1/tier1.h"
#include "tier2/tier2.h"
#include "tier3/tier3.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/AnimationController.h"
#include <windows.h>
#include <cstdio>

namespace sfm_vgui {
namespace {

void logVgui(const char *msg) {
    if (FILE *f = std::fopen("sfm-movie.log", "a")) {
        std::fputs(msg, f);
        std::fputc('\n', f);
        std::fclose(f);
    }
}

class VguiFrontendHost final : public sfm_core::IEditorViewObserver, public sfm_core::IVGuiLifecycleHooks {
public:
    IEngineVGui *engineVGui = nullptr;
    VguiWorkspace *workspace = nullptr;
    DWORD lastTickMs = 0;
    ULONGLONG animationStartMs = 0;
    bool initialized = false;

    bool init(void *engineFactory) {
        if (initialized) return true;
        if (!engineFactory) {
            logVgui("[SFM VGUI] Missing engineFactory");
            return false;
        }
        auto factory = reinterpret_cast<CreateInterfaceFn>(engineFactory);
        CreateInterfaceFn factories[] = {factory};
        ConnectTier1Libraries(factories, 1);
        ConnectTier2Libraries(factories, 1);
        ConnectTier3Libraries(factories, 1);
        if (!vgui::VGui_InitInterfacesList("sfm_vgui", factories, 1)) {
            logVgui("[SFM VGUI] VGui_InitInterfacesList failed");
            return false;
        }

        engineVGui = static_cast<IEngineVGui *>(factory(VENGINE_VGUI_VERSION, nullptr));
        if (!engineVGui) {
            logVgui("[SFM VGUI] Failed to acquire IEngineVGui");
            return false;
        }

        // Legacy editor look: BoxRocket.res (palette, borders, fonts incl. VCRControls glyph font).
        // Children inherit the scheme through their parent, so it is applied to the workspace below.
        vgui::HScheme toolScheme = 0;
        if (vgui::scheme()) {
            toolScheme = vgui::scheme()->LoadSchemeFromFile("Resource/BoxRocket.res", "BoxRocket");
            if (!toolScheme) {
                logVgui("[SFM VGUI] BoxRocket.res not found; falling back to SourceScheme");
                toolScheme = vgui::scheme()->LoadSchemeFromFile("Resource/SourceScheme.res", "Source Filmmaker");
            }
        }

        const vgui::VPANEL toolsRoot = engineVGui->GetPanel(PANEL_TOOLS);
        animationStartMs = GetTickCount64();
        workspace = new VguiWorkspace(nullptr, "ModernVguiWorkspace", toolScheme);
        if (toolsRoot) {
            workspace->SetParent(toolsRoot);
            // The engine creates the tools root with mouse/keyboard input disabled
            // ("popups in the game DLL can enable this"), and VGUI hit-testing stops at
            // any ancestor with input disabled. Without this the UI draws but is inert.
            if (vgui::ipanel()) {
                vgui::ipanel()->SetMouseInputEnabled(toolsRoot, true);
                vgui::ipanel()->SetKeyBoardInputEnabled(toolsRoot, true);
            }
        }
        workspace->SetCursor(vgui::dc_arrow);
        // The matsystem surface only unlocks the cursor / enables the input context when a
        // *popup* panel wants mouse or keyboard input, so the workspace must be a popup.
        workspace->MakePopup(false, false);

        int sw = 1280, sh = 720;
        if (vgui::surface()) vgui::surface()->GetScreenSize(sw, sh);
        workspace->SetBounds(0, 0, sw, sh);
        workspace->InvalidateLayout(false, true);
        workspace->SetVisible(true);
        workspace->SetKeyBoardInputEnabled(true);
        workspace->SetMouseInputEnabled(true);

        lastTickMs = GetTickCount();
        initialized = true;
        logVgui("[SFM startup] Modern VGUI editor ready");
        return true;
    }

    void shutdown() {
        const bool wasInit = initialized;
        if (workspace) {
            vgui::GetAnimationController()->CancelAllAnimations();
            delete workspace;
            workspace = nullptr;
        }
        engineVGui = nullptr;
        initialized = false;
        if (wasInit) {
            DisconnectTier3Libraries();
            DisconnectTier2Libraries();
            DisconnectTier1Libraries();
        }
    }

    // IEditorViewObserver
    void onSessionHome() override {
        if (workspace) {
            workspace->showHome(true);
            workspace->setStatus("Choose or create a session.");
        }
    }
    void onSessionLoaded() override {
        if (workspace) {
            workspace->showHome(false);
            workspace->refreshAll();
            workspace->setStatus("Loaded: " + sfm_core::EditorController::instance().session().file);
        }
    }
    void onSessionClosed() override {
        if (workspace) workspace->setStatus("Session closed.");
    }
    void onFramePresented(const uint8_t *bgr, int w, int h, int frame, bool secondary, int pass, int total) override {
        if (workspace) workspace->presentFrame(bgr, w, h, frame, secondary, pass, total);
    }
    void onConsoleLine(const sfm_core::ConsoleEntry &e) override {
        if (workspace) workspace->appendConsoleLine(e.text, e.r, e.g, e.b);
    }
    void onStatusMessage(const std::string &msg) override {
        if (workspace) workspace->setStatus(msg);
    }
    void onRenderError(const std::string &err) override {
        if (workspace) workspace->setStatus("Error: " + err);
    }
    void onExportProgress(int cur, int total, bool done, const std::string &err) override {
        if (workspace) workspace->setExportProgress(cur, total, done, err);
    }
    void onGameModeChanged(bool active, const std::string &status) override {
        if (workspace) workspace->setGameModeStatus(active, status);
    }
    void onMapLoaded(bool loaded) override {
        if (workspace) workspace->setStatus(loaded ? "Map loaded." : "Map unloaded.");
    }

    // IVGuiLifecycleHooks
    void onVGuiPreSimulate() override {
        // The classic BaseToolSystem::RunFrame advances VGUI animations in
        // its own module. The modern frontend has its own controls instance
        // and must advance its animation controller as well (tab/window fades).
        if (initialized)
            vgui::GetAnimationController()->UpdateAnimations(float(GetTickCount64() - animationStartMs) / 1000.0f);
        const DWORD now = GetTickCount();
        const double dt = double(now - lastTickMs) / 1000.0;
        lastTickMs = now;
        if (dt > 0.0 && dt < 0.5) {
            sfm_core::EditorController::instance().tickPlayback(dt);
        }
        if (workspace && vgui::surface()) {
            int sw = 1280, sh = 720;
            vgui::surface()->GetScreenSize(sw, sh);
            int w = 0, h = 0;
            workspace->GetSize(w, h);
            if (w != sw || h != sh) workspace->SetBounds(0, 0, sw, sh);
        }
    }
    unsigned long long getClientWorkspaceArea() override {
        return workspace && workspace->primaryViewport()
                   ? static_cast<unsigned long long>(workspace->primaryViewport()->GetVPanel())
                   : 0;
    }
    bool wantsGameRenderView() override {
        return true;
    }
};

VguiFrontendHost g_vguiApp;

} // namespace

bool startVguiApp(void *engineFactory, void *) {
    auto &ctrl = sfm_core::EditorController::instance();
    ctrl.setObserver(&g_vguiApp);
    ctrl.setVGuiHooks(&g_vguiApp);
    return g_vguiApp.init(engineFactory);
}

void stopVguiApp() {
    auto &ctrl = sfm_core::EditorController::instance();
    ctrl.setObserver(nullptr);
    ctrl.setVGuiHooks(nullptr);
    g_vguiApp.shutdown();
}

bool isVguiAppReady() {
    return g_vguiApp.initialized;
}

void onWorkspaceDeleted(VguiWorkspace *workspace) {
    if (g_vguiApp.workspace == workspace) g_vguiApp.workspace = nullptr;
}

} // namespace sfm_vgui
