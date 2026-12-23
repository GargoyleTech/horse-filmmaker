// Append an independent, editable camera take to the picture track. Existing
// cuts, including sub-frame trims, and all other tracks stay where they are.
static QString appendGameTake(QByteArray &data,const QString &name,const QVector<CameraPose> &frames,
                              QString &shotId,QString &cameraId,int &firstFrame,QVector<int> &ticks){
    using namespace SessionFile;
    try{
        if(name.trimmed().isEmpty() || name.contains(QChar(0)))
            return QObject::tr("Choose a name for the recorded shot.");
        if(frames.isEmpty() || !qIsFinite(s.fps) || s.fps<=0 || s.fps>10000)
            return QObject::tr("The recording has no frames or an invalid frame rate.");
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int film=src[0].ref("activeClip"),group=src[film].ref("subClipTrackGroup");
        int movieTime=src[film].ref("timeFrame"),track=-1;
        for(int id:src[group].refs("tracks"))if(id>=0 && src.num(id,"clipType")==3){
            if(track>=0)return QObject::tr("The movie has multiple picture tracks.");
            track=id;
        }
        if(track<0 || src[track].type!="DmeTrack" || src.num(track,"mute"))
            return QObject::tr("Recording requires an unmuted picture track.");
        if(src.num(movieTime,"scale",1)!=1)
            return QObject::tr("Recording requires a movie time scale of 1.");
        auto tick=[&](int tf,const char *field){
            auto a=src[tf].find(field);
            if(src[tf].type!="DmeTimeFrame" || !a || a->kind!=7)
                throw std::runtime_error("Unsupported time frame in the movie.");
            return qint64(src.number(*a));
        };
        qint64 length=tick(movieTime,"duration"),start=tick(movieTime,"start");
        qint64 offset=src[movieTime].find("offset")?tick(movieTime,"offset"):0;
        qint64 lastEnd=INT_MIN;
        for(int id:src[track].refs("children")){
            if(id<0 || src[id].type!="DmeFilmClip")
                return QObject::tr("Unsupported item on the film track.");
            if(QString::fromUtf8(src[id].name.data(),int(src[id].name.size())).compare(name,Qt::CaseInsensitive)==0)
                return QObject::tr("A shot with this name already exists.");
            int tf=src[id].ref("timeFrame");
            qint64 from=tick(tf,"start"),duration=tick(tf,"duration");
            if(from<lastEnd || duration<=0)return QObject::tr("The film track has overlapping or invalid shots.");
            lastEnd=from+duration;
        }

        // The host samples movie-start-relative frames, then applies the film
        // offset. Subtract the cut only after rounding each absolute sample.
        qint64 at=qMax(offset,lastEnd),first=qRound64((at-offset)*s.fps/10000.);
        auto sample=[](qint64 frame){return qRound64(frame*10000./s.fps);};
        if(sample(first)<at-offset)++first;
        else if(first>0 && sample(first-1)>=at-offset)--first;
        qint64 next=first+frames.size();
        if(next*10000./s.fps>=INT_MAX)
            return QObject::tr("The take would exceed the session time limit.");
        // Frame count is ceil(duration * fps / 10000). Keep the final
        // sample inside the cut without rounding up into an extra frame.
        qint64 end=qMax(sample(next-1)+1,qint64(std::floor(next*10000./s.fps)));
        qint64 total=qMax(length,end),span=offset+end-at;
        if(length<=0 || total>=INT_MAX || start+total>=INT_MAX || offset+total>=INT_MAX || span<=0)
            return QObject::tr("Unsupported movie duration or recording length.");
        if(total>length)for(const auto &node:src.nodes)
            if(&node!=&src[film] && node.ref("timeFrame")==movieTime)
                return QObject::tr("Another clip shares the movie's time frame.");

        DmxWriter doc;
        doc.import(src,data);
        QByteArray shotGuid=QUuid::createUuid().toRfc4122(),cameraGuid=QUuid::createUuid().toRfc4122();
        int shot=doc.add("DmeFilmClip",name.toUtf8(),shotGuid);
        int marks=doc.add("DmeBookmarkSet","Default Set"),time=doc.add("DmeTimeFrame","unnamed");
        int scene=doc.add("DmeDag","scene"),origin=doc.add("DmeTransform","unnamed");
        int camera=doc.add("DmeCamera","camera1",cameraGuid),transform=doc.add("DmeTransform","unnamed");
        int set=doc.add("DmeAnimationSet","camera1");
        ChannelWriter writer(doc,"camera1");
        QByteArray times=word(frames.size()),positions=times,rotations=times,fovs=times;
        float previous[4]={};
        for(int i=0;i<frames.size();++i){
            const auto &p=frames[i];
            if(!validCamera(p))return QObject::tr("Invalid camera at recording frame %1.").arg(i);
            ticks.append(int(offset+sample(first+i)-at));times+=word(ticks.last());
            positions+=real(p.x)+real(p.y)+real(p.z);
            fovs+=real(p.fov);
            // Keep equivalent quaternion signs continuous through angle wraps.
            float q[4],dot=0;
            memcpy(q,orientation(p).constData(),sizeof(q));
            for(int j=0;j<4;++j)dot+=previous[j]*q[j];
            if(dot<0)for(float &v:q)v=-v;
            rotations.append(reinterpret_cast<const char*>(q),sizeof(q));
            memcpy(previous,q,sizeof(q));
        }
        auto samples=[&](const char *key,const QByteArray &values){
            auto &layer=writer.samples[key];
            layer.times=times;layer.values=values;
        };
        samples("transform/position",positions);
        samples("transform/orientation",rotations);
        samples("fieldOfView",fovs);
        const auto &cam=frames.first();
        doc.set(scene,"children",15,refs({camera}));doc.set(scene,"visible",4,flag(true));
        doc.set(scene,"transform",1,word(origin));doc.set(scene,"shape",1,word(-1));
        doc.set(origin,"position",10,real(0)+real(0)+real(0));
        doc.set(origin,"orientation",13,real(0)+real(0)+real(0)+real(1));
        cameraFields(doc,camera,transform,cam);
        doc.set(set,"camera",1,word(camera));
        writer.transform(transform,"transform",positions.mid(4,12),rotations.mid(4,16));
        writer.lens(camera,cam);
        int clip=writer.finish(set,0,int(span));
        int channels=channelTrack(doc,QVector<int>()<<clip);

        doc.set(time,"start",7,word(int(at)));doc.set(time,"duration",7,word(int(span)));
        doc.set(time,"offset",7,word(0));doc.set(time,"scale",3,real(1));
        doc.set(shot,"timeFrame",1,word(time));doc.set(shot,"color",8,word(0));
        doc.set(shot,"camera",1,word(camera));doc.set(shot,"scene",1,word(scene));
        doc.set(shot,"trackGroups",15,refs({channels}));doc.set(shot,"animationSets",15,refs({set}));
        doc.set(shot,"displayScale",3,real(1));doc.set(shot,"volume",3,real(1));
        doc.set(shot,"mute",4,flag(false));doc.set(shot,"useAviFile",4,flag(false));
        doc.set(shot,"materialOverlay",1,word(-1));doc.set(shot,"subClipTrackGroup",1,word(-1));
        doc.set(shot,"activeMonitor",2,word(-1));
        doc.set(shot,"fadeIn",7,word(0));doc.set(shot,"fadeOut",7,word(0));
        doc.set(marks,"bookmarks",15,refs({}));doc.set(shot,"bookmarkSets",15,refs({marks}));
        doc.set(shot,"activeBookmarkSet",2,word(0));
        for(auto field:{"text","mapname","aviFile"})doc.set(shot,field,5,doc.text(""));
        for(auto field:{"monitorCameras","inputs","operators"})doc.set(shot,field,15,refs({}));
        for(auto field:{"concommands","convars"})doc.set(shot,field,19,word(0));
        doc.appendRefs(src,track,"children",QVector<int>()<<shot);
        if(total>length)doc.setTick(src,movieTime,movieTime,"duration",int(total));
        auto result=doc.encode();
        data.swap(result);
        shotId=clipGuid(shotGuid.constData());cameraId=clipGuid(cameraGuid.constData());
        firstFrame=int(first);
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
