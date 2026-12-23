// Generate Samples uses the same log reader and private, scale-aware hierarchy
// as script motion. No override parent or constraint survives the operation.
const char *QtGenerateSamples(void *filmPtr,void *shotPtr,double fps,int headFrame,int firstFrame,int lastFrame,
                              void *targetPtr,void **dags,int count,int mode,float distance,const CameraPose *work,
                              void *ctx,void (*send)(void*,int,int,int,const PoseKey&)){
    auto film=static_cast<CDmeFilmClip*>(filmPtr),shot=static_cast<CDmeFilmClip*>(shotPtr);
    auto target=static_cast<CDmeDag*>(targetPtr);
    const long long frames=(long long)lastFrame-firstFrame+1;
    if(!film || !shot || !send || !dags || count<1 || count>65536 || mode<0 || mode>3 ||
       !(fps>0 && fps<=10000) || frames<1 || frames>100001 || frames*count>1250000 ||
       (!target && !(mode==3 && work)) || (mode==3 && !IsFinite(distance)) ||
       shot->GetFileId()!=film->GetFileId() || !(film->GetTimeScale()>0 && shot->GetTimeScale()>0))
        return "Invalid sample request or selection too large.";
    auto scene=shot->GetScene(false);
    if(!scene)return "The current shot has no scene.";
    auto mediaTick=[&](int frame,int &result){
        double dt=frame*10000./fps;
        if(dt<=INT_MIN || dt>=INT_MAX)return false;
        auto absolute=(long long)film->GetStartTime().GetTenthsOfMS()+std::llround(dt);
        if(absolute<=INT_MIN || absolute>=INT_MAX)return false;
        auto t=film==shot?DmeTime_t(int(absolute)):film->ToChildMediaTime(DmeTime_t(int(absolute)),false);
        if(t<shot->GetStartTime() || t>=shot->GetEndTime())return false;
        result=shot->ToChildMediaTime(t,false).GetTenthsOfMS();
        return result>INT_MIN && result<INT_MAX;
    };
    int head=0,lo=0,hi=0;
    if(!mediaTick(firstFrame,lo) || !mediaTick(lastFrame,hi) || hi<lo ||
       (mode<=1 && !mediaTick(headFrame,head)) || (long long)hi-lo>=INT_MAX-1)
        return "Choose a sample range inside the current shot.";
    LiveChannels span{};
    span.clock.film=film;span.clock.shot=shot;span.clock.fps=fps;
    span.start=lo;span.duration=hi-lo+1;
    CDisableUndoScopeGuard undo;
    BipedHost::Source source;
    ScriptMotionHost::Plan plan;
    auto ref=target?plan.include(target):nullptr;
    if(target && !ref)return "The target has a shared, locked or invalid parent chain.";
    using Node=ScriptMotionHost::Node;
    std::vector<Node*> nodes(count);
    std::vector<std::pair<int,int>> order;
    std::set<Node*> selected;
    for(int i=0;i<count;++i){
        auto dag=static_cast<CDmeDag*>(dags[i]);
        auto n=plan.include(dag);
        if(!n || dag==scene || !selected.insert(n).second)
            return "Choose unique, unlocked destination transforms.";
        nodes[i]=n;
        int depth=0;
        for(auto parent=n->original;parent;parent=parent->original)++depth;
        order.emplace_back(depth,i);
    }
    for(auto p=ref;p;p=p->original)if(selected.count(p))
        return "The target cannot be one of the destinations or a child of a destination.";
    std::sort(order.begin(),order.end());
    for(const auto &entry:plan.nodes){
        if(entry.first->GetFileId()!=shot->GetFileId() || !source.include(entry.first))
            return "The chosen transforms must belong to this session and have ordinary parents.";
    }
    if(auto error=ScriptSample::inputProblem(shot,source))return error;
    if(!source.prepare(film,shot,span))return "Cannot sample overlapping, layered or unsupported transform logs.";

    auto read=[&](int tick,matrix3x4_t &basis){
        source.sample(tick);
        if(!plan.apply(false))return false;
        if(ref){
            ScaledDag::Frame frame;
            if(!ScriptMotionHost::world(ref,frame))return false;
            MatrixCopy(frame.rigid,basis);
        }else{
            if(!work)return false;
            AngleMatrix(QAngle(work->pitch,work->yaw,work->roll),Vector(work->x,work->y,work->z),basis);
        }
        if(mode==3){
            // Camera and light views look down the first basis column.
            for(int i=0;i<3;++i)basis[i][3]+=basis[i][0]*distance;
        }
        return AnchoredPreset::finiteMatrix(basis);
    };
    std::vector<matrix3x4_t> offsets(count);
    if(mode==0){
        matrix3x4_t basis,inverse;
        if(!read(head,basis))return "Cannot read the target pose at the playhead.";
        MatrixInvert(basis,inverse);
        for(int i=0;i<count;++i){
            ScaledDag::Frame frame;
            if(!ScriptMotionHost::world(nodes[i],frame))return "Cannot read a destination pose at the playhead.";
            ConcatTransforms(inverse,frame.rigid,offsets[i]);
        }
    }
    // CDmeDag::MoveToTarget (movieobjects/dmedag.cpp): a constant world
    // translation, measured at the playhead, moves each destination's own
    // position animation. Its local orientation is left alone.
    std::vector<Vector> shifts(mode==1?count:0);
    if(mode==1){
        matrix3x4_t basis;
        if(!read(head,basis))return "Cannot read the target pose at the playhead.";
        for(int i=0;i<count;++i){
            ScaledDag::Frame frame;
            if(!ScriptMotionHost::world(nodes[i],frame))return "Cannot read a destination pose at the playhead.";
            for(int axis=0;axis<3;++axis)shifts[i][axis]=basis[axis][3]-frame.rigid[axis][3];
            if(!shifts[i].IsValid())return "Cannot read a destination pose at the playhead.";
        }
    }
    std::vector<Vector> moved(shifts.size());
    struct Pair {PoseKey pos,rot;};
    std::vector<Pair> output(size_t(frames)*count);
    for(int f=0;f<frames;++f){
        int frame=firstFrame+f,tick=0;
        matrix3x4_t basis;
        if(!mediaTick(frame,tick) || !read(tick,basis))return "Cannot sample a transform in the selected range.";
        // Record each moved destination's own world position before any
        // ancestor is solved at this frame.
        for(size_t i=0;i<moved.size();++i){
            ScaledDag::Frame frame;
            if(!ScriptMotionHost::world(nodes[i],frame))return "Cannot sample a transform in the selected range.";
            for(int axis=0;axis<3;++axis)moved[i][axis]=frame.rigid[axis][3]+shifts[i][axis];
        }
        // Solve parents first. Each child sees any already solved ancestor,
        // even when an unselected intermediary has its own animated keys.
        for(const auto &item:order){
            int i=item.second;
            auto n=nodes[i];
            ScaledDag::Frame parent;
            if(!ScriptMotionHost::world(n->parent,parent))return "Cannot resolve the parent transform.";
            matrix3x4_t goal,inverse,local;
            MatrixInvert(parent.rigid,inverse);
            if(mode==1){
                Vector p;
                VectorTransform(moved[i],inverse,p);
                if(!p.IsValid())return "Invalid generated transform.";
                n->p=p/parent.scale;
            }else{
                if(mode==0)ConcatTransforms(basis,offsets[i],goal);
                else MatrixCopy(basis,goal);
                ConcatTransforms(inverse,goal,local);
                if(!AnchoredPreset::finiteMatrix(local))return "Invalid generated transform.";
                MatrixAngles(local,n->q,n->p);
                n->p/=parent.scale;
            }
            if(!n->p.IsValid() || !n->q.IsValid() || !(QuaternionNormalize(n->q)>1e-6f))
                return "Cannot normalize the generated transform.";
            Quaternion q;
            if(f)QuaternionAlign(n->previous,n->q,q);
            else q=n->q;
            n->previous=q;
            auto &pair=output[f*count+i];
            pair.pos={frame,{n->p.x,n->p.y,n->p.z,0}};
            pair.rot={frame,{q.x,q.y,q.z,q.w}};
        }
    }
    for(int f=0;f<frames;++f)for(int i=0;i<count;++i){
        const auto &pair=output[f*count+i];
        send(ctx,i,0,firstFrame+f,pair.pos);
        send(ctx,i,1,firstFrame+f,pair.rot);
    }
    return nullptr;
}

