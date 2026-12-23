#include "movieobjects/dmerigconstraintoperators.h"
#include "movieobjects/dmerighandle.h"

// Sample the same transform logs used by playback in shot media time. The
// original poses are restored even when a chain turns out to be unsupported.
namespace BipedHost {
struct Source {
    struct Input {CDmeTransform *target;CDmeChannelsClip *clip;CDmeLog *log;bool rotation;};
    struct Rest {Vector p;Quaternion q;};
    std::map<CDmeTransform*,Rest> saved;
    std::vector<Input> inputs;
    std::set<int> times,held;
    // Interior samples of a hold can drift by a few ulps when a log
    // interpolates identical endpoints. Only resample intervals in which
    // some input changes. Always retain every authored boundary.
    std::map<int,int> varying;
    void interval(int first,int last){
        auto it=varying.find(first);
        if(it==varying.end())varying[first]=last;
        else if(last>it->second)it->second=last;
    }
    template<class T> void gather(CDmeTypedLog<T> *log,CDmeChannelsClip *clip,int lo,int hi){
        auto layer=log->GetLayer(0);
        int prev=lo;
        bool curves=log->IsUsingCurveTypes();
        if(curves)interval(lo,hi);
        for(int i=0;i<layer->GetKeyCount();++i){
            auto key=layer->GetKeyTime(i);
            if(key==DMETIME_MAXTIME || key==DMETIME_MINTIME){interval(lo,hi);continue;}
            int tick=clip->FromChildMediaTime(key,false).GetTenthsOfMS();
            if(tick>=lo && tick<=hi)times.insert(tick);
            if(i && tick>lo && prev<hi && !curves){
                T a=layer->GetKeyValue(i-1),b=layer->GetKeyValue(i);
                if(memcmp(&a,&b,sizeof(T)))interval((std::max)(lo,prev),(std::min)(hi,tick));
            }
            prev=tick;
        }
    }
    ~Source(){
        for(auto &e:saved){e.first->SetPosition(e.second.p);e.first->SetOrientation(e.second.q);}
    }
    bool include(CDmeDag *dag){
        for(;dag;dag=dag->GetParent()){
            auto t=dag->GetTransform();if(!t || dag->GetOverrideParent())return false;
            if(saved.count(t))break;
            saved[t]={t->GetPosition(),t->GetOrientation()};
        }
        return true;
    }
    bool prepare(CDmeFilmClip *film,CDmeFilmClip *shot,const LiveChannels &channels){
        std::set<std::pair<CDmeTransform*,bool>> seen;
        int lo=channels.start,hi=lo+channels.duration-1;
        times.insert(lo);
        for(int g=0;g<shot->GetTrackGroupCount();++g){
            auto group=shot->GetTrackGroup(g);if(!group || group->GetValue<bool>("mute"))continue;
            for(int t=0;t<group->GetTrackCount();++t){
                auto track=group->GetTrack(t);if(!track || track->GetValue<bool>("mute"))continue;
                for(int k=0;k<track->GetClipCount();++k){
                    auto clip=CastElement<CDmeChannelsClip>(track->GetClip(k));
                    if(!clip || clip->IsMute())continue;
                    for(int i=0;i<clip->m_Channels.Count();++i){
                        auto c=clip->m_Channels[i];if(!c || c->GetMode()==CM_OFF)continue;
                        auto target=CastElement<CDmeTransform>(c->GetToElement());if(!saved.count(target))continue;
                        auto field=c->GetValueString("toAttribute");
                        bool r=!stricmp(field,"orientation");if(!r && stricmp(field,"position"))continue;
                        auto log=c->GetLog();
                        if(c->GetMode()!=CM_PLAY || clip->GetTimeScale()<=0 || !log || log->GetNumLayers()!=1 ||
                           !seen.insert({target,r}).second)return false;
                        if(r?!CastElement<CDmeTypedLog<Quaternion>>(log):!CastElement<CDmeTypedLog<Vector>>(log))return false;
                        auto layer=log->GetLayer(0);if(!layer || !layer->GetKeyCount())continue;
                        inputs.push_back({target,clip,log,r});
                        if(layer->GetKeyCount()==1)continue;
                        if(r)gather(static_cast<CDmeTypedLog<Quaternion>*>(log),clip,lo,hi);
                        else gather(static_cast<CDmeTypedLog<Vector>*>(log),clip,lo,hi);
                        times.insert(hi);
                    }
                }
            }
        }
        if(times.size()<=1)return true;
        double fps=channels.clock.fps;
        auto frameAt=[&](int tick){
            auto t=ShotToFilmTime(film,shot,DmeTime_t(tick));
            return (t-film->GetStartTime()).GetTenthsOfMS()*fps/10000.;
        };
        double first=frameAt(lo),last=frameAt(hi);
        if(first<INT_MIN+1. || last>INT_MAX-1. || last<first || last-first>100000)return false;
        auto range=varying.begin();int end=lo;
        for(int f=int(ceil(first));f<=last;++f){
            auto time=film->GetStartTime()+DmeTime_t(int(std::llround(f*10000./fps)));
            int tick=FilmToShotTime(film,shot,time).GetTenthsOfMS();
            while(range!=varying.end() && range->first<=tick){
                end=(std::max)(end,range->second);++range;
            }
            if(tick>=lo && tick<end)times.insert(tick);
        }
        if(times.size()>150000)return false;
        // At the far end of a hold, carry the solved pose forward exactly.
        // Re-solving there can introduce rounding noise, which would turn
        // the entire hold into animated input on a subsequent re-rig.
        range=varying.begin();end=lo;int previous=lo;
        for(auto tick:times){
            while(range!=varying.end() && range->first<tick){
                end=(std::max)(end,range->second);++range;
            }
            if(tick>lo && end<=previous)held.insert(tick);
            previous=tick;
        }
        return true;
    }
    void sample(int tick){
        for(auto &d:inputs){
            auto time=d.clip->ToChildMediaTime(DmeTime_t(tick),false);
            if(d.rotation)d.target->SetOrientation(static_cast<CDmeTypedLog<Quaternion>*>(d.log)->GetValue(time));
            else d.target->SetPosition(static_cast<CDmeTypedLog<Vector>*>(d.log)->GetValue(time));
        }
    }
};
static void pole(CDmeDag *start,CDmeDag *mid,CDmeDag *end,CDmeDag *handle){
    Vector a,b,c;
    start->GetAbsPosition(a);mid->GetAbsPosition(b);end->GetAbsPosition(c);
    Vector dir=c-a;
    if(VectorNormalize(dir)<1e-6f)dir.Init(1,0,0);
    Vector plane=b-a-dir*DotProduct(dir,b-a);
    // Straight limbs have no unique pole. Use a joint-local axis before
    // falling back to a perpendicular in world space.
    if(VectorNormalize(plane)<.0001f){
        matrix3x4_t basis;start->GetAbsTransform(basis);MatrixGetColumn(basis,2,plane);
        plane-=dir*DotProduct(dir,plane);
        if(VectorNormalize(plane)<1e-5f){Vector right;VectorVectors(dir,right,plane);}
    }
    handle->GetTransform()->SetOrientation(Quaternion(0,0,0,1));
    handle->SetAbsPosition(b+plane*((b-a).Length()+(c-b).Length())*.5f);
}
}
bool QtBuildBiped(int handle,const BipedPart *parts,int n,LiveChannels &channels,BipedBinding *bindings,
                   void *context,BipedSample send){
    CDisableUndoScopeGuard scope;
    auto shot=static_cast<CDmeFilmClip*>(channels.clock.shot);
    auto film=static_cast<CDmeFilmClip*>(channels.clock.film);
    auto model=GetElement<CDmeGameModel>(DmElementHandle_t(handle));
    auto scene=shot?shot->GetScene(false):nullptr;
    if(!model || !film || !scene || model->GetFileId()!=shot->GetFileId() || n<=0)return false;
    auto file=shot->GetFileId();
    auto set=CreateElement<CDmeAnimationSet>("rig_biped_simple",file);if(!set)return false;
    NewChannels animation(shot,set,channels);if(!animation.clip)return false;
    BipedHost::Source source;
    auto bone=[&](int i)->CDmeDag*{
        if(i==-1)return model;
        auto transform=i>=0 && unsigned(i)<model->NumBones()?model->GetBone(i):nullptr;
        return transform?transform->GetDag():nullptr;
    };
    for(int i=0;i<n;++i){
        auto &p=parts[i];auto dag=bone(p.bone);
        if(!dag || p.parent>=i || !source.include(dag))return false;
        if(p.role==BipedPart::Limb && (!bone(p.mid) || !bone(p.start) || dag->GetParent()!=bone(p.mid) ||
           bone(p.mid)->GetParent()!=bone(p.start) || p.pole<0 || p.pole>=n))return false;
    }
    if(!source.prepare(film,shot,channels))return false;
    std::vector<CDmeDag*> nodes,goals,toeParents;
    for(int i=0;i<n;++i){
        const auto &p=parts[i];
        auto dag=CreateElement<CDmeRigHandle>(p.name,file);
        if(!dag || !dag->GetTransform())return false;
        dag->GetTransform()->SetName(p.name);dag->SetVisible(true);
        dag->GetTransform()->SetPosition(vec3_origin);
        dag->GetTransform()->SetOrientation(quat_identity);
        if(p.parent>=0){
            auto parent=p.role==BipedPart::Follow?toeParents[p.parent]:nodes[p.parent];
            if(parent->AddChild(dag)<0)return false;
        }
        nodes.push_back(dag);goals.push_back(dag);toeParents.push_back(dag);
        if(!p.roll[0])continue;
        auto &b=bindings[i];
        auto input=CreateElement<CDmElement>(p.roll,file);if(!input)return false;
        input->SetValue("value",.5f);input->SetValue("gameModel",model);
        if(!animation.scalar(input,"value",p.roll,.5f,b.roll))return false;
        for(int j=0;j<4;++j){
            char name[64];sprintf_s(name,"%s%s",p.helper(j),p.roll+strlen(p.roll)-2);
            auto pivot=CreateElement<CDmeDag>(name,file);
            if(!pivot || !pivot->GetTransform() || goals[i]->AddChild(pivot)<0)return false;
            goals[i]=pivot;if(j==1)toeParents[i]=pivot;
            auto t=pivot->GetTransform();
            t->SetName(name);t->SetPosition(Vector(p.offset(j,0),p.offset(j,1),p.offset(j,2)));
            t->SetOrientation(quat_identity);
            if(j&1)continue;
            auto turn=CreateElement<CDmeRigRotationConstraintOperator>(name,file);
            auto expr=CreateElement<CDmeExpressionOperator>(name,file);
            if(!turn || !expr)return false;
            turn->SetSlave(pivot);turn->AddAxis(Vector(1,0,0));b.ops[2+j/2]=turn;
            expr->SetValue("expr",p.expression(j/2));expr->SetValue("footRoll",.5f);
            auto read=animation.clip->CreatePassThruConnection(name,input,"value",expr,"footRoll");
            auto write=animation.clip->CreatePassThruConnection(name,expr,"result",turn,"rotations");
            if(!read || !write)return false;
            read->SetMode(CM_PASS);write->SetMode(CM_PASS);
        }
    }
    if(scene->AddChild(nodes[0])<0)return false;
    struct AttachGuard {
        CDmeDag *scene,*root;
        ~AttachGuard(){if(root)scene->RemoveChild(root);}
    } guard{scene,nodes[0]};
    for(int i=0;i<n;++i){
        const auto &p=parts[i];auto &b=bindings[i];
        if(!animation.transform(nodes[i],nodes[i]->GetTransform(),p.name,b.pose))return false;
        if(p.role==BipedPart::Pole || p.role==BipedPart::Pivot)continue;
        CDmeRigBaseConstraintOperator *op=nullptr;
        if(p.role==BipedPart::Limb){
            auto ik=CreateElement<CDmeRigIKConstraintOperator>(p.name,file);
            if(!ik)return false;
            ik->SetJoints(bone(p.start),bone(p.mid),bone(p.bone));
            ik->SetPoleVectorTarget(nodes[p.pole]);ik->AddHandles(1,&goals[i],nullptr,false,nullptr);
            b.ops[1]=ik;
            for(int j=0;j<2;++j){
                const char *field=j?"midOffset":"startOffset";
                auto control=CreateElement<CDmElement>(field,file);
                if(!animation.connect(control,"value",ik,field,"channel",quat_identity,b.offsets[j]))return false;
                b.offsets[j].write=WriteTransformKeys<Quaternion>;
            }
            op=CreateElement<CDmeRigOrientConstraintOperator>(p.name,file);
        }else op=CreateElement<CDmeRigParentConstraintOperator>(p.name,file);
        if(!op)return false;
        op->SetSlave(bone(p.bone));op->AddHandles(1,&goals[i],nullptr,false,nullptr);
        b.ops[0]=op;
    }
    for(int time:source.times){
        bool changed=!source.held.count(time);
        if(changed)source.sample(time);
        for(int i=0;i<n;++i){
            auto &p=parts[i];auto dag=nodes[i];auto t=dag->GetTransform();
            if(changed && p.role==BipedPart::Pole)BipedHost::pole(bone(p.start),bone(p.bone),bone(p.mid),dag);
            else if(changed && p.role!=BipedPart::Hips){
                matrix3x4_t world;bone(p.bone)->GetAbsTransform(world);dag->SetAbsTransform(world);
            }
            auto v=t->GetPosition();auto q=t->GetOrientation();
            if(!v.IsValid() || !q.IsValid())return false;
            send(context,i,0,{time,{v.x,v.y,v.z,0}});
            send(context,i,1,{time,{q.x,q.y,q.z,q.w}});
        }
        for(int i=0;i<n;++i)if(auto ik=static_cast<CDmeRigIKConstraintOperator*>(bindings[i].ops[1])){
            // Preserve authored twist as independent quaternion logs. One
            // constant offset would match only the pose at the playhead.
            if(changed && !ik->Setup(true))return false;
            for(int k=0;k<2;++k){
                auto q=ik->GetValue<Quaternion>(k?"midOffset":"startOffset");
                if(!q.IsValid())return false;
                send(context,i,k+2,{time,{q.x,q.y,q.z,q.w}});
            }
        }
    }
    if(!animation.attach())return false;
    auto &operators=shot->GetOperators();
    for(int i=0;i<n;++i){
        for(auto op:bindings[i].ops)if(op)operators.AddToTail(static_cast<CDmeOperator*>(op));
        rigHandles[shot].push_back(nodes[i]);
    }
    guard.root=nullptr;return true;
}
void QtDropBiped(int n,LiveChannels &channels,BipedBinding *bindings){
    CDisableUndoScopeGuard scope;
    auto shot=static_cast<CDmeFilmClip*>(channels.clock.shot);
    auto &operators=shot->GetOperators();
    auto &handles=rigHandles[shot];
    for(int i=0;i<n;++i){
        for(auto op:bindings[i].ops)if(op)
            for(int k=operators.Count()-1;k>=0;--k)if(operators[k]==op)operators.Remove(k);
        auto dag=static_cast<CDmeDag*>(bindings[i].pose.ref.dag);
        handles.erase(std::remove(handles.begin(),handles.end(),dag),handles.end());
        if(i==0)shot->GetScene(false)->RemoveChild(dag);
    }
    DropChannels(shot,channels.group);
}

