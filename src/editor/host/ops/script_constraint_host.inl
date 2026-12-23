#include "movieobjects/dmerigconstraintoperators.h"

// The serialised edit is submitted only once Python returns. Keep a detached
// native graph for inspection during that submission. Its own slave and
// targets are destroyed by the operator. Never recursively delete references
// to the source DAGs, or add temporary channels to a live animation clip.
namespace ScriptConstraints {
struct Pending {
    std::vector<DmElementHandle_t> owned;
    std::set<DmElementHandle_t> temporary;
    template<class T> T *add(T *p){
        if(p){
            owned.push_back(p->GetHandle());
            temporary.insert(p->GetHandle());
        }
        return p;
    }
    void release(){
        for(auto i=owned.rbegin();i!=owned.rend();++i)DestroyElement(GetElement<CDmElement>(*i));
    }
    bool addWeight(CDmeConstraintTarget *target,const char *name){
        char label[256];
        auto file=target->GetFileId();
        auto dag=target->GetDag();
        V_snprintf(label,sizeof label,"%s - %s weight",name,dag->GetName());
        auto control=add(CreateElement<CDmElement>(label,file));
        V_snprintf(label,sizeof label,"%s - %s targetWeight",name,dag->GetName());
        auto channel=add(CreateElement<CDmeChannel>(label,file));
        if(!control || !channel)return false;
        control->SetValue("value",target->GetWeight());
        control->SetValue("defaultValue",target->GetWeight());
        control->SetValue("channel",channel);
        channel->SetInput(control,"value");
        channel->SetOutput(target->GetWeightAttribute());
        channel->SetMode(CM_PLAY);
        auto log=CastElement<CDmeTypedLog<float>>(add(channel->GetLog()));
        if(!log || log->GetNumLayers()!=1)return false;
        auto layer=add(log->GetLayer(0));
        if(!layer)return false;
        layer->SetKey(DmeTime_t(0),target->GetWeight());
        return true;
    }
};
static std::vector<Pending> pending;
}

void QtDropScriptDrivers(void *dag){
    // GenerateSamples may reverse a relationship later in the same script.
    // Stop treating the removed temporary constraint as a cycle.
    CDisableUndoScopeGuard undo;
    auto &items=ScriptConstraints::pending;
    for(auto i=items.begin();i!=items.end();){
        auto op=GetElement<CDmeRigBaseConstraintOperator>(i->owned.front());
        if(op && op->GetSlave()==dag){i->release();i=items.erase(i);}
        else ++i;
    }
}
void QtClearScriptConstraints(){
    CDisableUndoScopeGuard undo;
    for(auto &item:ScriptConstraints::pending)item.release();
    ScriptConstraints::pending.clear();
}

bool QtTemporaryScriptElement(void *film,const void *guid){
    if(!guid)return false;
    auto root=FieldOwner(film,-1,guid);
    if(!root)return false;
    for(const auto &item:ScriptConstraints::pending)
        if(item.temporary.count(root->GetHandle()))return true;
    return false;
}

// The live DAG transforms include animation and existing operators at the
// playhead. Follow those inputs before introducing a new dependency.
static bool ScriptConstraintCycle(const CDmeDag *slave,const std::vector<CDmeDag*> &targets){
    std::vector<const CDmeDag*> pending(targets.begin(),targets.end());
    std::set<const CDmeDag*> seen;
    while(!pending.empty()){
        auto dag=pending.back();pending.pop_back();
        if(!dag || !seen.insert(dag).second)continue;
        if(dag==slave)return true;
        pending.push_back(dag->GetParent());
        pending.push_back(dag->GetOverrideParent(true));
        CUtlVector<CDmeRigBaseConstraintOperator*> drivers;
        CDmeRigBaseConstraintOperator::FindDagConstraints(dag,drivers);
        for(int i=0;i<drivers.Count();++i)if(auto op=drivers[i]){
            const auto &inputs=op->GetTargets();
            for(int j=0;j<inputs.Count();++j)if(inputs[j])pending.push_back(inputs[j]->GetDag());
            if(CastElement<CDmeRigAimConstraintOperator>(op))pending.push_back(op->GetValueElement<CDmeDag>("upSpaceTarget"));
            if(CastElement<CDmeRigIKConstraintOperator>(op))pending.push_back(op->GetValueElement<CDmeDag>("pvTarget"));
        }
    }
    return false;
}

