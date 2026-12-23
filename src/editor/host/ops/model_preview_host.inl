// Draw the same bind pose and body choices as a newly inserted animation
// set. This is a tool view, independent of the shot and client leaf system.
#include "istudiorender.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/itexture.h"
#include "vcollide_parse.h"
static IStudioRender *pickerStudio=nullptr;
static IMaterialSystem *pickerMaterials=nullptr;
static IPhysicsCollision *pickerCollision=nullptr;
static void InitPickerRenderer(CreateInterfaceFn factory){
    pickerStudio=static_cast<IStudioRender*>(factory(STUDIO_RENDER_INTERFACE_VERSION,nullptr));
    pickerMaterials=static_cast<IMaterialSystem*>(factory(MATERIAL_SYSTEM_INTERFACE_VERSION,nullptr));
    // Optional: only the Collision Model option needs it.
    pickerCollision=static_cast<IPhysicsCollision*>(factory("VPhysicsCollision007",nullptr));
}
// CPotteryWheelPanel's m_Wireframe: "Wireframe" with $model and $vertexcolor.
static IMaterial *pickerLines=nullptr;
static IMaterial *PickerLineMaterial(){
    if(!pickerLines && pickerMaterials){
        auto kv=new KeyValues("Wireframe");
        kv->SetString("$model","1");kv->SetString("$vertexcolor","1");
        pickerLines=pickerMaterials->CreateMaterial("ifm_qt_pickerwireframe",kv);
    }
    return pickerLines && !pickerLines->IsErrorMaterial()?pickerLines:nullptr;
}
// CPotteryWheelPanel::DrawGrid: 10 x 10 white cells over +/-100 units at z=0.
static void DrawPickerGround(IMatRenderContext *ctx,IMaterial *lines){
    ctx->Bind(lines);
    IMesh *mesh=ctx->GetDynamicMesh();
    if(!mesh)return;
    const int cells=10;const float bounds=100.f,step=2*bounds/cells;
    CMeshBuilder builder;builder.Begin(mesh,MATERIAL_LINES,2*cells+2);
    auto point=[&](float x,float y){builder.Position3f(x,y,0);builder.Color4ub(255,255,255,255);builder.AdvanceVertex();};
    for(int i=0;i<=cells;++i){
        float xy=-bounds+step*i;
        point(xy,-bounds);point(xy,bounds);point(-bounds,xy);point(bounds,xy);
    }
    builder.End();mesh->Draw();
}
// CMDLPanel::DrawCollisionModel: each .phy solid as red wireframe triangles,
// placed by the bone named in its key block (identity if none).
static void DrawPickerCollision(IMatRenderContext *ctx,IMaterial *lines,MDLHandle_t handle,
                                const studiohdr_t *hdr,const matrix3x4a_t *bones,int count){
    if(!pickerCollision)return;
    vcollide_t *collide=cache->GetVCollide(handle);
    if(!collide || collide->solidCount<=0 || !collide->solids)return;
    IVPhysicsKeyParser *parser=pickerCollision->VPhysicsKeyParserCreate(collide);
    if(!parser)return;
    ctx->Bind(lines);
    int limit=ctx->GetMaxVerticesToRender(lines);
    limit=MIN(limit,30000)/3*3;
    while(!parser->Finished()){
        const char *block=parser->GetCurrentBlockName();
        if(!block || V_stricmp(block,"solid")){parser->SkipBlock();continue;}
        solid_t solid;memset(&solid,0,sizeof(solid));
        parser->ParseSolid(&solid,nullptr);
        if(solid.index<0 || solid.index>=int(collide->solidCount) || !collide->solids[solid.index])continue;
        solid.name[sizeof(solid.name)-1]=0;
        matrix3x4_t xform;SetIdentityMatrix(xform);
        for(int b=0;b<count && b<hdr->numbones;++b)
            if(!V_stricmp(hdr->pBone(b)->pszName(),solid.name)){MatrixCopy(bones[b],xform);break;}
        Vector *verts=nullptr;
        const int total=pickerCollision->CreateDebugMesh(collide->solids[solid.index],&verts);
        for(int start=0;verts && limit>=3 && start+3<=total;start+=limit){
            const int n=MIN(limit,total-start)/3*3;
            IMesh *mesh=ctx->GetDynamicMesh();
            if(!mesh || n<3)break;
            CMeshBuilder builder;builder.Begin(mesh,MATERIAL_TRIANGLES,n/3);
            for(int j=start;j<start+n;++j){
                Vector out;VectorTransform(verts[j],xform,out);
                builder.Position3fv(out.Base());builder.Color4ub(255,0,0,255);
                builder.TexCoord2f(0,0,0);builder.AdvanceVertex();
            }
            builder.End();mesh->Draw();
        }
        pickerCollision->DestroyDebugMesh(total,verts);
    }
    pickerCollision->VPhysicsKeyParserDestroy(parser);
}
bool QtGraphicsAdapter(char *name,int capacity,unsigned &versionHigh,unsigned &versionLow){
    if(!pickerMaterials)return false;
    int adapter=pickerMaterials->GetCurrentAdapter();
    if(adapter<0 || adapter>=pickerMaterials->GetDisplayAdapterCount())return false;
    MaterialAdapterInfo_t info={};
    pickerMaterials->GetDisplayAdapterInfo(adapter,info);
    V_strncpy(name,info.m_pDriverName,capacity);
    versionHigh=info.m_nDriverVersionHigh;
    versionLow=info.m_nDriverVersionLow;
    return *name!=0;
}
// Studio hull used by CMovieDoc::CreateEditorGameModel (0x292800) to
// place a new model in front of the camera.
bool QtModelHull(const char *path,float *mins,float *maxs){
    if(!cache || !path || !*path || !mins || !maxs)return false;
    MDLHandle_t handle=cache->FindMDL(path);
    if(handle==MDLHANDLE_INVALID)return false;
    bool ok=false;
    if(auto hdr=cache->LockStudioHdr(handle)){
        if(!cache->IsErrorModel(handle) && hdr->hull_min.IsValid() && hdr->hull_max.IsValid()){
            for(int i=0;i<3;++i){mins[i]=hdr->hull_min[i];maxs[i]=hdr->hull_max[i];}
            ok=true;
        }
        cache->UnlockStudioHdr(handle);
    }
    cache->Release(handle);
    return ok;
}
bool QtModelPreview(const char *path,const BonePose *pose,int count,const ModelPreview &settings,unsigned char *bgr){
    if(!pickerStudio || !pickerMaterials || !cache || !pose || !bgr || count<1 || count>MAXSTUDIOBONES)return false;
    int w=settings.width,h=settings.height,bw,bh;
    pickerMaterials->GetBackBufferDimensions(bw,bh);
    if(w<1 || h<1 || w>bw || h>bh)return false;
    MDLHandle_t handle=cache->FindMDL(path);
    if(handle==MDLHANDLE_INVALID)return false;
    struct ScopedModel {
        MDLHandle_t handle;
        studiohdr_t *hdr;
        ~ScopedModel(){if(hdr)cache->UnlockStudioHdr(handle);cache->Release(handle);}
    } model={handle,cache->LockStudioHdr(handle)};
    auto hdr=model.hdr;
    if(!hdr || hdr->numbones!=count || cache->IsErrorModel(handle))return false;
    auto hw=cache->GetHardwareData(handle);
    if(!hw || !hw->m_pLODs || hw->m_NumLODs<1)return false;
    std::vector<matrix3x4a_t> bones(count);
    for(int i=0;i<count;++i){
        const auto &b=pose[i];
        if(b.parent>=i || b.parent< -1)return false;
        matrix3x4_t local;
        QuaternionMatrix(Quaternion(b.qx,b.qy,b.qz,b.qw),Vector(b.x,b.y,b.z),local);
        if(b.parent<0)MatrixCopy(local,bones[i]);else ConcatTransforms(bones[b.parent],local,bones[i]);
    }
    Vector size=hdr->hull_max-hdr->hull_min;
    Vector center=(hdr->hull_min+hdr->hull_max)*.5f;
    float radius=.5f*MAX(MAX(size.x,size.y),size.z);
    if(!IsFinite(radius) || !center.IsValid() || radius>100000.f)return false;
    if(radius<.1f){radius=24.f;center.Init(0,0,12);}
    auto place=[&](float pitch,float yaw,float scale,float panX,float panY,Vector &forward,Vector &right,Vector &up){
        AngleVectors(QAngle(pitch,180.f+yaw,0),&forward,&right,&up);
        return Vector(center-forward*(radius*3.75f*scale)+(right*panX+up*panY)*radius);
    };
    Vector forward,right,up;
    float aspect=float(w)/h;
    float distance=radius*3.75f*settings.distance;
    Vector camera=place(settings.pitch,settings.yaw,settings.distance,settings.panX,settings.panY,forward,right,up);
    // CMDLPanel::OnPaint3D sets a world-space view target only while Look
    // At Camera is on, so the eyes otherwise keep the last camera position.
    Vector eyeTarget=camera;
    if(!settings.lookAtCamera){
        Vector f,r,u;
        Vector held=place(settings.eyePitch,settings.eyeYaw,settings.eyeDistance,settings.eyePanX,settings.eyePanY,f,r,u);
        if(held.IsValid())eyeTarget=held;
    }
    VMatrix view;
    view.Identity();
    for(int i=0;i<3;++i){
        Vector axis=i==0?right:(i==1?up:-forward);
        for(int j=0;j<3;++j)view[i][j]=axis[j];
        view[i][3]=-DotProduct(camera,axis);
    }
    CMatRenderContextPtr ctx(pickerMaterials);
    if(!ctx)return false;
    auto fog=ctx->GetFogMode();auto flashlight=ctx->GetFlashlightMode();
    auto cube=ctx->GetLocalCubemap();
    auto previewCube=pickerMaterials->FindTexture("editor/cubemap",TEXTURE_GROUP_CUBE_MAP,false);
    ctx->PushRenderTargetAndViewport(nullptr,0,0,w,h);
    ctx->SetFlashlightMode(false);ctx->FogMode(MATERIAL_FOG_NONE);
    if(previewCube && !previewCube->IsError())ctx->BindLocalCubemap(previewCube);
    ctx->MatrixMode(MATERIAL_MODEL);ctx->PushMatrix();ctx->LoadIdentity();
    ctx->MatrixMode(MATERIAL_VIEW);ctx->PushMatrix();ctx->LoadMatrix(view);
    ctx->MatrixMode(MATERIAL_PROJECTION);ctx->PushMatrix();ctx->LoadIdentity();
    ctx->PerspectiveX(38.,aspect,MAX(.01f,radius*.005f),distance+radius*8.f);
    ctx->ClearColor4ub(61,66,72,255);ctx->ClearBuffers(true,true,true);
    IMaterial *lines=settings.ground || settings.collision?PickerLineMaterial():nullptr;
    if(settings.ground && lines)DrawPickerGround(ctx,lines);
    DrawModelInfo_t draw={};
    draw.m_pStudioHdr=hdr;draw.m_pHardwareData=hw;draw.m_Decals=STUDIORENDER_DECAL_INVALID;
    draw.m_Skin=settings.skin;draw.m_Body=settings.body;draw.m_Lod=hw->m_RootLOD;
    auto &lights=draw.m_LightingState;
    for(int i=0;i<6;++i)lights.m_vecAmbientCube[i].Init(.29f,.31f,.35f);
    lights.m_vecAmbientCube[4].Init(.52f,.54f,.59f);
    lights.m_vecAmbientCube[5].Init(.16f,.15f,.14f);
    lights.m_nLocalLightCount=1;
    // Ctrl+drag (CPotteryWheelPanel LIGHT_MODE) turns the key light: yaw
    // about the view up axis, then pitch about the view right axis.
    const float ly=DEG2RAD(settings.lightYaw),lp=DEG2RAD(settings.lightPitch);
    const float f1=cosf(ly)-.6f*sinf(ly),r1=sinf(ly)+.6f*cosf(ly);
    const float f2=f1*cosf(lp)+.8f*sinf(lp),u2=f1*sinf(lp)-.8f*cosf(lp);
    Vector direction=forward*f2+right*r1+up*u2;
    if(!direction.IsValid() || VectorNormalize(direction)<1e-4f){direction=forward+right*.6f-up*.8f;VectorNormalize(direction);}
    lights.m_pLocalLightDesc[0].InitDirectional(direction,Vector(.95f,.9f,.82f));
    ctx->SetLightingState(lights);
    pickerStudio->SetViewState(camera,right,up,forward);
    pickerStudio->SetAmbientLightColors(lights.m_vecAmbientCube);
    pickerStudio->SetLocalLights(1,lights.m_pLocalLightDesc);
    pickerStudio->SetEyeViewTarget(hdr,settings.body,eyeTarget);
    float white[3]={1,1,1};
    pickerStudio->SetColorModulation(white);pickerStudio->SetAlphaModulation(1);
    // StudioRender forces bWireframe (and with it software skinning) for
    // this draw, as CMDLPanel::UpdateStudioRenderConfig does.
    pickerStudio->DrawModel(nullptr,draw,bones.data(),nullptr,nullptr,vec3_origin,
                            settings.wireframe?STUDIORENDER_DRAW_WIREFRAME:STUDIORENDER_DRAW_ENTIRE_MODEL);
    if(settings.collision && lines){
        ctx->MatrixMode(MATERIAL_MODEL);ctx->LoadIdentity();
        DrawPickerCollision(ctx,lines,handle,hdr,bones.data(),count);
    }
    Rect_t area={0,0,w,h};
    ctx->ReadPixelsAndStretch(&area,&area,bgr,IMAGE_FORMAT_BGR888,w*3);
    ctx->MatrixMode(MATERIAL_PROJECTION);ctx->PopMatrix();
    ctx->MatrixMode(MATERIAL_VIEW);ctx->PopMatrix();
    ctx->MatrixMode(MATERIAL_MODEL);ctx->PopMatrix();
    ctx->BindLocalCubemap(cube);ctx->FogMode(fog);ctx->SetFlashlightMode(flashlight);
    ctx->PopRenderTargetAndViewport();
    return true;
}