// Solve just the selected rig. This avoids advancing the movie or running
// unrelated pass-through operators, sound and particles during a bake.
bool QtBakeBiped(const LiveChannels &channels,const BipedBinding *bindings,int count,
                 const BipedOutput *out,int n,void *context,BipedSample send){
    CDisableUndoScopeGuard scope;
    auto shot=static_cast<CDmeFilmClip*>(channels.clock.shot);
    auto film=static_cast<CDmeFilmClip*>(channels.clock.film);
    auto clip=static_cast<CDmeChannelsClip*>(channels.clock.clip);
    if(!shot || !film || !clip || !n || !count || clip->IsMute())return false;
    BipedHost::Source source;
    for(int i=0;i<count;++i)if(!source.include(static_cast<CDmeDag*>(bindings[i].pose.ref.dag)))return false;
    for(int i=0;i<n;++i){
        if(!source.include(static_cast<CDmeDag*>(out[i].dag)))return false;
        auto dest=static_cast<CDmeChannelsClip*>(out[i].clip);
        if(dest && (dest->IsMute() || dest->GetTimeScale()<=0 ||
           dest->GetStartTime().GetTenthsOfMS()>channels.start ||
           dest->GetEndTime().GetTenthsOfMS()<channels.start+channels.duration))return false;
    }
    struct Offset {
        CDmeRigIKConstraintOperator *ik;const char *attr;
        CDmeTypedLog<Quaternion> *log;Quaternion original;
    };
    struct Turn {
        CDmeRigRotationConstraintOperator *op;CDmeTypedLog<float> *log;
        float original;bool forward;
    };
    struct Restore {
        std::vector<Offset> list;
        std::vector<Turn> turns;
        ~Restore(){
            for(auto &o:list)o.ik->SetValue(o.attr,o.original);
            for(auto &t:turns)t.op->SetRotation(t.original,0);
        }
    } offsets;
    for(int i=0;i<clip->m_Channels.Count();++i){
        auto channel=clip->m_Channels[i];if(!channel)continue;
        if(channel->GetMode()!=CM_PLAY)continue;
        if(auto f=CastElement<CDmeTypedLog<float>>(channel->GetLog())){
            auto layer=f->GetLayer(0);
            if(f->GetNumLayers()!=1 || !layer || !layer->GetKeyCount())return false;
            for(int k=0;k<count;++k)if(bindings[k].roll.layer==layer){
                source.gather(f,clip,channels.start,channels.start+channels.duration-1);
                for(int j=0;j<2;++j){
                    auto op=static_cast<CDmeRigRotationConstraintOperator*>(bindings[k].ops[2+j]);
                    if(!op)return false;
                    CDmrArray<float> a(op->GetAttribute("rotations"));if(a.Count()!=1)return false;
                    offsets.turns.push_back({op,f,a[0],j!=0});
                }
            }
            continue;
        }
        auto ik=CastElement<CDmeRigIKConstraintOperator>(channel->GetToElement());if(!ik)continue;
        auto attr=channel->GetValueString("toAttribute");
        auto log=CastElement<CDmeTypedLog<Quaternion>>(channel->GetLog());
        if(!log || (strcmp(attr,"startOffset") && strcmp(attr,"midOffset")))return false;
        offsets.list.push_back({ik,attr,log,ik->GetValue<Quaternion>(attr)});
        auto layer=log->GetLayer(0);if(!layer || !layer->GetKeyCount())return false;
        if(layer->GetKeyCount()>1)source.gather(log,clip,channels.start,channels.start+channels.duration-1);
    }
    int expected=0;
    for(int k=0;k<count;++k)if(bindings[k].ops[2])expected+=2;
    if(offsets.turns.size()!=size_t(expected))return false;
    source.times.insert(channels.start+channels.duration-1);
    if(!source.prepare(film,shot,channels))return false;
    for(int time:source.times){
        if(!source.held.count(time)){
            source.sample(time);
            for(auto &o:offsets.list)o.ik->SetValue(o.attr,o.log->GetValue(DmeTime_t(time)));
            for(auto &t:offsets.turns){
                float v=t.log->GetValue(DmeTime_t(time))-.5f;
                t.op->SetRotation(t.forward?(std::max)(0.f,v)*140.f:(std::min)(0.f,v)*100.f,0);
                t.op->Operate();
            }
            // Parts are created parent first. Limb IK solves the upper and lower
            // joints before the orient constraint turns the hand or foot.
            for(int i=0;i<count;++i)for(int j=1;j>=0;--j)
                if(auto op=static_cast<CDmeOperator*>(bindings[i].ops[j]))op->Operate();
        }
        for(int i=0;i<n;++i){
            auto dest=static_cast<CDmeChannelsClip*>(out[i].clip);
            int tick=dest?dest->ToChildMediaTime(DmeTime_t(time),false).GetTenthsOfMS():0;
            auto t=static_cast<CDmeDag*>(out[i].dag)->GetTransform();
            if(out[i].rotation){
                auto q=t->GetOrientation();if(!q.IsValid())return false;
                send(context,i,1,{tick,{q.x,q.y,q.z,q.w}});
            }else{
                auto p=t->GetPosition();if(!p.IsValid())return false;
                send(context,i,0,{tick,{p.x,p.y,p.z,0}});
            }
        }
    }
    return true;
}

