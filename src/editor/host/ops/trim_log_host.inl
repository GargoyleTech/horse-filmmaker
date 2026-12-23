namespace QtLogTrim {
template<class T> static const void *sampleBytes(const T &value,int &size){
    size=int(sizeof(T));return &value;
}
static const void *sampleBytes(const CUtlSymbolLarge &value,int &size){
    const char *s=value.String();if(!s)s="";
    size=int(strlen(s))+1;return s;
}
template<class T>
bool Trim(CDmeLog *owner, CDmeLogLayer *layer, DmeTime_t first, DmeTime_t last, double interval, double origin,
          void *ctx, void (*send)(void *, int, const void *, int, int)) {
    auto live = CastElement<CDmeTypedLogLayer<T>>(layer);
    if (!live)
        return false;

    CDisableUndoScopeGuard scope;
    auto work = static_cast<CDmeTypedLogLayer<T> *>(CreateLayer<T>(nullptr));
    if (!work)
        return false;
    struct Cleanup {
        CDmeLogLayer *layer;
        ~Cleanup() { g_pDataModel->DestroyElement(layer->GetHandle()); }
    } cleanup{work};

    // Borrow the log's curve settings while editing only the detached layer.
    work->SetOwnerLog(owner);
    work->CopyLayer(live);
    if(interval==-1)work->TrimKeys(first,last);
    else if(interval>=0){
        // 0x3f6b40 invokes the interval overload and then reduction, even
        // for the quarter-frame and half-frame commands.
        if(interval>0 && !QtMotionResampling::resample(work,interval,origin,false,
                DMETIME_MINTIME,DMETIME_MAXTIME,nullptr,nullptr))return false;
        if(owner->GetLayer(owner->GetNumLayers()-1)==layer)work->RemoveRedundantKeys(false);
    }
    int source=0;
    for (int i = 0; i < work->GetKeyCount(); ++i) {
        // The reducer's scratch layer can lose authored interpolation.
        // For a standalone reduction retain each surviving key's curve word.
        if(interval==0){
            while(source<live->GetKeyCount() && live->GetKeyTime(source)<work->GetKeyTime(i))++source;
            if(source>=live->GetKeyCount() || live->GetKeyTime(source)!=work->GetKeyTime(i))return false;
        }
        T value=work->GetKeyValue(i);
        int curve=0;
        if(interval==0 && live->IsUsingCurveTypes())curve=live->GetKeyCurveType(source);
        if(interval<0 && work->IsUsingCurveTypes())curve=work->GetKeyCurveType(i);
        int size=0;
        const void *bytes=sampleBytes(value,size);
        send(ctx, work->GetKeyTime(i).GetTenthsOfMS(), bytes, size, curve);
    }
    return true;
}
}

static bool editLogLayer(const void *guid,int first,int last,double interval,double origin,void *ctx,
                    void (*send)(void *, int, const void *, int, int)) {
    if (!guid || !send || first > last || first == DMETIME_INVALID.GetTenthsOfMS())
        return false;

    DmObjectId_t id;
    memcpy(&id, guid, sizeof(id));
    auto layer = GetElement<CDmeLogLayer>(g_pDataModel->FindElement(id));
    auto owner = layer ? layer->GetOwnerLog() : nullptr;
    if(!owner || owner->GetNumLayers()<1)return false;
    int index=owner->GetNumLayers()-1;
    if(interval>0)while(index>=0 && owner->GetLayer(index)!=layer)--index;
    if(index<0 || owner->GetLayer(index)!=layer)return false;

    const DmeTime_t start(first), end(last);
    using QtLogTrim::Trim;
    switch (owner->GetDataType()) {
    case AT_INT: return Trim<int>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_FLOAT: return Trim<float>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_BOOL: return Trim<bool>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_COLOR: return Trim<Color>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_VECTOR2: return Trim<Vector2D>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_VECTOR3: return Trim<Vector>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_VECTOR4: return Trim<Vector4D>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_QANGLE: return Trim<QAngle>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_QUATERNION: return Trim<Quaternion>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_VMATRIX: return Trim<VMatrix>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_STRING: return Trim<CUtlSymbolLarge>(owner, layer, start, end, interval, origin, ctx, send);
    case AT_TIME: return Trim<DmeTime_t>(owner, layer, start, end, interval, origin, ctx, send);
    default: return false;
    }
}

bool QtTrimLogLayer(const void *guid,int first,int last,void *ctx,
                    void (*send)(void*,int,const void*,int,int)){
    return editLogLayer(guid,first,last,-1,0,ctx,send);
}
bool QtCleanLogLayer(const void *guid,double interval,double origin,void *ctx,
                     void (*send)(void*,int,const void*,int,int)){
    return editLogLayer(guid,0,0,interval,origin,ctx,send);
}

bool QtReadBakeLayer(const void *guid,void *ctx,void (*send)(void*,int,const void*,int,int)){
    // Read compressed top-layer samples without trimming or resampling.
    return editLogLayer(guid,0,0,-2,0,ctx,send);
}
