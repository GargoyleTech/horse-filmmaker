// The Motion Editor's two sample dialogs use frame-sized intervals, not
// the procedural sliders' filter passes. See CSmoothPresetOperation
// (0x26c050), CJitterPresetOperation (0x26bd40) and 0x1d5310.
namespace QtMotionDialog {
static float weight(int t,const MotionFilter &f){
    int side=t>f.edge[2];
    if(!side && t>=f.edge[1])return 1;
    int outside=f.edge[side?3:0],inside=f.edge[side?2:1];
    if(outside==inside)return 0;
    float u=float(double(t)-outside)/float(double(inside)-outside);
    if(u<=0)return 0;
    if(u>=1)return 1;
    switch(f.falloff[side]){
    case 2:return float(sin(u*(M_PI*.5)));
    case 3:return float(1.-cos(u*(M_PI*.5)));
    case 4:return 3.f*u*u-2.f*u*u*u;
    default:return u;
    }
}
static float noise(CUniformRandomStream &rng,float amount,float*){
    return rng.RandomFloat(-amount,amount);
}
static Vector noise(CUniformRandomStream &rng,float amount,Vector*){
    Vector v;
    for(int i=0;i<3;++i)v[i]=rng.RandomFloat(-amount,amount);
    return v;
}
static Quaternion noise(CUniformRandomStream &rng,float amount,Quaternion*){
    QAngle a;
    for(int i=0;i<3;++i)a[i]=rng.RandomFloat(-amount,amount);
    Quaternion q;AngleQuaternion(a,q);return q;
}
template<class T> static T add(const T &orig,const T &a,const T &b,float t,float gain){
    return orig+(b*t+a*(1.f-t))*gain;
}
static Quaternion add(const Quaternion &orig,const Quaternion &a,const Quaternion &b,float t,float gain){
    Quaternion q,scaled,result;
    QuaternionSlerp(a,b,t,q);QuaternionNormalize(q);
    QuaternionScale(q,gain,scaled);QuaternionMult(scaled,orig,result);return result;
}
static void insertEdges(CDmeLogLayer *work,const TimeSelection_t &ts,int &first,int &last){
    first=0;
    if(ts[0]!=DMETIME_MINTIME){
        first=work->InsertKeyAtTime(ts[0],0);
        work->InsertKeyAtTime(ts[1],0);
    }
    if(ts[3]!=DMETIME_MAXTIME){
        work->InsertKeyAtTime(ts[2],0);
        last=work->InsertKeyAtTime(ts[3],0);
    }else last=work->GetKeyCount()-1;
}
template<class T> static bool run(const QtLog &log,CDmeLog *owner,CDmeLogLayer *live,
        const MotionFilter &f,bool jitter,LogComponents_t components,
        void *ctx,void (*send)(void*,const PoseKey&)){
    int n=live->GetKeyCount();
    if(!jitter && n<2)return true;
    double interval,offset;
    if(!QtMotionResampling::gridTiming(log,3,interval,offset))return false;
    TimeSelection_t ts;
    for(int i=0;i<4;++i)ts[i]=DmeTime_t(f.edge[i]);
    auto start=ts[0],end=ts[3];
    if(n){
        if(start==DMETIME_MINTIME || (!jitter && start<live->GetKeyTime(0)))start=live->GetKeyTime(0);
        if(end==DMETIME_MAXTIME || (!jitter && end>live->GetKeyTime(n-1)))end=live->GetKeyTime(n-1);
    }else{
        if(live->IsUsingCurveTypes())return false;
        if(start==DMETIME_MINTIME)start=DmeTime_t(f.frame);
        if(end==DMETIME_MAXTIME)end=DmeTime_t(f.interval);
    }
    if(start>=end)return true;
    CDisableUndoScopeGuard scope;
    auto work=static_cast<CDmeTypedLogLayer<T>*>(CreateLayer<T>(nullptr));
    if(!work)return false;
    struct Cleanup {CDmeLogLayer *p;~Cleanup(){g_pDataModel->DestroyElement(p->GetHandle());}} cleanup{work};
    work->SetOwnerLog(owner);work->CopyLayer(live);
    int first,last;
    if(jitter)work->AddKeyIfEmpty(start,nullptr);
    else insertEdges(work,ts,first,last);
    if(!QtMotionResampling::resample(work,interval,offset,jitter,start,end,&first,&last))return false;
    if(jitter){
        // A single seed per channel keeps amplitude changes on the same
        // path. Sampling controls the distance between random targets.
        insertEdges(work,ts,first,last);
        CUniformRandomStream rng;rng.SetSeed(f.seed);
        float amplitude=f.scale*(owner->GetDataType()==AT_FLOAT?.1f:10.f);
        T target=noise(rng,amplitude,(T*)nullptr),previous=target;
        int phase=0;
        for(int i=first+1;i<last;++i){
            if(!phase){previous=target;target=noise(rng,amplitude,(T*)nullptr);}
            float u=float(phase)/f.iterations;
            float w=weight(work->GetKeyTime(i).GetTenthsOfMS(),f);
            T orig=work->GetKeyValue(i);
            T value=add(orig,previous,target,3.f*u*u-2.f*u*u*u,w);
            work->SetKeyValue(i,MaskValue(value,orig,components));
            phase=(phase+1)%f.iterations;
        }
        return QtMotionReduction::reduce<T>(owner,work,ctx,send);
    }
    work->GaussianFilter(first,last,f.iterations,ts,f.scale,components);
    for(int i=0;i<work->GetKeyCount();++i){
        auto v=work->GetKeyValue(i);
        if(!QtLayerHost::ValidSample(v))return false;
        PoseKey k={};
        k.tick=work->GetKeyTime(i).GetTenthsOfMS();
        memcpy(k.v,&v,sizeof(T));
        if(work->IsUsingCurveTypes())k.curve=work->GetKeyCurveType(i);
        send(ctx,k);
    }
    return true;
}
}
bool QtDialogFilterMotion(const QtLog &log,const MotionFilter &f,bool jitter,int width,int mask,
        void *ctx,void (*send)(void*,const PoseKey&)){
    if(!log.layer || !send || log.layerCount<1 || !(f.scale>0 && f.scale<=1) ||
       f.iterations<1 || f.iterations>99 || !QtMotionClock::validRange(f.edge))return false;
    auto layer=static_cast<CDmeLogLayer*>(log.layer);
    auto owner=layer->GetOwnerLog();
    if(!owner || owner->GetNumLayers()!=log.layerCount || owner->GetLayer(log.layerCount-1)!=layer)return false;
    auto components=static_cast<LogComponents_t>(mask&7);
    if(width==1 && owner->GetDataType()==AT_FLOAT)return QtMotionDialog::run<float>(log,owner,layer,f,jitter,components,ctx,send);
    if(width==3 && owner->GetDataType()==AT_VECTOR3)return QtMotionDialog::run<Vector>(log,owner,layer,f,jitter,components,ctx,send);
    if(width==4 && owner->GetDataType()==AT_QUATERNION)return QtMotionDialog::run<Quaternion>(log,owner,layer,f,jitter,components,ctx,send);
    return false;
}

