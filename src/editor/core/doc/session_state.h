#pragma once
#include "editor_types.h"
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace sfm_core {

struct Clip {
    int lane = 0, begin = 0, end = 0;
    std::string track, name, id, timeId, trackId, wave, note, clipType;
    std::string gameAlias;
    int gamePitch = 100, gameLevel = 0;
    uint32_t tintRgba = 0xFF4A6FA5u;
    QtClipRef ref{};
    ClipState original{}, state{};
    bool added = false, showWave = false;
    int elementHandle = -1;
    std::vector<uint8_t> triggerText;
    std::string triggerId;
    bool armed = false, active = false;
    SoundSettings baseMix{}, mix{};

    int filmTime(int frame, double fps) const;
    int frameAt(int localTick, double fps) const;
};

struct Lane {
    std::string name, id, group = "Sound", groupKey, rawName;
    SoundBinding binding{};
    bool added = false;
    bool synched = false, collapsed = false, synchedOrig = false, collapsedOrig = false;
    float originalGain = 1.f;
    bool originalMute = false;
    int kind = 1; // DmeClipType_t: 0=channels, 1=sound, 2=overlay/fx, 3=film
    std::vector<Clip> elements;
};

struct TimelineGroup {
    std::string parent, name, title;
    int handle = -1, count = 0;
    bool picture = false, muted = false, visible = true;
};

struct SceneItem {
    int kind = 0; // category
    int id = -1;
    std::string name, type, info;
    int target = -1;
    std::string animationSet;
};

struct RecordedModel {
    std::string shot, name, path;
    int handle = -1;
    bool canInstall = false;
};

struct ControlGroupInfo {
    std::string guid, path;
    int order = 0;
    uint32_t color = 0;
};

struct BoneGroupInfo {
    std::string id, path;
    uint32_t color = 0;
};

struct StereoPair {
    int shot = -1;
    std::string leftLayer, rightLayer, label;
};

struct LightItem {
    std::string shotGuid, idGuid, name;
    int handle = -1;
    LightState state{};
    std::set<std::string> drivenAttrs;
};

struct SceneCameraItem {
    int shot = -1, handle = -1;
    std::string name, idGuid, transformGuid;
    bool active = false;
};

struct FloatLogItem {
    QtLog log{};
    int shot = -1, model = -1;
    std::string group, name, guid;
    std::vector<int> times;
    std::vector<float> values;
    std::vector<int> curveWords;
    std::vector<int> bookmarks;
    float neutral = 0.f;
};

struct TransformItem {
    std::string idGuid, name;
    int shot = -1, model = -1, bone = -1;
    TransformRef ref{};
    PoseKey position{}, orientation{};
    std::vector<PoseKey> posKeys, rotKeys;
    QtLog posLog{}, rotLog{};
    bool hasPosLayer = false, hasRotLayer = false;
    bool posCurved = false, rotCurved = false;
};

struct WaveData {
    std::string path;
    int sampleRate = 44100;
    int channels = 1;
    std::vector<float> samples; // interleaved normalized [-1, 1]
};

struct BookmarkEntry {
    std::string guid, name, note;
    int time = 0, duration = 0;
};

struct BookmarkSetData {
    std::string guid, name;
    std::vector<BookmarkEntry> marks;
};

struct ConsoleEntry {
    std::string text;
    uint8_t r = 220, g = 220, b = 220;
};

struct PresetEntry {
    std::string name;
    std::string group;
    bool procedural = false;
    int proceduralId = -1;
    std::map<std::string, float> scalarValues;
    std::map<std::string, std::array<float, 3>> posValues;
    std::map<std::string, std::array<float, 4>> rotValues;
};

struct PresetGroup {
    std::string name;
    std::string ownerModel;
    bool visible = true;
    bool readOnly = false;
    std::vector<PresetEntry> presets;
};

struct EditorSession {
    std::map<std::string, RecordedModel> recorded;
    std::map<std::string, TimelineGroup> timelineGroups;
    std::vector<std::string> groupOrder;
    int pictureHandle = -1;
    std::string pictureGroupId, pictureName;
    bool pictureGroupMuted = false, pictureVisible = true;

    std::string soloSound;
    std::map<int, std::string> soloOther;
    std::map<int, Lane> tracks;
    std::vector<Clip> clips;
    std::vector<SceneItem> items;
    std::map<int, std::map<std::string, float>> weights;
    std::vector<ControlGroupInfo> controlGroups;
    std::vector<BoneGroupInfo> boneGroups;
    std::vector<StereoPair> stereoPairs;
    std::map<std::string, LightItem> lights;
    std::vector<SceneCameraItem> cameras;
    std::vector<FloatLogItem> floatLogs;
    std::vector<TransformItem> transforms;
    std::map<std::string, WaveData> waves;
    std::vector<BookmarkSetData> bookmarkSets;
    int activeBookmarkSet = 0;
    QtMarkHost markHost{};
    std::string markHostId;

    void *film = nullptr;
    std::string file, basePath, map, shot, camera, sequence;
    std::string adjustmentPath;
    int shotTicks = 0;
    std::vector<uint8_t> fingerprint, basis, diskHash;
    int count = 0, frame = 0, shotId = -1, revision = 0, lanes = 0, clipRevision = 0, audioRevision = 0;
    double fps = 24.0;
    int playIn = 0, playEnd = 0;
    float fov = 45.f, tone = 1.f;
    bool playing = false, looping = true, dirty = false;
    bool useWorkCamera = false, showSecondary = false;
    bool lightingEnabled = true, progressiveRefinement = true;
    CameraPose scenePose{}, workPose{}, secondaryPose{};
    bool hasWorkPose = false;

    std::map<std::string, float> edits;
    std::map<int, std::string> ids, originalModels;
    std::map<int, ShotCameraHost> cameraHosts;
    std::map<std::string, ModelHost> modelHosts;
    SoundTrackHost trackHost{};
    MotionRecipe motionDefaults{}, originalMotion{};
    std::string modPath;

    bool inheritedMute(const Clip &clip) const;
    bool excludedBySolo(const Clip &clip) const;
    std::string uid(int id) const;
    std::string prefix() const;
    std::string flexKey(int id, const std::string &name) const;
    float getEdit(const std::string &key, float fallback) const;
    void clearRuntimeData();
};

// Adjustment file persistence: writes .sfmedit; reads .sfmedit or legacy .sfmqt.
bool saveAdjustments(const EditorSession &s, const std::wstring &path, std::string *err = nullptr);
bool loadAdjustments(EditorSession &s, const std::wstring &path, std::string *err = nullptr);

// Structural undo/redo journal storing self-contained DMX snapshots on disk.
class StructuralJournal {
public:
    struct Snapshot {
        std::wstring path;
        std::string sha256Hex;
        int frame = 0;
        std::string label;
        ~Snapshot();
    };

    void clear();
    bool pushBeforeAfter(const std::vector<uint8_t> &beforeBytes,
                         const std::vector<uint8_t> &afterBytes,
                         int beforeFrame, int afterFrame,
                         const std::string &label);
    bool canUndo() const { return !m_back.empty(); }
    bool canRedo() const { return !m_forward.empty(); }
    bool undo(std::wstring &outDmxPath, int &outFrame, std::string &outLabel);
    bool redo(std::wstring &outDmxPath, int &outFrame, std::string &outLabel);
    std::vector<std::string> undoLabels() const;
    std::vector<std::string> redoLabels() const;
    void setMaxDepth(size_t depth) { m_maxDepth = depth ? depth : 1; }

private:
    struct Step {
        std::shared_ptr<Snapshot> from;
        std::shared_ptr<Snapshot> to;
        std::string label;
    };
    static std::shared_ptr<Snapshot> writeSnapshot(const std::vector<uint8_t> &bytes, int frame, const std::string &label);
    std::vector<Step> m_back;
    std::vector<Step> m_forward;
    size_t m_maxDepth = 32;
};

} // namespace sfm_core
