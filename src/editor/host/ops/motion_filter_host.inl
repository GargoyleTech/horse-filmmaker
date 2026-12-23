#include "vstdlib/random.h"
#include "movieobjects/proceduralpresets.h"
static int MotionInterpolator(int type);
static void ReadMotionDefaults(CDmElement *root){
    MotionRecipe r;
    auto settings=root?root->GetValueElement<CDmElement>("settings"):nullptr;
    if(settings){
        if(auto p=settings->GetValueElement<CDmElement>("proceduralPresets")){
            r.jitter=p->GetValue<float>("jitterscale",r.jitter);
            r.smooth=p->GetValue<float>("smoothscale",r.smooth);
            r.positionJitter=p->GetValue<float>("jitterscale_vector",r.positionJitter);
            r.positionSmooth=p->GetValue<float>("smoothscale_vector",r.positionSmooth);
            r.jitterPasses=p->GetValue<int>("jitteriterations",r.jitterPasses);
            r.smoothPasses=p->GetValue<int>("smoothiterations",r.smoothPasses);
            r.stagger=p->GetValue<DmeTime_t>("staggerinterval",DmeTime_t(r.stagger)).GetTenthsOfMS();
        }
        if(auto p=settings->GetValueElement<CDmElement>("timeSelection")){
            MotionRange range;
            r.selection.enabled=p->GetValue<bool>("enabled",false);
            r.selection.relative=p->GetValue<bool>("relative",false);
            for(int i=0;i<4;++i)
                range.ticks[i]=p->GetValue<DmeTime_t>(MotionRange::field(i),DmeTime_t(range.ticks[i])).GetTenthsOfMS();
            if(range.valid())for(int i=0;i<4;++i)r.selection.ticks[i]=range.ticks[i];
            r.interval=p->GetValue<DmeTime_t>("resampleinterval",DmeTime_t(r.interval)).GetTenthsOfMS();
            r.falloff[0]=MotionInterpolator(p->GetValue<int>("interpolator_left",r.falloff[0]));
            r.falloff[1]=MotionInterpolator(p->GetValue<int>("interpolator_right",r.falloff[1]));
        }
    }
    QtMotionDefaults(r);
}
// Already evaluated samples must not inherit the live log's curveInfo,
// default interpolation, edge samples or float limits.
static int MotionInterpolator(int type){
    return type>=0 && type<NUM_INTERPOLATE_TYPES?type:INTERPOLATE_LINEAR_INTERP;
}
float QtMotionFalloff(float fraction,int type){
    float amount=ComputeInterpolationFactor(clamp(fraction,0.f,1.f),MotionInterpolator(type));
    return clamp(amount,0.f,1.f);
}

// Defined in movieobjects/dmelog.cpp. Use its actual per-type spline kernels.
template<class T> T Curve_Interpolate(float,DmeTime_t[4],const T[4],int[4],float,float);
template<> float Curve_Interpolate(float,DmeTime_t[4],const float[4],int[4],float,float);
template<> Vector Curve_Interpolate(float,DmeTime_t[4],const Vector[4],int[4],float,float);
template<> Quaternion Curve_Interpolate(float,DmeTime_t[4],const Quaternion[4],int[4],float,float);

