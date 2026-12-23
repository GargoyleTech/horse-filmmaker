// CQMotionEditorView, Resample Logs (0x17f7e0 / 0x181020).
// Work on an unregistered copy with the same native evaluator and defaults.
namespace QtMotionResampling {
static const int maxSamples=2500000;
// Timeline cleanup can also resample discrete, color, matrix and time logs.
template<class T> static bool validGridValue(const T &){return true;}
static bool validGridValue(float v){return QtLayerHost::ValidSample(v);}
static bool validGridValue(const Vector &v){return QtLayerHost::ValidSample(v);}
static bool validGridValue(const Quaternion &q){return QtLayerHost::ValidSample(q);}
static bool validGridValue(const Vector2D &v){return IsFinite(v.x) && IsFinite(v.y);}
static bool validGridValue(const Vector4D &v){return IsFinite(v.x) && IsFinite(v.y) && IsFinite(v.z) && IsFinite(v.w);}
static bool validGridValue(const QAngle &v){return IsFinite(v.x) && IsFinite(v.y) && IsFinite(v.z);}
static bool validGridValue(const VMatrix &v){
    for(int i=0;i<4;++i)for(int j=0;j<4;++j)if(!IsFinite(v[i][j]))return false;
    return true;
}

// movieobjects_float_resample.asm and the corresponding vector/quaternion
// routines. The grid is in seconds and aligned to movie zero. Snap each
// sample independently to native ticks and clamp the two ends to the
// requested range. Preserve raw values and interpolation words outside it.
template<class T> static bool resample(CDmeTypedLogLayer<T> *work,double interval,double offset,
        bool force,DmeTime_t begin,DmeTime_t end,int *first,int *last){
    if(first)*first=0;
    if(last)*last=-1;
    if(!work || !(interval>=.0001) || !std::isfinite(interval) || !std::isfinite(offset))return false;
    int n=work->GetKeyCount();
    if(!n && (!force || work->IsUsingCurveTypes()))return !force;
    if(begin==DMETIME_MINTIME || begin==DMETIME_INVALID){
        if(force)return false;
        begin=work->GetKeyTime(0);
    }
    if(end==DMETIME_MAXTIME || end==DMETIME_INVALID){
        if(force)return false;
        end=work->GetKeyTime(n-1);
    }
    if(begin>end || begin<=DMETIME_MINTIME || end>=DMETIME_MAXTIME)return false;
    double rate=1./interval;
    double lo=std::floor((begin.GetSeconds()-offset)*rate);
    double hi=std::ceil((end.GetSeconds()-offset)*rate);
    if(!(lo>-INT_MAX && hi<INT_MAX && hi>=lo))return false;
    int a=int(lo),b=int(hi);
    auto grid=[&](int i){
        double sec=offset+double(i)*interval;
        // Clamp before conversion too, so a grid point just outside the
        // supported clock cannot overflow on its way to the endpoint.
        if(sec*10000.<=begin.GetTenthsOfMS())return begin;
        if(sec*10000.>=end.GetTenthsOfMS())return end;
        return DmeTime_t(sec);
    };
    if(begin!=end){
        if(grid(a+1)<=begin)++a;
        if(grid(b-1)>=end)--b;
    }else b=a;
    if(b<a || static_cast<long long>(b)-a>=maxSamples)return false;
    struct Key {DmeTime_t time;T value;int type;};
    std::vector<Key> keys;
    keys.reserve(b-a+1);
    auto keep=[&](int i){
        keys.push_back({work->GetKeyTime(i),work->GetKeyValue(i),
            work->IsUsingCurveTypes()?work->GetKeyCurveType(i):0});
    };
    int pos=0;
    while(pos<n && work->GetKeyTime(pos)<begin)keep(pos++);
    if(first)*first=int(keys.size());
    for(int i=a;i<=b;++i){
        DmeTime_t t=grid(i);
        if(!keys.empty() && t==keys.back().time)continue;
        T value=work->GetValue(t);
        if(!validGridValue(value))return false;
        keys.push_back({t,value,0});
    }
    if(last)*last=int(keys.size())-1;
    while(pos<n && work->GetKeyTime(pos)<=end)++pos;
    while(pos<n)keep(pos++);
    work->ClearKeys();
    for(const auto &k:keys)work->SetKey(k.time,k.value,k.type,false);
    return work->GetKeyCount()==int(keys.size());
}

static bool gridTiming(const QtLog &log,int option,double &interval,double &offset){
    if(!(log.fps>=1 && log.fps<=10000))return false;
    DmeFramerate_t rate(static_cast<float>(log.fps));
    // Keep the native rational denominator, including NTSC's 10010.
    if(option==1)rate*=4;
    else if(option==2)rate*=2;
    else if(option>=4)rate/=option-2;
    interval=rate.GetSecondsPerFrame();
    int zero=0;
    auto shot=static_cast<CDmeFilmClip*>(log.shot);
    CDmeClip *clips[]={static_cast<CDmeFilmClip*>(log.film),shot,
                       static_cast<CDmeChannelsClip*>(log.clip)};
    for(auto clip:clips){
        if(log.movieLevel && clip==shot && shot)continue;
        if(!clip || !clip->GetTimeFrame() || !QtMotionClock::convert(clip,zero,false))return false;
        interval*=clip->GetTimeScale();
    }
    offset=DmeTime_t(zero).GetSeconds();
    return true;
}

// Sampling at bookmarks inserts the next key before deleting intermediate
// keys. This order matters when neighboring keys affect the interpolator.
template<class T> static bool atBookmarks(CDmeTypedLogLayer<T> *work,const int *marks,int count){
    int previous=-1;
    for(int i=0;i<count;++i){
        int t=marks[i];
        if(!QtMotionClock::finiteTick(t) || (i && t<marks[i-1]))return false;
        if(i && t==marks[i-1])continue;
        int index=work->InsertKeyAtTime(DmeTime_t(t),0);
        if(index<0 || index>=work->GetKeyCount() || index<=previous)return false;
        if(previous>=0 && index>previous+1){
            work->RemoveKey(previous+1,index-previous-1);
            index=previous+1;
        }
        previous=index;
    }
    return true;
}
template<class T> static bool run(const QtLog &log,CDmeLog *owner,CDmeLogLayer *live,int option,
        const int *marks,int count,void *ctx,void (*send)(void*,const PoseKey&)){
    if(!live->GetKeyCount())return true;
    CDisableUndoScopeGuard scope;
    auto work=static_cast<CDmeTypedLogLayer<T>*>(CreateLayer<T>(nullptr));
    if(!work)return false;
    struct Scratch {CDmeLogLayer *p;~Scratch(){g_pDataModel->DestroyElement(p->GetHandle());}} cleanup{work};
    work->SetOwnerLog(owner);
    work->CopyLayer(live);
    if(option==0){
        if(!atBookmarks(work,marks,count))return false;
    }else{
        double interval,offset;
        if(!gridTiming(log,option,interval,offset) ||
           !resample(work,interval,offset,false,DMETIME_MINTIME,DMETIME_MAXTIME,nullptr,nullptr))return false;
        // The native reducer can produce a layer without curve words.
        // Read the surviving raw values from this resampled layer.
        return QtMotionReduction::reduce<T>(owner,work,ctx,send);
    }
    int n=work->GetKeyCount();
    if(n<1)return false;
    std::vector<PoseKey> result;
    result.reserve(n);
    for(int i=0;i<n;++i){
        PoseKey k={};
        k.tick=work->GetKeyTime(i).GetTenthsOfMS();
        if(!QtMotionClock::finiteTick(k.tick) || (i && result.back().tick>=k.tick))return false;
        T v=work->GetKeyValue(i);
        if(!QtLayerHost::ValidSample(v))return false;
        memcpy(k.v,&v,sizeof(T));
        if(work->IsUsingCurveTypes())k.curve=work->GetKeyCurveType(i);
        result.push_back(k);
    }
    for(const auto &key:result)send(ctx,key);
    return true;
}
}

