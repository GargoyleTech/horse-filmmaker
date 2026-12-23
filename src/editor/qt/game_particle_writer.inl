// Included in GameEntityFile. The first CP0 pose is the editing pivot.
// Its inverse on the system leaves all recorded points in their original
// space, including numeric control points which bypass world transforms.
static void setParticleTransform(DmxWriter &doc,int node,const QVector3D &p,const QQuaternion &q){
    int t=doc.add("DmeTransform","unnamed");
    doc.set(node,"transform",1,word(t));doc.set(node,"shape",1,word(-1));
    doc.set(t,"position",10,real(p.x())+real(p.y())+real(p.z()));
    doc.set(t,"orientation",13,real(q.x())+real(q.y())+real(q.z())+real(q.scalar()));
}

static int writeParticlesForTake(DmxWriter &doc,const QVector<GameParticleTrack> &particles,
                                 const QVector<int> &ticks,int firstFrame,double scale,QMap<QByteArray,QVector<int>> &models,
                                 QMap<QByteArray,QVector<int>> &clips,const QMap<int,int> &modelNodes){
    const QByteArray category="Particle Systems";
    // Extrapolate before the first shot sample. The regular film evaluator
    // clamps at the shot boundary, so it cannot supply the pre-roll times.
    auto timeAt=[&](int frame)->int{
        if(frame>=0)return ticks[frame];
        auto delta=qRound64((firstFrame+double(frame))*10000./s.fps)-qRound64(firstFrame*10000./s.fps);
        double tick=ticks.first()+delta*scale;
        if(!(tick>INT_MIN+1 && tick<INT_MAX))
            throw std::runtime_error("Recorded particle pre-roll exceeds the DMX time range.");
        return qRound(tick);
    };
    int count=0;
    for(const auto &track:particles){
        if(track.keys.isEmpty())continue;
        if(track.name.trimmed().isEmpty() || track.name.contains(QChar(0)))
            throw std::runtime_error("Invalid recorded particle name.");
        auto name=track.name.toUtf8();
        int previous=INT_MIN;
        for(const auto &key:track.keys){
            if(key.frame<=previous || key.frame>=ticks.size())
                throw std::runtime_error("Invalid recorded particle frame.");
            if(key.points.size()>64 || key.objects.size()>64)
                throw std::runtime_error("Too many recorded particle control points.");
            previous=key.frame;
        }
        // An absent interval has no active collection. Split at gaps so a
        // seek into the next lifetime cannot replay a previous burst.
        for(int begin=0;begin<track.keys.size();){
            int end=begin+1;
            while(end<track.keys.size() && track.keys[end].frame==track.keys[end-1].frame+1)++end;
            int last=track.keys[end-1].frame;
            if(last<0){begin=end;continue;}
            int birth=timeAt(track.keys[begin].frame);
            qint64 death=last+1<ticks.size()?qint64(ticks[last+1]):qint64(ticks[last])+1;
            qint64 span=death-birth+2;
            if(birth<=INT_MIN+1 || death>=INT_MAX || span<=0 || span>INT_MAX)
                throw std::runtime_error("Recorded particle lifetime exceeds the DMX time range.");
            int start=birth-1;
            Series active,visible,emitting;
            // Simulate from birth, but do not draw in the preceding footage.
            visible.visibility(start,false);visible.visibility(qMax(birth,ticks.first()),true);
            visible.visibility(int(death),false);
            active.visibility(start,false);active.visibility(birth,true);active.visibility(int(death),false);
            emitting.visibility(start,false);
            QVector<Transform> points;
            QVector<int> owners;
            QVector3D origin;
            QQuaternion rotation;
            for(int k=begin;k<end;++k){
                auto &key=track.keys[k];
                int tick=timeAt(key.frame);
                if(k>begin && tick<=timeAt(key.frame-1))
                    throw std::runtime_error("Cannot represent particle pre-roll at this shot time scale.");
                emitting.visibility(tick,key.emitting);
                if(points.isEmpty() && !key.points.isEmpty()){
                    auto &cp=key.points.first();
                    origin=QVector3D(cp.p[0],cp.p[1],cp.p[2]);
                    rotation=QQuaternion(cp.q[3],cp.q[0],cp.q[1],cp.q[2]).normalized();
                }
                if(points.size()<key.points.size())points.resize(key.points.size());
                for(int i=0;i<key.points.size();++i)points[i].sample(tick,key.points[i]);
                // controlModels is an array of references, not a log. Retain
                // the final owner as at retail's PrepareToPlayChannels.
                owners=key.objects;
            }
            emitting.visibility(int(death),false);
            int pivot=doc.add("DmeDag",name),system=doc.add("DmeGameParticleSystem",name);
            setParticleTransform(doc,pivot,origin,rotation);
            auto inverse=rotation.conjugated();
            setParticleTransform(doc,system,inverse.rotatedVector(-origin),inverse);
            doc.set(pivot,"visible",4,flag(true));doc.set(pivot,"children",15,refs({system}));
            doc.set(system,"particleSystemType",5,doc.text(name));
            doc.set(system,"particleSystemDefinition",1,word(-1));
            doc.set(system,"randomSeed",2,word(track.seed));
            doc.set(system,"simulationTimeScale",3,real(1.f));
            ChannelWriter writer(doc,name+"_ChannelsClip");
            visible.write(writer,system,"visible",4,"visible channel",true);
            active.write(writer,system,"simulating",4,"simulating channel",true);
            emitting.write(writer,system,"emitting",4,"emitting channel",true);
            QVector<int> children,transforms,objects;
            for(int i=0;i<points.size();++i){
                auto label=pointName(i);
                int dag=doc.add("DmeDag",label),t=doc.add("DmeTransform",label);
                doc.set(dag,"visible",4,flag(true));doc.set(dag,"children",15,word(0));
                doc.set(dag,"shape",1,word(-1));doc.set(dag,"transform",1,word(t));
                points[i].pos.write(writer,t,"position",10,label+" pos");
                points[i].rot.write(writer,t,"orientation",13,label+" rot");
                children<<dag;transforms<<t;
            }
            for(int owner:owners)objects<<(owner<0?-1:modelNodes.value(owner,-1));
            while(transforms.size()<objects.size())transforms<<-1;
            doc.set(system,"children",15,indexList(children));
            doc.set(system,"controlPoints",15,indexList(transforms));
            doc.set(system,"controlModels",15,indexList(objects));
            models[category]<<pivot;
            clips[category]<<writer.channelClip(start,int(span),start);
            ++count;begin=end;
        }
    }
    return count;
}
