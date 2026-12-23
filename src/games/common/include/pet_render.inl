// Independent particle system viewport. Register once during the engine's
// normal target allocation, including resolution changes. A separate depth
// attachment keeps both the film color and its depth surface intact.
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/itexture.h"
#include "tier2/renderutils.h"

static ITexture *petTarget=nullptr;
void SfmPetTarget(IMaterialSystem *system){
    if(petTarget)petTarget->DecrementReferenceCount();
    petTarget=nullptr;
    if(!system)return;
    petTarget=system->CreateNamedRenderTargetTextureEx2("_rt_SfmParticlePreview",
        1024,1024,RT_SIZE_NO_CHANGE,IMAGE_FORMAT_BGRA8888,MATERIAL_RT_DEPTH_SEPARATE,
        TEXTUREFLAGS_CLAMPS|TEXTUREFLAGS_CLAMPT,0);
    if(petTarget)petTarget->IncrementReferenceCount();
}

static int PetCount(CParticleCollection *fx){
    int result=fx->m_nActiveParticles;
    for(auto *child=fx->m_Children.m_pHead;child;child=child->m_pNext)
        result+=PetCount(child);
    return result;
}
static void PetDraw(CParticleCollection *fx,IMatRenderContext *ctx,int flags,const void *operatorId){
    const Color cyan(0,255,255,255);
    if(flags&1){
        for(int i=-10;i<=10;++i){
            float pos=i*16.f;
            Color tint=i?Color(58,62,68,255):Color(100,104,110,255);
            RenderLine(Vector(-160,pos,0),Vector(160,pos,0),tint,true);
            RenderLine(Vector(pos,-160,0),Vector(pos,160,0),tint,true);
        }
    }
    if(flags&2){
        Vector low,high;
        fx->GetBounds(&low,&high);
        if(low.IsValid() && high.IsValid() && low.x<=high.x && low.y<=high.y && low.z<=high.z)
            RenderWireframeBox(vec3_origin,vec3_angle,low,high,cyan,true);
    }
    if(flags&4){
        int cp=fx->m_pDef->GetCullControlPoint();
        float radius=fx->m_pDef->GetCullRadius();
        if(cp>=0 && cp<fx->m_nNumControlPointsAllocated && radius>0 && IsFinite(radius))
            RenderWireframeSphere(fx->ControlPoint(cp).m_Position,radius,32,16,cyan,true);
    }
    // The operator ID belongs to the isolated preview graph, not the PCF.
    // As in CParticleSystemPanel::OnPaint3D, let the selected operator
    // draw its own shape at the end of the normal collection render.
    DmObjectId_t helper;
    if(operatorId){
        V_memcpy(&helper,operatorId,sizeof(helper));
        if(IsUniqueIdValid(helper))fx->VisualizeOperator(&helper);
    }
    fx->Render(0,ctx,Vector4D(1,1,1,1));
    fx->VisualizeOperator();
    RenderAxes(vec3_origin,5,true);
    if(flags&8){
        for(int i=0;i<fx->m_nNumControlPointsAllocated;++i)if(fx->ReadsControlPoint(i))
            RenderAxes(fx->ControlPoint(i).m_Position,3,true);
    }
}

