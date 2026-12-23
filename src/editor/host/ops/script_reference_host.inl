// Included by models.cpp, where the native editor owns the MDL cache.
// Pass mode changes the evaluated controls and DAGs for the duration of
// this submission. Leave the authored logs and the channel modes alone.
#include "movieobjects/dmeclip.h"
#include "movieobjects/dmeanimationset.h"
#include "movieobjects/dmetransformcontrol.h"
#include <map>
#include <set>

namespace ScriptReference {
struct Pose { Vector p;Quaternion q; };
static std::map<DmElementHandle_t,Pose> controls,transforms;

struct Studio {
    MDLHandle_t handle=MDLHANDLE_INVALID;
    const studiohdr_t *hdr=nullptr;
    bool open(CDmeGameModel *model){
        if(hdr)return true;
        const char *path=model->GetModelName();
        if(!cache || !path || !*path || *path=='*')return false;
        handle=cache->FindMDL(path);
        if(handle==MDLHANDLE_INVALID)return false;
        hdr=cache->LockStudioHdr(handle);
        return hdr && !cache->IsErrorModel(handle);
    }
    ~Studio(){
        if(hdr)cache->UnlockStudioHdr(handle);
        if(handle!=MDLHANDLE_INVALID)cache->Release(handle);
    }
};
struct Target { CDmeTransform *transform;CDmeTransformControl *control;Pose pose; };
}

void QtRestoreScriptReferencePose(){
    CDisableUndoScopeGuard undo;
    for(auto &entry:ScriptReference::controls)
        if(auto c=GetElement<CDmeTransformControl>(entry.first)){
            c->SetPosition(entry.second.p);c->SetOrientation(entry.second.q);
        }
    for(auto &entry:ScriptReference::transforms)
        if(auto t=GetElement<CDmeTransform>(entry.first)){
            t->SetPosition(entry.second.p);t->SetOrientation(entry.second.q);
        }
    ScriptReference::controls.clear();
    ScriptReference::transforms.clear();
}

bool QtScriptReferencePose(void *shotPtr,void **dags,int count){
    auto shot=static_cast<CDmeFilmClip*>(shotPtr);
    if(!shot || count<0 || (count && !dags))return false;
    std::set<CDmeTransform*> selected;
    for(int i=0;i<count;++i){
        auto dag=static_cast<CDmeDag*>(dags[i]);
        if(!dag || !dag->GetTransform() || dag->GetFileId()!=shot->GetFileId())return false;
        selected.insert(dag->GetTransform());
    }
    // Match CDmAnimUtils::SetReferencePose. A game model's root is the
    // identity. Its bones take their local defaults from the MDL, even
    // when the session stores a different default on a transform control.
    std::vector<ScriptReference::Target> targets;
    auto &sets=shot->GetAnimationSets();
    for(int i=0;i<sets.Count();++i){
        auto set=sets[i];if(!set)continue;
        auto model=set->GetValueElement<CDmeGameModel>("gameModel");
        if(!model)continue;
        std::map<CDmeTransform*,CDmeTransformControl*> drivers;
        auto &list=set->GetControls();
        for(int j=0;j<list.Count();++j){
            auto c=CastElement<CDmeTransformControl>(list[j]);
            if(!c)continue;
            auto t=c->GetTransform();
            if(t && selected.count(t))drivers[t]=c;
        }
        if(drivers.empty())continue;
        ScriptReference::Studio studio;
        for(auto &driver:drivers){
            auto t=driver.first;
            ScriptReference::Pose pose={vec3_origin,quat_identity};
            if(t!=model->GetTransform()){
                int index=model->FindBone(t);
                if(index<0)continue;
                if(!studio.open(model) || index>=studio.hdr->numbones)return false;
                auto bone=studio.hdr->pBone(index);
                pose={bone->pos,bone->quat};
                if(!pose.p.IsValid() || !pose.q.IsValid() || QuaternionDotProduct(pose.q,pose.q)<.0001f)return false;
            }
            targets.push_back({t,driver.second,pose});
        }
    }
    // Validate every model before applying any changes. emplace retains
    // the true initial value if a script poses the same bone repeatedly.
    CDisableUndoScopeGuard undo;
    for(auto &target:targets){
        auto c=target.control;auto t=target.transform;
        ScriptReference::controls.emplace(c->GetHandle(),ScriptReference::Pose{c->GetPosition(),c->GetOrientation()});
        ScriptReference::transforms.emplace(t->GetHandle(),ScriptReference::Pose{t->GetPosition(),t->GetOrientation()});
        c->SetPosition(target.pose.p);c->SetOrientation(target.pose.q);
        if(c->GetPositionChannel())t->SetPosition(target.pose.p);
        if(c->GetOrientationChannel())t->SetOrientation(target.pose.q);
    }
    return true;
}
