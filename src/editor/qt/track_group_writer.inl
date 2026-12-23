namespace TrackGroupEdit {
using namespace SessionFile;

// Keep the track creation operations aligned with the retail DmeClipType_t values.
enum Op {AddChannel=0, AddSound=1, AddFX=2, AddGroup, RenameGroup, DeleteGroup, RenameTrack, DeleteTrack,
         MoveUp, MoveDown, GroupUp, GroupDown};

static bool addsTrack(Op op){return op>=AddChannel && op<=AddFX;}

static std::vector<dmx::Id> readList(const dmx::Document &src,int owner,const char *field){
    const auto *attr=src[owner].find(field);
    if(!attr)return {};
    if(attr->kind!=15 || !attr->strings.empty())
        throw std::runtime_error("The timeline contains unsupported track references.");
    return attr->refs;
}

static void writeList(DmxWriter &out,const dmx::Document &src,int owner,const char *field,
                      const std::vector<dmx::Id> &items){
    QByteArray bytes=word(int(items.size()));
    for(int id:items)bytes+=word(id);
    out.replaceField(src,owner,field,15,bytes);
}

static void moveOne(std::vector<dmx::Id> &items,qsizetype index,int direction,int neighbor){
    qsizetype adjacent=index+direction;
    if(neighbor>=0){
        // Preserve the slots of any intervening references.
        auto found=std::find(items.begin(),items.end(),neighbor);
        adjacent=found-items.begin();
        if(found==items.end() || (adjacent-index)*direction<=0 ||
           std::find(found+1,items.end(),neighbor)!=items.end())
            throw std::runtime_error("The adjacent timeline row has changed.");
    }
    if(adjacent<0 || adjacent>=qsizetype(items.size()))
        throw std::runtime_error("There is no adjacent timeline row in that direction.");
    std::swap(items[index],items[adjacent]);
}

static QByteArray appendTrack(DmxWriter &out,const dmx::Document &src,int group,
                              std::vector<dmx::Id> &tracks,const QByteArray &label,int kind,
                              const QVector<int> &members={}){
    const QByteArray guid=QUuid::createUuid().toRfc4122();
    const int track=out.add("DmeTrack",label,guid);
    out.set(track,"children",15,indexList(members));
    out.set(track,"collapsed",4,flag(false));
    out.set(track,"mute",4,flag(false));
    out.set(track,"synched",4,flag(true));
    out.set(track,"clipType",2,word(kind));
    out.set(track,"volume",3,real(1));
    out.set(track,"displayScale",3,real(1));
    tracks.push_back(track);
    writeList(out,src,group,"tracks",tracks);
    return guid;
}

// Retail 0x1817f0 uses FindOrAddTrack in the group of the last time-sorted
// clip. Keep child GUIDs and time frames intact and write every list once.
static QByteArray groupClips(const QByteArray &before,const QString &parent,const QStringList &ids,
                             const QString &name,QString &destination,QString &anchor){
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    const int film=Transfer::find(src,parent);
    if(film<0 || src[film].type!="DmeFilmClip" || ids.isEmpty() || name.trimmed().isEmpty() || name.contains(QChar(0)))
        throw std::runtime_error("Choose clips in a single movie or shot and enter a track name.");
    TrackOwners owners(src);
    struct Entry {int clip,track,group,kind,start;};
    QMap<QString,Entry> found;
    const QSet<QString> wanted(ids.cbegin(),ids.cend());
    for(int group:readList(src,film,"trackGroups")){
        if(group<0 || group==src[film].ref("subClipTrackGroup"))continue;
        for(int track:readList(src,group,"tracks")){
            if(track<0)continue;
            for(int clip:src[track].refs("children")){
                if(clip<0)continue;
                const auto id=Transfer::guid(src,clip);
                if(!wanted.contains(id))continue;
                const int tf=src[clip].ref("timeFrame"),kind=int(src.num(track,"clipType",0));
                if(tf<0 || kind<0 || kind>2 || owners.placements[group]!=1 ||
                   owners.placements[track]!=1 || owners.placements[clip]!=1 || found.contains(id))
                    throw std::runtime_error("A selected clip has unsupported timing or shared ownership.");
                found.insert(id,{clip,track,group,kind,int(src.num(tf,"start"))});
            }
        }
    }
    if(found.size()!=ids.size())throw std::runtime_error("Select sound, channel or effect clips from one movie or shot.");
    QVector<Entry> sorted;
    for(const auto &id:ids)sorted.append(found.value(id));
    std::stable_sort(sorted.begin(),sorted.end(),[](const Entry &a,const Entry &b){return a.start<b.start;});
    const auto last=sorted.last();
    anchor=Transfer::guid(src,last.track);
    auto tracks=readList(src,last.group,"tracks");
    auto label=name.toUtf8();
    int target=-1;
    for(int track:tracks)if(track>=0 && src[track].name==dmx::View(label.constData(),size_t(label.size()))){
        if(int(src.num(track,"clipType",0))!=last.kind || owners.placements[track]!=1)
            throw std::runtime_error("That track name is already used by a different clip type or shared track.");
        target=track;break;
    }
    QMap<int,QSet<int>> removed;
    QVector<int> members;
    for(const auto &entry:sorted)if(entry.kind==last.kind && entry.track!=target){
        removed[entry.track].insert(entry.clip);members.append(entry.clip);
    }
    if(members.isEmpty())return before;
    DmxWriter out;out.import(src,before);
    for(auto it=removed.cbegin();it!=removed.cend();++it){
        auto list=readList(src,it.key(),"children");
        list.erase(std::remove_if(list.begin(),list.end(),[&](int id){return it.value().contains(id);}),list.end());
        writeList(out,src,it.key(),"children",list);
    }
    if(target<0)destination=clipGuid(appendTrack(out,src,last.group,tracks,label,last.kind,members).constData());
    else{
        destination=Transfer::guid(src,target);
        out.appendRefs(src,target,"children",members);
    }
    return out.encode();
}

static QByteArray rewrite(const QByteArray &before,QString filmId,QString groupId,QString trackId,
                          Op op,QString name,QString *createdId=nullptr,QString neighbor={}){
    if(createdId)createdId->clear();
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    if(src.nodes.empty())throw std::runtime_error("The session is empty.");
    const int film=filmId.isEmpty()?src[0].ref("activeClip"):Transfer::find(src,filmId);
    if(film<0 || src[film].type!="DmeFilmClip")
        throw std::runtime_error("Could not find the selected movie or shot.");

    QByteArray label;
    if(op==AddGroup || op==RenameGroup || addsTrack(op) || op==RenameTrack){
        label=name.toUtf8();
        if(name.trimmed().isEmpty() || label.contains('\0'))
            throw std::runtime_error("Enter a name for the timeline row.");
    }

    auto groups=readList(src,film,"trackGroups");
    DmxWriter out;
    out.import(src,before);
    if(op==AddGroup){
        for(int id:groups){
            if(id<0 || src[id].type!="DmeTrackGroup")continue;
            if(src[id].name==dmx::View(label.constData(),size_t(label.size())))return before;
        }
        const QByteArray guid=QUuid::createUuid().toRfc4122();
        const int group=out.add("DmeTrackGroup",label,guid);
        out.set(group,"tracks",15,refs({}));
        out.set(group,"visible",4,flag(true));
        out.set(group,"mute",4,flag(false));
        out.set(group,"displayScale",3,real(1));
        out.set(group,"minimized",4,flag(false));
        out.set(group,"volume",3,real(1));
        out.set(group,"forcemultitrack",4,flag(false));
        groups.push_back(group);
        writeList(out,src,film,"trackGroups",groups);
        auto edited=out.encode();
        if(createdId)*createdId=clipGuid(guid.constData());
        return edited;
    }

    const int group=Transfer::find(src,groupId);
    auto groupAt=std::find(groups.begin(),groups.end(),group);
    if(groupAt==groups.end() || src[group].type!="DmeTrackGroup" || group==src[film].ref("subClipTrackGroup"))
        throw std::runtime_error("Could not find the selected editable track group.");
    if(std::find(groupAt+1,groups.end(),group)!=groups.end())
        throw std::runtime_error("The selected track group occurs more than once in this clip.");

    // Detach just the placement. Other references may still use the group
    // or its tracks, clips and audio sources.
    if(op==DeleteGroup){
        groups.erase(groupAt);
        writeList(out,src,film,"trackGroups",groups);
        return out.encode();
    }
    if(op==GroupUp || op==GroupDown){
        moveOne(groups,groupAt-groups.begin(),op==GroupUp?-1:1,neighbor.isEmpty()?-1:Transfer::find(src,neighbor));
        writeList(out,src,film,"trackGroups",groups);
        return out.encode();
    }

    const TrackOwners owners(src);
    if(owners.placements[group]!=1)
        throw std::runtime_error("The selected track group is shared by multiple clips.");
    if(op==RenameGroup){
        if(src[group].name==dmx::View(label.constData(),size_t(label.size())))return before;
        out.rename(group,label);
        return out.encode();
    }

    auto tracks=readList(src,group,"tracks");
    if(addsTrack(op)){
        const auto guid=appendTrack(out,src,group,tracks,label,int(op));
        auto edited=out.encode();
        if(createdId)*createdId=clipGuid(guid.constData());
        return edited;
    }

    const int track=Transfer::find(src,trackId);
    auto trackAt=std::find(tracks.begin(),tracks.end(),track);
    if(trackAt==tracks.end() || src[track].type!="DmeTrack")
        throw std::runtime_error("Could not find the selected track in its group.");
    if(std::find(trackAt+1,tracks.end(),track)!=tracks.end())
        throw std::runtime_error("The selected track occurs more than once in this group.");
    switch(op){
    case RenameTrack:
        if(owners.placements[track]!=1)
            throw std::runtime_error("The selected track is shared by multiple groups.");
        if(src[track].name==dmx::View(label.constData(),size_t(label.size())))return before;
        out.rename(track,label);
        break;
    case DeleteTrack:
        tracks.erase(trackAt);
        writeList(out,src,group,"tracks",tracks);
        break;
    case MoveUp:
    case MoveDown:
        moveOne(tracks,trackAt-tracks.begin(),op==MoveUp?-1:1,neighbor.isEmpty()?-1:Transfer::find(src,neighbor));
        writeList(out,src,group,"tracks",tracks);
        break;
    default:
        throw std::runtime_error("Unknown timeline track operation.");
    }
    return out.encode();
}

// CDragTrackGroupOperation::OnMouseMove 0x195c50 and CDragTrackOperation::
// OnMouseMove 0x196100 remove the dragged row and add it again next to a
// sibling: groups within the clip's trackGroups, tracks within their own
// group (retail refuses a target in another group). Move the one reference
// beside the anchor and keep every other slot, hidden ones included.
static QByteArray reorderRow(const QByteArray &before,QString filmId,QString groupId,QString trackId,
                             QString anchorId,bool after){
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    if(src.nodes.empty())throw std::runtime_error("The session is empty.");
    const int film=filmId.isEmpty()?src[0].ref("activeClip"):Transfer::find(src,filmId);
    if(film<0 || src[film].type!="DmeFilmClip")
        throw std::runtime_error("Could not find the selected movie or shot.");
    auto groups=readList(src,film,"trackGroups");
    const int group=Transfer::find(src,groupId);
    if(std::count(groups.begin(),groups.end(),group)!=1 || src[group].type!="DmeTrackGroup" ||
       group==src[film].ref("subClipTrackGroup"))
        throw std::runtime_error("Could not find the selected editable track group.");
    const bool track=!trackId.isEmpty();
    auto items=track?readList(src,group,"tracks"):groups;
    const int moving=track?Transfer::find(src,trackId):group;
    const int anchor=Transfer::find(src,anchorId);
    if(moving==anchor || std::count(items.begin(),items.end(),moving)!=1 ||
       std::count(items.begin(),items.end(),anchor)!=1 ||
       src[anchor].type!=(track?"DmeTrack":"DmeTrackGroup") || (!track && anchor==src[film].ref("subClipTrackGroup")))
        throw std::runtime_error("The dragged row or its drop target has changed.");
    const auto original=items;
    items.erase(std::find(items.begin(),items.end(),moving));
    auto at=std::find(items.begin(),items.end(),anchor);
    items.insert(after?at+1:at,moving);
    if(items==original)return before;
    DmxWriter out;
    out.import(src,before);
    writeList(out,src,track?group:film,track?"tracks":"trackGroups",items);
    return out.encode();
}
}
