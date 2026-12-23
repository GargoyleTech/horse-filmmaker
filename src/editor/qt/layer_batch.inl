// A flattened key inherits handles from the highest finite layer covering
// its time. Never attach the previous base handles to a replacement pose.
static void mergeLayerHandles(SessionFile::DmxWriter &out,const dmx::Document &src,int owner,
                              int channel,int base,const QVector<PoseKey> &samples){
    using namespace SavedTangents;
    const auto &log=src[owner];
    const auto &layers=log.refs("layers");
    int graph=base?layers[base]:src[channel].ref("graphCurve");
    const bool create=graph<0;
    const int dest=layers[base];
    bool metadata=!base && !create;
    for(int i=base;!metadata && i<int(layers.size());++i){
        const auto &layer=src[layers[i]];
        metadata=layer.find("sfmGraphKeysRemoved") || layer.find("sfmGraphHiddenX") ||
                 layer.find("sfmGraphHiddenY") || layer.find("sfmGraphHiddenZ");
        for(int c=0;c<3 && !metadata;++c)metadata=layer.find(fieldName(Time,c,true).constData())!=nullptr;
    }
    if(!metadata)return;
    const auto ticks=asSet(graphTimes(samples));
    const char *hiddenFields[]={"sfmGraphHiddenX","sfmGraphHiddenY","sfmGraphHiddenZ"};
    SampleMask unkeyed;
    for(int component=0;component<(log.type=="DmeFloatLog"?1:3);++component){
        TangentKeys merged;
        SampleMask hidden;
        bool hadFields=false;
        const auto field=fieldName(Time,component,base!=0);
        for(int i=base;i<int(layers.size());++i){
            int layer=layers[i];
            auto times=src[layer].find("times");
            if(!times || !times->count)continue;
            int first=int(src.number(*times,0)),last=int(src.number(*times,times->count-1));
            auto removeCovered=[&](SampleMask &mask){
                for(auto it=mask.begin();it!=mask.end();)
                    if(*it>=first && *it<=last)it=mask.erase(it);else ++it;
            };
            removeCovered(hidden);
            if(!component){
                removeCovered(unkeyed);
                if(src.num(layer,"sfmGraphKeysRemoved",0))
                    for(int t:ticks)if(t>=first && t<=last)unkeyed.insert(t);
            }
            for(auto it=merged.lowerBound(first);it!=merged.end() && it.key()<=last;)it=merged.erase(it);
            auto attr=src[layer].find(hiddenFields[component]);
            if(attr && attr->kind==21)for(size_t n=0;n<attr->count;++n){
                int t=int(src.number(*attr,n));if(ticks.contains(t))hidden.insert(t);
            }
            int source=i?layer:(create?-1:graph);
            if(source<0 || !src[source].find(fieldName(Time,component,i!=0).constData()))continue;
            TangentKeys input;
            if(!readComponent(src,source,component,input,i!=0))
                throw std::runtime_error("Invalid tangent arrays on the selected animation layer.");
            hadFields=true;
            for(auto it=input.cbegin();it!=input.cend();++it)
                if(it.key()>=first && it.key()<=last && ticks.contains(it.key()))merged.insert(it.key(),it.value());
        }
        hidden|=unkeyed;
        if(!hidden.isEmpty() || src[dest].find(hiddenFields[component])){
            auto sorted=hidden.values();std::sort(sorted.begin(),sorted.end());
            out.replaceField(src,dest,hiddenFields[component],21,SessionFile::indexList(sorted));
        }
        for(int t:hidden)merged.remove(t);
        if(!hadFields || (merged.isEmpty() && (create || !src[graph].find(field.constData()))))continue;
        if(graph<0){
            graph=out.add("DmeGraphEditorCurve","graphCurve");
            out.replaceField(src,channel,"graphCurve",1,SessionFile::word(graph));
        }
        QByteArray fields[FieldCount];
        for(auto &f:fields)f=SessionFile::word(merged.size());
        for(auto it=merged.cbegin();it!=merged.cend();++it)encode(fields,it.key(),it.value());
        for(int f=0;f<FieldCount;++f){
            auto name=fieldName(f,component,base!=0);
            if(create)out.set(graph,name,kinds[f],fields[f]);
            else out.replaceField(src,graph,name.constData(),kinds[f],fields[f]);
        }
    }
    const bool empty=!ticks.isEmpty() && unkeyed.size()==ticks.size();
    if(bool(src.num(dest,"sfmGraphKeysRemoved",0))!=empty)
        out.replaceField(src,dest,"sfmGraphKeysRemoved",4,SessionFile::flag(empty));
}

