#include "movieobjects/dmeclip.h"
#include "movieobjects/dmedag.h"
#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"
#include "movieobjects/dmetimeselectiontimes.h"
#include "movieobjects/dmeanimationset.h"
#include "sfmobjects/dmegrapheditorstate.h"
#include "tier1/utlbuffer.h"
#include "tier1/uniqueid.h"

// SFM 0x4c1840 walks from the child to its owning movie. Guard cycles in bad input.
void DmeClipStack_t::BuildClipStack(const CDmeClip *clip)
{
    RemoveAll();
    while (clip && FindClip(clip) == InvalidClipIndex()) {
        AddClipToHead(clip);
        auto track = GetParentTrack(const_cast<CDmeClip*>(clip));
        auto group = track ? GetParentTrackGroup(track) : nullptr;
        clip = group ? group->GetOwnerClip() : nullptr;
    }
}

// SFM 0x4bd120 maps both pairs unclamped, preserving unbounded ends.
// On each collision it decrements the earlier point, including the right hold.
void DmeClipStack_t::ToChildMediaTime(TimeSelection_t &selection, bool ensureUnique) const
{
    for (int i = 0; i < TS_TIME_COUNT; i += 2) {
        DmeTime_t limit = i == 0 ? DMETIME_MINTIME : DMETIME_MAXTIME;
        if (selection[i] == limit || selection[i+1] == limit) {
            selection[i] = selection[i+1] = limit;
        } else {
            selection[i] = ToChildMediaTime(selection[i], false);
            selection[i+1] = ToChildMediaTime(selection[i+1], false);
            if (ensureUnique && selection[i] == selection[i+1])
                selection[i] -= DMETIME_MINDELTA;
        }
    }
}

DmeTime_t SnapClipStackTimeToFrame_197f10(const DmeClipStack_t &stack, DmeTime_t time, DmeFramerate_t fps, RoundStyle_t style)
{
    auto global = stack.FromChildMediaTime(time, false);
    return stack.ToChildMediaTime(global.TimeAtCurrentFrame(fps,style), false);
}

// Match the separate translation and rotation parents in SFM's dag_local.cpp.
static void toLocal(const CDmeDag *parent, const matrix3x4_t &world, matrix3x4_t &local)
{
    if (!parent) { MatrixCopy(world,local); return; }
    matrix3x4_t frame,inverse;
    parent->GetAbsTransform(frame);
    float scale2=0.f;
    for(int row=0;row<3;row++) scale2+=frame[row][0]*frame[row][0];
    if(scale2>0 && scale2!=1)
        for(int row=0;row<3;row++)
            for(int col=0;col<3;col++)
                frame[row][col]/=scale2;
    MatrixInvert(frame,inverse);
    ConcatTransforms(inverse,world,local);
}
void CDmeDag::ComputeLocalTransform(const matrix3x4_t &world, matrix3x4_t &out) const
{
    bool translate=false,rotate=false;
    auto overrideParent=GetOverrideParent(translate,rotate,false);
    auto parent=GetParent();
    const auto pos=translate?overrideParent:parent;
    const auto rot=rotate?overrideParent:parent;
    matrix3x4_t result;
    toLocal(rot,world,result);
    if(pos!=rot) {
        matrix3x4_t position;
        toLocal(pos,world,position);
        for(int i=0;i<3;i++) result[i][3]=position[i][3];
    }
    MatrixCopy(result,out);
}

char *CDmeFilmClip::GetRemoteVideoFileName()
{
    if(!m_pRemoteVideoFileName) {
        char id[64]={};
        CUtlBuffer buffer(id,sizeof(id),CUtlBuffer::TEXT_BUFFER);
        Serialize(buffer,GetId());
        m_pRemoteVideoFileName=static_cast<char*>(malloc(128));
        if(!m_pRemoteVideoFileName) return nullptr;
        V_snprintf(m_pRemoteVideoFileName,128,"%s-%s.mov",GetName(),id);
        V_strlower(m_pRemoteVideoFileName);
    }
    return m_pRemoteVideoFileName;
}
void CDmeFilmClip::DisconnectRemoteVideo()
{
    if(!m_pRemoteVideoMaterial) return;
    m_pRemoteVideoMaterial->DisconnectFromRemoteVideo();
    if(m_nRemoteVideoStatus==3) m_nRemoteVideoStatus=2;
}
void CDmeFilmClip::RefreshRemoteVideoMaterialStatus()
{
    auto video=m_pRemoteVideoMaterial;
    if(!video || !video->IsInitialized()) { m_nRemoteVideoStatus=1; return; }
    if(!m_bIsUsingCachedVersion) {
        if(video->IsConnectedToRemoteVideo()) DisconnectRemoteVideo();
        m_nRemoteVideoStatus=2;
    } else {
        auto name=GetRemoteVideoFileName();
        m_nRemoteVideoStatus=(name && video->ConnectToRemoteVideo(name))?3:1;
    }
    m_bRemoteVideoStatusDirty=false;
}

template CDmeGraphEditorState *CreateElement<CDmeGraphEditorState>(const char *,DmFileId_t,const DmObjectId_t *);
template CDmeProceduralPresetSettings *CreateElement<CDmeProceduralPresetSettings>(const char *,DmFileId_t,const DmObjectId_t *);
