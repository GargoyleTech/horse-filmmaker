#pragma once

#include <cstring>
#include <vector>
#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"
#include "animation_vector.h"

// Restricted read-only adapter for the converter-restored untyped fixture.
// SDK cstrike15 dmattributetypes.h declares AT_TIME_ARRAY -> DmeTime_t and
// AT_VECTOR3_ARRAY -> Vector. DmeTime_t::GetTenthsOfMS returns its integer
// tick value; do not parse the fixture's rounded text time independently.
// Restored layers have finite bounds. Live typed layers with transient infinite
// bounds, compression and curve info are outside this adapter's contract.
// This does not schedule channels, transform time, or write target attributes.
namespace sfm_animation_vector {
inline bool HasType(const CDmElement* element, const char* name, DmAttributeType_t type) {
    const auto* attr = element ? element->GetAttribute(name) : nullptr;
    return attr && attr->GetType() == type;
}
inline bool ElementType(const CDmElement* element, const char* type) {
    return element && element->GetTypeString() && std::strcmp(element->GetTypeString(), type) == 0;
}

inline bool EvaluateChannel(const CDmElement* channel, std::int32_t localTicks, Vec3& out) {
    if (!ElementType(channel, "DmeChannel") || !HasType(channel, "mode", AT_INT) ||
        channel->GetValue<int>("mode") != 3 || !HasType(channel, "log", AT_ELEMENT)) return false;
    const auto* log = channel->GetValueElement<CDmElement>("log");
    if (!ElementType(log, "DmeVector3Log") || log->GetAttribute("curveinfo")) return false;
    CDmrElementArrayConst<CDmElement> layers(log, "layers");
    if (!layers.IsValid() || layers.Count() == 0) return false;
    // Stock FindLayerForTime (0x10516cb0) walks down from the top. A finite
    // overlay covers both endpoint ticks. Gaps and exterior times use layer 0.
    const CDmElement* layer = layers[0];
    for (int i = layers.Count() - 1; i > 0; --i) {
        const CDmElement* overlay = layers[i];
        if (!ElementType(overlay, "DmeVector3LogLayer") ||
            !HasType(overlay, "times", AT_TIME_ARRAY)) return false;
        CDmrArrayConst<DmeTime_t> bounds(overlay, "times");
        if (bounds.Count() == 0) continue;
        const DmeTime_t first = bounds[0];
        const DmeTime_t last = bounds[bounds.Count() - 1];
        if (!first.IsValid() || !last.IsValid()) return false;
        if (localTicks >= first.GetTenthsOfMS() && localTicks <= last.GetTenthsOfMS()) {
            layer = overlay;
            break;
        }
    }
    if (!ElementType(layer, "DmeVector3LogLayer") || layer->GetAttribute("compressed") ||
        !HasType(layer, "times", AT_TIME_ARRAY) || !HasType(layer, "values", AT_VECTOR3_ARRAY)) return false;
    // Unexpected nonempty per-key types are rejected even with no curveinfo.
    const auto* curves = layer->GetAttribute("curvetypes");
    if (curves) {
        if (curves->GetType() != AT_INT_ARRAY) return false;
        CDmrArrayConst<int> types(curves);
        if (!types.IsValid() || types.Count() != 0) return false;
    }
    CDmrArrayConst<DmeTime_t> times(layer, "times");
    CDmrArrayConst<Vector> values(layer, "values");
    if (!times.IsValid() || !values.IsValid() || times.Count() != values.Count()) return false;
    if (times.Count() == 0) {
        // The empty-layer path at 0x1054f602 reads the owner's enabled
        // default. Without one, Play may pass through the source attribute.
        if (!HasType(log, "usedefaultvalue", AT_BOOL) || !log->GetValue<bool>("usedefaultvalue") ||
            !HasType(log, "defaultvalue", AT_VECTOR3)) return false;
        const Vector value = log->GetValue<Vector>("defaultvalue");
        out = {value.x, value.y, value.z};
        return true;
    }
    std::vector<std::int32_t> ticks;
    std::vector<Vec3> vectors;
    ticks.reserve(times.Count()); vectors.reserve(values.Count());
    for (int i = 0; i < times.Count(); ++i) {
        if (!times[i].IsValid()) return false;
        ticks.push_back(times[i].GetTenthsOfMS());
        vectors.push_back({values[i].x, values[i].y, values[i].z});
    }
    return Evaluate(ticks.data(), vectors.data(), ticks.size(), localTicks, out);
}
} // namespace sfm_animation_vector
