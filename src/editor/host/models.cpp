#include "models.h"
#include "render_profile.inl"
#ifdef SFM_QT_EDITOR
#include "editor.h"
#include "materialsystem/imesh.h"
#include "view_shared.h"
#include "icvar.h"
#include "tier1/convar.h"
#endif
#include "lights.h"
#include "tier1/KeyValues.h" // portals.inl, inside the anonymous namespace
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/itexture.h"
#include "movieobjects/dmematerial.h"
#include "datamodel/dmattributevar.h"
#include "movie_host.h"
#include "movie_diagnostics.h"
#include "movieobjects/dmeclip.h"
#include "basehandle.h"
#include "iclientunknown.h"
#include "iclientrenderable.h"
#include "engine/ivmodelinfo.h"
#include "engine/ivmodelrender.h"
#include "engine/ishadowmgr.h"
#include "toolframework/itoolentity.h"
#include "toolframework/isfmweaponpaint.h"
#include "model_types.h"
#include "ivrenderview.h"
#include "datacache/imdlcache.h"
#include "movieobjects/dmegamemodel.h"
#include "movieobjects/dmetransform.h"
#ifdef SFM_QT_EDITOR
#include "gizmo_host.inl"
#endif
#include <atomic>
#include <memory>
#include <vector>
#include <unordered_map>
#include "tier0/icommandline.h"
#include <string>
#include <cstdio>
#include <cmath>
#include "bone_setup.h"
#include "bone_accessor.h"
#include "bone_constraints.h"
#include "jigglebones.h"

namespace {
template<class... Args> void TraceModel(const char *format,Args... args) {
    static int count=0;
    if(++count>12)return;
    if(auto f=fopen("sfm-movie.log","a")){fprintf(f,format,args...);fputc(10,f);fclose(f);}
}
IVModelInfoClient *info;
// Recorded brush entities refer to *N in the recording's BSP. Released
// maps can have a different set of submodels. Loading a missing *N as a
// loose model reaches a fatal error in CModelLoader::FindModel.
static const model_t *MovieModelForName(const char *path){
    if(!info || !path || !*path)return nullptr;
    if(*path!='*')return info->FindOrLoadModel(path);
    int index=info->GetModelIndex(path);
    auto model=index>0?info->GetModel(index):nullptr;
    return model && info->GetModelType(model)==mod_brush?model:nullptr;
}
IVModelRender *renderer;
IMDLCache *cache;
IClientTools *owner;
IShadowMgr *shadows;
IVRenderView *viewRender;
IMaterialSystem *modelMaterials;
// Device resets can recreate IMaterialVar instances between shutter samples.
// Leave the callback cheap and rebuild borrowed bindings on the next sample.
std::atomic<unsigned> movieMaterialGeneration{1};
void MovieMaterialRelease(int){++movieMaterialGeneration;}
void SetMovieMaterialSystem(IMaterialSystem *system){
    if(modelMaterials==system)return;
    if(modelMaterials)modelMaterials->RemoveReleaseFunc(MovieMaterialRelease);
    modelMaterials=system;
    if(modelMaterials)modelMaterials->AddReleaseFunc(MovieMaterialRelease);
    ++movieMaterialGeneration;
}
ISfmWeaponPaint *weaponPaintClient=nullptr;
bool preparingDraws=false;
bool movieNormalPass=false;
uint64_t prepGroupSerial=0;
std::vector<std::string> missingMaterials;
#include "puppet_materials.inl"
#include "scaled_dag.inl"

void ScaleBasis(matrix3x4_t &m, CDmeTransform *t) {
    if (!t) return;
    float s=t->GetValue<float>("scale",1.f);
    for (int r=0;r<3;++r)
        for (int c=0;c<3;++c) m[r][c]*=s;
}

// Snapshot all DMX state before registering with the leaf system. Render-thread
// callbacks must never walk a live document or advance channel evaluation.
#include "puppet_procedures.inl"
struct MovieModel final : CDefaultClientRenderable {
    DmElementHandle_t key;
    std::string path;
    const model_t *mdl;
    CBaseHandle handle;
    ModelInstanceHandle_t instance=MODEL_INSTANCE_INVALID;
    MDLHandle_t lock=MDLHANDLE_INVALID;
    studiohdr_t *hdr=nullptr;
    CStudioHdr *studio=nullptr;
    PuppetProcedures procedures;
    PuppetMaterials overrides;
    bool hasProcedures=false;
    matrix3x4_t world;
    Vector origin, mins, maxs, target, lighting;
#ifdef SFM_QT_EDITOR
    Vector authoredViewTarget{0, 0, 0};
#endif
    QAngle angles;
    int skin=0,body=0;
    bool brush=false;
    Vector lastWorldLo{0,0,0},lastWorldHi{0,0,0};
    bool haveTarget=false,haveLighting=false,seen=false,hasLastBounds=false;
    // A recorded portal (a DmeGamePortal child): the client's portal renderer draws it
    // (portals.inl). Its model (portal1/2.mdl) carries only a depth-writing dummy material the
    // live portal never draws; drawn here it wrote the portal's rectangle into depth on the
    // portal plane and hid the portal the closer the camera came. The puppet stays registered:
    // the portal materials' proxies find the portal through it.
    bool portal=false;
    std::vector<matrix3x4a_t> bones;
    std::vector<float> flex;
    std::vector<std::string> controllerNames;
    std::vector<int> controllerSlots;
    std::vector<int> recordedBone;
    CDmeTransform *Bone(CDmeGameModel *g,int i)const {
        int j=recordedBone.empty()?i:recordedBone[i];
        return j>=0 && unsigned(j)<g->NumBones()?g->GetBone(j):nullptr;
    }
    RenderableTranslucencyType_t type=RENDERABLE_IS_OPAQUE;

    MovieModel(CDmeGameModel *g, const model_t *m)
        : key(g->GetHandle()), path(g->GetModelName()), mdl(m) {
        brush=info->GetModelType(mdl)==mod_brush;
        if(brush)return;
        lock=info->GetCacheHandle(mdl);
        if (lock!=MDLHANDLE_INVALID) hdr=cache->LockStudioHdr(lock);
        if (!hdr) { lock=MDLHANDLE_INVALID; return; }
        overrides.prepare(mdl,hdr->numtextures);
        // Early game recordings can reference a newer HWM model while
        // keeping their original bone order. Never feed a legacy eye into
        // an arm slot. Missing helpers use the mounted model's bind pose.
        if(g->NumBones() && g->NumBones()!=hdr->numbones){
            std::vector<int> map(hdr->numbones,-1);
            int matched=0;
            for(unsigned j=0;j<g->NumBones();++j){
                auto *t=g->GetBone(j);
                if(!t)continue;
                const char *name=t->GetName();
                const char *start=strrchr(name,'(');
                if(start)name=start+1;
                size_t n=strcspn(name,")");
                for(int i=0;i<hdr->numbones;++i){
                    const char *modelName=hdr->pBone(i)->pszName();
                    if(strlen(modelName)==n && !_strnicmp(name,modelName,n)){
                        map[i]=int(j);++matched;break;
                    }
                }
            }
            if(matched && map[0]>=0){
                recordedBone.swap(map);
                TraceModel("Legacy skeleton %s recorded=%d mounted=%d matched=%d",path.c_str(),g->NumBones(),hdr->numbones,matched);
            }
        }
        for(int i=0;i<hdr->numbones;++i)if(hdr->pBone(i)->flags&BONE_ALWAYS_PROCEDURAL){hasProcedures=true;break;}
        if (hdr->numflexcontrollers>0 || hasProcedures) studio=new CStudioHdr(hdr,cache);
    }
    ~MovieModel() {
        if (RenderHandle()!=INVALID_CLIENT_RENDER_HANDLE) owner->RemoveClientRenderable(this);
        if (instance!=MODEL_INSTANCE_INVALID) renderer->DestroyInstance(instance);
        delete studio;
        if (lock!=MDLHANDLE_INVALID) cache->UnlockStudioHdr(lock);
    }

