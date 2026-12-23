// CDmeDag provides a rigid transform. Keep uniform scale separate so
// MatrixInvert and quaternion conversions still see orthonormal axes.
namespace ScaledDag {
struct Frame {
    matrix3x4_t rigid;
    float scale;
    Frame():scale(1.f){SetIdentityMatrix(rigid);}
    void matrix(matrix3x4_t &out)const{
        MatrixCopy(rigid,out);
        for(int i=0;i<3;++i)for(int j=0;j<3;++j)out[i][j]*=scale;
    }
};
static Frame sample(const CDmeDag *dag,Frame *basis=nullptr,int depth=0){
    Frame out;
    if(!dag || depth>=256)return out;
    bool p=false,r=false;
    auto lock=dag->GetOverrideParent(p,r);
    Frame base;
    if(lock && p && r)base=sample(lock,nullptr,depth+1);
    else base=sample(dag->GetParent(),nullptr,depth+1);
    matrix3x4_t local;dag->GetLocalMatrix(local);
    for(int i=0;i<3;++i)local[i][3]*=base.scale;
    if(lock && p!=r){
        auto other=sample(lock,nullptr,depth+1);
        if(r){
            for(int i=0;i<3;++i)for(int j=0;j<3;++j)base.rigid[i][j]=other.rigid[i][j];
        }else{
            // Position-only locks use world offsets, regardless of rotation.
            Vector offset=dag->GetTransform()->GetPosition(),rotated;
            VectorRotate(offset,base.rigid,rotated);
            for(int i=0;i<3;++i)base.rigid[i][3]=other.rigid[i][3]+offset[i]-rotated[i]*base.scale;
        }
    }
    if(basis)*basis=base;
    ConcatTransforms(base.rigid,local,out.rigid);
    auto t=dag->GetTransform();
    out.scale=base.scale*(t?t->GetValue<float>("scale",1.f):1.f);
    return out;
}
}
