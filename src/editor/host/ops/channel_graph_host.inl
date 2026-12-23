// The property delegate reads evaluated values, not raw key payloads.
// Avoid CDmeChannel::GetLog, which may create a log on a pass-through channel.
int QtChannelTime(void *film,const void *id){
    auto ch=CastElement<CDmeChannel>(QtLayerCompression::Find(film,id));
    return ch?ch->GetCurrentTime().GetTenthsOfMS():INT_MIN;
}
// Resolve the channel through the live layer's owning log. A shared log has
// no unique channel identity, so do not guess which reference owns this row.
bool QtGraphChannelNames(const QtLog &binding,void *guid,char *channel,int channelCapacity,char *attribute,int attributeCapacity){
    if(!channel || channelCapacity<=0 || !attribute || attributeCapacity<=0)return false;
    channel[0]=attribute[0]='\0';
    auto layer=static_cast<CDmeLogLayer*>(binding.layer);
    auto log=layer?layer->GetOwnerLog():nullptr;
    if(!log)return false;
    CDmeChannel *found=nullptr;
    for(auto it=g_pDataModel->FirstAttributeReferencingElement(log->GetHandle());
        it!=DMATTRIBUTE_REFERENCE_ITERATOR_INVALID;it=g_pDataModel->NextAttributeReferencingElement(it)){
        auto field=g_pDataModel->GetAttribute(it);
        if(!field || stricmp(field->GetName(),"log") || field->GetType()!=AT_ELEMENT)continue;
        auto candidate=CastElement<CDmeChannel>(field->GetOwner());
        if(!candidate || candidate->GetFileId()!=log->GetFileId())continue;
        if(found && found!=candidate)return false;
        found=candidate;
    }
    if(!found)return false;
    auto from=found->GetFromAttribute();
    const char *name=found->GetName(),*attr=from?from->GetName():"";
    if(!name || !attr || strlen(name)>=size_t(channelCapacity) || strlen(attr)>=size_t(attributeCapacity))return false;
    memcpy(guid,&found->GetId(),16);
    memcpy(channel,name,strlen(name)+1);memcpy(attribute,attr,strlen(attr)+1);
    return true;
}
namespace QtChannelPlot {
static int Width(DmAttributeType_t type){
    switch(type){
    case AT_INT:case AT_FLOAT:case AT_BOOL:case AT_TIME:return 1;
    case AT_VECTOR2:return 2;
    case AT_VECTOR3:case AT_QANGLE:return 3;
    case AT_COLOR:case AT_VECTOR4:case AT_QUATERNION:return 4;
    case AT_VMATRIX:return 16;
    default:return 0;
    }
}
static bool Readable(CDmeLogLayer *layer,CDmeLog *owner){
    if(!layer || !owner || layer->GetOwnerLog()!=owner ||
       layer->GetDataType()!=owner->GetDataType() || layer->GetFileId()!=owner->GetFileId())return false;
    if(!layer->GetKeyCount())return true;
    const CUtlBinaryBlock *packed=nullptr;
    if(auto v=CastElement<CDmeTypedLogLayer<Vector>>(layer))return TransformEncoding(v,packed);
    if(auto q=CastElement<CDmeTypedLogLayer<Quaternion>>(layer))return TransformEncoding(q,packed);
    if(layer->IsCompressed())return false;
    if(auto f=CastElement<CDmeFloatLogLayer>(layer)){
        if(!QtLayerFlatten::Encoding(f))return false;
        if(owner->IsUsingCurveTypes()){
            auto log=CastElement<CDmeTypedLog<float>>(owner);
            if(!log || !CastElement<CDmeTypedCurveInfo<float>>(log->GetCurveInfo()) ||
               !QtLayerFlatten::CurveLimits(log))return false;
        }
        return true;
    }
    auto values=layer->GetAttribute("values");
    if(!values || values->GetType()!=ValueTypeToArrayType(owner->GetDataType()) ||
       CDmrGenericArrayConst(values).Count()!=layer->GetKeyCount())return false;
    if(owner->IsUsingCurveTypes()){
        CDmrArrayConst<int> words(layer,"curvetypes");
        if(words.Count()!=layer->GetKeyCount())return false;
        for(int i=0;i<words.Count();++i)if(!QtFloatHost::ValidWord(words[i]))return false;
    }
    return true;
}
}
bool QtChannelSeries(void *film,const void *id,bool dump,void *ctx,
                     void (*send)(void*,const char*,int,int,const int*,const float*)){
    using namespace QtChannelPlot;
    auto element=QtLayerCompression::Find(film,id);
    if(!element || !send)return false;
    auto channel=CastElement<CDmeChannel>(element);
    auto single=CastElement<CDmeFloatLogLayer>(element);
    CDmeLog *log=dump?(single?single->GetOwnerLog():nullptr):
                     (channel?channel->GetValueElement<CDmeLog>("log"):nullptr);
    if(!log || log->GetFileId()!=element->GetFileId() || !log->GetNumLayers())return false;
    int width=Width(log->GetDataType());
    if(!width)return false;
    std::vector<int> times;
    for(int i=0;i<(dump?1:log->GetNumLayers());++i){
        CDmeLogLayer *layer=dump?single:log->GetLayer(i);
        if(!Readable(layer,log))return false;
        int n=layer->GetKeyCount();
        if(!n){
            if(!dump && log->IsUsingCurveTypes() && (i==0 || layer->IsLeftInfinite() || layer->IsRightInfinite()))return false;
            continue;
        }
        int last=INT_MIN;
        for(int j=0;j<n;++j){
            int t=layer->GetKeyTime(j).GetTenthsOfMS();
            if(t==INT_MAX || t<=last)return false;
            last=t;
            if(i && !j && !layer->IsLeftInfinite() && t>INT_MIN+1)times.push_back(t-1);
            times.push_back(t);
            if(i && j==n-1 && !layer->IsRightInfinite() && t<INT_MAX-1)times.push_back(t+1);
        }
    }
    if(!dump && log->GetNumLayers()>1){
        std::sort(times.begin(),times.end());
        times.erase(std::unique(times.begin(),times.end()),times.end());
    }
    if(times.size()>size_t(INT_MAX)/width)return false;
    std::vector<float> values;values.reserve(times.size()*width);
    for(int t:times)for(int c=0;c<width;++c){
        float value=dump?single->GetValue(DmeTime_t(t)):log->GetComponent(DmeTime_t(t),c);
        if(!IsFinite(value))return false;
        values.push_back(value);
    }
    send(ctx,element->GetName(),width,int(times.size()),times.data(),values.data());
    return true;
}
