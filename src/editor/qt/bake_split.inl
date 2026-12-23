// CMovieDoc::SplitClip (0x2ad3f0) calls BakeTimeOffset(false) on the
// new shot only. With no split, apply the same operation to the selected
// clip. Stock 4c0140, 4c0790 and 4c0880 subtract the scaled media
// offset from direct child starts, channel samples and film bookmarks.
static QString bakeSplit(QByteArray &data,const Clip &c,const QMap<int,int> &duplicates){
    if(c.lane && !duplicates.isEmpty())return QObject::tr("Split baking requires a picture clip.");
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int original=-1,track=-1;
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &node=src[i];
            if(clipGuid(node.guid.data())==c.id)original=i;
            if(node.type=="DmeTrack" && clipGuid(node.guid.data())==c.trackId)track=i;
        }
        const bool split=!duplicates.isEmpty();
        int shot=split?duplicates.value(original,-1):original;
        if(original<0 || shot<0 || track<0 || (split && shot==original))
            return QObject::tr("Could not find the clip to bake.");
        const auto type=src[shot].type;
        if(type=="DmeSoundClip")return {};
        if(type!="DmeFilmClip" && type!="DmeChannelsClip" &&
           (type.size()<6 || type.substr(type.size()-6)!="FXClip"))
            return QObject::tr("Unknown clip type for time offset baking.");
        auto tick=[&](int node,const char *key){
            auto a=src[node].find(key);
            if(!a && strcmp(key,"duration"))return 0;
            if(!a || a->kind!=7)throw std::runtime_error("Missing or unsupported clip time.");
            return int(src.number(*a));
        };
        int tf=src[shot].ref("timeFrame");
        if(tf<0 || src[tf].type!="DmeTimeFrame" ||
           (split && duplicates.value(src[original].ref("timeFrame"),-1)!=tf))
            return QObject::tr("The shot has no independent time frame.");
        const int offset=tick(tf,"offset");
        const qint64 delta=qint64(tick(tf,"start"))-c.state.start;
        if((split?delta<=0:delta!=0) || delta>=c.state.duration ||
           qint64(c.state.offset)+delta!=offset || tick(tf,"duration")!=c.state.duration-delta)
            return QObject::tr("The shot timing changed before the offset could be baked.");
        if(!offset)return {};
        const float scale=float(src.num(tf,"scale",1.));
        double media=std::floor(float(offset)*scale+.5f);
        if(!(scale>0 && media>-INT_MAX && media<INT_MAX) || src.num(shot,"useAviFile")!=0)
            return QObject::tr("Cannot bake an invalid clock or cached video clip.");
        SessionFile::DmxWriter out;out.import(src,data);

        // Retain disk indices and GUIDs for encodeOverrides. Record the
        // owning edge of each timing object and reject shared timelines.
        QMap<int,int> parent;
        parent.insert(shot,track);
        auto own=[&](int owner,int child,dmx::View type){
            if(child<0 || (!type.empty() && src[child].type!=type))
                throw std::runtime_error("Invalid or unresolved timing reference.");
            if(parent.contains(child) && parent.value(child)!=owner)
                throw std::runtime_error("Cannot bake a shared timing object.");
            parent.insert(child,owner);
        };
        own(shot,tf,"DmeTimeFrame");
        auto refs=[&](int node,const char *key)->const std::vector<dmx::Id>&{
            auto field=src[node].find(key);
            if(field && (field->kind!=15 || !field->strings.empty()))
                throw std::runtime_error("Unsupported track or bookmark references.");
            return src[node].refs(key);
        };
        const auto &children=refs(track,"children");
        if(std::count(children.begin(),children.end(),shot)!=1)
            return QObject::tr("The shot must belong to exactly one position on its film track.");
        auto shift=[&](int node,const char *key){
            qint64 value=qint64(tick(node,key))-qint64(media);
            qint64 length=src[node].find("duration")?tick(node,"duration"):0;
            if(value<=INT_MIN || value>=INT_MAX || length<0 || value+length>INT_MAX)
                throw std::runtime_error("Baking would move a child clip or bookmark outside the time range.");
            out.replaceField(src,node,key,7,SessionFile::word(int(value)));
        };
        out.replaceField(src,tf,"offset",7,SessionFile::word(0));
        if(type=="DmeChannelsClip"){
            QSet<int> logs,layers;
            auto shiftArray=[&](int id,const char *name){
                auto a=src[id].find(name);
                if(!a)return;
                if(a->kind!=21)throw std::runtime_error("Unsupported animation time array.");
                QByteArray values=SessionFile::word(int(a->count));
                for(size_t i=0;i<a->count;++i){
                    qint64 moved=qint64(src.number(*a,i))-qint64(media);
                    if(moved<=-INT_MAX || moved>=INT_MAX)throw std::runtime_error("Baked animation exceeds the session time limit.");
                    values+=SessionFile::word(int(moved));
                }
                out.replaceField(src,id,name,21,values);
            };
            auto shiftLog=[&](int owner,const char *key){
                int log=src[owner].ref(key);
                if(log==-1)return;
                own(owner,log,{});
                if(logs.contains(log))return;
                logs.insert(log);
                for(int layer:refs(log,"layers")){
                    own(log,layer,{});
                    if(layers.contains(layer))continue;
                    layers.insert(layer);shiftArray(layer,"times");
                }
            };
            for(int channel:refs(shot,"channels")){
                own(shot,channel,"DmeChannel");shiftLog(channel,"log");
                int graph=src[channel].ref("graphCurve");
                if(graph==-1)continue;
                own(channel,graph,"DmeGraphEditorCurve");
                shiftLog(graph,"editLog");
                for(auto key:{"keysTime_0","keysTime_1","keysTime_2"})shiftArray(graph,key);
            }
        }
        for(int set:refs(shot,"bookmarkSets")){
            own(shot,set,"DmeBookmarkSet");
            for(int mark:refs(set,"bookmarks")){
                own(set,mark,"DmeBookmark");
                shift(mark,"time");
            }
        }
        QSet<int> groups;
        for(int group:refs(shot,"trackGroups"))groups.insert(group);
        int filmGroup=src[shot].ref("subClipTrackGroup");
        if(filmGroup!=-1)groups.insert(filmGroup);
        for(int group:groups){
            own(shot,group,"DmeTrackGroup");
            for(int lane:refs(group,"tracks")){
                own(group,lane,"DmeTrack");
                for(int child:refs(lane,"children")){
                    own(lane,child,{});
                    int childTime=src[child].ref("timeFrame");
                    own(child,childTime,"DmeTimeFrame");
                    shift(childTime,"start");
                }
            }
        }
        // Animation sets and controls may also refer to channels. Only
        // structural timing edges make another clip depend on this bake.
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &n=src[i];
            for(const auto &a:n.attrs){
                if(a.refs.empty())continue;
                if(!(a.name=="channels" && n.type=="DmeChannelsClip") &&
                   !(a.name=="log" && n.type=="DmeChannel") && a.name!="layers" &&
                   a.name!="graphCurve" && a.name!="editLog" && a.name!="timeFrame" && a.name!="trackGroups" && a.name!="subClipTrackGroup" &&
                   a.name!="bookmarkSets" && !(a.name=="tracks" && n.type=="DmeTrackGroup") &&
                   !(a.name=="children" && n.type=="DmeTrack") &&
                   !(a.name=="bookmarks" && n.type=="DmeBookmarkSet"))continue;
                for(int child:a.refs)if(parent.contains(child) && parent.value(child)!=i)
                    return QObject::tr("Another clip shares the track, time frame or bookmarks. Cannot bake safely.");
            }
        }
        data=out.encode();
        return {};
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}
