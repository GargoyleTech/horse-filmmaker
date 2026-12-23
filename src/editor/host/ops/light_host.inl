#include "movieobjects/dmepackoperators.h"
static bool MakeLightChannels(CDmeProjectedLight *light,NewChannels &animation,const LightState &state,LiveLight &live){
    auto clip=animation.clip;
    auto set=animation.set;
    if(!live.full)return animation.scalar(light,"intensity","intensity",state.intensity,live.values[0]) &&
        animation.scalar(light,"horizontalFOV","horizontalFOV",state.fov,live.values[1]) &&
        animation.scalar(light,"verticalFOV","verticalFOV",state.vertical,live.values[2]);
    auto file=light->GetFileId();
    auto pack=CreateElement<CDmePackColorOperator>("color_pack",file);
    if(!clip || !pack)return false;
    set->AddOperator(pack);
    auto pass=clip->CreatePassThruConnection("color_channel",pack,"color",light,"color");
    if(!pass)return false;
    pass->SetMode(CM_PASS);
    // Controls follow retail g_lightControlParams order (ambientIntensity second).
    for(int order=0;order<LightParamCount;++order){
        const int i=lightParamAt(order);
        float initial;
        auto p=lightParam(state,i,initial,live.tableAge);
        CDmElement *target=light;
        const char *attr=p.name;
        if(p.component){
            target=pack;attr=p.component;
        }else if(p.scaled()){
            auto name=std::string(p.name)+"_rescale";
            auto op=CreateElement<CDmeExpressionOperator>(name.c_str(),file);
            if(!op)return false;
            set->AddOperator(op);
            op->SetValue("expr","lerp(value, lo, hi)");
            op->SetValue("lo",p.low);op->SetValue("hi",p.high);op->SetValue("value",p.normalized(initial));
            auto output=clip->CreatePassThruConnection(name.c_str(),op,"result",light,p.name);
            if(!output)return false;
            output->SetMode(CM_PASS);target=op;attr="value";
        }
        auto control=set->CreateNewControl(p.name,false);
        if(!animation.connect(control,"value",target,attr,"channel",p.normalized(initial),live.values[i]))return false;
        control->SetValue("defaultValue",p.normalized(p.neutral));
        live.values[i].write=WriteLog;
    }
    return true;
}
bool QtLightPose(int handle,CameraPose &pose,float *vertical){
    auto light=GetElement<CDmeProjectedLight>(DmElementHandle_t(handle));
    if(!light || !light->GetTransform())return false;
    matrix3x4_t world;light->GetAbsTransform(world);
    Vector p;QAngle a;MatrixAngles(world,a,p);
    float fov=light->GetFOVx();
    if(!p.IsValid() || !a.IsValid() || !(fov>0 && fov<180))return false;
    if(vertical)*vertical=light->GetFOVy();
    pose={p.x,p.y,p.z,a.x,a.y,a.z,fov,128.f};
    return true;
}
static void ReadLightProperties(CDmeFilmClip *shot,CDmeProjectedLight *light){
    LightState state={};
    SampleTransform(light->GetTransform(),state.pose);
    auto c=light->GetValue<Color>("color");state.red=c.r();state.green=c.g();state.blue=c.b();
    state.intensity=light->GetValue<float>("intensity");
    state.fov=light->GetFOVx();state.vertical=light->GetFOVy();
    state.distance=light->GetValue<float>("maxDistance");state.nearZ=light->GetValue<float>("minDistance");
    state.shadows=light->GetValue<bool>("castsShadows");state.visible=light->IsVisible();
    QtLight(&shot->GetId(),&light->GetId(),int(light->GetHandle()),light->GetName(),state);
}
// CreateAnimationSetAndLight (0x223710) adds each new light to the scene's
// FindOrAddChild("Lights"). Mirror writeLights so the live DAG matches the
// saved file: the first "Lights" child is reused only while it is a visible,
// undriven identity group; with no such child one is created; otherwise the
// light stays a direct scene child. Light poses are scene relative.
static std::vector<DmElementHandle_t> liveLightGroups;
static CDmeDag *LiveLightsParent(CDmeDag *scene){
    for(int i=0;i<scene->GetChildCount();++i){
        auto child=scene->GetChild(i);
        if(!child || strcmp(child->GetTypeString(),"DmeDag") || strcmp(child->GetName(),"Lights"))continue;
        auto t=child->GetTransform();
        if(!t || !child->IsVisible() || child->GetOverrideParent(true))return scene;
        const auto &pos=t->GetPosition();const auto &q=t->GetOrientation();
        if(fabs(pos.x)>1e-5f || fabs(pos.y)>1e-5f || fabs(pos.z)>1e-5f)return scene;
        if(fabs(q.x)>1e-6f || fabs(q.y)>1e-6f || fabs(q.z)>1e-6f || fabs(q.w-1)>1e-6f)return scene;
        if(t->HasAttribute("scale",AT_FLOAT) && fabs(t->GetValue<float>("scale")-1)>1e-6f)return scene;
        if(FindReferringElement<CDmeChannel>(t,"toElement",false) || FindReferringElement<CDmeChannel>(child,"toElement",false))return scene;
        return child;
    }
    auto group=CreateElement<CDmeDag>("Lights",scene->GetFileId());
    if(!group || !group->GetTransform() || scene->AddChild(group)<0)return scene;
    liveLightGroups.push_back(group->GetHandle());
    return group;
}
// Detach a live light from whichever DAG holds it and drop a "Lights"
// group this editor created once it is empty again.
static void DetachLiveLight(CDmeDag *scene,CDmeDag *light){
    auto parent=light->GetParent();
    if(!parent)parent=scene;
    parent->RemoveChild(light);
    if(parent==scene || parent->GetChildCount())return;
    for(size_t i=0;i<liveLightGroups.size();++i)if(liveLightGroups[i]==parent->GetHandle()){
        liveLightGroups.erase(liveLightGroups.begin()+i);
        scene->RemoveChild(parent);
        return;
    }
}
static int ApplyLightProperties(void *ptr,int handle,const char *name,bool created,const LightState *p,LiveLight &live,int driven){
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    auto scene=shot->GetScene(false);if(!scene)return -1;
    CDisableUndoScopeGuard scope;
    CDmeProjectedLight *light=handle==-1?nullptr:GetElement<CDmeProjectedLight>(DmElementHandle_t(handle));
    if(!p){
        if(created && light){
            DropChannels(shot,live.channels.group);
            auto &sets=shot->GetAnimationSets();
            for(int i=sets.Count()-1;i>=0;--i)
                if(sets[i] && sets[i]->GetValueElement<CDmeProjectedLight>("light")==light)sets.Remove(i);
            DetachLiveLight(scene,light);
        }
        return -1;
    }
    bool fresh=handle==-1;
    if(!light){
        if(!created || !fresh)return -1;
        light=CreateElement<CDmeProjectedLight>(name,shot->GetFileId());
        if(!light || !light->GetTransform())return -1;
        auto parent=LiveLightsParent(scene);
        if(parent->AddChild(light)<0){
            if(parent!=scene && !parent->GetChildCount() && !liveLightGroups.empty() && liveLightGroups.back()==parent->GetHandle()){
                liveLightGroups.pop_back();scene->RemoveChild(parent);
            }
            return -1;
        }
        light->SetValue("ambientIntensity",0.f);
    }
    if(fresh){
        const auto &a=p->pose;
        Quaternion q;AngleQuaternion(QAngle(a.pitch,a.yaw,a.roll),q);
        light->GetTransform()->SetPosition(Vector(a.x,a.y,a.z));
        light->GetTransform()->SetOrientation(q);
    }
    if(created){
        light->SetValue("texture",live.texture);
        light->SetValue("uberlight",live.uber);
        light->SetValue("volumetric",live.volumetric);
        light->SetValue("drawShadowFrustum",live.frustum);
    }
    if(!(driven&DriveVisibility))light->SetVisible(p->visible);
    if(!(driven&DriveIntensity))light->SetValue("intensity",p->intensity);
    if(!(driven&DriveColor))light->SetValue("color",Color(p->red,p->green,p->blue,light->GetValue<Color>("color").a()));
    if(!(driven&DriveShadow))light->SetValue("castsShadows",p->shadows);
    if(!(driven&DriveFar))light->SetValue("maxDistance",p->distance);
    if(!(driven&DriveNear))light->SetValue("minDistance",p->nearZ);
    if(!(driven&DriveHorizontal))light->SetValue("horizontalFOV",p->fov);
    if(!(driven&DriveVertical))light->SetValue("verticalFOV",p->vertical);
    if(fresh){
        auto set=CreateElement<CDmeAnimationSet>(name,shot->GetFileId());
        if(!set){DetachLiveLight(scene,light);return -1;}
        set->SetValue("light",light);
        NewChannels animation(shot,set,live.channels);
        if(!animation.transform(light,light->GetTransform(),"transform",live.transform) ||
            !MakeLightChannels(light,animation,*p,live) ||
            !animation.attach()){DetachLiveLight(scene,light);return -1;}
        shot->GetAnimationSets().AddToTail(set);
    }
    return int(light->GetHandle());
}
