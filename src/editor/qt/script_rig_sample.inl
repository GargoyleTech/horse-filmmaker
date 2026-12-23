// GenerateSamples solves a handle's world motion before the script reparents
// it. Convert the sampled result to the final hierarchy in one pass so the
// handle never has to drive the user's live scene while the script runs.
namespace ScriptSample {
struct Node {
    matrix3x4_t world,rest;
    Vector position;
    Quaternion rotation;
    int pending=0;
    std::vector<int> next;
};

// Source::sample reads transform logs only. A previously attached rig or
// animated scale on any source ancestor needs the full operator graph.
static const char *inputProblem(CDmeFilmClip *shot,const BipedHost::Source &source){
    auto driven=[&](CDmaElementArray<CDmeOperator> &ops){
        for(int i=0;i<ops.Count();++i)if(auto op=CastElement<CDmeRigBaseConstraintOperator>(ops[i])){
            for(auto key:{"slave","startJoint","midJoint","endJoint"}){
                auto binding=op->GetValueElement<CDmeConstraintSlave>(key);
                if(binding && binding->GetDag() && source.saved.count(binding->GetDag()->GetTransform()))return true;
            }
        }
        return false;
    };
    if(driven(shot->GetOperators()))return "source transform has a shot constraint";
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i)if(sets[i] && driven(sets[i]->GetOperators()))return "source transform already has a rig constraint";
    for(int g=0;g<shot->GetTrackGroupCount();++g){
        auto group=shot->GetTrackGroup(g);if(!group || group->GetValue<bool>("mute"))continue;
        for(int t=0;t<group->GetTrackCount();++t){
            auto track=group->GetTrack(t);if(!track || track->GetValue<bool>("mute"))continue;
            for(int k=0;k<track->GetClipCount();++k){
                auto clip=CastElement<CDmeChannelsClip>(track->GetClip(k));
                if(!clip || clip->IsMute())continue;
                for(int j=0;j<clip->m_Channels.Count();++j){
                    auto c=clip->m_Channels[j];
                    if(c && c->GetMode()!=CM_OFF && !stricmp(c->GetValueString("toAttribute"),"scale") &&
                       source.saved.count(CastElement<CDmeTransform>(c->GetToElement())))return "source transform has animated scale";
                }
            }
        }
    }
    return nullptr;
}
}

