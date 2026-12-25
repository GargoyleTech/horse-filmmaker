// The batch host registers a session updater only. Give standalone channel
// data a separate file ID so even a DMX exported from this session cannot
// bind back to the session's live object IDs.
class AnimationFileFormat final:public IDmFormatUpdater {
public:
    const char *GetName()const override{return "sfm_qt_animation";}
    const char *GetDescription()const override{return "Animation channels";}
    const char *GetExtension()const override{return "dmx";}
    const char *GetDefaultEncoding()const override{return "binary";}
    int GetCurrentVersion()const override{return 1;}
    bool Update(CDmElement **root,int version)override{return version==1 && root && *root;}
};
struct ReadAnimationData {
    void *ctx;
    QtAnimationReceiver send;
    double fps;
    int remaining=5000000;
    static bool nearLine(float v,float a,float z,float f){
        double x=a+(double(z)-a)*f;
        return fabs(v-x)<=1.e-5+2.e-6*fabs(x);
    }
    static bool nearLine(const Vector &v,const Vector &a,const Vector &z,float f){
        for(int j=0;j<3;++j){
            double x=a[j]+(double(z[j])-a[j])*f;
            if(fabs(v[j]-x)>1.e-4+1.e-6*fabs(x))return false;
        }
        return true;
    }
    static bool nearLine(const Quaternion &v,const Quaternion &a,const Quaternion &z,float f){
        Quaternion q;QuaternionSlerp(a,z,f,q);
        double dot=v.x*q.x+v.y*q.y+v.z*q.z+v.w*q.w;
        double sign=dot<0?-1:1,error=0;
        for(int i=0;i<4;++i){double d=v[i]-sign*q[i];error+=d*d;}
        return error<=2.5e-9;
    }
    // Key times and values are separate arrays in the file, and the log reads
    // a value for every time without checking.
    template<typename T> static bool complete(CDmeTypedLog<T> *log){
        for(int i=0;i<log->GetNumLayers();++i){
            auto layer=CastElement<CDmeTypedLogLayer<T>>(static_cast<CDmeLog*>(log)->GetLayer(i));
            if(!layer)return false;
            const int n=layer->GetKeyCount();
            if(!n)continue;
            if(!layer->IsCompressed()){
                if(CDmrArrayConst<T>(layer,"values").Count()<n)return false;
            }else if constexpr(!std::is_same<T,float>::value){
                auto packed=layer->GetAttribute("compressed");
                if(!CheckTransformStream(packed->GetValue<CUtlBinaryBlock>(),n))return false;
            }
        }
        return true;
    }
    template<typename T> bool read(CDmeChannelsClip *clip,CDmeChannel *ch,CDmeTypedLog<T> *log){
        if(!log || log->GetNumLayers()<1 || remaining<=0 || !complete(log))return false;
        auto to=ch->GetToElement();
        const char *attr=ch->GetValueString("toAttribute");
        if(!to || !attr || !*attr)return false;
        std::vector<PoseKey> keys;
        auto push=[&](DmeTime_t t,const T &v){
            PoseKey k={clip->FromChildMediaTime(t,false).GetTenthsOfMS(),{}};
            memcpy(k.v,&v,sizeof v);
            if(!keys.empty() && keys.back().tick==k.tick)keys.back()=k;
            else keys.push_back(k);
        };
        auto layer=log->GetLayer(0);
        if(!layer)return false;
        std::vector<PoseKey> authored;
        QtRawCurve raw;
        if(log->GetNumLayers()==1 && !log->IsUsingCurveTypes()){
            int n=layer->GetKeyCount();
            if(n>remaining)return false;
            keys.reserve(n);
            for(int i=0;i<n;++i)push(layer->GetKeyTime(i),layer->GetKeyValue(i));
        }else{
            // A layered or curved source cannot be represented by a single
            // linear layer. Evaluate with the native movieobjects interpolator.
            QtLog info={};
            if(log->IsUsingCurveTypes()){
                if constexpr(std::is_same<T,float>::value){
                    if(!BindFloatCurve(log,info))return false;
                }else if(!BindTransformCurve(log,info))return false;
            }
            std::set<int> ticks;
            for(int i=0;i<log->GetNumLayers();++i){
                auto l=log->GetLayer(i);if(!l || l->GetKeyCount()>remaining-int(ticks.size()))return false;
                int n=l->GetKeyCount();
                if(!n && log->IsUsingCurveTypes())return false;
                auto add=[&](long long t){if(t>INT_MIN && t<INT_MAX)ticks.insert(int(t));};
                if(i && n){
                    if(!l->IsLeftInfinite())add(l->GetKeyTime(0).GetTenthsOfMS()-1LL);
                    if(!l->IsRightInfinite())add(l->GetKeyTime(n-1).GetTenthsOfMS()+1LL);
                }
                for(int j=0;j<n;++j){
                    int t=l->GetKeyTime(j).GetTenthsOfMS();add(t);
                    if(!j || !log->IsUsingCurveTypes())continue;
                    int a=l->GetKeyCurveType(j-1),b=l->GetKeyCurveType(j);
                    int hold=QtHeldSide(a?a:log->GetDefaultCurveType(),b?b:log->GetDefaultCurveType());
                    if(hold<0)add(t-1LL);
                    if(hold>0){
                        int start=l->GetKeyTime(j-1).GetTenthsOfMS();
                        if(i || j>1 || info.validLeftEdge)add(start-1LL);
                        add(start+1LL);
                    }
                }
                if(int(ticks.size())>remaining)return false;
            }
            if(log->IsUsingCurveTypes()){
                if(log->GetNumLayers()==1 && !info.curveEdges && clip->GetTimeScale()==1 &&
                   clip->FromChildMediaTime(DmeTime_t(0),false)==DmeTime_t(0)){
                    for(int j=0;j<layer->GetKeyCount();++j){
                        PoseKey k={layer->GetKeyTime(j).GetTenthsOfMS(),{},layer->GetKeyCurveType(j)};
                        T value=layer->GetKeyValue(j);
                        memcpy(k.v,&value,sizeof value);authored.push_back(k);
                    }
                    raw={authored.data(),int(authored.size()),info.defaultCurve,info.curveMin,info.curveMax};
                }
                // Without an explicit edge, the virtual quaternion at
                // zero is not a unit orientation. Start at its first key.
                if(!ticks.empty() && *ticks.begin()>0 && info.validLeftEdge)ticks.insert(0);
                if(info.curveRightTick){
                    ticks.insert(info.curveRightTick);
                    if(info.curveRightTick<INT_MAX-1)ticks.insert(info.curveRightTick+1);
                }
            }
            if(!ticks.empty()){
                double lo=*ticks.begin(),span=double(*ticks.rbegin())-lo;
                double rate=fps/(10000.*clip->GetTimeScale());
                if(!(rate>0) || span*rate>remaining-int(ticks.size()))return false;
                for(int i=1;i<span*rate;++i)ticks.insert(int(std::llround(lo+i/rate)));
                {
                    // When the destination cannot retain the source words,
                    // approximate the native curve between frame samples too.
                    if(log->IsUsingCurveTypes()){
                        auto refine=[&](auto &&self,int a,int z,T va,T vz)->bool{
                            auto width=static_cast<long long>(z)-a;
                            if(width<=1)return true;
                            int m=int(a+width/2);
                            for(int p:{2,1,3}){
                                int t=int(a+width*p/4);
                                if(t<=a || (p!=2 && t==m))continue;
                                T v=log->GetValue(DmeTime_t(t));
                                if(!QtLayerHost::ValidSample(v))return false;
                                if(nearLine(v,va,vz,float((double(t)-a)/width)))continue;
                                if(int(ticks.size())>=remaining)return false;
                                T vm=t==m?v:log->GetValue(DmeTime_t(m));ticks.insert(m);
                                return self(self,a,m,va,vm) && self(self,m,z,vm,vz);
                            }
                            return true;
                        };
                        auto i=ticks.begin();int a=*i++;
                        for(;i!=ticks.end();++i){
                            int z=*i;
                            T va=log->GetValue(DmeTime_t(a)),vz=log->GetValue(DmeTime_t(z));
                            if(!QtLayerHost::ValidSample(va) || !QtLayerHost::ValidSample(vz))return false;
                            if(!refine(refine,a,z,va,vz))return false;
                            a=z;
                        }
                    }
                }
                for(int tick:ticks){DmeTime_t t(tick);push(t,log->GetValue(t));}
            }
        }
        if(keys.empty() && log->HasDefaultValue())push(DmeTime_t(0),log->GetDefaultValue());
        if(keys.empty())return false;
        remaining-=int(keys.size());
        std::vector<int> marks;
        int counts[3]={};
        const int components=log->GetNumBookmarkComponents();
        if(components!=1 && components!=3)return false;
        for(int i=0;i<components;++i){
            counts[i]=log->GetNumBookmarks(i);
            for(int j=0;j<counts[i];++j)
                marks.push_back(clip->FromChildMediaTime(log->GetBookmarkTime(j,i),false).GetTenthsOfMS());
        }
        send(ctx,to->GetName(),attr,int(sizeof(T)/4),keys.data(),int(keys.size()),marks.data(),int(marks.size()),
             components==3?counts:nullptr,raw.count?&raw:nullptr);
        return true;
    }
    void add(CDmeChannelsClip *clip){
        if(!clip || !(clip->GetTimeScale()>0) || !std::isfinite(clip->GetTimeScale()))return;
        send(ctx,clip->GetName(),nullptr,0,nullptr,clip->m_Channels.Count(),nullptr,0,nullptr,nullptr);
        for(int i=0;i<clip->m_Channels.Count();++i){
            auto ch=clip->m_Channels[i];if(!ch)continue;
            auto log=ch->GetValueElement<CDmeLog>("log");
            if(!log)continue;
            if(auto p=CastElement<CDmeTypedLog<Vector>>(log))read(clip,ch,p);
            else if(auto p=CastElement<CDmeTypedLog<Quaternion>>(log))read(clip,ch,p);
            else if(auto p=CastElement<CDmeTypedLog<float>>(log))read(clip,ch,p);
        }
    }
};
bool QtReadAnimation(const char *data,int bytes,double fps,void *ctx,QtAnimationReceiver send){
    if(!g_pDataModel || !data || bytes<40 || fps<=0)return false;
    char header[256]={};memcpy(header,data,MIN(bytes,255));
    char encoding[32]={},format[48]={};int version=0,revision=0;
    if(sscanf_s(header,"<!-- dmx encoding %31s %d format %47s %d",encoding,unsigned(sizeof encoding),&version,
        format,unsigned(sizeof format),&revision)!=4 || !stricmp(format,"sfm_session"))return false;
    auto end=strstr(header,"-->");if(!end)return false;
    bool text=!stricmp(encoding,"keyvalues2") && version==1;
    if(!text && (stricmp(encoding,"binary") || version<1 || version>5))return false;
    int skip=int(end-header)+3;
    if(!text){
        while(skip<bytes && (data[skip]=='\r' || data[skip]=='\n'))++skip;
        if(skip>=bytes || data[skip++]!=0)return false;
    }
    if(skip>=bytes)return false;
    CDisableUndoScopeGuard guard;
    static AnimationFileFormat updater;
    if(!g_pDataModel->FindFormatUpdater(updater.GetName()))g_pDataModel->AddFormatUpdater(&updater);
    CUtlBuffer buf(0,0,text?CUtlBuffer::TEXT_BUFFER:0);
    char replacement[160];sprintf_s(replacement,"<!-- dmx encoding %s %d format sfm_qt_animation 1 -->\n",encoding,version);
    buf.PutString(replacement);buf.Put(data+skip,bytes-skip);
    const char *scratch="__sfm_qt_clip_import.dmx";
    if(g_pDataModel->GetFileId(scratch)!=DMFILEID_INVALID)return false;
    DmElementHandle_t h=DMELEMENT_HANDLE_INVALID;
    bool ok=g_pDataModel->Unserialize(buf,encoding,nullptr,nullptr,scratch,CR_FORCE_COPY,h);
    auto root=ok?GetElement<CDmElement>(h):nullptr;
    if(root){
        ReadAnimationData result{ctx,send,fps};
        if(auto clip=CastElement<CDmeChannelsClip>(root))result.add(clip);
        else{
            auto list=root->HasAttribute("animations",AT_ELEMENT_ARRAY)?root:root->GetValueElement<CDmElement>("animationList");
            if(list){
                CDmrElementArrayConst<CDmeChannelsClip> clips(list,"animations");
                for(int i=0;i<clips.Count();++i)result.add(clips[i]);
            }else result.add(root->GetValueElement<CDmeChannelsClip>("channelsClip"));
        }
    }
    auto file=root?root->GetFileId():g_pDataModel->GetFileId(scratch);
    if(file!=DMFILEID_INVALID)g_pDataModel->RemoveFileId(file);
    return root!=nullptr;
}
int QtAnimationTick(const QtLog &log,int tick,bool toLayer){
    auto clip=static_cast<CDmeChannelsClip*>(log.clip);
    auto time=DmeTime_t(tick);
    return (toLayer?clip->ToChildMediaTime(time,false):clip->FromChildMediaTime(time,false)).GetTenthsOfMS();
}
