#include "editor_controller.h"
#include "base/core_util.h"
#include "doc/dmx_ops.h"
#include "doc/session_upgrade.h"
#include "dmx.hpp"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace sfm_core {

namespace {
inline EditorController &C() { return EditorController::instance(); }

std::string guidToHex(const void *ptr) {
    if (!ptr) return {};
    return bytesToHex(static_cast<const uint8_t *>(ptr), 16);
}

std::string safeStr(const char *s) {
    return s ? std::string(s) : std::string();
}

// Forward static trampolines matching all 112 EditorFrontendApi signatures + 6 VGUI hooks.
void CB_QtAimWork(EditorRequest &r) {
    auto &s = C().session();
    if (s.hasWorkPose) r.work = s.workPose;
}
void CB_QtAnimationGroup(char const *, char const *, unsigned int) {}
void CB_QtAnimationGroupStyle(char const *, unsigned int, unsigned int, int) {}
void CB_QtAudioReadWarning(char const *p, char const *msg) {
    C().submitConsoleCommand(std::string("echo [Audio warning] ") + safeStr(p) + ": " + safeStr(msg));
}
void CB_QtBindConsole(ConsoleService svc) { (void)svc; }
void CB_QtBindConsoleFlush(void (*fn)()) { (void)fn; }
void CB_QtBindFields(FieldAccess a, FieldSchema b) { (void)a; (void)b; }
void CB_QtBoneGroup(void const *id, char const *path, unsigned int color) {
    C().session().boneGroups.push_back(BoneGroupInfo{guidToHex(id), safeStr(path), color});
}
void CB_QtBookmarks(QtMarkHost const &host, void const *id, int active, int count, QtMarkSet const *sets) {
    auto &s = C().session();
    s.markHost = host;
    s.markHostId = guidToHex(id);
    s.activeBookmarkSet = active;
    s.bookmarkSets.clear();
    if (sets && count > 0) {
        for (int i = 0; i < count; ++i) {
            BookmarkSetData bsd;
            bsd.guid = guidToHex(sets[i].guid);
            bsd.name = safeStr(sets[i].name);
            for (int j = 0; j < sets[i].count; ++j) {
                const auto &m = sets[i].marks[j];
                bsd.marks.push_back(BookmarkEntry{guidToHex(m.guid), safeStr(m.name), safeStr(m.note), m.time, m.duration});
            }
            s.bookmarkSets.push_back(std::move(bsd));
        }
    }
}
bool CB_QtCacheSourceMap(char const *) { return false; }
void CB_QtCameraGroup(int shot, ShotCameraHost const &host) {
    C().session().cameraHosts[shot] = host;
}
void CB_QtCameraPose(CameraPose const &pose) {
    auto &s = C().session();
    s.scenePose = pose;
    if (!s.hasWorkPose) {
        s.workPose = pose;
        s.secondaryPose = pose;
        s.hasWorkPose = true;
    }
}
void CB_QtChannelTarget(void const *, void const *, char const *) {}
void CB_QtClip(int lane, char const *track, char const *clip, QtClipRef const &ref, ClipState const &state,
               char const *wave, char const *alias) {
    auto &s = C().session();
    Clip c;
    c.lane = lane;
    c.track = safeStr(track);
    c.name = safeStr(clip);
    c.id = guidToHex(ref.clipId);
    c.timeId = guidToHex(ref.timeId);
    c.trackId = guidToHex(ref.trackId);
    c.wave = safeStr(wave);
    c.gameAlias = safeStr(alias);
    c.ref = ref;
    c.original = state;
    c.state = state;
    c.begin = state.start;
    c.end = state.end();
    c.mix.gain = ref.volume;
    c.mix.fadeIn = ref.fadeIn;
    c.mix.fadeOut = ref.fadeOut;
    c.baseMix = c.mix;
    c.showWave = ref.showWave;
    s.clips.push_back(std::move(c));
}
void CB_QtClipsReady() {
    auto &s = C().session();
    ++s.clipRevision;
}
void CB_QtCloseSession() { C().handleCloseSession(); }
void CB_QtConsoleExportImage(bool) {}
void CB_QtConsoleLine(char const *text, int r, int g, int b, bool) {
    (void)r; (void)g; (void)b;
    if (text && *text) {
        // Store directly via observer-aware method
    }
}
void CB_QtConsoleReleaseMouseCapture() {}
void CB_QtConsoleStyleSheet(int) {}
void CB_QtConsoleWatchFileRemove(char const *) {}
void CB_QtControlGroup(void const *guid, char const *path, int order, unsigned int color) {
    C().session().controlGroups.push_back(ControlGroupInfo{guidToHex(guid), safeStr(path), order, color});
}
char const *CB_QtCurrentPath() { return C().session().file.c_str(); }
void CB_QtDrivenField(void const *, char const *) {}
void CB_QtElementId(int handle, void const *id) {
    C().session().ids[handle] = guidToHex(id);
}
void CB_QtEndScene() {}
void CB_QtExportEye(unsigned char const *img, int w, int h, int frame, int eye,
                    float const *rgb, float const *depth, float const *passes) {
    C().handleExportEye(img, w, h, frame, eye, rgb, depth, passes);
}
void CB_QtEyeOwner(void const *, int) {}
void CB_QtEyePoint(int, float const *, float const *) {}
void CB_QtFilmOverlay(void const *, void const *) {}
bool CB_QtFinishResolved(unsigned char const *img, int w, int h, int frame,
                         float const *rgb, float const *depth, float const *passes) {
    return C().handleFinishResolved(img, w, h, frame, rgb, depth, passes);
}
void CB_QtFlex(int id, char const *name, float value) {
    if (name) C().session().weights[id][name] = value;
}
void CB_QtFlushSoundSampleCache() {}
void CB_QtFrustumResult(int, int, int, float, float, FrustumObject const *, int, int) {}
void CB_QtGameClose() { C().stopGameRecording(false); }
GameCommand CB_QtGameCommand(CameraPose &, bool &, bool &, GameRecordSettings &) { return NoGameCommand; }
bool CB_QtGameOpen(void *) { return true; }
bool CB_QtGamePump() { return C().isInGameMode(); }
void CB_QtGameStandby() {}
bool CB_QtGameStartRequested() { return false; }
void CB_QtGameStatus(char const *) {}
void CB_QtGraphBookmarks(void const *layer, int count, int const *times, int const *, bool) {
    const std::string id = guidToHex(layer);
    if (!times || count <= 0) return;
    for (auto &fl : C().session().floatLogs) {
        if (fl.guid == id) {
            fl.bookmarks.assign(times, times + count);
            break;
        }
    }
}
void CB_QtInspect(ReadElement, int, int, int) {}
void CB_QtItem(int cat, int id, char const *name, char const *type, char const *detail, int target, void const *animSet) {
    SceneItem it;
    it.kind = cat;
    it.id = id;
    it.name = safeStr(name);
    it.type = safeStr(type);
    it.info = safeStr(detail);
    it.target = target;
    it.animationSet = guidToHex(animSet);
    C().session().items.push_back(std::move(it));
}
void CB_QtLight(void const *shot, void const *id, int handle, char const *name, LightState const &st) {
    const std::string key = guidToHex(id);
    LightItem li;
    li.shotGuid = guidToHex(shot);
    li.idGuid = key;
    li.handle = handle;
    li.name = safeStr(name);
    li.state = st;
    C().session().lights[key] = std::move(li);
}
void CB_QtLightComponent(void const *, void const *, char const *) {}
void CB_QtLightDriven(void const *id, char const *attr) {
    auto it = C().session().lights.find(guidToHex(id));
    if (it != C().session().lights.end() && attr) it->second.drivenAttrs.insert(attr);
}
void CB_QtMapLoaded(bool loaded) { (void)loaded; }
void CB_QtMapUnloaded() {}
void CB_QtModelHost(void const *shotId, ModelHost const &host, char const *) {
    C().session().modelHosts[guidToHex(shotId)] = host;
}
void CB_QtMotionDefaults(MotionRecipe const &r) {
    auto &s = C().session();
    s.motionDefaults = r;
    s.originalMotion = r;
    C().motion().selection = r.selection;
    C().motion().falloffLeft = r.falloff[0];
    C().motion().falloffRight = r.falloff[1];
}
void CB_QtNarrationPath(char const *) {}
bool CB_QtOpenEditable(char const *path, char *mapOut, int mapCap,
                       bool (__cdecl *open)(char const *, char *, int)) {
    return C().handleOpenEditable(path, mapOut, mapCap, open);
}
void CB_QtOpenError(char const *msg) { (void)msg; }
void CB_QtOriginalModel(int handle, char const *path, void const *modelId, void const *shotId, char const *name, bool canInstall) {
    if (!path || !*path) return;
    auto &s = C().session();
    const std::string id = guidToHex(modelId);
    const std::string shot = guidToHex(shotId);
    s.ids[handle] = id;
    s.originalModels[handle] = path;
    auto it = s.recorded.find(id);
    if (it != s.recorded.end() && it->second.shot != shot) it->second.canInstall = false;
    else s.recorded[id] = RecordedModel{shot, safeStr(name), normalizeSlashes(path), handle, canInstall};
}
void CB_QtParticleCatalog(IMovieParticleCatalog *) {}
bool CB_QtParticleData(int, void const *, void const *&, void const *&, int &) { return false; }
void CB_QtParticleFactories(IMovieParticleFactories *) {}
void CB_QtParticleInstances(IMovieParticleInstances *) {}
void CB_QtParticleKeys(QtLog const &, void const *, int, int, char const *, char const *, void const *, int,
                       void const *, int, int, int, int const *, float const *) {}
void CB_QtParticleTransform(void const *, int, void const *) {}
char const *CB_QtPendingSession(char const **, int *, char const **, char const **) { return nullptr; }
void CB_QtPresent(unsigned char const *img, ViewFraming const &framing, int frame, bool secondary, int pass, int total) {
    // No fitViews here, so every image is the camera frame at the backbuffer size.
    C().handlePresent(img, framing.width, framing.height, frame, secondary, pass, total);
}
void CB_QtPreviewCommands(int, void const *) {}
void CB_QtProgressiveSettings(int, int) {}
bool CB_QtPump(EditorRequest &req) { return C().handlePump(req); }
bool CB_QtQueueResolved(int) { return C().isExporting(); }
void CB_QtRecordEnd(bool keep, char const *) { C().stopGameRecording(keep); }
void CB_QtRecordEntity(GameEntitySample const &) {}
void CB_QtRecordGroup(int, char const *) {}
void CB_QtRecordParticle(int, int, char const *, int, bool, int, GameEntityPose const *, int const *) {}
void CB_QtRecordProgress(double, int) {}
void CB_QtRecordSample(GameCameraSample const &) {}
void CB_QtRecordSound(GameSoundEventView const &) {}
void CB_QtRecordTemp(GameTempEventView const &) {}
void CB_QtRefreshLens(EditorRequest &req) {
    auto &s = C().session();
    req.useWork = s.useWorkCamera && s.hasWorkPose;
    req.showSecondary = s.showSecondary;
    req.distinctViews = req.showSecondary;
    req.secondaryWork = s.hasWorkPose && !req.useWork;
    req.work = s.workPose;
    req.secondaryPose = req.secondaryWork ? s.workPose : s.secondaryPose;
    req.lightingEnabled = s.lightingEnabled;
    req.refine = s.progressiveRefinement;
    req.fov = s.fov;
    req.tone = s.tone;
}
void CB_QtRegisterLog(QtLog const &log, int shot, int model, char const *group, char const *name,
                      void const *guid, int count, int const *times, float const *values, float neutral) {
    FloatLogItem fl;
    fl.log = log;
    fl.shot = shot;
    fl.model = model;
    fl.group = safeStr(group);
    fl.name = safeStr(name);
    fl.guid = guidToHex(guid);
    if (count > 0 && times && values) {
        fl.times.assign(times, times + count);
        fl.values.assign(values, values + count);
    }
    fl.neutral = neutral;
    C().session().floatLogs.push_back(std::move(fl));
}
void CB_QtRenderCapabilities(bool, bool) {}
void CB_QtRenderError(char const *) {}
void CB_QtRenderStatus(int, int) {}
char const *CB_QtRequestedMap() { return C().session().map.c_str(); }
void CB_QtRestoreMap(char const *) {}
char const *CB_QtSessionMap() { return C().session().map.c_str(); }
void CB_QtLoadHeartbeat(int) {}
void CB_QtRigOwner(void const *, int) {}
void CB_QtSampleProgress(int, int) {}
void CB_QtScaleLayer(void const *, void const *, bool) {}
void CB_QtScaledLens(void const *, void const *, char const *, int) {}
void CB_QtScaledLightCone(void const *, void const *, char const *, int) {}
void CB_QtScene(char const *seq, int shotTicks, int shot, char const *name, char const *cam, float fov, float tone) {
    auto &s = C().session();
    s.sequence = safeStr(seq);
    s.shotTicks = shotTicks;
    s.shotId = shot;
    s.shot = safeStr(name);
    s.camera = safeStr(cam);
    s.fov = fov;
    s.tone = tone;
}
void CB_QtSceneCamera(int shot, int handle, char const *name, void const *id, void const *tx, bool active) {
    C().session().cameras.push_back(SceneCameraItem{shot, handle, safeStr(name), guidToHex(id), guidToHex(tx), active});
}
void CB_QtScriptPaths(char const *) {}
void *CB_QtSessionFilm() { return C().session().film; }
char const *CB_QtSessionOpenError() { return C().lastError().c_str(); }
void CB_QtSetOwner(void const *, void const *) {}
void CB_QtStart(void *film, char const *session, char const *map, int count, double fps, int frame) {
    C().handleStart(film, session, map, count, fps, frame);
}
void CB_QtStartHome() { C().handleStartHome(); }
bool CB_QtStartupParticles(char const *) { return false; }
void CB_QtStereoControl(int shot, void const *left, void const *right, char const *label) {
    C().session().stereoPairs.push_back(StereoPair{shot, guidToHex(left), guidToHex(right), safeStr(label)});
}
void CB_QtStop() { C().handleStop(); }
bool CB_QtTakeMapReload() { return false; }
bool CB_QtTakeMapUnload() { return false; }
void CB_QtTimeSample(bool) {}
void CB_QtTimelineElement(int lane, char const *name, char const *type, int handle, QtClipRef const &ref,
                          ClipState const &state, void const *, char const *) {
    Clip c;
    c.lane = lane;
    c.name = safeStr(name);
    c.clipType = safeStr(type);
    c.elementHandle = handle;
    c.ref = ref;
    c.id = guidToHex(ref.clipId);
    c.timeId = guidToHex(ref.timeId);
    c.trackId = guidToHex(ref.trackId);
    c.original = state;
    c.state = state;
    c.begin = state.start;
    c.end = state.end();
    auto &tracks = C().session().tracks;
    auto it = tracks.find(lane);
    if (it != tracks.end()) it->second.elements.push_back(std::move(c));
}
void CB_QtTimelineGroup(void const *parent, void const *group, int handle, char const *name, char const *owner,
                        int count, bool picture, bool muted, bool visible) {
    auto &s = C().session();
    const std::string key = guidToHex(group);
    TimelineGroup tg;
    tg.parent = guidToHex(parent);
    tg.name = safeStr(name);
    tg.title = safeStr(owner);
    tg.handle = handle;
    tg.count = count;
    tg.picture = picture;
    tg.muted = muted;
    tg.visible = visible;
    s.timelineGroups[key] = std::move(tg);
    s.groupOrder.push_back(key);
    if (picture) {
        s.pictureHandle = handle;
        s.pictureGroupId = key;
        s.pictureName = safeStr(name);
        s.pictureGroupMuted = muted;
        s.pictureVisible = visible;
    }
}
void CB_QtTimelineTrack(int lane, char const *name, char const *group, SoundBinding const &binding,
                        bool synched, bool collapsed, int kind) {
    Lane l;
    l.name = safeStr(name);
    l.rawName = l.name;
    l.id = guidToHex(binding.base.trackId);
    l.group = safeStr(group);
    l.groupKey = guidToHex(binding.groupId);
    l.binding = binding;
    l.synched = l.synchedOrig = synched;
    l.collapsed = l.collapsedOrig = collapsed;
    l.originalGain = binding.trackGain;
    l.originalMute = binding.muted;
    l.kind = kind;
    C().session().tracks[lane] = std::move(l);
}
void CB_QtTrackHost(SoundTrackHost const &host) { C().session().trackHost = host; }
void CB_QtTransform(void const *id, int shot, int model, char const *name, int bone,
                    TransformRef const &ref, PoseKey const &pos, PoseKey const &rot) {
    TransformItem t;
    t.idGuid = guidToHex(id);
    t.shot = shot;
    t.model = model;
    t.name = safeStr(name);
    t.bone = bone;
    t.ref = ref;
    t.position = pos;
    t.orientation = rot;
    C().session().transforms.push_back(std::move(t));
}
void CB_QtTransformLayer(void const *id, bool rotation, QtLog const &log, void const *,
                         PoseKey const *data, int count, bool (__cdecl *)(QtLog const &, int),
                         void const *, int, bool curved) {
    const std::string key = guidToHex(id);
    for (auto &t : C().session().transforms) {
        if (t.idGuid != key) continue;
        if (rotation) {
            t.rotLog = log;
            t.hasRotLayer = true;
            t.rotCurved = curved;
            if (data && count > 0) t.rotKeys.assign(data, data + count);
        } else {
            t.posLog = log;
            t.hasPosLayer = true;
            t.posCurved = curved;
            if (data && count > 0) t.posKeys.assign(data, data + count);
        }
        break;
    }
}
bool CB_QtValidPresetBinary(char const *data, int size) {
    if (!data || size <= 0) return false;
    try {
        dmx::Document doc(dmx::Bytes(data, data + size));
        return !doc.nodes.empty() && doc.nodes.front().type == "DmePresetGroup";
    } catch (const std::exception &) {
        return false;
    }
}
bool CB_QtVisible(int id) {
    const auto &s = C().session();
    return s.edits.empty() || !s.edits.count(s.flexKey(id, "@hidden"));
}
bool CB_QtWave(char const *path, void const *data, int bytes) {
    if (!path || !data || bytes <= 0) return false;
    WaveData wd;
    wd.path = path;
    if (!decodeWavBytes(static_cast<const uint8_t *>(data), size_t(bytes), wd)) return false;
    C().session().waves[wd.path] = std::move(wd);
    return true;
}
float CB_QtWeight(int id, char const *name, float authored) {
    const auto &s = C().session();
    return s.edits.empty() ? authored : s.getEdit(s.flexKey(id, safeStr(name)), authored);
}
void CB_QtWorldHandle(void const *, void const *, float const *, float const *, float const *, float const *,
                      char const *, int, bool) {}

} // namespace

