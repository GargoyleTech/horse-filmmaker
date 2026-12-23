// Reparent the original sound, channel or effect elements. Writing the two child arrays in
// one structural edit keeps shared game sounds and arbitrary metadata intact.
namespace SoundTransfer {
struct Placement {
    ClipState state;
    float scale;
};
static bool placement(const Clip &clip,const QtClipRef &target,Placement &out){
    const auto &from=clip.ref;
    out={clip.state,from.scale};
    if(!clip.lane || !target.film || !from.film)return false;
    if(from.film==target.film)return true;
    if(!target.tick || !target.global || !from.global || from.parentScale<=0 || target.parentScale<=0)return false;
    // A shot track uses its own scaled media clock. Keep the movie interval
    // and source phase fixed, including the offset before the scale.
    int start=from.global(from.film,clip.state.start),end=from.global(from.film,clip.state.end());
    if(end<=start)return false;
    auto inside=[&](const QtClipRef &ref){
        if(!ref.ownerShot)return true;
        auto owner=soundOwner(ref);
        return owner && start>=owner->ref.global(owner->ref.film,owner->state.start) &&
            end<=owner->ref.global(owner->ref.film,owner->state.end());
    };
    if(!inside(from) || !inside(target))return false;
    int a=target.tick(target.film,start),b=target.tick(target.film,end);
    if(a<=-INT_MAX || b>=INT_MAX || b<=a || qint64(b)-a>=INT_MAX)return false;
    if(qAbs(qint64(target.global(target.film,a))-start)>1 || qAbs(qint64(target.global(target.film,b))-end)>1)return false;
    double ratio=double(target.parentScale)/from.parentScale;
    double offset=clip.state.offset*ratio;
    out.scale=float(from.scale/ratio);
    if(!qIsFinite(offset) || !qIsFinite(out.scale) || out.scale<=0 ||
       offset<=-INT_MAX+1 || offset+b-a>=INT_MAX-1)return false;
    out.state.start=a;out.state.duration=b-a;out.state.offset=qRound(offset);
    return true;
}
static QByteArray move(const QByteArray &data,const QString &from,const QString &to,
                       const QMap<QString,Placement> &placements,int kind=1){
    using namespace SessionFile;
    dmx::Document src(dmx::Bytes(data.begin(),data.end()));
    int source=Transfer::find(src,from),dest=Transfer::find(src,to);
    TrackOwners owners(src);
    if(source==dest || placements.isEmpty())throw std::runtime_error("Choose a different track.");
    for(int i:{source,dest})if(i<0 || src[i].type!="DmeTrack" || src.num(i,"clipType")!=kind || owners.placements[i]!=1)
        throw std::runtime_error("A track is missing, incompatible or shared by multiple groups.");
    DmxWriter doc;doc.import(src,data);
    QVector<int> keep,children;
    QMap<int,int> starts;
    auto append=[&](int index,int tick){children.append(index);starts[index]=tick;};
    for(int i:src[dest].refs("children")){
        if(i<0 || src[i].ref("timeFrame")<0)throw std::runtime_error("A destination clip has no time frame.");
        append(i,int(src.num(src[i].ref("timeFrame"),"start")));
    }
    int moved=0;
    for(int i:src[source].refs("children")){
        auto it=i<0?placements.cend():placements.constFind(Transfer::guid(src,i));
        if(it==placements.cend()){keep.append(i);continue;}
        const int tf=src[i].ref("timeFrame");
        if((kind==1 && src[i].type!="DmeSoundClip") || (kind==0 && src[i].type!="DmeChannelsClip") ||
           owners.placements[i]!=1 || tf<0 || src[tf].type!="DmeTimeFrame")
            throw std::runtime_error("A selected clip has missing or ambiguous track ownership.");
        auto &a=it->state;
        auto set=[&](const char *key,int tick){
            if(src.num(tf,key)==tick)return;
            if(owners.timing[tf]!=1)throw std::runtime_error("A selected clip shares its timing with another clip.");
            doc.replaceField(src,tf,key,7,word(tick));
        };
        set("start",a.start);set("duration",a.duration);set("offset",a.offset);
        if(float(src.num(tf,"scale",1))!=it->scale){
            if(owners.timing[tf]!=1)throw std::runtime_error("A selected clip shares its playback scale.");
            doc.replaceField(src,tf,"scale",3,real(it->scale));
        }
        append(i,a.start);++moved;
    }
    if(moved!=placements.size())throw std::runtime_error("The selected clips are no longer on the source track.");
    std::stable_sort(children.begin(),children.end(),[&](int a,int b){return starts.value(a)<starts.value(b);});
    auto refsFor=[](const QVector<int> &items){
        auto bytes=word(items.size());for(int id:items)bytes+=word(id);return bytes;
    };
    doc.replaceField(src,source,"children",15,refsFor(keep));
    doc.replaceField(src,dest,"children",15,refsFor(children));
    return doc.encode();
}
}

namespace SessionFile {
static QByteArray stretchSoundData(const QByteArray &data,const Clip &clip,const ClipState &after,float scale){
    dmx::Document src(dmx::Bytes(data.begin(),data.end()));
    int index=Transfer::find(src,clip.id),tf=src[index].ref("timeFrame");
    TrackOwners owners(src);
    if(src[index].type!="DmeSoundClip" || tf<0 || src[tf].type!="DmeTimeFrame" ||
       owners.placements[index]!=1 || owners.timing[tf]!=1 || !qIsFinite(scale) || scale<=0 || after.duration<=0)
        throw std::runtime_error("The sound has missing or shared timing and cannot be stretched independently.");
    DmxWriter doc;doc.import(src,data);
    doc.replaceField(src,tf,"start",7,word(after.start));
    doc.replaceField(src,tf,"duration",7,word(after.duration));
    doc.replaceField(src,tf,"offset",7,word(after.offset));
    doc.replaceField(src,tf,"scale",3,real(scale));
    return doc.encode();
}
}
