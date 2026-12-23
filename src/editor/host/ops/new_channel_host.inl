// Use the same CDmeChannel playback path as loaded animation. The editor
// gives the newly created layers stable IDs independent of native handles.
static void SyncChannelSpan(LiveChannels &out){
    auto shot=static_cast<CDmeFilmClip*>(out.clock.shot);
    auto clip=static_cast<CDmeChannelsClip*>(out.clock.clip);
    if(!clip)return;
    CDisableUndoScopeGuard scope;
    auto first=shot->ToChildMediaTime(shot->GetStartTime(),false);
    auto end=shot->ToChildMediaTime(shot->GetEndTime(),false);
    out.start=first.GetTenthsOfMS();
    out.duration=(std::max)(1,(end-first).GetTenthsOfMS());
    clip->SetStartTime(first);clip->SetTimeOffset(first);
    clip->SetDuration(DmeTime_t(out.duration));
}
static void DropChannels(CDmeFilmClip *shot,int handle){
    auto group=GetElement<CDmeTrackGroup>(DmElementHandle_t(handle));
    if(group)shot->RemoveTrackGroup(group);
}
struct NewChannels {
    CDmeFilmClip *shot;
    CDmeAnimationSet *set;
    CDmeChannelsClip *clip;
    LiveChannels &binding;
    NewChannels(CDmeFilmClip *shot,CDmeAnimationSet *set,LiveChannels &out):
        shot(shot),set(set),clip(CreateElement<CDmeChannelsClip>(set->GetName(),shot->GetFileId())),binding(out){
        binding.clock.shot=shot;binding.clock.clip=clip;
        binding.clock.tick=ToLogTime;binding.clock.frame=FromLogTime;
        binding.sync=SyncChannelSpan;binding.active=ActiveTransformClip;
        if(clip){clip->SetTimeScale(1.f);binding.sync(binding);}
    }
    bool attach(){
        auto group=CreateElement<CDmeTrackGroup>("channelTrackGroup",shot->GetFileId());
        if(!group)return false;
        auto track=group->AddTrack("animSetEditorChannels",DMECLIP_CHANNEL);
        if(!track)return false;
        track->AddClip(clip);
        if(track->FindClip(clip)<0)return false;
        shot->AddTrackGroup(group);
        binding.group=int(group->GetHandle());return true;
    }
    template<class T> bool connect(CDmElement *control,const char *from,CDmElement *target,const char *to,
                                  const char *link,const T &value,QtLog &out){
        if(!control || !clip)return false;
        control->SetValue(from,value);
        auto channel=clip->CreatePassThruConnection(to,control,from,target,to);
        if(!channel)return false;
        auto log=CastElement<CDmeTypedLog<T>>(channel->GetLog());
        if(!log || log->GetNumLayers()!=1)return false;
        auto layer=log->GetLayer(0);
        if(!layer)return false;
        layer->SetKey(DmeTime_t(binding.start),value);
        control->SetValue(link,channel);channel->SetMode(CM_PLAY);
        out=binding.clock;out.layer=layer;
        return true;
    }
    bool scalar(CDmElement *target,const char *attr,const char *name,float initial,QtLog &out){
        auto control=set->CreateNewControl(name,false);
        if(!connect(control,"value",target,attr,"channel",initial,out))return false;
        control->SetValue("defaultValue",initial);
        out.write=WriteLog;return true;
    }
    bool transform(CDmeDag *dag,CDmeTransform *t,const char *name,LiveTransform &out){
        auto control=set->CreateNewControl(name,true);
        const auto p=t->GetPosition();const auto q=t->GetOrientation();
        if(!connect(control,"valuePosition",t,"position","positionChannel",p,out.parts[0]) ||
           !connect(control,"valueOrientation",t,"orientation","orientationChannel",q,out.parts[1]))return false;
        out.parts[0].write=WriteTransformKeys<Vector>;out.parts[1].write=WriteTransformKeys<Quaternion>;
        out.ref={t,dag,SampleTransform,CameraLocal,WriteStatic};
        out.position={binding.start,{p.x,p.y,p.z,0}};
        out.orientation={binding.start,{q.x,q.y,q.z,q.w}};
        return true;
    }
};
