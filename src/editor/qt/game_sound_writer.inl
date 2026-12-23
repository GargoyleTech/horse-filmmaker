// Recorded game audio is timed in shot media ticks, in the same take as
// the camera and entities. Keep each wave editable, including overlaps.
static int writeSoundsForTake(DmxWriter &doc,const QVector<GameSoundEvent> &sounds,const QVector<int> &ticks,
                              double scale,QVector<int> &tracks){
    if(sounds.isEmpty())return 0;
    if(!qIsFinite(scale) || scale<=0)throw std::runtime_error("Invalid shot time scale for game sounds.");
    auto local=[&](double seconds)->qint64{
        double delta=seconds*scale*10000.;
        if(!qIsFinite(delta) || qAbs(delta)>double(INT_MAX))
            throw std::runtime_error("Recorded sound outside the supported time range.");
        return qint64(ticks.first())+qRound64(delta);
    };
    qint64 limit=qMax(qint64(ticks.last())+1,local(ticks.size()/s.fps));
    if(limit>INT_MAX)throw std::runtime_error("Sound recording exceeds the session time limit.");
    QMap<QByteArray,QVector<int>> lanes;
    int count=0;
    for(const auto &e:sounds){
        if(e.name.empty() || e.pitch<=0 || qAbs(e.delay)>INT_MAX/10000.)continue;
        // StartSound supplies the pitch-adjusted duration. StopSound is
        // authoritative for interrupted channels and repeating waves.
        auto delay=qRound64(e.delay*10000.);
        qint64 start=local(e.time)+qMax<qint64>(delay,0);
        if(start>=limit)continue;
        qint64 end=limit;
        if(e.stopped)end=qMin(end,local(e.stop));
        else if(!e.looping && e.duration>0 && e.duration<INT_MAX/10000.)
            end=qMin(end,start+qRound64(e.duration*10000.)+delay);
        if(end<=start || end<=ticks.first())continue;
        if(start<INT_MIN || end-start>INT_MAX)
            throw std::runtime_error("Game sound exceeds the session time limit.");
        auto name=QByteArray(e.name.c_str());
        int clip=doc.add("DmeSoundClip",name),tf=doc.add("DmeTimeFrame","unnamed"),snd=doc.add("DmeGameSound",name);
        doc.set(tf,"start",7,word(int(start)));doc.set(tf,"duration",7,word(int(end-start)));
        doc.set(tf,"offset",7,word(int(qMin<qint64>(delay,0))));doc.set(tf,"scale",3,real(1));
        doc.set(clip,"timeFrame",1,word(tf));doc.set(clip,"sound",1,word(snd));
        doc.set(clip,"mute",4,flag(false));doc.set(clip,"trackGroups",15,refs({}));doc.set(clip,"showwave",4,flag(true));
        doc.set(clip,"fadeIn",7,word(0));doc.set(clip,"fadeOut",7,word(0));
        doc.set(clip,"displayScale",3,real(1));doc.set(clip,"color",8,word(0));doc.set(clip,"text",5,doc.text(""));
        doc.set(snd,"soundname",5,doc.text(name));doc.set(snd,"gameSoundName",5,doc.text(""));
        doc.set(snd,"volume",3,real(e.volume));doc.set(snd,"level",2,word(e.level));
        doc.set(snd,"pitch",2,word(e.pitch));doc.set(snd,"static",4,flag(e.isStatic));
        doc.set(snd,"channel",2,word(e.channel));doc.set(snd,"flags",2,word(e.flags));
        auto vector=[](const float *v){return real(v[0])+real(v[1])+real(v[2]);};
        doc.set(snd,"origin",10,vector(e.origin));doc.set(snd,"direction",10,vector(e.direction));
        if(e.looping)doc.set(snd,"looping",4,flag(true));
        lanes[e.narration?"Narration":e.channel==2?"Game Voices":"Game Sounds"]<<clip;
        ++count;
    }
    for(const auto &label:lanes.keys()){
        int track=doc.add("DmeTrack",label);
        doc.set(track,"children",15,indexList(lanes[label]));
        doc.set(track,"clipType",2,word(1));doc.set(track,"collapsed",4,flag(true));
        doc.set(track,"synched",4,flag(true));doc.set(track,"mute",4,flag(false));
        doc.set(track,"volume",3,real(1));doc.set(track,"displayScale",3,real(1));
        tracks<<track;
    }
    return count;
}
