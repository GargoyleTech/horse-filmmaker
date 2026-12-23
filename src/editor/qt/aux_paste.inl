namespace AuxPaste {
using namespace SessionFile;
struct Destination {QString track,group,parent;int kind,start,duration,offset;float scale;};

// Capture ownership flags while the original elements still exist. Never keep
// host handles in Transfer::buffer across an edit, undo or session change.
static void capture(Transfer::Source &b,const QVector<AuxBatchItem> &items){
    if(items.isEmpty())throw std::runtime_error("Select channel or effects clips first.");
    const dmx::Document src(dmx::Bytes(b.data.begin(),b.data.end()));
    b.auxiliary.clear();
    QHash<QString,int> roots;
    for(const auto &item:items)roots.insert(item.clip.id,-1);
    for(int i=0;i<int(src.nodes.size());++i){
        auto it=roots.find(Transfer::guid(src,i));
        if(it==roots.end())continue;
        if(it.value()>=0)throw std::runtime_error("The source has duplicate clip IDs.");
        it.value()=i;
    }
    for(const auto &item:items){
        const auto &c=item.clip;
        Transfer::AuxSource a;
        a.root=roots.value(c.id,-1);a.track=c.trackId;a.parent=item.parentId;a.kind=item.kind;
        if(a.root<0 || (a.kind!=0 && a.kind!=2) || (a.kind==0 && src[a.root].type!="DmeChannelsClip"))
            throw std::runtime_error("A selected clip is missing or has changed type.");
        const int tf=src[a.root].ref("timeFrame");
        if(tf<0 || src[tf].type!="DmeTimeFrame" || Transfer::guid(src,tf)!=c.timeId)
            throw std::runtime_error("A selected clip has lost its time frame.");
        a.start=c.state.start;a.duration=c.state.duration;a.offset=c.state.offset;
        a.scale=c.ref.scale;a.parentScale=c.ref.parentScale;
        if(a.duration<=0 || qint64(a.start)+a.duration>=INT_MAX || !(a.scale>0 && a.parentScale>0) ||
           !qIsFinite(a.scale) || !qIsFinite(a.parentScale))throw std::runtime_error("Invalid clip clock.");
        a.begin=c.ref.global?c.ref.global(c.ref.film,a.start):a.start;
        a.end=c.ref.global?c.ref.global(c.ref.film,a.start+a.duration):a.start+a.duration;
        auto owned=ElementLinkCopy::ownedNodes(src,a.root);
        if(!owned.testBit(tf) || owned.testBit(0) || src[0].ref("activeClip")<0 || owned.testBit(src[0].ref("activeClip")))
            throw std::runtime_error("A clip references its owning session or shares its clock.");
        for(int i=0;i<owned.size();++i)if(owned.testBit(i)){
            a.owned.insert(i);
            for(const auto &attr:src[i].attrs)for(int r:attr.refs){
                if(r==-2)throw std::runtime_error("Resolve external clip references before copying.");
                if(r>=0 && !owned.testBit(r))a.borrowed.insert(r);
            }
        }
        b.auxiliary.append(a);
    }
}

static QByteArray paste(const QByteArray &before,const Transfer::Source &b,
                        const QVector<Destination> &destinations,QStringList &ids){
    if(b.auxiliary.isEmpty() || b.auxiliary.size()!=destinations.size())
        throw std::runtime_error("The clipboard and destination tracks do not match.");
    const dmx::Document src(dmx::Bytes(b.data.begin(),b.data.end()));
    const dmx::Document dst(dmx::Bytes(before.begin(),before.end()));
    const TrackOwners owners(dst);
    QHash<QString,int> lookup;
    for(const auto &d:destinations){lookup.insert(d.track,-1);lookup.insert(d.group,-1);lookup.insert(d.parent,-1);}
    for(const auto &a:b.auxiliary)for(int r:a.borrowed)lookup.insert(Transfer::guid(src,r),-1);
    for(int i=0;i<int(dst.nodes.size());++i){
        auto it=lookup.find(Transfer::guid(dst,i));
        if(it==lookup.end())continue;
        if(it.value()>=0)throw std::runtime_error("A paste target has an ambiguous ID.");
        it.value()=i;
    }
    for(int i:lookup)if(i<0)throw std::runtime_error("The destination is missing a track, shared object or animation target.");
    DmxWriter out;out.import(dst,before);
    QMap<int,std::vector<dmx::Id>> children;
    QVector<int> selected;
    for(int n=0;n<destinations.size();++n){
        const auto &a=b.auxiliary[n];const auto &d=destinations[n];
        const int track=lookup.value(d.track),group=lookup.value(d.group),parent=lookup.value(d.parent);
        if(d.kind!=a.kind || dst[track].type!="DmeTrack" || dst.num(track,"clipType",0)!=d.kind ||
           dst[group].type!="DmeTrackGroup" || dst[parent].type!="DmeFilmClip" ||
           owners.placements[track]!=1 || owners.placements[group]!=1 ||
           (parent!=dst[0].ref("activeClip") && owners.placements[parent]!=1))
            throw std::runtime_error("The destination track is incompatible or shared.");
        if(!children.contains(track)){
            auto groups=TrackGroupEdit::readList(dst,parent,"trackGroups");
            auto tracks=TrackGroupEdit::readList(dst,group,"tracks");
            if(std::count(groups.begin(),groups.end(),group)!=1 || std::count(tracks.begin(),tracks.end(),track)!=1)
                throw std::runtime_error("The destination track has moved.");
            children.insert(track,TrackGroupEdit::readList(dst,track,"children"));
        }
        if(d.start<=-INT_MAX || d.duration<=0 || qint64(d.start)+d.duration>=INT_MAX ||
           d.offset<=-INT_MAX || qint64(d.offset)+d.duration>=INT_MAX || !qIsFinite(d.scale) || d.scale<=0 ||
           float(d.offset)*d.scale<=-INT_MAX || float(qint64(d.offset)+d.duration)*d.scale>=INT_MAX)
            throw std::runtime_error("The pasted clip exceeds the supported clock range.");
        QMap<int,int> borrowed;
        for(int r:a.borrowed){
            auto target=lookup.value(Transfer::guid(src,r));
            if(src[r].type!=dst[target].type)throw std::runtime_error("A linked animation target changed type.");
            borrowed.insert(r,target);
        }
        // Retail calls Copy() separately for each placement. Share endpoint
        // objects while giving each pasted clip independent logs and layers.
        auto copies=copyElements(out,src,b.data,a.owned,{},{},borrowed);
        int tf=src[a.root].ref("timeFrame"),clock=copies.value(tf);
        out.replaceFieldFrom(src,tf,clock,"start",7,word(d.start));
        if(a.duration!=d.duration)out.replaceFieldFrom(src,tf,clock,"duration",7,word(d.duration));
        if(a.offset!=d.offset)out.replaceFieldFrom(src,tf,clock,"offset",7,word(d.offset));
        if(a.scale!=d.scale)out.replaceFieldFrom(src,tf,clock,"scale",3,real(d.scale));
        int clip=copies.value(a.root);
        children[track].push_back(clip);selected.append(clip);
    }
    for(auto it=children.cbegin();it!=children.cend();++it)
        TrackGroupEdit::writeList(out,dst,it.key(),"children",it.value());
    auto bytes=out.encode();
    dmx::Document result(dmx::Bytes(bytes.begin(),bytes.end()));
    ids.clear();
    for(int i:selected)ids<<Transfer::guid(result,i);
    return bytes;
}
}
