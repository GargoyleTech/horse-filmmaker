// Clipboard data is a materialized source movie. Resolve both sides by
// GUID. Integer node indices and the string tables are file-local.
namespace ClipPaste {
using namespace SessionFile;
static qint64 tick(const dmx::Document &doc,int tf,const char *field){
    auto &e=doc[tf];auto a=e.find(field);
    if(e.type!="DmeTimeFrame" || !a || a->kind!=7)
        throw std::runtime_error("Cannot paste a clip with missing or unsupported timing.");
    return qint64(doc.number(*a));
}
static QString name(const dmx::Element &e){return QString::fromUtf8(e.name.data(),int(e.name.size()));}
static QVector<int> groups(const dmx::Document &doc,int film){
    QVector<int> ids;
    int picture=doc[film].ref("subClipTrackGroup");
    if(picture>=0)ids<<picture;
    for(int g:doc[film].refs("trackGroups"))if(g>=0 && !ids.contains(g))ids<<g;
    return ids;
}
static QSet<int> graph(const dmx::Document &src,int film,int clip,bool fromViewer=false){
    // A linked scene, camera, preset or sound can be shared. Copy it once.
    // A reference back to the session or to another timeline clip would
    // silently import a second movie or part of a different shot.
    QSet<int> outer;outer<<0<<film;
    bool found=false;
    // A whole shot includes its own tracks. When copying just a sound,
    // keep the owning shot, its track groups and adjacent clips outside.
    QVector<int> parents;parents<<film;
    if(src[clip].type=="DmeSoundClip")parents=ClipDelete::soundParents(src,film);
    for(int parent:parents)for(int g:groups(src,parent)){
        outer<<g;
        for(int t:src[g].refs("tracks"))if(t>=0){
            outer<<t;
            for(int c:src[t].refs("children"))if(c==clip)found=true;else if(c>=0)outer<<c;
        }
    }
    // Unplaced clips can also originate in the session bin. Keep all
    // existing ownership checks on the graph they bring into the track.
    if(!found && clip!=film)for(int id:src[0].refs("clipBin"))if(id==clip){found=true;break;}
    if(!found && !fromViewer)throw std::runtime_error("The copied clip is outside the source movie and bin.");
    QSet<int> nodes;
    QList<int> work;work<<clip;
    while(!work.isEmpty()){
        int i=work.takeLast();
        if(nodes.contains(i))continue;
        if(outer.contains(i) || (i!=clip && src[i].type=="DmeFilmClip"))
            throw std::runtime_error("This clip links back to its movie or to another shot.");
        nodes.insert(i);
        for(const auto &a:src[i].attrs)for(int r:a.refs){
            if(r==-2)throw std::runtime_error("Cannot paste a clip with external element links.");
            if(r>=0)work<<r;
        }
    }
    return nodes;
}
static int findTrack(const dmx::Document &dst,int film,const QString &id,bool picture,int &owner){
    int track=-1;
    QVector<int> parents;parents<<film;
    if(!picture)parents=ClipDelete::soundParents(dst,film);
    for(int parent:parents)for(int g:groups(dst,parent)){
        if((g==dst[parent].ref("subClipTrackGroup"))!=picture)continue;
        for(int t:dst[g].refs("tracks"))if(t>=0 && clipGuid(dst[t].guid.data())==id){
            if(track>=0 || dst[t].type!="DmeTrack" || dst.num(t,"clipType")!=(picture?3:1))
                throw std::runtime_error("The selected track cannot receive this clip.");
            track=t;owner=parent;
        }
    }
    if(track<0)throw std::runtime_error(picture?"Select the film track.":"Select a sound track.");
    return track;
}
// Media ticks use (parent time + offset) * scale. Round as DmeTime_t
// does and find the first safe movie end for a retimed destination.
static qint64 media(qint64 t,double scale){
    if(scale==1)return t;
    auto x=std::floor(float(t)*float(scale)+.5f);
    if(!qIsFinite(x) || x<=INT_MIN || x>=INT_MAX)
        throw std::runtime_error("The retimed movie exceeds the supported time range.");
    return qint64(x);
}
static int movieLength(const dmx::Document &dst,int movieTime,int at,qint64 span,bool picture,bool inShot){
    auto offset=qint64(dst.num(movieTime,"offset")),duration=tick(dst,movieTime,"duration");
    auto start=tick(dst,movieTime,"start");
    double scale=dst.num(movieTime,"scale",1);
    if(!qIsFinite(scale) || scale<=0 || duration<=0 || offset+duration>=INT_MAX)
        throw std::runtime_error("The destination movie has unsupported timing.");
    qint64 first=media(offset,scale),end=media(offset+duration,scale);
    if(at<first || at>end || at+span>=INT_MAX)
        throw std::runtime_error(inShot?"Place the playhead within the destination shot.":"Place the playhead within the movie.");
    if(!picture){
        if(at+span>end)throw std::runtime_error(inShot?"The sound does not fit before the end of the shot.":"The sound does not fit before the end of the movie.");
        return int(duration);
    }
    qint64 next=duration+span;
    if(scale!=1){
        // Very small scales map whole stretches of parent ticks to one
        // media tick. Bound the search even for such imported time frames.
        qint64 low=duration+1,high=qint64(INT_MAX)-1-qMax(qint64(0),qMax(start,offset));
        while(low<high){
            qint64 mid=low+(high-low)/2;
            if(std::floor(float(offset+mid)*float(scale)+.5f)>=double(end+span))high=mid;
            else low=mid+1;
        }
        next=low;
        if(media(offset+next,scale)<end+span)throw std::runtime_error("The pasted shot would make the movie too long.");
    }
    if(next>=INT_MAX || offset+next>=INT_MAX || start+next>=INT_MAX || end+span>=INT_MAX)
        throw std::runtime_error("The pasted shot would make the movie too long.");
    return int(next);
}
static QString distinctName(const QString &original,const QSet<QString> &names){
    if(!names.contains(original.toLower()))return original;
    int end=original.size();
    while(end>0 && original.at(end-1).isDigit())--end;
    QString stem=original.left(end);
    int width=original.size()-end;
    qint64 highest=0;
    for(auto &n:names)if(n.startsWith(stem,Qt::CaseInsensitive)){
        auto digits=n.mid(end);
        bool ok=false;
        qint64 v=digits.toLongLong(&ok);
        if(ok && v>highest && v<INT_MAX)highest=v;
    }
    QString label;
    do{label=stem+QString::number(++highest).rightJustified(width,'0');}while(names.contains(label.toLower()));
    return label;
}
} // namespace ClipPaste

