#pragma once
#include <cstring>
#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"

// Restricted, read-only stock GetFilmTrack behavior for untyped donor elements.
// True means supported (out may be null for an empty tracks array). False means
// unsupported/malformed; out is untouched. Results are borrowed from the model.
namespace ifm_symbol_map_film_track {
inline bool Type(const CDmElement* e, const char* name) {
    return e && e->GetTypeString() && std::strcmp(e->GetTypeString(), name) == 0;
}
inline bool Get(const CDmElement* group, CDmElement*& out) {
    if (!Type(group, "DmeTrackGroup")) return false;
    // Stock searches same-file subClipTrackGroup referrers first. Restrict to
    // one known exact DmeFilmClip owner; ambiguous or unknown owners are not
    // safely classifiable without the stock typed inheritance graph.
    CDmElement* owner = nullptr;
    for (CAttributeReferenceIterator it(group); it; ++it) {
        CDmAttribute* attr = it.GetAttribute();
        CDmElement* candidate = it.GetOwner();
        if (!attr || !candidate) return false;
        const char* name = attr->GetName();
        if (!name || std::strcmp(name, "subClipTrackGroup") != 0 ||
            candidate->GetFileId() != group->GetFileId() || !ShouldTraverse(attr, TD_ALL)) continue;
        if (!Type(candidate, "DmeFilmClip") || attr->GetType() != AT_ELEMENT ||
            candidate->GetValueElement<CDmElement>("subClipTrackGroup") != group || owner) return false;
        owner = candidate;
    }
    if (!owner) return false;
    const CDmAttribute* tracksAttr = group->GetAttribute("tracks");
    if (!tracksAttr || tracksAttr->GetType() != AT_ELEMENT_ARRAY) return false;
    CDmrElementArrayConst<CDmElement> tracks(group, "tracks");
    if (!tracks.IsValid()) return false;
    CDmElement* track = tracks.Count() ? tracks[0] : nullptr;
    if (tracks.Count() && !Type(track, "DmeTrack")) return false;
    out = track;
    return true;
}
}
