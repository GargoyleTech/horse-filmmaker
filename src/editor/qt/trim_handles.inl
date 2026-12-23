bool QtTrimLogLayer(const void*,int,int,void*,void (*)(void*,int,const void*,int,int));
namespace SessionFile {
namespace HandleTrim {
struct Samples {
    QByteArray times,values,curves;
    int count=0,width=0;
    static void send(void *context,int time,const void *data,int size,int curve){
        auto &s=*static_cast<Samples*>(context);
        s.times+=word(time);s.values.append(static_cast<const char*>(data),size);
        s.curves+=word(curve);s.width=size;++s.count;
    }
};
class Edit {
    const dmx::Document &src;
    TrackOwners owners;
    DmxWriter out;
    QSet<int> visited,effects,removedNodes;
    QMap<int,int> users,logUsers,layerUsers;
    QMap<int,QPair<int,int>> ranges;
    bool effectsEnabled,changed=false;
    int logMargin;
    static int tick(double n){
        if(!(n>-INT_MAX && n<INT_MAX))throw std::runtime_error("Trim range exceeds representable time.");
        return int(n);
    }
    struct Clock {
        int start,duration,offset;
        float scale;
        int scaled(qint64 t)const{return tick(std::floor(float(t)*scale+.5f));}
        int local(qint64 t)const{return scaled(t-start+offset);}
    };
    Clock clock(int id)const{
        int tf=src[id].ref("timeFrame");
        if(tf<0 || src[tf].type!="DmeTimeFrame")throw std::runtime_error("Missing trim clock.");
        Clock c{int(src.num(tf,"start")),int(src.num(tf,"duration")),int(src.num(tf,"offset")),float(src.num(tf,"scale",1))};
        if(c.duration<0 || !(c.scale>0 && qIsFinite(c.scale)))throw std::runtime_error("Invalid trim clock.");
        return c;
    }
    void unlink(int id,const char *key,const QSet<int> &drop){
        if(drop.isEmpty())return;
        QByteArray list;int n=0;
        for(int child:src[id].refs(key))if(!drop.contains(child)){list+=word(child);++n;}
        out.replaceField(src,id,key,15,word(n)+list);changed=true;
    }
    void sample(int layer,int lo,int hi){
        const auto &node=src[layer];
        auto times=node.find("times"),values=node.find("values"),curves=node.find("curvetypes"),packed=node.find("compressed");
        if(!times || !times->count)return;
        if(times->kind!=21 || (curves && curves->kind!=16) || (packed && packed->kind!=6))
            throw std::runtime_error("Unexpected log encoding.");
        if(src.number(*times,0)>=lo && src.number(*times,times->count-1)<=hi)return;
        int kind=values?values->kind:node.type=="DmeVector3LogLayer"?24:node.type=="DmeQuaternionLogLayer"?27:0;
        static const int widths[]={0,0,4,4,1,0,0,4,4,8,12,16,12,16,64};
        Samples s;
        if(kind<16 || kind>28 || !QtTrimLogLayer(node.guid.data(),lo,hi,&s,Samples::send) ||
           !s.count || s.count>int(times->count) || (kind!=19 && s.width!=widths[kind-14]))
            throw std::runtime_error("Cannot trim this animation layer. Disable Trim Log Data to keep its keys.");
        out.replaceField(src,layer,"times",21,word(s.count)+s.times);
        out.replaceField(src,layer,"values",kind,word(s.count)+s.values);
        if(curves && curves->count)out.replaceField(src,layer,"curvetypes",16,word(s.count)+s.curves);
        if(packed && !src.binary(*packed).empty())out.replaceField(src,layer,"compressed",6,word(0));
        changed=true;
    }
    void track(int t,int lo,int hi,int margin){
        if(t<0 || visited.contains(t))return;
        visited.insert(t);
        if(owners.placements[t]!=1)throw std::runtime_error("Cannot trim a shared track.");
        QSet<int> drop;
        for(int c:src[t].refs("children")){
            if(c<0)continue;
            auto child=clock(c);
            qint64 end=qint64(child.start)+child.duration;
            bool outside=child.start>hi || end<lo;
            bool channels=src[c].type=="DmeChannelsClip";
            if(channels && end<lo)for(int ch:src[c].refs("channels"))if(ch>=0 && users.value(ch)>1)outside=false;
            if(outside){
                drop.insert(c);removedNodes.insert(c);
                if(channels && effectsEnabled)for(int ch:src[c].refs("channels"))if(ch>=0){
                    int target=src[ch].ref("toElement");
                    if(target<0)continue;
                    auto type=src[target].type;
                    if(type=="DmeParticleSystem" || type=="DmeGameParticleSystem" || type=="DmeGameTempEnt")effects.insert(target);
                }
                continue;
            }
            if(owners.placements[c]!=1)continue;
            if(src[c].type=="DmeFilmClip")film(c,margin,-1,-1);
            if(channels && logMargin>=0){
                int m=child.scaled(logMargin);
                int a=qMax(child.local(lo),tick(qint64(child.scaled(child.offset))-m));
                int b=qMin(child.local(hi),tick(qint64(child.scaled(qint64(child.offset)+child.duration))+m));
                if(a>b)continue;
                for(int ch:src[c].refs("channels"))if(ch>=0 && users.value(ch)==1){
                    int log=src[ch].ref("log");
                    if(log<0 || logUsers.value(log)!=1)continue;
                    const auto &layers=src[log].refs("layers");
                    if(!layers.empty() && layers.back()>=0 && layerUsers.value(layers.back())==1)
                        ranges.insert(layers.back(),qMakePair(a,b));
                }
            }
        }
        unlink(t,"children",drop);
    }
    void film(int f,int handle,int group,int lane){
        if(owners.placements[f]>1)throw std::runtime_error("Cannot trim a shared shot.");
        auto parent=clock(f);
        int m=parent.scaled(handle);
        int a=tick(qint64(parent.scaled(parent.offset))-m);
        int b=tick(qint64(parent.scaled(qint64(parent.offset)+parent.duration))+m);
        auto visit=[&](int g){
            if(g<0 || (group>=0 && group!=g))return;
            if(owners.placements[g]!=1)throw std::runtime_error("Cannot trim a shared track group.");
            for(int t:src[g].refs("tracks"))if(t>=0 && (lane<0 || t==lane))track(t,a,b,m);
        };
        visit(src[f].ref("subClipTrackGroup"));
        for(int g:src[f].refs("trackGroups"))visit(g);
    }
public:
    Edit(const dmx::Document &doc,const QByteArray &before,bool removeEffects,int logs)
        :src(doc),owners(src),effectsEnabled(removeEffects),logMargin(logs){
        out.import(src,before);
        for(const auto &e:src.nodes){
            if(e.type=="DmeChannelsClip")for(int ch:e.refs("channels"))++users[ch];
            if(e.type=="DmeChannel")++logUsers[e.ref("log")];
            for(int layer:e.refs("layers"))++layerUsers[layer];
        }
    }
    QByteArray apply(const QByteArray &before,const QStringList &targets,int margin,QStringList &removed){
        QSet<QString> pending(targets.cbegin(),targets.cend());
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &node=src[i];if(node.type!="DmeFilmClip")continue;
            if(pending.remove(clipGuid(node.guid.data())))film(i,margin,-1,-1);
            auto scope=[&](int g){
                if(g<0 || pending.isEmpty())return;
                if(pending.remove(clipGuid(src[g].guid.data())))film(i,margin,g,-1);
                for(int t:src[g].refs("tracks"))if(t>=0 && pending.remove(clipGuid(src[t].guid.data())))film(i,margin,g,t);
            };
            scope(node.ref("subClipTrackGroup"));
            for(int g:node.refs("trackGroups"))scope(g);
        }
        if(!pending.isEmpty())throw std::runtime_error("Trim target is no longer available.");
        if(!effects.isEmpty()){
            for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeChannelsClip" && !removedNodes.contains(i))
                for(int ch:src[i].refs("channels"))if(ch>=0)effects.remove(src[ch].ref("toElement"));
            for(int i=0;i<int(src.nodes.size());++i)if(FrustumDelete::isDag(src[i].type)){
                QSet<int> drop;
                for(int child:src[i].refs("children"))if(effects.contains(child))drop.insert(child);
                unlink(i,"children",drop);
            }
        }
        for(auto it=ranges.cbegin();it!=ranges.cend();++it)sample(it.key(),it->first,it->second);
        for(int c:removedNodes)removed<<clipGuid(src[c].guid.data());
        return changed?out.encode():before;
    }
};
}
static QByteArray trimHandles(const QByteArray &before,const QStringList &targets,int handleTicks,
                              bool removeEffects,int logTicks,QStringList &removed){
    removed.clear();
    const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    return HandleTrim::Edit(src,before,removeEffects,logTicks).apply(before,targets,handleTicks,removed);
}
}
