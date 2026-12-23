// Reproduce a script's ordered edits against a private hierarchy. In particular,
// a child parked in world space must keep its old animation while its parent
// changes. The live DME child arrays are only changed by the final undo command.
namespace ScriptMotionHost {
using ScaledDag::Frame;
struct Node {
    CDmeTransform *transform=nullptr;
    Node *original=nullptr,*parent=nullptr;
    float scale=1;
    Vector p;
    Quaternion q,previous;
    int write=0;
    bool ready=false;
    bool reset(){
        parent=original;
        p=transform->GetPosition();
        q=transform->GetOrientation();
        float len=QuaternionNormalize(q);
        return p.IsValid() && q.IsValid() && IsFinite(len) && fabsf(len-1)<.001f;
    }
};
static bool world(Node *node,Frame &result,int depth=0){
    if(!node){result=Frame();return true;}
    if(depth>=256)return false;
    Frame base;
    if(!world(node->parent,base,depth+1))return false;
    matrix3x4_t local;
    QuaternionMatrix(node->q,node->p*base.scale,local);
    ConcatTransforms(base.rigid,local,result.rigid);
    result.scale=base.scale*node->scale;
    return AnchoredPreset::finiteMatrix(result.rigid) && IsFinite(result.scale) && fabsf(result.scale)>1e-6f;
}
struct Step {
    const ScriptMotion *op=nullptr;
    Node *node=nullptr,*reference=nullptr;
    Vector target;
    Quaternion rotation;
    bool reparent(){
        if(node->parent==reference)return true;
        int depth=0;
        for(auto p=reference;p;p=p->parent)if(p==node || ++depth>=256)return false;
        if(op->maintain){
            Frame before,after;
            if(!world(node,before) || !world(reference,after))return false;
            matrix3x4_t inverse,local;
            MatrixInvert(after.rigid,inverse);
            ConcatTransforms(inverse,before.rigid,local);
            MatrixAngles(local,node->q,node->p);
            node->p/=after.scale;
            node->write|=3;
        }
        node->parent=reference;
        return true;
    }

    // CDmAnimUtils::TransformDagNodes computes a local point, a relative
    // rotation axis and an absolute rotation matrix with distinct rules.
    // Keep the source's multiplication order even for reference space.
    bool capture(){
        if(op->captured){
            target.Init(op->local[0],op->local[1],op->local[2]);
            rotation.Init(op->local[3],op->local[4],op->local[5],op->local[6]);
            return true;
        }
        Frame basis;
        if(op->space==2){
            QuaternionMatrix(node->q,node->p,basis.rigid);
            basis.scale=node->scale;
        }else if(op->space!=1){
            Frame parent;
            if(!world(node->parent,parent))return false;
            MatrixInvert(parent.rigid,basis.rigid);
            basis.scale=1.f/parent.scale;
        }
        Frame ref;
        if(op->space==3 && !world(reference,ref))return false;
        Vector v(op->xyz[0],op->xyz[1],op->xyz[2]);
        if(!v.IsValid())return false;
        target=node->p;
        rotation=node->q;
        if(op->kind==0){
            Vector point;
            VectorTransform(v*ref.scale,ref.rigid,point);
            Vector local;
            if(op->relative && op->space!=2)VectorRotate(point*basis.scale,basis.rigid,local);
            else VectorTransform(point*basis.scale,basis.rigid,local);
            if(op->relative)target+=local;
            else target=local;
            if(op->offset)target-=node->p;
        }else{
            Quaternion input(RadianEuler(DEG2RAD(v.x),DEG2RAD(v.y),DEG2RAD(v.z)));
            if(op->relative){
                Vector axis,rotated,local;
                float angle;
                QuaternionAxisAngle(input,axis,angle);
                VectorRotate(axis,ref.rigid,rotated);
                VectorRotate(rotated,basis.rigid,local);
                Quaternion delta;
                AxisAngleQuaternion(local,angle,delta);
                QuaternionMult(delta,node->q,rotation);
            }else{
                matrix3x4_t initial,rotated,local;
                QuaternionMatrix(input,initial);
                ConcatTransforms(initial,ref.rigid,rotated);
                ConcatTransforms(rotated,basis.rigid,local);
                MatrixQuaternion(local,rotation);
            }
            if(op->offset){
                Quaternion inverse,delta;
                QuaternionInvert(node->q,inverse);
                QuaternionMult(rotation,inverse,delta);
                rotation=delta;
            }
        }
        return true;
    }
    bool apply(bool atHead){
        if(op->kind==2){
            if(!reparent())return false;
        }else{
            if(atHead && !capture())return false;
            // RecordChannels records both transform channels. A zero relative
            // Move is how transfer_motion_to_children holds the whole pivot.
            // Offset mode instead adds the playhead delta to every old key.
            if(!op->offset){
                node->p=target;node->q=rotation;
                node->write|=3;
            }else if(op->kind==0){
                node->p+=target;
                node->write|=1;
            }else{
                Quaternion result;
                QuaternionMult(rotation,node->q,result);
                node->q=result;
                node->write|=2;
            }
        }
        return node->p.IsValid() && node->q.IsValid() && QuaternionNormalize(node->q)>1e-6f;
    }
};
struct Plan {
    std::map<CDmeDag*,Node> nodes;
    std::vector<Step> steps;
    std::set<CDmeTransform*> transforms;

