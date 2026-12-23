#pragma once
#include "anim/anim_engine.h"
#include "doc/options_core.h"
#include "doc/session_state.h"
#include "editor_abi.h"
#include "media/audio_mixer.h"
#include "media/video_export.h"
#include "script/script_core.h"
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace sfm_core {

enum class EditorMode { Clip = 0, Motion = 1, Graph = 2 };

struct IEditorViewObserver {
    virtual ~IEditorViewObserver() = default;
    virtual void onSessionHome() {}
    virtual void onSessionLoaded() {}
    virtual void onSessionClosed() {}
    virtual void onFramePresented(const uint8_t *bgr, int w, int h, int frame, bool secondary, int pass, int total) {
        (void)bgr; (void)w; (void)h; (void)frame; (void)secondary; (void)pass; (void)total;
    }
    virtual void onConsoleLine(const ConsoleEntry &entry) { (void)entry; }
    virtual void onStatusMessage(const std::string &msg) { (void)msg; }
    virtual void onRenderError(const std::string &err) { (void)err; }
    virtual void onExportProgress(int currentFrame, int totalFrames, bool finished, const std::string &error) {
        (void)currentFrame; (void)totalFrames; (void)finished; (void)error;
    }
    virtual void onGameModeChanged(bool active, const std::string &status) {
        (void)active; (void)status;
    }
    virtual void onMapLoaded(bool loaded) { (void)loaded; }
};

struct IVGuiLifecycleHooks {
    virtual ~IVGuiLifecycleHooks() = default;
    virtual void onVGuiPreRender(int paintMode) { (void)paintMode; }
    virtual void onVGuiPostRender(int paintMode) { (void)paintMode; }
    virtual void onVGuiPreSimulate() {}
    virtual void onVGuiPostSimulate() {}
    virtual unsigned long long getClientWorkspaceArea() { return 0; }
    virtual bool wantsGameRenderView() { return true; }
};

struct SelectionModel {
    EditorMode mode = EditorMode::Clip;
    std::set<std::string> selectedClipGuids;
    std::set<size_t> selectedLogIndices;
    std::set<size_t> selectedTransformIndices;
    std::set<int> selectedItemIds;
    std::string activePresetGroup = "Procedural";
    int activeTransformMask = 0x3F; // posXYZ | rotXYZ

    std::vector<size_t> logIndexVector() const {
        return std::vector<size_t>(selectedLogIndices.begin(), selectedLogIndices.end());
    }
};

struct ClipDragPreview {
    std::string clipGuid;
    int origStart = 0, origDuration = 0, origOffset = 0;
    int proposedStart = 0, proposedDuration = 0, proposedOffset = 0;
    bool snapping = false;
    std::string snapLabel;
};

struct ElementRowInfo {
    std::string name, kind, value, guid;
    int element = -1, count = 0;
};

class EditorController {
public:
    static EditorController &instance();
    static bool bindFrontend(uint32_t abiVersion, const EditorHostApi *host, EditorFrontendApi *out);

    void setObserver(IEditorViewObserver *obs) { m_observer = obs; }
    void setVGuiHooks(IVGuiLifecycleHooks *hooks) { m_vguiHooks = hooks; }

    const EditorHostApi *host() const { return m_host; }
    EditorSession &session() { return m_session; }
    const EditorSession &session() const { return m_session; }
    OptionsRuntime &options() { return m_options; }
    StructuralJournal &journal() { return m_journal; }
    AudioMixer &audio() { return m_audio; }
    GraphCurveModel &graph() { return m_graph; }
    MotionEngine &motion() { return m_motion; }
    PresetEngine &presets() { return m_presets; }
    SelectionModel &selection() { return m_selection; }
    const std::vector<ConsoleEntry> &consoleLog() const { return m_consoleLog; }
    const std::vector<std::string> &recentSessions() const { return m_recentSessions; }

    // Session & file operations
    bool requestNewSession(const std::string &name, const std::string &map, float fps, int seconds, std::string &err);
    bool requestOpenSession(const std::string &pathUtf8, std::string &err);
    bool saveSessionDmx(const std::wstring &destPath, bool overwrite, std::string &err);
    bool saveAdjustmentsFile(const std::wstring &path, std::string &err);
    bool loadAdjustmentsFile(const std::wstring &path, std::string &err);
    bool undo(std::string &err);
    bool redo(std::string &err);

    // Playback & viewport
    void setFrame(int frame);
    void stepFrame(int delta);
    void togglePlay();
    void stopPlay();
    void tickPlayback(double deltaSec);
    void setUseWorkCamera(bool useWork);
    void setShowSecondary(bool show);
    void setLightingEnabled(bool enabled);
    void setProgressiveRefinement(bool on);
    void moveWorkCamera(float forward, float right, float up);
    void orbitWorkCamera(float dYaw, float dPitch);
    void panWorkCamera(float dRight, float dUp);
    void zoomWorkCamera(float dFov);
    void resetWorkCamera();

    // Timeline / Clip operations
    bool bladeAtPlayhead(bool bake, std::string &err);
    bool deleteSelectedClips(bool closeGaps, std::string &err);
    bool mergeSelectedClips(std::string &err);
    bool retimeClip(const std::string &guid, float scale, int anchor, bool scaleDur, int offDelta, std::string &err);
    bool toggleClipMute(const std::string &guid, std::string &err);
    bool renameClip(const std::string &guid, const std::string &newName, std::string &err);
    bool insertShot(const std::string &afterShotGuid, const std::string &shotName, int durationTicks, std::string &err);
    bool compactPictureTrack(std::string &err);
    void setTrackSolo(const std::string &trackId);
    ClipDragPreview computeClipSnapPreview(const std::string &guid, int proposedStart, int snapTicks) const;

    // Animation / Presets / Motion / Graph
    bool setControlValue(size_t logIndex, float value);
    bool setTransformPosition(size_t txIndex, float x, float y, float z);
    bool setTransformRotation(size_t txIndex, float rx, float ry, float rz, float rw);
    bool applyPreset(const PresetEntry &preset, float amount);
    bool capturePreset(const std::string &group, const std::string &name);
    bool insertGraphKeyAtPlayhead();
    bool deleteGraphKeysAtPlayhead();
    bool setGraphTangentPreset(TangentMode mode);
    bool flattenSelectedLayers(float threshold = 0.001f);

    // Export
    bool beginExport(const ExportSettings &cfg, std::string &err);
    void cancelExport();
    bool isExporting() const { return m_exporting; }
    const ExportSettings &exportSettings() const { return m_exportCfg; }

    // Game mode
    void requestGameMode(bool enter);
    void startGameRecording(const GameRecordSettings &cfg);
    void stopGameRecording(bool keep);
    void teleportPlayerToWorkCamera();
    bool isInGameMode() const { return m_inGame; }
    bool isRecordingGame() const { return m_recording; }

    // Console, Element Viewer & Python Scripting
    void submitConsoleCommand(const std::string &cmd);
    void clearConsole();
    void clearConsoleLog();
    std::vector<ElementRowInfo> inspectElement(int handle, const std::string &arrayField = {}, int offset = 0) const;
    bool runPythonScript(const std::string &source, const std::string &filename = "<script>");

    // Direct access to the host-facing request state
    bool isHomeScreen() const { return m_home; }
    bool isMapLoaded() const { return m_mapLoaded; }
    bool isSessionReady() const { return m_ready; }
    const std::string &lastError() const { return m_lastError; }
    int outputWidth() const { return m_outW; }
    int outputHeight() const { return m_outH; }
    void setOutputSize(int w, int h) { m_outW = w; m_outH = h; }

    // Internal callback handlers invoked by EditorFrontendApi trampolines
    void fillFrontendApi(EditorFrontendApi &api);
    bool handleOpenEditable(const char *path, char *mapOut, int mapCap,
                            bool (__cdecl *nativeOpen)(char const *, char *, int));
    bool handlePump(EditorRequest &req);
    void handlePresent(const unsigned char *img, int w, int h, int frame, bool secondary, int pass, int total);
    void handleExportEye(const unsigned char *img, int w, int h, int frame, int eye,
                         const float *rgb, const float *depth, const float *passes);
    bool handleFinishResolved(const unsigned char *img, int w, int h, int frame,
                              const float *rgb, const float *depth, const float *passes);
    void handleStartHome();
    void handleStart(void *film, const char *session, const char *map, int count, double fps, int frame);
    void handleStop();
    void handleCloseSession();

private:
    EditorController() = default;
    bool reloadFromDmxBytes(const std::vector<uint8_t> &newBytes, int targetFrame,
                            const std::string &label, std::string &err);
    void logConsole(const std::string &text, uint8_t r = 220, uint8_t g = 220, uint8_t b = 220);
    void pushRecentSession(const std::string &path);
    static ScriptResult scriptDispatchTrampoline(const std::string &cmd, const ScriptArgs &args, std::string &err);
    ScriptResult handleScriptCall(const std::string &cmd, const ScriptArgs &args, std::string &err);

    const EditorHostApi *m_host = nullptr;
    EditorSession m_session;
    OptionsRuntime m_options;
    StructuralJournal m_journal;
    AudioMixer m_audio;
    GraphCurveModel m_graph;
    MotionEngine m_motion;
    PresetEngine m_presets;
    SelectionModel m_selection;
    IEditorViewObserver *m_observer = nullptr;
    IVGuiLifecycleHooks *m_vguiHooks = nullptr;

    ConsoleService m_consoleService{};
    void (*m_consoleFlush)() = nullptr;
    FieldAccess m_fieldAccess = nullptr;
    FieldSchema m_fieldSchema = nullptr;
    ReadElement m_readElement = nullptr;
    int m_inspectRoot = -1, m_inspectFilm = -1, m_inspectCamera = -1;

    std::vector<ConsoleEntry> m_consoleLog;
    std::vector<std::string> m_recentSessions;
    std::string m_pendingPath, m_pendingMap, m_pendingOp, m_pendingDoc;
    int m_pendingFrame = 0;
    std::string m_openError, m_requestedMap, m_lastError;
    bool m_home = false, m_ready = false, m_mapLoaded = false;
    bool m_pendingMapUnload = false, m_pendingMapReload = false;
    int m_outW = 1280, m_outH = 720;
    double m_playAccumSec = 0.0;
    bool m_gpuReady = false, m_aoReady = false;

    // Export state
    ExportSettings m_exportCfg;
    VideoPipeWriter m_videoPipe;
    std::wstring m_tempWavPath;
    bool m_exporting = false;
    int m_exportStop = 0;
    int m_exportFrame = 0;

    // Game mode state
    bool m_inGame = false, m_recording = false, m_wantGameStart = false;
    GameCommand m_pendingGameCmd = NoGameCommand;
    GameRecordSettings m_gameRecordCfg{};
};

} // namespace sfm_core
