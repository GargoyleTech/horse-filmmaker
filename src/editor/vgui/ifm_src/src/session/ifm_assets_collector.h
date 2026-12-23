#pragma once

#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_set>
#include <vector>

#include "datamodel/dmelement.h"
#include "datamodel/dmattributevar.h"

// Deliberately restricted to known exact untyped element types. Unknown types,
// malformed attributes, cycles, and ambiguous group ownership require a typed
// implementation; false means the output must not be used for preloading.
namespace ifm_assets {
namespace fixture_collector {

inline bool Type(const CDmElement* e, const char* type) {
    return e && std::strcmp(e->GetTypeString(), type) == 0;
}

struct State {
    std::vector<std::string> names;
    std::unordered_set<const CDmElement*> clip_stack;
    std::unordered_set<const CDmElement*> dag_stack;
};

inline bool Scene(const CDmElement* node, State& s) {
    if (!node) return true;
    const bool model = Type(node, "DmeGameModel");
    const bool sprite = Type(node, "DmeGameSprite");
    if (!model && !sprite && !Type(node, "DmeDag") && !Type(node, "DmeCamera")) return false;
    if (!s.dag_stack.insert(node).second) return false;
    if (model || sprite) {
        if (!node->GetAttribute("modelName", AT_STRING)) return false;
        const char* name = node->GetValueString("modelName");
        if (!name) return false;
        char path[260];
        std::strncpy(path, name, sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
        for (char* p = path; *p; ++p) if (*p == '/') *p = '\\';
        _strlwr(path);
        if (std::find(s.names.begin(), s.names.end(), path) == s.names.end()) s.names.emplace_back(path);
    }
    CDmrElementArrayConst<> children(node, "children");
    if (!children.IsValid()) return false;
    for (int i = 0; i < children.Count(); ++i) if (!Scene(children[i], s)) return false;
    s.dag_stack.erase(node);
    return true;
}

inline bool ClipChildren(const CDmElement* clip, State& s);
inline bool Clip(const CDmElement* clip, State& s) {
    if (!clip) return true;
    if (!Type(clip, "DmeFilmClip") || !s.clip_stack.insert(clip).second) return false;
    if (!clip->GetAttribute("scene", AT_ELEMENT)) return false;
    if (!Scene(clip->GetValueElement<CDmElement>("scene"), s) || !ClipChildren(clip, s)) return false;
    s.clip_stack.erase(clip);
    return true;
}

inline bool ClipChildren(const CDmElement* clip, State& s) {
    if (!clip->GetAttribute("subClipTrackGroup", AT_ELEMENT)) return false;
    const CDmElement* group = clip->GetValueElement<CDmElement>("subClipTrackGroup");
    if (!group) return true;
    if (!Type(group, "DmeTrackGroup")) return false;
    CDmrElementArrayConst<> tracks(group, "tracks");
    if (!tracks.IsValid()) return false;
    if (!tracks.Count()) return true;
    // This restricted collector accepts only the normal single film track.
    if (tracks.Count() != 1 || !Type(tracks[0], "DmeTrack")) return false;
    const CDmElement* track = tracks[0];
    if (!track->GetAttribute("clipType", AT_INT) || track->GetValue<int>("clipType") != 3) return false;
    CDmrElementArrayConst<> clips(track, "children");
    if (!clips.IsValid()) return false;
    for (int i = 0; i < clips.Count(); ++i) if (!Clip(clips[i], s)) return false;
    return true;
}

// Precondition: the graph uses exclusively these exact types, its film-track
// groups have unambiguous ownership by their referring clip, and there are no
// unsupported derived types. Output remains untouched on failure.
inline bool Collect(const CDmElement* active_clip, std::vector<std::string>& out) {
    if (!Type(active_clip, "DmeFilmClip")) return false;
    State s;
    s.clip_stack.insert(active_clip);
    if (!ClipChildren(active_clip, s)) return false;
    out = std::move(s.names);
    return true;
}
}  // namespace fixture_collector
}  // namespace ifm_assets
