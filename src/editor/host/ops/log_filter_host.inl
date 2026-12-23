// Element Viewer Filter Log (ApplyLogFilter_13e6f0). Work on one detached
// layer at a time. The Qt half commits the selected layers in one undo step.
namespace QtLogFilter {
using Receiver=void (*)(void*,int,const int*,const void*,const int*);
using Match=bool (*)(void*,int,const void*,const void*,int,const int*);
constexpr int maxKeys=2500000;

// GenerateRotationLog uses the greatest signed rate for its step. If the
// fastest phase is backwards, reverse both axis and rates to preserve the
// rotation and keep the sample grid positive and dense enough.
static int Rotation(const QtRotationPlan &plan,CDmeQuaternionLogLayer *layer){
    Vector axis(plan.axis[0],plan.axis[1],plan.axis[2]);
    if(!axis.IsValid() || !IsFinite(axis.LengthSqr()) || axis.LengthSqr()<1.e-16f)return -1;
    VectorNormalize(axis);
    DmeTime_t t[4];float r[4],peak=0;
    for(int i=0;i<4;++i){
        if(!IsFinite(plan.seconds[i]) || fabsf(plan.seconds[i])>214748.f || !IsFinite(plan.speed[i]))return -1;
        t[i]=DmeTime_t(plan.seconds[i]);r[i]=plan.speed[i];
        if(i && t[i]<t[i-1])return -1;
        if(fabsf(r[i])>fabsf(peak))peak=r[i];
    }
    if(t[0]>=t[3])return -1;
    if(peak<0){axis*=-1.f;for(float &speed:r)speed=-speed;}
    float seconds=peak!=0?.125f/fabsf(peak):t[3].GetSeconds()-t[0].GetSeconds();
    if(!IsFinite(seconds) || seconds>214748.f)return -1;
    int step=DmeTime_t(seconds).GetTenthsOfMS();
    long long first=t[0].GetTenthsOfMS(),last=t[3].GetTenthsOfMS();
    if(step<=0 || last+step>=INT_MAX || last-first>INT_MAX)return -1;
    auto samples=1+(last-first)/step;
    if(samples<2 || samples>maxKeys)return -1;
    if(layer){
        if(layer->GetKeyCount()>maxKeys-samples)return -1;
        GenerateRotationLog(layer,axis,t,r);
    }
    return int(samples);
}

template<class T> static int Apply(CDmeTypedLogLayer<T> *source,float fps,int radius,
                                  void *ctx,Receiver send,Match matches,const QtRotationPlan *spin=nullptr){
    const int count=source->GetKeyCount();
    if(!count)return 0;
    if(count<0 || count>maxKeys)return -1;
    auto owner=CastElement<CDmeTypedLog<T>>(source->GetOwnerLog());
    if(!owner || owner->GetFileId()!=source->GetFileId() ||
       !QtLayerHost::UniqueReference(source,"layers",owner->GetAttribute("layers")))return -1;
    const auto type=ValueTypeToArrayType(source->GetDataType());
    if(!source->HasAttribute("values",type) || !source->HasAttribute("times",AT_TIME_ARRAY) ||
       !source->HasAttribute("curvetypes",AT_INT_ARRAY) || !source->HasAttribute("compressed",AT_VOID))return -1;
    for(auto name:{"times","values","curvetypes","compressed"})
        if(source->GetAttribute(name)->IsFlagSet(FATTRIB_READONLY))return -1;
    for(auto name:{"noninterpolatedsegments","segmentInterpolation"})
        if(auto a=source->GetAttribute(name))
            if(!IsArrayType(a->GetType()) || CDmrGenericArrayConst(a).Count())return -1;
    const bool curved=source->IsUsingCurveTypes();
    if(curved && (!CastElement<CDmeTypedCurveInfo<T>>(owner->GetCurveInfo()) ||
                  !QtLayerFlatten::CurveLimits(owner)))return -1;
    if(!QtLayerFlatten::Encoding(source))return -1;
    std::vector<int> originalTimes(count),originalCurves(curved?count:0);
    int last=INT_MIN;
    for(int i=0;i<count;++i){
        int tick=source->GetKeyTime(i).GetTenthsOfMS();
        if(tick<=last || tick==INT_MAX)return -1;
        originalTimes[i]=last=tick;
        if(curved)originalCurves[i]=source->GetKeyCurveType(i);
    }
    int expected=count;
    DmeFramerate_t rate;
    if(fps>0){
        // DmeFramerate_t(float) otherwise asserts and silently rounds to an
        // unrelated whole rate. Use the same integer / NTSC representations.
        const float ntsc=fps*1001.f/1000.f;
        if(fps==float(int(fps)))rate.SetFramerate(int(fps));
        else if(fabsf(ntsc-floorf(ntsc+.5f))<.01f)rate.SetFramerateNTSC(int(ntsc+.5f));
        else return -1;
        const long long span=(long long)last-originalTimes.front();
        if(span>INT_MAX)return -1;
        const int frames=FrameForTime(DmeTime_t(int(span)),rate);
        if(frames<0 || frames>maxKeys-2)return -1;
        expected=frames+2;
        // Check the entire native grid, including Resample's trailing advance.
        // TimeAtNextFrame converts frame numbers through float.
        DmeTime_t t(originalTimes.front());
        for(int i=0;i<expected;++i){
            if(t.GetTenthsOfMS()>INT_MAX-30000 || t.GetTenthsOfMS()<INT_MIN+30000)return -1;
            const auto next=t.TimeAtNextFrame(rate);
            if(next<=t)return -1;
            t=next;
        }
    }
    if((2LL*radius+1)*expected>100000000LL)return -1;
    const bool packed=source->IsCompressed();
    std::vector<T> original;
    if(packed){
        const auto &block=source->GetAttribute("compressed")->GetValue<CUtlBinaryBlock>();
        if(!matches(ctx,count,originalTimes.data(),block.Get(),block.Length(),curved?originalCurves.data():nullptr))return -1;
    }else{
        CDmrArrayConst<T> input(source,"values");
        original.reserve(count);
        for(int i=0;i<count;++i){
            const T &value=input[i];
            if(!QtLayerHost::ValidSample(value))return -1;
            original.push_back(value);
        }
        if(!matches(ctx,count,originalTimes.data(),original.data(),int(count*sizeof(T)),curved?originalCurves.data():nullptr))return -1;
    }

    CDisableUndoScopeGuard guard;
    auto work=static_cast<CDmeTypedLog<T>*>(CDmeLog::CreateLog(source->GetDataType(),DMFILEID_INVALID));
    if(!work)return -1;
    QtLayerFlatten::Scratch cleanup{work,{}};
    auto layer=work->GetLayer(0);
    if(!layer)return -1;
    cleanup.layers.push_back(layer->GetHandle());
    if(curved)work->SetCurveInfo(owner->GetCurveInfo());
    layer->CopyLayer(source);
    if(packed){
        layer->Decompress();
        CDmrArrayConst<T> data(layer,"values");
        if(data.Count()!=count)return -1;
        for(int i=0;i<count;++i)if(!QtLayerHost::ValidSample(data[i]))return -1;
    }
    if(spin){
        if constexpr(std::is_same_v<T,Quaternion>){
            if(Rotation(*spin,layer)<0)return -1;
            expected=layer->GetKeyCount();
            if(expected<1 || expected>maxKeys)return -1;
        }else return -1;
    }else if(fps>0){
        if(!curved)layer->Resample(rate);
        else{
            // Native Resample asserts on curveInfo despite the release loop
            // writing CURVE_DEFAULT. Reproduce that loop into a fresh layer
            // so every new sample has a word and every lookup uses the old
            // curve settings and original authored neighbors.
            auto sampled=static_cast<CDmeTypedLogLayer<T>*>(work->AddNewLayer(true));
            if(!sampled)return -1;
            cleanup.layers.push_back(sampled->GetHandle());
            DmeTime_t t(originalTimes.front());
            for(int i=0;i<expected;++i){
                T v=layer->GetValue(t);
                if(!QtLayerHost::ValidSample(v))return -1;
                sampled->SetKey(t,v,0,false);
                t=t.TimeAtNextFrame(rate);
            }
            layer=sampled;
        }
    }
    if(layer->GetKeyCount()!=expected || layer->IsCompressed())return -1;
    if(radius)layer->Filter(radius);
    CDmrArrayConst<T> values(layer,"values");
    CDmrArrayConst<int> words(layer,"curvetypes");
    if(values.Count()!=expected || words.Count()!=(curved?expected:0))return -1;
    std::vector<int> times(expected),curves(curved?expected:0);
    std::vector<T> result;
    result.reserve(expected);
    bool changed=packed || count!=expected;
    for(int i=0;i<expected;++i){
        const T &v=values[i];
        int tick=layer->GetKeyTime(i).GetTenthsOfMS();
        if(tick==INT_MAX || tick==INT_MIN || (i && tick<=times[i-1]) || !QtLayerHost::ValidSample(v))return -1;
        times[i]=tick;
        result.push_back(v);
        if(curved)curves[i]=words[i];
        if(!changed && (tick!=originalTimes[i] || memcmp(&v,&original[i],sizeof(T)) ||
                        (curved && curves[i]!=originalCurves[i])))changed=true;
    }
    if(!changed)return 0;
    send(ctx,expected,times.data(),result.data(),curved?curves.data():nullptr);
    return int(type);
}
}