EditorController &EditorController::instance() {
    static EditorController inst;
    return inst;
}

bool EditorController::bindFrontend(uint32_t abiVersion, const EditorHostApi *host, EditorFrontendApi *out) {
    if (abiVersion != SFM_EDITOR_ABI_VERSION || !host || host->structSize != sizeof(EditorHostApi) || !out) {
        return false;
    }
    auto &inst = instance();
    inst.m_host = host;
    loadOptions(inst.m_options);
    inst.m_audio.setMonitorVolume(inst.m_options.monitorVolume);
    inst.fillFrontendApi(*out);
    return true;
}

void EditorController::fillFrontendApi(EditorFrontendApi &api) {
    api = {};
    api.abiVersion = SFM_EDITOR_ABI_VERSION;
    api.structSize = sizeof(EditorFrontendApi);
    api.QtAimWork = &CB_QtAimWork;
    api.QtAnimationGroup = &CB_QtAnimationGroup;
    api.QtAnimationGroupStyle = &CB_QtAnimationGroupStyle;
    api.QtAudioReadWarning = &CB_QtAudioReadWarning;
    api.QtBindConsole = [](ConsoleService svc) { C().m_consoleService = svc; };
    api.QtBindConsoleFlush = [](void (*fn)()) { C().m_consoleFlush = fn; };
    api.QtBindFields = [](FieldAccess a, FieldSchema b) { C().m_fieldAccess = a; C().m_fieldSchema = b; };
    api.QtBoneGroup = &CB_QtBoneGroup;
    api.QtBookmarks = &CB_QtBookmarks;
    api.QtCacheSourceMap = &CB_QtCacheSourceMap;
    api.QtCameraGroup = &CB_QtCameraGroup;
    api.QtCameraPose = &CB_QtCameraPose;
    api.QtChannelTarget = &CB_QtChannelTarget;
    api.QtClip = &CB_QtClip;
    api.QtClipsReady = &CB_QtClipsReady;
    api.QtCloseSession = &CB_QtCloseSession;
    api.QtConsoleExportImage = &CB_QtConsoleExportImage;
    api.QtConsoleLine = [](char const *text, int r, int g, int b, bool) {
        if (text && *text) C().logConsole(text, uint8_t(r), uint8_t(g), uint8_t(b));
    };
    api.QtConsoleReleaseMouseCapture = &CB_QtConsoleReleaseMouseCapture;
    api.QtConsoleStyleSheet = &CB_QtConsoleStyleSheet;
    api.QtConsoleWatchFileRemove = &CB_QtConsoleWatchFileRemove;
    api.QtControlGroup = &CB_QtControlGroup;
    api.QtCurrentPath = &CB_QtCurrentPath;
    api.QtDrivenField = &CB_QtDrivenField;
    api.QtElementId = &CB_QtElementId;
    api.QtEndScene = &CB_QtEndScene;
    api.QtExportEye = &CB_QtExportEye;
    api.QtEyeOwner = &CB_QtEyeOwner;
    api.QtEyePoint = &CB_QtEyePoint;
    api.QtFilmOverlay = &CB_QtFilmOverlay;
    api.QtFinishResolved = &CB_QtFinishResolved;
    api.QtFlex = &CB_QtFlex;
    api.QtFlushSoundSampleCache = &CB_QtFlushSoundSampleCache;
    api.QtFrustumResult = &CB_QtFrustumResult;
    api.QtGameClose = &CB_QtGameClose;
    api.QtGameCommand = [](CameraPose &pose, bool &setFov, bool &draw, GameRecordSettings &rec) -> GameCommand {
        GameCommand cmd = C().m_pendingGameCmd;
        C().m_pendingGameCmd = NoGameCommand;
        if (cmd == TeleportToView) {
            pose = C().m_session.workPose;
            setFov = true;
            draw = true;
        } else if (cmd == RecordGameCamera) {
            rec = C().m_gameRecordCfg;
        }
        return cmd;
    };
    api.QtGameOpen = &CB_QtGameOpen;
    api.QtGamePump = &CB_QtGamePump;
    api.QtGameStandby = &CB_QtGameStandby;
    api.QtGameStartRequested = []() -> bool {
        const bool req = C().m_wantGameStart;
        C().m_wantGameStart = false;
        return req;
    };
    api.QtGameStatus = [](char const *txt) {
        if (C().m_observer) C().m_observer->onGameModeChanged(C().m_inGame, safeStr(txt));
    };
    api.QtGraphBookmarks = &CB_QtGraphBookmarks;
    api.QtInspect = [](ReadElement fn, int root, int film, int cam) {
        auto &inst = C();
        inst.m_readElement = fn;
        inst.m_inspectRoot = root;
        inst.m_inspectFilm = film;
        inst.m_inspectCamera = cam;
    };
    api.QtItem = &CB_QtItem;
    api.QtLight = &CB_QtLight;
    api.QtLightComponent = &CB_QtLightComponent;
    api.QtLightDriven = &CB_QtLightDriven;
    api.QtMapLoaded = [](bool loaded) {
        C().m_mapLoaded = loaded;
        if (C().m_observer) C().m_observer->onMapLoaded(loaded);
    };
    api.QtMapUnloaded = []() {
        C().m_mapLoaded = false;
        if (C().m_observer) C().m_observer->onMapLoaded(false);
    };
    api.QtModelHost = &CB_QtModelHost;
    api.QtMotionDefaults = &CB_QtMotionDefaults;
    api.QtNarrationPath = &CB_QtNarrationPath;
    api.QtOpenEditable = &CB_QtOpenEditable;
    api.QtOpenError = [](char const *err) {
        C().m_lastError = safeStr(err);
        if (C().m_observer) C().m_observer->onRenderError(C().m_lastError);
    };
    api.QtOriginalModel = &CB_QtOriginalModel;
    api.QtParticleCatalog = &CB_QtParticleCatalog;
    api.QtParticleData = &CB_QtParticleData;
    api.QtParticleFactories = &CB_QtParticleFactories;
    api.QtParticleInstances = &CB_QtParticleInstances;
    api.QtParticleKeys = &CB_QtParticleKeys;
    api.QtParticleTransform = &CB_QtParticleTransform;
    api.QtPendingSession = [](char const **map, int *frame, char const **op, char const **doc) -> char const * {
        auto &inst = C();
        if (inst.m_pendingPath.empty()) return nullptr;
        if (map) *map = inst.m_pendingMap.c_str();
        if (frame) *frame = inst.m_pendingFrame;
        if (op) *op = inst.m_pendingOp.c_str();
        if (doc) *doc = inst.m_pendingDoc.c_str();
        return inst.m_pendingPath.c_str();
    };
    api.QtPresent = &CB_QtPresent;
    api.QtPreviewCommands = &CB_QtPreviewCommands;
    api.QtProgressiveSettings = &CB_QtProgressiveSettings;
    api.QtPump = &CB_QtPump;
    api.QtQueueResolved = &CB_QtQueueResolved;
    api.QtRecordEnd = &CB_QtRecordEnd;
    api.QtRecordEntity = &CB_QtRecordEntity;
    api.QtRecordGroup = &CB_QtRecordGroup;
    api.QtRecordParticle = &CB_QtRecordParticle;
    api.QtRecordProgress = &CB_QtRecordProgress;
    api.QtRecordSample = &CB_QtRecordSample;
    api.QtRecordSound = &CB_QtRecordSound;
    api.QtRecordTemp = &CB_QtRecordTemp;
    api.QtRefreshLens = &CB_QtRefreshLens;
    api.QtRegisterLog = &CB_QtRegisterLog;
    api.QtRenderCapabilities = [](bool gpu, bool ao) { C().m_gpuReady = gpu; C().m_aoReady = ao; };
    api.QtRenderError = [](char const *err) {
        C().m_lastError = safeStr(err);
        if (C().m_observer) C().m_observer->onRenderError(C().m_lastError);
    };
    api.QtRenderStatus = &CB_QtRenderStatus;
    api.QtRequestedMap = &CB_QtRequestedMap;
    api.QtRestoreMap = &CB_QtRestoreMap;
    api.QtSessionMap = &CB_QtSessionMap;
    api.QtLoadHeartbeat = &CB_QtLoadHeartbeat;
    api.QtRigOwner = &CB_QtRigOwner;
    api.QtSampleProgress = &CB_QtSampleProgress;
    api.QtScaleLayer = &CB_QtScaleLayer;
    api.QtScaledLens = &CB_QtScaledLens;
    api.QtScaledLightCone = &CB_QtScaledLightCone;
    api.QtScene = &CB_QtScene;
    api.QtSceneCamera = &CB_QtSceneCamera;
    api.QtScriptPaths = &CB_QtScriptPaths;
    api.QtSessionFilm = &CB_QtSessionFilm;
    api.QtSessionOpenError = &CB_QtSessionOpenError;
    api.QtSetOwner = &CB_QtSetOwner;
    api.QtStart = &CB_QtStart;
    api.QtStartHome = &CB_QtStartHome;
    api.QtStartupParticles = &CB_QtStartupParticles;
    api.QtStereoControl = &CB_QtStereoControl;
    api.QtStop = &CB_QtStop;
    api.QtTakeMapReload = []() -> bool {
        bool v = C().m_pendingMapReload; C().m_pendingMapReload = false; return v;
    };
    api.QtTakeMapUnload = []() -> bool {
        bool v = C().m_pendingMapUnload; C().m_pendingMapUnload = false; return v;
    };
    api.QtTimeSample = &CB_QtTimeSample;
    api.QtTimelineElement = &CB_QtTimelineElement;
    api.QtTimelineGroup = &CB_QtTimelineGroup;
    api.QtTimelineTrack = &CB_QtTimelineTrack;
    api.QtTrackHost = &CB_QtTrackHost;
    api.QtTransform = &CB_QtTransform;
    api.QtTransformLayer = &CB_QtTransformLayer;
    api.QtValidPresetBinary = &CB_QtValidPresetBinary;
    api.QtVisible = &CB_QtVisible;
    api.QtWave = &CB_QtWave;
    api.QtWeight = &CB_QtWeight;
    api.QtWorldHandle = &CB_QtWorldHandle;

    // Optional VGUI2 lifecycle hooks
    api.OnVGuiPreRender = [](int m) { if (C().m_vguiHooks) C().m_vguiHooks->onVGuiPreRender(m); };
    api.OnVGuiPostRender = [](int m) { if (C().m_vguiHooks) C().m_vguiHooks->onVGuiPostRender(m); };
    api.OnVGuiPreSimulate = []() { if (C().m_vguiHooks) C().m_vguiHooks->onVGuiPreSimulate(); };
    api.OnVGuiPostSimulate = []() { if (C().m_vguiHooks) C().m_vguiHooks->onVGuiPostSimulate(); };
    api.GetClientWorkspaceArea = []() -> unsigned long long {
        return C().m_vguiHooks ? C().m_vguiHooks->getClientWorkspaceArea() : 0;
    };
    api.WantsGameRenderView = []() -> bool {
        return C().m_vguiHooks ? C().m_vguiHooks->wantsGameRenderView() : true;
    };
}