namespace QtMotionHost {
static float Distance(float a,float b){return fabsf(a-b);}
static float Distance(const Vector &a,const Vector &b){return (a-b).Length();}
static float Distance(Quaternion a,Quaternion b){
    // The linked Subtract<Quaternion> returns its first operand. Measure
    // shortest rotation instead, with zero travel between q and -q.
    QuaternionNormalize(a);QuaternionNormalize(b);
    float diff=0,sum=0;
    for(int i=0;i<4;++i){
        float d=a[i]-b[i],s=a[i]+b[i];
        diff+=d*d;sum+=s*s;
    }
    return 4.f*atan2f(sqrtf(MIN(diff,sum)),sqrtf(MAX(diff,sum)));
}

// InsertKey merges identical times. Keep retiming results in input order
// until the caller blends the times and resolves coincident target ticks.
template<class T> static bool Retime(const MotionFilter &f,const DmeLog_TimeSelection_t &sel,
        const CUtlVector<DmeTime_t> &times,const CUtlVector<T> &values,
        CUniformRandomStream &rng,CUtlVector<DmeTime_t> &result){
    const auto &e=sel.m_nTimes;
    int n=times.Count();
    float total=0,running=0,stretch[2]={1,1};
    DmeTime_t offset=DMETIME_ZERO;
    if(f.preset==PROCEDURAL_PRESET_STEADY && n>2){
        for(int i=1;i<n;++i)total+=Distance(values[i-1],values[i]);
        if(!IsFinite(total))return false;
    }else if(f.preset==PROCEDURAL_PRESET_STAGGER){
        if(f.stagger<0 || f.stagger>INT_MAX/2-1)return false;
        int shift=rng.RandomInt(-f.stagger,f.stagger);
        offset=DmeTime_t(clamp(shift,f.edge[0]-f.edge[1],f.edge[3]-f.edge[2]));
        if(e[1]>e[0])stretch[0]=(e[1]+offset-e[0])/(e[1]-e[0]);
        if(e[3]>e[2])stretch[1]=(e[3]-(e[2]+offset))/(e[3]-e[2]);
    }
    for(int i=0;i<n;++i){
        DmeTime_t t=times[i];
        if(f.preset==PROCEDURAL_PRESET_STAGGER){
            if(t<=e[1])t=t*stretch[0];
            else if(t>=e[2])t=e[3]-(e[3]-t)*stretch[1];
            else t+=offset;
        }else if(f.preset==PROCEDURAL_PRESET_STEADY){
            if(total>0 && i>0 && i<n-1){
                running+=Distance(values[i-1],values[i]);
                t=times[0]+(times[n-1]-times[0])*(running/total);
            }
        }else if((t>e[0] && t<e[1]) || (t>e[2] && t<e[3])){
            float a=sel.GetAmountForTime(t);
            a=f.preset==PROCEDURAL_PRESET_HOLD?a*a:sqrtf(a);
            t=t<e[1]?Lerp(a,e[0],e[1]):Lerp(a,e[3],e[2]);
            // Never advance a collision by DMETIME_MINTIME (INT_MIN+1),
            // as HoldOrReleaseUsingTimeSelection does in this build.
        }
        result.AddToTail(t);
    }
    return true;
}

template<class T> static bool Spline(CDmeTypedLogLayer<T> *src,const int *marks,int count,
        const MotionFilter &f,const CUtlVector<DmeTime_t> &times,CUtlVector<T> &values){
    if(!marks || count<2)return false;
    CUtlVector<DmeTime_t> anchors;
    for(int i=0;i<count;++i){
        if(marks[i]<f.edge[0] || marks[i]>f.edge[3] || (i && marks[i]<=marks[i-1]))return false;
        anchors.AddToTail(DmeTime_t(marks[i]-f.edge[0]));
    }
    int curves[4];
    for(int &c:curves)c=CURVE_CATMULL_ROM_TO_CATMULL_ROM;
    int right=0;
    for(int i=0;i<times.Count();++i){
        DmeTime_t t=times[i];
        while(right<count && anchors[right]<t)++right;
        if(!right || right==count || t==anchors[right])continue;
        // GenerateSplineUsingTimeSelection substitutes DMETIME_MINTIME
        // for a one-tick neighbour at either end, overflowing the clock.
        DmeTime_t ts[4]={right>1?anchors[right-2]:anchors[0]-DMETIME_MINDELTA,
            anchors[right-1],anchors[right],
            right+1<count?anchors[right+1]:anchors[right]+DMETIME_MINDELTA};
        T v[4];
        for(int j=0;j<4;++j)v[j]=src->GetValue(ts[j]);
        values[i]=Curve_Interpolate(GetFractionOfTimeBetween(t,ts[1],ts[2]),ts,v,curves,-FLT_MAX,FLT_MAX);
    }
    return true;
}

// SmoothDeleteUsingTimeSelection uses t-frame, t and t+frame on its
// base layer. Evaluate those exact ticks, including the halo outside the
// selection, through the whole live stack. Only write into detached layers.
template<class T> static bool Round(CDmeTypedLog<T> *live,CDmeLog *work,const MotionFilter &f,
        const DmeLog_TimeSelection_t &sel,CDmeTypedLogLayer<T> *src,CDmeTypedLogLayer<T> *dst,
        const CUtlVector<DmeTime_t> &times,const CUtlVector<T> &values){
    if(f.frame<1 || f.edge[0]<=INT_MIN+f.frame || f.edge[3]>INT_MAX-f.frame ||
       f.edge[3]-f.edge[0]>INT_MAX-f.frame)return false;
    auto base=static_cast<CDmeTypedLogLayer<T>*>(work->AddNewLayer(true));
    if(!base)return false;
    std::set<int> grid;
    for(int i=0;i<times.Count();++i){
        int t=times[i].GetTenthsOfMS();
        grid.insert(t-f.frame);grid.insert(t);grid.insert(t+f.frame);
    }
    CUtlVector<DmeTime_t> padded;
    CUtlVector<T> samples;
    int i=0;
    for(int t:grid){
        DmeTime_t local(t);
        T value;
        if(i<times.Count() && times[i]==local)value=values[i++];
        else value=live->GetValue(DmeTime_t(t+f.edge[0]));
        if(!QtLayerHost::ValidSample(value))return false;
        padded.AddToTail(local);samples.AddToTail(value);
    }
    base->SetAllKeys(padded,samples);
    if(base->GetKeyCount()!=padded.Count())return false;
    // This provider applies the selection feather internally.
    work->SmoothDeleteUsingTimeSelection(sel,DmeTime_t(f.frame),base,dst,src,DMETIME_ZERO,false);
    return true;
}

template<class T> static bool FilterSamples(CDmeLog *live,const MotionFilter &f,const PoseKey *data,int n,
        const int *marks,int numMarks,void *context,void (*send)(void*,const PoseKey&)){
    CUtlVector<DmeTime_t> times,retimed;
    CUtlVector<T> values;
    for(int i=0;i<n;++i){
        T value;memcpy(&value,data[i].v,sizeof(T));
        if(!QtLayerHost::ValidSample(value) || data[i].tick<f.edge[0] || data[i].tick>f.edge[3] ||
           (i && data[i].tick<=data[i-1].tick))return false;
        times.AddToTail(DmeTime_t(data[i].tick-f.edge[0]));values.AddToTail(value);
    }
    DmeLog_TimeSelection_t sel;
    for(int i=0;i<4;++i)sel.m_nTimes[i]=DmeTime_t(f.edge[i]-f.edge[0]);
    for(int i=0;i<2;++i)sel.m_nFalloffInterpolatorTypes[i]=MotionInterpolator(f.falloff[i]);
    sel.m_nResampleInterval=DmeTime_t(f.interval);
    CUniformRandomStream rng;rng.SetSeed(f.seed);
    if(f.preset==PROCEDURAL_PRESET_STAGGER || f.preset==PROCEDURAL_PRESET_STEADY ||
       f.preset==PROCEDURAL_PRESET_HOLD || f.preset==PROCEDURAL_PRESET_RELEASE){
        if(!Retime(f,sel,times,values,rng,retimed))return false;
    }else{
        CDisableUndoScopeGuard undo;
        struct Scratch {
            CDmeLog *log;
            ~Scratch(){if(log)DestroyElement(log,TD_ALL);}
        } scratch={CDmeLog::CreateLog(live->GetDataType(),DMFILEID_INVALID)};
        auto work=scratch.log;
        if(!work || work->GetNumLayers()!=1 || work->IsUsingCurveTypes())return false;
        auto src=static_cast<CDmeTypedLogLayer<T>*>(work->GetLayer(0));
        auto dst=static_cast<CDmeTypedLogLayer<T>*>(work->AddNewLayer(true));
        if(!src || !dst)return false;
        src->SetAllKeys(times,values);
        if(src->GetKeyCount()!=n)return false;
        if(f.preset==PROCEDURAL_PRESET_SPLINE){
            if(!Spline(src,marks,numMarks,f,times,values))return false;
        }else{
            // The editor blends each pass before asking for another. Every
            // invocation starts the same random stream from the request seed.
            if(f.preset==PROCEDURAL_PRESET_ROUND){
                if(!Round(static_cast<CDmeTypedLog<T>*>(live),work,f,sel,src,dst,times,values))return false;
            }else{
                int filter;
                switch(f.preset){
                case PROCEDURAL_PRESET_SMOOTH:
                    if(!IsFinite(f.scale) || f.scale<=0 ||
                       double(f.interval)*f.scale+f.edge[3]-f.edge[0]>=INT_MAX)return false;
                    filter=FILTER_SMOOTH;break;
                case PROCEDURAL_PRESET_JITTER:
                    if(!IsFinite(f.scale) || f.scale<=0)return false;
                    filter=FILTER_JITTER;break;
                case PROCEDURAL_PRESET_INOUT:filter=FILTER_INOUT;break;
                default:return false;
                }
                work->FilterUsingTimeSelection(rng,f.scale,sel,filter,false,false,src,dst);
            }
            if(dst->GetKeyCount()!=n)return false;
            for(int i=0;i<n;++i){
                if(dst->GetKeyTime(i)!=times[i])return false;
                values[i]=dst->GetKeyValue(i);
            }
        }
    }
    const auto &out=retimed.Count()?retimed:times;
    for(int i=0;i<n;++i)
        if(out[i]<sel.m_nTimes[0] || out[i]>sel.m_nTimes[3] || !QtLayerHost::ValidSample(values[i]))return false;
    for(int i=0;i<n;++i){
        PoseKey k={out[i].GetTenthsOfMS()+f.edge[0],{}};
        memcpy(k.v,&values[i],sizeof(T));
        send(context,k);
    }
    return true;
}
}

