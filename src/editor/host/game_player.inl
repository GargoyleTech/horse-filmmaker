#include "toolframework/itoolentity.h"

// Resolve both sides on each request. A map change invalidates entity pointers.
// SnapPlayerToPosition takes an eye origin and subtracts the view offset itself.
static bool PositionGamePlayer(CreateInterfaceFn client,CreateInterfaceFn server,
                               const CameraPose &cam,bool setFov,bool reset){
    if(!client || !server)return false;
    auto ct=static_cast<IClientTools*>(client(VCLIENTTOOLS_INTERFACE_VERSION,nullptr));
    auto st=static_cast<IServerTools*>(server(VSERVERTOOLS_INTERFACE_VERSION,nullptr));
    if(!ct || !st)return false;
    auto player=static_cast<IClientEntity*>(ct->GetLocalPlayer());
    if(!player || !st->GetIServerEntity(player))return false;

    Vector origin;
    QAngle angles;
    int fov=90;
    if(reset){
        if(!st->GetPlayerPosition(origin,angles,player))return false;
        angles.z=0;
    }else{
        origin.Init(cam.x,cam.y,cam.z);
        angles.Init(cam.pitch,cam.yaw,cam.roll);
        if(setFov){
            if(!(cam.fov>0 && cam.fov<180))return false;
            // The player uses integer degrees. Zero requests the default FOV.
            fov=cam.fov<1 ? 1 : int(cam.fov);
        }
    }
    for(int i=0;i<3;++i)
        if(!std::isfinite(origin[i]) || !std::isfinite(angles[i]))return false;
    if(!st->SnapPlayerToPosition(origin,angles,player))return false;
    return (!reset && !setFov) || st->SetPlayerFOV(fov,player);
}
