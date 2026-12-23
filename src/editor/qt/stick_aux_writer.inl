namespace SessionFile {
static QByteArray writeAuxPositions(const QByteArray &before,const QVector<AuxBatchItem> &items,
                                    const QMap<QString,ClipState> &changes){
    if(items.isEmpty() || changes.size()!=items.size())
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
    DmxWriter out;
    out.import(src,before);
    for(const auto &entry:items){
        const auto &c=entry.clip;
        const int film=index.value(entry.parentId),group=index.value(entry.groupId);
        const int track=index.value(c.trackId),id=index.value(c.id);
        const auto groups=TrackGroupEdit::readList(src,film,"trackGroups");
        const auto lanes=TrackGroupEdit::readList(src,group,"tracks");
        const auto children=TrackGroupEdit::readList(src,track,"children");
        if(src[film].type!="DmeFilmClip" || src[group].type!="DmeTrackGroup" || src[track].type!="DmeTrack" ||
           (film!=src[0].ref("activeClip") && owners.placements[film]!=1) ||
           owners.placements[group]!=1 || owners.placements[track]!=1 ||
           std::count(groups.begin(),groups.end(),group)!=1 || std::count(lanes.begin(),lanes.end(),track)!=1)
            throw std::runtime_error("A selected track has moved or belongs to more than one group.");
        if((entry.kind!=0 && entry.kind!=2) || src.num(track,"clipType",0)!=entry.kind ||
           (entry.kind==0 && src[id].type!="DmeChannelsClip") ||
           std::count(children.begin(),children.end(),id)!=1 || selected.contains(id) || owners.placements[id]!=1)
            throw std::runtime_error("A clip is shared or no longer on the selected track.");
        selected.insert(id);
        const int tf=src[id].ref("timeFrame");
        if(tf<0 || src[tf].type!="DmeTimeFrame" || owners.timing[tf]!=1 ||
           Transfer::guid(src,tf)!=c.timeId || !changes.contains(c.id) ||
           src.num(tf,"start")!=c.state.start || src.num(tf,"duration")!=c.state.duration ||
           src.num(tf,"offset")!=c.state.offset || src.num(tf,"scale",1)!=c.ref.scale)
            throw std::runtime_error("A selected clip has shared or changed timing.");
        const auto &target=changes.value(c.id);
        const auto start=src[tf].find("start"),duration=src[tf].find("duration"),offset=src[tf].find("offset");
        Clip adjusted=c;adjusted.state.duration=target.duration;
        if((start && start->kind!=7) || (duration && duration->kind!=7) || (offset && offset->kind!=7) ||
           target.start<=-INT_MAX || target.duration<=0 || qint64(target.start)+target.duration>=INT_MAX ||
           !validAuxSlipOffset(adjusted,target.offset))
            throw std::runtime_error("The selected clips exceed the session time limits.");
        if(target.start!=c.state.start)out.replaceField(src,tf,"start",7,word(target.start));
        if(target.duration!=c.state.duration)out.replaceField(src,tf,"duration",7,word(target.duration));
        if(target.offset!=c.state.offset)out.replaceField(src,tf,"offset",7,word(target.offset));
    }
    return out.encode();
}
}
