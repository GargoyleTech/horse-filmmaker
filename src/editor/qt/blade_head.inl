namespace SessionFile {
// A plain channel split shares its channels. A baked split must move the
// right-side keys without retiming the left side or duplicating DAG targets.
static void isolateBladeKeys(DmxWriter &out,const dmx::Document &src,int source,int copy){
    QMap<int,int> copies;
    auto clone=[&](int i){
        if(i<0)throw std::runtime_error("Cannot bake unresolved channels.");
        if(!copies.contains(i))copies[i]=out.duplicateNode(i);
        return copies.value(i);
    };
    auto array=[&](int id,int target,const char *key){
        auto refs=src[id].refs(key);
        QByteArray list=word(int(refs.size()));
        for(int c:refs)list+=word(clone(c));
        out.replaceFieldFrom(src,id,target,key,15,list);
    };
    auto link=[&](int id,const char *key){
        int child=src[id].ref(key);
        if(child!=-1)out.replaceFieldFrom(src,id,clone(id),key,1,word(clone(child)));
        return child;
    };
    array(source,copy,"channels");
    QSet<int> logs;
    for(int c:src[source].refs("channels")){
        logs.insert(link(c,"log"));
        int graph=link(c,"graphCurve");
        if(graph>=0)logs.insert(link(graph,"editLog"));
    }
    for(int log:logs)if(log>=0)array(log,clone(log),"layers");
}

// CMovieDoc::SplitSelectedClips. All cuts use the original parent clocks.
// Append non-film pieces after existing siblings as CDmeTrack::AddClip does.
static QByteArray bladeAtTicks(const QByteArray &before,const QMap<QString,int> &cuts,bool bake,
                                QMap<int,int> &filmCopies,QMap<QString,QString> &created){
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    TrackOwners owners(src);
    DmxWriter out;out.import(src,before);
    filmCopies.clear();created.clear();
    for(int t=0;t<int(src.nodes.size());++t){
        if(src[t].type!="DmeTrack")continue;
        auto children=src[t].refs("children");
        QByteArray extra;
        for(int id:children){
            if(id<0)continue;
            auto key=clipGuid(src[id].guid.data());
            if(!cuts.contains(key))continue;
            int tf=src[id].ref("timeFrame");
            if(tf<0 || src[tf].type!="DmeTimeFrame" || owners.timing[tf]!=1 ||
               owners.placements[id]!=1 || owners.placements[t]!=1 || created.contains(key))
                throw std::runtime_error("Cannot blade a shared or missing clip clock or track.");
            int start=int(src.num(tf,"start")),length=int(src.num(tf,"duration")),cut=cuts.value(key);
            qint64 delta=qint64(cut)-start;
            if(delta<=0 || delta>=length)continue;
            qint64 next=qint64(src.num(tf,"offset"))+delta;
            if(next>=INT_MAX || next<=-INT_MAX || qint64(start)+length>=INT_MAX)
                throw std::runtime_error("The split exceeds the supported time range.");
            bool film=src[id].type=="DmeFilmClip";
            int copy,clock;
            if(src[id].type=="DmeChannelsClip"){
                copy=out.duplicateNode(id);clock=out.duplicateNode(tf);
                out.replaceFieldFrom(src,id,copy,"timeFrame",1,word(clock));
                if(bake && next)isolateBladeKeys(out,src,id,copy);
            }else{
                QByteArray name(src[id].name.data(),int(src[id].name.size()));
                QSet<int> sounds;
                if(film){
                    if(!filmCopies.isEmpty())throw std::runtime_error("More than one picture crosses this cut.");
                    QSet<QString> names;
                    for(int c:children)if(c>=0)names.insert(QString::fromUtf8(src[c].name.data(),src[c].name.size()).toLower());
                    int n=1;do{name="shot"+QByteArray::number(n++);}while(names.contains(QString::fromUtf8(name)));
                    for(int g:src[id].refs("trackGroups"))if(g>=0)
                        for(int lane:src[g].refs("tracks"))if(lane>=0)
                            for(int c:src[lane].refs("children"))if(c>=0 && owners.placements[c]==1 && src[c].type=="DmeSoundClip")
                                sounds.insert(c);
                }
                auto map=out.copyClip(src,id,t,name,sounds);
                copy=map.value(id,-1);clock=map.value(tf,-1);
                if(copy<0 || clock<0)throw std::runtime_error("Incomplete clip copy.");
                if(film){
                    filmCopies=map;
                    if(src.num(id,"fadeIn"))out.replaceFieldFrom(src,id,copy,"fadeIn",7,word(0));
                    if(src.num(id,"fadeOut"))out.replaceField(src,id,"fadeOut",7,word(0));
                }
            }
            out.replaceField(src,tf,"duration",7,word(int(delta)));
            out.replaceFieldFrom(src,tf,clock,"start",7,word(cut));
            out.replaceFieldFrom(src,tf,clock,"duration",7,word(length-int(delta)));
            out.replaceFieldFrom(src,tf,clock,"offset",7,word(int(next)));
            auto guid=QUuid::createUuid().toRfc4122();out.assignGuid(copy,guid);
            created[key]=clipGuid(guid.constData());
            if(film)out.insertAfter(src,t,id,copy);
            else extra+=word(copy);
        }
        if(!extra.isEmpty()){
            QByteArray list=word(int(children.size()+extra.size()/4));
            for(int id:children)list+=word(id);
            out.replaceField(src,t,"children",15,list+extra);
        }
    }
    return created.isEmpty()?before:out.encode();
}
}
