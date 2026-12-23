// The final layer is the editable take. All lower layers remain native DMX
// objects and retain their own interpolation, time bounds and compression.
namespace QtLayerHost {
static bool ValidSample(float value){return IsFinite(value);}
static bool ValidSample(const Vector &v){return IsFinite(v.x)&&IsFinite(v.y)&&IsFinite(v.z);}
static bool ValidSample(const Quaternion &q){
    float norm=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    return IsFinite(norm) && fabsf(norm-1.f)<=.02f;
}

// Resolve() caches just one owner pointer. Inspect the actual references too,
// since the last log resolved can mask a second owner of a shared layer.
static bool UniqueReference(CDmElement *element,const char *name,CDmAttribute *expected){
    CDmAttribute *found=nullptr;
    for(auto it=g_pDataModel->FirstAttributeReferencingElement(element->GetHandle());
        it!=DMATTRIBUTE_REFERENCE_ITERATOR_INVALID;it=g_pDataModel->NextAttributeReferencingElement(it)){
        auto attr=g_pDataModel->GetAttribute(it);
        if(!attr || stricmp(attr->GetName(),name))continue;
        if(found && attr!=found)return false;
        found=attr;
    }
    return !expected || found==expected;
}

// Native layer selection skips a blank finite overlay, but always falls
// back to layer zero. Direct curveInfo evaluation of a blank layer can
// access key -1, so the fallback must retain at least one key.
static bool FiniteOverlay(CDmeLogLayer *layer){
    auto owner=layer?layer->GetOwnerLog():nullptr;
    return owner && owner->GetNumLayers()>1 && owner->GetLayer(0)!=layer &&
           !layer->IsLeftInfinite() && !layer->IsRightInfinite();
}

template<class T> static CDmeTypedLog<T> *Owner(const QtLog &b){
    auto top=static_cast<CDmeTypedLogLayer<T>*>(b.layer);
    auto log=top?CastElement<CDmeTypedLog<T>>(top->GetOwnerLog()):nullptr;
    if(!log || b.layerCount<2 || log->GetNumLayers()!=b.layerCount ||
       log->GetLayer(b.layerCount-1)!=top)return nullptr;
    return log;
}

template<class T> static bool Below(const QtLog &b,int tick,float *out){
    auto log=Owner<T>(b);
    if(!out || !log || tick==DMETIME_INVALID.GetTenthsOfMS())return false;
    DmeTime_t time(tick);
    // The native search takes an exclusive upper index. It prefers the last
    // covering layer, counts both endpoints and falls back to layer zero.
    int index=log->FindLayerForTimeBelowLayer(time,b.layerCount-1);
    if(index<0 || index>=b.layerCount-1)return false;
    auto layer=log->GetLayer(index);
    if(!layer || (!layer->GetKeyCount() && log->IsUsingCurveTypes()))return false;
    T v=layer->GetValue(time); // copy before the next native sample reuses its scratch value
    if(!ValidSample(v))return false;
    memcpy(out,&v,sizeof(T));
    return true;
}

template<class T> static void LowerTicks(const QtLog &b,int lo,int hi,void *ctx,void (*send)(void*,int)){
    auto log=Owner<T>(b);
    if(!log || !send || hi<lo)return;
    std::set<int> ticks;
    auto add=[&](long long t){
        if(t>=lo && t<=hi && t>DMETIME_INVALID.GetTenthsOfMS())ticks.insert(int(t));
    };
    if(b.sampleCurve || b.sampleTransform){
        if(b.validLeftEdge)add(0);
        if(b.curveRightTick){add(b.curveRightTick);add(b.curveRightTick+1LL);}
    }
    for(int i=0;i<b.layerCount-1;++i){
        auto layer=log->GetLayer(i);
        if(!layer || !layer->GetKeyCount())continue;
        const int n=layer->GetKeyCount();
        // Layer zero is the fallback everywhere. A finite overlay cuts in
        // on its first tick and cuts out one tick after its last sample.
        if(i && !layer->IsLeftInfinite())add(layer->GetKeyTime(0).GetTenthsOfMS()-1LL);
        if(i && !layer->IsRightInfinite())add(layer->GetKeyTime(n-1).GetTenthsOfMS()+1LL);
        for(int j=0;j<n;++j){
            int tick=layer->GetKeyTime(j).GetTenthsOfMS();
            add(tick);
            if(j && layer->IsUsingCurveTypes()){
                int left=layer->GetKeyCurveType(j-1),right=layer->GetKeyCurveType(j);
                int side=QtHeldSide(left?left:b.defaultCurve,right?right:b.defaultCurve);
                if(side<0)add(tick-1LL);
                if(side>0 && (i || j>1 || b.validLeftEdge))
                    add(layer->GetKeyTime(j-1).GetTenthsOfMS()-1LL);
            }
        }
    }
    for(int t:ticks)send(ctx,t);
}
}

template<class T> static CDmeTypedLogLayer<T>* EditableLayer(CDmeTypedLog<T> *log,QtLog &b){
    b.layerCount=1;b.below=nullptr;b.lowerTicks=nullptr;
    const int count=log?log->GetNumLayers():0;
    if(count<1)return nullptr;
    if(count==1)return log->GetLayer(0); // retain existing single-layer eligibility checks

    using namespace QtLayerHost;
    const bool scalar=log->GetDataType()==AT_FLOAT;
    auto layers=log->GetAttribute("layers");
    if(!layers || !UniqueReference(log,"log",nullptr))return nullptr;
    if(log->IsUsingCurveTypes() && !CastElement<CDmeTypedCurveInfo<T>>(log->GetCurveInfo()))return nullptr;

    std::set<CDmeLogLayer*> seen;
    CDmeTypedLogLayer<T> *top=nullptr;
    for(int i=0;i<count;++i){
        auto base=static_cast<CDmeLog*>(log)->GetLayer(i);
        auto layer=CastElement<CDmeTypedLogLayer<T>>(base);
        if(!layer || layer->GetOwnerLog()!=log || !seen.insert(layer).second ||
           !UniqueReference(layer,"layers",layers))return nullptr;
        if(scalar && layer->IsCompressed())return nullptr;
        const CUtlBinaryBlock *packed=nullptr;
        if(!(scalar && log->IsUsingCurveTypes()) && !TransformEncoding(layer,packed))return nullptr;
        int n=layer->GetKeyCount();
        if(!n && log->IsUsingCurveTypes() && !FiniteOverlay(layer))return nullptr;
        DmeTime_t previous=DMETIME_INVALID;
        for(int j=0;j<n;++j){
            auto time=layer->GetKeyTime(j);
            if(time<=previous || !ValidSample(layer->GetKeyValue(j)))return nullptr;
            previous=time;
        }
        top=layer;
    }
    // The graph uses the top key range to decide where to show lower data.
    if(top->IsLeftInfinite() || top->IsRightInfinite())return nullptr;
    b.layer=top;
    b.layerCount=count;
    b.below=QtLayerHost::Below<T>;
    b.lowerTicks=QtLayerHost::LowerTicks<T>;
    return top;
}
