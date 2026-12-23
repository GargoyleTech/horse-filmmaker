#pragma once

#include <cmath>
#include <cstring>
#include <vector>
#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"
#include "timeline_timeframe.h"

// Read-only adapter for serialized movie graphs restored as untyped elements.
// Every returned element is borrowed and valid only while its file remains open.
// No typed movieobjects callbacks or track/shot selection are emulated here.
namespace datamodel_resume {
struct Shot {
    const CDmElement* clip;
    const CDmElement* camera; // May be null if the serialized reference is null.
    ifm_timeline::TimeFrame time;
};

inline bool IsType(const CDmElement* e, const char* type) {
    return e && e->GetTypeString() && std::strcmp(e->GetTypeString(), type) == 0;
}
inline bool HasAttribute(const CDmElement* e, const char* name, DmAttributeType_t type) {
    const CDmAttribute* a = e ? e->GetAttribute(name) : nullptr;
    return a && a->GetType() == type;
}
inline bool ReadTimeFrame(const CDmElement* e, ifm_timeline::TimeFrame& out) {
    if (!IsType(e, "DmeTimeFrame") || !HasAttribute(e, "start", AT_TIME) ||
        !HasAttribute(e, "duration", AT_TIME) || !HasAttribute(e, "offset", AT_TIME) ||
        !HasAttribute(e, "scale", AT_FLOAT)) return false;
    const DmeTime_t start = e->GetValue<DmeTime_t>("start");
    const DmeTime_t duration = e->GetValue<DmeTime_t>("duration");
    const DmeTime_t offset = e->GetValue<DmeTime_t>("offset");
    const float scale = e->GetValue<float>("scale");
    if (!start.IsValid() || !duration.IsValid() || !offset.IsValid() ||
        duration.GetTenthsOfMS() < 0 || !std::isfinite(scale)) return false;
    ifm_timeline::TimeFrame value;
    value.start = start.GetTenthsOfMS();
    value.duration = duration.GetTenthsOfMS();
    value.offset = offset.GetTenthsOfMS();
    value.scale = scale;
    out = value;
    return true;
}

// Enumerates the first film track in serialization order. An empty or null
// group or empty tracks array returns an empty result. Unexpected types or missing
// attributes fail without changing out. This does not choose a shot at a time.
inline bool EnumerateShots(const CDmElement* movie, std::vector<Shot>& out) {
    if (!IsType(movie, "DmeFilmClip") || !HasAttribute(movie, "subClipTrackGroup", AT_ELEMENT)) return false;
    const CDmElement* group = movie->GetValueElement<CDmElement>("subClipTrackGroup");
    std::vector<Shot> result;
    if (!group) { out.swap(result); return true; }
    if (!IsType(group, "DmeTrackGroup") || !HasAttribute(group, "tracks", AT_ELEMENT_ARRAY)) return false;
    CDmrElementArrayConst<CDmElement> tracks(group, "tracks");
    if (!tracks.IsValid()) return false;
    if (!tracks.Count()) { out.swap(result); return true; }
    const CDmElement* track = tracks[0];
    if (!IsType(track, "DmeTrack") || !HasAttribute(track, "children", AT_ELEMENT_ARRAY)) return false;
    CDmrElementArrayConst<CDmElement> children(track, "children");
    if (!children.IsValid()) return false;
    for (int i = 0; i < children.Count(); ++i) {
        const CDmElement* clip = children[i];
        if (!IsType(clip, "DmeFilmClip") || !HasAttribute(clip, "timeFrame", AT_ELEMENT) ||
            !HasAttribute(clip, "camera", AT_ELEMENT)) return false;
        Shot shot{};
        shot.clip = clip;
        shot.camera = clip->GetValueElement<CDmElement>("camera");
        if (shot.camera && !IsType(shot.camera, "DmeCamera")) return false;
        if (!ReadTimeFrame(clip->GetValueElement<CDmElement>("timeFrame"), shot.time)) return false;
        result.push_back(shot);
    }
    out.swap(result);
    return true;
}
} // namespace datamodel_resume


