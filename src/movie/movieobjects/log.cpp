// SFM log extensions for the ordinary VC10 link. See README for compatibility scope.
#include <new>
#include "movieobjects/dmelog.h"
#include "movieobjects/dmechannel.h"
#include "tier1/checksum_crc.h"

// Same explicit specializations as movieobjects/dmelog.cpp, including quaternion SLERP.
template<class T> T Interpolate(float,const T&,const T&,LogComponents_t);

// Inline storage follows the recovered IFM preset layout in shared/variant_arrays.cpp.
class CDmVariant {
public:
    DmAttributeType_t type;
    alignas(void*) char data[64];
    void Set(DmAttributeType_t next, const void *value);
};
static_assert(sizeof(CDmVariant)==72,"SFM variant ABI");
template<class V> static void VariantOp(void *ptr,const void *value,bool construct) {
    static_assert(sizeof(V)<=64,"value too large for inline variant");
    if(!construct) { static_cast<V*>(ptr)->~V(); return; }
    V *dst=new(ptr) V();
    if(value) *dst=*static_cast<const V*>(value);
}
static void DispatchVariant(DmAttributeType_t type,void *dst,const void *value,bool construct) {
#define ACT(code,ty) case code: VariantOp<ty>(dst,value,construct); break
#define BOTH(code,ty) ACT(code,ty); ACT(code##_ARRAY,CUtlVector<ty>)
    switch(type) {
        ACT(AT_ELEMENT,DmElementAttribute_t); ACT(AT_ELEMENT_ARRAY,DmElementArray_t);
        BOTH(AT_INT,int); BOTH(AT_FLOAT,float); BOTH(AT_BOOL,bool); BOTH(AT_STRING,CUtlSymbolLarge);
        BOTH(AT_VOID,CUtlBinaryBlock); BOTH(AT_TIME,DmeTime_t); BOTH(AT_COLOR,Color);
        BOTH(AT_VECTOR2,Vector2D); BOTH(AT_VECTOR3,Vector); BOTH(AT_VECTOR4,Vector4D);
        BOTH(AT_QANGLE,QAngle); BOTH(AT_QUATERNION,Quaternion); BOTH(AT_VMATRIX,VMatrix);
    }
#undef BOTH
#undef ACT
}
void CDmVariant::Set(DmAttributeType_t next,const void *value) {
    if (type==next && value==data) return;
    DispatchVariant(type,data,NULL,false);
    type=next;
    DispatchVariant(type,data,value,true);
}

bool CDmElement::GetValue(const char *name, CDmVariant &value) const {
    const CDmAttribute *attr=GetAttribute(name);
    if(!attr || attr->GetType()==AT_UNKNOWN) return false;
    value.Set(attr->GetType(),attr->GetValueUntyped());
    return true;
}
CDmAttribute *CDmElement::SetValue(const char *name,const CDmVariant &value,bool create) {
    if(value.type<=AT_UNKNOWN || value.type>=AT_TYPE_COUNT) return NULL;
    CDmAttribute *attr=FindAttribute(name);
    if(!attr && create) attr=CreateAttribute(name,value.type);
    if(attr) attr->SetValue(value.type,static_cast<const void *>(value.data));
    return attr;
}

template<class V> static void ReverseSamples(CUtlVector<V> &v) {
    for(int a=0,b=v.Count()-1; a<b; ++a,--b) {
        V tmp=v[a]; v[a]=v[b]; v[b]=tmp;
    }
}
// Captures offsets from the Win32 sample-restore code. The final vector starts at 0x2c.
class CLogLayerSampleData {
public:
    virtual ~CLogLayerSampleData() {}
    virtual DmAttributeType_t GetDataType() const=0;
    CUtlVector<DmeTime_t> times;
    CUtlVector<int> curves;
};
template<class T> class LogSamples:public CLogLayerSampleData {
public:
    DmAttributeType_t GetDataType() const { return CDmAttributeInfo<T>::AttributeType(); }
    CUtlVector<T> values;
};
static_assert(sizeof(CLogLayerSampleData)==sizeof(void*)+sizeof(CUtlVector<int>)*2,"SFM snapshot layout");

void CDmeLogLayer::DestroySampleDataCopy(CLogLayerSampleData *&data) {
    delete data;
    data=NULL;
}

