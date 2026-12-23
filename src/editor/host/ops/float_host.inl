// Float curve playback belongs to movieobjects. Key values and curve words
// are authoring data and must not be replaced by interpolated samples.
namespace QtFloatHost {
static bool ValidWord(int word){
    // CURVE_DEFAULT (both bytes zero) inherits the log default. A single
    // zero byte selects INTERPOLATE_DEFAULT for that side independently.
    return unsigned(word)<=0xffffu && GET_LEFT_CURVE(word)<NUM_INTERPOLATE_TYPES &&
           GET_RIGHT_CURVE(word)<NUM_INTERPOLATE_TYPES;
}

static bool ValidKeys(CDmeFloatLogLayer *layer,bool editable){
    if(!layer || layer->IsCompressed() ||
       (!layer->GetKeyCount() && !QtLayerHost::FiniteOverlay(layer)))return false;
    if(!layer->HasAttribute("times",AT_TIME_ARRAY) ||
       !layer->HasAttribute("values",AT_FLOAT_ARRAY) ||
       !layer->HasAttribute("curvetypes",AT_INT_ARRAY))return false;
    if(editable && (layer->GetAttribute("times")->IsFlagSet(FATTRIB_READONLY) ||
                    layer->GetAttribute("values")->IsFlagSet(FATTRIB_READONLY) ||
                    layer->GetAttribute("curvetypes")->IsFlagSet(FATTRIB_READONLY)))return false;
    CDmrArrayConst<float> values(layer,"values");
    CDmrArrayConst<int> words(layer,"curvetypes");
    const int n=layer->GetKeyCount();
    if(values.Count()!=n || words.Count()!=n)return false;
    DmeTime_t last=DMETIME_INVALID;
    for(int j=0;j<n;++j){
        const auto time=layer->GetKeyTime(j);
        if(time<=last || !IsFinite(values[j]) || !ValidWord(words[j]))return false;
        last=time;
    }
    return true;
}

static int RawWord(const QtLog &b,int index){
    auto layer=static_cast<CDmeFloatLogLayer*>(b.layer);
    return layer && index>=0 && index<layer->GetKeyCount()?layer->GetKeyCurveType(index):CURVE_DEFAULT;
}

static float Sample(const QtLog &b,int tick){
    auto layer=static_cast<CDmeFloatLogLayer*>(b.layer);
    if(!layer || !layer->GetKeyCount())return 0.f;
    // Even at an exact key the authored value can differ from playback.
    // Native evaluation handles the virtual edges, Hold precedence, the two
    // interpolators' crossfade and the final (interior only) value clamp.
    return layer->GetValue(DmeTime_t(tick));
}

static void Write(const QtLog &b,int n,const int *ticks,const float *values,const int *words){
    auto layer=static_cast<CDmeFloatLogLayer*>(b.layer);
    if(!layer || n<0 || (n && (!ticks || !values || !words)) ||
       (!n && !QtLayerHost::FiniteOverlay(layer)))return;
    auto owner=layer->GetOwnerLog();
    if(!owner || !owner->IsUsingCurveTypes() || owner->GetNumLayers()!=b.layerCount ||
       owner->GetLayer(b.layerCount-1)!=layer || layer->IsCompressed())return;
    // Validate before clearing. Qt owns the full before/after snapshots.
    for(int i=0;i<n;++i){
        if(ticks[i]==DMETIME_INVALID.GetTenthsOfMS() || (i && ticks[i]<=ticks[i-1]) ||
           !IsFinite(values[i]) || !ValidWord(words[i]))return;
    }
    CDisableUndoScopeGuard scope;
    layer->ClearKeys();
    // SetAllKeys rejects curveInfo and ReplaceKeys resets the words. Appending
    // in strict order with reduction disabled retains one-tick discontinuities.
    for(int i=0;i<n;++i)layer->SetKey(DmeTime_t(ticks[i]),values[i],words[i],false);
}
}

static bool BindFloatCurve(CDmeTypedLog<float> *log,QtLog &b){
    if(!log || !log->IsUsingCurveTypes() || log->GetNumLayers()<1 ||
       !CastElement<CDmeFloatCurveInfo>(log->GetCurveInfo()))return false;
    const float low=log->GetMinValue(),high=log->GetMaxValue();
    const auto right=log->GetRightEdgeTime();
    if(!IsFinite(low) || !IsFinite(high) || low>high || right==DMETIME_INVALID ||
       !QtFloatHost::ValidWord(log->GetDefaultCurveType()))return false;
    for(int side=0;side<2;++side){
        float zero=0.f;
        log->GetZeroValue(side,zero);
        if(!IsFinite(zero) || !QtFloatHost::ValidWord(log->GetEdgeCurveType(side)))return false;
    }

    // Verify every layer before a callback can sample the underlying take.
    // Single-layer logs bypass the generic stack's shared-owner checks.
    auto layers=log->GetAttribute("layers");
    if(!layers || !QtLayerHost::UniqueReference(log,"log",nullptr))return false;
    for(int i=0;i<log->GetNumLayers();++i){
        auto layer=CastElement<CDmeFloatLogLayer>(static_cast<CDmeLog*>(log)->GetLayer(i));
        if(!layer || layer->GetOwnerLog()!=log ||
           !QtLayerHost::UniqueReference(layer,"layers",layers) ||
           !QtFloatHost::ValidKeys(layer,i==log->GetNumLayers()-1))return false;
    }
    auto top=EditableLayer(log,b);
    if(!top)return false;
    b.layer=top;
    b.defaultCurve=log->GetDefaultCurveType();
    b.curveMin=low;
    b.curveMax=high;
    b.curveRightTick=right.GetTenthsOfMS();
    b.curveEdges=log->IsUsingEdgeInfo() || b.curveRightTick!=0 ||
                 log->GetEdgeCurveType(0)!=b.defaultCurve || log->GetEdgeCurveType(1)!=b.defaultCurve;
    b.curveWord=QtFloatHost::RawWord;
    b.writeCurve=QtFloatHost::Write;
    b.sampleCurve=QtFloatHost::Sample;
    return true;
}
