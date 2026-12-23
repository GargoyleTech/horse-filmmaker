#pragma once
#include "doc/session_state.h"
#include "editor_abi.h"
#include <array>
#include <string>
#include <utility>
#include <vector>

namespace sfm_core {

enum class TangentMode {
    Linear = 1,
    Flat = 2,
    Spline = 3,
    Step = 4,
    EaseIn = 5,
    EaseOut = 6,
    Clamped = 7,
    Weighted = 8
};

struct CurvePoint {
    float x = 0.f;
    float y = 0.f;
};

struct CurveBounds {
    int minTick = 0, maxTick = 10000;
    float minValue = 0.f, maxValue = 1.f;
};

class GraphCurveModel {
public:
    static float evaluateFloatKeys(const std::vector<int> &times,
                                   const std::vector<float> &values,
                                   int tick,
                                   float fallback = 0.f);

    static CurveBounds computeBounds(const FloatLogItem &log);

    static void tessellateFloatCurve(const FloatLogItem &log,
                                     int viewMinTick, int viewMaxTick,
                                     float viewMinVal, float viewMaxVal,
                                     int widthPx, int heightPx,
                                     std::vector<CurvePoint> &outPoints);

    static void tessellateLowerLayer(const EditorHostApi *host,
                                     const FloatLogItem &log,
                                     int viewMinTick, int viewMaxTick,
                                     float viewMinVal, float viewMaxVal,
                                     int widthPx, int heightPx,
                                     std::vector<CurvePoint> &outPoints);

    static bool insertOrUpdateKey(FloatLogItem &log, int tick, float value);
    static bool deleteKeysInRange(FloatLogItem &log, int minTick, int maxTick);
    static bool applyTangentPreset(FloatLogItem &log, int minTick, int maxTick, TangentMode mode);
    static bool applyNumericOp(FloatLogItem &log, int minTick, int maxTick, char op, float operand);
    static bool commitFloatLog(const FloatLogItem &log);
    static bool flattenLogLayer(const EditorHostApi *host, void *film, const FloatLogItem &log,
                                float threshold, std::vector<PoseKey> &outKeys);
};

class MotionEngine {
public:
    MotionRange selection;
    int falloffLeft = 6;
    int falloffRight = 6;

    float weightAtTick(const EditorHostApi *host, int tick) const;

    void tessellateFalloffOverlay(const EditorHostApi *host,
                                  int viewMinTick, int viewMaxTick,
                                  int widthPx, int heightPx,
                                  std::vector<CurvePoint> &outPoints) const;

    // Floating modification layer: snapshot baseline values before a gesture,
    // blend deltas smoothly over the active time selection, commit or cancel.
    struct BaselineEntry {
        size_t logIndex = 0;
        std::vector<int> times;
        std::vector<float> values;
    };

    bool beginGesture(const EditorSession &s, const std::vector<size_t> &logIndices);
    bool updateGesture(EditorSession &s, float delta, float weight);
    bool commitGesture(EditorSession &s);
    bool cancelGesture(EditorSession &s);
    bool hasActiveGesture() const { return m_active; }

    bool applyProceduralFilter(const EditorHostApi *host, EditorSession &s,
                               const std::vector<size_t> &logIndices,
                               int presetId, float strength, int seed);
    bool resampleOrReduce(const EditorHostApi *host, EditorSession &s,
                          const std::vector<size_t> &logIndices,
                          int option);

private:
    bool m_active = false;
    std::vector<BaselineEntry> m_baseline;
};

class PresetEngine {
public:
    PresetEngine();

    const std::vector<PresetEntry> &proceduralPresets() const { return m_procedural; }
    std::vector<PresetGroup> &userGroups() { return m_userGroups; }
    const std::vector<PresetGroup> &userGroups() const { return m_userGroups; }

    bool applyPreset(const EditorHostApi *host, EditorSession &s, MotionEngine &motion,
                     const std::vector<size_t> &logIndices,
                     const PresetEntry &preset, float amount, int mode);

    bool capturePreset(const EditorSession &s,
                       const std::string &groupName,
                       const std::string &presetName,
                       const std::vector<size_t> &logIndices);

private:
    std::vector<PresetEntry> m_procedural;
    std::vector<PresetGroup> m_userGroups;
};

} // namespace sfm_core
