namespace SessionFile {
class ClipScaleBake {
    struct Clock {
        int frame,start,duration,offset;
        float scale;
    };
    const dmx::Document &src;
    DmxWriter out;
    QVector<int> references,owner;
    QMap<int,Clock> clocks;
    QSet<int> baked;
    bool changed=false;

    int ref(int node,const char *key)const{
        auto a=src[node].find(key);
        if(!a)return -1;
        if(a->kind!=1 || !a->strings.empty())throw std::runtime_error("Unresolved or unsupported timing reference.");
        return src[node].ref(key);
    }
    const std::vector<dmx::Id> &refs(int node,const char *key)const{
        auto a=src[node].find(key);
        if(a && (a->kind!=15 || !a->strings.empty()))
            throw std::runtime_error("Unresolved or unsupported timing references.");
        return src[node].refs(key);
    }
    double number(int node,const char *key,int kind,double fallback=0)const{
        auto a=src[node].find(key);
        if(!a)return fallback;
        if(a->kind!=kind)throw std::runtime_error("Unsupported time scale field.");
        return src.number(*a);
    }
    void requirePrivate(int id,dmx::View kind={})const{
        if(id<0 || (!kind.empty() && src[id].type!=kind))
            throw std::runtime_error("Missing or invalid object in the clip timing hierarchy.");
        if(references[id]!=1)
            throw std::runtime_error("A clip shares timing, animation logs, bookmarks or a particle scene with another object.");
    }
    static float validScale(float scale){
        if(!(scale>0) || !std::isfinite(scale) || !std::isfinite(1.f/scale))
            throw std::runtime_error("Time scale must be positive, finite and representable.");
        return scale;
    }
    static int tick(float value){
        // DmeTime_t rounds the float expression toward the nearest tick,
        // with ties toward positive infinity.
        double rounded=std::floor(value+.5f);
        if(!(rounded>INT_MIN && rounded<INT_MAX))
            throw std::runtime_error("Baking would put a time outside the DMX tick range.");
        return int(rounded);
    }
    void timeField(int node,const char *key,int value){
        if(value==number(node,key,7))return;
        out.replaceField(src,node,key,7,word(value));
        changed=true;
    }
    void floatField(int node,const char *key,float value){
        if(value==number(node,key,3,1))return;
        out.replaceField(src,node,key,3,real(value));
        changed=true;
    }
    void scaleTimeField(int node,const char *key,float scale){
        timeField(node,key,tick(float(number(node,key,7))*scale));
    }
    Clock clock(int clip)const{
        auto cached=clocks.constFind(clip);
        if(cached!=clocks.constEnd())return cached.value();
        const int frame=ref(clip,"timeFrame");
        requirePrivate(frame,"DmeTimeFrame");
        return {frame,int(number(frame,"start",7)),int(number(frame,"duration",7)),
                int(number(frame,"offset",7)),validScale(float(number(frame,"scale",3,1)))};
    }
    void scaleBookmarks(int film,float scale){
        for(int set:refs(film,"bookmarkSets")){
            if(set<0)continue;
            requirePrivate(set,"DmeBookmarkSet");
            for(int mark:refs(set,"bookmarks")){
                if(mark<0)continue;
                requirePrivate(mark,"DmeBookmark");
                scaleTimeField(mark,"time",scale);
                scaleTimeField(mark,"duration",scale);
            }
        }
    }
    void scaleParticles(int dag,float scale,QSet<int> &path,bool shared){
        if(dag<0)return;
        if(path.contains(dag) || path.size()>=512)
            throw std::runtime_error("A particle scene contains a cycle or is too deeply nested.");
        path.insert(dag);
        shared=shared || references[dag]!=1;
        if(src[dag].type=="DmeGameParticleSystem"){
            if(shared)throw std::runtime_error("A particle system belongs to a shared scene.");
            const float rate=float(number(dag,"simulationTimeScale",3,1))*scale;
            if(!(rate>=0) || !std::isfinite(rate))
                throw std::runtime_error("Baking would put a particle simulation rate out of range.");
            floatField(dag,"simulationTimeScale",rate);
        }
        for(int child:refs(dag,"children"))scaleParticles(child,scale,path,shared);
        path.remove(dag);
    }
    void scaleLogTimes(int clip,float scale){
        for(int channel:refs(clip,"channels")){
            if(channel<0)continue;
            int log=ref(channel,"log");
            if(log<0)continue;
            requirePrivate(channel,"DmeChannel");
            requirePrivate(log);
            for(int layer:refs(log,"layers")){
                if(layer<0)continue;
                const auto a=src[layer].find("times");
                if(!a)continue;
                if(a->kind!=21)throw std::runtime_error("Unsupported animation log time array.");
                if(!a->count)continue;
                requirePrivate(layer);
                // Keep each key in its original slot. Compressed values,
                // interpolation flags and curve metadata are indexed by slot.
                QByteArray times=word(int(a->count));
                qint64 previous=INT_MIN;
                bool edited=false;
                for(size_t i=0;i<a->count;++i){
                    const int old=int(src.number(*a,i));
                    const qint64 scaled=qMax(qint64(tick(float(old)*scale)),previous+1);
                    if(scaled>=INT_MAX)throw std::runtime_error("Baking would overflow animation key times.");
                    times+=word(int(scaled));
                    edited=edited || scaled!=old;
                    previous=scaled;
                }
                if(edited){out.replaceField(src,layer,"times",21,times);changed=true;}
            }
        }
    }

