// Operate on the rendered session, so newly inserted tracks, adjusted clips,
// generated scene elements and rig edits participate in the same deletion.
namespace ClipDelete {
using namespace SessionFile;

// Find the selected clip's entire graph, then rescue anything reachable
// from outside it. Remove exactly one ownership edge from this analysis.
// This retains shared assets and orphan trees imported with the session.
static QSet<int> privateNodes(const dmx::Document &src,int clip,int track){
    QSet<int> owned;
    QList<int> work;work<<clip;
    while(!work.isEmpty()){
        int i=work.takeLast();
        if(i<=0 || i==track || owned.contains(i))continue;
        owned.insert(i);
        for(const auto &a:src[i].attrs)for(int r:a.refs)if(r>0)work<<r;
    }
    for(int i=0;i<int(src.nodes.size());++i)if(!owned.contains(i)){
        for(const auto &a:src[i].attrs)for(int r:a.refs){
            if(i==track && r==clip && a.name=="children")continue;
            if(owned.contains(r))work<<r;
        }
    }
    while(!work.isEmpty()){
        int i=work.takeLast();
        if(!owned.remove(i))continue;
        for(const auto &a:src[i].attrs)for(int r:a.refs)if(owned.contains(r))work<<r;
    }
    return owned;
}
static bool contains(const std::vector<dmx::Id> &list,int id){
    return std::find(list.begin(),list.end(),id)!=list.end();
}
// The timeline shows sound lanes on the movie and its direct shots.
// Do not follow arbitrary DmeFilmClip links into the clip bin or another movie.
static QVector<int> soundParents(const dmx::Document &doc,int film){
    QVector<int> parents;parents<<film;
    int group=doc[film].ref("subClipTrackGroup");
    if(group>=0)for(int track:doc[group].refs("tracks"))if(track>=0 && doc.num(track,"clipType")==3)
        for(int shot:doc[track].refs("children"))
            if(shot>0 && shot!=film && doc[shot].type=="DmeFilmClip")parents<<shot;
    return parents;
}
// Film shots use parent media ticks. Audio and overlay tracks retain their
// own placements and must stay within the original playback extent.
static int rippleFilm(DmxWriter &out,const dmx::Document &src,int film,int track,int clip,const Clip &c){
    const auto &movie=src[film];
    int movieTime=movie.ref("timeFrame");
    int duration=int(src.num(movieTime,"duration"));
    int gap=c.state.duration;
    qint64 begin=c.state.start,end=begin+gap;
    TrackOwners refs(src);
    auto &owners=refs.timing;
    auto &placements=refs.placements;
    auto moved=refs.shiftSynced(out,src,film,end,-gap);
    // Shorten only an unscaled movie with a private time frame and an
    // unambiguous range. Scaled movies can still close the gap in media time.
    qint64 offset=int(src.num(movieTime,"offset"));
    bool shorten=src.num(movieTime,"scale",1)==1 && owners[movieTime]==1 &&
                 begin>=offset && end<=offset+duration;
    qint64 limit=offset+duration-gap;
    for(int i:src[track].refs("children")){
        if(i==clip)continue;
        if(i<0 || src[i].type!="DmeFilmClip")throw std::runtime_error("Unsupported shot in the film track.");
        int tf=src[i].ref("timeFrame");
        qint64 t=int(src.num(tf,"start")),length=int(src.num(tf,"duration"));
        if(length<0 || (t<end && t+length>begin))
            throw std::runtime_error("The removed shot overlaps another shot. Use Delete without ripple.");
        if(t>=end){
            if(owners[tf]!=1 || placements[i]!=1)
                throw std::runtime_error("A later shot shares its timing with another clip. Use Delete without ripple.");
            t-=gap;out.setTick(src,tf,tf,"start",int(t));
        }
        limit=qMax(limit,t+length);
    }
    for(int group:movie.refs("trackGroups")){
        if(group<0){shorten=false;continue;}
        for(int lane:src[group].refs("tracks")){
            if(lane==track)continue;
            if(lane<0){shorten=false;continue;}
            for(int item:src[lane].refs("children")){
                int tf=item<0?-1:src[item].ref("timeFrame");
                if(tf<0 || !src[tf].find("duration")){shorten=false;continue;}
                limit=qMax(limit,qint64(moved.value(tf,int(src.num(tf,"start"))))+int(src.num(tf,"duration")));
            }
        }
    }
    for(int set:movie.refs("bookmarkSets"))if(set>=0)
        for(int mark:src[set].refs("bookmarks"))if(mark>=0)
            limit=qMax(limit,qint64(src.num(mark,"time"))+qMax(1,int(src.num(mark,"duration"))));
    if(shorten && limit>offset && limit<offset+duration){
        duration=int(limit-offset);
        out.setTick(src,movieTime,movieTime,"duration",duration);
    }
    return duration;
}
// encodeOverrides reads the active editor's shot keys and playback range.
// Project them onto the edited file only for the duration of the encode.
struct OverrideScope {
    QMap<QString,float> edits=s.edits;
    int first=s.playIn,stop=s.playEnd,count=s.count;
    ~OverrideScope(){s.edits.swap(edits);s.playIn=first;s.playEnd=stop;s.count=count;}
};
static QString adjustOverrides(const Clip &c,bool ripple,int duration){
    if(!c.lane){
        auto prefix=c.id+"/";
        auto it=s.edits.lowerBound(prefix);
        while(it!=s.edits.end() && it.key().startsWith(prefix))it=s.edits.erase(it);
    }
    if(ripple){
        int count=int(std::ceil(duration*s.fps/10000.));
        if(count<=0)return QObject::tr("The edited movie has no playable frames.");
        auto shift=[&](int f){return qBound(0,f-qBound(0,f-c.begin,c.end-c.begin),count);};
        s.playIn=shift(s.playIn);s.playEnd=s.playEnd==s.count?count:shift(s.playEnd);
        if(s.playIn>=s.playEnd){s.playIn=0;s.playEnd=count;}
        s.count=count;
    }
    return {};
}
}

