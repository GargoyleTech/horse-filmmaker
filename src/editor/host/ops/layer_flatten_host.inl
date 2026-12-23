// Flatten on a detached copy. The Qt document owns the structural edit and
// publishes it only once every selected log has produced a complete result.
namespace QtLayerFlatten {
using namespace QtLayerHost;

static bool Encoding(CDmeTypedLogLayer<float> *layer){
    if(layer->IsCompressed())return false;
    if(layer->IsUsingCurveTypes())return QtFloatHost::ValidKeys(layer,false);
    return CDmrArrayConst<float>(layer,"values").Count()==layer->GetKeyCount() &&
           !CDmrArrayConst<int>(layer,"curvetypes").Count();
}
template<class T> static bool Encoding(CDmeTypedLogLayer<T> *layer){
    const CUtlBinaryBlock *packed=nullptr;
    return TransformEncoding(layer,packed);
}

static bool CurveLimits(CDmeTypedLog<float> *log){
    float low=log->GetMinValue(),high=log->GetMaxValue();
    if(!IsFinite(low) || !IsFinite(high) || low>high || log->GetRightEdgeTime()==DMETIME_INVALID ||
       !QtFloatHost::ValidWord(log->GetDefaultCurveType()))return false;
    for(int side=0;side<2;++side){
        float zero=0;
        log->GetZeroValue(side,zero);
        if(!IsFinite(zero) || !QtFloatHost::ValidWord(log->GetEdgeCurveType(side)))return false;
    }
    return true;
}
template<class T> static bool CurveLimits(CDmeTypedLog<T> *){return true;} // checked by TransformEncoding

template<class T> static bool Validate(CDmeTypedLog<T> *log,int base,int sharedChannels=0){
    const int count=log->GetNumLayers();
    // Two events per layer in the native unsigned-short indexed tree.
    if(base<0 || base>=count-(sharedChannels?0:1) || count-base>32767)return false;
    auto layers=log->GetAttribute("layers");
    if(!layers || layers->IsFlagSet(FATTRIB_READONLY))return false;
    if(sharedChannels){
        // Only the opt-in structural editor operates on linked channels.
        // The normal graph and flatten commands still require a private log.
        int found=0;
        for(auto it=g_pDataModel->FirstAttributeReferencingElement(log->GetHandle());
            it!=DMATTRIBUTE_REFERENCE_ITERATOR_INVALID;it=g_pDataModel->NextAttributeReferencingElement(it)){
            auto field=g_pDataModel->GetAttribute(it);
            if(!field || stricmp(field->GetName(),"log"))continue;
            auto channel=CastElement<CDmeChannel>(field->GetOwner());
            if(!channel || channel->GetFileId()!=log->GetFileId() || field->GetType()!=AT_ELEMENT)return false;
            ++found;
        }
        if(found!=sharedChannels || found<2)return false;
    }else if(!UniqueReference(log,"log",nullptr))return false;
    if(log->HasDefaultValue() && !ValidSample(log->GetDefaultValue()))return false;
    if(log->IsUsingCurveTypes() &&
       (!CastElement<CDmeTypedCurveInfo<T>>(log->GetCurveInfo()) || !CurveLimits(log)))return false;
    std::set<CDmeLogLayer*> seen;
    for(int i=0;i<count;++i){
        auto raw=static_cast<CDmeLog*>(log)->GetLayer(i);
        auto layer=CastElement<CDmeTypedLogLayer<T>>(raw);
        if(!layer || layer->GetOwnerLog()!=log || layer->GetFileId()!=log->GetFileId() ||
           !seen.insert(layer).second || !UniqueReference(layer,"layers",layers))return false;
        // Other branches store per-segment flags. SFM has no field for
        // those. Its own stepped interpolation lives in the curve words.
        if(auto segments=layer->GetAttribute("noninterpolatedsegments"))
            if(!IsArrayType(segments->GetType()) || CDmrGenericArrayConst(segments).Count())return false;
        if(!layer->HasAttribute("times",AT_TIME_ARRAY) ||
           !layer->HasAttribute("values",ValueTypeToArrayType(log->GetDataType())) ||
           !layer->HasAttribute("curvetypes",AT_INT_ARRAY) || !Encoding(layer))return false;
        int n=layer->GetKeyCount();
        // ComputeLayerEvents skips blank finite overlays, but the chosen
        // base is always sampled, even when it used to be an overlay.
        if(!n && (layer->IsLeftInfinite() || layer->IsRightInfinite() ||
                  (i==base && log->IsUsingCurveTypes())))return false;
        DmeTime_t previous=DMETIME_INVALID;
        for(int j=0;j<n;++j){
            auto time=layer->GetKeyTime(j);
            if(time<=previous || time==DMETIME_MAXTIME || !ValidSample(layer->GetKeyValue(j)))return false;
            previous=time;
        }
    }
    return true;
}

static bool Close(float a,float b,float tolerance){
    return fabsf(a-b)<=tolerance+1.e-5f*(1.f+fabsf(a));
}
static bool Close(const Vector &a,const Vector &b,float tolerance){
    return a.DistTo(b)<=tolerance+1.e-5f*(1.f+a.Length());
}
static bool Close(const Quaternion &a,const Quaternion &b,float tolerance){
    return QuaternionAngleDiff(a,b)<=tolerance+.001f;
}

// A hidden lower layer can cut in or out inside another take. Native
// discontinuity helpers use the event layer's priority. Don't commit an
// audible/visible jump if a helper overrides the actual topmost sample.
template<class T> static bool Boundaries(CDmeTypedLog<T> *source,CDmeTypedLog<T> *work,
                                         int base,float threshold){
    auto matches=[&](DmeTime_t t){
        int before=source->FindLayerForTimeBelowLayer(t,source->GetNumLayers());
        int after=work->FindLayerForTimeBelowLayer(t,work->GetNumLayers());
        if(before<0 || after<0)return false;
        T a=source->GetLayer(before)->GetValue(t);
        T b=work->GetLayer(after)->GetValue(t);
        return ValidSample(a) && ValidSample(b) && Close(a,b,threshold>0?threshold:0.f);
    };
    for(int i=base?base:1;i<source->GetNumLayers();++i){
        auto layer=source->GetLayer(i);
        if(!layer->GetKeyCount())continue;
        auto start=layer->GetBeginTime(true),end=layer->GetEndTime(true);
        if(start!=DMETIME_MINTIME && (!matches(start-DMETIME_MINDELTA) || !matches(start)))return false;
        if(end!=DMETIME_MAXTIME && (!matches(end) || !matches(end+DMETIME_MINDELTA)))return false;
    }
    return true;
}

// Check the unreduced curved merge against actual layered playback at
// authored keys, around layer boundaries, and between consecutive keys.
template<class T> static bool CurvedMergeMatches(CDmeTypedLog<T> *source,CDmeTypedLog<T> *work,float tolerance=0.f){
    std::set<int> authored,ticks;
    const int minimum=DMETIME_INVALID.GetTenthsOfMS()+1;
    const int maximum=DMETIME_MAXTIME.GetTenthsOfMS()-1;
    for(int i=0;i<source->GetNumLayers();++i){
        auto layer=source->GetLayer(i);
        for(int j=0;j<layer->GetKeyCount();++j){
            int t=layer->GetKeyTime(j).GetTenthsOfMS();
            authored.insert(t);ticks.insert(t);
            if(t>minimum)ticks.insert(t-1);
            if(t<maximum)ticks.insert(t+1);
        }
    }
    if(authored.empty())return false;
    auto previous=authored.begin();
    for(auto it=std::next(previous);it!=authored.end();++it){
        long long start=*previous,span=(long long)*it-start;
        for(int part=1;part<4;++part)ticks.insert(int(start+span*part/4));
        previous=it;
    }
    for(int tick:ticks){
        DmeTime_t t(tick);
        int before=source->FindLayerForTimeBelowLayer(t,source->GetNumLayers());
        int after=work->FindLayerForTimeBelowLayer(t,work->GetNumLayers());
        if(before<0 || after<0)return false;
        T a=source->GetLayer(before)->GetValue(t);
        T b=work->GetLayer(after)->GetValue(t);
        bool validA=ValidSample(a),validB=ValidSample(b);
        // Curve edge metadata can yield the same invalid sentinel in both
        // versions. Treat a byte-identical sentinel as unchanged.
        if(!validA && !validB && !memcmp(&a,&b,sizeof(T)))continue;
        if(!validA || !validB || !Close(a,b,tolerance)){
            float av=0,bv=0;memcpy(&av,&a,sizeof(float));memcpy(&bv,&b,sizeof(float));
            Warning("Curved layer merge differs at tick %d (layer %d to %d, first component %.9g to %.9g)\n",tick,before,after,av,bv);
            return false;
        }
    }
    return true;
}

struct Scratch {
    CDmeLog *log;
    std::vector<DmElementHandle_t> layers;
    ~Scratch(){
        // FlattenLayers removes, but doesn't destroy, the upper layers.
        // Destroy only our own elements. curveInfo is borrowed read-only.
        g_pDataModel->DestroyElement(log->GetHandle());
        for(auto h:layers)g_pDataModel->DestroyElement(h);
    }
};

template<class T> static bool Collect(CDmeTypedLog<T> *source,float threshold,int flags,int base,
                                      std::vector<PoseKey> &keys,bool &left,bool &right){
    CDisableUndoScopeGuard undo;
    auto work=static_cast<CDmeTypedLog<T>*>(CDmeLog::CreateLog(source->GetDataType(),DMFILEID_INVALID));
    if(!work)return false;
    Scratch scratch{work,{}};
    if(work->GetNumLayers()!=1 || !work->GetLayer(0))return false;
    scratch.layers.push_back(work->GetLayer(0)->GetHandle());
    if(source->HasDefaultValue())work->SetDefaultValue(source->GetDefaultValue());
    // Changing curveInfo reinitializes curve words. Set it before copying.
    if(source->IsUsingCurveTypes())work->SetCurveInfo(source->GetCurveInfo());
    work->GetLayer(0)->CopyLayer(source->GetLayer(0));
    for(int i=1;i<source->GetNumLayers();++i){
        auto dst=work->AddNewLayer(true);
        if(!dst)return false;
        scratch.layers.push_back(dst->GetHandle());
        dst->CopyLayer(source->GetLayer(i));
    }
    work->FlattenLayers(threshold,flags,base);
    if(work->GetNumLayers()!=base+1)return false;
    auto merged=work->GetLayer(base);
    if(!merged || merged->IsCompressed())return false;
    const int n=merged->GetKeyCount();
    CDmrArrayConst<T> values(merged,"values");
    CDmrArrayConst<int> words(merged,"curvetypes");
    if(n<=0 || values.Count()!=n)return false;
    bool keepWords=source->IsUsingCurveTypes() && threshold<0;
    if(keepWords && words.Count()!=n)return false;
    keys.reserve(n);
    DmeTime_t previous=DMETIME_INVALID;
    for(int i=0;i<n;++i){
        auto time=merged->GetKeyTime(i);
        T value=values[i];
        if(time<=previous || !ValidSample(value))return false;
        PoseKey key={};
        key.tick=time.GetTenthsOfMS();
        memcpy(key.v,&value,sizeof(T));
        if(keepWords)key.curve=words[i];
        keys.push_back(key);
        previous=time;
    }
    if(!source->IsUsingCurveTypes() && !(flags&CDmeLog::FLATTEN_NODISCONTINUITY_FIXUP) &&
       !Boundaries(source,work,base,threshold))return false;
    if(source->IsUsingCurveTypes() && threshold<0 &&
       !(flags&CDmeLog::FLATTEN_NODISCONTINUITY_FIXUP) && !CurvedMergeMatches(source,work))return false;
    left=merged->IsLeftInfinite();
    right=merged->IsRightInfinite();
    return true;
}

// Reduction discards interpolation words. Restoring words on surviving keys
// can change the curve between them, so compare the reconstructed result to
// the unreduced native merge before committing it to the session.
template<class T> static bool CompareReducedCurve(CDmeTypedLog<T> *source,
        const std::vector<PoseKey> &full,const std::vector<PoseKey> &reduced,float threshold){
    CDisableUndoScopeGuard undo;
    auto first=static_cast<CDmeTypedLog<T>*>(CDmeLog::CreateLog(source->GetDataType(),DMFILEID_INVALID));
    if(!first)return false;
    Scratch firstCleanup{first,{}};
    if(!first->GetLayer(0))return false;
    firstCleanup.layers.push_back(first->GetLayer(0)->GetHandle());
    auto second=static_cast<CDmeTypedLog<T>*>(CDmeLog::CreateLog(source->GetDataType(),DMFILEID_INVALID));
    if(!second)return false;
    Scratch secondCleanup{second,{}};
    if(!second->GetLayer(0))return false;
    secondCleanup.layers.push_back(second->GetLayer(0)->GetHandle());
    first->SetCurveInfo(source->GetCurveInfo());
    second->SetCurveInfo(source->GetCurveInfo());
    auto fill=[](CDmeTypedLogLayer<T> *layer,const std::vector<PoseKey> &keys){
        for(const auto &key:keys){
            T value;
            memcpy(&value,key.v,sizeof(T));
            layer->SetKey(DmeTime_t(key.tick),value,key.curve,false);
        }
    };
    fill(first->GetLayer(0),full);
    fill(second->GetLayer(0),reduced);
    std::set<int> ticks;
    for(size_t i=0;i<full.size();++i){
        ticks.insert(full[i].tick);
        if(!i)continue;
        long long start=full[i-1].tick,span=(long long)full[i].tick-start;
        for(int part=1;part<4;++part)ticks.insert(int(start+span*part/4));
    }
    for(int tick:ticks){
        T a=first->GetLayer(0)->GetValue(DmeTime_t(tick));
        T b=second->GetLayer(0)->GetValue(DmeTime_t(tick));
        if(!ValidSample(a) || !ValidSample(b) || !Close(a,b,threshold))return false;
    }
    return true;
}

// The retail merge changes four-point neighborhoods at layer boundaries.
// When that happens, bake discrete DmeTime ticks using linear keys, then
// compare the actual native evaluator before allowing a structural edit.
static float BakeError(float a,float b){return fabsf(a-b);}
static float BakeError(const Vector &a,const Vector &b){return a.DistTo(b);}
static float BakeError(const Quaternion &a,const Quaternion &b){return QuaternionAngleDiff(a,b);}
static float BakeLerp(float a,float b,float t){return a+(b-a)*t;}
static Vector BakeLerp(const Vector &a,const Vector &b,float t){return a+(b-a)*t;}
static Quaternion BakeLerp(const Quaternion &a,const Quaternion &b,float t){
    Quaternion result;QuaternionSlerp(a,b,t,result);return result;
}
template<class T> static bool BakeCurved(CDmeTypedLog<T> *source,std::vector<PoseKey> &keys,
                                          bool &left,bool &right,float threshold,int base){
    int first=INT_MAX,last=INT_MIN;
    left=false;right=false;
    for(int i=base;i<source->GetNumLayers();++i){
        auto layer=source->GetLayer(i);
        left=left || layer->IsLeftInfinite();right=right || layer->IsRightInfinite();
        if(!layer->GetKeyCount())continue;
        first=MIN(first,layer->GetKeyTime(0).GetTenthsOfMS());
        last=MAX(last,layer->GetKeyTime(layer->GetKeyCount()-1).GetTenthsOfMS());
    }
    const long long count=(long long)last-first+1;
    // The editor materializes these keys in memory and in the session file.
    if(left || right || count<=0 || count>1000000)return false;
    CDisableUndoScopeGuard undo;
    auto work=static_cast<CDmeTypedLog<T>*>(CDmeLog::CreateLog(source->GetDataType(),DMFILEID_INVALID));
    if(!work)return false;
    Scratch cleanup{work,{}};
    auto layer=work->GetLayer(0);
    if(!layer)return false;
    cleanup.layers.push_back(layer->GetHandle());
    work->SetCurveInfo(source->GetCurveInfo());
    layer->CopyLayer(source->GetLayer(0));
    for(int i=1;i<=base;++i){
        layer=CastElement<CDmeTypedLogLayer<T>>(work->AddNewLayer(true));
        if(!layer)return false;
        cleanup.layers.push_back(layer->GetHandle());
        layer->CopyLayer(source->GetLayer(i));
    }
    layer->ClearKeys();
    std::vector<PoseKey> samples;samples.reserve(size_t(count));
    std::set<int> anchors;anchors.insert(first);anchors.insert(last);
    for(int i=base;i<source->GetNumLayers();++i){
        auto item=source->GetLayer(i);
        for(int j=0;j<item->GetKeyCount();++j){
            int tick=item->GetKeyTime(j).GetTenthsOfMS();
            anchors.insert(tick);
            if(tick>first)anchors.insert(tick-1);
            if(tick<last)anchors.insert(tick+1);
        }
    }
    for(long long tick=first;tick<=last;++tick){
        DmeTime_t t((int)tick);
        int active=source->FindLayerForTimeBelowLayer(t,source->GetNumLayers());
        // Filling a gap from a lower layer would make the new base mask
        // later edits to that lower layer, so leave such a stack unchanged.
        if(active<base)return false;
        T value=source->GetLayer(active)->GetValue(t);
        if(!ValidSample(value))return false;
        PoseKey key={};key.tick=(int)tick;key.curve=CURVE_LINEAR_INTERP_TO_LINEAR_INTERP;
        memcpy(key.v,&value,sizeof(T));samples.push_back(key);
    }
    // A negative threshold requests no key reduction.
    const bool reduce=threshold>=0.f;
    const float tolerance=reduce?threshold:0.f;
    std::vector<char> keep(size_t(count),reduce?0:1);
    std::vector<std::pair<int,int>> spans;
    int previous=-1;
    for(int tick:anchors){
        int index=tick-first;keep[index]=1;
        if(reduce && previous>=0 && index>previous+1)spans.push_back({previous,index});
        previous=index;
    }
    while(!spans.empty()){
        auto span=spans.back();spans.pop_back();
        T a,b;memcpy(&a,samples[span.first].v,sizeof(T));memcpy(&b,samples[span.second].v,sizeof(T));
        int worst=-1;float distance=tolerance;
        for(int i=span.first+1;i<span.second;++i){
            T actual;memcpy(&actual,samples[i].v,sizeof(T));
            T estimate=BakeLerp(a,b,float(i-span.first)/float(span.second-span.first));
            float error=BakeError(actual,estimate);
            if(!IsFinite(error))return false;
            if(error>distance){distance=error;worst=i;}
        }
        if(worst>=0){
            keep[worst]=1;
            if(worst>span.first+1)spans.push_back({span.first,worst});
            if(span.second>worst+1)spans.push_back({worst,span.second});
        }
    }
    keys.clear();
    for(size_t i=0;i<samples.size();++i)if(keep[i]){
        const auto &key=samples[i];T value;memcpy(&value,key.v,sizeof(T));
        keys.push_back(key);layer->SetKey(DmeTime_t(key.tick),value,key.curve,false);
    }
    auto matches=[&](){
        for(const auto &key:samples){
            T original;memcpy(&original,key.v,sizeof(T));
            T baked=layer->GetValue(DmeTime_t(key.tick));
            if(!ValidSample(baked) || !Close(original,baked,tolerance))return false;
        }
        return CurvedMergeMatches(source,work,tolerance);
    };
    if(matches())return true;
    // Native interpolation can differ from the reduction estimate. Preserve
    // the previous tick-by-tick fallback if the compact version is inaccurate.
    layer->ClearKeys();keys=samples;
    for(const auto &key:keys){
        T value;memcpy(&value,key.v,sizeof(T));
        layer->SetKey(DmeTime_t(key.tick),value,key.curve,false);
    }
    return matches();
}

template<class T> static bool Flatten(CDmeTypedLog<T> *source,float threshold,int flags,int base,
                                      void *ctx,void (*send)(void*,const PoseKey&),bool &left,bool &right){
    if(!Validate(source,base))return false;
    std::vector<PoseKey> keys;
    bool l=false,r=false;
    auto bake=[&](){
        keys.clear();
        if((flags&~CDmeLog::FLATTEN_SPEW) || !source->IsUsingCurveTypes() ||
           !BakeCurved(source,keys,l,r,threshold,base))return false;
        left=l;right=r;
        for(const auto &key:keys)send(ctx,key);
        return true;
    };
    if(!Collect(source,threshold,flags,base,keys,l,r))return bake();
    if(source->IsUsingCurveTypes() && threshold>=0){
        // RemoveRedundantKeys can drop interpolation metadata. Use the
        // requested reduction's times and values and recover the words for
        // surviving keys from the same native merge before reduction.
        std::vector<PoseKey> full;
        bool unusedL,unusedR;
        if(!Collect(source,-1.f,flags,base,full,unusedL,unusedR))return bake();
        auto i=full.begin();
        for(auto &key:keys){
            while(i!=full.end() && i->tick<key.tick)++i;
            if(i==full.end() || i->tick!=key.tick)return false;
            key.curve=i->curve;
            ++i;
        }
        if(!CompareReducedCurve(source,full,keys,threshold))return bake();
    }
    left=l;
    right=r;
    for(const auto &key:keys)send(ctx,key);
    return true;
}
}