// Sample a single ordinary DAG chain without publishing any animation edits.
// A non-null offset samples that point in the DAG's local space, scaled like
// a child position (the retail plot point, CDmeTransformPath::SetAbsOrigin).
const char *QtTransformPath(void *filmPtr,void *shotPtr,void *dagPtr,double fps,const int *frames,int count,float *xyz,bool relative,const float *offset){
    auto film=static_cast<CDmeFilmClip*>(filmPtr),shot=static_cast<CDmeFilmClip*>(shotPtr);
    auto dag=static_cast<CDmeDag*>(dagPtr);
    if(offset && !(std::isfinite(offset[0]) && std::isfinite(offset[1]) && std::isfinite(offset[2])))
        return "Invalid transform path plot point.";
    if(!film || !shot || !dag || !frames || !xyz || count<1 || count>4096 ||
       !std::isfinite(fps) || fps<=0 || fps>10000 || film->GetFileId()!=shot->GetFileId() ||
       dag->GetFileId()!=shot->GetFileId() || !(film->GetTimeScale()>0) || !(shot->GetTimeScale()>0))
        return "Invalid transform path request.";
    auto scene=shot->GetScene(false);
    if(!scene)return "The current shot has no scene.";
    bool inScene=false;
    auto ancestor=dag;
    for(int depth=0;ancestor && depth<256;++depth,ancestor=ancestor->GetParent())if(ancestor==scene){inScene=true;break;}
    if(!inScene)return "The transform is outside the current shot scene.";
    std::vector<int> ticks(count);
    for(int i=0;i<count;++i){
        if(i && frames[i]<=frames[i-1])return "Transform path frames must be strictly increasing.";
        double dt=frames[i]*10000./fps;
        if(!std::isfinite(dt) || dt<=INT_MIN || dt>=INT_MAX)return "Transform path time is out of range.";
        auto absolute=(long long)film->GetStartTime().GetTenthsOfMS()+std::llround(dt);
        if(absolute<=INT_MIN || absolute>=INT_MAX)return "Transform path time is out of range.";
        auto t=film==shot?DmeTime_t(int(absolute)):film->ToChildMediaTime(DmeTime_t(int(absolute)),false);
        if(t<shot->GetStartTime() || t>=shot->GetEndTime())return "Transform path extends outside the current shot.";
        ticks[i]=shot->ToChildMediaTime(t,false).GetTenthsOfMS();
        if(i && ticks[i]<ticks[i-1])return "Unsupported transform path clock.";
    }
    if((long long)ticks.back()-ticks.front()>=INT_MAX-1)return "Transform path time is out of range.";
    LiveChannels span{};
    span.clock.film=film;span.clock.shot=shot;span.clock.fps=fps;
    span.start=ticks.front();span.duration=ticks.back()-ticks.front()+1;
    CDisableUndoScopeGuard undo;
    BipedHost::Source source;
    ScriptMotionHost::Plan plan;
    auto node=plan.include(dag);
    if(!node)return "The transform has a shared, locked or invalid parent chain.";
    for(const auto &entry:plan.nodes)
        if(entry.first->GetFileId()!=shot->GetFileId() || !source.include(entry.first))
            return "The transform has an unsupported parent chain.";
    if(auto error=ScriptSample::inputProblem(shot,source))return error;
    if(!source.prepare(film,shot,span))return "Cannot sample overlapping, layered or unsupported transform logs.";
    ScaledDag::Frame parent;
    if(relative && (!plan.apply(false) || !ScriptMotionHost::world(node->parent,parent)))return "Cannot evaluate the parent transform.";
    std::vector<float> result(size_t(count)*3);
    for(int i=0;i<count;++i){
        source.sample(ticks[i]);
        ScaledDag::Frame world;
        if(!plan.apply(false))return "Cannot evaluate the transform path.";
        if(relative){
            Vector point;
            if(offset){
                matrix3x4_t local,full;
                QuaternionMatrix(node->q,node->p*parent.scale,local);
                ConcatTransforms(parent.rigid,local,full);
                VectorTransform(Vector(offset[0],offset[1],offset[2])*(parent.scale*node->scale),full,point);
            }else VectorTransform(node->p*parent.scale,parent.rigid,point);
            if(!point.IsValid())return "Cannot evaluate the transform path.";
            for(int axis=0;axis<3;++axis)result[size_t(i)*3+axis]=point[axis];
        }else{
            if(!ScriptMotionHost::world(node,world))return "Cannot evaluate the transform path.";
            if(offset){
                Vector point;
                VectorTransform(Vector(offset[0],offset[1],offset[2])*world.scale,world.rigid,point);
                if(!point.IsValid())return "Cannot evaluate the transform path.";
                for(int axis=0;axis<3;++axis)result[size_t(i)*3+axis]=point[axis];
            }else for(int axis=0;axis<3;++axis)result[size_t(i)*3+axis]=world.rigid[axis][3];
        }
    }
    std::copy(result.begin(),result.end(),xyz);
    return nullptr;
}
