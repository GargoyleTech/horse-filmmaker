// Evaluate a camera's world transform in shot media time without leaving
// its live transform changed. This covers the same simple transform paths
// as the rig sampler and rejects known unsupported constraint/scale paths.
bool QtSampleAudioListener(void *filmPtr,void *shotPtr,int cameraHandle,int mediaTick,CameraPose &out){
    auto film=static_cast<CDmeFilmClip*>(filmPtr);
    auto shot=static_cast<CDmeFilmClip*>(shotPtr);
    auto camera=GetElement<CDmeCamera>(DmElementHandle_t(cameraHandle));
    if(!film || !shot || !camera || shot->GetFileId()!=film->GetFileId() ||
       camera->GetFileId()!=film->GetFileId() || !QtMotionClock::finiteTick(mediaTick))return false;
    CDisableUndoScopeGuard guard;
    BipedHost::Source source;
    if(!source.include(camera) || ScriptSample::inputProblem(shot,source))return false;
    // Source::prepare uses GetLog(), which can create a missing log. Reject
    // such channels before sampling so this read has no structural effect.
    for(int g=0;g<shot->GetTrackGroupCount();++g){
        auto group=shot->GetTrackGroup(g);if(!group || group->GetValue<bool>("mute"))continue;
        for(int t=0;t<group->GetTrackCount();++t){
            auto track=group->GetTrack(t);if(!track || track->GetValue<bool>("mute"))continue;
            for(int k=0;k<track->GetClipCount();++k){
                auto clip=CastElement<CDmeChannelsClip>(track->GetClip(k));if(!clip || clip->IsMute())continue;
                for(int j=0;j<clip->m_Channels.Count();++j){
                    auto channel=clip->m_Channels[j];if(!channel || channel->GetMode()==CM_OFF)continue;
                    auto transform=CastElement<CDmeTransform>(channel->GetToElement());
                    if(!source.saved.count(transform))continue;
                    auto field=channel->GetValueString("toAttribute");
                    if(stricmp(field,"position") && stricmp(field,"orientation"))continue;
                    if(!channel->GetValueElement<CDmeLog>("log"))return false;
                }
            }
        }
    }
    LiveChannels span={};span.start=mediaTick;span.duration=1;
    span.clock.film=film;span.clock.shot=shot;
    if(!source.prepare(film,shot,span))return false;
    source.sample(mediaTick);
    matrix3x4_t transform;Vector position;QAngle angles;
    camera->GetAbsTransform(transform);MatrixAngles(transform,angles,position);
    if(!position.IsValid() || !IsFinite(angles.x) || !IsFinite(angles.y) || !IsFinite(angles.z))return false;
    out={position.x,position.y,position.z,angles.x,angles.y,angles.z,0.f,0.f};
    return true;
}

// Convert the editor's film-relative clock to a shot's media clock.
bool QtAudioShotTime(void *filmPtr,void *shotPtr,int globalTick,int &mediaTick){
    auto film=static_cast<CDmeFilmClip*>(filmPtr);
    auto shot=static_cast<CDmeFilmClip*>(shotPtr);
    if(!film || !shot || !film->GetTimeFrame() || !shot->GetTimeFrame() ||
       film->GetFileId()!=shot->GetFileId() || !QtMotionClock::finiteTick(globalTick))return false;
    long long parent=(long long)film->GetStartTime().GetTenthsOfMS()+globalTick;
    if(parent<=INT_MIN || parent>=INT_MAX)return false;
    auto shotTime=FilmToShotTime(film,shot,DmeTime_t(int(parent)));
    mediaTick=shotTime.GetTenthsOfMS();
    return QtMotionClock::finiteTick(mediaTick);
}
