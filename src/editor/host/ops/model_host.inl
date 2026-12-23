#include "movieobjects/dmetransform.h"

// Resolve the same GAME mount used by the renderer. A packed model
// must not accidentally select a lower priority loose copy.
bool QtWorkshopPath(const char *path,char *out,int capacity){
    if(!g_pFullFileSystem || !path || !*path || !out || capacity<2 || *path=='/' ||
       strchr(path,':') || strchr(path,'\\') || strstr(path,"../") || strlen(path)>150)return false;
    PathTypeQuery_t kind=0;
    auto full=g_pFullFileSystem->RelativePathToFullPath(path,"GAME",out,capacity,FILTER_NONE,&kind);
    return full && !IS_PACKFILE(kind) && *out;
}
bool QtLooseModelPath(const char *path,char *out,int capacity){
    if(!g_pFullFileSystem || !path || strnicmp(path,"models/",7) || strstr(path,"..") ||
       strchr(path,':') || strchr(path,'\\') || strlen(path)<11 || stricmp(path+strlen(path)-4,".mdl"))return false;
    PathTypeQuery_t kind=0;
    auto full=g_pFullFileSystem->RelativePathToFullPath(path,"GAME",out,capacity,FILTER_NONE,&kind);
    return full && !IS_PACKFILE(kind) && *out;
}
// A missing companion may resolve to another game's VPK. Match the
// renderer's checksum and version checks before offering a preview.
static ModelRead QtModelCompanion(const std::string &name,const char *checksum,bool vertex){
    auto f=g_pFullFileSystem->Open(name.c_str(),"rb","GAME");
    if(!f)return vertex?ModelRead::MissingVvd:ModelRead::MissingVtx;
    int header[5];
    bool ok=g_pFullFileSystem->Size(f)>=(vertex?64u:36u) &&
        g_pFullFileSystem->Read(header,sizeof header,f)==sizeof header;
    g_pFullFileSystem->Close(f);
    if(vertex)return ok && !memcmp(header,"IDSV",4) && header[1]==4 && !memcmp(header+2,checksum,4)
        ?ModelRead::Ok:ModelRead::InvalidVvd;
    return ok && header[0]==7 && !memcmp(header+4,checksum,4)?ModelRead::Ok:ModelRead::InvalidVtx;
}
static ModelRead QtReadModel(const char *path,void *data,void (*receive)(void *,const char *,int)){
    std::string base(path);base.resize(base.size()-4);
    auto f=g_pFullFileSystem->Open(path,"rb","GAME");
    if(!f)return ModelRead::MissingModel;
    unsigned size=g_pFullFileSystem->Size(f);
    std::vector<char> buffer;
    if(size>=408 && size<=128u*1024*1024)buffer.resize(size);
    const bool ok=!buffer.empty() && g_pFullFileSystem->Read(buffer.data(),size,f)==int(size);
    g_pFullFileSystem->Close(f);
    if(!ok || memcmp(buffer.data(),"IDST",4))return ModelRead::InvalidModel;
    // The MDL bytes are delivered once the header is valid. Callers that draw
    // the model still require Ok; the model browser also reads animation-only
    // $includemodel MDLs, which ship without VVD/VTX companions.
    receive(data,buffer.data(),int(size));
    auto result=QtModelCompanion(base+".vvd",buffer.data()+8,true);
    if(result==ModelRead::Ok)result=QtModelCompanion(base+".dx90.vtx",buffer.data()+8,false);
    return result;
}
int QtFlexSide(const FlexPose *all,int count,int index){
    auto name=all[index].name;
    int side=!strncmp(name,"left_",5)?1:!strncmp(name,"right_",6)?2:0;
    if(!side)return 0;
    auto base=name+(side==1?5:6);
    if(!*base)return 0;
    auto other=std::string(side==1?"right_":"left_")+base;
    bool found=false;
    for(int j=0;j<count;++j){
        if(!stricmp(all[j].name,base))return 0;
        if(!strcmp(all[j].name,other.c_str()) && all[j].neutral==all[index].neutral)found=true;
    }
    return found?side:0;
}
// Only models inserted through this bridge are removed by it. Never rely on
// a detached DM element surviving the data model's next cleanup pass.
static int QtApplyModel(void *shot,int handle,const char *name,const char *path,const ModelPose *pose,const BonePose *bones,int count,const FlexPose *flex,int numFlex,LiveModel &live){
    CDisableUndoScopeGuard scope;
    auto film=static_cast<CDmeFilmClip*>(shot);
    auto scene=film->GetScene(false);
    if(!scene)return -1;
    auto &sets=film->GetAnimationSets();
    CDmeGameModel *model=nullptr;
    if(handle!=-1){
        model=GetElement<CDmeGameModel>(DmElementHandle_t(handle));
        if(!model || scene->FindChild(model)<0)return -1;
    }
    if(!pose){
        if(!model)return -1;
        for(int i=sets.Count()-1;i>=0;--i)
            if(sets[i] && sets[i]->GetValueElement<CDmeGameModel>("gameModel")==model)sets.Remove(i);
        DropChannels(film,live.channels.group);scene->RemoveChild(model);
        return -1;
    }
    if(model){
        model->SetSkin(pose->skin);model->SetBody(pose->body);
        return handle;
    }
    {
        auto file=film->GetFileId();
        model=CreateElement<CDmeGameModel>(name,file);
        auto set=CreateElement<CDmeAnimationSet>(name,file);
        if(!model || !set || !model->GetTransform())return -1;
        model->SetValue("modelName",path);
        model->SetVisible(true);
        NewChannels animation(film,set,live.channels);
        Quaternion q;AngleQuaternion(QAngle(pose->pitch,pose->yaw,pose->roll),q);
        model->GetTransform()->SetPosition(Vector(pose->x,pose->y,pose->z));
        model->GetTransform()->SetOrientation(q);
        if(live.scale!=1.f)model->GetTransform()->SetValue("scale",live.scale);
        if(!animation.transform(model,model->GetTransform(),"rootTransform",live.parts[0]))return -1;
        std::vector<CDmeDag*> dags;
        for(int i=0;i<count;++i){
            auto &b=bones[i];
            char label[192];sprintf_s(label,"bone %d (%s)",i,b.name);
            CDmeDag *parent=b.parent<0?model:dags[b.parent];
            auto dag=CreateElement<CDmeDag>(label,file);
            if(!dag || !dag->GetTransform() || parent->AddChild(dag)<0)return -1;
            dags.push_back(dag);
            dag->GetTransform()->SetName(label);
            model->AddBone(dag->GetTransform());
            model->SetBone(i,Vector(b.x,b.y,b.z),Quaternion(b.qx,b.qy,b.qz,b.qw));
            if(!animation.transform(dag,dag->GetTransform(),label,live.parts[i+1]))return -1;
        }
        CDmrElementArray<CDmeGlobalFlexControllerOperator> operators(model,"globalFlexControllers");
        std::map<std::string,CDmElement*> stereo;
        for(int i=0;i<numFlex;++i){
            auto op=CreateElement<CDmeGlobalFlexControllerOperator>(flex[i].name,file);
            if(!op)return -1;
            op->SetWeight(flex[i].neutral);op->SetGameModel(model);
            operators.AddToTail(op);
            int side=QtFlexSide(flex,numFlex,i);
            if(side){
                auto name=flex[i].name+(side==1?5:6);
                auto &control=stereo[name];
                if(!control)control=set->CreateNewControl(name,false);
                if(!animation.connect(control,side==1?"leftValue":"rightValue",op,"flexWeight",
                       side==1?"leftvaluechannel":"rightvaluechannel",flex[i].neutral,live.flex[i]))return -1;
                control->SetValue("defaultValue",flex[i].neutral);live.flex[i].write=WriteLog;
            }else if(!animation.scalar(op,"flexWeight",flex[i].name,flex[i].neutral,live.flex[i]))return -1;
        }
        if(live.eyes && !BuildEyes(model,animation,*live.eyes))return -1;
        set->SetValue("gameModel",model);
        if(scene->AddChild(model)<0)return -1;
        if(!animation.attach()){scene->RemoveChild(model);return -1;}
        sets.AddToTail(set);
    }
    model->SetSkin(pose->skin);model->SetBody(pose->body);
    return int(model->GetHandle());
}