const char *QtScriptBakeHandles(void *filmPtr,void *shotPtr,double fps,const ScriptBakeHandle *handles,int count,int &failedHandle,
                         void *ctx,void (*send)(void*,int,int,const PoseKey&)){
    failedHandle=-1;
    auto fail=[&](int handle,const char *reason){failedHandle=handle;return reason;};
    auto film=static_cast<CDmeFilmClip*>(filmPtr);
    auto shot=static_cast<CDmeFilmClip*>(shotPtr);
    if(!film || !shot || !handles || count<=0 || !send || !(fps>0 && fps<=10000) ||
       shot->GetFileId()!=film->GetFileId() || !(shot->GetTimeScale()>0))return "invalid shot, time scale, or sampling request";
    LiveChannels span{};
    span.clock.film=film;span.clock.shot=shot;span.clock.fps=fps;
    span.start=shot->ToChildMediaTime(shot->GetStartTime(),false).GetTenthsOfMS();
    int end=shot->ToChildMediaTime(shot->GetEndTime(),false).GetTenthsOfMS();
    if(end<=span.start || (long long)end-span.start>INT_MAX)return "invalid shot sampling span";
    span.duration=end-span.start;

    CDisableUndoScopeGuard undo;
    BipedHost::Source source; // restores the original input poses on every exit
    AnchoredPreset::Hierarchy tree;
    std::vector<ScriptSample::Node> nodes(count);
    std::map<void*,int> byDag;
    for(int i=0;i<count;++i){
        const auto &h=handles[i];
        auto dag=static_cast<CDmeDag*>(h.dag);
        if(!dag || !dag->GetTransform() || dag->GetFileId()!=shot->GetFileId() ||
           !byDag.emplace(h.dag,i).second || h.parent < -1 || h.parent>=count ||
           (h.parentSpace && (!h.pos || h.pos!=h.rot)))return fail(i,"invalid handle transform, parent, or input space");
        dag->GetLocalMatrix(nodes[i].rest);
        if(!AnchoredPreset::finiteMatrix(nodes[i].rest))return fail(i,"nonfinite rest transform");
    }
    // Parents and any constraints between handles must be solved first.
    std::vector<int> order;
    for(int i=0;i<count;++i){
        const auto &h=handles[i];
        auto depend=[&](int index){nodes[index].next.push_back(i);++nodes[i].pending;};
        if(h.parent>=0)depend(h.parent);
        for(auto ptr:{h.pos,h.rot})if(ptr){
            auto input=byDag.find(ptr);
            if(input!=byDag.end())depend(input->second);
            else{
                auto dag=static_cast<CDmeDag*>(ptr);
                if(dag->GetFileId()!=shot->GetFileId() || !tree.include(dag) || !source.include(dag))
                    return fail(i,"external or unsupported source transform");
            }
        }
        if(!nodes[i].pending)order.push_back(i);
    }
    for(size_t k=0;k<order.size();++k)
        for(int child:nodes[order[k]].next)if(!--nodes[child].pending)order.push_back(child);
    if(int(order.size())!=count){
        for(int i=0;i<count;++i)if(nodes[i].pending)return fail(i,"cyclic handle dependencies");
        return "unresolved handle dependencies";
    }
    if(const char *reason=ScriptSample::inputProblem(shot,source))return reason;
    if(!source.prepare(film,shot,span))return "source channels cannot be sampled over this shot span";

    matrix3x4_t identity;SetIdentityMatrix(identity);
    auto worldOf=[&](void *ptr,matrix3x4_t &matrix){
        auto found=byDag.find(ptr);
        if(found!=byDag.end())MatrixCopy(nodes[found->second].world,matrix);
        else static_cast<CDmeDag*>(ptr)->GetAbsTransform(matrix);
    };
    for(int tick:source.times){
        bool changed=!source.held.count(tick);
        if(changed)source.sample(tick);
        for(int i:order){
            const auto &h=handles[i];
            auto &n=nodes[i];
            if(changed){
                const auto &parent=h.parent<0?identity:nodes[h.parent].world;
                ConcatTransforms(parent,n.rest,n.world);
                // Point offsets are in world axes. Parent offsets rotate
                // with the target. Both apply the local rotation offset
                // on the right of the target orientation.
                matrix3x4_t target;
                if(h.rot){
                    worldOf(h.rot,target);
                    Quaternion q,rot,offset(h.offset[3],h.offset[4],h.offset[5],h.offset[6]);
                    if(!offset.IsValid() || QuaternionNormalize(offset)<1e-6f)return fail(i,"invalid rotation offset");
                    MatrixQuaternion(target,q);QuaternionMult(q,offset,rot);
                    Vector p;MatrixGetColumn(n.world,3,p);QuaternionMatrix(rot,p,n.world);
                }
                if(h.pos){
                    if(h.rot!=h.pos)worldOf(h.pos,target);
                    Vector p,offset(h.offset[0],h.offset[1],h.offset[2]);
                    if(h.parentSpace)VectorTransform(offset,target,p);
                    else{MatrixGetColumn(target,3,p);p+=offset;}
                    MatrixSetColumn(p,3,n.world);
                }
                matrix3x4_t inverse,local;MatrixInvert(parent,inverse);ConcatTransforms(inverse,n.world,local);
                float pose[7];
                if(!AnchoredPreset::writePose(local,pose))return fail(i,"cannot convert sampled pose to the handle's parent space");
                n.position.Init(pose[0],pose[1],pose[2]);
                Quaternion q(pose[3],pose[4],pose[5],pose[6]);
                if(tick==span.start)n.rotation=q;
                else{Quaternion aligned;QuaternionAlign(n.rotation,q,aligned);n.rotation=aligned;}
            }
            const auto &p=n.position;const auto &q=n.rotation;
            send(ctx,i,0,{tick,{p.x,p.y,p.z,0}});
            send(ctx,i,1,{tick,{q.x,q.y,q.z,q.w}});
        }
    }
    return nullptr;
}