bool QtFlattenLog(void *film,const void *logId,float threshold,int flags,int baseLayer,
                  void *ctx,void (*send)(void*,const PoseKey&),bool &leftInfinite,bool &rightInfinite){
    if(!film || !logId || !send || !g_pDataModel || !IsFinite(threshold) ||
       (flags&~(CDmeLog::FLATTEN_NODISCONTINUITY_FIXUP|CDmeLog::FLATTEN_SPEW)))return false;
    auto file=static_cast<CDmeFilmClip*>(film)->GetFileId();
    if(file==DMFILEID_INVALID)return false;
    DmObjectId_t id;
    memcpy(&id,logId,sizeof id);
    auto element=GetElement<CDmElement>(g_pDataModel->FindElement(id));
    if(!element || element->GetFileId()!=file)return false;
    using QtLayerFlatten::Flatten;
    if(auto log=CastElement<CDmeTypedLog<float>>(element))
        return Flatten(log,threshold,flags,baseLayer,ctx,send,leftInfinite,rightInfinite);
    if(auto log=CastElement<CDmeTypedLog<Vector>>(element))
        return Flatten(log,threshold,flags,baseLayer,ctx,send,leftInfinite,rightInfinite);
    if(auto log=CastElement<CDmeTypedLog<Quaternion>>(element))
        return Flatten(log,threshold,flags,baseLayer,ctx,send,leftInfinite,rightInfinite);
    return false;
}