template<class T>
CLogLayerSampleData *CDmeTypedLogLayer<T>::CreateSampleDataCopy() const
{
    const_cast<CDmeTypedLogLayer<T>*>(this)->Decompress();
    LogSamples<T>* out=new LogSamples<T>();
    out->times.CopyArray(m_times.Base(),m_times.Count());
    out->curves.CopyArray(m_CurveTypes.Base(),m_CurveTypes.Count());
    out->values.CopyArray(m_values.Base(),m_values.Count());
    return out;
}

template<class T>
void CDmeTypedLogLayer<T>::RestoreSampleData(CLogLayerSampleData *&src,bool swap)
{
    if(!src || src->GetDataType()!=GetDataType()) return;
    Decompress();
    LogSamples<T> *in=static_cast<LogSamples<T>*>(src);
    if(swap) {
        m_values.SwapArray(in->values);
        m_times.SwapArray(in->times);
        m_CurveTypes.SwapArray(in->curves);
    } else {
        m_values.CopyArray(in->values.Base(),in->values.Count());
        m_times.CopyArray(in->times.Base(),in->times.Count());
        m_CurveTypes.CopyArray(in->curves.Base(),in->curves.Count());
    }
    m_lastKey=0;
    DestroySampleDataCopy(src);
}

template<class T>
void CDmeTypedLogLayer<T>::CopyLayerReverse(const CDmeLogLayer *src,DmeTime_t offset)
{
    if (!src || src->GetDataType()!=GetDataType()) return;
    CLogLayerSampleData *copy=src->CreateSampleDataCopy();
    if(!copy) return;
    LogSamples<T> *s=static_cast<LogSamples<T>*>(copy);
    for (int i=0;i<s->times.Count();++i) s->times[i]=offset-s->times[i];
    ReverseSamples(s->times); ReverseSamples(s->curves); ReverseSamples(s->values);
    RestoreSampleData(copy,true);
}

template<class T>
int CDmeTypedLogLayer<T>::ComputeCRC() const
{
    const_cast<CDmeTypedLogLayer<T>*>(this)->Decompress();
    CRC32_t crc;
    CRC32_Init(&crc);
    if(m_times.Count()) CRC32_ProcessBuffer(&crc,m_times.Base(),m_times.Count()*sizeof(DmeTime_t));
    if(m_CurveTypes.Count()) CRC32_ProcessBuffer(&crc,m_CurveTypes.Base(),m_CurveTypes.Count()*sizeof(int));
    if(m_values.Count()) CRC32_ProcessBuffer(&crc,m_values.Base(),m_values.Count()*sizeof(T));
    CRC32_Final(&crc);
    return int(crc);
}

template<class T>
CDmeLogLayer *CDmeTypedLog<T>::CreateTempLayer()
{
    CDmeLogLayer *layer=CreateLayer<T>(NULL);
    if(layer) layer->SetOwnerLog(this);
    return layer;
}

template<class T>
const T &CDmeTypedLog<T>::GetValueSkippingTopmostLayer(DmeTime_t time) const
{
    return GetValueBelowLayer(time,GetTopmostLayer());
}

template<class T>
void CDmeTypedLog<T>::SetKey(DmeTime_t time,const T& value,SegmentInterpolation_t,int curve)
{
    SetKey(time,value,curve);
}
template<class T>
int CDmeTypedLog<T>::InsertKey(DmeTime_t time,const T& value,SegmentInterpolation_t,int curve,bool exact)
{
    return InsertKey(time,value,curve,exact);
}
template<class T>
int CDmeTypedLogLayer<T>::InsertKey(DmeTime_t time,const T& value,SegmentInterpolation_t,int curve,bool exact)
{
    return InsertKey(time,value,curve,exact);
}

template<class T>
void CDmeTypedLogLayer<T>::ReplaceKeys(const CUtlVector<DmeTime_t>& times,const CUtlVector<T>& values)
{
    if(times.Count()!=values.Count()) return;
    for(int i=1;i<times.Count();++i) if(times[i]<=times[i-1]) return;
    if (GetOwnerLog() && IsUsingCurveTypes()) {
        ClearKeys();
        for(int j=0;j<times.Count();++j) InsertKey(times[j],values[j],CURVE_DEFAULT,true);
    } else SetAllKeys(times,values);
    m_lastKey=0;
}