    void SetRefEHandle(const CBaseHandle &h) override { handle=h; }
    const CBaseHandle &GetRefEHandle() const override { return handle; }
    const Vector &GetRenderOrigin() override { return origin; }
    const QAngle &GetRenderAngles() override { return angles; }
    const matrix3x4_t &RenderableToWorldTransform() override { return world; }
    bool ShouldDraw() override { return true; }
    const model_t *GetModel() const override { return mdl; }
    int GetSkin() override { return skin; }
    int GetBody() override { return body; }
    void GetRenderBounds(Vector &a,Vector &b) override { a=mins;b=maxs; }
    void GetRenderBoundsWorldspace(Vector &a,Vector &b) override { TransformAABB(world,mins,maxs,a,b); }
    bool ShouldReceiveProjectedTextures(int flags) override { return (flags & SHADOW_FLAGS_FLASHLIGHT)!=0; }
    void CreateModelInstance() override {
        if (instance==MODEL_INSTANCE_INVALID) instance=renderer->CreateInstance(this);
    }
    ModelInstanceHandle_t GetModelInstance() override { return instance; }
    bool SetupBones(matrix3x4a_t *out,int count,int,float) override {
        TraceModel("SetupBones %s %d",path.c_str(),count);
        if (!out) return true;
        if (count<int(bones.size())) return false;
        memcpy(out,bones.data(),bones.size()*sizeof(*out));
        return true;
    }
    void SetupWeights(const matrix3x4_t*,int count,float *out,float *delayed) override {
        if (!out || count<=0) return;
        TraceModel("SetupWeights %s descriptors=%d sampled=%d",path.c_str(),count,int(flex.size()));
        std::fill_n(out,count,0.f);
        std::copy_n(flex.begin(),(std::min)(count,int(flex.size())),out);
        if (delayed && delayed!=out) std::copy_n(out,count,delayed);
        if (studio && haveTarget) renderer->SetViewTarget(studio,body,target);
    }
    int DrawModel(int flags,const RenderableInstance_t &) override {
        TraceModel("DrawModel %s %x",path.c_str(),flags);
        if(brush) {
            viewRender->DrawBrushModel(nullptr,const_cast<model_t*>(mdl),origin,angles,(flags&STUDIO_TRANSPARENCY)!=0);
            return 1;
        }
        if(portal)return 0;
#ifdef SFM_QT_EDITOR
        // rig/cdmepuppet/drawmodel.cpp:180: sfm_drawpuppetmodels 0 skips only
        // the mesh. The bbox, wireframe and bone overlays still draw.
        if(!MovieDebugVar("sfm_drawpuppetmodels",true))return 0;
#endif
        ModelRenderInfo_t draw;
        draw.flags=flags; draw.pRenderable=this; draw.instance=instance;
        draw.entity_index=-1; draw.pModel=mdl; draw.origin=origin; draw.angles=angles;
        draw.skin=skin; draw.body=body; draw.hitboxset=0;
        if (haveLighting) draw.pLightingOrigin=&lighting;
        PuppetMaterials::DrawScope changed(overrides,movieNormalPass);
        int result=renderer->DrawModelEx(draw);
        if(shadows && flags==1) TraceMovieLightReceiver(shadows,this,path.c_str());
        return result;
    }

