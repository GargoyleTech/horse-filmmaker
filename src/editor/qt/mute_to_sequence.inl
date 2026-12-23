// Duplicate collected sound clips onto a new movie-level track, then mute
// their original tracks. Target IDs may identify shots, groups, tracks or clips.
namespace SessionFile {
static QByteArray muteToSequence(const QByteArray &before,const QStringList &targets){
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    const int movie=src[0].ref("activeClip");
    if(movie<0 || src[movie].type!="DmeFilmClip")throw std::runtime_error("The sequence is missing.");
    QSet<QString> requested;
    for(const auto &id:targets)requested.insert(id);
    if(requested.isEmpty())throw std::runtime_error("Select sounds, tracks, groups or shots.");
    QSet<QString> found;
    QSet<int> seen,muted;
    struct Item {int clip,track,parent;};
    QVector<Item> items;
    const auto parents=ClipDelete::soundParents(src,movie);
    for(int parent:parents){
        const auto parentId=Transfer::guid(src,parent);
        const bool selectedParent=requested.contains(parentId);
        if(selectedParent)found.insert(parentId);
        for(int group:src[parent].refs("trackGroups"))if(group>=0 && src[group].type=="DmeTrackGroup"){
            const auto groupId=Transfer::guid(src,group);
            const bool selectedGroup=requested.contains(groupId);
            if(selectedGroup)found.insert(groupId);
            for(int track:src[group].refs("tracks"))if(track>=0 && src[track].type=="DmeTrack" && src.num(track,"clipType")==1){
                const auto trackId=Transfer::guid(src,track);
                const bool selectedTrack=requested.contains(trackId);
                if(selectedTrack)found.insert(trackId);
                for(int clip:src[track].refs("children"))if(clip>=0 && src[clip].type=="DmeSoundClip"){
                    const auto id=Transfer::guid(src,clip);
                    const bool selectedClip=requested.contains(id);
                    if(selectedClip)found.insert(id);
                    // Explicit clip selection includes muted sounds; the other
                    // retail collectors omit muted groups, tracks and clips.
                    const bool collect=selectedClip || ((selectedParent || selectedGroup || selectedTrack) &&
                        !src.num(track,"mute") && !src.num(clip,"mute") &&
                        (selectedTrack || !src.num(group,"mute")));
                    if(!collect)continue;
                    if(seen.contains(clip))throw std::runtime_error("A selected sound has multiple track placements.");
                    seen.insert(clip);items.append({clip,track,parent});
                }
            }
        }
    }
    for(const auto &id:requested)if(!found.contains(id))throw std::runtime_error("A selected sound, track, group or shot is missing.");
    if(items.isEmpty())return before;
    DmxWriter out;out.import(src,before);
    QVector<int> copies;
    for(const auto &item:items){
        const int tf=src[item.clip].ref("timeFrame");
        if(tf<0)throw std::runtime_error("A sound has no time frame.");
        qint64 start=ClipPaste::tick(src,tf,"start"),duration=ClipPaste::tick(src,tf,"duration"),end=start+duration;
        if(duration<=0 || end>=INT_MAX || start<=INT_MIN)continue;
        if(item.parent!=movie){
            const int parentTf=src[item.parent].ref("timeFrame");
            if(parentTf<0)throw std::runtime_error("A shot has no time frame.");
            qint64 base=ClipPaste::tick(src,parentTf,"start"),span=ClipPaste::tick(src,parentTf,"duration");
            double scale=src.num(parentTf,"scale",1),offset=src.num(parentTf,"offset");
            if(!qIsFinite(scale) || scale<=0 || span<=0 || base+span>=INT_MAX)
                throw std::runtime_error("A shot has unsupported timing.");
            auto convert=[&](qint64 t)->qint64{
                // DmeTime_t::operator/= rounds in float before the offset
                // is subtracted (CDmeTimeFrame::FromChildMediaTime).
                double v=std::floor(float(t)/float(scale)+0.5f)-offset;
                if(!qIsFinite(v))throw std::runtime_error("A sound has unsupported timing.");
                v=qBound(0.,v,double(span));
                return base+qRound64(v);
            };
            start=convert(start);end=convert(end);
        }
        if(end<=start)continue;
        auto graph=ClipPaste::graph(src,movie,item.clip);
        auto mapping=copyElements(out,src,before,graph);
        if(!mapping.contains(tf))throw std::runtime_error("A sound has no copied time frame.");
        out.replaceFieldFrom(src,tf,mapping.value(tf),"start",7,word(int(start)));
        out.replaceFieldFrom(src,tf,mapping.value(tf),"duration",7,word(int(end-start)));
        copies<<mapping.value(item.clip);muted.insert(item.track);
    }
    if(copies.isEmpty())return before;
    QSet<QString> names;
    for(int group:src[movie].refs("trackGroups"))if(group>=0)
        names.insert(QString::fromUtf8(src[group].name.data(),int(src[group].name.size())).toLower());
    QString name=ClipPaste::distinctName("soundCopyTrackGroup",names);
    int group=out.add("DmeTrackGroup",name.toUtf8()),track=out.add("DmeTrack","soundCopyTrack");
    out.set(group,"mute",4,flag(false));out.set(group,"visible",4,flag(true));
    out.set(group,"volume",3,real(1));out.set(group,"displayScale",3,real(1));out.set(group,"tracks",15,refs({track}));
    // CDmeClip::AddTrackGroup clears minimized; CDmeTrack keeps its synched
    // default (true), so the copies follow shot insertions like other audio.
    out.set(group,"minimized",4,flag(false));out.set(group,"forcemultitrack",4,flag(false));
    out.set(track,"children",15,indexList(copies));out.set(track,"clipType",2,word(1));
    out.set(track,"collapsed",4,flag(false));out.set(track,"synched",4,flag(true));
    out.set(track,"mute",4,flag(false));out.set(track,"volume",3,real(1));out.set(track,"displayScale",3,real(1));
    for(int id:muted)out.replaceField(src,id,"mute",4,flag(true));
    out.appendRefs(src,movie,"trackGroups",QVector<int>{group});
    return out.encode();
}
}