static QString deleteClipData(QByteArray &data,const Clip &c,bool ripple,bool batch=false,bool black=false){
    using namespace SessionFile;
    try{
        // Baked shot values and the index-based QSO1 recovery payload must
        // be undone together before changing the element table.
        Loaded view;view.data=data;
        bool overrides=view.restore();
        if(view.data!=data && !overrides)return QObject::tr("The saved shot settings are stale.");
        QByteArray next;
        int duration=0;
        ripple=ripple && !c.lane;
        {
            dmx::Document src(dmx::Bytes(view.data.begin(),view.data.end()));
            if(auto a=src[0].find(overlayName))if(a->kind!=6 || !src.binary(*a).empty())
                return QObject::tr("Cannot update the session's shot settings.");
            int film=src[0].ref("activeClip"),track=-1,clip=-1;
            for(int i=0;i<int(src.nodes.size());++i){
                const auto &e=src[i];
                if(e.type=="DmeTrack" && clipGuid(e.guid.data())==c.trackId)track=i;
                if(e.type==(c.lane?"DmeSoundClip":"DmeFilmClip") && clipGuid(e.guid.data())==c.id)clip=i;
            }
            if(film<=0 || clip<=0 || track<=0 || clip==film)return QObject::tr("Could not locate the selected clip.");
            bool active=false;
            if(c.lane){
                int parent=-1,group=-1;
                for(int p:ClipDelete::soundParents(src,film))for(int g:src[p].refs("trackGroups")){
                    if(g<0 || !ClipDelete::contains(src[g].refs("tracks"),track))continue;
                    if(active)return QObject::tr("The selected sound track is shared by several groups or shots.");
                    active=true;parent=p;group=g;
                }
                if(active && parent!=film){
                    TrackOwners owners(src);
                    if(owners.placements[parent]!=1 || owners.placements[group]!=1 || owners.placements[track]!=1)
                        return QObject::tr("The selected sound belongs to a shared shot or track.");
                }
            }else{
                int g=src[film].ref("subClipTrackGroup");
                active=g>=0 && ClipDelete::contains(src[g].refs("tracks"),track);
            }
            auto items=src[track].find("children");
            if(!active || !items || items->kind!=15 || !items->strings.empty() ||
               std::count(items->refs.begin(),items->refs.end(),clip)!=1)
                return QObject::tr("The selected clip must occur once on a local movie track.");
            if(!c.lane){
                bool other=false;
                for(int r:items->refs)if(r>0 && r!=clip && src[r].type=="DmeFilmClip")other=true;
                if(!other && !black)return QObject::tr("Keep at least one shot on the film track.");
            }
            DmxWriter out;out.import(src,view.data);
            if(ripple){
                int tf=src[clip].ref("timeFrame");
                if(c.state.duration<=0 || src.num(tf,"start")!=c.state.start || src.num(tf,"duration")!=c.state.duration)
                    return QObject::tr("The selected shot's timing has changed.");
                duration=ClipDelete::rippleFilm(out,src,film,track,clip,c);
            }
            auto erased=ClipDelete::privateNodes(src,clip,track);
            if(black){
                int tf=src[clip].ref("timeFrame");
                TrackOwners refs(src);
                if(c.lane || ripple || tf<0 || c.state.duration<=0 ||
                   src.num(tf,"start")!=c.state.start || src.num(tf,"duration")!=c.state.duration ||
                   refs.placements[track]!=1 || refs.placements[src[film].ref("subClipTrackGroup")]!=1)
                    return QObject::tr("Select an unshared film track with unchanged shot timing.");
                int slug=appendBlackSlug(out,c.state.start,c.state.duration,QUuid::createUuid().toRfc4122());
                QByteArray children=word(int(items->count));
                for(int r:items->refs)children+=word(r==clip?slug:r);
                out.replaceField(src,track,"children",15,children);
                // Reparse to include the new nodes in reference renumbering.
                auto bytes=out.encode();
                dmx::Document changed(dmx::Bytes(bytes.begin(),bytes.end()));
                DmxWriter compact;compact.import(changed,bytes);
                compact.eraseElements(changed,erased);
                next=compact.encode();
            }else if(erased.contains(clip)){
                // eraseElements also filters the removed child from the track.
                out.eraseElements(src,erased);
            }else{
                // The clip itself is shared, for example with the clip bin.
                QByteArray children=word(int(items->count)-1);
                for(int r:items->refs)if(r!=clip)children+=word(r);
                out.replaceField(src,track,"children",15,children);
            }
            if(!black)next=out.encode();
        }
        if(batch || overrides){
            // A batch owns its outer scope and encodes only after all cuts.
            std::optional<ClipDelete::OverrideScope> saved;
            if(!batch)saved.emplace();
            auto error=ClipDelete::adjustOverrides(c,ripple,duration);
            if(!error.isEmpty())return error;
            if(!batch){
                int count=0;
                error=encodeOverrides(next,count,{});
                if(!error.isEmpty())return error;
            }
        }
        QString map,error=validate(next,map);
        if(!error.isEmpty())return error;
        data.swap(next);return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
// Order is chronological. Work backwards so the saved times of the
// remaining targets are still correct after a ripple.
static QString deleteClipBatch(QByteArray &after,const QList<int> &order,bool ripple,bool black=false){
    ClipDelete::OverrideScope saved;
    for(int i=int(order.size())-1;i>=0;--i){
        auto error=deleteClipData(after,s.clips[order[i]],ripple,true,black);
        if(!error.isEmpty())return error;
    }
    int count=0;
    return SessionFile::encodeOverrides(after,count,{});
}