// Both retail menu actions operate independently of the green selection.
// This editor exposes the editable top layer and leaves lower takes intact.
bool QtMotionResample(const QtLog &log,int width,int option,const int *localEdges,const int *localMarks,
        int count,void *ctx,void (*send)(void*,const PoseKey&)){
    (void)localEdges;
    if(!log.layer || !send || option<0 || option>6 || count<0 ||
       (!option && (count>QtMotionResampling::maxSamples || (count && !localMarks))))return false;
    auto layer=static_cast<CDmeLogLayer*>(log.layer);
    auto owner=layer->GetOwnerLog();
    if(!owner || owner->GetNumLayers()!=log.layerCount || log.layerCount<1 ||
       owner->GetLayer(log.layerCount-1)!=layer)return false;
    if(width==1 && owner->GetDataType()==AT_FLOAT)
        return QtMotionResampling::run<float>(log,owner,layer,option,localMarks,count,ctx,send);
    if(width==3 && owner->GetDataType()==AT_VECTOR3)
        return QtMotionResampling::run<Vector>(log,owner,layer,option,localMarks,count,ctx,send);
    if(width==4 && owner->GetDataType()==AT_QUATERNION)
        return QtMotionResampling::run<Quaternion>(log,owner,layer,option,localMarks,count,ctx,send);
    return false;
}