template<class T>
void CDmeTypedLogLayer<T>::GetKeysInTimeRange(DmeTime_t begin,DmeTime_t end,CUtlVector<DmeTime_t>& times,CUtlVector<T>& values,bool force) const
{
    times.RemoveAll(); values.RemoveAll();
    if(end<begin || !GetKeyCount()) return;
    if(force) {times.AddToTail(begin); values.AddToTail(GetValue(begin));}
    for(int i=0;i<GetKeyCount();++i) {
        DmeTime_t t=GetKeyTime(i);
        if(t>end) break;
        if(t<begin || (force && (t==begin || t==end))) continue;
        times.AddToTail(t); values.AddToTail(GetKeyValue(i));
    }
    if(force && end!=begin) {times.AddToTail(end); values.AddToTail(GetValue(end));}
}
template<class T>
void CDmeTypedLogLayer<T>::GetKeysInTimeRange(DmeTime_t begin,DmeTime_t end,CUtlVector<DmeTime_t>& times,CDmVariant &variant,bool force) const
{
    CUtlVector<T> values;
    GetKeysInTimeRange(begin,end,times,values,force);
    variant.Set(CDmAttributeInfo<CUtlVector<T> >::AttributeType(),&values);
}




static int Bound(const CDmeLogLayer &l,DmeTime_t t,bool upper) {
    int low=0,high=l.GetKeyCount();
    while(low<high) {
        const int i=low+(high-low)/2;
        const DmeTime_t at=l.GetKeyTime(i);
        if(at<t || (upper && at==t)) low=i+1;
        else high=i;
    }
    return low;
}
int CDmeLogLayer::FindKey(DmeTime_t time) const { return Bound(*this,time,true)-1; }
int CDmeLog::FindKey(DmeTime_t time) const {
    const int index=FindLayerForTime(time);
    return index<0 ? -1 : GetLayer(index)->FindKey(time);
}
void CDmeLogLayer::GetKeysInTimeRange(DmeTime_t start,DmeTime_t end,int *first,int *count) const {
    int begin=Bound(*this,start,false);
    if(first) *first=begin;
    if(count) *count=end<start ? 0 : Bound(*this,end,true)-begin;
}
bool CDmeLogLayer::AreKeysInTimeRange(DmeTime_t start,DmeTime_t end) const {
    int c; GetKeysInTimeRange(start,end,NULL,&c); return c!=0;
}
void CDmeLogLayer::RemoveKeysInsideRange(DmeTime_t begin,DmeTime_t end,bool boundary) {
    if(end<begin || !GetKeyCount()) return;
    if(boundary) {
        InsertKeyAtTime(begin); InsertKeyAtTime(end);
    }
    int lo=Bound(*this,begin,boundary), hi=Bound(*this,end,!boundary);
    if(hi>lo) RemoveKey(lo,hi-lo);
}
void CDmeLogLayer::OffsetSampleTimes(DmeTime_t delta) {
    for(int i=0;i<GetKeyCount();++i) SetKeyTime(i,GetKeyTime(i)+delta);
}
void CDmeLog::OffsetSampleTimes(DmeTime_t delta) {
    for (int i=0;i<GetNumLayers();++i) if(auto layer=GetLayer(i)) layer->OffsetSampleTimes(delta);
}
void CDmeLogLayer::FixOverlappingKeyTimes(int begin,int end) {
    ResolveDuplicateKeyTimes(begin,end);
}
static bool Bounded(DmeTime_t t) {
    return t!=DMETIME_MINTIME && t!=DMETIME_MAXTIME && t!=DMETIME_INVALID;
}
template<class T> static T ReadSample(CDmeTypedLogLayer<T> *layer,DmeTime_t time,CDmeChannel *channel) {
    T value;
    if(channel && channel->GetInputValue(value)) return value;
    if(layer->GetKeyCount()) return layer->GetValue(time);
    CDmeTypedLog<T> *owner=static_cast<CDmeTypedLog<T>*>(layer->GetOwnerLog());
    if(owner) {
        if(owner->GetKeyCount()) return owner->GetValue(time);
        if(owner->HasDefaultValue()) return owner->GetDefaultValue();
    }
    CDmAttributeInfo<T>::SetDefaultValue(value);
    return value;
}
template<class T>
void CDmeTypedLogLayer<T>::AddKeyIfEmpty(DmeTime_t time,CDmeChannel *channel)
{
    if(!GetKeyCount()) {
        if(!Bounded(time)) time=DMETIME_ZERO;
        T value=ReadSample(this,time,channel);
        InsertKey(time,value,CURVE_DEFAULT,true);
    }
}
template<class T>
void CDmeTypedLogLayer<T>::AddKeyIfEmpty(const DmeTime_t *times,CDmeChannel *channel)
{
    if(GetKeyCount()) return;
    for(int i=0;times && i<4;++i) if(Bounded(times[i])) { AddKeyIfEmpty(times[i],channel); return; }
    AddKeyIfEmpty(DMETIME_ZERO,channel);
}
template<class T>
void CDmeTypedLogLayer<T>::ClearAndAddSampleAtTime(DmeTime_t time,CDmeChannel *channel)
{
    T v=ReadSample(this,time,channel);
    ClearKeys(); InsertKey(time,v,CURVE_DEFAULT,true);
}
template<class T>
void CDmeTypedLogLayer<T>::InsertKeysAtTimeSelectionEdges(const DmeTime_t *times,int &left,int &holdLeft,int &holdRight,int &right,CDmeChannel *channel)
{
    AddKeyIfEmpty(times,channel);
    int *indices[]={&left,&holdLeft,&holdRight,&right};
    for(int i=0;i<4;++i) {
        if(!Bounded(times[i])) *indices[i]=i<2 ? 0 : GetKeyCount()-1;
        else {
            const T value=GetValue(times[i]);
            *indices[i]=InsertKey(times[i],value,CURVE_DEFAULT,true);
        }
    }
}
static float Unit(float f) { return f<0?0:(f>1?1:f); }
static float Fraction(DmeTime_t t,DmeTime_t a,DmeTime_t b) {
    double start=a.GetTenthsOfMS();
    double span=b.GetTenthsOfMS()-start;
    return span>0 ? Unit(float((t.GetTenthsOfMS()-start)/span)) : (t>=a ? 1.f:0.f);
}
static float Weight(DmeTime_t t,const TimeSelection_t &sel) {
    if(t<sel[0] || t>sel[3]) return 0;
    if(t<sel[1]) return Fraction(t,sel[0],sel[1]);
    if(t>sel[2]) return 1-Fraction(t,sel[2],sel[3]);
    return 1;
}

