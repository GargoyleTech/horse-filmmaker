// Sample the native virtual model (including $includemodel animations).
// Keep the parent MDL resident while the picker is open. Only hold cache
// critical sections during evaluation, never across a Qt event loop.
#include "bone_setup.h"
#include <vector>
struct SequenceModel {
    MDLHandle_t handle;
    CStudioHdr hdr;
    SequenceModel(MDLHandle_t h,const studiohdr_t *p):handle(h),hdr(p,cache){}
    bool parameters(const SequenceMix &mix,float *ctl){
        if(mix.index[0]<0)return false;
        for(int seq:mix.index)if(seq>=hdr.GetNumSeq())return false;
        for(int i=0;i<hdr.GetNumPoseParameters();++i)
            Studio_SetPoseParameter(&hdr,i,mix.pose[i],ctl[i]);
        return true;
    }
};
void QtCloseSequences(SequenceModel *model){
    if(!model)return;
    MDLHandle_t handle=model->handle;
    delete model;
    cache->UnlockStudioHdr(handle);cache->Release(handle);
}
SequenceModel *QtOpenSequences(const char *path,int count,void *context,
    void (*sequence)(void *,const char *,int,bool),void (*parameter)(void *,const char *,int,float,float,float)){
    auto fail=[&](const char *reason)->SequenceModel*{
        MovieWarning("[SFM sequence] model '%s', %d expected bones: %s",path?path:"",count,reason);
        return nullptr;
    };
    if(!path || !info || !cache || count<1 || count>MAXSTUDIOBONES)return fail("invalid model or studio cache unavailable");
    MDLHandle_t handle=cache->FindMDL(path);
    if(handle==MDLHANDLE_INVALID)return fail("model cache could not find this MDL");
    auto p=cache->LockStudioHdr(handle);
    if(!p || p->numbones!=count || cache->IsErrorModel(handle)){
        const char *reason=!p?"studio header unavailable":p->numbones!=count?
            "studio bone count differs from the imported model":"error mesh substituted";
        if(p)cache->UnlockStudioHdr(handle);
        cache->Release(handle);return fail(reason);
    }
    auto model=new SequenceModel(handle,p);
    auto &hdr=model->hdr;
    if(!hdr.SequencesAvailable() || hdr.GetNumSeq()<1 || hdr.GetNumPoseParameters()>24){
        const char *reason=hdr.GetNumPoseParameters()>24?"model exceeds the 24 pose parameter limit":
            "no accessible studio sequences";
        QtCloseSequences(model);return fail(reason);
    }
    for(int i=0;i<hdr.GetNumSeq();++i){
        auto &desc=hdr.pSeqdesc(i);
        sequence(context,desc.pszLabel(),i,(desc.flags&STUDIO_HIDDEN)!=0);
    }
    float ctl[MAXSTUDIOPOSEPARAM]={};
    Studio_CalcDefaultPoseParameters(&hdr,ctl,MAXSTUDIOPOSEPARAM);
    for(int i=0;i<hdr.GetNumPoseParameters();++i){
        auto &desc=hdr.pPoseParameter(i);
        parameter(context,desc.pszName(),i,desc.start,desc.end,Studio_GetPoseParameter(&hdr,i,ctl[i]));
    }
    return model;
}
float QtSequenceDuration(SequenceModel *model,const SequenceMix &mix){
    float ctl[MAXSTUDIOPOSEPARAM]={};
    if(!model || !model->parameters(mix,ctl))return 0;
    float seconds=Studio_Duration(&model->hdr,mix.index[0],ctl);
    return IsFinite(seconds) && seconds>0?seconds:0;
}
// Include pose parameters referenced by nested automatic layers. Studio
// files can contain cycles, so visit each sequence at most once.
unsigned QtSequencePoseMask(SequenceModel *model,int sequence){
    if(!model || sequence<0 || sequence>=model->hdr.GetNumSeq())return 0;
    auto &hdr=model->hdr;
    std::vector<unsigned char> seen(hdr.GetNumSeq(),0);
    std::vector<int> pending(1,sequence);
    unsigned mask=0;
    while(!pending.empty()){
        int index=pending.back();pending.pop_back();
        if(index<0 || index>=hdr.GetNumSeq() || seen[index])continue;
        seen[index]=1;
        auto &desc=hdr.pSeqdesc(index);
        auto include=[&](int local){
            if(local<0)return;
            int shared=hdr.GetSharedPoseParameter(index,local);
            if(shared>=0 && shared<hdr.GetNumPoseParameters() && shared<24)mask|=1u<<shared;
        };
        include(desc.paramindex[0]);include(desc.paramindex[1]);
        if(desc.flags&STUDIO_CYCLEPOSE)include(desc.cycleposeindex);
        for(int i=0;i<desc.numautolayers;++i){
            int next=hdr.iRelativeSeq(index,desc.pAutolayer(i)->iSequence);
            if(next>=0 && next<hdr.GetNumSeq() && !seen[next])pending.push_back(next);
        }
    }
    return mask;
}
// The retail sampler projects local root velocity onto each movement axis
// measured at the positive endpoint of the matching pose parameter.
bool QtSequenceDrivePose(SequenceModel *model,SequenceMix &mix,float x,float y){
    if(!model || mix.index[0]<0 || mix.index[0]>=model->hdr.GetNumSeq() ||
       !IsFinite(x) || !IsFinite(y))return false;
    struct Lock {
        bool async;
        Lock(){cache->BeginLock();async=cache->GetAsyncLoad(MDLCACHE_ANIMBLOCK);cache->SetAsyncLoad(MDLCACHE_ANIMBLOCK,false);}
        ~Lock(){cache->SetAsyncLoad(MDLCACHE_ANIMBLOCK,async);cache->EndLock();}
    } lock;
    auto &hdr=model->hdr;
    float defaults[MAXSTUDIOPOSEPARAM]={};
    Studio_CalcDefaultPoseParameters(&hdr,defaults,MAXSTUDIOPOSEPARAM);
    bool any=false;
    for(int i=0;i<hdr.GetNumPoseParameters() && i<24;++i){
        auto &desc=hdr.pPoseParameter(i);
        if(stricmp(desc.pszName(),"move_x") && stricmp(desc.pszName(),"move_y"))continue;
        float saved=defaults[i];defaults[i]=1.f;
        Vector movement;
        float duration=Studio_SeqMovementAndDuration(&hdr,mix.index[0],0.f,1.f,defaults,movement);
        defaults[i]=saved;
        if(!IsFinite(duration) || duration<=0 || !movement.IsValid())continue;
        float vx=movement.x/duration,vy=movement.y/duration;
        float length=vx*vx+vy*vy;
        if(!IsFinite(length) || length<1e-12f)continue;
        float projected=(x*vx+y*vy)/length;
        if(!IsFinite(projected))continue;
        float encoded=clamp((projected+1.f)*.5f,0.f,1.f);
        float physical=Studio_GetPoseParameter(&hdr,i,encoded);
        if(!IsFinite(physical))continue;
        mix.pose[i]=physical;any=true;
    }
    return any;
}
// ImportAnimationFile applies the source bone pre/post transforms and
// the model-space up-axis conversion only to the skeleton's root bones.
bool QtAnimationAxes(const char *path,int count,QtBoneAxes *axes,bool zUp){
    if(!cache || count<1 || count>MAXSTUDIOBONES)return false;
    auto handle=cache->FindMDL(path);if(handle==MDLHANDLE_INVALID)return false;
    auto hdr=cache->LockStudioHdr(handle);
    bool ok=hdr && hdr->numbones==count && !cache->IsErrorModel(handle);
    for(int i=0;ok && i<count;++i){
        auto bone=hdr->pBone(i);
        matrix3x4_t pre,post;SetIdentityMatrix(pre);SetIdentityMatrix(post);
        for(int j=0;j<hdr->NumSrcBoneTransforms();++j){
            auto src=hdr->SrcBoneTransform(j);
            if(!stricmp(src->pszName(),bone->pszName())){
                MatrixCopy(src->pretransform,pre);MatrixCopy(src->posttransform,post);break;
            }
        }
        if(bone->parent==-1){
            matrix3x4_t axis,result;
            AngleMatrix(RadianEuler(zUp?0.f:M_PI/2.f,0,M_PI/2.f),axis);
            ConcatTransforms(axis,pre,result);MatrixCopy(result,pre);
        }
        Quaternion a,b;Vector t,u;MatrixAngles(pre,a,t);MatrixAngles(post,b,u);
        ok=t.IsValid() && a.IsValid() && b.IsValid();
        memcpy(axes[i].pos,&t,12);memcpy(axes[i].before,&a,16);memcpy(axes[i].after,&b,16);
    }
    if(hdr)cache->UnlockStudioHdr(handle);cache->Release(handle);return ok;
}
static bool SequenceBone(BonePose &out,const Vector &p,const Quaternion &q){
    if(!p.IsValid() || !q.IsValid() || QuaternionDotProduct(q,q)<.0001f)return false;
    out.x=p.x;out.y=p.y;out.z=p.z;
    out.qx=q.x;out.qy=q.y;out.qz=q.z;out.qw=q.w;return true;
}
#include "sequence_movement.inl"
bool QtSequenceSample(SequenceModel *model,const SequenceMix &mix,float cycle,float time,BonePose *out,int count,
                      BonePose *root,SequenceRootState *state,const SequenceInput *input){
    if(!model || (out?count!=model->hdr.numbones():!root || !state) || !IsFinite(cycle) || cycle<0 || cycle>10000000.f)return false;
    struct Lock {
        bool async;
        Lock(){cache->BeginLock();async=cache->GetAsyncLoad(MDLCACHE_ANIMBLOCK);cache->SetAsyncLoad(MDLCACHE_ANIMBLOCK,false);}
        ~Lock(){cache->SetAsyncLoad(MDLCACHE_ANIMBLOCK,async);cache->EndLock();}
    } lock;
    auto &hdr=model->hdr;
    float ctl[MAXSTUDIOPOSEPARAM]={};
    if(!model->parameters(mix,ctl))return false;
    float cycles[4]={cycle,-1,-1,-1};
    for(int i=1;i<4;++i)if(mix.index[i]>=0 && mix.weight[i]>0){
        float duration=Studio_Duration(&hdr,mix.index[i],ctl);
        if(IsFinite(duration) && duration>0 && IsFinite(time/duration))cycles[i]=time/duration;
    }
    // The picker can trace the same path without decoding every joint.
    if(!out)return SequenceAdvanceRoot(hdr,mix,ctl,cycles,*state,*root);
    Vector pos[MAXSTUDIOBONES];
    QuaternionAligned rot[MAXSTUDIOBONES];
    for(int i=0;i<count;++i){
        auto b=hdr.pBone(i);
        pos[i]=b->pos;rot[i]=b->quat;
    }
    IBoneSetup setup(&hdr,BONE_USED_BY_ANYTHING,ctl);
    setup.InitPose(pos,rot);
    // 0x1d91f0 reads the shot channels after InitPose, before any blending.
    // Unbound components retain the studio pose.
    if(input)for(int i=0;i<count;++i){
        const auto &a=input[i];
        if(a.mask&1)pos[i].Init(a.pos[0],a.pos[1],a.pos[2]);
        if(a.mask&2)rot[i]=Quaternion(a.rot[0],a.rot[1],a.rot[2],a.rot[3]);
    }
    for(int i=0;i<4;++i)if(cycles[i]>=0 && mix.weight[i]>0){
        float layerPhase=cycles[i]-floorf(cycles[i]);
        setup.AccumulatePose(pos,rot,mix.index[i],layerPhase,mix.weight[i],time,nullptr);
    }
    for(int i=0;i<count;++i)if(!SequenceBone(out[i],pos[i],rot[i]))return false;
    return !root || (state && SequenceAdvanceRoot(hdr,mix,ctl,cycles,*state,*root));
}
