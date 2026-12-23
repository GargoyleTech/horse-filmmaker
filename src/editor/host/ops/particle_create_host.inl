// Live DmeGameParticleSystem plus its root and child DAGs. As in recorded
// sessions the controlPoints array refers to the children's transforms.
int QtParticleTime(void *shot,int filmTick){
    return static_cast<CDmeFilmClip*>(shot)->ToChildMediaTime(DmeTime_t(filmTick),false).GetTenthsOfMS();
}
static void ScaleParticle(int handle,float scale){
    CDisableUndoScopeGuard scope;
    auto p=GetElement<CDmeDag>(DmElementHandle_t(handle));
    if(p)p->SetValue("simulationTimeScale",scale);
}
static int ApplyParticle(void *ptr,int handle,const ParticleSpec *spec,LiveParticle &live){
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    auto scene=shot->GetScene(false);
    if(!scene)return -1;
    CDisableUndoScopeGuard scope;
    if(!spec){
        auto p=GetElement<CDmeDag>(DmElementHandle_t(handle));
        if(p && scene->FindChild(p)>=0){
            DropChannels(shot,live.channels.group);
            auto &sets=shot->GetAnimationSets();
            for(int i=sets.Count()-1;i>=0;--i)
                if(sets[i] && sets[i]->GetValueElement<CDmeDag>("particleSystem")==p)sets.Remove(i);
            scene->RemoveChild(p);
        }
        return -1;
    }
    auto file=shot->GetFileId();
    auto p=GetElement<CDmeDag>(g_pDataModel->CreateElement("DmeGameParticleSystem",spec->name,file));
    auto set=CreateElement<CDmeAnimationSet>(spec->name,file);
    if(!p || !p->GetTransform() || !set)return -1;
    NewChannels animation(shot,set,live.channels);
    if(!animation.clip)return -1;
    p->SetValue("particleSystemType",spec->type);
    if(*spec->file)p->SetValue("particleSystemFile",spec->file);
    p->SetValue("randomSeed",spec->seed);
    p->SetValue("simulationTimeScale",spec->scale);
    p->SetValue("simulating",true);p->SetValue("emitting",true);p->SetVisible(true);
    set->SetValue("particleSystem",p);
    CDmrElementArray<CDmeTransform> cp(p,"controlPoints",true);
    CDmrElementArray<CDmElement> models(p,"controlModels",true);
    for(int i=-1;i<spec->count;++i){
        // Preserve array indices without inventing child DAGs for unused
        // slots. CDmeGameParticleSystem::FindOrAddControlPoint does the same.
        if(i>=0 && !(spec->mask&(1ULL<<i))){cp.AddToTail(static_cast<CDmeTransform*>(nullptr));continue;}
        char name[32];
        if(i<0)strcpy(name,"transform");else sprintf(name,"controlPoint%d",i);
        auto child=i<0?p:CreateElement<CDmeDag>(name,file);
        if(!child || !child->GetTransform())return -1;
        auto transform=child->GetTransform();
        if(i>=0){
            if(p->AddChild(child)<0)return -1;
            transform->SetName(name);
            cp.AddToTail(transform);
        }
        auto &a=spec->poses[i+1];
        Quaternion q;AngleQuaternion(QAngle(a.pitch,a.yaw,a.roll),q);
        transform->SetPosition(Vector(a.x,a.y,a.z));transform->SetOrientation(q);
        if(!animation.transform(child,transform,name,live.parts[i+1]))return -1;
    }
    auto timing=CreateElement<CDmeChannelsClip>("particle timing",file);
    if(!timing)return -1;
    timing->SetTimeScale(1.f);
    const char *fields[]={"simulating","emitting","visible"};
    for(int i=0;i<3;++i){
        auto ch=timing->CreatePassThruConnection(fields[i],p,fields[i],p,fields[i]);
        if(!ch)return -1;
        auto log=CastElement<CDmeTypedLog<bool>>(ch->GetLog());
        if(!log || log->GetNumLayers()!=1 || !log->GetLayer(0))return -1;
        ch->SetMode(CM_PLAY);
        live.gates[i]=live.channels.clock;live.gates[i].clip=timing;
        live.gates[i].layer=log->GetLayer(0);live.gates[i].write=WriteParticleKeys;
    }
    if(scene->AddChild(p)<0)return -1;
    if(!animation.attach()){scene->RemoveChild(p);return -1;}
    auto group=GetElement<CDmeTrackGroup>(DmElementHandle_t(live.channels.group));
    auto track=group?group->AddTrack("particle timing",DMECLIP_CHANNEL):nullptr;
    if(track)track->AddClip(timing);
    if(!track || track->FindClip(timing)<0){
        DropChannels(shot,live.channels.group);scene->RemoveChild(p);return -1;
    }
    shot->GetAnimationSets().AddToTail(set);
    return int(p->GetHandle());
}