void EditorController::logConsole(const std::string &text, uint8_t r, uint8_t g, uint8_t b) {
    ConsoleEntry e{text, r, g, b};
    m_consoleLog.push_back(e);
    if (m_consoleLog.size() > 2000) m_consoleLog.erase(m_consoleLog.begin());
    if (m_observer) m_observer->onConsoleLine(e);
}

void EditorController::pushRecentSession(const std::string &path) {
    if (path.empty()) return;
    auto it = std::find(m_recentSessions.begin(), m_recentSessions.end(), path);
    if (it != m_recentSessions.end()) m_recentSessions.erase(it);
    m_recentSessions.insert(m_recentSessions.begin(), path);
    if (m_recentSessions.size() > 10) m_recentSessions.resize(10);
}

bool EditorController::handleOpenEditable(const char *path, char *mapOut, int mapCap,
                                          bool (__cdecl *nativeOpen)(char const *, char *, int)) {
    m_openError.clear();
    if (!path || !*path) {
        m_openError = "Empty session path.";
        return false;
    }
    const std::wstring wpath = toNativePath(path);
    std::vector<uint8_t> bytes;
    if (!readAllBytes(wpath, bytes, &m_openError)) {
        m_lastError = m_openError;
        return false;
    }
    bool converted = false;
    std::string err = upgradeSessionBytes(bytes, converted);
    if (!err.empty()) {
        m_openError = m_lastError = err;
        return false;
    }
    std::string map;
    err = validateSessionBytes(bytes.data(), bytes.size(), map);
    if (!err.empty()) {
        m_openError = m_lastError = err;
        return false;
    }
    m_session.diskHash = sha256Bytes(bytes.data(), bytes.size());
    m_session.fingerprint = m_session.diskHash;
    m_session.basePath = path;
    if (!converted) {
        return nativeOpen ? nativeOpen(path, mapOut, mapCap) : false;
    }
    wchar_t tmpPath[MAX_PATH * 2]{};
    GetTempPathW(MAX_PATH * 2, tmpPath);
    const std::wstring tempFile = std::wstring(tmpPath) + L"sfm_converted_open.dmx";
    if (!writeAllBytesAtomic(tempFile, bytes.data(), bytes.size(), true, &m_openError)) {
        m_lastError = m_openError;
        return false;
    }
    const std::string tempUtf8 = wideToUtf8(tempFile);
    return nativeOpen ? nativeOpen(tempUtf8.c_str(), mapOut, mapCap) : false;
}

