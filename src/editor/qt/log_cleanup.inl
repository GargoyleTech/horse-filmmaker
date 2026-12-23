bool QtCleanLogLayer(const void*,double,double,void*,void (*)(void*,int,const void*,int,int));
namespace SessionFile {
namespace LogCleanup {
struct Grid {
    double interval,origin;
};
class Writer {
    const dmx::Document &src;
    DmxWriter out;
    QSet<QString> targets;
    QSet<int> parents;
    QMap<int,Grid> grids;
    bool resampling;
    bool selected(int id)const{return id>=0 && targets.contains(clipGuid(src[id].guid.data()));}
    // 0x182350 maps movie zero through the ancestor stack in integral
    // ticks. 0x3f6b40 then accumulates seconds within the chosen subtree.
    Grid child(Grid grid,int id,bool ancestor)const{
        if(!resampling)return grid;
        int tf=src[id].ref("timeFrame");
        if(tf<0)return grid;
        double scale=src.num(tf,"scale",1),start=src.num(tf,"start"),offset=src.num(tf,"offset");
        if(!(scale>0 && qIsFinite(scale)))throw std::runtime_error("Invalid clip scale for log sampling.");
        if(ancestor){
            double tick=std::floor(float(qRound64(grid.origin*10000.)-start+offset)*float(scale)+.5f);
            if(!(tick>-INT_MAX && tick<INT_MAX))throw std::runtime_error("Animation clock out of range.");
            grid.origin=float(tick)*.0001f;
        }else grid.origin=(grid.origin-float(start)*.0001f+float(offset)*.0001f)*scale;
        grid.interval*=scale;
        return grid;
    }
    void channels(int c,Grid grid){
        grid=child(grid,c,false);
        for(int ch:src[c].refs("channels")){
            if(ch<0)continue;
            int log=src[ch].ref("log");if(log<0)continue;
            const auto &layers=src[log].refs("layers");
            for(int j=resampling?0:int(layers.size())-1;j>=0 && j<int(layers.size());++j){
                int id=layers[j];if(id<0)continue;
                auto previous=grids.constFind(id);
                if(previous!=grids.cend()){
                    if(resampling && (qAbs(previous->interval-grid.interval)>1e-9 ||
                       qAbs(std::remainder(previous->origin-grid.origin,grid.interval))>.00005))
                        throw std::runtime_error("A shared animation layer has incompatible sample grids.");
                    continue;
                }
                grids.insert(id,grid);
            }
        }
    }
    void film(int id,Grid grid,bool inherited){
        if(parents.contains(id) || parents.size()>256)throw std::runtime_error("Invalid nested film hierarchy.");
        parents.insert(id);
        bool active=inherited || selected(id);
        grid=child(grid,id,!active);
        int picture=src[id].ref("subClipTrackGroup");
        if(picture>=0)for(int track:src[picture].refs("tracks"))if(track>=0)
            for(int sub:src[track].refs("children"))if(sub>=0 && src[sub].type=="DmeFilmClip")
                film(sub,grid,resampling && active);
        for(int g:src[id].refs("trackGroups"))if(g>=0 && g!=picture){
            bool group=active || selected(g);
            for(int t:src[g].refs("tracks"))if(t>=0 && src.num(t,"clipType")==0){
                bool track=group || selected(t);
                for(int c:src[t].refs("children"))if(c>=0 && src[c].type=="DmeChannelsClip" && (track || selected(c)))
                    channels(c,grid);
            }
        }
        parents.remove(id);
    }
public:
    Writer(const dmx::Document &doc,const QByteArray &bytes,const QStringList &ids,double seconds)
        :src(doc),targets(ids.cbegin(),ids.cend()),resampling(seconds>0){
        int root=src[0].ref("activeClip");
        if(root<0 || src[root].type!="DmeFilmClip")throw std::runtime_error("Missing active movie.");
        film(root,{seconds,0},false);out.import(src,bytes);
    }
    QByteArray apply(const QByteArray &before,int &oldKeys,int &newKeys){
        bool changed=false;
        oldKeys=newKeys=0;
        for(auto it=grids.cbegin();it!=grids.cend();++it){
            int id=it.key();const auto &node=src[id];
            auto times=node.find("times"),values=node.find("values"),types=node.find("curvetypes"),packed=node.find("compressed");
            if(!times || !times->count || (!resampling && times->count<=2))continue;
            int kind=values?values->kind:node.type=="DmeVector3LogLayer"?24:node.type=="DmeQuaternionLogLayer"?27:0;
            static const int widths[]={0,0,4,4,1,0,0,4,4,8,12,16,12,16,64};
            if(kind<16 || kind>28 || kind==20 || times->kind!=21 ||
               (types && types->kind!=16) || (packed && packed->kind!=6))
                throw std::runtime_error("Unsupported animation layer encoding.");
            HandleTrim::Samples s;
            if(!QtCleanLogLayer(node.guid.data(),it->interval,it->origin,&s,HandleTrim::Samples::send) ||
               !s.count || (!resampling && s.count>int(times->count)) || (kind!=19 && s.width!=widths[kind-14]))
                throw std::runtime_error("Cannot evaluate a selected animation layer. Check the sample rate and layer data.");
            oldKeys+=int(times->count);newKeys+=s.count;
            if(!resampling && s.count==int(times->count))continue;
            out.replaceField(src,id,"times",21,word(s.count)+s.times);
            out.replaceField(src,id,"values",kind,word(s.count)+s.values);
            if(types && types->count)out.replaceField(src,id,"curvetypes",16,word(s.count)+s.curves);
            if(packed && !src.binary(*packed).empty())out.replaceField(src,id,"compressed",6,word(0));
            changed=true;
        }
        return changed?out.encode():before;
    }
};
}
static QByteArray cleanClipLogs(const QByteArray &before,const QStringList &targets,double seconds,int &oldKeys,int &newKeys){
    const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    return LogCleanup::Writer(src,before,targets,seconds).apply(before,oldKeys,newKeys);
}
}