    QAngle gaze{0,0,0};
    bool Attachment(const char *name,matrix3x4_t &out) {
        for(int i=0;i<hdr->numlocalattachments;++i) {
            auto a=hdr->pLocalAttachment(i);
            if(!_stricmp(a->pszName(),name) && unsigned(a->localbone)<bones.size()) {
                ConcatTransforms(bones[a->localbone],a->local,out);
                return true;
            }
        }
        return false;
    }
    // CDmePuppet::SetupViewTarget computes a world-space point from the
    // animated attachment and controller angles, even without a target DAG.
    void SampleEyes(CDmeGameModel *g,bool publish) {
        matrix3x4_t eye;
#ifdef SFM_QT_EDITOR
        authoredViewTarget.Init();
#endif
        if(!studio || !Attachment("eyes",eye))return;
        Vector local(32,0,0);
#ifdef SFM_QT_EDITOR
        // The document's Show View Targets displays the authored DAG point.
        // SetupViewTarget leaves that point at the world origin without eyes
        // or a target DAG. Convergence and flex only affect the rendered gaze.
        if(haveTarget)authoredViewTarget=target;
        Vector center,straight;
        MatrixGetColumn(eye,3,center);VectorTransform(local,eye,straight);
        if(publish)QtEyePoint(int(g->GetHandle()),center.Base(),straight.Base());
#endif
        if(haveTarget) {
            Vector v;VectorITransform(target,eye,v);
            float a=v.Length(),t=g->GetValue<float>("localViewTargetFactor",0.f);
            float denom=32*(1-t)+a*t;
            if(denom>0)local=v+(local-v)*(a*t/denom);
            local.x=(std::max)(6.f,local.x);
        }
        float distance=VectorNormalize(local);
        float degrees=g->GetValue<float>("eyes_convergence",0.f);
        if(degrees!=0) {
            matrix3x4_t l,r;
            float separation=2.5f;
            if(Attachment("lefteye",l) && Attachment("righteye",r)) {
                Vector left,right; MatrixGetColumn(l,3,left);MatrixGetColumn(r,3,right);
                separation=left.DistTo(right);
            }
            float angle=clamp(atan2f(separation,distance)+DEG2RAD(degrees),.001f,1.5706963f);
            distance=separation/tanf(angle);
        }
        auto limit=[&](){
            float m=hdr->MaxEyeDeflection();
            if(local.x>=m)return;
            local.x=0;
            if(VectorNormalize(local)>0) {local*=sqrtf(1-m*m);local.x=m;}
            else local.x=1;
        };
        limit();
        Vector deflection;AngleVectors(gaze,&deflection);deflection.x=0;
        local+=deflection*(g->HasAttribute("localViewTargetFactor")?2.f:local.x*local.x);
        VectorNormalize(local);limit();
        VectorTransform(local*distance,eye,target);
        haveTarget=true;
    }
    void SampleFace(CDmeGameModel *g) {
        gaze.Init();
        flex.clear();
        if (!studio || hdr->numflexdesc<=0 || hdr->numflexdesc>MAXSTUDIOFLEXDESC) return;
        const auto &raw=g->GetFlexWeights();
        const int named=g->NumGlobalFlexControllers();
        const int drivers=hdr->BoneFlexDriverCount();
        // An absent flex array means neutral descriptors in CDmePuppet.
        // Rescaling zero-filled input would instead drive bipolar controls
        // (including the eyelids) all the way to their negative limits.
        if (!raw.Count() && !named && !drivers) return;

        float values[MAXSTUDIOFLEXDESC]={};
        // Cache indices, never sampled weights or operator pointers. An undo
        // or rig edit can replace/reorder the controllers without a new MDL.
        bool rebuild=int(controllerNames.size())!=named;
        for(int k=0;!rebuild && k<named;++k){
            auto op=g->GetGlobalFlexController(k);
            rebuild=controllerNames[k]!=(op?op->GetName():"");
        }
        if(rebuild){
            controllerNames.resize(named);
            controllerSlots.assign(hdr->numflexcontrollers,-1);
            for(int k=0;k<named;++k){
                auto op=g->GetGlobalFlexController(k);
                controllerNames[k]=op?op->GetName():"";
                if(!op)continue;
                for(int i=0;i<hdr->numflexcontrollers;++i)
                    if(controllerSlots[i]<0 && !_stricmp(op->GetName(),hdr->pFlexcontroller(LocalFlexController_t(i))->pszName()))
                        controllerSlots[i]=k;
            }
        }
        const bool trace=RenderHandle()==INVALID_CLIENT_RENDER_HANDLE;
#ifdef SFM_QT_EDITOR
        // CDmePuppet::SetupWeights (dmepuppet.cpp:1027): sfm_norescale 1
        // feeds the raw 0..1 controller values to the flex rules.
        const bool rescale=!MovieDebugVar("sfm_norescale");
#else
        const bool rescale=true;
#endif
        int matched=0;
        for (int i=0;i<hdr->numflexcontrollers;++i) {
            auto ctl=hdr->pFlexcontroller(LocalFlexController_t(i));
            if (ctl->localToGlobal<0) ctl->localToGlobal=owner->FindGlobalFlexcontroller(ctl->pszName());
            const int j=ctl->localToGlobal;
            if (j<0 || j>=MAXSTUDIOFLEXDESC) {
                TraceModel("Invalid flex index %s %s=%d",path.c_str(),ctl->pszName(),j);
                return;
            }
            // Raw recordings use client-global indices. Named operators
            // survive changes in the order the client loads character MDLs.
            float value=j<raw.Count()?raw[j]:0.f;
            bool found=j<raw.Count();
            if(named && controllerSlots[i]>=0){
                if(auto op=g->GetGlobalFlexController(controllerSlots[i])){
                    value=op->m_flexWeight;
                    ++matched;
                    found=true;
                }
            }
#ifdef SFM_QT_EDITOR
            if(found)value=QtWeight(int(g->GetHandle()),ctl->pszName(),value);
#endif
            if (found) values[j]=rescale?value*(ctl->max-ctl->min)+ctl->min:value;
            if(!_stricmp(ctl->pszName(),"eyes_updown"))gaze.x=values[j];
            if(!_stricmp(ctl->pszName(),"eyes_rightleft"))gaze.y=values[j];
            if (trace && !named && value!=0.f)
                TraceModel("Raw flex %s global=%d local=%d %s=%g scaled=%g",
                           path.c_str(),j,i,ctl->pszName(),value,values[j]);
        }

        // Match CDmePuppet::EvaluateBones. Driver input is a local DMX bone
        // coordinate, before composition with the parent and world matrices.
        for (int i=0;i<drivers;++i) {
            auto driver=hdr->BoneFlexDriver(i);
            int bone=driver->m_nBoneIndex;
            if (bone<0 || bone>=hdr->numbones) continue;
            auto transform=Bone(g,bone);
            if (!transform) continue;
            const Vector &pos=transform->GetPosition();
            for (int k=0;k<driver->m_nControlCount;++k) {
                auto d=driver->pBoneFlexDriverControl(k);
                int axis=d->m_nBoneComponent,index=d->m_nFlexControllerIndex;
                if (unsigned(axis)>=3 || index<0 || index>=hdr->numflexcontrollers) continue;
                auto ctl=hdr->pFlexcontroller(LocalFlexController_t(index));
                float weight=RemapValClamped(pos[axis],d->m_flMin,d->m_flMax,0.f,1.f);
                if (ctl->max!=ctl->min)
                    weight=RemapValClamped(weight,ctl->min,ctl->max,0.f,1.f);
                values[ctl->localToGlobal]=weight*(ctl->max-ctl->min)+ctl->min;
            }
        }
        flex.resize(hdr->numflexdesc);
        studio->RunFlexRules(values,flex.data());
        if (trace) {
            int activeCount=0;
            for (int i=0;i<hdr->numflexdesc;++i) {
                if (fabsf(flex[i])<0.0001f) continue;
                if (activeCount++<6)
                    TraceModel("Flex output %s %s=%g",path.c_str(),hdr->pFlexdesc(i)->pszFACS(),flex[i]);
            }
            TraceModel("Face %s raw=%d named=%d matched=%d drivers=%d active=%d/%d",
                       path.c_str(),raw.Count(),named,matched,drivers,activeCount,hdr->numflexdesc);
        }
    }