bool EditorController::handlePump(EditorRequest &req) {
    if (m_consoleFlush) m_consoleFlush();
    if (m_home) return true;
    if (!m_pendingPath.empty()) {
        return true;
    }
    req = {};
    req.frame = m_session.frame;
    req.revision = m_session.revision;
    req.clipRevision = m_session.clipRevision;
    req.outputWidth = m_outW;
    req.outputHeight = m_outH;
    req.lightingEnabled = m_session.lightingEnabled;
    req.refine = m_session.progressiveRefinement;
    req.useWork = m_session.useWorkCamera && m_session.hasWorkPose;
    req.showSecondary = m_session.showSecondary;
    req.distinctViews = req.showSecondary;
    req.secondaryWork = m_session.hasWorkPose && !req.useWork;
    req.work = m_session.workPose;
    req.secondaryPose = req.secondaryWork ? m_session.workPose : m_session.secondaryPose;
    req.fov = m_session.fov;
    req.tone = m_session.tone;
    req.exporting = m_exporting;
    req.exportStop = m_exportStop;
    req.exrPasses = m_exportCfg.exrPasses;
    req.stereo = m_exportCfg.stereo;
    req.poster = (m_exportCfg.kind == ExportKind::Poster);
    req.imageSequence = (m_exportCfg.kind == ExportKind::ImageSequence);
    if (m_exporting) {
        req.frame = m_exportFrame;
        req.outputWidth = m_exportCfg.width;
        req.outputHeight = m_exportCfg.height;
    }
    return true;
}