// Output: local base pose, then one position/orientation offset per
// target in selection order, then the single aim offset quaternion.
bool QtScriptOffsets(int kind,void *slave,void **targets,int count,bool maintain,float weight,float *out,
                     const char *name,bool controls,const float *up,void *reference,FieldData &first){
    first={};
    auto dag=static_cast<CDmeDag*>(slave);
    if(!dag || !dag->GetTransform() || !targets || count<1 || !out || !name)return false;
    std::vector<CDmeDag*> nodes;
    std::set<CDmeDag*> unique;
    for(int i=0;i<count;++i){
        auto target=static_cast<CDmeDag*>(targets[i]);
        if(!target || !target->GetTransform() || target->GetFileId()!=dag->GetFileId() ||
           !unique.insert(target).second)return false;
        nodes.push_back(target);
    }
    auto upSpace=static_cast<CDmeDag*>(reference);
    if(upSpace && (upSpace->GetFileId()!=dag->GetFileId() || ScriptConstraintCycle(dag,{upSpace})))return false;
    if(ScriptConstraintCycle(dag,nodes))return false;

    // Let the same operators that evaluate the saved shot calculate their
    // offsets. Never attach the scratch operator to the shot or run Operate().
    CDisableUndoScopeGuard undo;
    auto file=dag->GetFileId();
    CDmeRigBaseConstraintOperator *op=nullptr;
    CDmeRigAimConstraintOperator *aim=nullptr;
    ScriptConstraints::Pending *reuse=nullptr;
    // Multiple calls on one slave must expose the same operator to the
    // script, including its first target and any previously added weights.
    for(auto &previous:ScriptConstraints::pending){
        auto candidate=GetElement<CDmeRigBaseConstraintOperator>(previous.owned.front());
        if(!candidate || candidate->GetSlave()!=dag)continue;
        if((kind==0 && CastElement<CDmeRigPointConstraintOperator>(candidate)) ||
           (kind==1 && CastElement<CDmeRigOrientConstraintOperator>(candidate)) ||
           (kind==2 && CastElement<CDmeRigParentConstraintOperator>(candidate))){
            const auto &old=candidate->GetTargets();
            for(int i=0;i<old.Count();++i)if(old[i] && unique.count(old[i]->GetDag()))return false;
            reuse=&previous;op=candidate;name=candidate->GetName();break;
        }
    }
    if(!reuse)switch(kind){
        case 0:op=CreateElement<CDmeRigPointConstraintOperator>(name,file);break;
        case 1:op=CreateElement<CDmeRigOrientConstraintOperator>(name,file);break;
        case 2:op=CreateElement<CDmeRigParentConstraintOperator>(name,file);break;
        case 3:op=aim=CreateElement<CDmeRigAimConstraintOperator>(name,file);break;
        default:return false;
    }
    ScriptConstraints::Pending created;
    auto &item=reuse?*reuse:created;
    struct Rollback {
        ScriptConstraints::Pending *item;
        ~Rollback(){if(item)item->release();}
    } rollback={&created};
    if(!reuse)item.add(op);
    if(!op || !op->GetConstraintSlave())return false;
    if(!reuse)op->SetSlave(dag);
    int initial=op->GetTargets().Count();
    std::vector<float> weights(count,weight);
    op->AddHandles(count,nodes.data(),weights.data(),maintain,nullptr);
    const auto &handles=op->GetTargets();
    if(handles.Count()!=initial+count)return false;
    if(aim)aim->SetUpVector(Vector(up[0],up[1],up[2]),maintain,upSpace);

    auto rotation=[&](const Quaternion &q){
        if(!q.IsValid())return false;
        *out++=q.x;*out++=q.y;*out++=q.z;*out++=q.w;
        return true;
    };
    auto pose=[&](const Vector &p,const Quaternion &q){
        if(!p.IsValid())return false;
        *out++=p.x;*out++=p.y;*out++=p.z;
        return rotation(q);
    };
    auto base=op->GetConstraintSlave();
    item.temporary.insert(base->GetHandle());
    if(!pose(base->GetBasePosition(),base->GetBaseOrientation()))return false;
    for(int i=0;i<count;++i){
        auto handle=handles[initial+i];
        if(!handle || handle->GetDag()!=nodes[i] ||
           !pose(handle->GetPositionOfffset(),handle->GetOrientationOffset()))return false;
        item.temporary.insert(handle->GetHandle());
        if(controls && !item.addWeight(handle,name))return false;
    }
    if(!rotation(aim?aim->GetValue<Quaternion>("aimOffset"):quat_identity))return false;
    if(!reuse)ScriptConstraints::pending.push_back(std::move(created));
    rollback.item=nullptr;
    auto target=handles[0];
    first={&target->GetId(),target->GetTypeString(),nullptr,AT_ELEMENT,int(target->GetHandle())};
    return true;
}