    // The worker only reads copied values. DMX, studio cache locks, client
    // registration, procedural history and editor callbacks stay on the owner.
    static void poseBounds(const std::vector<matrix3x4a_t> &matrices,const matrix3x4_t &bind,
                           matrix3x4_t &posed,Vector &lo,Vector &hi){
        ConcatTransforms(matrices[0],bind,posed);
        for(const auto &bone:matrices){
            Vector p(bone[0][3],bone[1][3],bone[2][3]),local;
            VectorITransform(p,posed,local);
            for(int axis=0;axis<3;++axis){
                lo[axis]=(std::min)(lo[axis],local[axis]-4.f);
                hi[axis]=(std::max)(hi[axis],local[axis]+4.f);
            }
        }
    }
    struct Pose {
        struct Joint {
            Quaternion rotation;
            Vector position;
            float scale;
            int parent;
        };
        matrix3x4_t root,bind,posed;
        Vector lo,hi;
        std::vector<Joint> joints;
        std::vector<matrix3x4a_t> result;
        void compose(){
            for(size_t i=0;i<joints.size();++i){
                const auto &j=joints[i];
                if(j.parent==-2)continue; // override already resolved on the owner
                matrix3x4_t local;
                QuaternionMatrix(j.rotation,j.position,local);
                if(j.scale!=1.f)for(int r=0;r<3;++r)for(int c=0;c<3;++c)local[r][c]*=j.scale;
                ConcatTransforms(j.parent<0?root:static_cast<const matrix3x4_t&>(result[j.parent]),local,result[i]);
            }
            poseBounds(result,bind,posed,lo,hi);
        }
    };
    Pose staging;
    int preparedIndex=-1;
    bool snapshot(CDmeGameModel *g,Pose &pose){
        if(!hdr || hdr->numbones<16 || hdr->numbones>MAXSTUDIOBONES ||
           (hasProcedures && g->ShouldEvaluateProceduralBones()))return false;
        ScaledDag::sample(g).matrix(pose.root);
        pose.joints.resize(hdr->numbones);
        pose.result.resize(hdr->numbones);
        info->GetModelRenderBounds(mdl,pose.lo,pose.hi);
        MatrixCopy(hdr->pBone(0)->poseToBone,pose.bind);
        for(int i=0;i<hdr->numbones;++i){
            auto b=hdr->pBone(i);
            if(b->parent>=i || b->parent<-1)return false;
            auto t=Bone(g,i);
            auto dag=t?t->GetDag():nullptr;
            auto &j=pose.joints[i];
            j.parent=b->parent;
            if(dag && dag->GetOverrideParent()){
                j.parent=-2;
                ScaledDag::sample(dag).matrix(pose.result[i]);
            }else if(t){
                j.rotation=t->GetOrientation();
                j.position=t->GetPosition();
                j.scale=t->GetValue<float>("scale",1.f);
            }else{
                j.rotation=b->quat;j.position=b->pos;j.scale=1.f;
            }
        }
        return true;
    }
    bool BuildPose(CDmeGameModel *g,int tick,double fps,bool publish,Pose *prepared=nullptr){
        if (!hdr || hdr->numbones<=0 || hdr->numbones>MAXSTUDIOBONES) return false;
        skin=g->GetSkin(); body=g->GetBody();
        if(prepared){
            bones.swap(prepared->result);
            mins=prepared->lo;maxs=prepared->hi;
            if(!procedures.springs.empty())procedures.reset();
            // Sample() uses the posed root below. A shutter sample does not
            // publish editor handles or need a second walk of the live DAG.
            if(!publish)return true;
        }
        ScaledDag::Frame base;
        auto root=ScaledDag::sample(g,&base);
        MatrixAngles(root.rigid,angles,origin);
        root.matrix(world);
#ifdef SFM_QT_EDITOR
        if(publish){
            matrix3x4_t parent; base.matrix(parent);
            PublishHandle(g->GetTransform(),nullptr,world,parent,g->GetName(),0,false);
        }
#endif
        if(!prepared){
            info->GetModelRenderBounds(mdl,mins,maxs);
            bones.resize(hdr->numbones);
        }
        bool evaluate=hasProcedures && g->ShouldEvaluateProceduralBones();
        if(!evaluate && !procedures.springs.empty())procedures.reset();
        bool twisted[MAXSTUDIOBONES]={};
        for (int i=0;i<hdr->numbones;++i) {
            auto b=hdr->pBone(i);
            if (b->parent>=i) return false;
            auto t=Bone(g,i);
            auto dag=t && (!prepared || prepared->joints[i].parent==-2)?t->GetDag():nullptr;
            if (dag && dag->GetOverrideParent()) {
                ScaledDag::Frame space;
                ScaledDag::sample(dag,&space).matrix(bones[i]);
#ifdef SFM_QT_EDITOR
                if(publish){
                    matrix3x4_t parent;space.matrix(parent);
                    PublishHandle(t,nullptr,bones[i],parent,b->pszName(),1,false);
                }
#endif
                continue;
            }
            matrix3x4_t local;
            if(!prepared){
                if (t) { t->GetTransform(local); ScaleBasis(local,t); }
                else QuaternionMatrix(b->quat,b->pos,local);
            }
            const matrix3x4_t &parent=b->parent<0?world:static_cast<const matrix3x4_t&>(bones[b->parent]);
            if(!prepared && !twisted[i])ConcatTransforms(parent,local,bones[i]);
            if(evaluate && (b->flags&BONE_ALWAYS_PROCEDURAL) && !twisted[i]){
                procedures.solve(i,hdr,studio,bones.data(),parent,tick,fps);
                if(b->proctype==STUDIO_PROC_TWIST_MASTER && PuppetProcedures::valid(i,hdr)){
                    auto p=static_cast<mstudiotwistbone_t*>(b->pProcedure());
                    for(int j=0;j<p->m_nTargetCount;++j)twisted[p->pTarget(j)->m_nBone]=true;
                }
            }
#ifdef SFM_QT_EDITOR
            // Publish in mounted studio order, keyed by the original DMX transform.
            if(publish && t)PublishHandle(t,b->parent<0?g->GetTransform():Bone(g,b->parent),bones[i],parent,b->pszName(),1,false);
#endif
        }
        return true;
    }
    const char *Sample(CDmeGameModel *g,const SfmMovieFrame &frame,Pose *prepared,bool publish) {
        if(brush) {
#ifdef SFM_QT_EDITOR
            if(publish)PublishDag(g,0);
#endif
            g->GetAbsTransform(world);
            MatrixAngles(world,angles,origin);
            info->GetModelRenderBounds(mdl,mins,maxs);
            Vector curLo,curHi;
            TransformAABB(world,mins,maxs,curLo,curHi);
            if(RenderHandle()==INVALID_CLIENT_RENDER_HANDLE){
                owner->AddClientRenderable(this,false,info->ComputeTranslucencyType(mdl,0,0),RENDERABLE_MODEL_BRUSH);
                hasLastBounds=false;
            }else if(!hasLastBounds || curLo!=lastWorldLo || curHi!=lastWorldHi){
                owner->MarkClientRenderableDirty(this);
            }
            seen=RenderHandle()!=INVALID_CLIENT_RENDER_HANDLE;
            if(seen){lastWorldLo=curLo;lastWorldHi=curHi;hasLastBounds=true;}
            return seen?nullptr:"client rejected brush render registration";
        }
        if(!hdr)return "studio header unavailable";
        portal=false;
        for(int c=0,n=g->GetChildCount();c<n && !portal;++c)portal=CastElement<CDmeGamePortal>(g->GetChild(c))!=nullptr;
        // Sample the inner model stages sparsely. Timing each individual
        // prop would add millions of clock reads to a long shutter export.
        static unsigned modelIndex=0;
        const bool measure=RenderProfile::sampling && modelIndex++%31==0;
        {
            RenderProfile::Scope timer(RenderProfile::BoneSample,measure);
            if(!BuildPose(g,frame.globalTicks,frame.fps,publish,prepared))return "invalid studio bone count or hierarchy";
        }
        // DMX animation can move the entire skeleton while the game model
        // DAG remains at the map origin. Place the model bounds in the
        // animated root frame, removing the bind pose from the bone first.
        if(prepared)world=prepared->posed;
        else poseBounds(bones,hdr->pBone(0)->poseToBone,world,mins,maxs);
        MatrixAngles(world,angles,origin);
        Vector curLo,curHi;
#ifdef SFM_QT_EDITOR
        // dmepuppet.cpp:299-347: sfm_userootbonefororigin 0 keeps the posed
        // skeleton frame, not the root DAG, as render origin and bounds.
        const bool rootOrigin=MovieDebugVar("sfm_userootbonefororigin",true);
#else
        const bool rootOrigin=true;
#endif
        if(rootOrigin && g->GetChildCount() && g->GetChild(0)) {
            matrix3x4_t root;
            g->GetChild(0)->GetAbsTransform(root);
            TransformAABB(world,mins,maxs,curLo,curHi);
            origin=(curLo+curHi)*.5f;
            MatrixAngles(root,angles);
            AngleMatrix(angles,origin,world);
            ITransformAABB(world,curLo,curHi,mins,maxs);
        }else{
            TransformAABB(world,mins,maxs,curLo,curHi);
        }
        auto view=g->GetValueElement<CDmeDag>("viewTargetDag");
        if ((haveTarget=view!=nullptr)){
            view->GetAbsPosition(target);
#ifdef SFM_QT_EDITOR
            if(publish)PublishDag(view,5);
#endif
        }
        auto illum=g->GetValueElement<CDmeDag>("illumPositionDag");
        if (!illum && g->HasAttribute("illumPositionDag") && g->GetChildCount()) illum=g->GetChild(0);
        if ((haveLighting=illum!=nullptr)) illum->GetAbsPosition(lighting);
        if(RenderHandle()==INVALID_CLIENT_RENDER_HANDLE)
            TraceModel("Illum %s explicit %d %.2f %.2f %.2f attach %d",path.c_str(),int(haveLighting),haveLighting?lighting.x:0.f,haveLighting?lighting.y:0.f,haveLighting?lighting.z:0.f,hdr->IllumPositionAttachmentIndex());
        {
            RenderProfile::Scope timer(RenderProfile::FaceSample,measure);
            SampleFace(g);
            SampleEyes(g,publish);
        }
        {
            RenderProfile::Scope timer(RenderProfile::MaterialSample,measure);
            if(overrides.generation!=movieMaterialGeneration){
                overrides=PuppetMaterials{};
                overrides.prepare(mdl,hdr->numtextures);
            }
            overrides.sample(g,frame);
        }
        auto next=info->ComputeTranslucencyType(mdl,skin,body);
        if(overrides.alpha)next=RENDERABLE_IS_TWO_PASS;
        if (RenderHandle()==INVALID_CLIENT_RENDER_HANDLE) {
            TraceModel("Register %s pos %.2f %.2f %.2f root %.2f %.2f %.2f bounds %.1f %.1f bones %d",path.c_str(),origin.x,origin.y,origin.z,bones[0][0][3],bones[0][1][3],bones[0][2][3],mins.z,maxs.z,hdr->numbones);
            owner->AddClientRenderable(this,false,next,RENDERABLE_MODEL_STUDIOMDL);
            if (RenderHandle()==INVALID_CLIENT_RENDER_HANDLE) return "client rejected studio render registration";
        } else {
            const bool typeChanged=(type!=next);
            if (typeChanged) owner->SetTranslucencyType(this,next);
            if (typeChanged || !hasLastBounds || curLo!=lastWorldLo || curHi!=lastWorldHi)
                owner->MarkClientRenderableDirty(this);
        }
        lastWorldLo=curLo;lastWorldHi=curHi;hasLastBounds=true;
        type=next;
        seen=true;
        return nullptr;
    }
};
#include "sprites.inl"
std::vector<MovieModel*> active;
#include "portals.inl"
// Reuse a private Windows pool and its work handle across all samples.
struct PoseBatch {
    std::vector<MovieModel::Pose*> items;
    volatile LONG cursor=-1;
    PTP_POOL pool=nullptr;
    PTP_WORK work=nullptr;
    PTP_WORK prepWork=nullptr;
    FilmPrep::Range prepTask=nullptr;
    void *prepData=nullptr;
    int prepCount=0;
    static void CALLBACK prepWorker(PTP_CALLBACK_INSTANCE,void *data,PTP_WORK){
        auto batch=static_cast<PoseBatch*>(data);
        batch->prepTask(batch->prepData,batch->prepCount/2,batch->prepCount);
    }
    unsigned lanes=0;
    size_t boneCount=0;
    void start(){
        if(pool)return;
        SYSTEM_INFO system;GetSystemInfo(&system);
        if(system.dwNumberOfProcessors<2)return;
        lanes=(std::min)(4u,unsigned(system.dwNumberOfProcessors-1));
        pool=CreateThreadpool(nullptr);
        if(!pool)return;
        SetThreadpoolThreadMaximum(pool,lanes);
        TP_CALLBACK_ENVIRON env;
        InitializeThreadpoolEnvironment(&env);
        SetThreadpoolCallbackPool(&env,pool);
        work=CreateThreadpoolWork(worker,this,&env);
        prepWork=CreateThreadpoolWork(prepWorker,this,&env);
        DestroyThreadpoolEnvironment(&env);
    }
    void stop(){
        if(work)CloseThreadpoolWork(work);
        if(prepWork)CloseThreadpoolWork(prepWork);
        prepWork=nullptr;
        if(pool)CloseThreadpool(pool);
        work=nullptr;pool=nullptr;
        items.clear();
    }
    unsigned run(){
        unsigned done=0;
        for(;;){
            size_t i=InterlockedIncrement(&cursor);
            if(i>=items.size())return done;
            items[i]->compose();
            ++done;
        }
    }
    static void CALLBACK worker(PTP_CALLBACK_INSTANCE,void *data,PTP_WORK){
        static_cast<PoseBatch*>(data)->run();
    }
    unsigned helpers=0;
    void dispatch(){
        if(items.empty())return;
        RenderProfile::Scope timer(RenderProfile::PoseWork,RenderProfile::sampling);
        cursor=-1;
        // While workers compose later skeletons the owner handles the
        // first model, registration and flexes in the original scene order.
        if(!work)start();
        helpers=work?(std::min)(lanes,unsigned((std::min)(items.size(),(boneCount+191)/192))):0;
        for(unsigned i=0;i<helpers;++i)SubmitThreadpoolWork(work);
    }
    void finish(){
        if(items.empty())return;
        RenderProfile::Scope timer(RenderProfile::PoseWork,RenderProfile::sampling);
        unsigned local=run();
        if(helpers){
            RenderProfile::Scope wait(RenderProfile::PoseWait,RenderProfile::sampling);
            WaitForThreadpoolWorkCallbacks(work,FALSE);
        }
        if(RenderProfile::sampling){
            RenderProfile::add(RenderProfile::PoseJobs,items.size());
            RenderProfile::add(RenderProfile::PoseBones,boneCount);
            RenderProfile::add(RenderProfile::WorkerJobs,items.size()-local);
        }
        items.clear();boneCount=0;
    }
};
static PoseBatch poseBatch;
}

