#include "movieobjects/dmetrack.h"
#include "movieobjects/dmetrackgroup.h"

const void *QtLockTarget(void *ptr,int &flags){
    flags=0;
    if(!ptr)return nullptr;
    bool p,r;
    auto parent=static_cast<CDmeDag*>(ptr)->GetOverrideParent(p,r);
    flags=int(p)+2*int(r);
    return parent?parent->GetTransform():nullptr;
}
// Walk through unexposed scene nodes as well as directly pickable handles.
// A component override replaces only the corresponding inheritance chain.
int QtHandleParents(void *ptr,bool rotation,const void **out,int capacity){
    auto node=static_cast<const CDmeDag*>(ptr);
    int count=0;
    if(!out || !node)return 0;
    for(int depth=0;depth<256 && count<capacity;++depth){
        bool p=false,r=false;
        auto other=node->GetOverrideParent(p,r);
        node=other && (rotation?r:p)?other:node->GetParent();
        if(!node)break;
        if(auto transform=node->GetTransform())out[count++]=transform;
    }
    return count;
}
static bool LockAncestors(const CDmeDag *dag,const CDmeDag *avoid,std::set<const CDmeDag*> &visited){
    if(!dag)return true;
    if(dag==avoid)return false;
    if(!visited.insert(dag).second)return true;
    return LockAncestors(dag->GetParent(),avoid,visited) && LockAncestors(dag->GetOverrideParent(true),avoid,visited);
}
bool QtLockWouldCycle(void *child,void *parent){
    std::set<const CDmeDag*> visited;
    return !LockAncestors(static_cast<CDmeDag*>(parent),static_cast<CDmeDag*>(child),visited);
}
bool QtLockSet(void *ptr,void *target,int flags){
    auto child=static_cast<CDmeDag*>(ptr),parent=static_cast<CDmeDag*>(target);
    if(!child || (parent && parent->GetFileId()!=child->GetFileId()) || (parent!=nullptr)!=(flags!=0) ||
       flags<0 || flags>3 || QtLockWouldCycle(child,parent))return false;
    CDisableUndoScopeGuard scope;
    child->SetOverrideParent(parent,flags&1,flags&2);
    return child->GetOverrideParent()==parent;
}
// Convert a world pose to the space CDmeDag will use after reparenting.
// A position-only override uses world axes, even with a rotated natural parent.
#include "scaled_dag.inl"
static bool LockLocal(CDmeDag *child,CDmeDag *parent,int flags,Vector &position,Quaternion &rotation){
    auto world=ScaledDag::sample(child);
    auto base=ScaledDag::sample(child->GetParent());
    auto other=ScaledDag::sample(parent);
    if(flags==3)base=other;
    if(flags==2)for(int i=0;i<3;++i)for(int j=0;j<3;++j)base.rigid[i][j]=other.rigid[i][j];
    matrix3x4_t inverse,local;
    MatrixInvert(base.rigid,inverse);ConcatTransforms(inverse,world.rigid,local);
    MatrixAngles(local,rotation,position);
    if(flags==1){
        for(int i=0;i<3;++i)position[i]=world.rigid[i][3]-other.rigid[i][3];
    }else if(fabs(base.scale)>.000001f)position/=base.scale;
    else return false;
    return true;
}
bool QtLockBake(void *filmPtr,void *shotPtr,int frame,double fps,void *ptr,void *dest,int flags,int mode,
                const QtLog *pos,const QtLog *rot,void *ctx,void (*emitKey)(void*,int,const PoseKey&)){
    auto child=static_cast<CDmeDag*>(ptr),parent=static_cast<CDmeDag*>(dest);
    auto film=static_cast<CDmeFilmClip*>(filmPtr),shot=static_cast<CDmeFilmClip*>(shotPtr);
    std::set<const CDmeDag*> chain;
    if(!child || !shot || !film || (parent && child->GetFileId()!=parent->GetFileId()) ||
       !LockAncestors(parent,child,chain))return false;
    LockAncestors(child,nullptr,chain);
    auto now=FilmToShotTime(film,shot,film->GetStartTime()+DmeTime_t(int(std::llround(frame*10000./fps))));
    std::set<int> ticks;
    int rotationStart=INT_MAX,rotationEnd=INT_MIN;
    bool preservePosition=!mode || flags==2;
    struct Driver {CDmeTransform *t;CDmeChannelsClip *clip;CDmeLog *log;bool rot;};
    struct Rest {Vector p;Quaternion r;};
    struct ScaleInput {CDmeTransform *t;CDmeChannelsClip *clip;CDmeTypedLog<float> *log;float low,high,old;};
    std::vector<ScaleInput> scales;
    std::map<CDmElement*,CDmeTransform*> rescale;
    std::map<CDmElement*,std::pair<CDmeChannelsClip*,CDmeChannel*>> values;
    std::vector<Driver> inputs;
    std::map<CDmeTransform*,Rest> saved;
    for(auto dag:chain)if(auto t=dag->GetTransform())saved[t]={t->GetPosition(),t->GetOrientation()};
    std::set<std::pair<CDmeTransform*,bool>> bound;
    // Only channels on the two ancestor chains contribute. Read the native
    // logs directly so sampling never seeks playback or fires an operator.
    for(int g=0;g<shot->GetTrackGroupCount();++g){
        auto group=shot->GetTrackGroup(g);
        if(!group || group->GetValue<bool>("mute"))continue;
        for(int j=0;j<group->GetTrackCount();++j){
            auto track=group->GetTrack(j);
            if(!track || track->GetValue<bool>("mute"))continue;
            for(int k=0;k<track->GetClipCount();++k){
                auto clip=CastElement<CDmeChannelsClip>(track->GetClip(k));
                if(!clip || clip->IsMute())continue;
                for(int i=0;i<clip->m_Channels.Count();++i){
                    auto ch=clip->m_Channels[i];
                    if(!ch || ch->GetMode()==CM_OFF)continue;
                    auto t=CastElement<CDmeTransform>(ch->GetToElement());
                    auto attr=ch->GetValueString("toAttribute");
                    if(!stricmp(attr,"value") && ch->GetMode()==CM_PLAY)values[ch->GetToElement()]={clip,ch};
                    if(!saved.count(t))continue;
                    if(!stricmp(attr,"scale")){
                        if(ch->GetMode()==CM_PASS && ch->GetFromElement())rescale[ch->GetFromElement()]=t;
                        else if(ch->GetMode()==CM_PLAY){rescale[t]=t;values[t]={clip,ch};}
                        else return false;
                        continue;
                    }
                    bool r=!stricmp(attr,"orientation");
                    if(!r && stricmp(attr,"position"))continue;
                    auto log=ch->GetLog();
                    if(ch->GetMode()!=CM_PLAY || !log || log->GetNumLayers()!=1 ||
                        !bound.insert({t,r}).second || clip->GetTimeScale()<=0)return false;
                    if(r?!CastElement<CDmeTypedLog<Quaternion>>(log):!CastElement<CDmeTypedLog<Vector>>(log))return false;
                    auto layer=log->GetLayer(0);
                    if(!layer || !layer->GetKeyCount())continue;
                    inputs.push_back({t,clip,log,r});
                    if(!preservePosition || (layer->GetKeyCount()==1 && t!=child->GetTransform()))continue;
                    for(int n=0;n<layer->GetKeyCount();++n){
                        auto time=layer->GetKeyTime(n);
                        if(time==DMETIME_MAXTIME || time==DMETIME_MINTIME)continue;
                        int tick=clip->FromChildMediaTime(time,false).GetTenthsOfMS();
                        ticks.insert(tick);
                        if(r && layer->GetKeyCount()>1){
                            if(tick<rotationStart)rotationStart=tick;
                            if(tick>rotationEnd)rotationEnd=tick;
                        }
                    }
                }
            }
        }
    }
    // Read the normalized scale channels at the same shot times as
    // the transform logs. Never advance the live movie while converting.
    for(auto &pair:rescale){
        auto op=pair.first;auto target=pair.second;
        auto input=values[op];auto clip=input.first;
        if(!input.second || clip->GetTimeScale()<=0)return false;
        auto log=CastElement<CDmeTypedLog<float>>(input.second->GetLog());
        if(!log || log->GetNumLayers()!=1)return false;
        float low=0,high=1;
        if(op!=target){
            if(stricmp(op->GetValueString("expr"),"lerp(value, lo, hi)"))return false;
            low=op->GetValue<float>("lo");high=op->GetValue<float>("hi");
        }
        auto layer=log->GetLayer(0);
        if(!layer || !layer->GetKeyCount())continue;
        scales.push_back({target,clip,log,low,high,target->GetValue<float>("scale",1.f)});
        if(preservePosition && layer->GetKeyCount()>1)for(int n=0;n<layer->GetKeyCount();++n){
            auto time=layer->GetKeyTime(n);
            if(time==DMETIME_MAXTIME || time==DMETIME_MINTIME)continue;
            int tick=clip->FromChildMediaTime(time,false).GetTenthsOfMS();
            ticks.insert(tick);
            if(tick<rotationStart)rotationStart=tick;
            if(tick>rotationEnd)rotationEnd=tick;
        }
    }
    // A linear world path becomes an arc in the space of a turning
    // parent. Include the actual frame times as well as every source key.
    if(rotationStart<rotationEnd){
        auto frameAt=[&](int t){
            auto time=ShotToFilmTime(film,shot,DmeTime_t(t));
            return (time-film->GetStartTime()).GetTenthsOfMS()*fps/10000.;
        };
        double first=frameAt(rotationStart),last=frameAt(rotationEnd);
        if(last-first>500000 || first<INT_MIN+1. || last>INT_MAX-1.)return false;
        for(int f=int(std::ceil(first));f<=last;++f){
            auto time=film->GetStartTime()+DmeTime_t(int(std::llround(f*10000./fps)));
            ticks.insert(FilmToShotTime(film,shot,time).GetTenthsOfMS());
        }
    }
    if(mode || ticks.empty() || (now.GetTenthsOfMS()>*ticks.begin() && now.GetTenthsOfMS()<*ticks.rbegin()))
        ticks.insert(now.GetTenthsOfMS());
    CDisableUndoScopeGuard scope;
    bool valid=true;
    for(auto tick:ticks){
        for(auto &d:scales){
            float value=d.log->GetValue(d.clip->ToChildMediaTime(DmeTime_t(tick),false));
            d.t->SetValue("scale",d.low+value*(d.high-d.low));
        }
        for(auto &d:inputs){
            auto time=d.clip->ToChildMediaTime(DmeTime_t(tick),false);
            if(d.rot)d.t->SetOrientation(static_cast<CDmeTypedLog<Quaternion>*>(d.log)->GetValue(time));
            else d.t->SetPosition(static_cast<CDmeTypedLog<Vector>*>(d.log)->GetValue(time));
        }
        Vector p;Quaternion q;
        if(!LockLocal(child,parent,flags,p,q) && !(mode==2 && (flags&1))){valid=false;break;}
        if(mode==2 && (flags&1))p.Init();
        if(mode==2 && (flags&2))q=Quaternion(0,0,0,1);
        auto time=[&](const QtLog *b){return b?static_cast<CDmeChannelsClip*>(b->clip)->ToChildMediaTime(DmeTime_t(tick),false).GetTenthsOfMS():0;};
        emitKey(ctx,0,{time(pos),{p.x,p.y,p.z,0}});
        if(!mode || tick==now.GetTenthsOfMS())emitKey(ctx,1,{time(rot),{q.x,q.y,q.z,q.w}});
    }
    for(auto &d:scales)d.t->SetValue("scale",d.old);
    for(auto &pair:saved){pair.first->SetPosition(pair.second.p);pair.first->SetOrientation(pair.second.r);}
    return valid;
}
