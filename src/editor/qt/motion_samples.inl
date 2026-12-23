// Motion Editor sample commands. A position or orientation channel is
// one native layer, even when selected via one of its component rows.
bool QtMotionRangeTicks(const QtLog&,const int*,int*,int,int&);
bool QtMotionMapTick(const int*,const int*,int,int,int&);
bool QtMotionEdges(const QtLog&,int,const int*,bool,PoseKey*);
bool QtMotionReduce(const QtLog&,int,const int*,void*,void(*)(void*,const PoseKey&));
bool QtMotionResample(const QtLog&,int,int,const int*,const int*,int,void*,void(*)(void*,const PoseKey&));
namespace MotionEdit {
struct Snapshot {
    Procedural::State data;
    TangentRows handles;
    void publish()const{
        for(auto i=handles.constBegin();i!=handles.constEnd();++i){
            if(i.value().isEmpty())graphTangentState.remove(i.key());
            else graphTangentState[i.key()]=i.value();
        }
        data.publish();
    }
};
struct Command:QUndoCommand {
    Snapshot before,after;
    Command(const Snapshot &a,const Snapshot &b,const QString &title):QUndoCommand(title),before(a),after(b){}
    void undo()override{before.publish();}
    void redo()override{after.publish();}
};
static bool absolute(const MotionRange &r,int *t){
    const qint64 origin=r.relative?qRound64(s.frame*10000./s.fps):0;
    for(int i=0;i<4;++i){
        int tick=r.ticks[i];
        t[i]=tick;
        if(tick==-INT_MAX || tick==INT_MAX)continue;
        auto value=tick+origin;
        if(value<=-INT_MAX || value>=INT_MAX)return false;
        t[i]=int(value);
    }
    return r.valid();
}
static bool separate(int *e){
    // ClipStackSelectionToChild (0x4bd120) opens finite vertical
    // ramps by one tick before rescaling. Keep a point hold ordered.
    if(e[0]==e[1] && e[0]!=-INT_MAX){
        if(e[0]<=-INT_MAX+1)return false;
        --e[0];
    }
    if(e[2]==e[3] && e[3]!=INT_MAX && e[2]>e[1])--e[2];
    return true;
}
struct Clock {
    int src[4]={},dst[4]={},shift=0;
    bool map(int time,int &result)const{return QtMotionMapTick(src,dst,time,shift,result);}
    bool marks(const MarkTrack &track,const int *a,const int *b,int delta){
        auto &host=track.host;
        auto local=[&](int t){return t==-INT_MAX || t==INT_MAX?t:host.convert(host,t,false);};
        for(int i=0;i<4;++i){src[i]=local(a[i]);dst[i]=local(b[i]);}
        auto d=qint64(local(delta))-local(0);
        if(d<=-INT_MAX || d>=INT_MAX)return false;
        shift=int(d);return separate(src) && separate(dst);
    }
};
struct Entry {
    int original;
    PoseKey sample;
};
static void separateDuplicates(QVector<Entry> &keys){
    // ResolveDuplicateKeyTimes (0x5167b0). A backwards pass keeps the
    // earliest sample when a collapsed span has no room for more.
    if(keys.size()<2)return;
    int first=keys.first().sample.tick,last=keys.last().sample.tick;
    QVector<Entry> reversed;reversed.reserve(keys.size());
    reversed.append(keys.last());
    for(int i=keys.size()-2;i>=0;--i){
        auto k=keys.at(i);
        int &a=k.sample.tick,&b=reversed.last().sample.tick;
        if(a>=b){
            if(a==b && b<last && reversed.size()>1 && b+1<reversed.at(reversed.size()-2).sample.tick)++b;
            else if(a==b && a>first && i>0 && a-1>keys.at(i-1).sample.tick)--a;
            else reversed.pop_back();
        }
        reversed.append(k);
    }
    std::reverse(reversed.begin(),reversed.end());keys.swap(reversed);
}
struct Channel:Procedural::Channel {
    Clock clock;
    Samples source;
    int axes()const{return width==1?1:3;}
    QString row(int axis)const{return width==1?id:graphAxisId(id,axis);}
    void capture(Snapshot &before)const{
        save(before.data);
        for(int i=0;i<axes();++i)before.handles[row(i)]=graphTangentState.value(row(i));
    }
    bool setup(Snapshot &before,const int *times,bool timing,bool edges){
        int ignored;
        if(!QtMotionRangeTicks(log,times,clock.src,0,ignored))return false;
        if(timing && !separate(clock.src))return false;
        capture(before);
        source=keys;
        if((!timing && !edges) || (clock.src[0]==-INT_MAX && clock.src[3]==INT_MAX))return true;
        PoseKey samples[4]={};
        if(!QtMotionEdges(log,width,clock.src,timing,samples))return false;
        for(int i=0;i<4;++i){
            int t=clock.src[i];
            if(t==-INT_MAX || t==INT_MAX || (!timing && (i==1 || i==2)))continue;
            const auto &k=samples[i];
            for(int j=0;j<width;++j)if(!qIsFinite(k.v[j]))return false;
            if(width==4 && qAbs(TransformGraph::rotation(k).lengthSquared()-1.f)>.02f)return false;
            if(width==1 && !validLensSample(curveFor(id),curveFor(id)->attribute,k.v[0]))return false;
            auto pos=std::lower_bound(source.begin(),source.end(),t,[](const PoseKey &k,int tick){return k.tick<tick;});
            if(pos==source.end() || pos->tick!=t)source.insert(pos,k);
            else *pos=k;
        }
        return true;
    }
    bool render(const Snapshot &before,Snapshot &after,const int *destination,int delta,bool &changed){
        bool timing=destination!=nullptr;
        if(timing && (!QtMotionRangeTicks(log,destination,clock.dst,delta,clock.shift) || !separate(clock.dst)))return false;
        QVector<Entry> result;result.reserve(source.size());
        for(auto k:source){
            int t=k.tick;
            if(timing){
                if(!clock.map(t,k.tick))return false;
            }else if(t>clock.src[0] && t<clock.src[3])continue;
            result.append({t,k});
        }
        if(timing)separateDuplicates(result);
        Samples samples;samples.reserve(result.size());
        for(const auto &k:result)samples.append(k.sample);
        return store(before,after,samples,result,timing,changed);
    }
    bool replace(const Snapshot &before,Snapshot &after,const Samples &samples,bool &changed)const{
        QVector<Entry> result;result.reserve(samples.size());
        int last=INT_MIN;
        for(auto &k:samples){
            if(k.tick<=last || k.tick>=INT_MAX)return false;
            last=k.tick;
            for(int i=0;i<width;++i)if(!qIsFinite(k.v[i]))return false;
            if(width==4 && qAbs(TransformGraph::rotation(k).lengthSquared()-1.f)>.02f)return false;
            if(width==1 && !validLensSample(curveFor(id),curveFor(id)->attribute,k.v[0]))return false;
            result.append({k.tick,k});
        }
        return store(before,after,samples,result,false,changed);
    }
    bool store(const Snapshot &before,Snapshot &after,const Samples &samples,const QVector<Entry> &result,bool timing,bool &changed)const{
        if(samples==keys)return true;
        // Only finite overlays can safely fall through to a lower curved
        // layer. Generated tracks need their first key for file recovery.
        bool created=width==1?curveFor(id)->generated:motions.value(id).generated;
        if(samples.isEmpty() && (created || (!log.below && (log.sampleCurve || log.sampleTransform))))return false;
        changed=true;
        SampleMask hidden[3];
        for(int i=0;i<axes();++i){
            QString name=row(i);
            auto old=before.data.masks.value(name,before.data.masks.value(id));
            auto styles=before.handles.value(name);
            TangentKeys next;
            for(const auto &k:result){
                int t=k.sample.tick;
                if(old.contains(k.original))hidden[i].insert(t);
                auto it=styles.constFind(k.original);
                if(it==styles.constEnd())continue;
                auto style=it.value();
                if(timing){
                    auto length=[&](int sign,int &size){
                        if(size<=0)return;
                        qint64 end=qint64(k.original)+sign*qint64(size);
                        int target;
                        if(end>-INT_MAX && end<INT_MAX && clock.map(int(end),target))
                            size=int(qBound(qint64(1),sign*(qint64(target)-t),qint64(INT_MAX-1)));
                    };
                    length(-1,style.inTime);length(1,style.outTime);
                }
                next[t]=style;
            }
            after.handles[name]=next;
        }
        if(width==1){
            Keys values;
            for(auto &k:samples){
                values[k.tick]=k.v[0];
                if(log.sampleCurve)values.words[k.tick]=k.curve;
            }
            after.data.keys[id]=values;after.data.masks[id]=hidden[0];
            if(!overrideKey.isEmpty())after.data.overrides[overrideKey]=-1;
        }else{
            after.data.poses[id]=samples;
            after.data.setMasks(id,hidden);
        }
        return true;
    }
};
struct Plan {
    Snapshot before,after;
    QVector<Channel> channels;
    MarkTrack *track=nullptr;
    MarkList marks,edited;
    int source[4]={},shot=-1;
    bool changed=false,live=false;
    QString error;
    bool prepare(const QStringList &ids,const int *bounds,const MotionRange &range,bool timing,bool edges,MarkTrack *bookmarks){
        shot=s.shotId;
        if(!absolute(range,source))return false;
        for(auto &id:ids){
            Channel c;
            if(!c.bind(id,bounds,false)){
                error=QObject::tr("The selected channel is locked or unavailable in this range.");return false;
            }
            if(timing && c.keys.isEmpty())continue;
            if(!c.setup(before,source,timing,edges))return false;
            channels.append(c);
        }
        if(bookmarks && !bookmarks->marks().isEmpty()){
            track=bookmarks;marks=bookmarks->list;
        }
        return true;
    }
    bool render(const MotionRange *to,int shift){
        if(s.shotId!=shot)return false;
        int dst[4]={};
        if(to && !absolute(*to,dst))return false;
        changed=false;after=before;
        for(auto &c:channels)if(!c.render(before,after,to?dst:nullptr,shift,changed)){
            if(!to)error=QObject::tr("This edit would empty an unsupported curve or generated track. Keep a sample on it.");
            return false;
        }
        if(track && to){
            Clock clock;
            if(!clock.marks(*track,source,dst,shift))return false;
            edited=marks;
            for(auto &m:edited.ensure()){
                if(!clock.map(m.tick,m.tick) || qint64(m.tick)+m.length>=INT_MAX)return false;
            }
        }
        return true;
    }
    void preview(){
        if(changed || live)after.publish();
        live=changed;
    }
    void restore(){
        if(live)before.publish();
        live=false;
    }
    bool any()const{return changed || (track && !(edited==marks));}
    void push(QUndoStack &history,const QString &title){
        if(changed)history.push(new Command(before,after,title));
        if(track && !(edited==marks))history.push(new MarkEdit(track,edited,title));
    }
};
}