#ifdef SFM_QT_EDITOR
unsigned MovieMaterialGeneration(){return movieMaterialGeneration;}

// Baking runs an isolated puppet over the shot. The editor's live springs,
// render registration and viewport handles stay on the user's frame.
int QtProceduralBones(int handle,int *indices,int capacity,bool &enabled,PoseKey *rest){
    auto model=GetElement<CDmeGameModel>(DmElementHandle_t(handle));
    if(!model)return 0;
    enabled=model->ShouldEvaluateProceduralBones();
    for(auto m:active)if(int(m->key)==handle && m->hasProcedures && m->hdr){
        int n=0;
        for(int i=0;i<m->hdr->numbones;++i)if(m->hdr->pBone(i)->flags&BONE_ALWAYS_PROCEDURAL){
            int j=m->recordedBone.empty()?i:m->recordedBone[i];
            if(j<0 || unsigned(j)>=model->NumBones() || n>=capacity)return -1;
            if(rest){
                auto bone=m->hdr->pBone(i);
                const auto &p=bone->pos;const auto &q=bone->quat;
                rest[n*2]={0,{p.x,p.y,p.z,0}};
                rest[n*2+1]={0,{q.x,q.y,q.z,q.w}};
            }
            indices[n++]=j;
        }
        return n;
    }
    return 0;
}
void QtModelProcedures(int handle,bool enabled){
    CDisableUndoScopeGuard scope;
    if(auto model=GetElement<CDmeGameModel>(DmElementHandle_t(handle)))model->SetEvaluateProceduralBones(enabled);
}
bool QtSampleProcedures(int handle,void *shot,int first,int end,int restore,void *data,BipedSample send){
    auto g=GetElement<CDmeGameModel>(DmElementHandle_t(handle));
    if(!g || !g->ShouldEvaluateProceduralBones() || first<0 || first>=end || end-first>100000)return false;
    auto mdl=MovieModelForName(g->GetModelName());
    if(!mdl || info->GetModelType(mdl)!=mod_studio)return false;
    MovieModel puppet(g,mdl);
    auto hdr=puppet.hdr;
    if(!hdr || !puppet.hasProcedures)return false;
    std::vector<int> targets;
    for(int i=0;i<hdr->numbones;++i)if(hdr->pBone(i)->flags&BONE_ALWAYS_PROCEDURAL){
        if(!puppet.Bone(g,i))return false;
        if(hdr->pBone(i)->proctype!=STUDIO_PROC_TWIST_SLAVE && !PuppetProcedures::valid(i,hdr))return false;
        targets.push_back(i);
    }
    struct Resume {
        int frame;
        ~Resume(){SfmMovieFrame current={};SfmMovieEvaluate(frame,&current);}
    } resume{restore};
    for(int frame=first;frame<end;++frame){
        SfmMovieFrame sample={};
        if(!SfmMovieEvaluate(frame,&sample) || sample.shot!=shot ||
           !puppet.BuildPose(g,sample.globalTicks,sample.fps,false))return false;
        int index=0;
        for(int i:targets){
            int parent=hdr->pBone(i)->parent;
            const matrix3x4_t &base=parent<0?puppet.world:static_cast<const matrix3x4_t&>(puppet.bones[parent]);
            Vector axis;MatrixGetColumn(base,0,axis);float scale=axis.LengthSqr();
            if(scale<1.e-12f)return false;
            matrix3x4_t inverse,local;MatrixInvert(base,inverse);
            for(int r=0;r<3;++r)for(int c=0;c<4;++c)inverse[r][c]/=scale;
            ConcatTransforms(inverse,puppet.bones[i],local);
            Vector p;Quaternion q;MatrixAngles(local,q,p);
            if(!p.IsValid() || !q.IsValid() || QuaternionNormalize(q)<.0001f)return false;
            send(data,index,0,{frame,{p.x,p.y,p.z,0}});
            send(data,index,1,{frame,{q.x,q.y,q.z,q.w}});
            ++index;
        }
    }
    return true;
}
#include "material_host.inl"
#include "model_preview_host.inl"
#include "surface_host.inl"
#include "sequence_host.inl"
IMDLCache *QtScriptModelCache(){return cache;}
bool MovieModelBounds(int handle,float *mins,float *maxs){
    for(auto m:active)if(m->seen && int(m->key)==handle){
        if(!m->brush && (!m->hdr || m->lock==MDLHANDLE_INVALID || cache->IsErrorModel(m->lock)))return false;
        Vector lo,hi;
        m->GetRenderBoundsWorldspace(lo,hi);
        if(!lo.IsValid() || !hi.IsValid())return false;
        for(int k=0;k<3;++k){mins[k]=lo[k];maxs[k]=hi[k];}
        return true;
    }
    return false;
}
// Draw immediately into the preview's own depth buffer. Debug-overlay
// lifetimes use server ticks, which can stand still while editing a shot.
static IMaterial *targetLines=nullptr;
// authored: the document's Show View Targets (the DAG point). debug:
// sfm_drawviewtarget (dmepuppet.cpp:1202) marks the final gaze target and
// draws white lines to it from the lefteye and righteye attachments.
void DrawMovieViewTargets(IMatRenderContext *ctx,const CViewSetup &view,bool authored,bool debug){
    if(!viewRender || !modelMaterials || active.empty() || (!authored && !debug))return;
    if(!targetLines){
        auto kv=new KeyValues("wireframe");
        kv->SetInt("$vertexcolor",1);
        targetLines=modelMaterials->CreateMaterial("ifm_qt_viewtargets",kv);
    }
    if(!targetLines || targetLines->IsErrorMaterial())return;
    VMatrix camera,projection,combined,pixels;
    viewRender->GetMatricesForView(view,&camera,&projection,&combined,&pixels);
    ctx->MatrixMode(MATERIAL_VIEW);ctx->PushMatrix();ctx->LoadMatrix(camera);
    ctx->MatrixMode(MATERIAL_PROJECTION);ctx->PushMatrix();ctx->LoadMatrix(projection);
    ctx->MatrixMode(MATERIAL_MODEL);ctx->PushMatrix();ctx->LoadIdentity();
    ctx->Bind(targetLines);
    for(auto model:active){
        if(!model->seen || !model->studio || model->lock==MDLHANDLE_INVALID || cache->IsErrorModel(model->lock))continue;
        auto cross=[&](const Vector &target,const Vector *eyes){
            if(!target.IsValid())return;
            IMesh *mesh=ctx->GetDynamicMesh();
            CMeshBuilder builder;builder.Begin(mesh,MATERIAL_LINES,eyes?5:3);
            for(int axis=0;axis<3;++axis)for(float sign:{-3.f,3.f}){
                Vector point=target;point[axis]+=sign;
                builder.Position3fv(point.Base());
                builder.Color4ub(axis==0?255:0,axis==1?255:0,axis==2?255:0,255);
                builder.AdvanceVertex();
            }
            if(eyes)for(int i=0;i<2;++i)for(const Vector *point:{&eyes[i],&target}){
                builder.Position3fv(point->Base());
                builder.Color4ub(255,255,255,255);
                builder.AdvanceVertex();
            }
            builder.End();mesh->Draw();
        };
        if(authored)cross(model->authoredViewTarget,nullptr);
        if(debug && model->haveTarget){
            matrix3x4_t l,r;Vector eyes[2];
            const bool both=model->Attachment("lefteye",l) && model->Attachment("righteye",r);
            if(both){MatrixGetColumn(l,3,eyes[0]);MatrixGetColumn(r,3,eyes[1]);}
            cross(model->target,both?eyes:nullptr);
        }
    }
    ctx->MatrixMode(MATERIAL_PROJECTION);ctx->PopMatrix();
    ctx->MatrixMode(MATERIAL_VIEW);ctx->PopMatrix();
    ctx->MatrixMode(MATERIAL_MODEL);ctx->PopMatrix();
}
// DrawModel asks once per model per pass, so found variables are cached.
// The console host clears the cache before it unregisters and deletes them.
static struct{const char *name;ConVar *var;} debugVars[12];
void ResetMovieDebugVars(){for(auto &entry:debugVars)entry={};}
bool MovieDebugVar(const char *name,bool fallback){
    for(auto &entry:debugVars){
        if(!entry.name)break;
        if(!strcmp(entry.name,name))return entry.var->GetBool();
    }
    auto var=g_pCVar?g_pCVar->FindVar(name):nullptr;
    if(!var)return fallback;
    for(auto &entry:debugVars)if(!entry.name){entry={name,var};break;}
    return var->GetBool();
}
// CDmePuppet::DrawModel (rig/cdmepuppet/drawmodel.cpp:54-204) draws these
// inside the puppet's own draw. Here they follow the view in its depth
// buffer: white depth-tested boxes (DrawWireframeBox), a cyan depth-tested
// skinned wireframe (DrawWireFrame from GetTriangles) and 2-unit RGB bone
// axes on top (DrawBoneAxes, RenderAxes without z-buffering).
static IMaterial *debugLines=nullptr,*debugAxes=nullptr;
static std::unordered_map<int,SurfacePick::Mesh> debugMeshes;
static void ReleaseMovieDebug(){
    for(auto m:{&debugLines,&debugAxes})if(*m){(*m)->DecrementReferenceCount();*m=nullptr;}
    debugMeshes.clear();
}
void DrawMovieDebug(IMatRenderContext *ctx,const CViewSetup &view,const float *boxes,int boxCount){
    const bool bbox=MovieDebugVar("sfm_drawpuppetbbox"),wire=MovieDebugVar("sfm_drawpuppetwireframe"),
               axes=MovieDebugVar("sfm_drawpuppetbones");
    if(!wire && !debugMeshes.empty())debugMeshes.clear();
    if(!ctx || !viewRender || !modelMaterials || (!bbox && !wire && !axes && boxCount<=0))return;
    auto create=[](IMaterial *&slot,const char *name,bool ignoreZ){
        if(slot)return;
        auto kv=new KeyValues("wireframe");
        kv->SetInt("$vertexcolor",1);
        if(ignoreZ)kv->SetInt("$ignorez",1);
        slot=modelMaterials->CreateMaterial(name,kv);
    };
    create(debugLines,"ifm_qt_debuglines",false);
    create(debugAxes,"ifm_qt_debugaxes",true);
    if(!debugLines || debugLines->IsErrorMaterial() || !debugAxes || debugAxes->IsErrorMaterial())return;
    VMatrix camera,projection,combined,pixels;
    viewRender->GetMatricesForView(view,&camera,&projection,&combined,&pixels);
    ctx->MatrixMode(MATERIAL_VIEW);ctx->PushMatrix();ctx->LoadMatrix(camera);
    ctx->MatrixMode(MATERIAL_PROJECTION);ctx->PushMatrix();ctx->LoadMatrix(projection);
    ctx->MatrixMode(MATERIAL_MODEL);ctx->PushMatrix();ctx->LoadIdentity();
    auto box=[&](const Vector &lo,const Vector &hi){
        if(!lo.IsValid() || !hi.IsValid())return;
        IMesh *mesh=ctx->GetDynamicMesh();
        CMeshBuilder builder;builder.Begin(mesh,MATERIAL_LINES,12);
        for(int axis=0;axis<3;++axis)for(int corner=0;corner<4;++corner){
            Vector a,b;
            const int u=(axis+1)%3,v=(axis+2)%3;
            a[axis]=lo[axis];b[axis]=hi[axis];
            a[u]=b[u]=(corner&1)?hi[u]:lo[u];
            a[v]=b[v]=(corner&2)?hi[v]:lo[v];
            for(const Vector *p:{&a,&b}){
                builder.Position3fv(p->Base());builder.Color4ub(255,255,255,255);builder.AdvanceVertex();
            }
        }
        builder.End();mesh->Draw();
    };
    auto usable=[](MovieModel *m){
        return m->seen && !m->brush && m->hdr && m->lock!=MDLHANDLE_INVALID && !cache->IsErrorModel(m->lock) &&
               !m->bones.empty() && m->hdr->numbones<=int(m->bones.size()) && m->hdr->numbones<=MAXSTUDIOBONES;
    };
    ctx->Bind(debugLines);
    for(int i=0;i<boxCount;++i)box(Vector(boxes[6*i],boxes[6*i+1],boxes[6*i+2]),Vector(boxes[6*i+3],boxes[6*i+4],boxes[6*i+5]));
    if(bbox)for(auto m:active)if(usable(m)){
        Vector lo,hi;m->GetRenderBoundsWorldspace(lo,hi);box(lo,hi);
    }
    if(wire && pickerStudio)for(auto m:active){
        if(!usable(m) || m->body<0)continue;
        auto &skin=debugMeshes[int(m->key)];
        if(!skin.prepare(m))continue;
        // Non-indexed chunks keep each dynamic mesh well inside its vertex limit.
        const size_t total=skin.indices.size()/3;
        for(size_t first=0;first<total;first+=1024){
            const int count=int((std::min)(total-first,size_t(1024)));
            IMesh *mesh=ctx->GetDynamicMesh();
            CMeshBuilder builder;builder.Begin(mesh,MATERIAL_TRIANGLES,count);
            for(size_t i=first*3,end=(first+count)*3;i<end;++i){
                builder.Position3fv(skin.positions[skin.indices[i]].Base());
                builder.Color4ub(0,255,255,255);builder.AdvanceVertex();
            }
            builder.End();mesh->Draw();
        }
    }
    if(axes){
        ctx->Bind(debugAxes);
        for(auto m:active){
            if(!usable(m))continue;
            const int count=m->hdr->numbones;
            for(int first=0;first<count;first+=256){
                const int n=(std::min)(count-first,256);
                IMesh *mesh=ctx->GetDynamicMesh();
                CMeshBuilder builder;builder.Begin(mesh,MATERIAL_LINES,3*n);
                for(int i=first;i<first+n;++i){
                    const auto &bone=m->bones[i];
                    Vector origin;MatrixGetColumn(bone,3,origin);
                    for(int axis=0;axis<3;++axis){
                        Vector dir;MatrixGetColumn(bone,axis,dir);
                        const Vector tip=origin+dir*2.f;
                        const unsigned char r=axis==0?255:0,g=axis==1?255:0,b=axis==2?255:0;
                        builder.Position3fv(origin.Base());builder.Color4ub(r,g,b,255);builder.AdvanceVertex();
                        builder.Position3fv(tip.Base());builder.Color4ub(r,g,b,255);builder.AdvanceVertex();
                    }
                }
                builder.End();mesh->Draw();
            }
        }
    }
    ctx->MatrixMode(MATERIAL_PROJECTION);ctx->PopMatrix();
    ctx->MatrixMode(MATERIAL_VIEW);ctx->PopMatrix();
    ctx->MatrixMode(MATERIAL_MODEL);ctx->PopMatrix();
}
#include "script_reference_host.inl"
#endif