// Loaded rigs own real animation-set operators and a dedicated channel
// clip. Bind the actual objects by ID, without reconstructing their offsets.
bool QtBindSavedBiped(int handle,const BipedPart *parts,int count,LiveChannels &channels,
                       BipedBinding *bindings,const char *ids,void **owner){
    auto shot=static_cast<CDmeFilmClip*>(channels.clock.shot);
    auto clip=static_cast<CDmeChannelsClip*>(channels.clock.clip);
    auto model=GetElement<CDmeGameModel>(DmElementHandle_t(handle));
    if(!shot || !clip || !model || clip->IsMute() || clip->GetTimeScale()!=1.f ||
       clip->ToChildMediaTime(clip->GetStartTime(),false)!=clip->GetStartTime())return false;
    channels.start=clip->GetStartTime().GetTenthsOfMS();
    channels.duration=clip->GetDuration().GetTenthsOfMS();
    CDmeAnimationSet *set=nullptr;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(sets[i] && sets[i]->GetValueElement<CDmeGameModel>("gameModel")==model){
        if(set)return false;
        set=sets[i];
    }
    if(!set || channels.duration<=0)return false;
    auto joint=[&](int i)->CDmeDag*{
        if(i==-1)return model;
        auto t=i>=0 && unsigned(i)<model->NumBones()?model->GetBone(i):nullptr;
        return t?t->GetDag():nullptr;
    };
    auto dag=[&](int i){return static_cast<CDmeDag*>(bindings[i].pose.ref.dag);};
    auto &ops=set->GetOperators();
    std::set<CDmeOperator*> rig;
    std::set<CDmAttribute*> driven;
    for(int i=0;i<count;++i){
        auto &p=parts[i];
        auto parent=p.parent<0?shot->GetScene(false):dag(p.parent);
        auto child=[](CDmeDag *parent,const BipedPart &p,int j)->CDmeDag*{
            char name[64];sprintf_s(name,"%s%s",p.helper(j),p.roll+strlen(p.roll)-2);
            if(parent)for(int a=0;a<parent->GetChildCount();++a){
                auto d=parent->GetChild(a);
                if(d && !strcmp(d->GetName(),name))return d;
            }
            return nullptr;
        };
        if(p.parent>=0 && parts[p.parent].roll[0] && p.role==BipedPart::Follow)
            parent=child(child(parent,parts[p.parent],0),parts[p.parent],1);
        if(!parent || !dag(i) || dag(i)->GetParent()!=parent)return false;
        auto goal=dag(i);
        CDmeDag *pivots[2]={};
        if(p.roll[0])for(int j=0;j<4;++j){
            goal=child(goal,p,j);if(!goal)return false;
            if(!(j&1))pivots[j/2]=goal;
        }
        if(p.role==BipedPart::Pole || p.role==BipedPart::Pivot)continue;
        for(int k=0;k<(p.roll[0]?4:p.role==BipedPart::Limb?2:1);++k){
            CDmeRigBaseConstraintOperator *op=nullptr;
            for(int j=0;j<ops.Count();++j)if(ops[j] && !memcmp(&ops[j]->GetId(),ids+64*i+16*k,16)){
                op=CastElement<CDmeRigBaseConstraintOperator>(ops[j]);break;
            }
            if(!op || !rig.insert(op).second)return false;
            if(k<2 && (op->GetTargets().Count()!=1 || !op->GetTargets()[0] || op->GetTargets()[0]->GetDag()!=goal))return false;
            auto slave=[&](const char *attr)->CDmeDag*{
                auto s=op->GetValueElement<CDmeConstraintSlave>(attr);return s?s->GetDag():nullptr;
            };
            if(k>=2){
                if(!CastElement<CDmeRigRotationConstraintOperator>(op) || slave("slave")!=pivots[k-2])return false;
            }else if(k){
                if(!CastElement<CDmeRigIKConstraintOperator>(op) || slave("startJoint")!=joint(p.start) ||
                   slave("midJoint")!=joint(p.mid) || slave("endJoint")!=joint(p.bone) ||
                   op->GetValueElement<CDmeDag>("pvTarget")!=dag(p.pole))return false;
            }else if(slave("slave")!=joint(p.bone) || (p.role==BipedPart::Limb?
                !CastElement<CDmeRigOrientConstraintOperator>(op):!CastElement<CDmeRigParentConstraintOperator>(op)))return false;
            bindings[i].ops[k]=op;
            CUtlVector<CDmAttribute*> output;op->GetOutputAttributes(output);
            for(int j=0;j<output.Count();++j)driven.insert(output[j]);
        }
    }
    auto independent=[&](CDmaElementArray<CDmeOperator> &list){
        for(int i=0;i<list.Count();++i)if(auto op=list[i]){
            if(rig.count(op) || !CastElement<CDmeRigBaseConstraintOperator>(op))continue;
            CUtlVector<CDmAttribute*> output;op->GetOutputAttributes(output);
            for(int j=0;j<output.Count();++j)if(driven.count(output[j]))return false;
        }
        return true;
    };
    if(!independent(shot->GetOperators()))return false;
    for(int j=0;j<sets.Count();++j)if(sets[j] && !independent(sets[j]->GetOperators()))return false;
    *owner=set;return true;
}
void QtSwitchSavedBiped(void *owner,const LiveChannels &channels,const BipedBinding *bindings,int count,bool attach){
    CDisableUndoScopeGuard scope;
    auto shot=static_cast<CDmeFilmClip*>(channels.clock.shot);
    auto clip=static_cast<CDmeChannelsClip*>(channels.clock.clip);
    auto &ops=static_cast<CDmeAnimationSet*>(owner)->GetOperators();
    auto &handles=rigHandles[shot];
    clip->SetMute(!attach);
    for(int i=0;i<count;++i){
        for(auto ptr:bindings[i].ops)if(auto op=static_cast<CDmeOperator*>(ptr)){
            if(attach)ops.AddToTail(op);
            else for(int k=ops.Count()-1;k>=0;--k)if(ops[k]==op)ops.Remove(k);
        }
        auto dag=static_cast<CDmeDag*>(bindings[i].pose.ref.dag);
        if(attach)handles.push_back(dag);
        else handles.erase(std::remove(handles.begin(),handles.end(),dag),handles.end());
        if(!i){
            if(attach)shot->GetScene(false)->AddChild(dag);
            else shot->GetScene(false)->RemoveChild(dag);
        }
    }
}
