namespace SessionFile {
struct AuxBatchItem {Clip clip;QString groupId,parentId;int kind;};

static bool validAuxSlipOffset(const Clip &clip,qint64 offset){
    const auto validTick=[](double tick){return tick>INT_MIN && tick<=INT_MAX;};
    const qint64 end=offset+clip.state.duration;
    return qIsFinite(clip.ref.scale) && clip.ref.scale>0 &&
        validTick(offset) && validTick(end) &&
        validTick(std::floor(float(offset)*clip.ref.scale+.5f)) &&
        validTick(std::floor(float(end)*clip.ref.scale+.5f));
}

static QByteArray rewriteAuxBatch(const QByteArray &before,const QVector<AuxBatchItem> &items,
                                  const QString &op,const QMap<QString,int> &ticks,bool mute){
    const bool slip=op=="slip";
    if(items.isEmpty() || (op!="move" && !slip && op!="mute" && op!="delete") ||
       ((op=="move" || slip) && ticks.size()!=items.size()))
        throw std::runtime_error("Invalid clip selection.");
    const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    const TrackOwners owners(src);
    QHash<QString,int> index;
    for(const auto &item:items){
        index.insert(item.parentId,-1);index.insert(item.groupId,-1);
        index.insert(item.clip.trackId,-1);index.insert(item.clip.id,-1);
    }
    for(int i=0;i<int(src.nodes.size());++i){
        auto it=index.find(Transfer::guid(src,i));
        if(it==index.end())continue;
        if(it.value()>=0)throw std::runtime_error("The session contains duplicate clip or track identifiers.");
        it.value()=i;
    }
    for(int id:index)if(id<0)throw std::runtime_error("A selected clip or its parent has disappeared.");
    QSet<int> selected;
    QMap<int,std::vector<dmx::Id>> tracks;
    QMap<int,QSet<int>> membership;
    DmxWriter out;
    out.import(src,before);
    for(const auto &entry:items){
        const auto &c=entry.clip;
        const int film=index.value(entry.parentId),group=index.value(entry.groupId);
        const int track=index.value(c.trackId),id=index.value(c.id);
        if(!tracks.contains(track)){
            const auto groups=TrackGroupEdit::readList(src,film,"trackGroups");
            const auto lanes=TrackGroupEdit::readList(src,group,"tracks");
            if(src[film].type!="DmeFilmClip" || src[group].type!="DmeTrackGroup" || src[track].type!="DmeTrack" ||
               (film!=src[0].ref("activeClip") && owners.placements[film]!=1) ||
               owners.placements[group]!=1 || owners.placements[track]!=1 ||
               std::count(groups.begin(),groups.end(),group)!=1 || std::count(lanes.begin(),lanes.end(),track)!=1)
                throw std::runtime_error("A selected track has moved or belongs to more than one group.");
            auto &children=tracks[track];
            children=TrackGroupEdit::readList(src,track,"children");
            membership.insert(track,QSet<int>(children.cbegin(),children.cend()));
        }
        if((entry.kind!=0 && entry.kind!=2) || src.num(track,"clipType",0)!=entry.kind ||
           (entry.kind==0 && src[id].type!="DmeChannelsClip") || !membership.value(track).contains(id) ||
           selected.contains(id) || owners.placements[id]!=1)
            throw std::runtime_error("A clip is shared or no longer on the selected track.");
        selected.insert(id);
        if(op=="delete")continue;
        if(op=="mute"){
            const auto field=src[id].find("mute");
            if((field && field->kind!=4) || src.num(id,"mute")!=int(c.state.muted))
                throw std::runtime_error("A selected clip's mute state has changed.");
            if(mute!=c.state.muted)out.replaceField(src,id,"mute",4,flag(mute));
            continue;
        }
        const int tf=src[id].ref("timeFrame");
        if(tf<0 || src[tf].type!="DmeTimeFrame" || owners.timing[tf]!=1 ||
           Transfer::guid(src,tf)!=c.timeId || !ticks.contains(c.id) ||
           src.num(tf,"start")!=c.state.start || src.num(tf,"duration")!=c.state.duration ||
           src.num(tf,"offset")!=c.state.offset || src.num(tf,"scale",1)!=c.ref.scale)
            throw std::runtime_error("A selected clip has shared or changed timing.");
        const int tick=ticks.value(c.id);
        if(slip){
            const auto field=src[tf].find("offset");
            if((field && field->kind!=7) || !validAuxSlipOffset(c,tick))
                throw std::runtime_error("The selected clips exceed the session time limits.");
            if(tick!=c.state.offset)out.replaceField(src,tf,"offset",7,word(tick));
            continue;
        }
        const auto field=src[tf].find("start");
        if((field && field->kind!=7) || tick<=-INT_MAX || c.state.duration<=0 || qint64(tick)+c.state.duration>=INT_MAX)
            throw std::runtime_error("The selected clips exceed the session time limits.");
        if(tick!=c.state.start)out.replaceField(src,tf,"start",7,word(tick));
    }
    if(op=="delete")for(auto it=tracks.begin();it!=tracks.end();++it){
        auto &children=it.value();
        children.erase(std::remove_if(children.begin(),children.end(),[&](int id){return selected.contains(id);}),children.end());
        TrackGroupEdit::writeList(out,src,it.key(),"children",children);
    }
    return out.encode();
}
}
