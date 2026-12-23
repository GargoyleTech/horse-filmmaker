// CQMotionEditorController::RemoveRedundantKeys (0x11a210) asks each
// selected channel's log to reduce its entire top layer with keepEnds=false.
// Use a detached native layer so the Qt command can publish all tracks at once.
namespace QtMotionReduction {
template<class T> static bool reduce(CDmeLog *owner,CDmeLogLayer *layer,void *ctx,
                                     void (*send)(void*,const PoseKey&)){
    auto live=static_cast<CDmeTypedLogLayer<T>*>(layer);
    CDisableUndoScopeGuard scope;
    auto work=CreateLayer<T>(nullptr);
    if(!work)return false;
    struct Cleanup {
        CDmeLogLayer *p;
        ~Cleanup(){g_pDataModel->DestroyElement(p->GetHandle());}
    } cleanup{work};
    work->SetOwnerLog(owner);
    work->CopyLayer(live);
    work->RemoveRedundantKeys(false);

    // The reducer retains a subset of the input times. Its internal
    // simplification layer can lose curve words, so carry the exact stored
    // value and both interpolation modes from each surviving source key.
    int n=work->GetKeyCount(),count=live->GetKeyCount();
    if(n>count || (count && !n))return false;
    std::vector<PoseKey> result;
    result.reserve(n);
    for(int i=0,j=0;i<n;++i){
        auto t=work->GetKeyTime(i);
        while(j<count && live->GetKeyTime(j)<t)++j;
        if(j==count || live->GetKeyTime(j)!=t)return false;
        auto value=live->GetKeyValue(j);
        if(!QtLayerHost::ValidSample(value))return false;
        PoseKey key={};
        key.tick=t.GetTenthsOfMS();
        memcpy(key.v,&value,sizeof(T));
        if(live->IsUsingCurveTypes())key.curve=live->GetKeyCurveType(j);
        result.push_back(key);
        ++j;
    }
    for(const auto &key:result)send(ctx,key);
    return true;
}
}

bool QtMotionReduce(const QtLog &log,int width,const int * /*localEdges*/,void *ctx,
                    void (*send)(void*,const PoseKey&)){
    auto layer=static_cast<CDmeLogLayer*>(log.layer);
    auto owner=layer?layer->GetOwnerLog():nullptr;
    if(!send || !owner || log.layerCount<1 || owner->GetNumLayers()!=log.layerCount ||
       owner->GetLayer(log.layerCount-1)!=layer)return false;
    if(width==1 && owner->GetDataType()==AT_FLOAT)return QtMotionReduction::reduce<float>(owner,layer,ctx,send);
    if(width==3 && owner->GetDataType()==AT_VECTOR3)return QtMotionReduction::reduce<Vector>(owner,layer,ctx,send);
    if(width==4 && owner->GetDataType()==AT_QUATERNION)return QtMotionReduction::reduce<Quaternion>(owner,layer,ctx,send);
    return false;
}
