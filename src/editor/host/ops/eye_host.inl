// The three controls follow AddViewTargetControl, AddLocalViewTargetControl
// and AddEyeConvergenceControl in animset/createanimationlogs.cpp.
#include "movieobjects/dmeexpressionoperator.h"
static bool CanInstallEyes(CDmeGameModel *model){
    return model && !model->HasAttribute("viewTargetDag") &&
        !model->HasAttribute("localViewTargetFactor") && !model->HasAttribute("eyes_convergence");
}
static void DetachEyes(CDmeGameModel *model){
    auto p=model->GetValueElement<CDmeDag>("viewTargetDag");
    if(p && model->FindChild(p)>=0)model->RemoveChild(p);
    for(auto name:{"viewTargetDag","localViewTargetFactor","eyes_convergence"})
        if(model->HasAttribute(name))model->RemoveAttribute(name);
}
static bool BuildEyes(CDmeGameModel *model,NewChannels &animation,LiveEyes &eyes){
    auto file=model->GetFileId();
    auto view=CreateElement<CDmeDag>("viewTarget",file);
    auto op=CreateElement<CDmeExpressionOperator>("eye_convergence_rescale",file);
    if(!view || !op || !view->GetTransform() || !animation.clip || !CanInstallEyes(model))return false;
    auto transform=view->GetTransform();
    transform->SetName("viewTarget");transform->SetPosition(Vector(32,0,64));
    transform->SetOrientation(Quaternion(0,0,0,1));
    view->SetVisible(true);
    op->SetValue("expr","lerp(value, lo, hi)");
    op->SetValue("lo",-45.f);op->SetValue("hi",45.f);op->SetValue("value",.5f);
    animation.set->AddOperator(op);
    model->SetValue("localViewTargetFactor",0.f);model->SetValue("eyes_convergence",0.f);
    if(!animation.transform(view,transform,"viewTarget",eyes.target) ||
       !animation.scalar(model,"localViewTargetFactor","localViewTargetFactor",0.f,eyes.local) ||
       !animation.scalar(op,"value","eyes_convergence",.5f,eyes.convergence)){
        DetachEyes(model);return false;
    }
    auto pass=animation.clip->CreatePassThruConnection("scaled_eye_convergence_channel",op,"result",model,"eyes_convergence");
    if(!pass || model->AddChild(view)<0){DetachEyes(model);return false;}
    pass->SetMode(CM_PASS);model->SetValue("viewTargetDag",view);
    return true;
}
// Layer controls for a recorded model into a separate channel clip, so
// undo can detach the new controls without modifying its recorded graph.
bool QtInstallEyes(void *ptr,int handle,bool attach,LiveChannels &channels,LiveEyes &eyes){
    CDisableUndoScopeGuard scope;
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    auto model=GetElement<CDmeGameModel>(DmElementHandle_t(handle));
    if(!shot || !model || model->GetFileId()!=shot->GetFileId())return false;
    if(!attach){
        DropChannels(shot,channels.group);DetachEyes(model);return true;
    }
    if(!CanInstallEyes(model))return false;
    auto set=CreateElement<CDmeAnimationSet>(model->GetName(),shot->GetFileId());
    if(!set)return false;
    NewChannels animation(shot,set,channels);
    if(!BuildEyes(model,animation,eyes))return false;
    if(!animation.attach()){DetachEyes(model);return false;}
    return true;
}