bool InitMovieModels(CreateInterfaceFn factory,CreateInterfaceFn clientFactory) {
    if (!factory || !active.empty() || !sprites.empty()) return false;
    SetMovieMaterialSystem(static_cast<IMaterialSystem*>(factory(MATERIAL_SYSTEM_INTERFACE_VERSION,nullptr)));
    info=static_cast<IVModelInfoClient*>(factory(VMODELINFO_CLIENT_INTERFACE_VERSION,nullptr));
    renderer=static_cast<IVModelRender*>(factory(VENGINE_HUDMODEL_INTERFACE_VERSION,nullptr));
    cache=static_cast<IMDLCache*>(factory(MDLCACHE_INTERFACE_VERSION,nullptr));
    shadows=static_cast<IShadowMgr*>(factory(ENGINE_SHADOWMGR_INTERFACE_VERSION,nullptr));
    viewRender=static_cast<IVRenderView*>(factory(VENGINE_RENDERVIEW_INTERFACE_VERSION,nullptr));
    weaponPaintClient=clientFactory?static_cast<ISfmWeaponPaint*>(clientFactory(SFM_WEAPON_PAINT_INTERFACE_VERSION,nullptr)):nullptr;
#ifdef SFM_QT_EDITOR
    InitPickerRenderer(factory);
    SurfacePick::engine=static_cast<IEngineTool*>(factory(VENGINETOOL_INTERFACE_VERSION,nullptr));
#endif
    return info && renderer && cache && viewRender;
}

