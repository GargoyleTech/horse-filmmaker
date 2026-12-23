#include "session_state.h"
#include "base/core_ini.h"
#include "base/core_util.h"
#include <windows.h>
#include <cmath>
#include <cstdio>

namespace sfm_core {

int Clip::filmTime(int frame, double fps) const {
    if (!(fps > 0)) fps = 24.0;
    const int global = int(std::llround(double(frame) * 10000.0 / fps));
    return ref.tick ? ref.tick(ref.film, global) : global;
}

int Clip::frameAt(int localTick, double fps) const {
    if (!(fps > 0)) fps = 24.0;
    const int global = ref.global ? ref.global(ref.film, localTick) : localTick;
    return int(std::llround(double(global) * fps / 10000.0));
}

bool EditorSession::inheritedMute(const Clip &clip) const {
    if (!clip.lane) return pictureGroupMuted;
    auto it = tracks.find(clip.lane);
    return (it != tracks.end() && it->second.binding.groupMuted) ||
           (pictureGroupMuted && clip.ref.ownerShot != nullptr);
}

bool EditorSession::excludedBySolo(const Clip &clip) const {
    return clip.lane && !soloSound.empty() && soloSound != clip.trackId;
}

std::string EditorSession::uid(int id) const {
    auto it = ids.find(id);
    return it == ids.end() ? std::to_string(id) : it->second;
}

std::string EditorSession::prefix() const {
    return uid(shotId) + "/";
}

std::string EditorSession::flexKey(int id, const std::string &name) const {
    return prefix() + uid(id) + "/" + name;
}

float EditorSession::getEdit(const std::string &key, float fallback) const {
    auto it = edits.find(key);
    return it == edits.end() ? fallback : it->second;
}

void EditorSession::clearRuntimeData() {
    recorded.clear();
    timelineGroups.clear();
    groupOrder.clear();
    pictureHandle = -1;
    pictureGroupId.clear();
    pictureName.clear();
    pictureGroupMuted = false;
    pictureVisible = true;
    soloSound.clear();
    soloOther.clear();
    tracks.clear();
    clips.clear();
    items.clear();
    weights.clear();
    controlGroups.clear();
    boneGroups.clear();
    stereoPairs.clear();
    lights.clear();
    cameras.clear();
    floatLogs.clear();
    transforms.clear();
    waves.clear();
    bookmarkSets.clear();
    activeBookmarkSet = 0;
    markHost = {};
    markHostId.clear();
    ids.clear();
    originalModels.clear();
    cameraHosts.clear();
    modelHosts.clear();
    trackHost = {};
    edits.clear();
    film = nullptr;
    hasWorkPose = false;
    playing = false;
    dirty = false;
}

bool saveAdjustments(const EditorSession &s, const std::wstring &path, std::string *err) {
    CoreIni out;
    const std::string basis = s.basePath.empty() ? s.file : s.basePath;
    out.setString("Session", basis);
    out.setString("Fingerprint", bytesToHex(s.fingerprint.data(), s.fingerprint.size()));
    out.setInt("Frames", s.count);
    out.setString("SessionPathHex", bytesToHex(reinterpret_cast<const uint8_t *>(basis.data()), basis.size()));
    out.setString("SessionMap", s.map);
    out.setInt("PlayIn", s.playIn);
    out.setInt("PlayEnd", s.playEnd);
    out.setInt("MotionFalloffLeft", s.motionDefaults.falloff[0]);
    out.setInt("MotionFalloffRight", s.motionDefaults.falloff[1]);
    std::string sel = std::to_string(s.motionDefaults.selection.ticks[0]) + "," +
                      std::to_string(s.motionDefaults.selection.ticks[1]) + "," +
                      std::to_string(s.motionDefaults.selection.ticks[2]) + "," +
                      std::to_string(s.motionDefaults.selection.ticks[3]) + "," +
                      std::to_string(int(s.motionDefaults.selection.relative));
    out.setString("MotionSelection", sel);
    for (const auto &kv : s.edits) {
        out.setDouble("Adjustments/" + kv.first, double(kv.second));
    }
    if (!out.saveFile(path)) {
        if (err) *err = "Could not write adjustment file.";
        return false;
    }
    return true;
}

bool loadAdjustments(EditorSession &s, const std::wstring &path, std::string *err) {
    CoreIni ini;
    if (!ini.loadFile(path)) {
        if (err) *err = "Could not read adjustment file.";
        return false;
    }
    if (ini.contains("PlayIn")) s.playIn = ini.getInt("PlayIn", s.playIn);
    if (ini.contains("PlayEnd")) s.playEnd = ini.getInt("PlayEnd", s.playEnd);
    if (ini.contains("MotionFalloffLeft")) s.motionDefaults.falloff[0] = ini.getInt("MotionFalloffLeft", 6);
    if (ini.contains("MotionFalloffRight")) s.motionDefaults.falloff[1] = ini.getInt("MotionFalloffRight", 6);
    if (ini.contains("MotionSelection")) {
        const std::string raw = ini.getString("MotionSelection");
        int v[5] = {-2147483647, -2147483647, 2147483647, 2147483647, 0};
        if (std::sscanf(raw.c_str(), "%d,%d,%d,%d,%d", &v[0], &v[1], &v[2], &v[3], &v[4]) >= 4) {
            for (int i = 0; i < 4; ++i) s.motionDefaults.selection.ticks[i] = v[i];
            s.motionDefaults.selection.relative = (v[4] != 0);
        }
    }
    return true;
}

StructuralJournal::Snapshot::~Snapshot() {
    if (!path.empty()) {
        DeleteFileW(path.c_str());
    }
}

std::shared_ptr<StructuralJournal::Snapshot> StructuralJournal::writeSnapshot(
    const std::vector<uint8_t> &bytes, int frame, const std::string &label) {
    static uint64_t seq = 0;
    wchar_t base[MAX_PATH * 2]{};
    DWORD n = GetFullPathNameW(L"..", MAX_PATH * 2, base, nullptr);
    std::wstring dir = (n > 0 && n < MAX_PATH * 2) ? std::wstring(base, n) : L".";
    while (!dir.empty() && (dir.back() == L'\\' || dir.back() == L'/')) dir.pop_back();
    wchar_t fname[96]{};
    std::swprintf(fname, 96, L"\\sfm-edit-%lu-%llu.dmx", GetCurrentProcessId(),
                  static_cast<unsigned long long>(++seq));
    std::wstring full = dir + fname;
    if (!writeAllBytesAtomic(full, bytes.data(), bytes.size(), true)) {
        return nullptr;
    }
    auto snap = std::make_shared<Snapshot>();
    snap->path = full;
    const auto digest = sha256Bytes(bytes.data(), bytes.size());
    snap->sha256Hex = bytesToHex(digest.data(), digest.size());
    snap->frame = frame;
    snap->label = label;
    return snap;
}

void StructuralJournal::clear() {
    m_back.clear();
    m_forward.clear();
}

bool StructuralJournal::pushBeforeAfter(const std::vector<uint8_t> &beforeBytes,
                                        const std::vector<uint8_t> &afterBytes,
                                        int beforeFrame, int afterFrame,
                                        const std::string &label) {
    auto from = writeSnapshot(beforeBytes, beforeFrame, label);
    auto to = writeSnapshot(afterBytes, afterFrame, label);
    if (!from || !to) return false;
    m_forward.clear();
    m_back.push_back(Step{std::move(from), std::move(to), label});
    while (m_back.size() > m_maxDepth) {
        m_back.erase(m_back.begin());
    }
    return true;
}

bool StructuralJournal::undo(std::wstring &outDmxPath, int &outFrame, std::string &outLabel) {
    if (m_back.empty()) return false;
    Step step = std::move(m_back.back());
    m_back.pop_back();
    outDmxPath = step.from->path;
    outFrame = step.from->frame;
    outLabel = step.label;
    m_forward.push_back(std::move(step));
    return true;
}

bool StructuralJournal::redo(std::wstring &outDmxPath, int &outFrame, std::string &outLabel) {
    if (m_forward.empty()) return false;
    Step step = std::move(m_forward.back());
    m_forward.pop_back();
    outDmxPath = step.to->path;
    outFrame = step.to->frame;
    outLabel = step.label;
    m_back.push_back(std::move(step));
    return true;
}

std::vector<std::string> StructuralJournal::undoLabels() const {
    std::vector<std::string> out;
    out.reserve(m_back.size());
    for (auto it = m_back.rbegin(); it != m_back.rend(); ++it) out.push_back(it->label);
    return out;
}

std::vector<std::string> StructuralJournal::redoLabels() const {
    std::vector<std::string> out;
    out.reserve(m_forward.size());
    for (auto it = m_forward.rbegin(); it != m_forward.rend(); ++it) out.push_back(it->label);
    return out;
}

} // namespace sfm_core
