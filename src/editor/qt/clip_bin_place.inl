// CQTimelineEditor 0x180a20 removes existing placements before insertion.
// The root bin continues to own its references. Only a copied drop clones.
namespace ClipBin {
static QString place(QByteArray &data,const QStringList &ids,const QString &trackId,int boundary,int &placed,bool fromStrip=false){
    try{
        dmx::Document doc(dmx::Bytes(data.begin(),data.end()));
        const int film=doc[0].ref("activeClip"),tf=doc[film].ref("timeFrame");
        int parent=film;
        int track=ClipPaste::findTrack(doc,film,trackId,true,parent);
        TrackOwners owners(doc);
        if(tf<0 || track<0 || owners.placements[track]!=1 || owners.placements[doc[film].ref("subClipTrackGroup")]!=1 ||
           owners.timing[tf]!=1)return QObject::tr("The destination movie shares a track or time frame.");
        auto children=doc[track].find("children");
        if(children && (children->kind!=15 || !children->strings.empty()))
            return QObject::tr("The film track has unsupported references.");
        QSet<int> bin;
        for(int i:doc[0].refs("clipBin"))if(i>0)bin.insert(i);
        QVector<int> incoming,remaining;
        QSet<int> moving;
        QMap<int,qint64> starts,lengths,targets;
        auto read=[&](int i){
            if(i<=0 || i==film || doc[i].type!="DmeFilmClip")throw std::runtime_error("Choose film clips other than the active movie.");
            int clock=doc[i].ref("timeFrame");
            if(clock<0 || owners.timing[clock]!=1)throw std::runtime_error("The clip has missing or shared timing.");
            starts[i]=ClipPaste::tick(doc,clock,"start");
            lengths[i]=ClipPaste::tick(doc,clock,"duration");
            if(lengths[i]<=0 || starts[i]+lengths[i]>=INT_MAX)throw std::runtime_error("Invalid film clip timing.");
        };
        qint64 span=0,added=0;
        for(const auto &id:ids){
            int i=Transfer::find(doc,id);
            if(fromStrip && (i<=0 || owners.placements[i]!=1))return QObject::tr("Select shots on the current film track.");
            if((!fromStrip && !bin.contains(i)) || moving.contains(i))return QObject::tr("Select each bin clip once.");
            read(i);
            if(!owners.placements[i]){
                // Do not make the active movie a descendant of itself.
                ClipPaste::graph(doc,film,i);
                added+=lengths[i];
            }
            span+=lengths[i];incoming<<i;moving.insert(i);
        }
        if(!span || span>=INT_MAX)return QObject::tr("Invalid selection length.");
        QSet<QString> names;
        qint64 previous=INT_MIN,removed=0,at=boundary;
        QVector<int> old;
        for(int i:doc[track].refs("children")){
            read(i);
            if(owners.placements[i]!=1 || starts[i]<previous)return QObject::tr("Resolve shared or overlapping film placements first.");
            previous=starts[i]+lengths[i];old<<i;
            if(starts[i]<boundary && previous>boundary)return QObject::tr("Drop on a film cut.");
            if(moving.contains(i)){
                if(previous<=boundary)at-=lengths[i];
                removed+=lengths[i];continue;
            }
            names.insert(ClipPaste::name(doc[i]).toLower());
            targets[i]=starts[i]-removed+(starts[i]>=boundary?span:0);
            remaining<<i;
        }
        if(removed+added!=span)return QObject::tr("A selected clip belongs to another movie. Use Ctrl-drag to copy it.");
        int duration=ClipPaste::movieLength(doc,tf,boundary,added,true,false);
        const auto offset=qint64(doc.num(tf,"offset"));
        const auto scale=doc.num(tf,"scale",1);
        const auto begin=ClipPaste::media(offset,scale);
        const auto end=ClipPaste::media(offset+ClipPaste::tick(doc,tf,"duration"),scale);
        qint64 requiredEnd=end+added;
        DmxWriter out;out.import(doc,data);
        qint64 next=at;
        for(int i:incoming){
            auto name=ClipPaste::name(doc[i]),unique=ClipPaste::distinctName(name,names);
            if(!fromStrip && unique!=name)out.rename(i,unique.toUtf8());
            names.insert(unique.toLower());
            targets[i]=next;next+=lengths[i];
        }
        QVector<int> order=remaining;order+=incoming;
        std::sort(order.begin(),order.end(),[&](int a,int b){return targets.value(a)<targets.value(b);});
        QByteArray refsData=word(int(order.size()));
        previous=INT_MIN;
        bool changed=false;
        for(int i:order){
            auto t=targets.value(i);
            if(t<previous || t<=INT_MIN || t+lengths[i]>=INT_MAX)return QObject::tr("The drop would overlap a shot or exceed the time range.");
            previous=t+lengths[i];refsData+=word(i);
            if(t!=starts[i]){
                changed=true;
                int clock=doc[i].ref("timeFrame");
                out.setTick(doc,clock,clock,"start",int(t));
            }
        }
        if(!changed && old==order)return QObject::tr("The shots are already at this cut.");
        out.replaceField(doc,track,"children",15,refsData);
        // Keep synchronized items with their original shot. For an item
        // in a gap apply the net ripple up to its original start.
        owners.mapSynced(out,doc,film,[&](qint64 t,qint64 length)->qint64{
            qint64 shift=t>=boundary?span:0;
            for(int i:old){
                if(t<starts[i])break;
                if(t<starts[i]+lengths[i]){shift=targets[i]-starts[i];break;}
                if(moving.contains(i))shift-=lengths[i];
            }
            // Like ripple edits, carry tails that extend past the last shot.
            // Off-movie material and untouched lanes cannot grow the movie.
            if(shift && t<end && t+length>begin)
                requiredEnd=qMax(requiredEnd,t+shift+length);
            return t+shift;
        });
        if(requiredEnd>end+added)
            duration=ClipPaste::movieLength(doc,tf,boundary,requiredEnd-end,true,false);
        if(requiredEnd>end)out.setTick(doc,tf,tf,"duration",duration);
        data=out.encode();placed=int(at);return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
}
