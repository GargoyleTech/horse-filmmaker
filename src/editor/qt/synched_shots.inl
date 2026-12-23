namespace SessionFile {
// Stock 0x184f40 works in the movie clock, without rounding to frames.
using ShotRuns=QVector<QPair<int,int>>;
static ShotRuns contiguousShots(ShotRuns shots){
    std::sort(shots.begin(),shots.end());
    ShotRuns runs;
    for(auto range:shots){
        if(range.second<=range.first)continue;
        if(!runs.isEmpty() && runs.last().second>=range.first)
            runs.last().second=qMax(runs.last().second,range.second);
        else runs<<range;
    }
    return runs;
}
static bool overlapsShots(const ShotRuns &runs,int start,int end){
    for(auto run:runs){
        if(run.first>=end)break;
        if(run.second>start)return true;
    }
    return false;
}
static QByteArray bladeSynchedShots(const QByteArray &before,const ShotRuns &runs,QStringList &selection){
    if(runs.isEmpty())return before;
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    const int film=src[0].ref("activeClip");
    if(film<0 || src[film].type!="DmeFilmClip")throw std::runtime_error("Missing active movie.");
    TrackOwners owners(src);
    DmxWriter out;out.import(src,before);
    QStringList chosen=selection;
    bool changed=false;
    for(int g:src[film].refs("trackGroups")){
        if(g<0 || g==src[film].ref("subClipTrackGroup"))continue;
        for(int t:src[g].refs("tracks")){
            if(t<0 || !src.num(t,"synched",1))continue;
            auto children=src[t].refs("children");
            QByteArray additions;
            for(int id:children){
                if(id<0)continue;
                int tf=src[id].ref("timeFrame");
                if(tf<0 || src[tf].type!="DmeTimeFrame")throw std::runtime_error("Missing synchronized clip clock.");
                int start=int(src.num(tf,"start")),duration=int(src.num(tf,"duration"));
                if(duration<0 || qint64(start)+duration>=INT_MAX)
                    throw std::runtime_error("Invalid synchronized clip range.");
                int end=start+duration;
                if(!overlapsShots(runs,start,end))continue;
                QVector<int> cuts;
                for(auto run:runs)for(int tick:{run.first,run.second})
                    if(start<tick && tick<end)cuts<<tick;
                QString original=clipGuid(src[id].guid.data());
                if(cuts.isEmpty()){if(!chosen.contains(original))chosen<<original;continue;}
                if(owners.placements[g]!=1 || owners.placements[t]!=1 ||
                   owners.placements[id]!=1 || owners.timing[tf]!=1)
                    throw std::runtime_error("A synchronized clip shares its placement or clock.");
                if(src[id].type=="DmeFilmClip")throw std::runtime_error("Cannot split a nested film track here.");
                if(overlapsShots(runs,start,cuts.first()) && !chosen.contains(original))chosen<<original;
                const int offset=int(src.num(tf,"offset"));
                // Split right to left before shortening the original. As in
                // CMovieDoc::SplitClip(false,false), only channels stay shared.
                for(int j=int(cuts.size())-1;j>=0;--j){
                    int cut=cuts[j],stop=j+1<cuts.size()?cuts[j+1]:end;
                    qint64 next=qint64(offset)+cut-start;
                    if(next<=-INT_MAX || next>=INT_MAX)throw std::runtime_error("Split offset is outside the supported range.");
                    int copy,clock;
                    if(src[id].type=="DmeChannelsClip"){
                        copy=out.duplicateNode(id);clock=out.duplicateNode(tf);
                        out.replaceFieldFrom(src,id,copy,"timeFrame",1,word(clock));
                    }else{
                        auto name=src[id].name;
                        auto remap=out.copyClip(src,id,t,QByteArray(name.data(),int(name.size())));
                        copy=remap.value(id,-1);clock=remap.value(tf,-1);
                        if(copy<0 || clock<0)throw std::runtime_error("Cannot copy the synchronized clip.");
                    }
                    out.replaceFieldFrom(src,tf,clock,"start",7,word(cut));
                    out.replaceFieldFrom(src,tf,clock,"duration",7,word(stop-cut));
                    out.replaceFieldFrom(src,tf,clock,"offset",7,word(int(next)));
                    additions+=word(copy);
                    if(overlapsShots(runs,cut,stop)){
                        auto guid=QUuid::createUuid().toRfc4122();
                        out.assignGuid(copy,guid);
                        chosen<<clipGuid(guid.constData());
                    }
                }
                out.replaceField(src,tf,"duration",7,word(cuts.first()-start));
            }
            if(!additions.isEmpty()){
                QByteArray list=word(int(children.size()+additions.size()/4));
                for(int child:children)list+=word(child);
                out.replaceField(src,t,"children",15,list+additions);changed=true;
            }
        }
    }
    selection=chosen;
    return changed?out.encode():before;
}
}
