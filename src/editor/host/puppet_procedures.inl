// The retail CDmePuppet samples authored procedural bones after the DMX
// channels, before eye attachments, bounds, skinning and bone flex drivers.
// Keep history in the model instance. Renderer callbacks only see matrices.
struct PuppetProcedures {
    struct Spring {int last=INT_MIN;matrix3x4_t local;};
    CJiggleBones simulation;
    std::vector<Spring> springs;
    void reset(){
        simulation.m_jiggleBoneState.RemoveAll();
        springs.clear();
    }
    void jiggle(int i,const mstudiobone_t *b,const matrix3x4_t &parent,
                matrix3x4a_t &world,int tick,double fps){
        if(int(springs.size())<=i)springs.resize(i+1);
        auto &state=springs[i];
        auto params=static_cast<const mstudiojigglebone_t*>(b->pProcedure());
        if(!params)return;
        if(state.last!=INT_MIN && tick<=state.last){
            ConcatTransforms(parent,state.local,world);
            state.last=tick;return;
        }
        matrix3x4_t goal;
        if(state.last==INT_MIN || tick-state.last>10000){
            // A new model or a large seek settles from the rest pose.
            state.last=tick-10000;
            matrix3x4_t rest;AngleMatrix(b->rot,b->pos,rest);
            ConcatTransforms(parent,rest,goal);
        }else MatrixCopy(world,goal);
        int frame=(std::max)(1,int(std::llround(10000./(fps>0?fps:24.))));
        int interval=frame/((frame+332)/333)+1;
        while(state.last<tick){
            state.last+=(std::min)(interval,tick-state.last);
            simulation.BuildJiggleTransformations(i,state.last*.0001f,params,goal,world);
        }
        // MatrixInvert assumes orthonormal axes. A uniform SFM scale also
        // affects the inverse translation, so divide the full inverse.
        matrix3x4_t inv;MatrixInvert(parent,inv);
        Vector axis;MatrixGetColumn(parent,0,axis);float scaleSq=axis.LengthSqr();
        if(scaleSq<1.e-12f){state.last=INT_MIN;return;}
        for(int r=0;r<3;++r)for(int c=0;c<4;++c)inv[r][c]/=scaleSq;
        ConcatTransforms(inv,world,state.local);
    }
    template<class Proc> static bool validTargets(const Proc *p,int count){
        if(!p || p->m_nTargetCount<1 || p->m_nTargetCount>MAXSTUDIOBONES)return false;
        for(int j=0;j<p->m_nTargetCount;++j){
            auto k=p->pTarget(j)->m_nBone;
            if(k<0 || k>=count)return false;
        }
        return true;
    }
    static bool valid(int i,studiohdr_t *hdr){
        auto b=hdr->pBone(i);auto raw=b->pProcedure();
        if(!raw)return false;
        auto ready=[&](int k){return k>=0 && k<i;};
        switch(b->proctype){
        case STUDIO_PROC_AXISINTERP:{
            auto p=static_cast<mstudioaxisinterpbone_t*>(raw);
            return ready(b->parent) && ready(p->control) && p->axis>=0 && p->axis<3;
        }
        case STUDIO_PROC_QUATINTERP:{
            auto p=static_cast<mstudioquatinterpbone_t*>(raw);
            return ready(b->parent) && ready(p->control) && ready(hdr->pBone(p->control)->parent) &&
                   p->numtriggers>0 && p->numtriggers<=32;
        }
        case STUDIO_PROC_AIMATBONE:case STUDIO_PROC_AIMATATTACH:{
            auto p=static_cast<mstudioaimatbone_t*>(raw);
            return ready(p->parent) && (b->proctype==STUDIO_PROC_AIMATBONE?ready(p->aim):
                (p->aim>=0 && p->aim<hdr->numlocalattachments && ready(hdr->pLocalAttachment(p->aim)->localbone)));
        }
        case STUDIO_PROC_TWIST_MASTER:{
            auto p=static_cast<mstudiotwistbone_t*>(raw);
            return ready(p->m_nParentBone) && ready(p->m_nChildBone) && validTargets(p,hdr->numbones);
        }
        case STUDIO_PROC_POINT_CONSTRAINT:return validTargets(static_cast<mstudiopointconstraint_t*>(raw),i);
        case STUDIO_PROC_ORIENT_CONSTRAINT:return validTargets(static_cast<mstudioorientconstraint_t*>(raw),i);
        case STUDIO_PROC_PARENT_CONSTRAINT:return validTargets(static_cast<mstudioparentconstraint_t*>(raw),i);
        case STUDIO_PROC_AIM_CONSTRAINT:{
            auto p=static_cast<mstudioaimconstraint_t*>(raw);
            return p->m_nUpSpaceTarget<i && validTargets(p,i);
        }
        case STUDIO_PROC_JIGGLE:return true;
        default:return false;
        }
    }
    void solve(int i,studiohdr_t *hdr,CStudioHdr *studio,matrix3x4a_t *bones,
               const matrix3x4_t &parent,int tick,double fps){
        auto b=hdr->pBone(i);
        if(!valid(i,hdr))return;
        CBoneAccessor world(bones);
        auto first=hdr->pBone(0);
        switch(b->proctype){
        case STUDIO_PROC_JIGGLE:jiggle(i,b,parent,bones[i],tick,fps);break;
        case STUDIO_PROC_POINT_CONSTRAINT:CStudioConstraintBones::ComputePointConstraint(first,i,world,studio);break;
        case STUDIO_PROC_ORIENT_CONSTRAINT:CStudioConstraintBones::ComputeOrientConstraint(first,i,world,studio,nullptr);break;
        case STUDIO_PROC_AIM_CONSTRAINT:CStudioConstraintBones::ComputeAimConstraint(first,i,world,studio,nullptr);break;
        case STUDIO_PROC_PARENT_CONSTRAINT:CStudioConstraintBones::ComputeParentConstraint(first,i,world,studio);break;
        default:CalcProceduralBone(studio,i,world);break;
        }
    }
};
