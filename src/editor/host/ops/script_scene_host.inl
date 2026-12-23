#include "sfmobjects/dmeprojectedlight.h"

// Use the same lifetime, transform controls and single-key logs as temporary
// rig handles. No animation set is attached to the shot until the script commits.
bool QtScriptSceneDag(void *film,const char *name,bool light,FieldData &dag,FieldData &control){
    dag={};control={};
    if(!film || !name || !*name)return false;
    CDisableUndoScopeGuard undo;
    auto file=static_cast<CDmeFilmClip*>(film)->GetFileId();
    ScriptRigs::Node node;
    CDmeDag *item=light?node.add(CreateElement<CDmeProjectedLight>(name,file))
                        :node.add(CreateElement<CDmeDag>(name,file));
    if(!item || !item->GetTransform()){node.release();return false;}
    item->SetVisible(true);
    item->GetTransform()->SetName(name);
    node.control=node.add(CreateElement<CDmeTransformControl>(light?"transform":name,file));
    if(!node.control || !node.connect(item,false,node.position) || !node.connect(item,true,node.orientation)){
        node.release();return false;
    }
    node.pose(item,vec3_origin,quat_identity);
    dag=ScriptRigs::element(item);
    control=ScriptRigs::element(node.control);
    ScriptRigs::install(item,node);
    return true;
}

bool QtScriptSceneParent(void *child,void *parent,bool keep){
    auto dag=static_cast<CDmeDag*>(child),next=static_cast<CDmeDag*>(parent);
    auto found=ScriptRigs::nodes.find(dag);
    if(found==ScriptRigs::nodes.end())return false;
    auto old=dag->GetParent();
    if(old==next)return true;
    if(next && (!next->GetTransform() || next->GetFileId()!=dag->GetFileId() ||
                ScriptConstraintCycle(dag,{next})))return false;
    Vector p;Quaternion q;
    if(keep){
        auto world=ScaledDag::sample(dag),basis=ScaledDag::sample(next);
        if(!IsFinite(basis.scale) || fabs(basis.scale)<.000001f)return false;
        matrix3x4_t inverse,local;
        MatrixInvert(basis.rigid,inverse);
        ConcatTransforms(inverse,world.rigid,local);
        MatrixAngles(local,q,p);
        p/=basis.scale;
        if(!p.IsValid() || !q.IsValid())return false;
    }
    CDisableUndoScopeGuard undo;
    if(old && !old->RemoveChild(dag))return false;
    if(next && next->AddChild(dag)<0){
        if(old)old->AddChild(dag);
        return false;
    }
    if(keep)found->second.pose(dag,p,q);
    // QtClearScriptRigs removes any temporary children of the live scene.
    return true;
}

// Match CDmAnimUtils::TransformDagNodes on a newly created DAG, updating the
// temporary keys as well as the transform. Keep scale out of rotation matrices.
bool QtScriptSceneMove(void *item,bool rotate,const float *xyz,int space,void *reference,bool relative){
    auto dag=static_cast<CDmeDag*>(item),ref=static_cast<CDmeDag*>(reference);
    auto found=ScriptRigs::nodes.find(dag);
    if(found==ScriptRigs::nodes.end() || !xyz || space<0 || space>3)return false;
    if(space==3 && (!ref || !ref->GetTransform() || ref->GetFileId()!=dag->GetFileId()))return false;
    Vector value(xyz[0],xyz[1],xyz[2]);
    if(!value.IsValid())return false;
    Vector p=dag->GetTransform()->GetPosition();
    Quaternion q=dag->GetTransform()->GetOrientation();
    ScaledDag::Frame basis,parent;
    if(space==2){
        dag->GetLocalMatrix(basis.rigid);
        basis.scale=dag->GetTransform()->GetValue<float>("scale",1.f);
    }else if(space==3)basis=ScaledDag::sample(ref);
    if(space==0 || space==3)parent=ScaledDag::sample(dag->GetParent());
    matrix3x4_t inverse;
    MatrixInvert(parent.rigid,inverse);
    if(rotate){
        RadianEuler angles(DEG2RAD(value.x),DEG2RAD(value.y),DEG2RAD(value.z));
        Quaternion rotation(angles);
        if(!rotation.IsValid())return false;
        if(relative){
            Vector axis,world,local;float angle;
            QuaternionAxisAngle(rotation,axis,angle);
            VectorRotate(axis,basis.rigid,world);
            VectorRotate(world,inverse,local);
            Quaternion delta,previous=q;
            AxisAngleQuaternion(local,angle,delta);
            QuaternionMult(delta,previous,q);
        }else{
            matrix3x4_t requested,world,local;
            QuaternionMatrix(rotation,requested);
            ConcatTransforms(requested,basis.rigid,world);
            ConcatTransforms(world,inverse,local);
            MatrixQuaternion(local,q);
        }
    }else{
        if(!IsFinite(parent.scale) || fabs(parent.scale)<.000001f || !IsFinite(basis.scale))return false;
        Vector world,local;
        VectorTransform(value*basis.scale,basis.rigid,world);
        if(relative)VectorRotate(world,inverse,local);
        else VectorTransform(world,inverse,local);
        p=(relative?p:vec3_origin)+local/parent.scale;
    }
    if(!p.IsValid() || !q.IsValid())return false;
    CDisableUndoScopeGuard undo;
    found->second.pose(dag,p,q);
    return true;
}

// Stock create_lights.py drops the constraints after positioning its lights.
// Evaluate only operators with a temporary slave and retain the solved local
// pose in its channels. Aim depends on the point constraint's solved position.
bool QtScriptSceneSolve(void *item){
    auto dag=static_cast<CDmeDag*>(item);
    auto found=ScriptRigs::nodes.find(dag);
    if(found==ScriptRigs::nodes.end())return false;
    CDisableUndoScopeGuard undo;
    for(int pass=0;pass<2;++pass){
        for(const auto &entry:ScriptConstraints::pending){
            if(entry.owned.empty())continue;
            auto op=GetElement<CDmeRigBaseConstraintOperator>(entry.owned.front());
            if(!op || op->GetSlave()!=dag)continue;
            if(pass==0){
                if(CastElement<CDmeRigPointConstraintOperator>(op) ||
                   CastElement<CDmeRigParentConstraintOperator>(op))op->Operate();
            }else if(CastElement<CDmeRigAimConstraintOperator>(op) ||
                     CastElement<CDmeRigOrientConstraintOperator>(op))op->Operate();
        }
    }
    Vector p=dag->GetTransform()->GetPosition();
    Quaternion q=dag->GetTransform()->GetOrientation();
    if(!p.IsValid() || !q.IsValid())return false;
    found->second.pose(dag,p,q);
    return true;
}