    Node *include(CDmeDag *dag,int depth=0){
        if(!dag || depth>=256)return nullptr;
        auto found=nodes.find(dag);
        if(found!=nodes.end())return found->second.ready?&found->second:nullptr;
        auto t=dag->GetTransform();
        if(!t || dag->GetOverrideParent(true) || !transforms.insert(t).second)return nullptr;
        Node &n=nodes[dag];
        n.transform=t;
        n.scale=t->GetValue<float>("scale",1.f);
        if(!IsFinite(n.scale) || fabsf(n.scale)<1e-6f)return nullptr;
        const auto children=g_pDataModel->GetSymbol("children");
        for(CAttributeReferenceIterator it(dag);it;++it){
            auto parent=it.FilterReference<CDmeDag>(children,false,TD_ALL);
            if(!parent)continue;
            if(n.original || parent->GetFileId()!=dag->GetFileId())return nullptr;
            n.original=include(parent,depth+1);
            if(!n.original)return nullptr;
        }
        if(!n.reset())return nullptr;
        n.ready=true;
        return &n;
    }
    bool build(const ScriptMotion *ops,int count,CDmeDag *scene){
        if(!ops || count<1 || count>65536)return false;
        steps.resize(count);
        for(int i=0;i<count;++i){
            auto &o=ops[i];auto &step=steps[i];
            auto dag=static_cast<CDmeDag*>(o.dag);
            if(!dag || dag==scene || o.kind<0 || o.kind>2 || o.space<0 || o.space>3)return false;
            step.op=&o;
            step.node=include(dag);
            if(!step.node)return false;
            auto ref=static_cast<CDmeDag*>(o.reference);
            if(o.kind==2 && !ref)ref=scene;
            if(ref && (o.kind==2 || o.space==3)){
                step.reference=include(ref);
                if(!step.reference || ref->GetFileId()!=dag->GetFileId())return false;
            }
        }
        return true;
    }
    bool apply(bool atHead){
        for(auto &entry:nodes)if(!entry.second.reset())return false;
        for(auto &step:steps)if(!step.apply(atHead))return false;
        return true;
    }
};
}

// Pending scripts can query GetPosition/GetRotation before any edits commit.
// As in QtScriptSelectionPose, average in world space, then use the last DAG
// as the basis for parent/object queries.
// Freeze each target or offset in the hierarchy as it stood when Python
// issued the command. A later script seek must not change earlier edits.
bool QtCaptureScriptMotion(ScriptMotion *ops,int count){
    if(!ops || count<1)return false;
    auto &edit=ops[count-1];
    if(edit.kind==2)return true;
    ScriptMotionHost::Plan plan;
    if(!plan.build(ops,count,nullptr) || !plan.apply(true))return false;
    const auto &step=plan.steps.back();
    for(int i=0;i<3;++i)edit.local[i]=step.target[i];
    for(int i=0;i<4;++i)edit.local[i+3]=step.rotation[i];
    edit.captured=true;
    return true;
}

