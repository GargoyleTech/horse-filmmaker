// Changes to shot->camera are applied before the next movie evaluation.
// Store handles for cameras so a deleted element cannot be dereferenced.
static bool SelectShotCamera(void *ptr,int handle){
    auto camera=handle==-1?nullptr:GetElement<CDmeCamera>(DmElementHandle_t(handle));
    if(!camera && handle!=-1)return false;
    CDisableUndoScopeGuard scope;
    static_cast<CDmeFilmClip*>(ptr)->SetCamera(camera);
    return true;
}
static bool ShotLocalCamera(void *ptr,CameraPose &p){
    auto scene=static_cast<CDmeFilmClip*>(ptr)->GetScene(false);
    if(!scene)return true; // A new scene root has an identity transform.
    matrix3x4_t parent,inv,world,result;
    scene->GetAbsTransform(parent);MatrixInvert(parent,inv);
    AngleMatrix(QAngle(p.pitch,p.yaw,p.roll),Vector(p.x,p.y,p.z),world);
    ConcatTransforms(inv,world,result);
    Vector pos;QAngle a;MatrixAngles(result,a,pos);
    p={pos.x,pos.y,pos.z,a.x,a.y,a.z,p.fov,p.focus};return true;
}
static bool SampleShotOptics(void *ptr,CameraOptics &o){
    auto cam=static_cast<CDmeFilmClip*>(ptr)->GetCamera();
    if(!cam)return false;
    for(int i=0;i<9;++i)o.extra[i]=cam->GetValue<float>(lensFields[i+2],o.extra[i]);
    o.nearZ=cam->GetValue<float>("znear",o.nearZ);
    o.farZ=cam->GetValue<float>("zfar",o.farZ);
    o.shutterTicks=cam->GetValue<DmeTime_t>("shutterSpeed",DmeTime_t(o.shutterTicks)).GetTenthsOfMS();
    return true;
}
static int InsertShotCamera(void *ptr,const char *name,const CameraPose &p,LiveCamera &live){
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    auto scene=shot->GetScene(false);
    CDisableUndoScopeGuard scope;
    auto cam=CreateElement<CDmeCamera>(name,shot->GetFileId());
    auto set=CreateElement<CDmeAnimationSet>(name,shot->GetFileId());
    if(!cam || !set || !cam->GetTransform())return -1;
    Quaternion q;AngleQuaternion(QAngle(p.pitch,p.yaw,p.roll),q);
    cam->GetTransform()->SetOrientation(q);cam->GetTransform()->SetPosition(Vector(p.x,p.y,p.z));
    cam->SetFOVx(p.fov);cam->SetFocalDistance(p.focus);
    cam->SetValue("znear",live.optics.nearZ);cam->SetValue("zfar",live.optics.farZ);
    cam->SetValue("shutterSpeed",DmeTime_t(live.optics.shutterTicks));
    for(int i=2;i<11;++i)cam->SetValue(lensFields[i],live.optics.extra[i-2]);
    NewChannels animation(shot,set,live.channels);
    if(!animation.transform(cam,cam->GetTransform(),"transform",live.transform) ||
       !animation.scalar(cam,"fieldOfView","fieldOfView",p.fov,live.lens[0]) ||
       !animation.scalar(cam,"focalDistance","focalDistance",p.focus,live.lens[1]) ||
       !animation.scalar(cam,"toneMapScale","toneMapScale",live.optics.extra[0],live.lens[2]) ||
       !animation.scalar(cam,"bloomScale","bloomScale",live.optics.extra[1],live.lens[3]) ||
       !animation.scalar(cam,"aperture","aperture",live.optics.extra[2],live.lens[4]) ||
       !animation.scalar(cam,"bloomWidth","bloomWidth",live.optics.extra[3],live.lens[5]) ||
       !animation.scalar(cam,"SSAOBias","SSAOBias",live.optics.extra[4],live.lens[6]) ||
       !animation.scalar(cam,"SSAOStrength","SSAOStrength",live.optics.extra[5],live.lens[7]) ||
       !animation.scalar(cam,"SSAORadius","SSAORadius",live.optics.extra[6],live.lens[8]) ||
       !animation.scalar(cam,"eyeSeparation","eyeSeparation",live.optics.extra[7],live.lens[9]) ||
       !animation.scalar(cam,"zeroParallaxDistance","zeroParallaxDistance",live.optics.extra[8],live.lens[10]))return -1;
    if(!scene){
        scene=shot->GetScene(true);
        if(!scene)return -1;
        live.createdRoot=int(scene->GetHandle());
    }
    if(scene->AddChild(cam)<0){
        if(live.createdRoot!=-1)shot->SetScene(nullptr);
        return -1;
    }
    if(!animation.attach()){
        scene->RemoveChild(cam);
        if(live.createdRoot!=-1 && !scene->GetChildCount())shot->SetScene(nullptr);
        return -1;
    }
    set->SetValue("camera",cam);shot->GetAnimationSets().AddToTail(set);
    return int(cam->GetHandle());
}
// Only detach an empty root created by this editor, never the original scene.
static bool SyncShotRoot(void *ptr,int &createdRoot,bool ensure){
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    auto scene=shot->GetScene(false);
    if(!scene || int(scene->GetHandle())!=createdRoot)createdRoot=-1;
    CDisableUndoScopeGuard scope;
    if(ensure && !scene){
        scene=shot->GetScene(true);
        if(!scene)return false;
        createdRoot=int(scene->GetHandle());
    }else if(!ensure && createdRoot!=-1 && !scene->GetChildCount()){
        shot->SetScene(nullptr);createdRoot=-1;
    }
    return true;
}
static void RemoveShotCamera(void *ptr,int handle,int group){
    auto shot=static_cast<CDmeFilmClip*>(ptr);
    auto scene=shot->GetScene(false);
    auto cam=GetElement<CDmeCamera>(DmElementHandle_t(handle));
    if(!scene || !cam || cam==shot->GetCamera() || scene->FindChild(cam)<0)return;
    CDisableUndoScopeGuard scope;
    auto &sets=shot->GetAnimationSets();
    for(int i=sets.Count()-1;i>=0;--i)
        if(sets[i] && sets[i]->GetValueElement<CDmeCamera>("camera")==cam)sets.Remove(i);
    DropChannels(shot,group);scene->RemoveChild(cam);
}