bool QtFilterMotion(const QtLog &b,const MotionFilter &f,int width,const PoseKey *data,int n,
        const int *marks,int count,void *ctx,void (*send)(void*,const PoseKey&)){
    if(!b.layer || b.layerCount<1 || !data || !send || n<2 || f.iterations!=1 || f.interval<2)return false;
    if(f.edge[0]==INT_MIN || f.edge[0]>f.edge[1] || f.edge[1]>f.edge[2] || f.edge[2]>f.edge[3] ||
       (long long)f.edge[3]-f.edge[0]>=INT_MAX)return false;
    auto log=static_cast<CDmeLogLayer*>(b.layer)->GetOwnerLog();
    if(!log || log->GetNumLayers()!=b.layerCount || log->GetLayer(b.layerCount-1)!=b.layer)return false;
    if(width==1 && log->GetDataType()==AT_FLOAT)return QtMotionHost::FilterSamples<float>(log,f,data,n,marks,count,ctx,send);
    if(width==3 && log->GetDataType()==AT_VECTOR3)return QtMotionHost::FilterSamples<Vector>(log,f,data,n,marks,count,ctx,send);
    if(width==4 && log->GetDataType()==AT_QUATERNION)return QtMotionHost::FilterSamples<Quaternion>(log,f,data,n,marks,count,ctx,send);
    return false;
}