void MoviePrepGroup(bool begin){
    preparingDraws=begin;
    if(begin)++prepGroupSerial;
    missingMaterials.clear();
}
void SetMovieNormalPass(bool active){
    movieNormalPass=active;
}
void ShutdownMovieWorkers(){
    poseBatch.stop();
    SetMovieMaterialSystem(nullptr);
}

// Pose jobs finish before the synchronous film view. Use a separate work
// handle in the same pool and leave all engine state on the calling thread.
int RunMoviePrepRanges(FilmPrep::Range task,void *context,int count){
    auto &batch=poseBatch;
    batch.start();
    if(!batch.prepWork || batch.prepTask)return 0;
    batch.prepTask=task;
    batch.prepData=context;
    batch.prepCount=count;
    SubmitThreadpoolWork(batch.prepWork);
    task(context,0,count/2);
    LARGE_INTEGER begin,end;
    if(RenderProfile::sampling)QueryPerformanceCounter(&begin);
    WaitForThreadpoolWorkCallbacks(batch.prepWork,FALSE);
    if(RenderProfile::sampling){
        QueryPerformanceCounter(&end);
        ++RenderProfile::prep.calls[FilmPrep::Wait];
        RenderProfile::prep.seconds[FilmPrep::Wait]+=RenderProfile::elapsed(begin,end);
    }
    batch.prepTask=nullptr;
    batch.prepData=nullptr;
    return count-count/2;
}

