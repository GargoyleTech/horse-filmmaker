namespace SessionFile {
// CMovieDoc::MergeSelectedClips (0x2a63c0). Retain the left clip and
// detach the later placement. Other references to either graph remain valid.
static QByteArray mergeClips(const QByteArray &before,const QStringList &ids,QStringList &removed,
                             QStringList *ambiguous=nullptr){
    removed.clear();
    if(ids.size()<2)return before;
    const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    const int film=src[0].ref("activeClip");
    if(film<0 || src[film].type!="DmeFilmClip")throw std::runtime_error("Missing active movie.");
    const TrackOwners owners(src);
    DmxWriter out;out.import(src,before);
    QSet<QString> selected(ids.cbegin(),ids.cend());
    QSet<int> groups;
    for(int g:src[film].refs("trackGroups"))if(g>=0)groups.insert(g);
    int picture=src[film].ref("subClipTrackGroup");
    if(picture>=0)groups.insert(picture);
    for(int g:groups)for(int track:src[g].refs("tracks")){
        if(track<0)continue;
        const auto &children=src[track].refs("children");
        struct Item{int id,tf,start,end;};
        QVector<Item> clips;
        for(int id:children){
            if(id<0 || !selected.contains(clipGuid(src[id].guid.data())))continue;
            int tf=src[id].ref("timeFrame");
            if(tf<0 || src[tf].type!="DmeTimeFrame")throw std::runtime_error("Missing clip clock.");
            int start=int(src.num(tf,"start")),duration=int(src.num(tf,"duration"));
            if(duration<0 || qint64(start)+duration>=INT_MAX)throw std::runtime_error("Invalid clip range.");
            if(duration)clips.append(Item{id,tf,start,start+duration});
        }
        if(clips.size()<2)continue;
        std::stable_sort(clips.begin(),clips.end(),[](const Item &a,const Item &b){return a.start<b.start;});
        QSet<int> discard,extended;
        for(int i=int(clips.size())-1;i>0;--i){
            const auto &right=clips[i];
            int found=-1;
            for(int j=i-1;j>=0;--j){
                const auto &left=clips[j];
                if(left.end!=right.start)continue;
                if(src[right.id].type!="DmeFilmClip" && src[left.id].name!=src[right.id].name)continue;
                if(found>=0){
                    auto name=src[right.id].name;
                    if(ambiguous)ambiguous->append(QString::fromUtf8(name.data(),name.size()));
                    found=-1;break;
                }
                found=j;
            }
            if(found<0)continue;
            auto &left=clips[found];
            if(owners.placements[g]!=1 || owners.placements[track]!=1 ||
               owners.placements[left.id]!=1 || owners.placements[right.id]!=1 || owners.timing[left.tf]!=1)
                throw std::runtime_error("Cannot merge a shared placement or clock.");
            if(qint64(right.end)-left.start>=INT_MAX)throw std::runtime_error("Merged duration is too long.");
            left.end=right.end;
            extended.insert(left.id);discard.insert(right.id);
            removed<<clipGuid(src[right.id].guid.data());
        }
        if(discard.isEmpty())continue;
        for(const auto &c:clips)if(extended.contains(c.id) && !discard.contains(c.id))
            out.replaceField(src,c.tf,"duration",7,word(c.end-c.start));
        QByteArray list=word(int(children.size()-discard.size()));
        for(int id:children)if(!discard.contains(id))list+=word(id);
        out.replaceField(src,track,"children",15,list);
    }
    return removed.isEmpty()?before:out.encode();
}
}
