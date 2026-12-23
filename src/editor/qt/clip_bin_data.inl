// Session-root references are independent of DmeTrack.children.
// CMovieDoc::AddClipsToClipBin, AddFilmClipToClipBin and RemoveClipFromClipBin.
namespace ClipBin {
using namespace SessionFile;
struct Item {
    QString id,name,type,camera;
    int ticks=0;
    bool active=false;
};
enum Operation {Create,Link,Remove};
static QVector<Item> read(const QByteArray &bytes){
    dmx::Document doc(dmx::Bytes(bytes.begin(),bytes.end()));
    QVector<Item> result;
    const auto active=doc[0].ref("activeClip");
    auto bin=doc[0].find("clipBin");
    if(!bin)return result;
    if(bin->kind!=15)throw std::runtime_error("The clip bin is not an element array.");
    for(int i:bin->refs){
        if(i<0)continue;
        const auto &node=doc[i];
        int camera=node.ref("camera"),clock=node.ref("timeFrame");
        result.append(Item{Transfer::guid(doc,i),ClipPaste::name(node),
            QString::fromUtf8(node.type.data(),int(node.type.size())),camera<0?QString():ClipPaste::name(doc[camera]),
            clock<0?0:int(doc.num(clock,"duration")),i==active});
    }
    return result;
}
static int dag(DmxWriter &out,const QByteArray &name,int child){
    int id=out.add("DmeDag",name),origin=out.add("DmeTransform",name);
    out.set(id,"children",15,refs({child}));out.set(id,"visible",4,flag(true));
    out.set(id,"transform",1,word(origin));out.set(id,"shape",1,word(-1));
    out.set(origin,"position",10,real(0)+real(0)+real(0));
    out.set(origin,"orientation",13,real(0)+real(0)+real(0)+real(1));
    return id;
}
static int create(DmxWriter &out,const QSet<QString> &names,QStringList &selected){
    // AddFilmClipToClipBin: MakeElementNameUnique("clip") over the bin.
    // The prefix match is case-insensitive; the bare name counts as 1 and a
    // suffix as its atoi value, so "clip" is followed by "clip2", then by
    // one past the highest suffix. Gaps are not reused.
    qint64 next=0;
    for(const auto &n:names){
        qint64 index=-1;
        if(n==QLatin1String("clip"))index=1;
        else if(n.startsWith(QLatin1String("clip")))index=std::strtoll(n.mid(4).toLatin1().constData(),nullptr,10);
        if(index>=next && index<INT_MAX)next=index+1;
    }
    const QString name=next>0?QStringLiteral("clip")+QString::number(next):QStringLiteral("clip");
    auto guid=QUuid::createUuid().toRfc4122();
    int clip=out.add("DmeFilmClip",name.toUtf8(),guid);
    selected<<clipGuid(guid.constData());
    int time=out.add("DmeTimeFrame","timeframe"),marks=out.add("DmeBookmarkSet","Default Set");
    out.set(time,"start",7,word(0));out.set(time,"duration",7,word(50000));
    out.set(time,"offset",7,word(0));out.set(time,"scale",3,real(1));
    out.set(marks,"bookmarks",15,refs({}));
    // Editor mode has no local player. Use the identity fallback from
    // CopyCurrentCameraIntoShot, with an independent camera and transform.
    int camera=out.add("DmeCamera","camera1"),transform=out.add("DmeTransform","camera1");
    cameraFields(out,camera,transform,CameraPose{0,0,0,0,0,0,30,72});
    int scene=dag(out,"scene",dag(out,"Cameras",camera));
    out.set(clip,"timeFrame",1,word(time));out.set(clip,"scene",1,word(scene));
    out.set(clip,"camera",1,word(camera));out.set(clip,"color",8,word(0));
    out.set(clip,"text",5,out.text(""));out.set(clip,"mute",4,flag(false));
    out.set(clip,"trackGroups",15,refs({}));out.set(clip,"animationSets",15,refs({}));
    out.set(clip,"bookmarkSets",15,refs({marks}));out.set(clip,"activeBookmarkSet",2,word(0));
    out.set(clip,"subClipTrackGroup",1,word(-1));out.set(clip,"mapname",5,out.text(""));
    out.set(clip,"displayScale",3,real(1));out.set(clip,"volume",3,real(1));
    return clip;
}
static QString change(const QByteArray &before,Operation op,const QStringList &ids,QByteArray &after,QStringList &selected){
    try{
        dmx::Document doc(dmx::Bytes(before.begin(),before.end()));
        auto bin=doc[0].find("clipBin");
        if(bin && (bin->kind!=15 || !bin->strings.empty()))return QObject::tr("Unsupported clip bin links.");
        DmxWriter out;out.import(doc,before);
        const int active=doc[0].ref("activeClip");
        QVector<int> entries;QSet<int> known;QSet<QString> names;
        QSet<QString> wanted(ids.cbegin(),ids.cend());
        bool changed=false;
        if(bin)for(int i:bin->refs){
            if(i>=0){
                if(op==Remove && wanted.contains(Transfer::guid(doc,i))){
                    if(i==active)return QObject::tr("The active movie must remain in the clip bin.");
                    changed=true;continue;
                }
                known.insert(i);names.insert(ClipPaste::name(doc[i]).toLower());
            }
            entries<<i;
        }
        if(op==Create){entries<<create(out,names,selected);changed=true;}
        if(op==Link)for(const auto &id:ids){
            int i=Transfer::find(doc,id);
            if(known.contains(i))continue;
            const auto type=doc[i].type;
            if(type!="DmeFilmClip" && type!="DmeSoundClip" && type!="DmeChannelsClip" &&
               type!="DmeEffectsClip" && type!="DmeMaterialOverlayFXClip" && type!="DmeClip")return QObject::tr("Only clip elements can be added to the bin.");
            entries<<i;known.insert(i);selected<<id;changed=true;
        }
        if(!changed)return QObject::tr("No clip bin entries changed.");
        QByteArray data=word(int(entries.size()));
        for(int i:entries)data+=word(i);
        out.replaceField(doc,0,"clipBin",15,data);
        after=out.encode();
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
}
