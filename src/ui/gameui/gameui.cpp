// Standalone editor-only implementation. No network game menus, Steam,
// browser plugins, or VGUI panel ownership. Derive from the x64 engine's actual interfaces.
#include <gameui/igameui.h>
#include <gameui/igameconsole.h>
#include <windows.h>
static_assert(sizeof(vgui::VPANEL) == sizeof(void *), "VPANEL must hold a pointer");
#include <string.h>

typedef void * (__cdecl *Factory)(const char *, int *);

class EditorGameUI final : public IGameUI {
    bool loading, progressText;
    float progress;
public:
    void Initialize(Factory) override {
        loading = progressText = false;
        progress = 0;
        OutputDebugStringA("SFM boot_ui: GameUI011 initialized\n");
    }
    void PostInit() override {}
    void Connect(Factory) override {}
    void Start() override { OutputDebugStringA("SFM boot_ui: GameUI011 started\n"); }
    void Shutdown() override { loading = false; }
    void RunFrame() override {}
    void OnGameUIActivated() override {}
    void OnGameUIHidden() override {}
    void OLD_OnConnectToServer(const char *, int, int) override {}
    void OnDisconnectFromServer_OLD(unsigned char, const char *) override {}
    void OnLevelLoadingStarted(const char *, bool) override {
        loading = true;
        progress = 0;
    }
    void OnLevelLoadingFinished(bool, const char *, const char *) override { loading = false; }
    bool UpdateProgressBar(float value, const char *) override {
        progress = value;
        return false; // No dialog to repaint.
    }
    bool SetShowProgressText(bool show) override {
        bool old = progressText;
        progressText = show;
        return old;
    }
    void SetProgressLevelName(const char *) override {}
    void SetLoadingBackgroundDialog(vgui::VPANEL) override {}
    void OnConnectToServer2(const char *, int, int, int) override {}
    void SetProgressOnStart() override { loading = true; }
    void OnDisconnectFromServer(unsigned char) override {}
    void NeedConnectionProblemWaitScreen() override {}
    void ShowPasswordUI(const char *) override {}
    bool LoadingProgressWantsIsolatedRender(bool) override { return false; }
    bool IsPlayingFullScreenVideo() override { return false; }
    bool IsTransitionEffectEnabled() override { return false; }
};

class EditorConsole final : public IGameConsole {
public:
    ~EditorConsole() override {}
    void Activate() override {}
    void Initialize() override {}
    void Hide() override {}
    void Clear() override {}
    bool IsConsoleVisible() override { return false; }
    void SetParent(int) override {}
};

static EditorGameUI ui;
static EditorConsole console;
extern "C" __declspec(dllexport) void * __cdecl CreateInterface(const char *name, int *status) {
    void *result = NULL;
    if (name && !strcmp(name, GAMEUI_INTERFACE_VERSION)) result = &ui;
    if (name && !strcmp(name, GAMECONSOLE_INTERFACE_VERSION)) result = &console;
    if (status) *status = result ? 0 : 1;
    return result;
}