// Resolve stable IDs once per session. Merging a selected skeleton used
// to reparse and re-encode the entire DMX separately for every component.
static QString writeFlattenBatch(QByteArray &after,void *film,const QVector<ScriptFlatten> &requests,
                                 bool byLog,QMap<QString,QString> &mapped,int *skipped=nullptr){
    if(requests.isEmpty())return {};
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        QHash<QString,int> wanted;
        for(const auto &r:requests)wanted.insert(r.id,-1);
        QHash<int,int> owners,channels,graphOwners;
        for(int i=0;i<int(src.nodes.size());++i){
            if(src[i].type=="DmeChannel"){
                int id=src[i].ref("log"),graph=src[i].ref("graphCurve");
                if(id>=0)channels[id]=channels.contains(id)?-1:i;
                if(graph>=0)++graphOwners[graph];
            }
            auto it=wanted.find(Transfer::guid(src,i));
            if(it==wanted.end())continue;
            if(it.value()!=-1)return QObject::tr("Duplicate element ID in session.");
            it.value()=i;
            if(!byLog)owners.insert(i,-1);
        }
        if(!byLog)for(int i=0;i<int(src.nodes.size());++i)
            for(const auto &a:src[i].attrs)for(int ref:a.refs){
                auto it=owners.find(ref);
                if(it!=owners.end())it.value()=it.value()==-1 && a.name=="layers" && a.kind==15?i:-2;
            }
        SessionFile::DmxWriter out;
        out.import(src,after);
        QSet<int> seen;
        auto merge=[&](const ScriptFlatten &request)->QString{
            const int selected=wanted.value(request.id,-1);
            if(selected<0)return QObject::tr("The selected element is missing from the session.");
            const int owner=byLog?selected:owners.value(selected,-1);
            if(owner==-2)return QObject::tr("This layer is shared or referenced by another element.");
            if(seen.contains(owner))return QObject::tr("The same log was requested twice.");
            seen.insert(owner);
            const int baseLayer=request.base,flags=request.flags;
            const float threshold=request.threshold;
            if(owner<0)return QObject::tr("The selected layer is no longer attached to a log.");
            const auto &log=src[owner];
            const auto &layers=log.refs("layers");
            if(baseLayer<0 || baseLayer>=int(layers.size()))return QObject::tr("The base layer index is out of range.");
            if(baseLayer==int(layers.size())-1)return {};
            if(!byLog && layers.back()!=selected)return QObject::tr("Select the top layer of a layered track.");
            bool scalar=log.type=="DmeFloatLog",rotation=log.type=="DmeQuaternionLog";
            if(!scalar && !rotation && log.type!="DmeVector3Log")return QObject::tr("This log type cannot be flattened.");
            int kind=scalar?17:rotation?27:24;
            int width=scalar?1:rotation?4:3;
            for(int layer:layers){
                if(layer<0 || src[layer].type!=std::string(log.type)+"Layer")
                    return QObject::tr("Missing or incompatible layer.");
                auto segments=src[layer].find("segmentInterpolation");
                if(segments && segments->count)return QObject::tr("Unsupported segment interpolation.");
            }
            QVector<PoseKey> keys;
            bool left=false,right=false;
            if(!QtFlattenLog(film,log.guid.data(),threshold,flags,baseLayer,&keys,
                [](void *ctx,const PoseKey &key){static_cast<QVector<PoseKey>*>(ctx)->append(key);},left,right))
                return QObject::tr("The track cannot be flattened safely with its current layer data.");
            // Infinite layer flags are transient in this branch and cannot be
            // represented when the structural edit reloads the session.
            if(left || right)return QObject::tr("This track uses infinite layers that cannot be saved after flattening.");
            QByteArray times=SessionFile::word(keys.size()),values=SessionFile::word(keys.size());
            QByteArray words=SessionFile::word(keys.size()),refs=SessionFile::word(baseLayer+1);
            for(int i=0;i<=baseLayer;++i)refs+=SessionFile::word(layers[i]);
            for(const auto &key:keys){
                times+=SessionFile::word(key.tick);
                values.append(reinterpret_cast<const char*>(key.v),width*4);
                words+=SessionFile::word(key.curve);
            }
            int base=layers[baseLayer];
            int channel=channels.value(owner,-1);
            if(channel>=0){
                auto attr=src[channel].find("graphCurve");
                int graph=src[channel].ref("graphCurve");
                if(baseLayer || ((!attr || (attr->kind==1 && attr->strings.empty())) &&
                   (graph<0 || (graphOwners.value(graph)==1 && src[graph].type=="DmeGraphEditorCurve"))))
                    mergeLayerHandles(out,src,owner,channel,baseLayer,keys);
            }
            mapped.insert(request.id,Transfer::guid(src,base));
            out.replaceField(src,owner,"layers",15,refs);
            out.replaceField(src,base,"times",21,times);
            out.replaceField(src,base,"values",kind,values);
            bool curved=log.ref("curveinfo")>=0;
            out.replaceField(src,base,"curvetypes",16,curved?words:SessionFile::word(0));
            out.replaceField(src,base,"compressed",6,SessionFile::word(0));
            return {};
        };
        for(const auto &request:requests){
            auto problem=merge(request);
            if(problem.isEmpty())continue;
            if(!skipped)return problem;
            ++*skipped;
        }
        if(!mapped.isEmpty())after=out.encode();
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