// Fetch authored keys, even on layers fully covered by later motion.
// Null key marks the start of each layer, including empty finite overlays.
template<class T> static bool ReadLayerStack(CDmeTypedLog<T> *log,int depth,void *ctx,
                                            void (*send)(void*,int,const void*,const PoseKey*),int sharedChannels){
    if(!log || log->GetNumLayers()!=depth || !QtLayerFlatten::Validate(log,0,sharedChannels))return false;
    for(int i=0;i<depth;++i){
        auto layer=log->GetLayer(i);
        if(layer->IsLeftInfinite() || layer->IsRightInfinite())return false;
        for(auto name:{"times","values","curvetypes","compressed"}){
            auto field=layer->GetAttribute(name);
            if(field && field->IsFlagSet(FATTRIB_READONLY))return false;
        }
        send(ctx,i,&layer->GetId(),nullptr);
        for(int j=0;j<layer->GetKeyCount();++j){
            PoseKey key={};
            key.tick=layer->GetKeyTime(j).GetTenthsOfMS();
            auto value=layer->GetKeyValue(j);
            memcpy(key.v,&value,sizeof(T));
            if(log->IsUsingCurveTypes())key.curve=layer->GetKeyCurveType(j);
            send(ctx,i,&layer->GetId(),&key);
        }
    }
    return true;
}
bool QtReadLayerStack(void *film,const void *logId,int width,int depth,void *ctx,
                      void (*send)(void*,int,const void*,const PoseKey*),int sharedChannels){
    if(!film || !logId || depth<(sharedChannels?1:2) || !send || !g_pDataModel)return false;
    DmObjectId_t id;memcpy(&id,logId,sizeof id);
    auto e=GetElement<CDmElement>(g_pDataModel->FindElement(id));
    if(!e || e->GetFileId()==DMFILEID_INVALID || e->GetFileId()!=static_cast<CDmeFilmClip*>(film)->GetFileId())return false;
    if(width==1)return ReadLayerStack(CastElement<CDmeTypedLog<float>>(e),depth,ctx,send,sharedChannels);
    if(width==3)return ReadLayerStack(CastElement<CDmeTypedLog<Vector>>(e),depth,ctx,send,sharedChannels);
    if(width==4)return ReadLayerStack(CastElement<CDmeTypedLog<Quaternion>>(e),depth,ctx,send,sharedChannels);
    return false;
}