    void bakeTrack(int track,float scale,bool recursive,int depth){
        requirePrivate(track,"DmeTrack");
        for(int child:refs(track,"children")){
            if(child<0)continue;
            requirePrivate(child);
            if(scale!=1){
                Clock value=clock(child);
                const int duration=tick(float(value.duration)/scale);
                value.start=tick(float(value.start)/scale);
                value.offset=tick(float(value.offset)/scale);
                value.scale=validScale(value.scale*scale);
                if(duration<0 || (value.duration>0 && !duration) ||
                   qint64(value.start)+duration>=INT_MAX || qint64(value.offset)+duration>=INT_MAX)
                    throw std::runtime_error("A child clip cannot fit in the baked time range.");
                value.duration=duration;
                clocks.insert(child,value);
            }
            if(recursive)bake(child,true,depth+1);
        }
    }
    void bake(int clip,bool recursive,int depth){
        if(baked.contains(clip))return;
        if(depth>=512)throw std::runtime_error("The clip hierarchy is too deeply nested.");
        requirePrivate(clip);
        baked.insert(clip);
        Clock value=clock(clip);
        const float scale=value.scale, inverse=1.f/scale;
        const auto kind=src[clip].type;
        if(scale!=1){
            if(kind=="DmeFilmClip" && number(clip,"useAviFile",4))
                throw std::runtime_error("Cannot bake the time scale of a cached video clip.");
            if(kind=="DmeFilmClip" || kind=="DmeSoundClip"){
                scaleTimeField(clip,"fadeIn",inverse);
                scaleTimeField(clip,"fadeOut",inverse);
            }
            if(kind=="DmeChannelsClip")scaleLogTimes(clip,inverse);
            if(kind=="DmeFilmClip"){
                scaleBookmarks(clip,inverse);
                QSet<int> path;
                scaleParticles(ref(clip,"scene"),scale,path,false);
            }
            value.scale=1;
            clocks.insert(clip,value);
        }else if(!recursive)return;

        // Film clips keep their picture track separate from ordinary groups.
        if(kind=="DmeFilmClip"){
            const int group=ref(clip,"subClipTrackGroup");
            if(group>=0){
                requirePrivate(group,"DmeTrackGroup");
                const auto &tracks=refs(group,"tracks");
                if(tracks.size()>1)throw std::runtime_error("A film track group has multiple picture tracks.");
                if(!tracks.empty() && tracks.front()>=0)bakeTrack(tracks.front(),scale,recursive,depth);
            }
        }
        for(int group:refs(clip,"trackGroups")){
            if(group<0)continue;
            requirePrivate(group,"DmeTrackGroup");
            for(int track:refs(group,"tracks"))
                if(track>=0)bakeTrack(track,scale,recursive,depth);
        }
    }
public:
    ClipScaleBake(const dmx::Document &src,const QByteArray &before)
        :src(src),references(int(src.nodes.size()),0),owner(int(src.nodes.size()),-1){
        out.import(src,before);
        // Only ownership edges matter. Animation sets can refer to the same
        // channel or scene element without owning its playback clock.
        for(int id=0;id<int(src.nodes.size());++id){
            const auto &node=src[id];
            for(const auto &a:node.attrs){
                if(a.name!="timeFrame" && a.name!="trackGroups" && a.name!="subClipTrackGroup" &&
                   a.name!="tracks" && a.name!="children" && a.name!="channels" && a.name!="log" &&
                   a.name!="layers" && a.name!="bookmarkSets" && a.name!="bookmarks" && a.name!="scene")continue;
                for(int child:a.refs)if(child>=0){
                    ++references[child];
                    owner[child]=id;
                }
            }
        }
    }
    QByteArray finish(const QByteArray &before,const QVector<Clip> &selected,bool recursive){
        QHash<QString,int> ids;
        QSet<QString> requested;
        for(const auto &clip:selected)requested.insert(clip.id);
        for(int i=0;i<int(src.nodes.size());++i){
            if(!src[i].find("timeFrame"))continue;
            const QString id=clipGuid(src[i].guid.data());
            if(!requested.contains(id))continue;
            if(ids.contains(id))throw std::runtime_error("The selected clip identifier is ambiguous.");
            ids.insert(id,i);
        }
        QVector<QPair<int,int>> order;
        for(const auto &clip:selected){
            const int id=ids.value(clip.id,-1);
            if(id<0)throw std::runtime_error("A selected clip is missing from the session.");
            const int track=owner[id];
            if(track<0 || src[track].type!="DmeTrack")
                throw std::runtime_error("Bake Time Scale requires clips placed on a timeline track.");
            int depth=0;
            for(int at=id;owner[at]>=0;at=owner[at])
                if(++depth>=1536)throw std::runtime_error("The clip has a cyclic or deeply nested timeline.");
            order.append({depth,id});
        }
        // Bake parents before explicitly selected children. Recursive traversal
        // already handles those children using their inherited scale.
        std::sort(order.begin(),order.end());
        for(const auto &item:order)bake(item.second,recursive,0);
        for(const auto &value:clocks){
            timeField(value.frame,"start",value.start);
            timeField(value.frame,"duration",value.duration);
            timeField(value.frame,"offset",value.offset);
            floatField(value.frame,"scale",value.scale);
        }
        return changed?out.encode():before;
    }
};

static QByteArray bakeClipScales(const QByteArray &before,const QVector<Clip> &selected,bool recursive){
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    return ClipScaleBake(src,before).finish(before,selected,recursive);
}
}
