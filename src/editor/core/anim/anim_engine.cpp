#include "anim_engine.h"
#include "math/weighted_curve.h"
#include <algorithm>
#include <cmath>

namespace sfm_core {

float GraphCurveModel::evaluateFloatKeys(const std::vector<int> &times,
                                         const std::vector<float> &values,
                                         int tick,
                                         float fallback) {
    const size_t n = std::min(times.size(), values.size());
    if (n == 0) return fallback;
    if (tick <= times[0]) return values[0];
    if (tick >= times[n - 1]) return values[n - 1];
    auto it = std::lower_bound(times.begin(), times.begin() + n, tick);
    const size_t i = size_t(it - times.begin());
    if (i == 0) return values[0];
    if (times[i] == tick) return values[i];
    const int dt = times[i] - times[i - 1];
    if (dt <= 0) return values[i];
    const float t = float(tick - times[i - 1]) / float(dt);
    return values[i - 1] + (values[i] - values[i - 1]) * t;
}

CurveBounds GraphCurveModel::computeBounds(const FloatLogItem &log) {
    CurveBounds b;
    const size_t n = std::min(log.times.size(), log.values.size());
    if (n == 0) {
        b.minTick = 0;
        b.maxTick = 10000;
        b.minValue = std::min(0.f, log.neutral);
        b.maxValue = std::max(1.f, log.neutral);
        return b;
    }
    b.minTick = log.times.front();
    b.maxTick = log.times.back();
    if (b.maxTick <= b.minTick) b.maxTick = b.minTick + 10000;
    b.minValue = log.values[0];
    b.maxValue = log.values[0];
    for (size_t i = 1; i < n; ++i) {
        b.minValue = std::min(b.minValue, log.values[i]);
        b.maxValue = std::max(b.maxValue, log.values[i]);
    }
    const float span = b.maxValue - b.minValue;
    if (span < 1e-4f) {
        b.minValue -= 0.5f;
        b.maxValue += 0.5f;
    } else {
        b.minValue -= span * 0.1f;
        b.maxValue += span * 0.1f;
    }
    return b;
}

void GraphCurveModel::tessellateFloatCurve(const FloatLogItem &log,
                                           int viewMinTick, int viewMaxTick,
                                           float viewMinVal, float viewMaxVal,
                                           int widthPx, int heightPx,
                                           std::vector<CurvePoint> &outPoints) {
    outPoints.clear();
    if (widthPx <= 1 || heightPx <= 1 || viewMaxTick <= viewMinTick || viewMaxVal <= viewMinVal) return;
    const int samples = std::clamp(widthPx / 2, 16, 512);
    outPoints.reserve(size_t(samples) + 1);
    const double tickSpan = double(viewMaxTick - viewMinTick);
    const float valSpan = viewMaxVal - viewMinVal;

    for (int i = 0; i <= samples; ++i) {
        const float u = float(i) / float(samples);
        const int tick = viewMinTick + int(std::llround(double(u) * tickSpan));
        float val = log.neutral;
        if (log.log.sampleCurve) {
            val = log.log.sampleCurve(log.log, tick);
        } else {
            val = evaluateFloatKeys(log.times, log.values, tick, log.neutral);
        }
        const float x = u * float(widthPx);
        const float y = (1.f - (val - viewMinVal) / valSpan) * float(heightPx);
        outPoints.push_back(CurvePoint{x, y});
    }
}

void GraphCurveModel::tessellateLowerLayer(const EditorHostApi *host,
                                           const FloatLogItem &log,
                                           int viewMinTick, int viewMaxTick,
                                           float viewMinVal, float viewMaxVal,
                                           int widthPx, int heightPx,
                                           std::vector<CurvePoint> &outPoints) {
    (void)host;
    outPoints.clear();
    if (!log.log.below || log.log.layerCount <= 1) return;
    if (widthPx <= 1 || heightPx <= 1 || viewMaxTick <= viewMinTick || viewMaxVal <= viewMinVal) return;
    const int samples = std::clamp(widthPx / 4, 16, 256);
    const double tickSpan = double(viewMaxTick - viewMinTick);
    const float valSpan = viewMaxVal - viewMinVal;
    for (int i = 0; i <= samples; ++i) {
        const float u = float(i) / float(samples);
        const int tick = viewMinTick + int(std::llround(double(u) * tickSpan));
        float v[4]{};
        if (!log.log.below(log.log, tick, v)) continue;
        const float x = u * float(widthPx);
        const float y = (1.f - (v[0] - viewMinVal) / valSpan) * float(heightPx);
        outPoints.push_back(CurvePoint{x, y});
    }
}

bool GraphCurveModel::insertOrUpdateKey(FloatLogItem &log, int tick, float value) {
    auto it = std::lower_bound(log.times.begin(), log.times.end(), tick);
    const size_t idx = size_t(it - log.times.begin());
    if (it != log.times.end() && *it == tick) {
        if (idx < log.values.size()) log.values[idx] = value;
        else log.values.push_back(value);
        return true;
    }
    log.times.insert(it, tick);
    if (idx <= log.values.size()) log.values.insert(log.values.begin() + idx, value);
    else log.values.push_back(value);
    if (!log.curveWords.empty()) {
        if (idx <= log.curveWords.size()) log.curveWords.insert(log.curveWords.begin() + idx, 0);
        else log.curveWords.push_back(0);
    }
    return true;
}

bool GraphCurveModel::deleteKeysInRange(FloatLogItem &log, int minTick, int maxTick) {
    if (log.times.empty()) return false;
    std::vector<int> nt, nc;
    std::vector<float> nv;
    bool removed = false;
    for (size_t i = 0; i < std::min(log.times.size(), log.values.size()); ++i) {
        if (log.times[i] >= minTick && log.times[i] <= maxTick) {
            removed = true;
            continue;
        }
        nt.push_back(log.times[i]);
        nv.push_back(log.values[i]);
        if (i < log.curveWords.size()) nc.push_back(log.curveWords[i]);
    }
    if (!removed) return false;
    log.times = std::move(nt);
    log.values = std::move(nv);
    if (!log.curveWords.empty()) log.curveWords = std::move(nc);
    return true;
}

bool GraphCurveModel::applyTangentPreset(FloatLogItem &log, int minTick, int maxTick, TangentMode mode) {
    if (log.times.empty()) return false;
    if (log.curveWords.size() != log.times.size()) log.curveWords.assign(log.times.size(), 0);
    int code = 0;
    switch (mode) {
        case TangentMode::Linear: code = 0; break;
        case TangentMode::Flat: code = 1; break;
        case TangentMode::Spline: code = 7; break;
        case TangentMode::Step: code = 15; break;
        case TangentMode::EaseIn: code = 2; break;
        case TangentMode::EaseOut: code = 3; break;
        case TangentMode::Clamped: code = 4; break;
        case TangentMode::Weighted: code = 7; break;
    }
    const int word = (code << 8) | code;
    bool changed = false;
    for (size_t i = 0; i < log.times.size(); ++i) {
        if (log.times[i] >= minTick && log.times[i] <= maxTick) {
            log.curveWords[i] = (mode == TangentMode::Step) ? ((log.curveWords[i] & 0xFF00) | 15) : word;
            changed = true;
        }
    }
    return changed;
}

bool GraphCurveModel::applyNumericOp(FloatLogItem &log, int minTick, int maxTick, char op, float operand) {
    bool changed = false;
    const size_t n = std::min(log.times.size(), log.values.size());
    for (size_t i = 0; i < n; ++i) {
        if (log.times[i] < minTick || log.times[i] > maxTick) continue;
        float &v = log.values[i];
        switch (op) {
            case '=': v = operand; break;
            case '+': v += operand; break;
            case '-': v -= operand; break;
            case '*': v *= operand; break;
            case '/': if (std::abs(operand) > 1e-6f) v /= operand; break;
            default: continue;
        }
        changed = true;
    }
    return changed;
}

bool GraphCurveModel::commitFloatLog(const FloatLogItem &log) {
    const int n = int(std::min(log.times.size(), log.values.size()));
    if (log.log.writeCurve && log.curveWords.size() == size_t(n)) {
        log.log.writeCurve(log.log, n, log.times.data(), log.values.data(), log.curveWords.data());
        return true;
    }
    if (log.log.write) {
        log.log.write(log.log, n, log.times.data(), log.values.data());
        return true;
    }
    return false;
}

bool GraphCurveModel::flattenLogLayer(const EditorHostApi *host, void *film, const FloatLogItem &log,
                                      float threshold, std::vector<PoseKey> &outKeys) {
    outKeys.clear();
    if (!host || !host->QtFlattenLog || !film || log.guid.size() != 16) return false;
    bool leftInf = false, rightInf = false;
    return host->QtFlattenLog(
        film, log.guid.data(), threshold, 0, 0, &outKeys,
        [](void *ctx, const PoseKey &k) {
            static_cast<std::vector<PoseKey> *>(ctx)->push_back(k);
        },
        leftInf, rightInf);
}

float MotionEngine::weightAtTick(const EditorHostApi *host, int tick) const {
    if (!selection.enabled) return 1.f;
    const int *t = selection.ticks;
    if (tick < t[0] || tick > t[3]) return 0.f;
    if (tick >= t[1] && tick <= t[2]) return 1.f;
    if (tick < t[1]) {
        const float span = float(t[1] - t[0]);
        if (span <= 0.f) return 1.f;
        const float u = float(tick - t[0]) / span;
        return (host && host->QtMotionFalloff) ? host->QtMotionFalloff(u, falloffLeft) : u;
    }
    const float span = float(t[3] - t[2]);
    if (span <= 0.f) return 1.f;
    const float u = 1.f - float(tick - t[2]) / span;
    return (host && host->QtMotionFalloff) ? host->QtMotionFalloff(u, falloffRight) : u;
}

void MotionEngine::tessellateFalloffOverlay(const EditorHostApi *host,
                                            int viewMinTick, int viewMaxTick,
                                            int widthPx, int heightPx,
                                            std::vector<CurvePoint> &outPoints) const {
    outPoints.clear();
    if (!selection.enabled || widthPx <= 1 || heightPx <= 1 || viewMaxTick <= viewMinTick) return;
    const int samples = std::clamp(widthPx / 3, 16, 384);
    outPoints.reserve(size_t(samples) + 1);
    const double tickSpan = double(viewMaxTick - viewMinTick);
    for (int i = 0; i <= samples; ++i) {
        const float u = float(i) / float(samples);
        const int tick = viewMinTick + int(std::llround(double(u) * tickSpan));
        const float w = std::clamp(weightAtTick(host, tick), 0.f, 1.f);
        outPoints.push_back(CurvePoint{u * float(widthPx), (1.f - w) * float(heightPx)});
    }
}

bool MotionEngine::beginGesture(const EditorSession &s, const std::vector<size_t> &logIndices) {
    m_baseline.clear();
    for (size_t idx : logIndices) {
        if (idx >= s.floatLogs.size()) continue;
        const auto &log = s.floatLogs[idx];
        m_baseline.push_back(BaselineEntry{idx, log.times, log.values});
    }
    m_active = !m_baseline.empty();
    return m_active;
}

bool MotionEngine::updateGesture(EditorSession &s, float delta, float weight) {
    if (!m_active) return false;
    for (const auto &b : m_baseline) {
        if (b.logIndex >= s.floatLogs.size()) continue;
        auto &log = s.floatLogs[b.logIndex];
        log.times = b.times;
        log.values = b.values;
        for (size_t i = 0; i < std::min(log.times.size(), log.values.size()); ++i) {
            const float w = weightAtTick(nullptr, log.times[i]) * weight;
            log.values[i] += delta * w;
        }
        GraphCurveModel::commitFloatLog(log);
    }
    return true;
}

bool MotionEngine::commitGesture(EditorSession &s) {
    if (!m_active) return false;
    m_baseline.clear();
    m_active = false;
    s.dirty = true;
    ++s.revision;
    return true;
}

bool MotionEngine::cancelGesture(EditorSession &s) {
    if (!m_active) return false;
    for (const auto &b : m_baseline) {
        if (b.logIndex >= s.floatLogs.size()) continue;
        auto &log = s.floatLogs[b.logIndex];
        log.times = b.times;
        log.values = b.values;
        GraphCurveModel::commitFloatLog(log);
    }
    m_baseline.clear();
    m_active = false;
    return true;
}

bool MotionEngine::applyProceduralFilter(const EditorHostApi *host, EditorSession &s,
                                         const std::vector<size_t> &logIndices,
                                         int presetId, float strength, int seed) {
    if (!host || !host->QtFilterMotion || logIndices.empty()) return false;
    MotionFilter f{};
    f.preset = presetId;
    f.seed = seed;
    for (int i = 0; i < 4; ++i) f.edge[i] = selection.ticks[i];
    f.interval = s.motionDefaults.interval;
    f.frame = s.frame;
    f.iterations = s.motionDefaults.smoothPasses;
    f.stagger = s.motionDefaults.stagger;
    f.falloff[0] = falloffLeft;
    f.falloff[1] = falloffRight;
    f.scale = strength;

    bool any = false;
    for (size_t idx : logIndices) {
        if (idx >= s.floatLogs.size()) continue;
        auto &log = s.floatLogs[idx];
        const size_t n = std::min(log.times.size(), log.values.size());
        std::vector<PoseKey> keys(n);
        for (size_t i = 0; i < n; ++i) {
            keys[i].tick = log.times[i];
            keys[i].v[0] = log.values[i];
        }
        std::vector<PoseKey> out;
        if (host->QtFilterMotion(
                log.log, f, 1, keys.data(), int(keys.size()), nullptr, 0, &out,
                [](void *ctx, const PoseKey &k) {
                    static_cast<std::vector<PoseKey> *>(ctx)->push_back(k);
                }) && !out.empty()) {
            log.times.resize(out.size());
            log.values.resize(out.size());
            for (size_t i = 0; i < out.size(); ++i) {
                log.times[i] = out[i].tick;
                log.values[i] = out[i].v[0];
            }
            GraphCurveModel::commitFloatLog(log);
            any = true;
        }
    }
    if (any) {
        s.dirty = true;
        ++s.revision;
    }
    return any;
}

bool MotionEngine::resampleOrReduce(const EditorHostApi *host, EditorSession &s,
                                    const std::vector<size_t> &logIndices,
                                    int option) {
    if (!host || logIndices.empty()) return false;
    bool any = false;
    for (size_t idx : logIndices) {
        if (idx >= s.floatLogs.size()) continue;
        auto &log = s.floatLogs[idx];
        std::vector<PoseKey> out;
        auto sink = [](void *ctx, const PoseKey &k) {
            static_cast<std::vector<PoseKey> *>(ctx)->push_back(k);
        };
        const bool ok = (option < 0)
                            ? (host->QtMotionReduce && host->QtMotionReduce(log.log, 1, selection.ticks, &out, sink))
                            : (host->QtMotionResample &&
                               host->QtMotionResample(log.log, 1, option, selection.ticks, nullptr, 0, &out, sink));
        if (ok && !out.empty()) {
            log.times.resize(out.size());
            log.values.resize(out.size());
            for (size_t i = 0; i < out.size(); ++i) {
                log.times[i] = out[i].tick;
                log.values[i] = out[i].v[0];
            }
            GraphCurveModel::commitFloatLog(log);
            any = true;
        }
    }
    if (any) {
        s.dirty = true;
        ++s.revision;
    }
    return any;
}

PresetEngine::PresetEngine() {
    static const char *const kNames[] = {
        "Zero", "Default", "Half", "One", "Playhead", "Reveal",
        "Jitter", "Smooth", "Stagger", "Hold", "Release", "Steady", "Ramp", "Round"
    };
    for (int i = 0; i < int(sizeof(kNames) / sizeof(kNames[0])); ++i) {
        PresetEntry e;
        e.name = kNames[i];
        e.group = "Procedural";
        e.procedural = true;
        e.proceduralId = i;
        m_procedural.push_back(std::move(e));
    }
}

bool PresetEngine::applyPreset(const EditorHostApi *host, EditorSession &s, MotionEngine &motion,
                               const std::vector<size_t> &logIndices,
                               const PresetEntry &preset, float amount, int mode) {
    if (logIndices.empty()) return false;
    const float w = std::clamp(amount, 0.f, 1.f);
    if (preset.procedural && preset.proceduralId >= 6) {
        return motion.applyProceduralFilter(host, s, logIndices, preset.proceduralId, w, 1337);
    }

    const int headTick = int(std::llround(double(s.frame) * 10000.0 / std::max(1.0, s.fps)));
    for (size_t idx : logIndices) {
        if (idx >= s.floatLogs.size()) continue;
        auto &log = s.floatLogs[idx];
        auto targetFor = [&](float cur) -> float {
            if (!preset.procedural) {
                auto it = preset.scalarValues.find(log.name);
                return it != preset.scalarValues.end() ? it->second : cur;
            }
            switch (preset.proceduralId) {
                case 0: return 0.f;           // Zero
                case 1: return log.neutral;   // Default
                case 2: return 0.5f;          // Half
                case 3: return 1.f;           // One
                case 4: return GraphCurveModel::evaluateFloatKeys(log.times, log.values, headTick, log.neutral);
                default: return cur;
            }
        };
        if (mode == 2) {
            // Graph mode: edit key at playhead
            const float cur = GraphCurveModel::evaluateFloatKeys(log.times, log.values, headTick, log.neutral);
            const float target = targetFor(cur);
            GraphCurveModel::insertOrUpdateKey(log, headTick, cur + (target - cur) * w);
        } else {
            // Motion/Clip mode: blend across active time selection
            for (size_t i = 0; i < std::min(log.times.size(), log.values.size()); ++i) {
                const float mw = motion.weightAtTick(host, log.times[i]) * w;
                const float target = targetFor(log.values[i]);
                log.values[i] += (target - log.values[i]) * mw;
            }
        }
        GraphCurveModel::commitFloatLog(log);
    }
    s.dirty = true;
    ++s.revision;
    return true;
}

bool PresetEngine::capturePreset(const EditorSession &s,
                                 const std::string &groupName,
                                 const std::string &presetName,
                                 const std::vector<size_t> &logIndices) {
    if (presetName.empty() || logIndices.empty()) return false;
    PresetEntry entry;
    entry.name = presetName;
    entry.group = groupName.empty() ? "User" : groupName;
    const int headTick = int(std::llround(double(s.frame) * 10000.0 / std::max(1.0, s.fps)));
    for (size_t idx : logIndices) {
        if (idx >= s.floatLogs.size()) continue;
        const auto &log = s.floatLogs[idx];
        entry.scalarValues[log.name] = GraphCurveModel::evaluateFloatKeys(log.times, log.values, headTick, log.neutral);
    }
    for (auto &g : m_userGroups) {
        if (g.name == entry.group) {
            g.presets.push_back(std::move(entry));
            return true;
        }
    }
    PresetGroup ng;
    ng.name = entry.group;
    ng.presets.push_back(std::move(entry));
    m_userGroups.push_back(std::move(ng));
    return true;
}

} // namespace sfm_core
