// Bindings are implemented by the native host. Avoid engine headers in the Qt translation unit.
bool QtValidMap(const char *name);
bool QtMapView(const char *name,CameraPose &view);
void QtMountedMaps(void *ctx,void (*add)(void*,const char*));

// Use a private map name so the original SFM map remains selectable.
// A saved DMX may refer to a map that has not been copied on this machine.
static QStringList sourceGames(){
    return QStringList()<<"tf2"<<"portal2"<<"hl2"<<"csgo";
}
static QString activeModDirectory(); // session_picker.inl
static QString sourceSetting(QString game,const char *suffix){
    // The engine publishes SFM_<GAME>_CONTENT with SetEnvironmentVariableW (retail_content.cpp).
    // The CRT copy behind qgetenv does not see that, so read the process environment.
    const std::wstring key=("SFM_"+game.toUpper()+QLatin1String(suffix)).toStdWString();
    wchar_t value[32768];
    const DWORD n=GetEnvironmentVariableW(key.c_str(),value,32768);
    return n && n<32768?QDir::fromNativeSeparators(QString::fromWCharArray(value,int(n))):QString();
}
static QStringList sourceMaps(QString game){
    QString root=sourceSetting(game,"_CONTENT");
    QStringList dirs;
    if(root.isEmpty())return dirs;
    if(game=="portal2")dirs<<root+"/../portal2_dlc2/maps"<<root+"/../portal2_dlc1/maps";
    dirs<<(root+"/maps");
    if(game=="tf2"){
        // Maps downloaded from servers and loose maps in tf/custom/<name>/.
        dirs<<root+"/download/maps";
        foreach(QString custom,QDir(root+"/custom").entryList(QDir::Dirs|QDir::NoDotAndDotDot))
            dirs<<root+"/custom/"+custom+"/maps";
    }
    return dirs;
}
// A BSP packed in a VPK: <game>/*_dir.vpk or a VPK in tf/custom.
struct SourceVpkMap{QString name,vpk;QByteArray preload;quint16 archive=0;quint32 offset=0,length=0;qint64 data=0;};
static void readVpkMaps(const QString &path,QMap<QString,SourceVpkMap> &out){
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))return;
    const QByteArray head=file.read(28);
    if(head.size()<12 || qFromLittleEndian<quint32>(head.constData())!=0x55AA1234u)return;
    const quint32 version=qFromLittleEndian<quint32>(head.constData()+4);
    const quint32 size=qFromLittleEndian<quint32>(head.constData()+8);
    if((version!=1 && version!=2) || size>64u*1024*1024)return;
    const int header=version==1?12:28;
    if(!file.seek(header))return;
    const QByteArray tree=file.read(size);
    qsizetype pos=0;
    auto text=[&](QByteArray &dst){
        const qsizetype end=tree.indexOf('\0',pos);
        if(end<0)return false;
        dst=tree.mid(pos,end-pos);pos=end+1;return true;
    };
    QByteArray ext,folder,base;
    while(text(ext) && !ext.isEmpty())while(text(folder) && !folder.isEmpty())while(text(base) && !base.isEmpty()){
        if(tree.size()-pos<18)return;
        const char *p=tree.constData()+pos;
        const quint16 preload=qFromLittleEndian<quint16>(p+4);
        const quint16 archive=qFromLittleEndian<quint16>(p+6);
        const quint32 offset=qFromLittleEndian<quint32>(p+8),length=qFromLittleEndian<quint32>(p+12);
        pos+=18;
        if(tree.size()-pos<preload)return;
        if(!ext.compare("bsp",Qt::CaseInsensitive) && !folder.compare("maps",Qt::CaseInsensitive)){
            const QString name=QString::fromUtf8(base);
            if(!out.contains(name.toLower()))
                out.insert(name.toLower(),SourceVpkMap{name,path,tree.mid(pos,preload),archive,offset,length,
                                                       archive==0x7fff?qint64(header)+size:0});
        }
        pos+=preload;
    }
}
static QMap<QString,SourceVpkMap> sourceVpkMaps(const QString &game){
    QMap<QString,SourceVpkMap> out;
    const QString root=sourceSetting(game,"_CONTENT");
    if(root.isEmpty())return out;
    foreach(QString vpk,QDir(root).entryList(QStringList()<<"*_dir.vpk",QDir::Files))
        readVpkMaps(root+"/"+vpk,out);
    if(game=="tf2"){
        static const QRegularExpression chunk("_\\d{3}\\.vpk$",QRegularExpression::CaseInsensitiveOption);
        foreach(QString vpk,QDir(root+"/custom").entryList(QStringList()<<"*.vpk",QDir::Files))
            if(!vpk.contains(chunk))readVpkMaps(root+"/custom/"+vpk,out);
    }
    return out;
}
static bool extractVpkMap(const SourceVpkMap &map,const QString &target){
    if(qint64(map.preload.size())+map.length<1036)return false;
    QString source=map.vpk;
    if(map.archive!=0x7fff){
        if(!source.endsWith("_dir.vpk",Qt::CaseInsensitive))return false;
        source.chop(8);
        source+=QString("_%1.vpk").arg(map.archive,3,10,QChar('0'));
    }
    QFile in(source);
    if(!in.open(QIODevice::ReadOnly) || !in.seek(map.data+map.offset))return false;
    QSaveFile out(target);
    if(!out.open(QIODevice::WriteOnly) || out.write(map.preload)!=map.preload.size())return false;
    for(qint64 left=map.length;left>0;){
        const QByteArray part=in.read(qMin<qint64>(left,1<<20));
        if(part.isEmpty() || out.write(part)!=part.size())return false;
        left-=part.size();
    }
    return out.commit();
}
bool QtCacheSourceMap(const char *level){
    const QString name=QString::fromLocal8Bit(level);
    const int slash=name.indexOf('/');
    const QString game=name.left(slash).toLower();
    if(slash<1 || !sourceGames().contains(game))return false;
    const QString base=name.mid(slash+1);
    if(base.isEmpty() || base.contains("..") ||
       base.contains(QRegularExpression("[\\\\/:*?\"<>|;\\x{0000}-\\x{001f}]")))return false;
    // maps/<game>/ in the active mod is on the GAME path, so the copy loads as maps/<game>/<name>.
    QString cache=sourceSetting(game,"_MAP_CACHE");
    if(cache.isEmpty())cache=QDir(activeModDirectory()).filePath("maps/"+game);
    const QString file=base+".bsp";
    const QString target=QDir(cache).filePath(file);
    if(QFileInfo(target).exists())return false;
    foreach(QString source,sourceMaps(game)){
        const QFileInfo origin(QDir(source).filePath(file));
        if(origin.isFile() && !origin.isSymLink() && origin.size()>=1036)
            return QDir().mkpath(cache) && QFile::copy(origin.absoluteFilePath(),target);
    }
    const auto packed=sourceVpkMaps(game);
    const auto found=packed.constFind(base.toLower());
    return found!=packed.constEnd() && QDir().mkpath(cache) && extractVpkMap(*found,target);
}