template<class T>
void CDmeTypedLogLayer<T>::InsertKeysAndSteady(const DmeTime_t *times,float amount,CDmeChannel *channel)
{
    int a,b,c,d; InsertKeysAtTimeSelectionEdges(times,a,b,c,d,channel);
    if(b<0 || c<b) return;
    const T first=GetKeyValue(b), last=GetKeyValue(c);
    for(int i=b+1;i<c;++i) {
        float t=Fraction(GetKeyTime(i),GetKeyTime(b),GetKeyTime(c));
        const T v=Interpolate(t,first,last,LOG_COMPONENTS_ALL);
        SetKeyValue(i,Interpolate(Unit(amount),GetKeyValue(i),v,LOG_COMPONENTS_ALL));
    }
}

void CDmeLogLayer::InsertKeysAndRetimeRegion(const DmeTime_t * const times,DmeTime_t shift,CDmeChannel *channel) {
    int a,b,c,d; InsertKeysAtTimeSelectionEdges(times,a,b,c,d,channel);
    if(a<0 || a>d) return;
    TimeSelection_t from,to;
    for(int i=0;i<4;++i) from[i]=to[i]=times[i];
    if(Bounded(times[1])) to[1]+=shift;
    if(Bounded(times[2])) to[2]+=shift;
    if(to[1]>=to[0] && to[2]<=to[3]) RescaleSamplesInTimeSelection(from,to);
}
void CDmeLogLayer::InsertKeysAndHoldOrRelease(const DmeTime_t * const times,float amount,bool hold,CDmeChannel *channel) {
    int a,b,c,d; InsertKeysAtTimeSelectionEdges(times,a,b,c,d,channel);
    if(b<0 || c<=b) return;
    DmeTime_t start=GetKeyTime(b),end=GetKeyTime(c);
    for(int i=b+1;i<c;++i) {
        float t=Fraction(GetKeyTime(i),start,end);
        float adjusted=hold ? (1-(1-t)*(1-t)) : t*t;
        SetKeyTime(i,start+(end-start)*(t+(adjusted-t)*Unit(amount)));
    }
    FixOverlappingKeyTimes(b,c);
}

