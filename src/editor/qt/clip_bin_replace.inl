// FindNameCollisions, DropDataRefList_170ad0 and Replace Clips (0x180c00).
namespace ClipBin {
struct Match {
    QString source,target,name;
    bool timing;
    QStringList objects;
};
static QVector<Match> collisions(const dmx::Document &doc,const QStringList &ids,const QString &trackId){
    int film=doc[0].ref("activeClip"),parent=film;
    int track=ClipPaste::findTrack(doc,film,trackId,true,parent);
    QMap<QString,int> named;
    QSet<int> existing,used;
    for(int i:doc[track].refs("children"))if(i>=0){
        existing.insert(i);named[ClipPaste::name(doc[i]).toLower()]=i;
    }
    QVector<Match> matches;
    for(auto id:ids){
        int i=Transfer::find(doc,id);
        if(existing.contains(i))continue;
        auto name=ClipPaste::name(doc[i]);
        int old=named.value(name.toLower(),-1);
        if(old<0)return {};
        if(used.contains(old))throw std::runtime_error("More than one clip would replace the same shot.");
        used.insert(old);
        int a=doc[i].ref("timeFrame"),b=doc[old].ref("timeFrame");
        bool same=ClipPaste::tick(doc,a,"duration")==ClipPaste::tick(doc,b,"duration") &&
            doc.num(a,"offset")==doc.num(b,"offset") && doc.num(a,"scale",1)==doc.num(b,"scale",1);
        matches.append(Match{id,Transfer::guid(doc,old),name,same,{}});
    }
    return matches;
}
static QString replaceNamed(QByteArray &data,const QVector<Match> &matches,const QString &trackId,
                            bool keep,bool associated,int &placed,bool fromViewer=false){
    dmx::Document doc(dmx::Bytes(data.begin(),data.end()));
    int film=doc[0].ref("activeClip"),tf=doc[film].ref("timeFrame"),parent=film;
    int track=ClipPaste::findTrack(doc,film,trackId,true,parent);
    TrackOwners owners(doc);
    if(owners.placements[track]!=1 || owners.placements[doc[film].ref("subClipTrackGroup")]!=1 ||
       tf<0 || owners.timing[tf]!=1)return QObject::tr("The movie shares its track or timing.");
    QMap<int,int> incoming;
    QSet<int> bin;
    for(int i:doc[0].refs("clipBin"))bin.insert(i);
    for(auto &m:matches){
        int i=Transfer::find(doc,m.source),old=Transfer::find(doc,m.target);
        if(i<0 || old<0 || (!fromViewer && !bin.contains(i)) || i==film || doc[i].type!="DmeFilmClip" || owners.placements[i] || incoming.contains(old))
            return QObject::tr("Use an unplaced film clip for each replacement.");
        ClipPaste::graph(doc,film,i,fromViewer);
        incoming[old]=i;
    }
    auto rows=doc[track].refs("children");
    DmxWriter out;out.import(doc,data);
    QByteArray list=word(int(rows.size()));
    qint64 delta=0,prev=INT_MIN;
    QMap<qint64,qint64> shifts;
    int count=0;
    for(int old:rows){
        if(old<0 || doc[old].type!="DmeFilmClip" || owners.placements[old]!=1)
            return QObject::tr("Resolve shared or missing film placements first.");
        int i=incoming.value(old,old),a=doc[old].ref("timeFrame"),b=doc[i].ref("timeFrame");
        if(a<0 || b<0 || owners.timing[a]!=1 || owners.timing[b]!=1)
            return QObject::tr("This clip has missing or shared timing.");
        qint64 at=ClipPaste::tick(doc,a,"start"),start=at+delta,length=ClipPaste::tick(doc,a,"duration");
        qint64 span=keep?length:ClipPaste::tick(doc,b,"duration");
        if(at<prev || length<=0 || span<=0 || start<=INT_MIN || start+span>=INT_MAX)
            return QObject::tr("Invalid or overlapping film clip timing.");
        prev=at+length;
        if(i!=old){
            if(!count++)placed=int(start);
            if(keep){
                out.setTick(doc,b,b,"duration",int(length));
                out.replaceField(doc,b,"offset",7,word(int(doc.num(a,"offset"))));
                out.replaceField(doc,b,"scale",3,real(float(doc.num(a,"scale",1))));
            }
            out.setTick(doc,a,a,"duration",0);
        }
        if(i!=old || delta)out.setTick(doc,b,b,"start",int(start));
        list+=word(i);
        if(span!=length){delta+=span-length;shifts[prev]=delta;}
    }
    if(!count || count!=matches.size())return QObject::tr("The destination shots have changed.");
    out.replaceField(doc,track,"children",15,list);
    if(delta){
        auto duration=ClipPaste::tick(doc,tf,"duration"),offset=qint64(doc.num(tf,"offset"));
        double scale=doc.num(tf,"scale",1);
        if(!qIsFinite(scale) || scale<=0)return QObject::tr("Unsupported movie scale.");
        qint64 end=ClipPaste::media(offset+duration,scale)+delta;
        qint64 low=1,high=qint64(INT_MAX)-1-qMax(qint64(0),qMax(offset,qint64(doc.num(tf,"start"))));
        if(end<=ClipPaste::media(offset,scale) || end>=INT_MAX)return QObject::tr("Invalid movie length.");
        while(low<high){
            auto mid=low+(high-low)/2;
            if((scale==1?double(offset+mid):std::floor(float(offset+mid)*float(scale)+.5f))>=end)high=mid;
            else low=mid+1;
        }
        if(low>high || ClipPaste::media(offset+low,scale)<end)return QObject::tr("The replacement exceeds the movie time range.");
        out.setTick(doc,tf,tf,"duration",int(low));
    }
    if(associated && !shifts.isEmpty())owners.mapSynced(out,doc,film,[&](qint64 t,qint64){
        auto it=shifts.upperBound(t);return it==shifts.begin()?t:t+(--it).value();
    });
    data=out.encode();return {};
}
}
