// Preserve unknown session elements, identity, layer metadata and unedited
// samples. Expand packed transform samples only when that layer changes.
static QString exportAnimation(QByteArray &result,const QString &omitBiped){
    QByteArray original=s.basis;
    if(original.isEmpty())return QObject::tr("The session bytes were unavailable at load time.");
    QMap<QString,const Curve*> changed;
    for(auto i=curves.constBegin();i!=curves.constEnd();++i)if(!i->generated && i->base!=i->keys)changed.insert(i.key(),&i.value());
    QMap<QString,const Clip*> timing,muted,tracks;
    bool reorder=false;
    int lastStart=INT_MIN;
    for(auto &c:s.clips){
        auto a=c.state,b=c.original;
        if(c.added)continue;
        if(a.start!=b.start || a.duration!=b.duration || a.offset!=b.offset)timing[c.timeId]=&c;
        if(a.muted!=b.muted)muted[c.id]=&c;
        if(!c.lane && a.trackMuted!=b.trackMuted)tracks[c.trackId]=&c;
        if(!c.lane){
            if(a.start<lastStart)reorder=true;
            lastStart=a.start;
        }
    }
    bool moved=false;
    for(const auto &m:motions)if(!(m.keys==m.base)){moved=true;break;}
    bool relit=false,addedLights=false;
    for(const auto &l:lights)if(l.dirty()){relit=true;addedLights|=l.added;}
    bool marked=!ParticleDefs::edited.isEmpty() || !ScaleControls::active.isEmpty() || !MaterialSets::edits.isEmpty() || !Biped::active.isEmpty() || !lockEdits.isEmpty() || !attachedEyes.isEmpty() || !createdParticles.isEmpty() || !changedParticles().isEmpty() || !fieldEdits.isEmpty() || bookmarksChanged() || soundsChanged() || camerasChanged() || !changed.isEmpty() || moved || graphMasksChanged();
    QMap<int,Patch> patches;
    NewValueArrays missing;
    try{
        dmx::Document doc(dmx::Bytes(original.begin(),original.end()));
        if(relit){QString error=patchLights(doc,patches);if(!error.isEmpty())return error;}
        if(moved){QString error=patchTransforms(doc,original,patches,missing);if(!error.isEmpty())return error;}
        QString filmTrack;
        QMap<QString,int> starts;
        if(reorder)for(auto &c:s.clips)if(!c.lane){filmTrack=c.trackId;starts[c.id]=c.state.start;}
        for(auto &node:doc.nodes){
            if(node.type!="DmeFloatLogLayer" && node.type!="DmeTimeFrame" && node.type!="DmeTrack" &&
               node.type!="DmeFilmClip" && node.type!="DmeSoundClip")continue;
            QString id=clipGuid(node.guid.data());
            if(auto c=timing.take(id)){
                auto field=[&](const char *key,int from,int to){
                    if(from==to)return true;
                    auto a=node.find(key);
                    if(!a || a->kind!=7 || doc.number(*a)!=from)return false;
                    patches[int(a->data)]=Patch{4,QByteArray((const char*)&to,4)};
                    return true;
                };
                if(!field("start",c->original.start,c->state.start) || !field("duration",c->original.duration,c->state.duration)
                    || !field("offset",c->original.offset,c->state.offset))
                    return QObject::tr("Invalid source timing on %1.").arg(c->name);
            }
            bool track=node.type=="DmeTrack";
            if(auto c=track?tracks.take(id):muted.take(id)){
                auto a=node.find("mute");
                if(!a || a->kind!=4 || doc.number(*a)!=int(track?c->original.trackMuted:c->original.muted))
                    return QObject::tr("Invalid mute state on %1.").arg(c->name);
                patches[int(a->data)]=Patch{1,QByteArray(1,char(track?c->state.trackMuted:c->state.muted))};
            }
            if(track && filmTrack==id){
                auto children=node.find("children");
                if(!children || children->kind!=15 || children->refs.size()!=size_t(starts.size()))
                    return QObject::tr("Cannot reorder this film track.");
                QMultiMap<int,int> order;
                for(int child:children->refs){
                    if(child<0)return QObject::tr("Missing film clip.");
                    QString clip=clipGuid(doc[child].guid.data());
                    if(!starts.contains(clip))return QObject::tr("Unrecognized film clip.");
                    order.insert(starts.take(clip),child);
                }
                QByteArray indices;
                for(int child:order)indices.append((const char*)&child,4);
                patches[int(children->data)]=Patch{int(indices.size()),indices};
                filmTrack.clear();
            }
            if(node.type!="DmeFloatLogLayer")continue;
            const Curve *c=changed.take(id);
            if(!c)continue;
            auto t=node.find("times"),v=node.find("values"),types=node.find("curvetypes"),compressed=node.find("compressed");
            if(!t || !v || t->kind!=21 || v->kind!=17 || t->count!=v->count || t->count!=size_t(c->base.size()) ||
               (c->b.writeCurve?(!types || types->kind!=16 || types->count!=t->count):(types && types->count)) || (compressed && !doc.binary(*compressed).empty()))
                return QObject::tr("Unsupported encoding on %1.").arg(c->name);
            int index=0;
            for(auto k=c->base.constBegin();k!=c->base.constEnd();++k,++index)
                if(k.key()!=doc.number(*t,index) || k.value()!=doc.number(*v,index) ||
                   (c->b.writeCurve && c->base.words.value(k.key())!=doc.number(*types,index)))
                    return QObject::tr("Source key mismatch on %1.").arg(c->name);
            int n=c->keys.size();
            if(c->b.writeCurve && !n)return QObject::tr("A curve must retain at least one sample.");
            QByteArray ticks((const char*)&n,4),values=ticks,words=ticks;
            for(auto k=c->keys.constBegin();k!=c->keys.constEnd();++k){
                int time=k.key();float value=k.value();
                ticks.append((const char*)&time,4);values.append((const char*)&value,4);
                if(c->b.writeCurve)words+=SessionFile::word(c->keys.words.value(time));
            }
            int len=int(4+4*t->count);
            patches.insert(int(t->data)-4,Patch{len,ticks});
            patches.insert(int(v->data)-4,Patch{len,values});
            if(c->b.writeCurve)patches.insert(int(types->data)-4,Patch{len,words});
        }
        if(!timing.isEmpty() || !muted.isEmpty() || !tracks.isEmpty() || !filmTrack.isEmpty())return QObject::tr("Edited clips could not be matched to the source.");
        if(!changed.isEmpty())return QObject::tr("Some edited layers are missing in the source session.");
    }catch(const std::exception &err){return QString::fromLocal8Bit(err.what());}
    // Apply all variable-length edits before indexing the original blocks
    // again for insertion into the node table.
    int previous=original.size();
    for(auto i=patches.constEnd();i!=patches.constBegin();){
        --i;
        if(i.key()<0 || i.key()+i->length>previous)return QObject::tr("Invalid edit offset.");
        original.replace(i.key(),i->length,i->bytes);previous=i.key();
    }
    if(!missing.isEmpty()){
        // Some compressed layers omit the empty values array altogether.
        // Node indices remain stable through the byte patches above.
        try{
            dmx::Document doc(dmx::Bytes(original.begin(),original.end()));
            SessionFile::DmxWriter out;out.import(doc,original);
            for(auto i=missing.constBegin();i!=missing.constEnd();++i)out.set(i.key(),"values",i->first,i->second);
            original=out.encode();
        }catch(const std::exception &err){return QString::fromLocal8Bit(err.what());}
    }
    if(marked || addedLights || !addedModels.isEmpty()){
        auto error=exportModels(original,result,omitBiped);if(!error.isEmpty())return error;
    }else result=original;
    auto error=Biped::prune(result,omitBiped);
    return error.isEmpty()?Procedures::write(result):error;
}
