// Advance root movement in the order used by the retail sequence sampler.
// The caller owns the clock and aligns these raw samples to the playhead.
static bool SequenceAdvanceRoot(CStudioHdr &hdr,const SequenceMix &mix,float *ctl,
                                const float *cycles,SequenceRootState &state,BonePose &out){
    if(!ctl || !cycles || mix.index[0]<0 || mix.index[0]>=hdr.GetNumSeq() ||
       !IsFinite(cycles[0]) || cycles[0]<0 || cycles[0]<state.previous[0])return false;
    auto next=state;
    Vector delta(0,0,0);
    QAngle angles(0,0,0);
    Studio_SeqMovement(&hdr,mix.index[0],state.previous[0],cycles[0],ctl,delta,angles);
    if(!delta.IsValid() || !angles.IsValid())return false;
    Quaternion rotation;
    AngleQuaternion(RadianEuler(angles),rotation);
    next.previous[0]=cycles[0];
    for(int i=1;i<4;++i){
        if(mix.index[i]<0 || mix.index[i]>=hdr.GetNumSeq() || cycles[i]<0)continue;
        if(!IsFinite(cycles[i]) || cycles[i]<state.previous[i] || !IsFinite(mix.weight[i]))return false;
        Vector layerDelta(0,0,0);
        QAngle layerAngles(0,0,0);
        if(Studio_SeqMovement(&hdr,mix.index[i],state.previous[i],cycles[i],ctl,layerDelta,layerAngles)){
            if(!layerDelta.IsValid() || !layerAngles.IsValid())return false;
            float weight=clamp(mix.weight[i],0.f,1.f);
            delta=delta+(layerDelta-delta)*weight;
            Quaternion layerRotation,blended;
            AngleQuaternion(RadianEuler(layerAngles),layerRotation);
            QuaternionSlerp(rotation,layerRotation,weight,blended);
            rotation=blended;
        }
        next.previous[i]=cycles[i];
    }
    if(!delta.IsValid() || !rotation.IsValid())return false;
    auto &p=next.accumulated;
    Quaternion prior(p.qx,p.qy,p.qz,p.qw);
    if(!prior.IsValid() || QuaternionDotProduct(prior,prior)<.0001f)return false;
    // Identity increments leave the pose bit-for-bit intact.
    if(delta.x || delta.y || delta.z || rotation.x || rotation.y || rotation.z || rotation.w!=1.f){
        matrix3x4_t basis;
        QuaternionMatrix(prior,basis);
        Vector world;
        VectorRotate(delta,basis,world);
        Quaternion result;
        QuaternionMult(rotation,prior,result);
        if(!world.IsValid() || !result.IsValid())return false;
        p.x+=world.x;p.y+=world.y;p.z+=world.z;
        p.qx=result.x;p.qy=result.y;p.qz=result.z;p.qw=result.w;
    }
    if(!IsFinite(p.x) || !IsFinite(p.y) || !IsFinite(p.z))return false;
    state=next;
    out.x=p.x;out.y=p.y;out.z=p.z;
    out.qx=p.qx;out.qy=p.qy;out.qz=p.qz;out.qw=p.qw;
    return true;
}
