// Element Viewer compression. Follow the same incoming selection / outgoing
// child traversal as GatherLayers_R, bounded to the editable document.
namespace QtLayerCompression {
using Receiver=void (*)(void*,const void*,int);
using Match=bool (*)(void*,int,const void*,const void*,int);
using Visitor=void (*)(void*,const void*,bool);

static CDmElement *Find(void *film,const void *guid){
    if(!film || !guid || !g_pDataModel)return nullptr;
    DmObjectId_t id;memcpy(&id,guid,sizeof id);
    auto e=GetElement<CDmElement>(g_pDataModel->FindElement(id));
    if(!e || e->GetFileId()==DMFILEID_INVALID || e->GetFileId()!=static_cast<CDmeFilmClip*>(film)->GetFileId())return nullptr;
    return e;
}

static int Gather(CDmElement *root,void *ctx,Visitor send){
    if(!root)return 0;
    int result=0;
    std::set<CDmElement*> visited;
    std::vector<CDmElement*> pending;
    auto add=[&](CDmElement *e){
        if(e && e->GetFileId()==root->GetFileId() && visited.insert(e).second)pending.push_back(e);
    };
    add(root);
    while(!pending.empty()){
        auto e=pending.back();pending.pop_back();
        CDmeLogLayer *layer=CastElement<CDmeTypedLogLayer<Vector>>(e);
        if(!layer)layer=CastElement<CDmeTypedLogLayer<Quaternion>>(e);
        if(layer){
            if(e==root)result|=4;
            bool packed=layer->IsCompressed();
            result|=packed?2:1;
            if(send)send(ctx,&e->GetId(),packed);
        }
        for(auto field=e->FirstAttribute();field;field=field->NextAttribute()){
            if(field->GetType()==AT_ELEMENT)add(field->GetValueElement<CDmElement>());
            else if(field->GetType()==AT_ELEMENT_ARRAY){
                CDmrElementArrayConst<> items(field);
                for(int i=0;i<items.Count();++i)add(items[i]);
            }
        }
    }
    return result;
}

// The native encoder quantizes deltas as signed shorts. Check the actual
// decoded keys as well as the stream structure before replacing source data.
static bool Close(const Vector &a,const Vector &b){
    return fabsf(a.x-b.x)<=.1001f && fabsf(a.y-b.y)<=.1001f && fabsf(a.z-b.z)<=.1001f;
}
static bool Close(const Quaternion &a,const Quaternion &b){
    // Euler compression can change the sign of a quaternion.
    float dot=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;
    float aa=a.x*a.x+a.y*a.y+a.z*a.z+a.w*a.w;
    float bb=b.x*b.x+b.y*b.y+b.z*b.z+b.w*b.w;
    return dot*dot>=.999999f*aa*bb;
}

template<class T> static int Convert(CDmeTypedLogLayer<T> *source,bool compress,void *ctx,Receiver send,Match matches){
    if(source->IsCompressed()==compress)return 0;
    const int n=source->GetKeyCount();
    if(compress && n<=2)return 0;
    // Native scratch uses an int count for all arrays and a 32-bit byte
    // count for the compressed stream, including its six-float header.
    if(n<=0 || n>(INT_MAX-64)/16)return -1;
    for(auto name:{"values","compressed"}){
        auto field=source->GetAttribute(name);
        if(!field || field->IsFlagSet(FATTRIB_READONLY))return -1;
    }
    if(!source->HasAttribute("times",AT_TIME_ARRAY) || !source->HasAttribute("compressed",AT_VOID) ||
       !source->HasAttribute("values",ValueTypeToArrayType(source->GetDataType())))return -1;
    const CUtlBinaryBlock *packed=nullptr;
    if(!TransformEncoding(source,packed))return -1;
    std::vector<int> times(n);
    for(int i=0;i<n;++i)times[i]=source->GetKeyTime(i).GetTenthsOfMS();
    std::vector<T> plain;
    if(compress){
        CDmrArrayConst<T> values(source,"values");
        plain.reserve(n);
        for(int i=0;i<n;++i){
            const T &v=values[i];
            if(!QtLayerHost::ValidSample(v))return -1;
            plain.push_back(v);
        }
        if(!matches(ctx,n,times.data(),plain.data(),int(n*sizeof(T))))return -1;
    }else if(!packed || !matches(ctx,n,times.data(),packed->Get(),packed->Length()))return -1;

    // CopyLayer copies the packed bytes too. No settings, compression state
    // or values of the live layer are changed until structural reload.
    CDisableUndoScopeGuard guard;
    auto work=static_cast<CDmeTypedLog<T>*>(CDmeLog::CreateLog(source->GetDataType(),DMFILEID_INVALID));
    if(!work)return -1;
    QtLayerFlatten::Scratch cleanup{work,{}};
    auto layer=work->GetLayer(0);
    if(!layer)return -1;
    cleanup.layers.push_back(layer->GetHandle());
    layer->CopyLayer(source);
    if(compress){
        layer->Compress();
        if(!layer->IsCompressed())return 0;
        CDmAttribute *field=layer->GetAttribute("compressed");
        const auto &block=field->GetValue<CUtlBinaryBlock>();
        if(!CheckTransformStream(block,n))return -1;
        for(int i=0;i<n;++i){
            T value=layer->GetKeyValue(i);
            if(!QtLayerHost::ValidSample(value) || !Close(plain[i],value))return 0;
        }
        send(ctx,block.Get(),block.Length());
    }else{
        layer->Decompress();
        CDmrArrayConst<T> values(layer,"values");
        if(layer->IsCompressed() || values.Count()!=n)return -1;
        plain.reserve(n);
        for(int i=0;i<n;++i){
            const T &v=values[i];
            if(!QtLayerHost::ValidSample(v))return -1;
            plain.push_back(v);
        }
        send(ctx,plain.data(),int(n*sizeof(T)));
    }
    return 1;
}
}

int QtLayerStorage(void *film,const void *elementId){
    return QtLayerCompression::Gather(QtLayerCompression::Find(film,elementId),nullptr,nullptr);
}
void QtGatherLayerIds(void *film,const void *elementId,void *ctx,void (*send)(void*,const void*,bool)){
    if(send)QtLayerCompression::Gather(QtLayerCompression::Find(film,elementId),ctx,send);
}
int QtConvertLayer(void *film,const void *layerId,bool compress,void *ctx,
                   void (*send)(void*,const void*,int),bool (*matches)(void*,int,const void*,const void*,int)){
    auto e=QtLayerCompression::Find(film,layerId);
    if(!e || !send || !matches)return -1;
    if(auto layer=CastElement<CDmeTypedLogLayer<Vector>>(e))
        return QtLayerCompression::Convert(layer,compress,ctx,send,matches);
    if(auto layer=CastElement<CDmeTypedLogLayer<Quaternion>>(e))
        return QtLayerCompression::Convert(layer,compress,ctx,send,matches);
    return -1;
}
