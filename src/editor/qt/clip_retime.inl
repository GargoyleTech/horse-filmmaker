namespace SessionFile {
// CDmeTimeFrame::SetTimeScale and the two timeline dialogs operate in each
// clip's immediate parent clock. No neighbouring cut or sync flag is edited.
static QByteArray retimeClips(const QByteArray &before,const QVector<Clip> &selected,
                             float scale,int anchor,bool duration,int offsetTicks,int frame){
    if(selected.isEmpty() || !qIsFinite(scale) || scale<0 || anchor<0 || anchor>2 ||
       (duration && (!scale || anchor)))throw std::runtime_error("Invalid time scale settings.");
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    TrackOwners owners(src);
    DmxWriter out;out.import(src,before);
    QHash<QString,int> ids;
    for(const auto &c:selected){
        ids.insert(c.id,-1);ids.insert(c.trackId,-1);
    }
    for(int i=0;i<int(src.nodes.size());++i){
        const auto &node=src[i];
        auto it=ids.find(clipGuid(node.guid.data()));
        if(it==ids.end())continue;
        if(it.value()!=-1)throw std::runtime_error("Duplicate timeline identifier.");
        it.value()=i;
    }
    auto tick=[](double n){
        if(!(n>-INT_MAX && n<INT_MAX))throw std::runtime_error("The edit exceeds the session time limit.");
        return qint64(n);
    };
    auto rounded=[&](float n){return tick(std::floor(n+.5f));};
    QSet<int> visited;
    bool changed=false;
    for(const auto &c:selected){
        int id=ids.value(c.id,-1),track=ids.value(c.trackId,-1);
        if(id<0 || track<0 || src[track].type!="DmeTrack" || owners.placements[id]!=1 ||
           owners.placements[track]!=1 || visited.contains(id))
            throw std::runtime_error("Missing or shared clip placement.");
        visited.insert(id);
        const auto &children=src[track].refs("children");
        if(std::count(children.begin(),children.end(),id)!=1)
            throw std::runtime_error("The selected clip changed tracks.");
        int tf=src[id].ref("timeFrame");
        if(tf<0 || src[tf].type!="DmeTimeFrame" || owners.timing[tf]!=1 ||
           clipGuid(src[tf].guid.data())!=c.timeId)
            throw std::runtime_error("A selected time frame is missing, shared or changed.");
        auto number=[&](const char *key,int kind,double fallback){
            auto a=src[tf].find(key);
            if(!a)return fallback;
            if(a->kind!=kind)throw std::runtime_error("Unsupported time frame field.");
            return src.number(*a);
        };
        const auto &old=c.state;
        const float prior=float(number("scale",3,1));
        if(prior!=c.ref.scale || !qIsFinite(prior) || prior<=0 || old.duration<=0 ||
           number("start",7,0)!=old.start || number("offset",7,0)!=old.offset ||
           number("duration",7,0)!=old.duration)
            throw std::runtime_error("A selected clip has invalid or stale timing.");
        qint64 length=old.duration,offset=old.offset;
        if(scale){
            if(scale==prior)continue;
            qint64 t=anchor==0?0:anchor==1?length:qint64(c.filmTime(frame))-old.start;
            const float ratio=prior/scale;
            offset=rounded(float(t+offset)*ratio)-t;
            if(duration)length=rounded(float(length)*ratio);
        }else offset=rounded(float(offsetTicks)/prior);
        if(length<1)throw std::runtime_error("The new clip would be shorter than one tick.");
        tick(length);tick(qint64(old.start)+length);tick(offset);tick(offset+length);
        rounded(float(offset)*(scale?scale:prior));
        rounded(float(offset+length)*(scale?scale:prior));
        if(!c.lane && length>old.duration){
            for(int other:children)if(other>=0 && other!=id){
                int time=src[other].ref("timeFrame");
                if(time<0)throw std::runtime_error("A neighbouring shot has no timing.");
                qint64 next=qint64(src.num(time,"start"));
                if(next>old.start && next<old.start+length)
                    throw std::runtime_error("The longer shot would overlap the next shot. Make room first or keep the duration fixed.");
            }
        }
        if(scale && scale!=prior){out.replaceField(src,tf,"scale",3,real(scale));changed=true;}
        if(length!=old.duration){out.replaceField(src,tf,"duration",7,word(int(length)));changed=true;}
        if(offset!=old.offset){out.replaceField(src,tf,"offset",7,word(int(offset)));changed=true;}
    }
    return changed?out.encode():before;
}
}