template<class T>
void CDmeTypedLogLayer<T>::Resample(double interval,double offset,bool force,DmeTime_t first,DmeTime_t last,int *begin,int *end)
{
    if(begin) *begin=-1;
    if(end) *end=-1;
    if(!GetKeyCount() || !(interval>0.0) || last<first) return;
    if(!force || !Bounded(first)) if(first<GetBeginTime(false)) first=GetBeginTime(false);
    if(!force || !Bounded(last)) if(last>GetEndTime(false)) last=GetEndTime(false);
    if(last<first) return;
    interval=interval<0.0001 ? 0.0001 : interval;
    double grid=ceil((first.GetTenthsOfMS()*0.0001-offset)/interval);
    double limit=floor((last.GetTenthsOfMS()*0.0001-offset)/interval);
    CUtlVector<DmeTime_t> t;
    CUtlVector<T> v;
    for(int i=0;i<GetKeyCount() && GetKeyTime(i)<first;++i){
        t.AddToTail(GetKeyTime(i)); v.AddToTail(GetKeyValue(i));
    }
    if(begin) *begin=t.Count();
    t.AddToTail(first); v.AddToTail(GetValue(first));
    for(double index=grid;index<=limit && index+1>index;++index) {
        DmeTime_t at(index*interval+offset);
        if(at<=t.Tail() || at>=last) continue;
        t.AddToTail(at); v.AddToTail(GetValue(at));
    }
    if(last!=first) { t.AddToTail(last); v.AddToTail(GetValue(last)); }
    if(end) *end=t.Count()-1;
    for(int j=Bound(*this,last,true);j<GetKeyCount();++j){
        t.AddToTail(GetKeyTime(j)); v.AddToTail(GetKeyValue(j));
    }
    ReplaceKeys(t,v);
}

template<class T>
void CDmeTypedLog<T>::Resample(double interval,double offset,bool force,DmeTime_t first,DmeTime_t last,int *begin,int *end)
{
    for(int i=0;i<GetNumLayers();++i)
        GetLayer(i)->Resample(interval,offset,force,first,last,begin,end);
}


template<class T> static T Rounded(const CDmeTypedLogLayer<T> &l,DmeTime_t t,DmeTime_t frame) {
    const T a=l.GetValue(t-frame),b=l.GetValue(t),c=l.GetValue(t+frame);
    return Interpolate(0.5f,b,Interpolate(0.5f,a,c,LOG_COMPONENTS_ALL),LOG_COMPONENTS_ALL);
}

template<class T>
void CDmeTypedLogLayer<T>::BlendTowardsRoundFilter(int first,int last,DmeTime_t frameTime,const TimeSelection_t &sel,float blend,LogComponents_t mask)
{
    first=MAX(0,first); last=MIN(GetKeyCount()-1,last);
    CUtlVector<T> target;
    for(int i=first;i<=last;++i) target.AddToTail(Rounded(*this,GetKeyTime(i),frameTime));
    for(int i=first;i<=last;++i)
        SetKeyValue(i,Interpolate(Unit(blend*Weight(GetKeyTime(i),sel)),GetKeyValue(i),target[i-first],mask));
}

template<class T>
void CDmeTypedLogLayer<T>::GaussianFilter(int first,int last,int radius,const TimeSelection_t &sel,float blend,LogComponents_t mask)
{
    first=MAX(0,first); last=MIN(GetKeyCount()-1,last);
    radius=MIN(radius,GetKeyCount()-1);
    if(radius<=0) return;
    const double sigma=radius*0.5;
    CUtlVector<float> weights;
    for(int j=0;j<=radius;++j) weights.AddToTail(float(exp(-0.5*(j/sigma)*(j/sigma))));
    CUtlVector<T> target;
    for(int i=first;i<=last;++i) {
        T avg=GetKeyValue(i);
        float total=1;
        for(int j=MAX(0,i-radius);j<=MIN(GetKeyCount()-1,i+radius);++j) if(j!=i) {
            float w=weights[abs(j-i)];
            total+=w;
            avg=Interpolate(w/total,avg,GetKeyValue(j),LOG_COMPONENTS_ALL);
        }
        target.AddToTail(avg);
    }
    for(int i=first;i<=last;++i)
        SetKeyValue(i,Interpolate(Unit(blend*Weight(GetKeyTime(i),sel)),GetKeyValue(i),target[i-first],mask));
}

