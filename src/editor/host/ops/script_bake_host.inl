// A bake must solve the same graph as ordinary playback, including weight
// sliders, pass-through connections, reverse-foot expressions and IK.
// SfmMovieRigOrder returns the relevant operators in reverse evaluation order.
bool SfmMovieRigOrder(CDmeFilmClip*,const std::vector<CDmeChannel*>&,
                      std::vector<CDmAttribute*>&,std::vector<CDmeOperator*>&);

namespace ScriptBake {
struct Snapshot {
    struct Value {
        Vector vector;
        Quaternion rotation;
        float scalar;
        std::vector<float> array;
    };
    std::map<CDmAttribute*,Value> saved;
    std::map<CDmeChannel*,TimeState_t> clocks;
    bool remember(CDmAttribute *a){
        if(!a)return false;
        if(saved.count(a))return true;
        auto &v=saved[a];
        switch(a->GetType()){
            case AT_VECTOR3:v.vector=a->GetValue<Vector>();break;
            case AT_QUATERNION:v.rotation=a->GetValue<Quaternion>();break;
            case AT_FLOAT:v.scalar=a->GetValue<float>();break;
            case AT_FLOAT_ARRAY:{
                CDmrArray<float> array(a);
                for(int i=0;i<array.Count();++i)v.array.push_back(array[i]);
                break;
            }
            default:return false;
        }
        return true;
    }
    ~Snapshot(){
        for(auto &entry:clocks)entry.first->SetTimeState(entry.second);
        for(auto &entry:saved){
            auto a=entry.first;auto &v=entry.second;
            switch(a->GetType()){
                case AT_VECTOR3:a->SetValue(v.vector);break;
                case AT_QUATERNION:a->SetValue(v.rotation);break;
                case AT_FLOAT:a->SetValue(v.scalar);break;
                case AT_FLOAT_ARRAY:{
                    CDmrArray<float> array(a);
                    for(int i=0;i<array.Count() && i<int(v.array.size());++i)array.Set(i,v.array[i]);
                    break;
                }
            }
        }
    }
};
struct Channel {CDmeChannelsClip *clip;CDmeChannel *channel;};
}

