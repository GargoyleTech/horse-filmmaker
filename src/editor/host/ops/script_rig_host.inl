#include "movieobjects/dmerig.h"
#include "movieobjects/dmerighandle.h"
#include "movieobjects/dmetransformcontrol.h"

// Python can inspect a handle, parent it or use it as a constraint target
// before the complete submission becomes one structural movie edit. Keep
// that temporary hierarchy separate from the loaded shot and its channels.
namespace ScriptRigs {
struct Node {
    CDmeTransformControl *control=nullptr;
    CDmeTypedLogLayer<Vector> *position=nullptr;
    CDmeTypedLogLayer<Quaternion> *orientation=nullptr;
    std::vector<DmElementHandle_t> owned;

    template<class T> T *add(T *element){
        if(element)owned.push_back(element->GetHandle());
        return element;
    }
    void release(){
        // CDmeDag::OnDestruction destroys its own transform. The children,
        // control, channels and logs each have their own lifetime.
        for(auto i=owned.rbegin();i!=owned.rend();++i)DestroyElement(GetElement<CDmElement>(*i));
        owned.clear();
    }
    template<class T> bool connect(CDmeDag *dag,bool rotation,CDmeTypedLogLayer<T> *&layer){
        std::string name=std::string(dag->GetName())+(rotation?"_rot_channel":"_pos_channel");
        auto channel=add(CreateElement<CDmeChannel>(name.c_str(),dag->GetFileId()));
        if(!channel)return false;
        channel->SetInput(control,rotation?"valueOrientation":"valuePosition");
        channel->SetOutput(dag->GetTransform(),rotation?"orientation":"position");
        channel->SetMode(CM_PLAY);
        auto log=CastElement<CDmeTypedLog<T>>(add(channel->GetLog()));
        if(!log || log->GetNumLayers()!=1)return false;
        layer=add(log->GetLayer(0));
        if(!layer)return false;
        if(rotation)control->SetOrientationChannel(channel);
        else control->SetPositionChannel(channel);
        return true;
    }
    void pose(CDmeDag *dag,const Vector &p,const Quaternion &q){
        dag->GetTransform()->SetPosition(p);
        dag->GetTransform()->SetOrientation(q);
        if(!control)return;
        control->SetPosition(p);control->SetOrientation(q);
        if(position)position->SetKey(DmeTime_t(0),p);
        if(orientation)orientation->SetKey(DmeTime_t(0),q);
    }
};
static std::map<CDmeDag*,Node> nodes;
static Node groups;
static std::set<DmElementHandle_t> temporary;
static void install(CDmeDag *dag,Node &node){
    temporary.insert(node.owned.begin(),node.owned.end());
    temporary.insert(dag->GetTransform()->GetHandle());
    nodes.emplace(dag,std::move(node));
}
static FieldData element(CDmElement *p){
    if(!p)return {};
    return {&p->GetId(),p->GetTypeString(),nullptr,AT_ELEMENT,int(p->GetHandle())};
}
}

