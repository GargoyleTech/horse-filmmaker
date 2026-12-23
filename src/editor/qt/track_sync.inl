namespace SessionFile {
struct TrackOwners {
    QVector<int> timing,placements;
    explicit TrackOwners(const dmx::Document &dst){
        timing.fill(0,int(dst.nodes.size()));
        placements.fill(0,int(dst.nodes.size()));
        for(const auto &node:dst.nodes){
            int tf=node.ref("timeFrame");if(tf>=0)++timing[tf];
            if(node.type=="DmeTrack")for(int c:node.refs("children"))if(c>=0)++placements[c];
            if(node.type=="DmeFilmClip"){
                int group=node.ref("subClipTrackGroup");if(group>=0)++placements[group];
                for(int g:node.refs("trackGroups"))if(g>=0 && g!=group)++placements[g];
            }
            if(node.type=="DmeTrackGroup")for(int t:node.refs("tracks"))if(t>=0)++placements[t];
        }
    }
    // Only the sync flag matters. Hidden and collapsed rows participate,
    // and nested tracks already inherit the enclosing shot's clock.
    template<class MapStart>
    QMap<int,int> mapSynced(DmxWriter &out,const dmx::Document &dst,int film,MapStart mapStart)const{
        QMap<int,int> moved;
        for(int g:dst[film].refs("trackGroups")){
            if(g<0 || g==dst[film].ref("subClipTrackGroup"))continue;
            for(int t:dst[g].refs("tracks")){
                if(t<0 || dst[t].type!="DmeTrack" || !dst.num(t,"synched",1))continue;
                for(int c:dst[t].refs("children")){
                    if(c<0)continue;
                    int tf=dst[c].ref("timeFrame");
                    if(tf<0 || dst[tf].type!="DmeTimeFrame" || !dst[tf].find("duration") ||
                       dst[tf].find("duration")->kind!=7 || (dst[tf].find("start") && dst[tf].find("start")->kind!=7))
                        throw std::runtime_error("A synchronized clip has unsupported timing.");
                    qint64 start=qint64(dst.num(tf,"start")),length=qint64(dst.num(tf,"duration"));
                    qint64 target=mapStart(start,length);
                    if(target==start)continue;
                    if(placements[g]!=1 || placements[t]!=1 || placements[c]!=1 || timing[tf]!=1)
                        throw std::runtime_error("A synchronized clip shares its timing or track with another clip.");
                    if(length<0 || target>=INT_MAX || target<=-INT_MAX || target+length>=INT_MAX)
                        throw std::runtime_error("A synchronized clip would exceed the time limit.");
                    moved[tf]=int(target);
                    out.replaceField(dst,tf,"start",7,word(int(target)));
                }
            }
        }
        return moved;
    }
    // Clips already playing across an insertion retain their original start.
    QMap<int,int> shiftSynced(DmxWriter &out,const dmx::Document &dst,int film,qint64 at,qint64 span)const{
        return mapSynced(out,dst,film,[=](qint64 start,qint64){return start<at?start:start+span;});
    }
};
}
