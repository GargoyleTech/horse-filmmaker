#include "movieobjects/dmeclip.h"
#include "movieobjects/dmebookmark.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "movieobjects/dmechannel.h"
#include "movieobjects/dmelog.h"

// SFM 0x4c0140 rebases both ordinary and film tracks, then clears the
// offset. Moving each child by the same negative offset preserves timing.
static void rebaseGroup(CDmeTrackGroup *group,DmeTime_t delta,bool recursive) {
    if(!group) return;
    for(int t=0;t<group->GetTrackCount();++t){
        CDmeTrack *track=group->GetTrack(t);
        if(!track) continue;
        for(int c=0;c<track->GetClipCount();++c){
            CDmeClip *child=track->GetClip(c);
            if(!child) continue;
            child->SetStartTime(child->GetStartTime()+delta);
            if(recursive) child->BakeTimeOffset(true);
        }
    }
}
void CDmeClip::BakeTimeOffset(bool recursive) {
    DmeTime_t delta=DMETIME_ZERO-GetTimeOffset();
    CDmeFilmClip *film=CastElement<CDmeFilmClip>(this);
    CDmeTrackGroup *films=film ? film->GetFilmTrackGroup() : nullptr;
    for(int g=0;g<GetTrackGroupCount();++g) {
        auto group=GetTrackGroup(g);
        if(group!=films) rebaseGroup(group,delta,recursive);
    }
    rebaseGroup(films,delta,recursive);
    SetTimeOffset(DMETIME_ZERO);
}
void CDmeClip::BakeTimeOffset(DmeTime_t offset) {
    const auto saved=GetTimeOffset();
    SetTimeOffset(saved-offset);
    BakeTimeOffset(false);
    SetTimeOffset(offset);
}
void CDmeChannelsClip::BakeTimeOffset(bool recursive) {
    const auto delta=DMETIME_ZERO-GetTimeOffset();
    for(int i=0;i<m_Channels.Count();++i) {
        auto channel=m_Channels[i];
        if(channel && channel->GetLog()) channel->GetLog()->OffsetSampleTimes(delta);
    }
    BaseClass::BakeTimeOffset(recursive);
}
void CDmeFilmClip::BakeTimeOffset(bool recursive) {
    const auto delta=DMETIME_ZERO-GetTimeOffset();
    for(int i=0;i<m_BookmarkSets.Count();++i) {
        if(!m_BookmarkSets[i]) continue;
        auto &marks=m_BookmarkSets[i]->GetBookmarks();
        for(int k=0;k<marks.Count();++k)
            if(marks[k]) marks[k]->SetTime(marks[k]->GetTime()+delta);
    }
    BaseClass::BakeTimeOffset(recursive);
}