bool QtScriptBakeMotion(void *filmPtr,void *shotPtr,double fps,int frame,const ScriptBakeOutput *outputs,
                        int n,void *ctx,void (*send)(void*,int,const PoseKey&,const PoseKey&),const int *extra,int extraCount,const int *selection){
    auto film=static_cast<CDmeFilmClip*>(filmPtr),shot=static_cast<CDmeFilmClip*>(shotPtr);
    if(!film || !shot || !outputs || !send || n<1 || !(fps>0 && fps<=10000) ||
       shot->GetFileId()!=film->GetFileId() || !(film->GetTimeScale()>0 && shot->GetTimeScale()>0))return false;
    int lo=shot->ToChildMediaTime(shot->GetStartTime(),false).GetTenthsOfMS();
    int end=shot->ToChildMediaTime(shot->GetEndTime(),false).GetTenthsOfMS();
    if(end<=lo || (long long)end-lo>INT_MAX)return false;
    const int shotStart=lo,shotEnd=end;
    // A partial bake publishes a finite layer. Only solve the ticks it
    // can contain, including the last selected tick before the shot cut.
    if(selection){
        if(selection[0]>=end || selection[3]<lo || selection[3]<selection[0])return false;
        if(selection[0]>lo)lo=selection[0];
        if(selection[3]<end-1)end=selection[3]+1;
    }
    auto frameAt=[&](DmeTime_t t){
        return (film->FromChildMediaTime(t,false)-film->GetStartTime()).GetTenthsOfMS()*fps/10000.;
    };
    double first=frameAt(shot->GetStartTime()),last=frameAt(shot->GetEndTime());
    if(first<INT_MIN+1. || last>INT_MAX-1. || last<first || last-first>100000 ||
       frame<first-1 || frame>last+1)return false;
    std::set<int> times{lo,end-1};
    for(int i=0;i<extraCount;++i)if(extra[i]>=lo && extra[i]<end)times.insert(extra[i]);
    for(int f=int(floor(first));f<=ceil(last);++f){
        auto t=film->GetStartTime()+DmeTime_t(int(std::llround(f*10000./fps)));
        int tick=FilmToShotTime(film,shot,t).GetTenthsOfMS();
        if(tick>=lo && tick<end)times.insert(tick);
    }

    CDisableUndoScopeGuard undo;
    ScriptBake::Snapshot snapshot;
    std::vector<CDmAttribute*> fields;
    std::vector<CDmeTransform*> transforms;
    for(int i=0;i<n;++i){
        auto dag=static_cast<CDmeDag*>(outputs[i].dag);
        if(!dag || !dag->GetTransform() || dag->GetFileId()!=shot->GetFileId())return false;
        auto t=dag->GetTransform();
        transforms.push_back(t);
        fields.push_back(outputs[i].rotation?t->GetOrientationAttribute():t->GetPositionAttribute());
    }
    std::vector<ScriptBake::Channel> available,play;
    std::vector<CDmeChannel*> passes;
    for(int g=0;g<shot->GetTrackGroupCount();++g){
        auto group=shot->GetTrackGroup(g);
        if(!group || group->GetValue<bool>("mute"))continue;
        for(int t=0;t<group->GetTrackCount();++t){
            auto track=group->GetTrack(t);
            if(!track || track->GetValue<bool>("mute"))continue;
            for(int k=0;k<track->GetClipCount();++k){
                auto clip=CastElement<CDmeChannelsClip>(track->GetClip(k));
                // Keep dependencies outside the requested window visible to the
                // coverage check below. Dropping one could bake a stale pose.
                if(!clip || clip->IsMute() || clip->GetEndTime()<=DmeTime_t(shotStart) || clip->GetStartTime()>=DmeTime_t(shotEnd))continue;
                for(int j=0;j<clip->m_Channels.Count();++j){
                    auto ch=clip->m_Channels[j];
                    if(!ch || !ch->GetToElement() || ch->GetMode()==CM_OFF)continue;
                    if(ch->GetMode()==CM_PASS)passes.push_back(ch);
                    available.push_back({clip,ch});
                }
            }
        }
    }
    std::vector<CDmeOperator*> solve;
    if(!SfmMovieRigOrder(shot,passes,fields,solve))return false;
    std::set<CDmAttribute*> needed(fields.begin(),fields.end());
    for(auto op:solve){
        CUtlVector<CDmAttribute*> destinations;
        op->GetOutputAttributes(destinations);
        for(int i=0;i<destinations.Count();++i)if(!snapshot.remember(destinations[i]))return false;
    }
    for(const auto &item:available){
        auto ch=item.channel;
        auto dest=ch->GetToAttribute();
        if(!dest || !needed.count(dest))continue;
        auto clip=item.clip;
        // Every input must cover the full solve interval. Never extrapolate
        // from the pose left by playback outside a driver's active span.
        if(!(clip->GetTimeScale()>0) || clip->GetStartTime()>DmeTime_t(lo) || clip->GetEndTime()<DmeTime_t(end))return false;
        if(ch->GetMode()==CM_PASS)continue;
        if(ch->GetMode()!=CM_PLAY || !snapshot.remember(dest))return false;
        auto log=ch->GetValueElement<CDmeLog>("log");
        if(!log)return false;
        snapshot.clocks.emplace(ch,ch->GetTimeState());
        play.push_back(item);
        for(int l=0;l<log->GetNumLayers();++l){
            auto layer=log->GetLayer(l);
            if(!layer)return false;
            for(int j=0;j<layer->GetKeyCount();++j){
                auto key=layer->GetKeyTime(j);
                if(key==DMETIME_MINTIME || key==DMETIME_MAXTIME)continue;
                int t=clip->FromChildMediaTime(key,false).GetTenthsOfMS();
                if(t>=lo && t<end)times.insert(t);
            }
        }
    }
    if(times.size()>150000)return false;
    // A constraint slave carries the original, pre-solve motion. Read it
    // after channel playback so partial bakes can fade back to that pose.
    std::vector<CDmAttribute*> base(n,nullptr);
    for(int i=0;i<n;++i)if(outputs[i].slaveId){
        auto slave=FieldOwner(film,-1,outputs[i].slaveId);
        if(!slave)return false;
        auto a=slave->GetAttribute(outputs[i].rotation?"orientation":"position");
        if(!a || a->GetType()!=(outputs[i].rotation?AT_QUATERNION:AT_VECTOR3))return false;
        int matches=0;
        for(const auto &item:play)if(item.channel->GetToAttribute()==a)++matches;
        if(matches!=1)return false;
        base[i]=a;
    }
    std::vector<Quaternion> previous(n);
    for(int tick:times){
        for(const auto &item:play){
            item.channel->SetCurrentTime(item.clip->ToChildMediaTime(DmeTime_t(tick)));
            item.channel->Play();
        }
        for(auto it=solve.rbegin();it!=solve.rend();++it)(*it)->Operate();
        for(int i=0;i<n;++i){
            if(outputs[i].rotation){
                Quaternion q=transforms[i]->GetOrientation();
                if(!q.IsValid() || QuaternionDotProduct(q,q)<1.e-8f)return false;
                if(tick==lo)previous[i]=q;
                else{Quaternion aligned;QuaternionAlign(previous[i],q,aligned);previous[i]=aligned;}
                const auto &r=previous[i];
                const auto &b=base[i]?base[i]->GetValue<Quaternion>():r;
                if(!b.IsValid() || QuaternionDotProduct(b,b)<1.e-8f)return false;
                send(ctx,i,{tick,{r.x,r.y,r.z,r.w}},{tick,{b.x,b.y,b.z,b.w}});
            }else{
                const auto &p=transforms[i]->GetPosition();
                if(!p.IsValid())return false;
                const auto &b=base[i]?base[i]->GetValue<Vector>():p;
                if(!b.IsValid())return false;
                send(ctx,i,{tick,{p.x,p.y,p.z,0}},{tick,{b.x,b.y,b.z,0}});
            }
        }
    }
    return true;
}
