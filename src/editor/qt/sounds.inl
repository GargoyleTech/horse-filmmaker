void QtTrackHost(const SoundTrackHost &host){s.trackHost=host;}
void QtFilmOverlay(const void *film,const void *effect){s.attachedOverlays[clipGuid(film)]=clipGuid(effect);}
void QtTimelineGroup(const void *parent,const void *group,int handle,const char *name,const char *owner,int count,bool picture,bool muted,bool visible){
    if(picture){s.pictureName=utf(name);s.pictureVisible=visible;s.pictureGroupMuted=muted;s.pictureHandle=handle;s.pictureGroupId=clipGuid(group);return;}
    const auto id=clipGuid(group);
    if(!s.timelineGroups.contains(id))s.groupOrder.append(id);
    s.timelineGroups[id]={clipGuid(parent),utf(name),owner?utf(owner)+" / "+utf(name):utf(name),handle,count,visible};
}
static const void *originalSoundGroup(const QString &name){
    return name=="Narration"?s.trackHost.narrationGroupId:s.trackHost.groupId;
}
static bool attachTrack(Session::Lane lane){
    if(lane.group!="Sound" && lane.group!="Narration")return false;
    if(!s.trackHost.attach(lane.binding,lane.group.toUtf8(),lane.name.toUtf8()))return false;
    lane.groupKey=clipGuid(lane.binding.groupId);lane.rawName=lane.name;
    lane.originalGain=lane.binding.trackGain;lane.originalMute=lane.binding.muted;
    s.tracks.insert(++s.lanes,lane);++s.revision;return true;
}
static void detachTrack(){
    if(!s.lanes || !s.tracks[s.lanes].added)return;
    auto lane=s.tracks.take(s.lanes--);
    if(s.soloSound==lane.id){s.soloSound.clear();++s.audioRevision;}
    s.trackHost.detach(lane.binding,lane.group.toUtf8(),!originalSoundGroup(lane.group));++s.revision;
}
class SoundTrackEdit:public QUndoCommand{
    Session::Lane lane;
    bool active=false;
public:
    SoundTrackEdit(QString name,QString group="Sound"):lane{name,QUuid::createUuid().toRfc4122().toHex(),s.trackHost.prototype,true,group}{
        lane.synched=lane.synchedOrig=true;
        setText(QObject::tr("Add track %1").arg(name));
    }
    void redo(){active=attachTrack(lane);}
    void undo(){if(active)detachTrack();}
};
void QtTimelineTrack(int lane,const char *name,const char *group,const SoundBinding &b,bool synched,bool collapsed,int kind){
    QString label=utf(name);
    if(auto shot=soundOwner(b.base))label=shot->name+" / "+utf(group)+" / "+label;
    auto t=Session::Lane{label,clipGuid(b.base.trackId),b,false,utf(group)};
    t.kind=kind;t.groupKey=clipGuid(b.groupId);t.rawName=utf(name);
    t.originalGain=b.trackGain;t.originalMute=b.muted;
    t.synched=t.synchedOrig=synched;
    t.collapsed=t.collapsedOrig=collapsed;
    s.tracks.insert(lane,t);s.lanes=qMax(lane,s.lanes);
}
void QtTimelineElement(int lane,const char *name,const char *type,int handle,const QtClipRef &ref,const ClipState &state,const void *target,const char *command){
    auto &t=s.tracks[lane];
    Clip c{};c.name=utf(name);c.clipType=utf(type);c.lane=lane;c.ref=ref;
    c.id=clipGuid(ref.clipId);c.timeId=clipGuid(ref.timeId);c.trackId=t.id;
    c.track=t.name;c.original=c.state=state;c.sync();
    if(target){c.triggerId=clipGuid(target);c.triggerText=command;}
    readClipLabel(c);c.elementHandle=handle;s.ids[handle]=c.id;t.elements.append(c);
}
// Keep the explicit mute separate from the transient solo filter. Gain is
// recomputed from independent factors, including when leaving zero volume.
struct TrackMix {float gain;bool muted;};
static TrackMix trackMix(int lane){
    const auto &b=s.tracks[lane].binding;
    return {b.trackGain,b.muted};
}
static void applyTrackMix(int lane,TrackMix mix){
    auto &b=s.tracks[lane].binding;
    if(b.trackGain==mix.gain && b.muted==mix.muted)return;
    b.trackGain=mix.gain;b.muted=mix.muted;b.base.volume=b.groupMuted?0.f:b.groupGain*mix.gain;
    if(b.setTrack)b.setTrack(b.base.track,mix.gain,mix.muted);
    for(auto &c:s.clips)if(c.lane==lane){
        c.state.trackMuted=mix.muted;c.ref.volume=b.base.volume*c.mix.gain;
    }
    ++s.audioRevision;++s.revision;
}
static void syncGroupMute(const QString &guid,bool muted){
    if(guid.isEmpty())return;
    QSet<int> changedLanes;
    for(auto it=s.tracks.begin();it!=s.tracks.end();++it){
        auto &binding=it->binding;
        if(it->groupKey!=guid || binding.groupMuted==muted)continue;
        binding.groupMuted=muted;
        binding.base.volume=muted?0.f:binding.groupGain*binding.trackGain;
        for(auto &clip:it->elements)clip.ref.volume=binding.base.volume*clip.mix.gain;
        changedLanes.insert(it.key());
    }
    if(changedLanes.isEmpty())return;
    for(auto &clip:s.clips)
        if(changedLanes.contains(clip.lane))clip.ref.volume=s.tracks.value(clip.lane).binding.base.volume*clip.mix.gain;
    ++s.audioRevision;++s.revision;
}
class TrackMixEdit:public QUndoCommand{
    QMap<int,TrackMix> before,after;
    static void apply(const QMap<int,TrackMix> &mix){
        for(auto it=mix.cbegin();it!=mix.cend();++it)applyTrackMix(it.key(),it.value());
    }
public:
    TrackMixEdit(const QMap<int,TrackMix> &mix,const QString &label):QUndoCommand(label),after(mix){
        for(int lane:after.keys())before[lane]=trackMix(lane);
    }
    void undo()override{apply(before);}
    void redo()override{apply(after);}
};
static bool loadWave(int lane,const QString &name){
    if(lane<1 || !s.trackHost.prototype.load || name.isEmpty() || name.size()>240 || name.startsWith('/') || name.contains(':') ||
       name.contains("..") || name.contains(QChar(0)) || !supportedSoundPath(name))return false;
    if(!waves.contains(name))s.trackHost.prototype.load(name.toUtf8());
    return waves.contains(name);
}
static Clip soundClip(int lane,const QString &wave,int frame,SoundSettings mix,const Session::Lane *draft=nullptr){
    const auto &track=draft?*draft:s.tracks[lane];
    Clip c;c.ref=track.binding.base;c.lane=lane;c.added=true;c.showWave=true;c.track=track.name;c.wave=c.name=wave;c.trackId=track.id;
    c.id=QUuid::createUuid().toRfc4122().toHex();c.timeId=QUuid::createUuid().toRfc4122().toHex();
    auto &pcm=waves[wave];
    int start=c.filmTime(frame),length=qRound(pcm.count()*10000./pcm.rate);
    int limit=c.filmTime(s.count);
    if(auto owner=soundOwner(c.ref)){
        limit=qMin(limit,c.filmTime(owner->end));
        if(frame<owner->begin)limit=start;
    }
    c.state={start,qMin(qMax(1,length),limit-start),0,false,track.binding.muted};
    c.original=c.state;
    for(auto &other:s.clips)if(other.trackId==c.trackId){c.state.trackMuted=other.state.trackMuted;break;}
    c.mix=c.baseMix=mix;c.sync();return c;
}
static void mixSound(Clip &c,SoundSettings mix){
    auto &binding=s.tracks[c.lane].binding;
    c.mix=mix;c.ref.sourceGain=mix.gain;c.ref.volume=binding.base.volume*mix.gain;
    c.ref.fadeIn=mix.fadeIn;c.ref.fadeOut=mix.fadeOut;
    binding.mix(c.ref,mix);++s.revision;++s.audioRevision;
}
static bool addSound(Clip c,int at){
    auto &binding=s.tracks[c.lane].binding;
    c.ref=binding.base;
    if(!binding.insert(c.ref,c.wave.toUtf8(),c.state,c.mix,c.gameAlias.toUtf8(),c.gamePitch,c.gameLevel))return false;
    if(!c.showWave && c.ref.setWaveVisible)c.ref.setWaveVisible(c.ref.clip,false);
    c.sync();mixSound(c,c.mix);s.clips.insert(at,c);return true;
}
static void detachSound(int i){
    auto &c=s.clips[i];if(!c.added)return;
    auto &binding=s.tracks[c.lane].binding;
    bool last=true;
    for(const auto &other:s.clips)if(other.lane==c.lane && other.id!=c.id){last=false;break;}
    if(last && c.state.trackMuted!=binding.muted){
        auto state=c.state;state.trackMuted=binding.muted;c.ref.write(c.ref,state);
    }
    binding.remove(c.ref);
    s.clips.remove(i);++s.revision;++s.audioRevision;
}
class SoundEdit:public QUndoCommand {
    Clip clip;
    int index;
    bool removing;
    void attach(){addSound(clip,index);}
    void remove(){if(index<s.clips.size() && s.clips[index].id==clip.id)detachSound(index);}
public:
    SoundEdit(const Clip &c,int at,bool deleting=false):clip(c),index(at),removing(deleting){
        setText((deleting?QObject::tr("Remove %1"):QObject::tr("Add %1")).arg(c.name));
    }
    void undo(){if(removing)attach();else remove();}
    void redo(){if(removing)remove();else attach();}
};
// Commit a picker selection as one undoable operation, including a first
// track if needed. Roll back a rejected insert before exposing any clips.
class SoundBatchEdit:public QUndoCommand {
    QVector<Clip> clips;
    Session::Lane lane;
    int first;
    bool create;
public:
    SoundBatchEdit(QVector<Clip> batch,Session::Lane target,bool make)
        :QUndoCommand(QObject::tr("Add Sound Clip(s)")),clips(std::move(batch)),lane(target),first(int(s.clips.size())),create(make){}
    void redo()override{
        if(create && !attachTrack(lane)){setObsolete(true);return;}
        for(auto c:clips)if(!addSound(c,int(s.clips.size()))){
            undo();setObsolete(true);return;
        }
    }
    void undo()override{
        while(s.clips.size()>first){
            int i=int(s.clips.size())-1;
            if(i-first>=clips.size() || s.clips[i].id!=clips[i-first].id)return;
            detachSound(i);
        }
        if(create)detachTrack();
    }
};
class MixEdit:public QUndoCommand{
    int index;
    SoundSettings before,after;
public:
    MixEdit(int i,SoundSettings mix):index(i),before(s.clips[i].mix),after(mix){setText(QObject::tr("Sound properties"));}
    void undo(){mixSound(s.clips[index],before);}
    void redo(){mixSound(s.clips[index],after);}
};
static void setWaveVisible(Clip &c,bool visible){
    if(c.showWave==visible)return;
    c.showWave=visible;
    if(c.ref.setWaveVisible)c.ref.setWaveVisible(c.ref.clip,visible);
    ++s.clipRevision;++s.revision;
}
class WaveVisibilityEdit:public QUndoCommand{
    QVector<int> indices;
    bool visible;
    void apply(bool on){for(int i:indices)setWaveVisible(s.clips[i],on);}
public:
    WaveVisibilityEdit(QVector<int> changed,bool on):indices(std::move(changed)),visible(on){
        setText(on?QObject::tr("Show Waveform"):QObject::tr("Hide Waveform"));
    }
    void undo()override{apply(!visible);}
    void redo()override{apply(visible);}
};
static bool soundsChanged(){
    if(s.lanes && s.tracks[s.lanes].added)return true;
    for(const auto &t:s.tracks)if(!t.added && (t.synched!=t.synchedOrig || t.collapsed!=t.collapsedOrig || t.binding.trackGain!=t.originalGain || t.binding.muted!=t.originalMute))return true;
    for(auto &c:s.clips)if(c.added || !(c.mix==c.baseMix) || c.showWave!=c.ref.showWave)return true;
    return false;
}
static void storeSounds(QSettings &out){
    // Older adjustment files contain only SoundTracks id/name pairs.
    QStringList added,narration;
    for(const auto &t:s.tracks)if(t.added){
        added<<t.id<<t.name;
        if(t.group=="Narration")narration<<t.id;
    }
    QVariantMap levels,mutes,viewFlags;
    for(const auto &t:s.tracks){
        if(t.synched!=t.synchedOrig || t.collapsed!=t.collapsedOrig)
            viewFlags[t.id]=int(t.synched)+2*int(t.collapsed);
        if(t.binding.trackGain!=t.originalGain)levels[t.id]=t.binding.trackGain;
        if(t.binding.muted!=t.originalMute)mutes[t.id]=t.binding.muted;
    }
    QVariantMap waveforms;
    for(const auto &c:s.clips)if(c.lane && c.showWave!=c.ref.showWave)waveforms[c.id]=c.showWave;
    out.setValue("SoundWaveforms",waveforms);
    out.setValue("AudioTrackFlags",viewFlags);
    out.setValue("TrackVolumes",levels);out.setValue("TrackMutes",mutes);
    out.setValue("SoundTracks",added);
    if(narration.isEmpty())out.remove("NarrationTracks");
    else out.setValue("NarrationTracks",narration);
    out.beginGroup("Sounds");
    int i=0;
    for(auto &c:s.clips)if(c.added || !(c.mix==c.baseMix)){
        QByteArray raw;QDataStream stream(&raw,QIODevice::WriteOnly);
        stream<<c.added<<c.id<<c.trackId<<c.mix.gain<<c.mix.fadeIn<<c.mix.fadeOut;
        if(c.added)stream<<c.wave<<c.state.start<<c.state.duration<<c.state.offset<<c.state.muted<<c.state.trackMuted;
        if(c.added && !c.gameAlias.isEmpty())stream<<c.gameAlias<<c.gamePitch<<c.gameLevel;
        out.setValue(QString("%1").arg(i++,8,10,QChar('0')),raw);
    }
    out.endGroup();
}
struct SoundChanges {
    QVector<Clip> extra;
    QMap<int,Session::Lane> created;
    QMap<int,SoundSettings> mix;
    QMap<int,float> levels;
    QMap<int,int> viewFlags;
    QMap<int,bool> explicitMutes;
    QVariantMap waveforms;
    bool read(QSettings &in,const ClipChanges &pending){
        QMap<QString,int> tracks,clips;
        QMap<int,bool> muted;
        int count=0;
        for(int lane:s.tracks.keys())if(!s.tracks[lane].added){tracks[s.tracks[lane].id]=lane;count=lane;}
        QStringList list=in.value("SoundTracks").toStringList();
        QStringList narration=in.value("NarrationTracks").toStringList();
        if(list.size()%2 || list.size()>512 || narration.size()>list.size()/2)return false;
        for(int i=0;i<list.size();i+=2){
            auto id=list[i],name=list[i+1];
            if(!QRegExp("[a-f0-9]{32}").exactMatch(id) || tracks.contains(id) || name.isEmpty() || name.size()>128 || name.contains(QChar(0)))return false;
            tracks[id]=++count;
            QString group=narration.removeOne(id)?"Narration":"Sound";
            created.insert(count,Session::Lane{name,id,s.trackHost.prototype,true,group});
            created[count].synched=created[count].synchedOrig=true;
        }
        if(!narration.isEmpty())return false;
        const auto savedFlags=in.value("AudioTrackFlags").toMap();
        for(auto i=savedFlags.cbegin();i!=savedFlags.cend();++i){
            bool ok=false;int v=i.value().toInt(&ok);
            if(!ok || v<0 || v>3 || !tracks.contains(i.key()))return false;
            viewFlags[tracks[i.key()]]=v;
        }
        const auto gains=in.value("TrackVolumes").toMap(),flags=in.value("TrackMutes").toMap();
        for(auto i=gains.cbegin();i!=gains.cend();++i){
            bool ok=false;float v=i.value().toFloat(&ok);
            if(!ok || !qIsFinite(v) || v<0 || v>1 || !tracks.contains(i.key()))return false;
            if(!created.contains(tracks[i.key()]) && s.tracks[tracks[i.key()]].kind!=1)return false;
            levels[tracks[i.key()]]=v;
        }
        for(auto i=flags.cbegin();i!=flags.cend();++i){
            if(!tracks.contains(i.key()) || i.value().typeId()!=QMetaType::Bool)return false;
            explicitMutes[tracks[i.key()]]=i.value().toBool();
        }
        for(int i=0;i<s.clips.size();++i){
            auto &c=s.clips[i];if(c.added)continue;
            clips[c.id]=i;
            if(c.lane)muted[c.lane]=pending.value(i,c.state).trackMuted;
        }
        in.beginGroup("Sounds");
        for(auto key:in.childKeys()){
            QByteArray raw=in.value(key).toByteArray();QDataStream stream(raw);
            bool added=false;QString id,track;SoundSettings level;
            stream>>added>>id>>track>>level.gain>>level.fadeIn>>level.fadeOut;
            int lane=tracks.value(track,-1);
            if(lane<0 || (!created.contains(lane) && s.tracks[lane].kind!=1) || !qIsFinite(level.gain) || level.gain<0 || level.gain>16 || level.fadeIn<0 || level.fadeOut<0)return false;
            if(added){
                QString path;ClipState a={};stream>>path>>a.start>>a.duration>>a.offset>>a.muted>>a.trackMuted;
                if(!QRegExp("[a-f0-9]{32}").exactMatch(id) || clips.contains(id) || !loadWave(lane,path))return false;
                Clip c=soundClip(lane,path,0,level,created.contains(lane)?&created[lane]:nullptr);
                if(a.duration<=0 || a.start<c.filmTime(0) || qint64(a.start)+a.duration>c.filmTime(s.count) ||
                   qint64(a.offset)+a.duration>INT_MAX || muted.value(lane,a.trackMuted)!=a.trackMuted)return false;
                if(!stream.atEnd()){
                    stream>>c.gameAlias>>c.gamePitch>>c.gameLevel;
                    if(c.gameAlias.isEmpty() || c.gameAlias.size()>512 || c.gameAlias.contains(QChar(0)) ||
                       c.gamePitch<1 || c.gamePitch>255 || c.gameLevel<0 || c.gameLevel>255)return false;
                    c.name=c.gameAlias;
                }
                c.id=id;c.state=a;c.sync();extra<<c;muted[lane]=a.trackMuted;clips[id]=-1;
            }else{
                int i=clips.value(id,-1);if(i<0 || s.clips[i].lane!=lane || mix.contains(i))return false;
                mix.insert(i,level);
            }
            if(!stream.atEnd() || stream.status()!=QDataStream::Ok)return false;
        }
        in.endGroup();
        waveforms=in.value("SoundWaveforms").toMap();
        for(auto it=waveforms.cbegin();it!=waveforms.cend();++it){
            if(it.value().typeId()!=QMetaType::Bool || !clips.contains(it.key()))return false;
            int i=clips.value(it.key());if(i>=0 && !s.clips[i].lane)return false;
        }
        for(int lane:explicitMutes.keys())if(muted.contains(lane) && muted[lane]!=explicitMutes[lane])return false;
        for(int lane:muted.keys())explicitMutes[lane]=muted[lane];
        return true;
    }
    void apply(){
        for(int i=s.clips.size()-1;i>=0;--i){
            auto &c=s.clips[i];
            if(c.added){detachSound(i);continue;}
            auto m=mix.value(i,c.baseMix);if(!(m==c.mix))mixSound(c,m);
        }
        while(s.lanes && s.tracks[s.lanes].added)detachTrack();
        for(const auto &lane:created)if(!attachTrack(lane))return;
        for(int lane:s.tracks.keys()){
            auto &t=s.tracks[lane];
            const int flags=viewFlags.value(lane,int(t.synchedOrig)+2*int(t.collapsedOrig));
            t.synched=flags&1;t.collapsed=flags&2;
            applyTrackMix(lane,{levels.value(lane,t.originalGain),explicitMutes.value(lane,t.originalMute)});
        }
        for(auto &c:extra)addSound(c,s.clips.size());
        for(auto &c:s.clips)if(c.lane)setWaveVisible(c,waveforms.value(c.id,c.ref.showWave).toBool());
    }
};
static void writeSounds(SessionFile::DmxWriter &doc,const dmx::Document &src){
    using namespace SessionFile;
    QMap<QString,int> tracks,clips;
    for(int i=0;i<int(src.nodes.size());++i){
        auto &node=src[i];
        if(node.type=="DmeTrack")tracks[clipGuid(node.guid.data())]=i;
        if(node.type=="DmeSoundClip")clips[clipGuid(node.guid.data())]=i;
    }
    auto soundRefs=[](const QVector<int> &indices){QByteArray bytes=word(indices.size());for(int id:indices)bytes+=word(id);return bytes;};
    QVector<int> addedTracks;
    QStringList groupOrder;
    QMap<QString,QVector<int> > byGroup;
    QMap<QString,QString> newGroupIds;
    for(const auto &t:s.tracks)if(!t.added){
        if(t.binding.trackGain==t.originalGain && t.binding.muted==t.originalMute &&
           t.synched==t.synchedOrig && t.collapsed==t.collapsedOrig)continue;
        const int track=tracks.value(t.id,-1);
        if(track<0)throw std::runtime_error("Missing edited timeline track.");
        // Older files omit default flags. Write them before structural commands
        // inspect the movie so an unsynced track cannot be cut accidentally.
        if(t.synched!=t.synchedOrig)doc.replaceField(src,track,"synched",4,flag(t.synched));
        if(t.collapsed!=t.collapsedOrig)doc.replaceField(src,track,"collapsed",4,flag(t.collapsed));
        if(t.binding.trackGain!=t.originalGain)doc.replaceField(src,track,"volume",3,real(t.binding.trackGain));
        if(t.binding.muted!=t.originalMute)doc.replaceField(src,track,"mute",4,flag(t.binding.muted));
    }
    for(const auto &t:s.tracks)if(t.added){
        int track=doc.add("DmeTrack",t.name.toUtf8(),QByteArray::fromHex(t.id.toLatin1()));
        tracks[t.id]=track;addedTracks<<track;
        if(!byGroup.contains(t.group))groupOrder<<t.group;
        byGroup[t.group]<<track;newGroupIds[t.group]=t.groupKey;
        doc.set(track,"clipType",2,word(1));doc.set(track,"collapsed",4,flag(t.collapsed));doc.set(track,"synched",4,flag(t.synched));
        doc.set(track,"mute",4,flag(t.binding.muted));doc.set(track,"volume",3,real(t.binding.trackGain));doc.set(track,"displayScale",3,real(1));
    }
    if(!addedTracks.isEmpty()){
        int film=-1;
        QMap<QString,int> groups;
        for(int i=0;i<int(src.nodes.size());++i){
            auto &node=src[i];
            if(node.type=="DmeFilmClip" && clipGuid(node.guid.data())==clipGuid(s.trackHost.filmId))film=i;
            if(node.type=="DmeTrackGroup")groups[clipGuid(node.guid.data())]=i;
        }
        if(film<0)throw std::runtime_error("Missing sound parent.");
        QVector<int> newGroups;
        for(const auto &name:groupOrder){
            auto id=originalSoundGroup(name);
            if(id){
                int group=groups.value(clipGuid(id),-1);
                if(group<0)throw std::runtime_error("Missing sound track group.");
                doc.appendRefs(src,group,"tracks",byGroup[name]);
                continue;
            }
            int group=doc.add("DmeTrackGroup",name.toUtf8(),QByteArray::fromHex(newGroupIds[name].toLatin1()));
            doc.set(group,"mute",4,flag(false));doc.set(group,"visible",4,flag(true));doc.set(group,"volume",3,real(1));
            doc.set(group,"displayScale",3,real(1));doc.set(group,"tracks",15,soundRefs(byGroup[name]));
            newGroups<<group;
        }
        // DmxWriter appends against the original count. Extend the film once.
        if(!newGroups.isEmpty())doc.appendRefs(src,film,"trackGroups",newGroups);
    }
    QMap<int,QVector<int> > extra;
    QMap<int,float> gains;
    for(const auto &c:s.clips)if(!c.added && c.lane && c.mix.gain!=c.baseMix.gain){
        int i=clips.value(c.id,-1);
        if(i<0)throw std::runtime_error("Sound clip missing.");
        int snd=src[i].ref("sound");
        if(snd<0 || gains.value(snd,c.mix.gain)!=c.mix.gain)
            throw std::runtime_error("Missing sound or conflicting volumes on one shared sound.");
        gains[snd]=c.mix.gain;
    }
    for(auto i=gains.cbegin();i!=gains.cend();++i)
        doc.replaceField(src,i.key(),"volume",3,real(i.value()));
    for(auto &c:s.clips){
        if(!c.lane)continue;
        int track=tracks.value(c.trackId,-1);
        if(!c.added){
            if(c.mix==c.baseMix && c.showWave==c.ref.showWave)continue;
            int i=clips.value(c.id,-1);if(i<0)throw std::runtime_error("Sound clip missing.");
            if(c.showWave!=c.ref.showWave)doc.replaceField(src,i,"showwave",4,flag(c.showWave));
            if(c.mix==c.baseMix)continue;
            int snd=src[i].ref("sound");
            if(snd<0)throw std::runtime_error("Sound element missing.");
            if(c.mix.fadeIn!=c.baseMix.fadeIn)doc.replaceField(src,i,"fadeIn",7,word(c.mix.fadeIn));
            if(c.mix.fadeOut!=c.baseMix.fadeOut)doc.replaceField(src,i,"fadeOut",7,word(c.mix.fadeOut));
            continue;
        }
        if(track<0)throw std::runtime_error("Sound track missing.");
        auto name=(c.gameAlias.isEmpty()?c.wave:c.gameAlias).toUtf8();auto a=c.state;
        int clip=doc.add("DmeSoundClip",name,QByteArray::fromHex(c.id.toLatin1()));
        int tf=doc.add("DmeTimeFrame","unnamed"),snd=doc.add("DmeGameSound",name);
        doc.set(tf,"start",7,word(a.start));doc.set(tf,"duration",7,word(a.duration));doc.set(tf,"offset",7,word(a.offset));
        doc.set(tf,"scale",3,real(1));doc.set(clip,"timeFrame",1,word(tf));doc.set(clip,"sound",1,word(snd));
        doc.set(clip,"mute",4,flag(a.muted));doc.set(clip,"trackGroups",15,refs({}));doc.set(clip,"showwave",4,flag(c.showWave));
        doc.set(clip,"fadeIn",7,word(c.mix.fadeIn));doc.set(clip,"fadeOut",7,word(c.mix.fadeOut));
        doc.set(clip,"displayScale",3,real(1));doc.set(clip,"color",8,word(0));doc.set(clip,"text",5,doc.text(""));
        doc.set(snd,"soundname",5,doc.text(c.wave.toUtf8()));doc.set(snd,"gameSoundName",5,doc.text(c.gameAlias.toUtf8()));
        doc.set(snd,"volume",3,real(c.mix.gain));doc.set(snd,"pitch",2,word(c.gamePitch));
        doc.set(snd,"static",4,flag(true));doc.set(snd,"channel",2,word(6));doc.set(snd,"flags",2,word(0));doc.set(snd,"level",2,word(c.gameLevel));
        extra[track].append(clip);
    }
    for(int track:addedTracks){
        doc.set(track,"children",15,soundRefs(extra.take(track)));
    }
    for(int track:extra.keys())doc.appendRefs(src,track,"children",extra[track]);
}
