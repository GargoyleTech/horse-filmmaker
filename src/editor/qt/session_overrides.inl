// A session is edited against the bytes that were loaded, independently
// of its current save destination. Rewriting the previous output would
// duplicate generated sets and break undo across Ctrl+S.
namespace SessionFile {
static QByteArray digest(const QByteArray &bytes){return QCryptographicHash::hash(bytes,QCryptographicHash::Sha1);}
static const char *overlayName="sfmQtShotOverrides";
static const char *const overlayFields[]={"visible","fieldOfView","toneMapScale","flexWeight","values"};
static int payloadLength(const dmx::Element &e,int field){
    if(field<0 || field>4)return 0;
    auto a=e.find(overlayFields[field]);if(!a)return 0;
    if(!field)return e.type=="DmeGameModel" && a->kind==4?1:0;
    if(field==4)return e.type=="DmeFloatLogLayer" && a->kind==17?int(4*a->count):0;
    if(a->kind!=3)return 0;
    if(field==3)return e.type=="DmeGlobalFlexControllerOperator"?4:0;
    return e.type=="DmeCamera"?4:0;
}
struct Loaded {
    bool converted=false;
    QByteArray data,hash;
    QMap<QString,float> overrides;
    int first=0,end=0;
    bool restore(){QString warning;return restore(warning);}
    bool restore(QString &warning){
        if(!data.contains(overlayName))return false;
        try{
            dmx::Document doc(dmx::Bytes(data.begin(),data.end()));
            auto a=doc[0].find(overlayName);
            if(!a)return false;
            warning=QObject::tr("Invalid editor-only shot settings. Using the values stored in the DMX.");
            if(a->kind!=6)return false;
            auto view=doc.binary(*a);
            if(view.empty()){warning.clear();return false;}
            if(view.size()<40 || view.substr(0,4)!="QSO1")return false;
            // Only restore editor-only state if the exact saved DMX survives.
            // A retail edit or third-party export takes precedence.
            QByteArray test=data;
            int pos=int(a->data)+8;
            auto expected=test.mid(pos,20);test.replace(pos,20,QByteArray(20,0));
            if(digest(test)!=expected){
                // A different editor changed the DMX. Keep the on-disk values
                // and discard only our stale, recognized recovery record.
                data.replace(int(a->data),int(view.size())+4,word(0));
                warning=QObject::tr("The DMX changed on disk. Using the edited DMX values and discarding stale editor-only shot settings.");
                return false;
            }
            int offset=24;
            auto read=[&](int n){
                if(n<0 || n>int(view.size())-offset)throw std::runtime_error("Incomplete shot settings.");
                QByteArray bytes(view.data()+offset,n);offset+=n;return bytes;
            };
            auto integer=[&](){int v;auto raw=read(4);memcpy(&v,raw.constData(),4);return v;};
            int lo=integer(),hi=integer(),count=integer();
            if(lo<0 || hi<=lo || count<0 || count>1000000)return false;
            QMap<QString,float> edits;
            for(int i=0;i<count;++i){
                auto key=QString::fromUtf8(read(integer()));
                float value;auto bytes=read(4);memcpy(&value,bytes.constData(),4);
                if(!qIsFinite(value) || key.isEmpty() || value<0)return false;
                edits[key]=value;
            }
            int patches=integer();
            if(patches<0 || patches>int(doc.nodes.size())*3)return false;
            QByteArray raw=data;
            for(int i=0;i<patches;++i){
                int node=integer(),field=integer(),length=integer();
                auto &e=doc[node];
                if(length<=0 || length!=payloadLength(e,field))return false;
                auto old=read(length);
                if(field)for(int p=0;p<length;p+=4){
                    float v;memcpy(&v,old.constData()+p,4);if(!qIsFinite(v))return false;
                }
                raw.replace(int(e.find(overlayFields[field])->data),length,old);
            }
            if(offset!=int(view.size()))return false;
            // Clear the private payload from the editable basis. Subsequent
            // saves rebuild it from current values rather than nesting it.
            raw.replace(int(a->data),int(view.size())+4,word(0));
            data=raw;first=lo;end=hi;overrides=edits;warning.clear();return true;
        }catch(const std::exception &){return false;}
    }
};
static Loaded pending;
static bool readSource(QString path,Loaded &dest){
    QFile file(path);if(!file.open(QIODevice::ReadOnly))return false;
    dest=Loaded();dest.data=file.readAll();
    if(dest.data.isEmpty() || dest.data.size()!=file.size())return false;
    dest.hash=digest(dest.data).toHex();return true;
}
#include "session_upgrade.inl"
// CMovieDoc load (moviedoc.cpp:2874) calls CSFMSession::CreateSessionSettings
// on every open (ifmtool/session_settings.cpp, session_render_settings.cpp,
// session_export_defaults.cpp): missing renderSettings, ProgressiveRefinement,
// posterSettings and movieSettings elements are created and each missing
// field gets its InitValue default. Existing fields are never changed. The
// bytes are edited before the engine loads them, so the live elements and
// the editable basis agree. New IDs derive from the session root ID: every
// reopen of the same bytes (adjustments, recovery, reloads) gets the same IDs.
// x64: the typed timeSelection, graphEditorState and proceduralPresets
// elements and sharedPresetGroupSettings are still left to their own paths.
static bool createSessionSettings(QByteArray &data){
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        const int count=int(src.nodes.size());
        if(!count || src[0].guid.size()!=16)return false;
        DmxWriter out;out.import(src,data);
        bool changed=false;
        const QByteArray root(src[0].guid.data(),16);
        auto child=[&](int owner,const char *key,const char *name)->int{
            if(owner<0)return -1;
            const dmx::Attr *a=owner<count?src[owner].find(key):nullptr;
            // An external or non-element field is left alone, as is its subtree.
            if(a && (a->kind!=1 || !a->strings.empty()))return -1;
            const int ref=a?src[owner].ref(key):-1;
            if(ref>=0)return ref;
            const int made=out.add("DmElement",name,
                QCryptographicHash::hash(root+"sfmQtSessionSettings/"+key,QCryptographicHash::Md5));
            if(owner<count)out.replaceField(src,owner,key,1,word(made));
            else out.set(owner,key,1,word(made));
            changed=true;return made;
        };
        auto init=[&](int owner,const char *key,int kind,const QByteArray &value){
            if(owner<0 || (owner<count && src[owner].find(key)))return;
            out.set(owner,key,kind,value);changed=true;
        };
        const int settings=child(0,"settings","sessionSettings");
        const int render=child(settings,"renderSettings","renderSettings");
        init(render,"frameRate",3,real(24));
        init(render,"lightAverage",2,word(0));
        init(render,"modelLod",2,word(0));
        init(render,"engineCameraEffects",4,flag(false));
        init(render,"ambientOcclusionMode",2,word(1));
        init(render,"showAmbientOcclusion",2,word(0));
        init(render,"drawGameRenderablesMask",2,word(0xd8));
        init(render,"drawToolRenderablesMask",2,word(0xf));
        init(render,"toneMapScale",3,real(1));
        const int refinement=child(render,"ProgressiveRefinement","ProgressiveRefinementSettings");
        init(refinement,"on",4,flag(true));
        init(refinement,"useDepthOfField",4,flag(true));
        init(refinement,"overrideDepthOfFieldQuality",4,flag(false));
        init(refinement,"overrideDepthOfFieldQualityValue",2,word(1));
        init(refinement,"useMotionBlur",4,flag(true));
        init(refinement,"overrideMotionBlurQuality",4,flag(false));
        init(refinement,"overrideMotionBlurQualityValue",2,word(1));
        init(refinement,"useAntialiasing",4,flag(true));
        init(refinement,"overrideShutterSpeed",4,flag(false));
        init(refinement,"overrideShutterSpeedValue",3,real(1.f/48.f));
        const int poster=child(settings,"posterSettings","posterSettings");
        init(poster,"width",2,word(1920));
        init(poster,"height",2,word(1080));
        init(poster,"DPI",2,word(300));
        init(poster,"units",2,word(0));
        init(poster,"constrainAspect",4,flag(true));
        init(poster,"heightInPixels",4,flag(true));
        init(poster,"widthInPixels",4,flag(true));
        const int movie=child(settings,"movieSettings","movieSettings");
        init(movie,"videoTarget",2,word(6));
        init(movie,"audioTarget",2,word(2));
        init(movie,"stereoscopic",4,flag(false));
        init(movie,"stereoSingleFile",4,flag(false));
        init(movie,"clearDecals",4,flag(false));
        init(movie,"width",2,word(1280));
        init(movie,"height",2,word(720));
        if(movie>=0 && !(movie<count && src[movie].find("filename")))init(movie,"filename",5,out.text(""));
        if(!changed)return false;
        QByteArray encoded=out.encode();
        // Never hand the engine bytes this reader cannot parse back.
        dmx::Document check(dmx::Bytes(encoded.begin(),encoded.end()));
        data.swap(encoded);return true;
    }catch(const std::exception &){return false;}
}
static QByteArray openError;
} // namespace SessionFile