bool QtScriptMotionPose(const ScriptMotion *ops,int count,void **dags,int n,int space,void *reference,float *values){
    if(!count)return QtScriptSelectionPose(dags,n,space,reference,values);
    if(!values || n<0 || (n && !dags) || space<0 || space>3)return false;
    ScriptMotionHost::Plan plan;
    if(!plan.build(ops,count,nullptr) || !plan.apply(true))return false;
    Vector sum=vec3_origin;
    CUtlVector<Quaternion> rotations;
    ScriptMotionHost::Node *primary=nullptr;
    for(int i=0;i<n;++i)if(dags[i]){
        primary=plan.include(static_cast<CDmeDag*>(dags[i]));
        ScaledDag::Frame frame;
        if(!primary || !ScriptMotionHost::world(primary,frame))return false;
        Vector p;Quaternion q;
        MatrixAngles(frame.rigid,q,p);
        sum+=p;
        rotations.AddToTail(q);
    }
    if(!primary){for(int i=0;i<6;++i)values[i]=0;return true;}
    Quaternion q;QuaternionAverageExponential(q,rotations.Count(),rotations.Base());
    Vector p=sum/float(rotations.Count());
    ScriptMotionHost::Node *basis=nullptr;
    if(space==1)basis=primary->parent;
    if(space==2)basis=primary;
    if(space==3 && reference){
        basis=plan.include(static_cast<CDmeDag*>(reference));
        if(!basis)return false;
    }
    if(basis){
        ScaledDag::Frame frame;
        if(!ScriptMotionHost::world(basis,frame))return false;
        matrix3x4_t inverse;
        MatrixInvert(frame.rigid,inverse);
        Vector local,axis,localAxis;
        VectorTransform(p,inverse,local);
        p=local/frame.scale;
        float angle;
        QuaternionAxisAngle(q,axis,angle);
        VectorRotate(axis,inverse,localAxis);
        AxisAngleQuaternion(localAxis,angle,q);
    }
    RadianEuler angles(q);
    if(!p.IsValid() || !angles.IsValid())return false;
    for(int i=0;i<3;++i){values[i]=p[i];values[i+3]=RAD2DEG(angles[i]);}
    return true;
}

bool QtScriptMotion(void *filmPtr,void *shotPtr,double fps,int frame,const ScriptMotion *ops,int count,
                    void *ctx,void (*send)(void*,void*,int,const PoseKey&)){
    auto film=static_cast<CDmeFilmClip*>(filmPtr),shot=static_cast<CDmeFilmClip*>(shotPtr);
    if(!film || !shot || !send || !(fps>0 && fps<=10000) || shot->GetFileId()!=film->GetFileId() ||
       !(film->GetTimeScale()>0 && shot->GetTimeScale()>0))return false;
    auto scene=shot->GetScene(false);
    ScriptMotionHost::Plan plan;
    if(!scene || !plan.build(ops,count,scene))return false;
    LiveChannels span{};
    span.clock.film=film;span.clock.shot=shot;span.clock.fps=fps;
    span.start=shot->ToChildMediaTime(shot->GetStartTime(),false).GetTenthsOfMS();
    int end=shot->ToChildMediaTime(shot->GetEndTime(),false).GetTenthsOfMS();
    if(end<=span.start || (long long)end-span.start>INT_MAX)return false;
    span.duration=end-span.start;
    double dt=frame*10000./fps;
    if(dt<INT_MIN || dt>INT_MAX)return false;
    auto time=film->GetStartTime()+DmeTime_t(int(std::llround(dt)));
    int head=FilmToShotTime(film,shot,time).GetTenthsOfMS();
    head=(std::max)(span.start,(std::min)(end-1,head));

    CDisableUndoScopeGuard undo;
    BipedHost::Source source;
    for(const auto &entry:plan.nodes){
        auto dag=entry.first;
        if(dag->GetFileId()!=shot->GetFileId() || !source.include(dag))return false;
    }
    // The direct transform sampler does not evaluate constraints, layered
    // logs or animated scale. Reject those before offering any replacement.
    if(ScriptSample::inputProblem(shot,source) || !source.prepare(film,shot,span))return false;
    source.sample(head);
    if(!plan.apply(true))return false;
    source.times.insert(end-1);
    source.times.insert(head);
    for(int i=0;i<count;++i)if(ops[i].captured && ops[i].mediaTick>=span.start && ops[i].mediaTick<end)
        source.times.insert(ops[i].mediaTick);
    for(int tick:source.times){
        source.sample(tick);
        if(!plan.apply(false))return false;
        for(auto &entry:plan.nodes){
            auto &node=entry.second;
            if(node.write&1){
                const auto &p=node.p;
                send(ctx,entry.first,0,{tick,{p.x,p.y,p.z,0}});
            }
            if(node.write&2){
                Quaternion q;
                if(tick==span.start)q=node.q;
                else QuaternionAlign(node.previous,node.q,q);
                send(ctx,entry.first,1,{tick,{q.x,q.y,q.z,q.w}});
                node.previous=q;
            }
        }
    }
    return true;
}