template<class T> static void BlendSamples(CDmeTypedLogLayer<T> &layer,int first,int last,const TimeSelection_t &sel,
    const CUtlVector<DmeTime_t>& times,const CUtlVector<T>& values,float blend,LogComponents_t mask,bool smooth) {
    if(!times.Count() || times.Count()!=values.Count()) return;
    for(int j=1;j<times.Count();++j) if(times[j]<times[j-1]) return;
    int j=0;
    first=MAX(0,first); last=MIN(layer.GetKeyCount()-1,last);
    for(int i=first;i<=last;++i) {
        DmeTime_t t=layer.GetKeyTime(i);
        float w=Unit(Weight(t,sel)*blend);
        if(!w) continue;
        while(j+1<times.Count() && times[j+1]<=t) ++j;
        T v=values[j];
        if(j+1<times.Count()) {
            float f=Fraction(t,times[j],times[j+1]);
            if(smooth) f=f*f*(3.f-2.f*f);
            v=Interpolate(f,v,values[j+1],LOG_COMPONENTS_ALL);
        }
        layer.SetKeyValue(i,Interpolate(w,layer.GetKeyValue(i),v,mask));
    }
}

template<class T>
void CDmeTypedLogLayer<T>::BlendTowardsSpline(int first,int last,const CUtlVector<DmeTime_t>& times,const TimeSelection_t &sel,float blend,LogComponents_t mask)
{
    if(!GetKeyCount()) return;
    CUtlVector<T> values;
    for(int i=0;i<times.Count();++i) values.AddToTail(GetValue(times[i]));
    BlendSamples(*this,first,last,sel,times,values,blend,mask,true);
}

template<class T>
void CDmeTypedLogLayer<T>::BlendTowardsPastedSamples(const TimeSelection_t &sel,const CUtlVector<DmeTime_t> &times,const CUtlVector<T> &values,float blend,LogComponents_t mask)
{
    BlendSamples(*this,0,GetKeyCount()-1,sel,times,values,blend,mask,false);
}

template<class T>
void CDmeTypedLogLayer<T>::BlendTowardsPastedSamples(const TimeSelection_t &sel,const CUtlVector<DmeTime_t> &times,const CDmVariant &values,float blend,LogComponents_t mask)
{
    if(values.type==CDmAttributeInfo<CUtlVector<T> >::AttributeType())
        BlendTowardsPastedSamples(sel,times,*reinterpret_cast<const CUtlVector<T>*>(values.data),blend,mask);
    else if(values.type==CDmAttributeInfo<T>::AttributeType()) {
        CUtlVector<T> v;
        for(int i=0;i<times.Count();++i) v.AddToTail(*reinterpret_cast<const T*>(values.data));
        BlendTowardsPastedSamples(sel,times,v,blend,mask);
    }
}

template<class T>
void CDmeTypedLog<T>::SmoothDeleteUsingTimeSelection(const DmeLog_TimeSelection_t& params,DmeTime_t edgeWidth,const CDmeLogLayer *base,CDmeLogLayer *out,CDmeLogLayer *resample,DmeTime_t baseOffset,bool onlyHandles)
{
    if(!base || !out || base->GetDataType()!=out->GetDataType() || base->GetDataType()!=CDmAttributeInfo<T>::AttributeType()) return;
    if(resample && resample->GetDataType()!=base->GetDataType()) return;
    const CDmeTypedLogLayer<T> *src=static_cast<const CDmeTypedLogLayer<T>*>(base);
    const CDmeTypedLogLayer<T> *grid=resample ? static_cast<CDmeTypedLogLayer<T>*>(resample) : src;
    CDmeTypedLogLayer<T> *dest=static_cast<CDmeTypedLogLayer<T>*>(out);
    CUtlVector<DmeTime_t> times;
    CUtlVector<T> values;
    if(src->GetKeyCount()) for(int i=0;i<grid->GetKeyCount();++i) {
        DmeTime_t t=grid->GetKeyTime(i);
        const T v=grid->GetKeyValue(i);
        float amount=Unit(params.GetAmountForTime(t)*params.m_flIntensity);
        if(onlyHandles && t>params.m_nTimes[1] && t<params.m_nTimes[2]) amount=0;
        times.AddToTail(t);
        values.AddToTail(amount ? Interpolate(amount,v,Rounded(*src,t+baseOffset,edgeWidth),params.m_nComponentFlags) : v);
    }
    dest->ReplaceKeys(times,values);
}

#include "specialize.inc"