const char *QtSessionOpenError(){return SessionFile::openError.constData();}
bool QtOpenEditable(const char *filename,char *map,int size,bool (*open)(const char*,char*,int)){
    using namespace SessionFile;
    openError.clear();
    const auto source=QString::fromLocal8Bit(filename);
    if(!readSource(source,pending)){
        openError=QObject::tr("Could not read complete session bytes.").toLocal8Bit();return false;
    }
    if(!SessionRecovery::opening.marker.isEmpty() && pending.hash!=SessionRecovery::opening.hash){
        openError="The recovery copy has changed. Inspect it under File > Open Autosave.";return false;
    }
    // File > Open already converted this input for map verification.
    // Reuse that exact result, including IDs allocated by the updater.
    if(prepared.converted && prepared.hash==pending.hash)pending=std::move(prepared);
    prepared=Loaded();
    if(!pending.converted){
        auto error=upgrade(pending);
        if(!error.isEmpty()){openError=error.toLocal8Bit();pending=Loaded();return false;}
    }
    auto load=[&](const char *path){
        if(!open(path,map,size))return false;
        const auto level=levelName(QByteArray(map));
        if(level.size()>=size){openError="Normalized map name exceeds the native map buffer.";return false;}
        memcpy(map,level.constData(),level.size()+1);
        return true;
    };
    QString warning;
    const bool restored=pending.restore(warning);
    if(!warning.isEmpty())editorWarning("session",QObject::tr("Open '%1': %2").arg(source,warning));
    // After restore, which digests the exact saved bytes.
    const bool settingsCreated=createSessionSettings(pending.data);
    if(!restored && !pending.converted && !settingsCreated)return load(filename);
    // The normal movie host consumes file names. Keep the restored view
    // transient and retain the user's real path for the editor and MRU.
    QString path;
    {
        QTemporaryFile view("../qt-session-XXXXXX.dmx");
        if(!view.open() || view.write(pending.data)!=pending.data.size() || !view.flush()){
            openError=QObject::tr("Could not write the temporary DMX view: %1").arg(view.errorString()).toLocal8Bit();
            return false;
        }
        path=QFileInfo(view.fileName()).absoluteFilePath();view.setAutoRemove(false);
    }
    bool ok=load(QDir::toNativeSeparators(path).toLocal8Bit());
    QFile::remove(path);return ok;
}

