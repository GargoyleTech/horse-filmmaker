// A graph bookmark is a control point, not a flag on the time ruler.
// The shared transform graph considers a sample keyed if any axis is keyed.
static QVector<int> graphTimes(const Samples &data){
    QVector<int> times;times.reserve(data.size());
    for(const auto &sample:data)times.append(sample.tick);
    return times;
}
static QVector<int> graphTimes(const Keys &data){return data.keys();}
// Rotation curves are edited as pitch, yaw, roll. The log stores their
// physical axes X (roll), Y (pitch), Z (yaw).
static int bookmarkComponent(int axis,bool rotation){return rotation?(axis+1)%3:axis;}
void QtGraphBookmarks(const void *layer,int count,const int *ticks,const int *axisCounts,bool explicitlyEmpty){
    const auto id=clipGuid(layer);
    QVector<int> times;
    bool rotation=false;
    if(auto c=curveFor(id))times=graphTimes(c->keys);
    else if(motions.contains(id)){
        const auto &m=motions[id];times=graphTimes(m.keys);rotation=m.rotation;
    }
    if(times.isEmpty())return;
    const SampleMask all=asSet(times);
    auto mask=all;
    for(int i=0;i<count;++i)mask.remove(ticks[i]);
    // Unmarked retail logs implicitly key every sample. A deliberate
    // Remove Keys on the whole layer needs the opposite interpretation.
    if(mask.size()==all.size() && !explicitlyEmpty)return;
    if(explicitlyEmpty){mask=all;axisCounts=nullptr;}
    if(!mask.isEmpty())originalTicks[id]=mask;
    setMask(id,mask);
    if(!axisCounts)return;
    const int starts[]={0,axisCounts[0],axisCounts[0]+axisCounts[1]};
    for(int axis=0;axis<3;++axis){
        const int c=bookmarkComponent(axis,rotation);
        auto hidden=all;
        for(int j=0;j<axisCounts[c];++j)hidden.remove(ticks[starts[c]+j]);
        if(hidden!=mask)originalTicks[graphAxisId(id,axis)]=hidden;
        setAxisMask(id,axis,hidden);
    }
}
static bool maskChanged(const QString &id){
    const auto base=originalTicks.value(id);
    if(generatedTicks.value(id)!=base)return true;
    if(motions.contains(id))for(int axis=0;axis<3;++axis)
        if(graphAxisMask(id,axis)!=originalTicks.value(graphAxisId(id,axis),base))return true;
    return false;
}
static TangentRows originalTangents;
static void writeGraphTangents(SessionFile::DmxWriter &,const dmx::Document &);
static void storeTangentAdjustments(QSettings &);
static bool readTangentAdjustments(QSettings &,TangentRows &,const SampleMasks &,const QMap<QString,Keys> &,const QMap<QString,Samples> &);
static bool graphMasksChanged(){
    if(graphTangentState!=originalTangents)return true;
    for(auto &m:motions)if(m.animated && maskChanged(m.id))return true;
    for(auto &c:curves)if(maskChanged(c.id))return true;
    return false;
}
static void storeGraphMasks(QSettings &out){
    storeTangentAdjustments(out);
    out.beginGroup("GraphSamples");
    auto store=[&](const QString &id){
        QByteArray bytes;
        for(int t:generatedTicks.value(id))bytes+=SessionFile::word(t);
        out.setValue(id,bytes);
    };
    for(auto &m:motions)if(m.animated && maskChanged(m.id)){
        // Include the common entry even when it is empty or unchanged.
        // It replaces the entire set of overrides from the original log.
        store(m.id);
        for(int axis=0;axis<3;++axis){
            const auto key=graphAxisId(m.id,axis);
            if(generatedTicks.contains(key))store(key);
        }
    }
    for(auto &c:curves)if(maskChanged(c.id))store(c.id);
    out.endGroup();
}
static bool readGraphMasks(QSettings &in,SampleMasks &result,const QMap<QString,Keys> &logs,const QMap<QString,Samples> &poses,TangentRows &tangents){
    result=originalTicks;
    in.beginGroup("GraphSamples");
    const auto entries=asSet(in.childKeys());
    auto read=[&](const QString &key,const QVector<int> &times,SampleMask &mask){
        const auto raw=in.value(key).toByteArray();
        if(raw.size()%4 || raw.size()/4>times.size())return false;
        for(int j=0;j<raw.size();j+=4){
            int t;memcpy(&t,raw.constData()+j,4);
            if(!std::binary_search(times.constBegin(),times.constEnd(),t))return false;
            mask.insert(t);
        }
        return true;
    };
    int consumed=0;
    for(const auto &id:entries){
        if(id.contains('~'))continue;
        QVector<int> times;
        const bool transform=poses.contains(id) || motions.contains(id);
        if(logs.contains(id))times=graphTimes(logs.value(id));
        else if(poses.contains(id))times=graphTimes(poses.value(id));
        else if(auto c=curveFor(id))times=graphTimes(c->base);
        else if(motions.contains(id))times=graphTimes(motions[id].base);
        else return false;
        SampleMask common;
        if(!read(id,times,common))return false;
        ++consumed;
        if(common.isEmpty())result.remove(id);else result[id]=common;
        if(!transform)continue;
        SampleMask intersection;
        for(int axis=0;axis<3;++axis){
            const auto key=graphAxisId(id,axis);
            result.remove(key);
            SampleMask mask;
            if(entries.contains(key)){
                if(!read(key,times,mask))return false;
                ++consumed;
                if(mask!=common)result[key]=mask;
            }else mask=common; // old adjustments stored just the shared mask
            if(axis==0)intersection=mask;else intersection.intersect(mask);
        }
        if(intersection!=common)return false;
    }
    in.endGroup();
    if(consumed!=entries.size() || in.status()!=QSettings::NoError)return false;
    // Older retimes could drop a key on one component without changing
    // the shared mask, so they have no GraphSamples entry. Retain only
    // inherited overrides for sample times that still exist.
    for(auto it=poses.constBegin();it!=poses.constEnd();++it){
        const auto &id=it.key();
        if(entries.contains(id))continue;
        const auto names=graphMaskIds(id);
        SampleMask times;
        for(const auto &key:names)if(result.contains(key)){
            if(times.isEmpty())times=asSet(graphTimes(it.value()));
            result[key].intersect(times);
            if(result.value(key).isEmpty() || (key!=id && result.value(key)==result.value(id)))result.remove(key);
        }
    }
    return readTangentAdjustments(in,tangents,result,logs,poses);
}
template<class Log> static QByteArray graphAnchors(const QString &id,const Log &keys,int axis=-1){
    const auto skip=axis<0?generatedTicks.value(id):graphAxisMask(id,axis);
    QVector<int> times;
    for(int t:graphTimes(keys))if(!skip.contains(t))times.append(t);
    return SessionFile::indexList(times);
}
// Bookmark arrays are shared by the entire log. Update only ticks touched
// by the editable layer. Preserve a removed marker on its own component
// if any lower layer still owns that time.
static void writeGraphBookmarks(SessionFile::DmxWriter &out,const dmx::Document &src){
    writeGraphTangents(out,src);
    for(int i=0;i<int(src.nodes.size());++i){
        const auto &log=src[i];
        const bool scalar=log.type=="DmeFloatLog",rotation=log.type=="DmeQuaternionLog";
        if(!scalar && !rotation && log.type!="DmeVector3Log")continue;
        auto layers=log.find("layers");
        if(!layers || layers->refs.empty() || layers->refs.back()<0)continue;
        const auto id=clipGuid(src[layers->refs.back()].guid.data());
        QVector<int> before,after;
        if(scalar){
            auto c=curveFor(id);
            if(!c || (c->keys==c->base && !maskChanged(id)))continue;
            before=graphTimes(c->base);after=graphTimes(c->keys);
        }else{
            auto m=motions.constFind(id);
            if(m==motions.constEnd() || (m->keys==m->base && !maskChanged(id)))continue;
            before=graphTimes(m->base);after=graphTimes(m->keys);
        }
        if(before==after && !maskChanged(id))continue;
        const auto current=asSet(after);
        // A log can share bookmark times with lower layers. Keep the
        // empty-selection distinction on this particular editable layer.
        const int layer=layers->refs.back();
        const bool empty=!current.isEmpty() && (current-generatedTicks.value(id)).isEmpty();
        if(bool(src.num(layer,"sfmGraphKeysRemoved",0))!=empty)
            out.replaceField(src,layer,"sfmGraphKeysRemoved",4,SessionFile::flag(empty));
        const auto affected=asSet(before)|current;
        const char *fields[]={"bookmarksX","bookmarksY","bookmarksZ"};
        for(int axis=0;axis<(scalar?1:3);++axis){
            const char *field=scalar?"bookmarks":fields[bookmarkComponent(axis,rotation)];
            auto attr=log.find(field);
            SampleMask existing;
            if(attr){
                if(attr->kind!=21)throw std::runtime_error("Unsupported graph bookmark attribute.");
                for(size_t k=0;k<attr->count;++k)existing.insert(int(src.number(*attr,k)));
            }
            // When an implicit log gets its first explicit marker, materialize
            // every other surviving anchor, including the untouched axes.
            const auto keyed=current-(scalar?generatedTicks.value(id):graphAxisMask(id,axis));
            SampleMask removed=(existing & affected)-keyed;
            for(size_t j=0;j+1<layers->refs.size() && !removed.isEmpty();++j){
                const int lower=layers->refs[j];
                auto times=lower<0?nullptr:src[lower].find("times");
                if(!times || times->kind!=21){removed.clear();break;}
                for(size_t k=0;k<times->count && !removed.isEmpty();++k)
                    removed.remove(int(src.number(*times,k)));
            }
            auto keep=(existing-removed)|keyed;
            // Leave shared anchors in the native arrays. Only record the
            // exceptions a log-wide bookmark cannot express on this layer.
            const char *exceptions[]={"sfmGraphHiddenX","sfmGraphHiddenY","sfmGraphHiddenZ"};
            auto slot=exceptions[bookmarkComponent(axis,rotation)];
            auto hidden=((keep&current)-keyed).values();
            if(!hidden.isEmpty() || src[layer].find(slot)){
                std::sort(hidden.begin(),hidden.end());
                out.replaceField(src,layer,slot,21,SessionFile::indexList(hidden));
            }
            if(keep==existing)continue;
            auto times=keep.values();
            std::sort(times.begin(),times.end());
            out.replaceField(src,i,field,21,SessionFile::indexList(times));
        }
    }
}