namespace SessionMaps {
static QString basis;
// The session's map name survives a disconnect. Track the live level
// separately so unloading does not alter the document or its undo history.
static bool levelLoaded=true,unloadRequested=false,reloadRequested=false;
// Per-shot levels (DmeFilmClip.mapname). s.map stays the session level that
// is saved on the movie; autoLevel is another level shown for a shot, empty
// while the session level is wanted. shot_levels.inl drives the switches.
static QString autoLevel;
static QSet<QString> autoFailed;             // lower-cased levels not to retry
static QString pinned;                       // shot kept on an explicitly loaded level
static bool pinNext=false;
struct Gate{
    // Present: show the held frame. Load: the host is changing level.
    // Arrive: wait for the first frame on the new level.
    enum Phase{Idle,Present,Load,Arrive};
    Phase phase=Idle;
    bool resume=false,exporting=false;
    int held=-1,target=-1,rate=8,reviewReturn=-1;
    QPair<int,int> review{0,0};
    QString level;
    QElapsedTimer since;
};
static Gate gate;
static QString live(){return autoLevel.isEmpty()?s.map:autoLevel;}
static bool same(QString a,QString b){       // the rule QtMapLoadState applies
    a.replace('\\','/');b.replace('\\','/');
    return !a.compare(b,Qt::CaseInsensitive) || !a.section('/',-1).compare(b.section('/',-1),Qt::CaseInsensitive);
}
static QString levelFor(const Clip &shot){return shot.level.isEmpty()?s.map:shot.level;}
// Load Map and Unload Map override the shot under the head until it is left.
static void explicitLoad(){autoLevel.clear();autoFailed.clear();gate=Gate();pinNext=true;}
static QString details(const QString &name,bool selection=false){
    const QByteArray bytes=name.toLocal8Bit();
    const auto info=!bytes.contains('\0') && QString::fromLocal8Bit(bytes)==name?QtReadMapHeader(bytes):MapHeaderInfo{};
    switch(info.status){
        case MapHeaderInfo::Missing:
            if(selection && sourceGames().contains(name.section('/',0,0).toLower()))
                return QObject::tr("An installed Source map is copied into this mod and checked when you load it.");
            return QObject::tr("maps/%1.bsp was not found in mounted GAME content.").arg(name);
        case MapHeaderInfo::BadHeader:
            return QObject::tr("maps/%1.bsp has a truncated header or is not a Source BSP.").arg(name);
        case MapHeaderInfo::BadDirectory:
            return QObject::tr("BSP lump %1 has a size or offset outside maps/%2.bsp.").arg(info.lump).arg(name);
        case MapHeaderInfo::BadCompression:
            return QObject::tr("BSP lump %1 has an invalid LZMA header in maps/%2.bsp.").arg(info.lump).arg(name);
        case MapHeaderInfo::UnsupportedVersion:
            return QObject::tr("BSP version %1 is unsupported. This build accepts versions %2 through %3.")
                .arg(info.version).arg(info.minimum).arg(info.maximum);
        case MapHeaderInfo::Ready:{
            const QString lighting=info.hdr?(info.ldr?QObject::tr("HDR and LDR"):QObject::tr("HDR only")):
                info.ldr?QObject::tr("LDR only"):QObject::tr("No baked lightmaps");
            return QObject::tr("BSP version %1 · %2 compressed lumps · %3")
                .arg(info.version).arg(info.compressed).arg(lighting);
        }
        default:return QObject::tr("Enter a valid mounted map name.");
    }
}
static bool valid(const QString &name){
    QByteArray bytes=name.toLocal8Bit();
    if(bytes.contains('\0') || QString::fromLocal8Bit(bytes)!=name)return false;
    if(!QtValidMap(bytes) && (!QtCacheSourceMap(bytes) || !QtValidMap(bytes)))return false;
    return QtReadMapHeader(bytes).status==MapHeaderInfo::Ready;
}
static QStringList mounted(){
    QMap<QString,QString> names;
    QtMountedMaps(&names,[](void *ctx,const char *path){
        QString map=QString::fromLocal8Bit(path);
        static_cast<QMap<QString,QString>*>(ctx)->insert(map.toLower(),map);
    });
    foreach(QString game,sourceGames())foreach(QString dir,sourceMaps(game)){
        foreach(QString file,QDir(dir).entryList(QStringList()<<"*.bsp",QDir::Files|QDir::NoSymLinks)){
            if(QFileInfo(QDir(dir).filePath(file)).size()<1036)continue;
            QString name=game+"/"+QFileInfo(file).completeBaseName();
            if(!names.contains(name.toLower()))names.insert(name.toLower(),name);
        }
    }
    foreach(QString game,sourceGames())foreach(const SourceVpkMap &map,sourceVpkMaps(game)){
        const QString name=game+"/"+map.name;
        if(!names.contains(name.toLower()))names.insert(name.toLower(),name);
    }
    return names.values();
}
class Change:public QUndoCommand {
    QString before,after;
    static void apply(const QString &name){
        s.map=name;
        autoLevel.clear();
        ++s.revision;
    }
public:
    explicit Change(QString name):before(s.map),after(name){setText(QObject::tr("Load Map"));}
    void undo(){apply(before);}
    void redo(){apply(after);}
    // File > Load Map (CIFMTool::Slot302, r3_slots.cpp:28-38) calls
    // SetMapName inside CDisableUndoScopeGuard: no undo step and no dirty
    // flag. write() still stores the name with the next save.
    static void select(const QString &name){apply(name);}
};
// Patch the active film after all timeline edits. A recovered session may not have
// a mapname attribute in its original data. DmxWriter handles that case too.
static QString write(QByteArray &data,const QString &level=s.map){
    try{
        dmx::Document doc(dmx::Bytes(data.begin(),data.end()));
        int film=doc[0].ref("activeClip");
        auto old=doc[film].str("mapname");
        if(QString::fromUtf8(old.data(),int(old.size()))==level)return {};
        if(level.isEmpty())return QObject::tr("Select a map before saving.");
        SessionFile::DmxWriter writer;
        writer.import(doc,data);
        writer.replaceField(doc,film,"mapname",5,writer.text(level.toUtf8()));
        data=writer.encode();
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
    return {};
}
// The mapname of one film clip in encoded session bytes.
static QString writeShot(QByteArray &data,const QString &clip,const QString &level){
    try{
        dmx::Document doc(dmx::Bytes(data.begin(),data.end()));
        for(int i=0;i<int(doc.nodes.size());++i){
            if(doc[i].type!="DmeFilmClip" || clipGuid(doc[i].guid.data())!=clip)continue;
            SessionFile::DmxWriter writer;
            writer.import(doc,data);
            writer.replaceField(doc,i,"mapname",5,writer.text(level.toUtf8()));
            data=writer.encode();
            break;
        }
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
    return {};
}
}
const char *QtRequestedMap(){
    static QByteArray name;
    name=SessionMaps::live().toLocal8Bit();
    return name.constData();
}
const char *QtSessionMap(){
    static QByteArray name;
    name=s.map.toLocal8Bit();
    return name.constData();
}
void QtRestoreMap(const char *map){
    using namespace SessionMaps;
    // A shot level that cannot load must not replace the session level.
    if(gate.phase!=Gate::Idle || !autoLevel.isEmpty()){
        autoFailed.insert(live().toLower());
        const QString kept=QString::fromLocal8Bit(map);
        autoLevel=same(kept,s.map)?QString():kept;
        gate=Gate();
    }else s.map=QString::fromLocal8Bit(map);
    ++s.revision;
}