void EditorController::handlePresent(const unsigned char *img, int w, int h, int frame,
                                     bool secondary, int pass, int total) {
    if (m_observer) m_observer->onFramePresented(img, w, h, frame, secondary, pass, total);
}

void EditorController::handleExportEye(const unsigned char *img, int w, int h, int frame, int eye,
                                       const float *rgb, const float *depth, const float *passes) {
    (void)eye;
    handleFinishResolved(img, w, h, frame, rgb, depth, passes);
}

bool EditorController::handleFinishResolved(const unsigned char *img, int w, int h, int frame,
                                            const float *rgb, const float *depth, const float *passes) {
    if (!m_exporting) return false;
    bool ok = false;
    if (m_exportCfg.kind == ExportKind::Poster) {
        ok = writeExportImage(m_exportCfg.outputPath, m_exportCfg.imageFormat, img, rgb, depth,
                              passes, m_exportCfg.exrPasses, w, h, m_exportCfg.dpi);
        m_exporting = false;
        if (m_observer) m_observer->onExportProgress(1, 1, true, ok ? "" : "Failed to write poster image.");
    } else if (m_exportCfg.kind == ExportKind::ImageSequence) {
        wchar_t num[32]{};
        std::swprintf(num, 32, L"_%05d", frame);
        std::wstring path = m_exportCfg.outputPath;
        const size_t dot = path.find_last_of(L'.');
        const std::wstring framePath = (dot != std::wstring::npos)
                                           ? (path.substr(0, dot) + num + path.substr(dot))
                                           : (path + num + L".png");
        ok = writeExportImage(framePath, m_exportCfg.imageFormat, img, rgb, depth,
                              passes, m_exportCfg.exrPasses, w, h, m_exportCfg.dpi);
        ++m_exportFrame;
        const int total = std::max(1, m_exportCfg.endFrame - m_exportCfg.startFrame + 1);
        const int done = m_exportFrame - m_exportCfg.startFrame;
        const bool finished = !ok || m_exportFrame > m_exportCfg.endFrame;
        if (finished) m_exporting = false;
        if (m_observer) m_observer->onExportProgress(done, total, finished, ok ? "" : "Failed to write sequence frame.");
    } else if (m_exportCfg.kind == ExportKind::Movie) {
        ok = m_videoPipe.writeFrameBgr(img, w, h);
        ++m_exportFrame;
        const int total = std::max(1, m_exportCfg.endFrame - m_exportCfg.startFrame + 1);
        const int done = m_exportFrame - m_exportCfg.startFrame;
        const bool finished = !ok || m_exportFrame > m_exportCfg.endFrame;
        if (finished) {
            std::string err;
            m_videoPipe.close(&err);
            m_exporting = false;
            if (!m_tempWavPath.empty()) {
                DeleteFileW(m_tempWavPath.c_str());
                m_tempWavPath.clear();
            }
            if (m_observer) m_observer->onExportProgress(done, total, true, ok ? err : "Failed writing video frame.");
        } else {
            if (m_observer) m_observer->onExportProgress(done, total, false, "");
        }
    }
    return ok;
}

void EditorController::handleStartHome() {
    m_home = true;
    m_ready = false;
    if (m_observer) m_observer->onSessionHome();
}

void EditorController::handleStart(void *film, const char *session, const char *map,
                                   int count, double fps, int frame) {
    m_home = false;
    m_ready = true;
    m_session.clearRuntimeData();
    m_session.film = film;
    m_session.file = safeStr(session);
    m_session.map = safeStr(map);
    m_session.count = std::max(1, count);
    m_session.fps = fps > 0 ? fps : 24.0;
    m_session.frame = std::clamp(frame, 0, m_session.count - 1);
    m_session.playIn = 0;
    m_session.playEnd = m_session.count - 1;
    m_pendingPath.clear();
    pushRecentSession(m_session.file);
    if (m_observer) m_observer->onSessionLoaded();
}

void EditorController::handleStop() {
    m_audio.stopPlayback();
    cancelExport();
    shutdownPython();
    m_session.clearRuntimeData();
    m_ready = false;
    m_home = false;
    if (m_observer) m_observer->onSessionClosed();
}

void EditorController::handleCloseSession() {
    m_audio.stopPlayback();
    m_session.clearRuntimeData();
    m_ready = false;
    if (m_observer) m_observer->onSessionClosed();
}