static QString pasteClipData(QByteArray &dest,const QString &trackId,int at,const QByteArray &source,
                             const QString &clipId,QMap<int,int> &copies,int reserve=0){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(source.begin(),source.end()));
        dmx::Document dst(dmx::Bytes(dest.begin(),dest.end()));
        int original=src[0].ref("activeClip"),film=dst[0].ref("activeClip"),clip=-1;
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &e=src[i];
            if((e.type=="DmeFilmClip" || e.type=="DmeSoundClip") && clipGuid(e.guid.data())==clipId){
                if(clip>=0)return QObject::tr("The copied clip has a duplicate ID.");
                clip=i;
            }
        }
        if(clip<=0 || clip==original || original<=0 || film<=0)return QObject::tr("Cannot find the copied clip in the session.");
        bool picture=src[clip].type=="DmeFilmClip";
        int owner=film;
        int track=ClipPaste::findTrack(dst,film,trackId,picture,owner);
        int time=src[clip].ref("timeFrame"),movieTime=dst[owner].ref("timeFrame");
        auto span=ClipPaste::tick(src,time,"duration");
        ClipPaste::tick(src,time,"start");
        if(span<=0 || span>=INT_MAX)return QObject::tr("The copied clip has invalid duration.");
        // Reserve a noncontiguous selection's gap when shifting later
        // shots and synced sounds. The copied clip keeps its own duration.
        if(picture && reserve){
            if(reserve<span)return QObject::tr("The selected shots overlap.");
            span=reserve;
        }
        int length=ClipPaste::movieLength(dst,movieTime,at,span,picture,owner!=film);
        TrackOwners owners(dst);
        auto &timing=owners.timing;
        auto &placements=owners.placements;
        if(placements[track]!=1 || (picture && timing[movieTime]!=1) || (owner!=film && placements[owner]!=1))
            return QObject::tr("This track or movie timing is shared.");
        for(int group:ClipPaste::groups(dst,owner))if(placements[group]!=1 &&
            ClipDelete::contains(dst[group].refs("tracks"),track))
            return QObject::tr("The destination track group is shared by several movies.");
        DmxWriter out;out.import(dst,dest);
        QVector<int> order;int insert=-1;
        QSet<QString> names;
        qint64 previous=INT_MIN;
        for(int c:dst[track].refs("children")){
            if(c<0 || dst[c].type!=src[clip].type)return QObject::tr("The target track contains unsupported clips.");
            int tf=dst[c].ref("timeFrame");
            auto start=ClipPaste::tick(dst,tf,"start"),duration=ClipPaste::tick(dst,tf,"duration");
            if(duration<=0 || start+duration>=INT_MAX)return QObject::tr("Invalid clip timing on the destination track.");
            if(picture){
                if(start<previous)return QObject::tr("Resolve overlapping or unordered shots before pasting.");
                if(start<at && at<start+duration)return QObject::tr("Paste at a shot boundary or in a gap. Blade the shot first to insert inside it.");
                if(start>=at){
                    if(timing[tf]!=1 || placements[c]!=1)return QObject::tr("A later shot has shared timing.");
                    if(start+duration+span>=INT_MAX)return QObject::tr("A later shot would exceed the session time limit.");
                    out.setTick(dst,tf,tf,"start",int(start+span));
                }
                previous=start+duration;
                names.insert(ClipPaste::name(dst[c]).toLower());
            }else if(start<at+span && at<start+duration)
                return QObject::tr("This sound would overlap another clip. Choose a free range or another track.");
            if(start>=at && insert<0)insert=order.size();
            order<<c;
        }
        auto nodes=ClipPaste::graph(src,original,clip);
        for(int i:nodes)if(i!=clip && src[i].ref("timeFrame")==time)
            return QObject::tr("A nested clip shares its timing with the copied clip.");
        QMap<int,QByteArray> renamed;
        if(picture){
            auto originalName=ClipPaste::name(src[clip]);
            auto label=ClipPaste::distinctName(originalName,names);
            owners.shiftSynced(out,dst,film,at,span);
            if(label!=originalName)renamed.insert(clip,label.toUtf8());
        }
        auto mapping=copyElements(out,src,source,nodes,renamed);
        if(!mapping.contains(clip) || !mapping.contains(time))return QObject::tr("Incomplete clip copy.");
        // Only the outer clip moves. Offset, time scale and nested channel
        // timestamps retain the same source-media coordinates.
        out.setTick(src,time,mapping.value(time),"start",at);
        order.insert(insert<0?order.size():insert,mapping.value(clip));
        QByteArray children=word(order.size());for(int id:order)children+=word(id);
        out.replaceField(dst,track,"children",15,children);
        if(picture)out.setTick(dst,movieTime,movieTime,"duration",length);
        auto result=out.encode();
        dest.swap(result);copies.swap(mapping);return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