void ClearMovieModels(IClientTools *) {
#ifdef SFM_QT_EDITOR
    QtEndSurfaceTrace();
    if(targetLines){targetLines->DecrementReferenceCount();targetLines=nullptr;}
    ReleaseMovieDebug();
#endif
    // Before the puppets go: the client keeps their pointers for the portal proxies.
    ClearMoviePortals(owner);
    for(auto sprite:sprites)delete sprite;
    sprites.clear();
    for (auto m:active) delete m;
    active.clear();
    weaponPaintClient=nullptr;
    owner=nullptr;
}

bool ApplyMovieModels(IClientTools *client,const SfmMovieFrame &frame,bool publish) {
    if (!client || !info || !renderer || !cache || (owner && owner!=client)) return false;
    owner=client;
    SampleMovieSprites(frame);
    bool ok=true;
    const int shot=frame.shot?int(frame.shot->GetHandle()):-1;
    std::unordered_multimap<unsigned,MovieModel*> index;
    for (auto m:active){m->seen=false;m->preparedIndex=-1;}
    auto findModel=[&](int i,CDmeGameModel *g,const char *path)->MovieModel*{
        // Most shutter samples retain the same ordered cast.
        if(size_t(i)<active.size() && active[i]->key==g->GetHandle() && active[i]->path==path)return active[i];
        if(index.empty())for(auto m:active)index.emplace(unsigned(m->key),m);
        auto range=index.equal_range(unsigned(g->GetHandle()));
        for(auto it=range.first;it!=range.second;++it)if(it->second->path==path)return it->second;
        return nullptr;
    };
    static const bool parallel=!CommandLine()->FindParm("-sfm_serial_poses");
    auto &batch=poseBatch;
    if(parallel && frame.modelCount>=2 && active.size()>=2){
        {
            RenderProfile::Scope timer(RenderProfile::PoseInputs,RenderProfile::sampling);
            // Only speculate on stable cast slots. New or reordered actors
            // take the normal lookup below. Keep one actor on the owner to
            // overlap useful work with the scheduler wake-up.
            bool haveOwner=false;
            for(int i=0;i<frame.modelCount && size_t(i)<active.size();++i){
                auto m=active[i];
                if(!m->hdr || m->hdr->numbones<16)continue;
                auto g=frame.models[i];
                if(!g || g->GetHandle()!=m->key || !g->GetModelName() || m->path!=g->GetModelName())continue;
#ifdef SFM_QT_EDITOR
                if(!QtVisible(int(g->GetHandle())))continue;
#endif
                if(!haveOwner){haveOwner=true;continue;}
                if(m->snapshot(g,m->staging)){
                    m->preparedIndex=i;
                    batch.items.push_back(&m->staging);
                    batch.boneCount+=m->staging.joints.size();
                }
            }
        }
        batch.dispatch();
    }
    RenderProfile::Scope apply(RenderProfile::PosePublish,RenderProfile::sampling);
    for (int i=0;i<frame.modelCount;++i) {
        auto g=frame.models[i];
        const char *path=g?g->GetModelName():nullptr;
        if (!path || !*path) { TraceModel("Empty model path %d",i);continue;}
#ifdef SFM_QT_EDITOR
        if(!QtVisible(int(g->GetHandle())))continue;
#endif
        MovieModel *m=nullptr;
        auto warn=[&](const char *reason){
            if(MovieAssetWarnings().first(shot,int(g->GetHandle()),reason,path))
                MovieWarning("[SFM model] actor '%s', model '%s', map '%s', shot '%s', frame %d: %s",
                    g->GetName(),path,frame.film?frame.film->GetMapName():"",
                    frame.shot?frame.shot->GetName():"",frame.frame,reason);
        };
        m=findModel(i,g,path);
        if (!m) {
            auto mdl=MovieModelForName(path);
            if(!mdl && *path=='*'){
                warn("recorded brush is absent from the mounted BSP; skipped in this view");
                continue;
            }
            if (mdl && (info->GetModelType(mdl)==mod_studio || info->GetModelType(mdl)==mod_brush)) {
                m=new MovieModel(g,mdl);
                active.push_back(m);
                index.emplace(unsigned(m->key),m);
            }
        }
        if(m && m->lock!=MDLHANDLE_INVALID && cache->IsErrorModel(m->lock))
            warn("model cache substituted the error mesh");
        auto pose=m && m->preparedIndex==i?&m->staging:nullptr;
        if(pose)batch.finish();
        const char *failure=m?m->Sample(g,frame,pose,publish):"model path did not resolve to a studio model or brush";
        if(failure){
            ok=false;
            warn(failure);
        }
    }
    batch.finish(); // also join if a prepared actor was skipped, before deletion
    // After the cast is final: each portal names its puppet (only puppets seen
    // in this sample, which survive the erase below) as clientRenderable.
    PostMoviePortals(client,frame);
    active.erase(std::remove_if(active.begin(),active.end(),[](MovieModel *m) {
        if (m->seen) return false;
        delete m; return true;
    }),active.end());
    return ok;
}


// The batch host does not link the editor's dmepuppet.cpp, which normally
// provides this helper for the CDefaultClientRenderable base vtable.
void DefaultRenderBoundsWorldspace(IClientRenderable *r, Vector &a, Vector &b) {
    Vector lo,hi;
    r->GetRenderBounds(lo,hi);
    TransformAABB(r->RenderableToWorldTransform(),lo,hi,a,b);
}

// Keep the model layout translation in the engine. The generic tier3 stub
// reads an in-place pointer, whereas x64 uses a side table for disk MDLs.
virtualmodel_t *studiohdr_t::GetVirtualModel() const {
    return numincludemodels && info ? info->GetVirtualModel(this) : nullptr;
}

const studiohdr_t *studiohdr_t::FindModel(void **slot,const char *path) const {
    return info ? info->FindModel(this,slot,path) : nullptr;
}
byte *studiohdr_t::GetAnimBlock(int block,bool) const {
    return info ? info->GetAnimBlock(this,block) : nullptr;
}
int studiohdr_t::GetAutoplayList(unsigned short **out) const {
    return info ? info->GetAutoplayList(this,out) : 0;
}
const studiohdr_t *virtualgroup_t::GetStudioHdr() const {
    return ::cache ? ::cache->GetStudioHdr(VoidPtrToMDLHandle(cache)) : nullptr;
}
