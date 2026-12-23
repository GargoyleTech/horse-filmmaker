// Match InsertKeyAtTime on the editable layer. Four separate GetValue
// calls against the original layer lose the effect of the preceding
// insert on spline neighborhoods. Work on a disposable native copy.
namespace MotionEdgeHost {
template<class T> static bool insert(CDmeLog *owner,CDmeLogLayer *live,const int *edge,bool all,PoseKey *out){
    CDisableUndoScopeGuard scope;
    auto layer=static_cast<CDmeTypedLogLayer<T>*>(CreateLayer<T>(static_cast<CDmeTypedLog<T>*>(owner)));
    if(!layer)return false;
    struct Remove { CDmeLogLayer *p; ~Remove(){g_pDataModel->DestroyElement(p->GetHandle());} } remove{layer};
    layer->CopyLayer(live);
    if(layer->IsUsingCurveTypes() && layer->GetKeyCount()==0)return false;
    for(int i=0;i<4;++i){
        if(!all && (i==1 || i==2))continue;
        if(edge[i]==-INT_MAX || edge[i]==INT_MAX)continue;
        int index=layer->InsertKeyAtTime(DmeTime_t(edge[i]),0);
        if(index<0 || index>=layer->GetKeyCount())return false;
        auto value=layer->GetKeyValue(index);
        out[i]={};out[i].tick=edge[i];memcpy(out[i].v,&value,sizeof(T));
    }
    return true;
}
}
bool QtMotionEdges(const QtLog &clock,int width,const int *edge,bool all,PoseKey *out){
    auto layer=static_cast<CDmeLogLayer*>(clock.layer);
    auto log=layer?layer->GetOwnerLog():nullptr;
    if(!log || log->GetNumLayers()<1 || log->GetLayer(log->GetNumLayers()-1)!=layer)return false;
    if(width==1 && log->GetDataType()==AT_FLOAT)return MotionEdgeHost::insert<float>(log,layer,edge,all,out);
    if(width==3 && log->GetDataType()==AT_VECTOR3)return MotionEdgeHost::insert<Vector>(log,layer,edge,all,out);
    if(width==4 && log->GetDataType()==AT_QUATERNION)return MotionEdgeHost::insert<Quaternion>(log,layer,edge,all,out);
    return false;
}