namespace SessionFile {
// Bake ordinary DMX fields for readers that do not know about Clip Editor
// overrides. The recovery record stores only the values covered by a
// temporary override, never a second copy of the whole document.
static QString encodeOverrides(QByteArray &bytes,int &editorOnly,const QMap<int,int> &duplicates){
    editorOnly=0;
    if(s.edits.isEmpty() && !s.playIn && s.playEnd==s.count)return {};
    try{
        dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
        if(auto a=src[0].find(overlayName))if(a->kind!=6 || !src.binary(*a).empty())
            return QObject::tr("This file already has incompatible shot settings.");
        QHash<QString,int> ids;
        QMultiHash<int,int> channels;
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &e=src[i];
            if(e.type=="DmeGameModel" || e.type=="DmeCamera" || e.type=="DmeFilmClip")ids[clipGuid(e.guid.data())]=i;
            if(e.type=="DmeChannel")channels.insert(e.ref("toElement"),i);
        }
        QByteArray oldData,changed=bytes;int count=0;
        QSet<int> written;
        auto patch=[&](int node,int field,float v){
            if(node<0)return false;
            auto &e=src[node];int n=payloadLength(e,field);if(!n)return false;
            int at=int(e.find(overlayFields[field])->data);
            auto value=field?real(v).repeated(n/4):flag(v!=0);
            if(written.contains(at) && changed.mid(at,n)!=value)
                throw std::runtime_error("Conflicting overrides share a single DMX channel.");
            if(changed.mid(at,n)==value)return true;
            written.insert(at);++count;
            oldData+=word(node)+word(field)+word(n)+bytes.mid(at,n);
            changed.replace(at,n,value);return true;
        };
        auto literal=[](dmx::View v){return QByteArray(v.data(),int(v.size()));};
        auto drive=[&](int target,int field,float value){
            if(target<0)return false;
            bool ok=patch(target,field,value);
            for(int id:channels.values(target)){
                const auto &ch=src[id];
                if(literal(ch.str("toAttribute")).toLower()!=QByteArray(overlayFields[field]).toLower())continue;
                int log=ch.ref("log");
                if(log<0 || src[log].type!="DmeFloatLog"){ok=false;continue;}
                for(int layer:src[log].refs("layers")){
                    if(layer<0 || !patch(layer,4,value))ok=false;
                }
            }
            return ok;
        };
        QMap<QString,float> keep;
        for(auto it=s.edits.constBegin();it!=s.edits.constEnd();++it){
            QString key=it.key(),shot=key.section('/',0,0),owner=key.section('/',1,1);
            QString attr=key.section('/',2);float value=it.value();
            auto g=cameraGroups.constFind(shot);
            bool camera=g!=cameraGroups.constEnd() && (attr.isEmpty() || g->cameras.contains(owner));
            if(camera && attr.isEmpty()){attr=owner;owner=g->base;}
            int film=ids.value(shot,-1);
            // Pasted shots have no live camera group until the reload.
            // Their active camera is already selected in the copied DMX.
            QString active;
            if(g!=cameraGroups.constEnd())active=g->selected;
            else if(film>=0){
                int selected=src[film].ref("camera");
                if(selected>=0)active=clipGuid(src[selected].guid.data());
                if(attr.isEmpty()){attr=owner;owner=active;}
                int target=ids.value(owner,-1);
                camera=target>=0 && src[target].type=="DmeCamera";
            }
            int original=ids.value(owner,-1);
            if(original>=0 && src[original].type=="DmeCamera")camera=true;
            // A copied shot or model needs its own restorable override.
            // A model duplicate stays on the original shot.
            const bool newShot=duplicates.contains(film);
            const bool newModel=!camera && original>=0 && duplicates.contains(original);
            for(int copy=0;copy<=(newShot || newModel?1:0);++copy){
                int node=copy?duplicates.value(original,-1):original;
                if(copy && node<0)throw std::runtime_error("Cannot locate the copied control in the second shot.");
                QString child=copy && newShot?clipGuid(src[duplicates.value(film)].guid.data()):shot;
                QString target=copy?clipGuid(src[node].guid.data()):owner;
                bool ok=false;
                if(camera){
                    if(attr=="tone" || attr=="fov")ok=drive(node,attr=="fov"?1:2,value);
                    if(owner==active)target.clear();
                }else if(node>=0 && src[node].type=="DmeGameModel"){
                    if(attr=="@hidden")ok=patch(node,0,0);
                    else for(int op:src[node].refs("globalFlexControllers")){
                        if(op<0 || literal(src[op].name).toLower()!=attr.toUtf8().toLower())continue;
                        ok=drive(op,3,value);break;
                    }
                }
                if(!ok)++editorOnly;
                keep.insert(child+"/"+(target.isEmpty()?QString():target+"/")+attr,value);
            }
        }
        QByteArray payload="QSO1";payload+=QByteArray(20,0)+word(s.playIn)+word(s.playEnd)+word(keep.size());
        for(auto i=keep.constBegin();i!=keep.constEnd();++i){
            auto name=i.key().toUtf8();payload+=word(name.size())+name+real(i.value());
        }
        payload+=word(count)+oldData;
        DmxWriter out;out.import(src,changed);
        out.replaceField(src,0,overlayName,6,word(payload.size())+payload);
        bytes=out.encode();
        dmx::Document verify(dmx::Bytes(bytes.begin(),bytes.end()));
        auto attr=verify[0].find(overlayName);
        if(!attr || verify.binary(*attr).size()!=size_t(payload.size()))throw std::runtime_error("Invalid shot metadata.");
        bytes.replace(int(attr->data)+8,20,digest(bytes));
        return {};
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}
} // namespace SessionFile
