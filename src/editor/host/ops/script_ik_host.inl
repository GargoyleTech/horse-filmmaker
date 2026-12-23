// Use the live operator's two-pass Setup solve for the current pose. Keep
// source channels connected until the complete script edit is serialized.
bool QtScriptIK(void *goal,void *pole,void *start,void *mid,void *end,bool maintain,
                const float *axis,float *out,const char *name,bool controls,FieldData &first){
    first={};
    auto target=static_cast<CDmeDag*>(goal),pv=static_cast<CDmeDag*>(pole);
    auto a=static_cast<CDmeDag*>(start),b=static_cast<CDmeDag*>(mid),c=static_cast<CDmeDag*>(end);
    if(!target || !axis || !out || !name)return false;
    auto file=target->GetFileId();
    std::set<CDmeDag*> unique;
    for(auto dag:{target,a,b,c}){
        if(!dag || dag->GetFileId()!=file || !dag->GetTransform() || !unique.insert(dag).second)return false;
    }
    if(pv && (pv->GetFileId()!=file || !pv->GetTransform() || unique.count(pv)))return false;
    if(c->GetParent()!=b || b->GetParent()!=a || ScriptConstraintCycle(a,{target,pv}))return false;
    CDisableUndoScopeGuard undo;
    ScriptConstraints::Pending item;
    struct Rollback{
        ScriptConstraints::Pending *item;
        ~Rollback(){if(item)item->release();}
    } rollback={&item};
    auto ik=item.add(CreateElement<CDmeRigIKConstraintOperator>(name,file));
    if(!ik || !ik->GetConstraintSlave())return false;
    item.temporary.insert(ik->GetConstraintSlave()->GetHandle());
    ik->SetJoints(a,b,c);
    ik->AddHandles(1,&target,nullptr,maintain,nullptr);
    ik->SetPoleVector(Vector(axis[0],axis[1],axis[2]));
    ik->SetPoleVectorTarget(pv);
    if(ik->GetTargets().Count()!=1)return false;
    auto writeQuat=[&](const Quaternion &q){
        if(!q.IsValid())return false;
        *out++=q.x;*out++=q.y;*out++=q.z;*out++=q.w;
        return true;
    };
    for(auto key:{"startJoint","midJoint","endJoint"}){
        auto slave=ik->GetValueElement<CDmeConstraintSlave>(key);
        if(!slave || !slave->GetDag())return false;
        auto transform=slave->GetDag()->GetTransform();
        slave->SetBasePosition(transform->GetPosition());
        slave->SetBaseOrientation(transform->GetOrientation());
        item.temporary.insert(slave->GetHandle());
        auto p=slave->GetBasePosition();
        if(!p.IsValid())return false;
        *out++=p.x;*out++=p.y;*out++=p.z;
        if(!writeQuat(slave->GetBaseOrientation()))return false;
    }
    if(!ik->Setup(maintain) || !writeQuat(ik->GetValue<Quaternion>("startOffset")) ||
       !writeQuat(ik->GetValue<Quaternion>("midOffset")))return false;
    auto handle=ik->GetTargets()[0];
    if(!handle || (controls && !item.addWeight(handle,name)))return false;
    item.temporary.insert(handle->GetHandle());
    first={&handle->GetId(),handle->GetTypeString(),nullptr,AT_ELEMENT,int(handle->GetHandle())};
    ScriptConstraints::pending.push_back(std::move(item));
    rollback.item=nullptr;
    return true;
}
