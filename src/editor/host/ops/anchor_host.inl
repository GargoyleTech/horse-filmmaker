// Anchored presets. Stored valuePosition/valueOrientation pairs
// are absolute world poses. Convert them to temporary local targets once,
// before blending the original logs. Never write the evaluated DAG.
namespace AnchoredPreset {
static bool finiteMatrix(const matrix3x4_t &m){
    for(int r=0;r<3;++r)for(int c=0;c<4;++c)if(!IsFinite(m[r][c]))return false;
    return true;
}
static bool readPose(const float *values,matrix3x4_t &out,bool sampledLocal=false){
    for(int i=0;i<7;++i)if(!IsFinite(values[i]))return false;
    Quaternion q(values[3],values[4],values[5],values[6]);
    float length=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    if(!IsFinite(length) || length<1.e-10f)return false;
    float scale=1.f/sqrtf(length);
    q.x*=scale;q.y*=scale;q.z*=scale;q.w*=scale;
    if(sampledLocal){
        QuaternionMatrix(q,Vector(values[0],values[1],values[2]),out);
        return finiteMatrix(out);
    }
    // The retail static path (0x3b5f38 and 0x3b464c) goes through RadianEuler.
    RadianEuler angles;QuaternionAngles(q,angles);
    AngleMatrix(angles,Vector(values[0],values[1],values[2]),out);
    return finiteMatrix(out);
}
static bool writePose(const matrix3x4_t &matrix,float *out){
    if(!finiteMatrix(matrix))return false;
    Quaternion q;Vector p;MatrixAngles(matrix,q,p);
    float length=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    if(!p.IsValid() || !IsFinite(length) || length<1.e-10f)return false;
    float scale=1.f/sqrtf(length);
    out[0]=p.x;out[1]=p.y;out[2]=p.z;
    out[3]=q.x*scale;out[4]=q.y*scale;out[5]=q.z*scale;out[6]=q.w*scale;
    return true;
}
struct Node {
    CDmeDag *parent=nullptr;
    CDmeGameModel *model=nullptr;
    matrix3x4_t local,current,target;
    int index=-1;
    bool ready=false;
};
struct Hierarchy {
    void *ctx=nullptr;
    bool (*sample)(void*,void*,float*)=nullptr;
    std::map<CDmeDag*,Node> nodes;
    std::vector<CDmeDag*> order;
    // Include unselected intermediates. A previously visited but incomplete
    // node denotes a cycle. Check before any recursive native world query.
    bool include(CDmeDag *dag,int depth=0){
        if(!dag || depth>=256)return false;
        auto found=nodes.find(dag);
        if(found!=nodes.end())return found->second.ready;
        auto t=dag->GetTransform();
        if(!t || dag->GetOverrideParent(true) || t->GetValue<float>("scale",1.f)!=1.f)return false;
        const auto &q=t->GetOrientation();
        float length=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
        if(!IsFinite(length) || fabsf(length-1.f)>.001f || !t->GetPosition().IsValid())return false;
        auto &node=nodes[dag];
        const auto children=g_pDataModel->GetSymbol("children");
        for(CAttributeReferenceIterator it(dag);it;++it){
            auto parent=it.FilterReference<CDmeDag>(children,false,TD_ALL);
            if(!parent)continue;
            if(node.parent || parent->GetFileId()!=dag->GetFileId())return false;
            node.parent=parent;
        }
        if(sample){
            const auto &p=t->GetPosition();
            float pose[7]={p.x,p.y,p.z,q.x,q.y,q.z,q.w};
            if(!sample(ctx,dag,pose) || !readPose(pose,node.local,true))return false;
        }else{
            dag->GetLocalMatrix(node.local);
            if(!finiteMatrix(node.local))return false;
        }
        node.model=CastElement<CDmeGameModel>(dag);
        if(node.parent){
            if(!include(node.parent,depth+1))return false;
            const auto &base=nodes[node.parent];
            if(!node.model)node.model=base.model;
            ConcatTransforms(base.current,node.local,node.current);
        }else MatrixCopy(node.local,node.current);
        if(!finiteMatrix(node.current))return false;
        node.ready=true;order.push_back(dag);
        return true;
    }
};
}
bool QtDagPose(void *ptr,float *out){
    auto dag=static_cast<CDmeDag*>(ptr);
    AnchoredPreset::Hierarchy tree;
    return out && tree.include(dag) && AnchoredPreset::writePose(tree.nodes[dag].current,out);
}
bool QtAnchorFrame(void *ptr,int count,void *const *dags,void *ctx,bool (*sample)(void*,void*,float*),
                   const float *saved,const float *world,float *out){
    using namespace AnchoredPreset;
    auto anchor=static_cast<CDmeDag*>(ptr);
    if(!dags || !out || count<=0 || count>65536 || (!saved)!=(!world))return false;
    Hierarchy tree;
    tree.ctx=ctx;
    tree.sample=sample;
    if(!tree.include(anchor))return false;
    auto owner=tree.nodes[anchor].model;
    if(!owner)return false;
    std::set<CDmeTransform*> targets;
    for(int i=0;i<count;++i){
        auto dag=static_cast<CDmeDag*>(dags[i]);
        if(!tree.include(dag) || tree.nodes[dag].model!=owner || !targets.insert(dag->GetTransform()).second)return false;
        tree.nodes[dag].index=i;
    }
    if(!saved){
        std::vector<float> capture(7*(count+1));
        if(!writePose(tree.nodes[anchor].current,capture.data()))return false;
        for(int i=0;i<count;++i){
            auto dag=static_cast<CDmeDag*>(dags[i]);
            if(!writePose(tree.nodes[dag].current,capture.data()+7*(i+1)))return false;
        }
        memcpy(out,capture.data(),capture.size()*sizeof(float));
        return true;
    }
    // 0x3b5932: if the anchor isn't selected, prefer its first selected
    // ancestor with a stored control value. Otherwise keep the same anchor.
    if(tree.nodes[anchor].index<0){
        for(auto p=tree.nodes[anchor].parent;p;p=tree.nodes[p].parent){
            int i=tree.nodes[p].index;
            if(i>=0){anchor=p;saved=world+7*i;break;}
        }
    }
    matrix3x4_t captured,inverse,offset,identity;
    if(!readPose(saved,captured))return false;
    MatrixInvert(captured,inverse);
    ConcatTransforms(tree.nodes[anchor].current,inverse,offset);
    if(!finiteMatrix(offset))return false;
    SetIdentityMatrix(identity);
    std::vector<float> result(7*count);
    // 0x3b4500: use the parent's full target world (even if only some
    // descendants are selected), never the partially blended preview.
    for(auto dag:tree.order){
        auto &node=tree.nodes[dag];
        const auto &parent=node.parent?tree.nodes[node.parent].target:identity;
        if(node.index<0){
            ConcatTransforms(parent,node.local,node.target);
            if(!finiteMatrix(node.target))return false;
            continue;
        }
        matrix3x4_t value,goal;
        if(!readPose(world+7*node.index,value))return false;
        ConcatTransforms(offset,value,node.target);
        if(!finiteMatrix(node.target))return false;
        MatrixInvert(parent,inverse);ConcatTransforms(inverse,node.target,goal);
        if(!writePose(goal,result.data()+7*node.index))return false;
    }
    memcpy(out,result.data(),result.size()*sizeof(float));
    return true;
}
bool QtAnchorPose(void *ptr,const float *saved,int count,void *const *dags,const float *world,float *local){
    return saved && world && QtAnchorFrame(ptr,count,dags,nullptr,nullptr,saved,world,local);
}