// The DMX type supplies the tolerance for the two-key case. A packed
// layer has an empty values array and must not be mistaken for a constant.
int QtConstantChannelLog(void *film,const void *logId){
    auto log=CastElement<CDmeLog>(QtLayerCompression::Find(film,logId));
    if(!log)return -1;
    for(int i=0;i<log->GetNumLayers();++i){
        auto layer=log->GetLayer(i);
        if(!layer || layer->GetOwnerLog()!=log || layer->IsCompressed() ||
           layer->GetDataType()!=log->GetDataType())return -1;
    }
    return log->IsConstantValued()?1:0;
}

int QtRotationSamples(const QtRotationPlan &plan){return QtLogFilter::Rotation(plan,nullptr);}
int QtFilterLayer(void *film,const void *layerId,float fps,int radius,const QtRotationPlan *spin,void *ctx,
                  void (*send)(void*,int,const int*,const void*,const int*),
                  bool (*matches)(void*,int,const void*,const void*,int,const int*)){
    if(!send || !matches || !IsFinite(fps) || (fps!=0 && fps<1) || fps>10000 || radius<0 || radius>1000)return -1;
    if(!fps && !radius && !spin)return 0;
    auto element=QtLayerCompression::Find(film,layerId);
    if(!element)return -1;
    using QtLogFilter::Apply;
    if(spin){
        auto layer=CastElement<CDmeQuaternionLogLayer>(element);
        return layer && !fps && !radius?Apply(layer,0,0,ctx,send,matches,spin):-1;
    }
    if(auto layer=CastElement<CDmeFloatLogLayer>(element))return Apply(layer,fps,radius,ctx,send,matches);
    if(auto layer=CastElement<CDmeVector3LogLayer>(element))return Apply(layer,fps,radius,ctx,send,matches);
    if(auto layer=CastElement<CDmeQuaternionLogLayer>(element))return Apply(layer,fps,radius,ctx,send,matches);
    return -1;
}