bool QtTemporaryRigElement(void *film,const void *guid){
    auto element=guid?FieldOwner(film,-1,guid):nullptr;
    return element && ScriptRigs::temporary.count(element->GetHandle())!=0;
}
void QtClearScriptRigs(){
    CDisableUndoScopeGuard undo;
    for(auto &entry:ScriptRigs::nodes){
        auto parent=entry.first->GetParent();
        if(parent)parent->RemoveChild(entry.first);
    }
    for(auto &entry:ScriptRigs::nodes)entry.second.release();
    ScriptRigs::groups.release();
    ScriptRigs::nodes.clear();ScriptRigs::temporary.clear();
}
bool QtScriptBeginRig(void *film,const char *name,FieldData &out){
    out={};
    if(!film || !name || !*name)return false;
    CDisableUndoScopeGuard undo;
    ScriptRigs::Node node;
    auto rig=node.add(CreateElement<CDmeRig>(name,static_cast<CDmeFilmClip*>(film)->GetFileId()));
    if(!rig || !rig->GetTransform()){node.release();return false;}
    rig->GetTransform()->SetName(name);
    node.pose(rig,vec3_origin,quat_identity);
    ScriptRigs::install(rig,node);
    out=ScriptRigs::element(rig);
    return true;
}
bool QtScriptCreateHandle(void *film,void *rig,const char *name,const float *pose,int parts,
                          FieldData &dag,FieldData &control){
    dag={};control={};
    if(!film || !name || !*name || !pose || parts<0 || parts>3)return false;
    auto file=static_cast<CDmeFilmClip*>(film)->GetFileId();
    auto parent=static_cast<CDmeDag*>(rig);
    if(parent && (!ScriptRigs::nodes.count(parent) || !CastElement<CDmeRig>(parent) ||
                  parent->GetFileId()!=file))return false;
    Vector p(pose[0],pose[1],pose[2]);QAngle angles(pose[4],pose[5],pose[3]);
    if(!p.IsValid() || !angles.IsValid())return false;
    Quaternion q;AngleQuaternion(angles,q);
    if(!q.IsValid())return false;
    CDisableUndoScopeGuard undo;
    ScriptRigs::Node node;
    auto handle=node.add(CreateElement<CDmeRigHandle>(name,file));
    if(!handle || !handle->GetTransform()){node.release();return false;}
    handle->GetTransform()->SetName(name);
    handle->SetVisible(true);
    if(parts){
        node.control=node.add(CreateElement<CDmeTransformControl>(name,file));
        if(!node.control || ((parts&1) && !node.connect(handle,false,node.position)) ||
           ((parts&2) && !node.connect(handle,true,node.orientation))){
            node.release();return false;
        }
    }
    node.pose(handle,p,q);
    if(parent && parent->AddChild(handle)<0){node.release();return false;}
    dag=ScriptRigs::element(handle);
    control=ScriptRigs::element(node.control);
    ScriptRigs::install(handle,node);
    return true;
}
bool QtScriptParentHandle(void *child,void *parent,bool keep){
    auto dag=static_cast<CDmeDag*>(child),next=static_cast<CDmeDag*>(parent);
    auto found=ScriptRigs::nodes.find(dag);
    if(found==ScriptRigs::nodes.end() || !CastElement<CDmeRigHandle>(dag))return false;
    if(next && (!ScriptRigs::nodes.count(next) || next->GetFileId()!=dag->GetFileId()))return false;
    auto old=dag->GetParent();
    if(old==next)return true;
    if(old && !ScriptRigs::nodes.count(old))return false;
    if(next && ScriptConstraintCycle(dag,{next}))return false;
    Vector p;Quaternion q;
    if(keep){
        matrix3x4_t world;dag->GetAbsTransform(world);
        if(next){
            matrix3x4_t basis,inverse,local;
            next->GetAbsTransform(basis);
            MatrixInvert(basis,inverse);ConcatTransforms(inverse,world,local);
            MatrixAngles(local,q,p);
        }else MatrixAngles(world,q,p);
        if(!p.IsValid() || !q.IsValid())return false;
    }
    CDisableUndoScopeGuard undo;
    if(old && !old->RemoveChild(dag))return false;
    if(next && next->AddChild(dag)<0){
        if(old)old->AddChild(dag);
        return false;
    }
    if(keep)found->second.pose(dag,p,q);
    return true;
}
bool QtScriptHandleLocal(void *dag,float *out){
    auto node=static_cast<CDmeDag*>(dag);
    if(!out || !ScriptRigs::nodes.count(node) || !node->GetTransform())return false;
    const auto &p=node->GetTransform()->GetPosition();
    const auto &q=node->GetTransform()->GetOrientation();
    if(!p.IsValid() || !q.IsValid())return false;
    out[0]=p.x;out[1]=p.y;out[2]=p.z;
    out[3]=q.x;out[4]=q.y;out[5]=q.z;out[6]=q.w;
    return true;
}
bool QtScriptRigGroup(void *film,const char *name,FieldData &out){
    out={};
    if(!film || !name || !*name)return false;
    CDisableUndoScopeGuard undo;
    auto group=ScriptRigs::groups.add(CreateElement<CDmeControlGroup>(name,static_cast<CDmeFilmClip*>(film)->GetFileId()));
    if(!group)return false;
    ScriptRigs::temporary.insert(group->GetHandle());
    out=ScriptRigs::element(group);
    return true;
}
