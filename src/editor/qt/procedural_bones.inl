// Helpers in a retail animation set often have no channels until first bake.
// The transform itself already exists. Add only its position/rotation logs.
namespace Procedures {
static QMap<QString,GeneratedSet> extra;
static QString layer(const QString &key,int k){return layerKey(key,k?"procedural/orientation":"procedural/position");}
static bool attach(const QString &id,const QStringList &targets){
    if(targets.isEmpty() || extra.contains(id) || !s.recorded.contains(id))return false;
    auto model=s.recorded.value(id);
    GeneratedSet live;live.poses=targets;
    auto &clock=live.channels.clock;clock.film=s.film;clock.shot=modelHosts.value(model.shot).shot;clock.fps=s.fps;
    QVector<LiveTransform> parts(targets.size());QVector<TransformRef> refs;
    for(auto key:targets){
        auto t=transforms.constFind(key);
        if(t==transforms.constEnd() || t->model!=model.handle || !t->ref.dag ||
           !t->drivers[0].isEmpty() || !t->drivers[1].isEmpty())return false;
        refs.append(t->ref);
    }
    if(!QtProcedureTracks(live.channels,refs.size(),refs.constData(),parts.data()))return false;
    for(int i=0;i<targets.size();++i){
        auto key=targets[i];auto guid=QByteArray::fromHex(key.toLatin1());
        for(int k=0;k<2;++k){
            auto name=layer(key,k);auto layerGuid=QByteArray::fromHex(name.toLatin1());
            QtTransformLayer(guid.constData(),k,parts[i].parts[k],layerGuid.constData(),
                k?&parts[i].orientation:&parts[i].position,1,live.channels.active);
            motions[name].generated=true;
        }
    }
    extra[id]=live;++s.revision;return true;
}
static void detach(const QString &id){
    disconnectGraphs();
    auto live=extra.take(id);
    QtProcedureTracks(live.channels,0,nullptr,nullptr);
    for(auto key:live.poses)for(int k=0;k<2;++k){
        auto name=layer(key,k);motions.remove(name);
        for(const auto &mask:graphMaskIds(name))generatedTicks.remove(mask);
        transforms[key].drivers[k].removeAll(name);
        auto &m=motions[staticId(key,k)];m.publish(m.keys);
    }
    ++s.revision;
}
struct Attach:QUndoCommand{
    QString id;QStringList targets;bool first=true;
    Attach(QString id,QStringList targets):id(id),targets(targets){}
    void undo(){detach(id);}
    void redo(){if(!first)attach(id,targets);first=false;}
};
static void store(QSettings &out){
    out.beginGroup("HelperChannels");
    for(auto i=extra.constBegin();i!=extra.constEnd();++i)out.setValue(i.key(),i->poses);
    out.endGroup();
}
using ChannelLists=QMap<QString,QStringList>;
static bool read(QSettings &in,NewLayerIds &expected,ChannelLists &lists){
    in.beginGroup("HelperChannels");
    for(auto id:in.childKeys()){
        if(!s.recorded.contains(id))return false;
        auto targets=in.value(id).toStringList();
        if(targets.isEmpty() || targets.removeDuplicates())return false;
        for(auto key:targets){
            auto t=transforms.constFind(key);
            if(t==transforms.constEnd() || t->model!=s.recorded[id].handle || t->bone<0 || !t->ref.dag)return false;
            for(int k=0;k<2;++k){
                auto name=layer(key,k);
                if(!t->drivers[k].isEmpty() && (!extra.value(id).poses.contains(key) || t->drivers[k].first()!=name))return false;
                expected.poses[name]=k;
            }
        }
        lists[id]=targets;
    }
    in.endGroup();return true;
}
static QString write(QByteArray &bytes){
    if(extra.isEmpty())return {};
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
        DmxWriter doc;doc.import(src,bytes);
        QMap<QString,int> indices;
        for(int i=0;i<int(src.nodes.size());++i)indices[clipGuid(src[i].guid.data())]=i;
        QMap<int,QVector<int>> tracks,sets;
        for(auto it=extra.constBegin();it!=extra.constEnd();++it){
            auto rec=s.recorded.value(it.key());
            int model=indices.value(it.key(),-1),shot=indices.value(rec.shot,-1),set=-1;
            if(model<0 || shot<0)throw std::runtime_error("Missing procedural bone owner.");
            for(int i:src[shot].refs("animationSets"))if(i>=0 && src[i].ref("gameModel")==model){set=i;break;}
            ChannelWriter writer(doc,rec.name.toUtf8()+"_helpers");it->write(writer);
            for(auto key:it->poses){
                int t=indices.value(key,-1);if(t<0)throw std::runtime_error("Missing helper transform.");
                auto data=[&](int k){auto &keys=motions[layer(key,k)].keys;
                    if(keys.isEmpty())throw std::runtime_error("Empty helper channel.");
                    return QByteArray((const char*)keys.first().v,k?16:12);};
                writer.transform(t,transforms[key].name.toUtf8(),data(0),data(1));
            }
            if(set<0){
                set=doc.add("DmeAnimationSet",rec.name.toUtf8());sets[shot]<<set;
                doc.set(set,"gameModel",1,word(model));doc.set(set,"controls",15,indexList(writer.controls));
            }else doc.appendRefs(src,set,"controls",writer.controls);
            auto &span=it->channels;
            int clip=writer.channelClip(span.start,span.duration,span.start);
            tracks[shot]<<channelTrack(doc,QVector<int>()<<clip);
        }
        for(int shot:sets.keys())doc.appendRefs(src,shot,"animationSets",sets[shot]);
        for(int shot:tracks.keys())doc.appendRefs(src,shot,"trackGroups",tracks[shot]);
        bytes=doc.encode();return {};
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}
class Toggle:public QUndoCommand{
    QString id;
    bool state;
    void apply(bool value){
        if(!addedModels.contains(id))return;
        auto &model=addedModels[id];model.procedures=value;
        QtModelProcedures(model.handle,value);++s.revision;
    }
public:
    Toggle(QString id,bool value):id(id),state(value){setText(value?QObject::tr("Enable procedural bones"):QObject::tr("Bake procedural bones"));}
    void redo(){apply(state);}
    void undo(){apply(!state);}
};
static QString change(int handle,QUndoStack &history,bool enable){
    int indices[256];bool live=false;
    PoseKey rest[512];
    int count=QtProceduralBones(handle,indices,256,live,rest);
    if(count<1 || live==enable)return QObject::tr("Select an available model with compatible procedural bones.");
    auto id=s.uid(handle);bool created=addedModels.contains(id);
    FieldKey field={QByteArray(),"evaluateProceduralBones"};FieldChange before;
    before.type=4;
    if(!created && (!fieldRead(handle,field,before) || !originalOwner(field.guid)))
        return QObject::tr("The model's procedural setting is unavailable or controlled by an animation.");
    QStringList missing;
    QMap<QString,Samples> baked;
    if(enable){
        // A baked jiggle pose must not become the goal of the next spring
        // simulation. Keep the existing channel identities and restore the
        // studio rest values in a single undoable edit.
        for(int i=0;i<count;++i)for(auto &t:transforms)
            if(t.shot==s.shotId && t.model==handle && t.bone==indices[i]){
                if(currentLink(t.id).flags)return QObject::tr("Unlock %1 before enabling procedural motion.").arg(t.name);
                for(int k=0;k<2;++k){
                    if(t.blocked[k] || t.drivers[k].size()>1)return QObject::tr("Unsupported channels on %1.").arg(t.name);
                    auto &m=motions[t.drivers[k].isEmpty()?staticId(t.id,k):t.drivers[k].first()];
                    auto v=rest[i*2+k];if(m.animated)v.tick=m.keys.isEmpty()?m.tick():m.keys.first().tick;
                    baked[m.id]=Samples(1,v);
                }
            }
    }else{
        int first=0,end=0;
        for(const auto &clip:s.clips)if(!clip.lane && clip.id==s.uid(s.shotId)){first=qMax(0,clip.begin);end=qMin(s.count,clip.end);break;}
        if(end<=first && s.trackHost.filmId && clipGuid(s.trackHost.filmId)==s.uid(s.shotId))end=s.count;
        if(end<=first)return QObject::tr("Select a shot with visible animation.");
        QMap<int,QString> bones;
        for(auto &t:transforms)if(t.shot==s.shotId && t.model==handle && t.bone>=0)bones[t.bone]=t.id;
        QStringList targets;
        for(int i=0;i<count;++i){
            auto key=bones.value(indices[i]);
            if(key.isEmpty())return QObject::tr("The model is missing a helper bone.");
            auto &t=transforms[key];targets<<key;
            if(t.blocked[0] || t.blocked[1] || currentLink(key).flags)
                return QObject::tr("Unlock %1 before baking.").arg(t.name);
            if(t.drivers[0].isEmpty() && t.drivers[1].isEmpty() && !created)missing<<key;
            else for(int k=0;k<2;++k){
                if(t.drivers[k].size()!=1)return QObject::tr("Unsupported channel layout for %1.").arg(t.name);
                auto &m=motions[t.drivers[k].first()];
                if(!m.active(m.log,first) || !m.active(m.log,end-1))
                    return QObject::tr("The tracks for %1 do not cover this shot.").arg(t.name);
            }
        }
        Biped::State result;result.data.resize(count);
        if(!QtSampleProcedures(handle,modelHosts.value(s.uid(s.shotId)).shot,first,end,s.frame,&result,Biped::emitSample))
            return QObject::tr("Could not sample this model's bone procedures throughout the shot.");
        if(!missing.isEmpty() && !attach(id,missing))return QObject::tr("Cannot attach the new procedural channels.");
        for(int i=0;i<count;++i)for(int k=0;k<2;++k){
            auto &keys=result.data[i].keys[k];
            auto &m=motions[transforms[targets[i]].drivers[k].first()];
            int last=INT_MIN;
            for(auto &sample:keys){
                sample.tick=m.log.tick(m.log,sample.tick);
                if(sample.tick<=last){
                    if(!missing.isEmpty())detach(id);
                    return QObject::tr("The destination time scale cannot hold every sample.");
                }
                last=sample.tick;
            }
            if(keys.isEmpty()){
                if(!missing.isEmpty())detach(id);
                return QObject::tr("No procedural samples.");
            }
            Biped::trimHolds(keys);
            int a=m.index(keys.first().tick),b=m.index(keys.last().tick);
            if(b<m.keys.size() && m.keys[b].tick==keys.last().tick)++b;
            baked[m.id]=m.keys.mid(0,a)+keys+m.keys.mid(b);
        }
    }
    auto after=before;after.value=SessionFile::flag(enable);
    if(!created && !applyField(field,after)){
        if(!missing.isEmpty())detach(id);
        return QObject::tr("Could not change the procedural bone setting.");
    }
    // Retail CUndoScopeGuard labels in elements/createsfmanimation.cpp.
    history.beginMacro(enable?QObject::tr("Enable procedural bones"):QObject::tr("Bake procedural bones"));
    if(!missing.isEmpty())history.push(new Attach(id,missing));
    for(auto i=baked.constBegin();i!=baked.constEnd();++i)
        history.push(new TransformCommand(&motions[i.key()],i.value()));
    if(created)history.push(new Toggle(id,enable));
    else history.push(new FieldCommand(field,before,after));
    history.endMacro();return {};
}
} // namespace Procedures