// The Qt camera uses radians and a 60 degree horizontal field of view.
// Low flag bits match PET's grid, bounds, cull bounds and control point
// toggles. The high bits encode a stop time in milliseconds plus one.
extern "C" __declspec(dllexport) int SFMPetRenderHelper(const void *id,const void *bytes,int size,
    int seed,float seconds,const float *xyz,int cpCount,float yaw,float pitch,float distance,
    int width,int height,unsigned char *rgba,int bgRGB,int flags,const float *center,const void *operatorId){
    if(!rgba || width<1 || height<1 || width>1024 || height>1024 ||
       !IsFinite(yaw) || !IsFinite(pitch) || !IsFinite(distance) || distance<=0)return -1;
    if(!g_pMaterialSystem || !petTarget || petTarget->IsError() || !petTarget->IsRenderTarget() ||
       width>petTarget->GetActualWidth() || height>petTarget->GetActualHeight())return -6;
    float c=cosf(yaw),s=sinf(yaw),a=cosf(pitch),b=sinf(pitch);
    Vector right(c,-s,0),up(s*b,c*b,a),forward(s*a,c*a,-b);
    Vector camera=-distance*forward;
    if(center)camera+=Vector(center[0],center[1],center[2]);
    if(!camera.IsValid())return -1;
    VMatrix view;view.Identity();
    for(int i=0;i<3;++i){
        Vector axis=i==0?right:(i==1?up:-forward);
        for(int j=0;j<3;++j)view[i][j]=axis[j];
        view[i][3]=-DotProduct(camera,axis);
    }

    PetEffect effect;
    int status=effect.create(id,bytes,size,seed);
    if(status)return status;
    status=effect.simulate(seconds,xyz,cpCount,flags);
    if(status)return status;

    CMatRenderContextPtr ctx(g_pMaterialSystem);
    if(!ctx || ctx->GetCallQueue())return -7; // readback requires the synchronous context
    auto fog=ctx->GetFogMode();
    bool flashlight=ctx->GetFlashlightMode();
    auto cube=ctx->GetLocalCubemap();
    auto env=g_pMaterialSystem->FindTexture("editor/cubemap",TEXTURE_GROUP_CUBE_MAP,false);
    ctx->PushRenderTargetAndViewport(petTarget,0,0,width,height);
    ctx->SetFlashlightMode(false);
    ctx->FogMode(MATERIAL_FOG_NONE);
    if(env && !env->IsError())ctx->BindLocalCubemap(env);
    ctx->MatrixMode(MATERIAL_MODEL);ctx->PushMatrix();ctx->LoadIdentity();
    ctx->MatrixMode(MATERIAL_VIEW);ctx->PushMatrix();ctx->LoadMatrix(view);
    ctx->MatrixMode(MATERIAL_PROJECTION);ctx->PushMatrix();ctx->LoadIdentity();
    ctx->PerspectiveX(60.,float(width)/height,MAX(.01f,distance*.0005f),distance+32768.f);
    ctx->ClearColor4ub((bgRGB>>16)&255,(bgRGB>>8)&255,bgRGB&255,255);
    ctx->ClearBuffers(true,true,true);
    ctx->MatrixMode(MATERIAL_MODEL);
    PetDraw(effect.fx,ctx,flags,operatorId);
    Rect_t rect={0,0,width,height};
    ctx->ReadPixelsAndStretch(&rect,&rect,rgba,IMAGE_FORMAT_RGBA8888,width*4);
    ctx->MatrixMode(MATERIAL_PROJECTION);ctx->PopMatrix();
    ctx->MatrixMode(MATERIAL_VIEW);ctx->PopMatrix();
    ctx->MatrixMode(MATERIAL_MODEL);ctx->PopMatrix();
    ctx->BindLocalCubemap(cube);
    ctx->FogMode(fog);
    ctx->SetFlashlightMode(flashlight);
    ctx->PopRenderTargetAndViewport();
    // Alpha in the target may contain fog or shader-specific auxiliary data.
    for(int i=3;i<width*height*4;i+=4)rgba[i]=255;
    return PetCount(effect.fx);
}

extern "C" __declspec(dllexport) int SFMPetRender(const void *id,const void *bytes,int size,
    int seed,float seconds,const float *xyz,int cpCount,float yaw,float pitch,float distance,
    int width,int height,unsigned char *rgba,int bgRGB,int flags,const float *center){
    return SFMPetRenderHelper(id,bytes,size,seed,seconds,xyz,cpCount,yaw,pitch,distance,
                              width,height,rgba,bgRGB,flags,center,nullptr);
}