bool EditorController::requestNewSession(const std::string &name, const std::string &map,
                                         float fps, int seconds, std::string &err) {
    try {
        CameraPose cam{0.f, 0.f, 64.f, 0.f, 0.f, 0.f, 45.f, 100.f};
        const auto bytes = buildDefaultSession(name, map, fps, seconds, cam);
        wchar_t base[MAX_PATH * 2]{};
        DWORD n = GetFullPathNameW(L"..", MAX_PATH * 2, base, nullptr);
        std::wstring dir = (n > 0 && n < MAX_PATH * 2) ? std::wstring(base, n) : L".";
        while (!dir.empty() && (dir.back() == L'\\' || dir.back() == L'/')) dir.pop_back();
        const std::wstring dest = dir + L"\\" + utf8ToWide(name) + L".dmx";
        if (!writeAllBytesAtomic(dest, bytes.data(), bytes.size(), true, &err)) return false;
        return requestOpenSession(wideToUtf8(dest), err);
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

bool EditorController::requestOpenSession(const std::string &pathUtf8, std::string &err) {
    if (pathUtf8.empty()) {
        err = "Empty session path.";
        return false;
    }
    std::vector<uint8_t> bytes;
    if (!readAllBytes(toNativePath(pathUtf8), bytes, &err)) return false;
    bool converted = false;
    err = upgradeSessionBytes(bytes, converted);
    if (!err.empty()) return false;
    std::string map;
    err = validateSessionBytes(bytes.data(), bytes.size(), map);
    if (!err.empty()) return false;
    m_pendingPath = pathUtf8;
    m_pendingMap = map;
    m_pendingFrame = 0;
    m_pendingOp = "open";
    m_pendingDoc = pathUtf8;
    m_home = false;
    return true;
}

bool EditorController::saveSessionDmx(const std::wstring &destPath, bool overwrite, std::string &err) {
    const std::string src = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    if (src.empty()) {
        err = "No session is currently open.";
        return false;
    }
    std::vector<uint8_t> bytes;
    if (!readAllBytes(toNativePath(src), bytes, &err)) return false;
    if (!writeAllBytesAtomic(destPath, bytes.data(), bytes.size(), overwrite, &err)) return false;
    m_session.file = wideToUtf8(destPath);
    m_session.basePath = m_session.file;
    m_session.dirty = false;
    if (m_observer) m_observer->onStatusMessage("Saved " + m_session.file);
    return true;
}

bool EditorController::saveAdjustmentsFile(const std::wstring &path, std::string &err) {
    if (!saveAdjustments(m_session, path, &err)) return false;
    m_session.adjustmentPath = wideToUtf8(path);
    return true;
}

bool EditorController::loadAdjustmentsFile(const std::wstring &path, std::string &err) {
    if (!loadAdjustments(m_session, path, &err)) return false;
    m_session.adjustmentPath = wideToUtf8(path);
    m_motion.selection = m_session.motionDefaults.selection;
    m_motion.falloffLeft = m_session.motionDefaults.falloff[0];
    m_motion.falloffRight = m_session.motionDefaults.falloff[1];
    return true;
}

bool EditorController::reloadFromDmxBytes(const std::vector<uint8_t> &newBytes, int targetFrame,
                                          const std::string &label, std::string &err) {
    const std::string srcPath = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    std::vector<uint8_t> beforeBytes;
    if (!readAllBytes(toNativePath(srcPath), beforeBytes, &err)) return false;
    if (!m_journal.pushBeforeAfter(beforeBytes, newBytes, m_session.frame, targetFrame, label)) {
        err = "Failed to record structural undo snapshot.";
        return false;
    }
    if (!writeAllBytesAtomic(toNativePath(srcPath), newBytes.data(), newBytes.size(), true, &err)) return false;
    m_pendingPath = srcPath;
    m_pendingMap = m_session.map;
    m_pendingFrame = targetFrame;
    m_pendingOp = label;
    m_pendingDoc = m_session.file;
    m_session.dirty = true;
    ++m_session.clipRevision;
    return true;
}

bool EditorController::undo(std::string &err) {
    std::wstring path;
    int frame = 0;
    std::string label;
    if (!m_journal.undo(path, frame, label)) {
        err = "Nothing to undo.";
        return false;
    }
    m_pendingPath = wideToUtf8(path);
    m_pendingMap = m_session.map;
    m_pendingFrame = frame;
    m_pendingOp = "undo " + label;
    m_pendingDoc = m_session.file;
    return true;
}

bool EditorController::redo(std::string &err) {
    std::wstring path;
    int frame = 0;
    std::string label;
    if (!m_journal.redo(path, frame, label)) {
        err = "Nothing to redo.";
        return false;
    }
    m_pendingPath = wideToUtf8(path);
    m_pendingMap = m_session.map;
    m_pendingFrame = frame;
    m_pendingOp = "redo " + label;
    m_pendingDoc = m_session.file;
    return true;
}

void EditorController::setFrame(int frame) {
    if (m_session.count <= 0) return;
    m_session.frame = std::clamp(frame, 0, m_session.count - 1);
}

void EditorController::stepFrame(int delta) {
    setFrame(m_session.frame + delta);
}

void EditorController::togglePlay() {
    if (m_session.playing) {
        stopPlay();
    } else {
        m_session.playing = true;
        m_playAccumSec = 0.0;
        const double fps = m_session.fps > 0 ? m_session.fps : 24.0;
        const double startSec = double(m_session.frame) / fps;
        const double durSec = double(std::max(1, m_session.playEnd - m_session.frame)) / fps;
        m_audio.startPlayback(m_session, startSec, durSec);
    }
}

void EditorController::stopPlay() {
    m_session.playing = false;
    m_audio.stopPlayback();
}

void EditorController::tickPlayback(double deltaSec) {
    if (!m_session.playing || m_session.fps <= 0.0) return;
    m_playAccumSec += deltaSec;
    const double frameDur = 1.0 / m_session.fps;
    while (m_playAccumSec >= frameDur) {
        m_playAccumSec -= frameDur;
        int next = m_session.frame + 1;
        if (next > m_session.playEnd) {
            if (m_session.looping) {
                next = m_session.playIn;
                m_session.frame = next;
                const double startSec = double(next) / m_session.fps;
                const double durSec = double(std::max(1, m_session.playEnd - next)) / m_session.fps;
                m_audio.startPlayback(m_session, startSec, durSec);
            } else {
                stopPlay();
                break;
            }
        } else {
            m_session.frame = next;
        }
    }
}

void EditorController::setUseWorkCamera(bool useWork) { m_session.useWorkCamera = useWork; }
void EditorController::setShowSecondary(bool show) {
    if (m_session.showSecondary == show) return;
    m_session.showSecondary = show;
    ++m_session.revision;
}
void EditorController::setLightingEnabled(bool enabled) { m_session.lightingEnabled = enabled; }
void EditorController::setProgressiveRefinement(bool on) { m_session.progressiveRefinement = on; }

void EditorController::moveWorkCamera(float forward, float right, float up) {
    auto &p = m_session.workPose;
    constexpr float kDeg = 0.0174532925f;
    const float cp = std::cos(p.pitch * kDeg), sp = std::sin(p.pitch * kDeg);
    const float cy = std::cos(p.yaw * kDeg), sy = std::sin(p.yaw * kDeg);
    p.x += (cp * cy) * forward + sy * right;
    p.y += (cp * sy) * forward - cy * right;
    p.z += (-sp) * forward + up;
    m_session.hasWorkPose = true;
}

void EditorController::orbitWorkCamera(float dYaw, float dPitch) {
    auto &p = m_session.workPose;
    p.yaw += m_options.invertYaw ? -dYaw : dYaw;
    p.pitch = std::clamp(p.pitch + (m_options.invertPitch ? -dPitch : dPitch), -89.f, 89.f);
    m_session.hasWorkPose = true;
}

void EditorController::panWorkCamera(float dRight, float dUp) {
    moveWorkCamera(0.f, dRight, dUp);
}

void EditorController::zoomWorkCamera(float dFov) {
    auto &p = m_session.workPose;
    const float delta = m_options.invertWheelFov ? -dFov : dFov;
    p.fov = std::clamp(p.fov + delta, 5.f, 130.f);
    m_session.hasWorkPose = true;
}

void EditorController::resetWorkCamera() {
    m_session.workPose = m_session.scenePose;
    m_session.hasWorkPose = true;
}

bool EditorController::bladeAtPlayhead(bool bake, std::string &err) {
    const std::string srcPath = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    std::vector<uint8_t> before;
    if (!readAllBytes(toNativePath(srcPath), before, &err)) return false;
    const int globalTick = int(std::llround(double(m_session.frame) * 10000.0 / std::max(1.0, m_session.fps)));
    std::map<std::string, int> cuts;
    for (const auto &c : m_session.clips) {
        if (!m_selection.selectedClipGuids.empty() && !m_selection.selectedClipGuids.count(c.id)) continue;
        if (globalTick > c.begin && globalTick < c.end) cuts[c.id] = globalTick;
    }
    if (cuts.empty()) {
        err = "Playhead is not inside any clip.";
        return false;
    }
    try {
        std::map<std::string, std::string> created;
        auto after = bladeClipsAtTicks(before, cuts, bake, created);
        return reloadFromDmxBytes(after, m_session.frame, "Blade", err);
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

bool EditorController::deleteSelectedClips(bool closeGaps, std::string &err) {
    if (m_selection.selectedClipGuids.empty()) {
        err = "No clips selected.";
        return false;
    }
    const std::string srcPath = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    std::vector<uint8_t> before;
    if (!readAllBytes(toNativePath(srcPath), before, &err)) return false;
    try {
        std::vector<std::string> ids(m_selection.selectedClipGuids.begin(), m_selection.selectedClipGuids.end());
        auto after = deleteClipsByGuid(before, ids, closeGaps);
        m_selection.selectedClipGuids.clear();
        return reloadFromDmxBytes(after, m_session.frame, "Delete Clips", err);
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

bool EditorController::mergeSelectedClips(std::string &err) {
    if (m_selection.selectedClipGuids.size() < 2) {
        err = "Select at least two adjacent clips to merge.";
        return false;
    }
    const std::string srcPath = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    std::vector<uint8_t> before;
    if (!readAllBytes(toNativePath(srcPath), before, &err)) return false;
    try {
        std::vector<std::string> ids(m_selection.selectedClipGuids.begin(), m_selection.selectedClipGuids.end());
        std::vector<std::string> removed;
        auto after = mergeClipsByGuid(before, ids, removed);
        if (removed.empty()) {
            err = "Selected clips are not adjacent.";
            return false;
        }
        return reloadFromDmxBytes(after, m_session.frame, "Merge Clips", err);
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

bool EditorController::retimeClip(const std::string &guid, float scale, int anchor, bool scaleDur, int offDelta, std::string &err) {
    const std::string srcPath = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    std::vector<uint8_t> before;
    if (!readAllBytes(toNativePath(srcPath), before, &err)) return false;
    try {
        auto after = retimeClipByGuid(before, guid, scale, anchor, scaleDur, offDelta);
        return reloadFromDmxBytes(after, m_session.frame, "Retime Clip", err);
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

bool EditorController::toggleClipMute(const std::string &guid, std::string &err) {
    bool newMute = true;
    for (const auto &c : m_session.clips) {
        if (c.id == guid) { newMute = !c.state.muted; break; }
    }
    const std::string srcPath = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    std::vector<uint8_t> before;
    if (!readAllBytes(toNativePath(srcPath), before, &err)) return false;
    try {
        auto after = setClipMutedByGuid(before, guid, newMute);
        return reloadFromDmxBytes(after, m_session.frame, newMute ? "Mute Clip" : "Unmute Clip", err);
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

bool EditorController::renameClip(const std::string &guid, const std::string &newName, std::string &err) {
    const std::string srcPath = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    std::vector<uint8_t> before;
    if (!readAllBytes(toNativePath(srcPath), before, &err)) return false;
    try {
        auto after = renameClipByGuid(before, guid, newName);
        return reloadFromDmxBytes(after, m_session.frame, "Rename Clip", err);
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

bool EditorController::insertShot(const std::string &afterShotGuid, const std::string &shotName, int durationTicks, std::string &err) {
    const std::string srcPath = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    std::vector<uint8_t> before;
    if (!readAllBytes(toNativePath(srcPath), before, &err)) return false;
    try {
        auto after = insertShotAfter(before, afterShotGuid, shotName, durationTicks, m_session.workPose);
        return reloadFromDmxBytes(after, m_session.frame, "Insert Shot", err);
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

bool EditorController::compactPictureTrack(std::string &err) {
    const std::string srcPath = m_session.basePath.empty() ? m_session.file : m_session.basePath;
    std::vector<uint8_t> before;
    if (!readAllBytes(toNativePath(srcPath), before, &err)) return false;
    try {
        auto after = sfm_core::compactPictureTrack(before);
        return reloadFromDmxBytes(after, m_session.frame, "Compact Track", err);
    } catch (const std::exception &e) {
        err = e.what();
        return false;
    }
}

void EditorController::setTrackSolo(const std::string &trackId) {
    m_session.soloSound = (m_session.soloSound == trackId) ? "" : trackId;
}

ClipDragPreview EditorController::computeClipSnapPreview(const std::string &guid, int proposedStart, int snapTicks) const {
    ClipDragPreview p;
    p.clipGuid = guid;
    p.proposedStart = proposedStart;
    for (const auto &c : m_session.clips) {
        if (c.id == guid) {
            p.origStart = c.begin;
            p.origDuration = c.end - c.begin;
            p.origOffset = c.state.offset;
            p.proposedDuration = p.origDuration;
            p.proposedOffset = p.origOffset;
            break;
        }
    }
    const int headTick = int(std::llround(double(m_session.frame) * 10000.0 / std::max(1.0, m_session.fps)));
    if (snapTicks > 0 && std::abs(proposedStart - headTick) <= snapTicks) {
        p.proposedStart = headTick;
        p.snapping = true;
        p.snapLabel = "Playhead";
    } else if (snapTicks > 0) {
        for (const auto &c : m_session.clips) {
            if (c.id == guid) continue;
            if (std::abs(proposedStart - c.end) <= snapTicks) {
                p.proposedStart = c.end;
                p.snapping = true;
                p.snapLabel = c.name + " end";
                break;
            }
            if (std::abs(proposedStart - c.begin) <= snapTicks) {
                p.proposedStart = c.begin;
                p.snapping = true;
                p.snapLabel = c.name + " start";
                break;
            }
        }
    }
    return p;
}

bool EditorController::setControlValue(size_t logIndex, float value) {
    if (logIndex >= m_session.floatLogs.size()) return false;
    auto &log = m_session.floatLogs[logIndex];
    const int headTick = int(std::llround(double(m_session.frame) * 10000.0 / std::max(1.0, m_session.fps)));
    if (m_selection.mode == EditorMode::Graph) {
        GraphCurveModel::insertOrUpdateKey(log, headTick, value);
    } else {
        for (size_t i = 0; i < std::min(log.times.size(), log.values.size()); ++i) {
            const float w = m_motion.weightAtTick(m_host, log.times[i]);
            log.values[i] += (value - log.values[i]) * w;
        }
    }
    GraphCurveModel::commitFloatLog(log);
    m_session.dirty = true;
    ++m_session.revision;
    return true;
}

bool EditorController::setTransformPosition(size_t txIndex, float x, float y, float z) {
    if (txIndex >= m_session.transforms.size()) return false;
    auto &tx = m_session.transforms[txIndex];
    if (!tx.ref.write) return false;
    PoseKey k{};
    k.tick = int(std::llround(double(m_session.frame) * 10000.0 / std::max(1.0, m_session.fps)));
    k.v[0] = x; k.v[1] = y; k.v[2] = z; k.v[3] = 0.f;
    tx.ref.write(tx.ref.transform, false, k);
    tx.position = k;
    m_session.dirty = true;
    ++m_session.revision;
    return true;
}

bool EditorController::setTransformRotation(size_t txIndex, float rx, float ry, float rz, float rw) {
    if (txIndex >= m_session.transforms.size()) return false;
    auto &tx = m_session.transforms[txIndex];
    if (!tx.ref.write) return false;
    PoseKey k{};
    k.tick = int(std::llround(double(m_session.frame) * 10000.0 / std::max(1.0, m_session.fps)));
    k.v[0] = rx; k.v[1] = ry; k.v[2] = rz; k.v[3] = rw;
    tx.ref.write(tx.ref.transform, true, k);
    tx.orientation = k;
    m_session.dirty = true;
    ++m_session.revision;
    return true;
}

bool EditorController::applyPreset(const PresetEntry &preset, float amount) {
    return m_presets.applyPreset(m_host, m_session, m_motion, m_selection.logIndexVector(),
                                 preset, amount, int(m_selection.mode));
}

bool EditorController::capturePreset(const std::string &group, const std::string &name) {
    return m_presets.capturePreset(m_session, group, name, m_selection.logIndexVector());
}

bool EditorController::insertGraphKeyAtPlayhead() {
    const int headTick = int(std::llround(double(m_session.frame) * 10000.0 / std::max(1.0, m_session.fps)));
    bool any = false;
    for (size_t idx : m_selection.selectedLogIndices) {
        if (idx >= m_session.floatLogs.size()) continue;
        auto &log = m_session.floatLogs[idx];
        const float v = GraphCurveModel::evaluateFloatKeys(log.times, log.values, headTick, log.neutral);
        if (GraphCurveModel::insertOrUpdateKey(log, headTick, v)) {
            GraphCurveModel::commitFloatLog(log);
            any = true;
        }
    }
    if (any) { m_session.dirty = true; ++m_session.revision; }
    return any;
}

bool EditorController::deleteGraphKeysAtPlayhead() {
    const int headTick = int(std::llround(double(m_session.frame) * 10000.0 / std::max(1.0, m_session.fps)));
    const int halfFrame = std::max(1, int(std::llround(5000.0 / std::max(1.0, m_session.fps))));
    bool any = false;
    for (size_t idx : m_selection.selectedLogIndices) {
        if (idx >= m_session.floatLogs.size()) continue;
        auto &log = m_session.floatLogs[idx];
        if (GraphCurveModel::deleteKeysInRange(log, headTick - halfFrame, headTick + halfFrame)) {
            GraphCurveModel::commitFloatLog(log);
            any = true;
        }
    }
    if (any) { m_session.dirty = true; ++m_session.revision; }
    return any;
}

bool EditorController::setGraphTangentPreset(TangentMode mode) {
    const int t0 = m_motion.selection.enabled ? m_motion.selection.ticks[0] : -2147483647;
    const int t1 = m_motion.selection.enabled ? m_motion.selection.ticks[3] : 2147483647;
    bool any = false;
    for (size_t idx : m_selection.selectedLogIndices) {
        if (idx >= m_session.floatLogs.size()) continue;
        auto &log = m_session.floatLogs[idx];
        if (GraphCurveModel::applyTangentPreset(log, t0, t1, mode)) {
            GraphCurveModel::commitFloatLog(log);
            any = true;
        }
    }
    if (any) { m_session.dirty = true; ++m_session.revision; }
    return any;
}

bool EditorController::flattenSelectedLayers(float threshold) {
    bool any = false;
    for (size_t idx : m_selection.selectedLogIndices) {
        if (idx >= m_session.floatLogs.size()) continue;
        auto &log = m_session.floatLogs[idx];
        std::vector<PoseKey> flat;
        if (GraphCurveModel::flattenLogLayer(m_host, m_session.film, log, threshold, flat) && !flat.empty()) {
            log.times.resize(flat.size());
            log.values.resize(flat.size());
            for (size_t i = 0; i < flat.size(); ++i) {
                log.times[i] = flat[i].tick;
                log.values[i] = flat[i].v[0];
            }
            GraphCurveModel::commitFloatLog(log);
            any = true;
        }
    }
    if (any) { m_session.dirty = true; ++m_session.revision; }
    return any;
}

bool EditorController::beginExport(const ExportSettings &cfg, std::string &err) {
    if (m_exporting) {
        err = "An export is already in progress.";
        return false;
    }
    if (!validateExportSize(cfg, err)) return false;
    m_exportCfg = cfg;
    if (m_exportCfg.fps <= 0.0) m_exportCfg.fps = m_session.fps > 0 ? m_session.fps : 24.0;
    if (m_exportCfg.endFrame < m_exportCfg.startFrame) m_exportCfg.endFrame = m_session.count - 1;
    m_exportFrame = m_exportCfg.startFrame;
    m_exportStop = 0;

    if (m_exportCfg.kind == ExportKind::Movie) {
        m_tempWavPath.clear();
        if (m_exportCfg.exportAudio) {
            const double dur = double(std::max(1, m_exportCfg.endFrame - m_exportCfg.startFrame + 1)) / m_exportCfg.fps;
            const double start = double(m_exportCfg.startFrame) / m_exportCfg.fps;
            std::vector<int16_t> pcm;
            m_audio.mixRange(m_session, start, dur, 44100, pcm);
            if (!pcm.empty()) {
                wchar_t tmp[MAX_PATH * 2]{};
                GetTempPathW(MAX_PATH * 2, tmp);
                m_tempWavPath = std::wstring(tmp) + L"sfm_export_audio.wav";
                if (!writeWavFile(m_tempWavPath, pcm.data(), pcm.size() / 2, 44100, 2)) {
                    m_tempWavPath.clear();
                }
            }
        }
        if (!m_videoPipe.open(m_exportCfg, m_tempWavPath, err)) {
            if (!m_tempWavPath.empty()) { DeleteFileW(m_tempWavPath.c_str()); m_tempWavPath.clear(); }
            return false;
        }
    }
    m_exporting = true;
    return true;
}

void EditorController::cancelExport() {
    if (!m_exporting) return;
    m_exportStop = 1;
    m_exporting = false;
    m_videoPipe.close();
    if (!m_tempWavPath.empty()) { DeleteFileW(m_tempWavPath.c_str()); m_tempWavPath.clear(); }
}

void EditorController::requestGameMode(bool enter) {
    m_inGame = enter;
    if (enter) {
        m_wantGameStart = true;
        m_pendingGameCmd = EnterGame;
    } else {
        m_recording = false;
    }
    if (m_observer) m_observer->onGameModeChanged(enter, enter ? "Entering game mode..." : "Returned to editor.");
}

void EditorController::startGameRecording(const GameRecordSettings &cfg) {
    m_gameRecordCfg = cfg;
    m_recording = true;
    m_pendingGameCmd = RecordGameCamera;
    if (m_observer) m_observer->onGameModeChanged(true, "Recording take...");
}

void EditorController::stopGameRecording(bool keep) {
    m_recording = false;
    if (m_observer) m_observer->onGameModeChanged(m_inGame, keep ? "Take recorded." : "Recording discarded.");
}

void EditorController::teleportPlayerToWorkCamera() {
    m_pendingGameCmd = TeleportToView;
}

void EditorController::submitConsoleCommand(const std::string &cmd) {
    if (m_consoleService.submit && !cmd.empty()) {
        m_consoleService.submit(cmd.c_str());
    }
}

void EditorController::clearConsole() {
    if (m_consoleService.clear) m_consoleService.clear();
}

void EditorController::clearConsoleLog() {
    m_consoleLog.clear();
}

std::vector<ElementRowInfo> EditorController::inspectElement(int handle, const std::string &arrayField, int offset) const {
    std::vector<ElementRowInfo> rows;
    if (!m_readElement) return rows;
    if (handle < 0) handle = m_inspectRoot;
    if (handle < 0) return rows;
    m_readElement(
        handle, arrayField.empty() ? nullptr : arrayField.c_str(), offset,
        [](void *ctx, char const *name, char const *kind, char const *value, int element, void const *guid, int count) {
            static_cast<std::vector<ElementRowInfo> *>(ctx)->push_back(
                ElementRowInfo{safeStr(name), safeStr(kind), safeStr(value), guidToHex(guid), element, count});
        },
        &rows);
    return rows;
}

ScriptResult EditorController::scriptDispatchTrampoline(const std::string &cmd, const ScriptArgs &args, std::string &err) {
    return C().handleScriptCall(cmd, args, err);
}

ScriptResult EditorController::handleScriptCall(const std::string &cmd, const ScriptArgs &args, std::string &err) {
    auto argStr = [&](size_t i) -> std::string {
        if (i >= args.size()) return {};
        if (const auto *s = std::get_if<std::string>(&args[i])) return *s;
        if (const auto *n = std::get_if<int>(&args[i])) return std::to_string(*n);
        if (const auto *d = std::get_if<double>(&args[i])) return std::to_string(*d);
        return {};
    };
    auto argInt = [&](size_t i, int def = 0) -> int {
        if (i >= args.size()) return def;
        if (const auto *n = std::get_if<int>(&args[i])) return *n;
        if (const auto *d = std::get_if<double>(&args[i])) return int(*d);
        return def;
    };
    auto argDouble = [&](size_t i, double def = 0.0) -> double {
        if (i >= args.size()) return def;
        if (const auto *d = std::get_if<double>(&args[i])) return *d;
        if (const auto *n = std::get_if<int>(&args[i])) return double(*n);
        return def;
    };

    if (cmd == "stdout") { logConsole(argStr(0), 220, 220, 220); return {}; }
    if (cmd == "stderr") { logConsole(argStr(0), 255, 130, 100); return {}; }
    // The shared Python API initializes its Qt widget bridge during startup.
    // Modern VGUI has no Qt objects, so its collections are empty and the
    // application handle is null. Ordinary Python and editor commands still run.
    if (cmd == "widget") {
        const auto operation = argStr(1);
        if (operation == "keyNames" || operation == "collect" || operation == "topWidgets")
            return ScriptResult::array();
        return {};
    }
    if (cmd == "selection") return ScriptResult::array();
    if (cmd == "has") return ScriptResult(m_ready);
    if (cmd == "frame" || cmd == "currentFrame") { return ScriptResult(m_session.frame); }
    if (cmd == "setFrame" || cmd == "seek") { setFrame(argInt(0, m_session.frame)); return ScriptResult(m_session.frame); }
    if (cmd == "frameCount") { return ScriptResult(m_session.count); }
    if (cmd == "fps") { return ScriptResult(m_session.fps); }
    if (cmd == "sessionPath") { return ScriptResult(m_session.file); }
    if (cmd == "mapName") { return ScriptResult(m_session.map); }
    if (cmd == "shotName") { return ScriptResult(m_session.shot); }
    if (cmd == "console") { submitConsoleCommand(argStr(0)); return ScriptResult(true); }
    if (cmd == "save") {
        const std::string p = argStr(0);
        const bool ok = p.empty()
                            ? saveSessionDmx(toNativePath(m_session.file), true, err)
                            : saveSessionDmx(toNativePath(p), true, err);
        return ScriptResult(ok);
    }
    if (cmd == "open") {
        const bool ok = requestOpenSession(argStr(0), err);
        return ScriptResult(ok);
    }
    if (cmd == "listControls") {
        ScriptResult arr = ScriptResult::array();
        for (const auto &fl : m_session.floatLogs) arr << ScriptResult(fl.name);
        return arr;
    }
    if (cmd == "getControl") {
        const std::string name = argStr(0);
        const int tick = int(std::llround(double(m_session.frame) * 10000.0 / std::max(1.0, m_session.fps)));
        for (const auto &fl : m_session.floatLogs) {
            if (fl.name == name) {
                return ScriptResult(double(GraphCurveModel::evaluateFloatKeys(fl.times, fl.values, tick, fl.neutral)));
            }
        }
        return ScriptResult(0.0);
    }
    if (cmd == "setControl") {
        const std::string name = argStr(0);
        const float val = float(argDouble(1, 0.0));
        for (size_t i = 0; i < m_session.floatLogs.size(); ++i) {
            if (m_session.floatLogs[i].name == name) {
                return ScriptResult(setControlValue(i, val));
            }
        }
        return ScriptResult(false);
    }
    if (cmd == "blade") { return ScriptResult(bladeAtPlayhead(argInt(0, 0) != 0, err)); }
    if (cmd == "undo") { return ScriptResult(undo(err)); }
    if (cmd == "redo") { return ScriptResult(redo(err)); }
    return ScriptResult();
}

bool EditorController::runPythonScript(const std::string &source, const std::string &filename) {
    return executePython(source, filename, 1, &EditorController::scriptDispatchTrampoline);
}

} // namespace sfm_core
