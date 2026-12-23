// Match CDmAnimUtils::GetDagPositionOrienation and the script manager's
// GetRotation. Average in world space before changing coordinate systems.
bool QtScriptSelectionPose(void **dags,int count,int space,void *reference,float *values){
    if(!values || count<0 || (count && !dags) || space<0 || space>3)return false;
    Vector sum=vec3_origin;
    CUtlVector<Quaternion> rotations;
    rotations.EnsureCapacity(count);
    CDmeDag *primary=nullptr;
    for(int i=0;i<count;++i){
        auto dag=static_cast<CDmeDag*>(dags[i]);
        if(!dag)continue;
        if(!dag->GetTransform())return false;
        auto world=ScaledDag::sample(dag);
        Vector point;
        Quaternion rotation;
        MatrixAngles(world.rigid,rotation,point);
        if(!point.IsValid() || !rotation.IsValid())return false;
        sum+=point;
        rotations.AddToTail(rotation);
        primary=dag;
    }
    if(!primary){
        for(int i=0;i<6;++i)values[i]=0.f;
        return true;
    }

    Vector position=sum/float(rotations.Count());
    Quaternion orientation;
    QuaternionAverageExponential(orientation,rotations.Count(),rotations.Base());
    // The last selected DAG defines parent and object space.
    const CDmeDag *basis=nullptr;
    if(space==1)basis=primary->GetParent();
    else if(space==2)basis=primary;
    else if(space==3)basis=static_cast<CDmeDag*>(reference);
    if(basis){
        if(!basis->GetTransform())return false;
        auto frame=ScaledDag::sample(basis);
        if(!IsFinite(frame.scale) || fabs(frame.scale)<.000001f)return false;
        matrix3x4_t inverse;
        MatrixInvert(frame.rigid,inverse);
        Vector local;
        VectorTransform(position,inverse,local);
        position=local/frame.scale;

        // Retail re-expresses the rotation axis while preserving the angle.
        float angle;
        Vector worldAxis,localAxis;
        QuaternionAxisAngle(orientation,worldAxis,angle);
        VectorRotate(worldAxis,inverse,localAxis);
        AxisAngleQuaternion(localAxis,angle,orientation);
    }
    RadianEuler angles(orientation);
    if(!position.IsValid() || !angles.IsValid())return false;
    for(int i=0;i<3;++i){
        values[i]=position[i];
        values[i+3]=RAD2DEG(angles[i]);
    }
    return true;
}
