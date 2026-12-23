// Stable edit identities survive detaching and re-creating a native set.
// Attribute names keep the mapping independent of registration order.
static void disconnectGraphs();
static QByteArray layerId(const QString &owner,const QByteArray &name){
    return QCryptographicHash::hash(owner.toLatin1()+"/"+name,QCryptographicHash::Sha1).left(16);
}
static QString layerKey(const QString &owner,const QByteArray &name){
    return QString::fromLatin1(layerId(owner,name).toHex());
}
struct GeneratedSet {
    LiveChannels channels={};
    QStringList poses,scalars;
    static void expectTransform(NewLayerIds &ids,const QString &owner,const QByteArray &name){
        ids.transforms.insert(layerKey(owner,"dag/"+name));
        ids.poses[layerKey(owner,name+"/position")]=false;
        ids.poses[layerKey(owner,name+"/orientation")]=true;
    }
    void transform(const QString &owner,int shot,int model,int bone,const QByteArray &name,const LiveTransform &bound){
        auto target=layerId(owner,"dag/"+name);
        auto t=clipGuid(target.constData());
        poses<<t;
        auto p=bound.position,q=bound.orientation;p.tick=q.tick=0;
        QtTransform(target.constData(),shot,model,name.constData(),bone,bound.ref,p,q);
        for(int i=0;i<2;++i){
            auto id=layerId(owner,name+(i?"/orientation":"/position"));
            QtTransformLayer(target.constData(),i,bound.parts[i],id.constData(),i?&bound.orientation:&bound.position,1,channels.active);
            motions[clipGuid(id.constData())].generated=true;
            motions[staticId(t,i)].generated=true;
        }
    }
    void scalar(const QString &owner,int shot,int model,const QString &group,const QByteArray &name,float initial,
                const QtLog &log,int order,float neutral){
        auto id=layerId(owner,name);
        QtRegisterLog(log,shot,model,group.toUtf8(),name.constData(),id.constData(),1,&channels.start,&initial,neutral);
        QtControlGroup(id.constData(),"",order,0);
        auto key=clipGuid(id.constData());
        curves[key].generated=true;scalars<<key;
    }
    void clear(){
        disconnectGraphs();
        for(const auto &key:poses){
            if(lockEdits.contains(key))applyLink(key,{});
            auto t=transforms.take(key);handleIds.remove(t.ref.transform);
            for(int i=0;i<2;++i){
                for(const auto &id:t.drivers[i]){
                    for(const auto &mask:graphMaskIds(id))generatedTicks.remove(mask);
                    motions.remove(id);
                }
                motions.remove(staticId(key,i));
            }
        }
        for(const auto &key:scalars){
            generatedTicks.remove(key);
            auto c=curves.take(key);if(c.model!=-1)flexLogs.remove(c.flex());
        }
        poses.clear();scalars.clear();
    }
    void write(SessionFile::ChannelWriter &writer)const{
        using namespace SessionFile;
        for(const auto &key:poses){
            auto &t=transforms[key];
            for(int i=0;i<2;++i){
                const auto &samples=motions[t.drivers[i].first()].keys;
                auto &data=writer.samples[t.name.toUtf8()+(i?"/orientation":"/position")];
                data.target=t.id;
                for(int axis=0;axis<3;++axis)
                    data.anchors[bookmarkComponent(axis,i!=0)]=graphAnchors(t.drivers[i].first(),samples,axis);
                data.times=data.values=word(samples.size());
                for(auto &k:samples){data.times+=word(k.tick);data.values.append((const char*)k.v,i?16:12);}
            }
        }
        for(const auto &key:scalars){
            auto &c=curves[key];
            auto &data=writer.samples[c.name.toUtf8()];
            data.anchors[0]=graphAnchors(c.id,c.keys);
            data.times=data.values=word(c.keys.size());
            for(auto i=c.keys.constBegin();i!=c.keys.constEnd();++i){
                data.times+=word(i.key());data.values+=real(i.value());
            }
        }
    }
};

// A deleted set releases its native layer handles. Rebind the retained keys
// to the new layers if the user undoes that deletion.
struct SetKeys {
    ParentMap links;
    SampleMasks masks;
    QMap<QString,Samples> poses;
    QMap<QString,Keys> scalars;
    void capture(const GeneratedSet &live){
        for(auto &id:live.poses){
            if(lockEdits.contains(id))links[id]=lockEdits.value(id);
            auto &t=transforms[id];
            for(int j=0;j<2;++j)for(auto &layer:t.drivers[j]){
                poses[layer]=motions[layer].keys;
                for(const auto &key:graphMaskIds(layer))if(generatedTicks.contains(key))masks[key]=generatedTicks.value(key);
            }
        }
        for(auto &layer:live.scalars){
            scalars[layer]=curves[layer].keys;
            if(generatedTicks.contains(layer))masks[layer]=generatedTicks.value(layer);
        }
    }
    void restore()const{
        installLinks(links);
        for(auto i=masks.constBegin();i!=masks.constEnd();++i)setMask(i.key(),i.value());
        for(auto i=poses.constBegin();i!=poses.constEnd();++i)if(motions.contains(i.key()))motions[i.key()].apply(i.value());
        for(auto i=scalars.constBegin();i!=scalars.constEnd();++i)if(auto c=curveFor(i.key()))c->apply(i.value());
    }
};