// Sample an edited lower take in isolation, even when the top take covers it.
// The dialog may contain changes that have never been written to the live log.
namespace QtLayerFlatten {
template<class T> static bool SampleDraft(CDmeTypedLog<T> *source,int n,const PoseKey *keys,
                                         int count,const int *ticks,PoseKey *out){
    if(!source)return false;
    CDisableUndoScopeGuard guard;
    auto work=static_cast<CDmeTypedLog<T>*>(CDmeLog::CreateLog(source->GetDataType(),DMFILEID_INVALID));
    if(!work)return false;
    Scratch cleanup{work,{}};
    auto layer=work->GetLayer(0);
    if(!layer)return false;
    cleanup.layers.push_back(layer->GetHandle());
    if(source->HasDefaultValue())work->SetDefaultValue(source->GetDefaultValue());
    if(source->IsUsingCurveTypes())work->SetCurveInfo(source->GetCurveInfo());
    int previous=INT_MIN;
    for(int i=0;i<n;++i){
        const auto &k=keys[i];
        if(k.tick<=previous || k.tick==INT_MAX ||
           !(sizeof(T)==sizeof(float)?QtFloatHost::ValidWord(k.curve):QtValidTransformWord(k.curve)))return false;
        T value;
        memcpy(&value,k.v,sizeof value);
        if(!ValidSample(value))return false;
        layer->SetKey(DmeTime_t(k.tick),value,k.curve,false);
        previous=k.tick;
    }
    if(layer->GetKeyCount()!=n)return false;
    for(int i=0;i<count;++i){
        int t=ticks[i];
        if(t<keys[0].tick || t>keys[n-1].tick)return false;
        T value=layer->GetValue(DmeTime_t(t));
        if(!ValidSample(value))return false;
        out[i]=PoseKey{};
        out[i].tick=t;
        memcpy(out[i].v,&value,sizeof value);
    }
    return true;
}
}
bool QtSampleLayerDraft(void *film,const void *logId,int width,int n,const PoseKey *keys,
                        int count,const int *ticks,PoseKey *out){
    if(!film || !logId || !keys || !ticks || !out || n<=0 || count<=0 || !g_pDataModel)return false;
    DmObjectId_t id;memcpy(&id,logId,sizeof id);
    auto e=GetElement<CDmElement>(g_pDataModel->FindElement(id));
    if(!e || e->GetFileId()==DMFILEID_INVALID || e->GetFileId()!=static_cast<CDmeFilmClip*>(film)->GetFileId())return false;
    using QtLayerFlatten::SampleDraft;
    if(width==1)return SampleDraft(CastElement<CDmeTypedLog<float>>(e),n,keys,count,ticks,out);
    if(width==3)return SampleDraft(CastElement<CDmeTypedLog<Vector>>(e),n,keys,count,ticks,out);
    if(width==4)return SampleDraft(CastElement<CDmeTypedLog<Quaternion>>(e),n,keys,count,ticks,out);
    return false;
}
