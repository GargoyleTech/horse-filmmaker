// Qt 6 frontend for the AMD64 IFM session evaluator. No engine headers
// cross this boundary. All UI calls occur on the engine's main thread.
#include "editor.h"
struct matrix3x4_t;
#include "movie_particles.h"
#include "dmx.hpp"
#include "qtwidgets/tabbedwindow_tabbarstyle.h"
#include <QtWidgets/QtWidgets>
#include "property_numbers.h"
#include "color_editor.h"
#include <QtCore5Compat/QRegExp>
#include <QtCore/private/qzipwriter_p.h>
#include <QtCore/QElapsedTimer>
#include <windows.h>
#include <psapi.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <cmath>
#include <memory>
#include <optional>

// Validate file bounds and all binary indices before the native serializer
// creates elements. Mounted libraries and explicit imports share this check.
bool QtValidPresetBinary(const char *data,int size){
    try{
        dmx::Document file(dmx::Bytes(data,data+size));
        return !file.nodes.empty() && file.nodes.front().type=="DmePresetGroup";
    }catch(const std::exception &){return false;}
}

static QScreen *screenForPoint(QPoint point){
    auto screen=QGuiApplication::screenAt(point);
    return screen?screen:QGuiApplication::primaryScreen();
}
// The "geometry" blob holds logical pixels, so a window saved under another
// display scale (a Remote Desktop session at 200%, a resolution change)
// comes back covering the wrong share of the screen. Alongside the blob the
// editor records its normal rectangle as per-mille of the screen it was on
// (older files: the active layout slot's per-mille rectangle, which is
// relative to the primary screen). When the restored size is off from that
// by more than a tenth, or larger than its screen, it is resized from the
// fraction on the screen it lands on.
static QRect screenFraction(const QRect &rect,const QRect &area){
    const int w=qMax(1,area.width()),h=qMax(1,area.height());
    return QRect(int(qint64(rect.x()-area.x())*1000/w),int(qint64(rect.y()-area.y())*1000/h),
                 int(qint64(rect.width())*1000/w),int(qint64(rect.height())*1000/h));
}
static void saveEditorGeometry(QWidget *frame,QSettings &settings){
    settings.setValue("geometry",frame->saveGeometry());
    const QRect normal=frame->isMaximized() || frame->isFullScreen()?frame->normalGeometry():frame->geometry();
    if(!normal.isValid())return;
    auto screen=screenForPoint(normal.center());
    if(screen)settings.setValue("GeometryScreenFraction",screenFraction(normal,screen->availableGeometry()));
}
static void restoreEditorGeometry(QWidget *frame,QSettings &settings){
    if(!settings.contains("geometry"))return;
    frame->restoreGeometry(settings.value("geometry").toByteArray());
    if(frame->isMaximized() || frame->isFullScreen())return;
    QRect rect=frame->geometry();
    auto screen=screenForPoint(rect.center());
    if(!rect.isValid() || !screen)return;
    const QRect area=screen->availableGeometry();
    QRect fraction=settings.value("GeometryScreenFraction").toRect();
    if(!fraction.isValid())
        fraction=settings.value(QString("LayoutSlots/%1/WindowPercentageGeometry").arg(settings.value("ActiveLayout",1).toInt())).toRect();
    QSize want=rect.size();
    if(fraction.isValid()){
        const QSize stored(int(qint64(area.width())*fraction.width()/1000),int(qint64(area.height())*fraction.height()/1000));
        if(qAbs(stored.width()-want.width())*10>stored.width() || qAbs(stored.height()-want.height())*10>stored.height())want=stored;
    }
    want=want.boundedTo(area.size()).expandedTo(QSize(320,240));
    if(want==rect.size())return;
    rect.setSize(want);
    if(rect.right()>area.right())rect.moveRight(area.right());
    if(rect.bottom()>area.bottom())rect.moveBottom(area.bottom());
    if(rect.left()<area.left())rect.moveLeft(area.left());
    if(rect.top()<area.top())rect.moveTop(area.top());
    frame->setGeometry(rect);
}
template<class T> static QSet<T> asSet(const QList<T> &list){
    return QSet<T>(list.cbegin(),list.cend());
}
static QString utf(const char *s){return QString::fromUtf8(s?s:"");}
static void setEngineWindowShown(bool shown);
static void editorWarning(const char *area,const QString &detail){
    const QString line=QString("[SFM %1] %2\n").arg(QString::fromLatin1(area),detail.simplified().left(2400));
    QFile log("sfm-movie.log");
    if(log.open(QIODevice::WriteOnly|QIODevice::Append))log.write(line.toLocal8Bit());
    QtConsoleLine(line.toLocal8Bit(),255,140,90);
}
// QIcon(path) opens and probes the file each time. Scene tree rebuilds ask
// for the same few icons for every row, so share one instance per key.
static QIcon icon(const QString &key){
    static QHash<QString,QIcon> cache;
    auto found=cache.constFind(key);
    if(found!=cache.constEnd())return *found;
    return cache.insert(key,QIcon("tools:images/sfm/icon_"+key+".png")).value();
}
static int interfaceScale(QSettings &settings){
    const int percent=settings.value("interfaceScale",100).toInt();
    return percent==125 || percent==150 || percent==175 || percent==200?percent:100;
}
#include "options_store.h"
#include "../../public/sfm_version.h"
struct Clip {
    int lane,begin,end;
    QString track,name,id,timeId,trackId,wave,note,clipType;
    QString level;              // film shots: DmeFilmClip.mapname, empty = session level
    QString gameAlias;
    int gamePitch=100,gameLevel=0;
    QColor tint;
    QtClipRef ref;
    ClipState original,state;
    bool added=false,showWave=false;
    int elementHandle=-1;
    QByteArray triggerText;
    QString triggerId;
    bool armed=false,active=false;
    SoundSettings baseMix,mix;
    int filmTime(int frame)const;
    int frameAt(int local)const;
    void sync();
};
struct Item {int kind,id;QString name,type,info;int target;QString animationSet;};
struct RecordedModel {QString shot,name,path;int handle;bool canInstall;};
#include "time_display.inl"
struct Session {
    QMap<QString,RecordedModel> recorded;
    QMap<QPair<int,int>,bool> armedTriggers;
    // synched/collapsed mirror the DmeTrack "synched"/"collapsed" DMX
    // booleans; the *Orig copies are the loaded values used to diff exports.
    struct Lane {QString name,id;SoundBinding binding;bool added=false;QString group="Sound";bool synched=false,collapsed=false,synchedOrig=false,collapsedOrig=false;
        float originalGain=1.f;
        bool originalMute=false;
        QString groupKey,rawName;
        int kind=1;
        QVector<Clip> elements;
    };
    struct TimelineGroup{
        QString parent,name,title;
        int handle=-1,count=0;
        bool visible=true;
    };
    QMap<QString,TimelineGroup> timelineGroups;
    QStringList groupOrder;
    int pictureHandle=-1;
    QString pictureGroupId,pictureName;
    bool pictureGroupMuted=false,pictureVisible=true;
    bool inheritedMute(const Clip &clip)const{
        if(!clip.lane)return pictureGroupMuted;
        auto lane=tracks.constFind(clip.lane);
        return (lane!=tracks.cend() && lane->binding.groupMuted) ||
               (pictureGroupMuted && clip.ref.ownerShot);
    }
    QMap<QString,QString> attachedOverlays;
    QString soloSound;
    QMap<int,QString> soloOther;
    QString soloFor(int kind)const{return kind==1?soloSound:soloOther.value(kind);}
    bool excludedBySolo(const Clip &c)const{return c.lane && !soloSound.isEmpty() && soloSound!=c.trackId;}
    QString modPath;
    SoundTrackHost trackHost={};
    QMap<int,Lane> tracks;
    QVector<Clip> clips;
    QVector<Item> items;
    QMap<int,QMap<QString,float> > weights;
    void *film=nullptr;
    QString file,map,shot,camera,sequence;
    int shotTicks=0;
    QByteArray fingerprint,basis,diskHash;
    QString basePath;
    int count,frame,shotId,revision,lanes,clipRevision,audioRevision;
    double fps;
    int playIn=0,playEnd=0;
    float fov,tone;
    QMap<QString,float> edits;
    QMap<int,QString> ids,originalModels;
    QString uid(int id)const{auto i=ids.constFind(id);return i==ids.constEnd()?QString::number(id):i.value();}
    QString prefix()const{return uid(shotId)+"/";}
    QString flex(int id,const QString &name)const{return prefix()+uid(id)+"/"+name;}
    float get(const QString &k,float fallback)const{return edits.value(k,fallback);}
    QString time(int f)const{
        return TimeDisplay::fromFrame(f,fps,TimeDisplay::globalMode);
    }
};
static Session s;
static MotionRecipe motionDefaults,originalMotion;
void QtMotionDefaults(const MotionRecipe &recipe){motionDefaults=originalMotion=recipe;}
void QtOriginalModel(int handle,const char *path,const void *modelId,const void *shotId,const char *name,bool canInstall){
    if(!path || !*path)return;
    auto guid=[](const void *id){return QString::fromLatin1(QByteArray((const char*)id,16).toHex());};
    auto id=guid(modelId),shot=guid(shotId);
    s.ids[handle]=id;s.originalModels[handle]=utf(path);
    if(s.recorded.contains(id) && s.recorded[id].shot!=shot)s.recorded[id].canInstall=false;
    else s.recorded[id]={shot,utf(name),QDir::fromNativeSeparators(utf(path)),handle,canInstall};
}
#include "curves.inl"
#include "control_folders.inl"
#include "clips.inl"
#include "sound_xml_writer.inl"
#include "audio.inl"
#include "clip_thumbnail.inl"
#include "movie_export.inl"
#include "workshop_package.inl"
#include "document.inl"
#include "field_edits.inl"
#include "lens_values.inl"
#include "particle_times.inl"
#include "particle_time_fields.inl"
#include "particle_definitions.inl"
#include "pet_file.inl"
#include "pet_preview.inl"
#include "bookmarks.inl"
#include "sounds.inl"
#include "narration_input.h"
#include "narration.inl"
void QtElementId(int handle,const void *id){if(!s.ids.contains(handle))s.ids.insert(handle,clipGuid(id));}
#include "qtwidgets/slider.h"
#include "transforms.inl"
#include "locks.inl"
#include "graph_storage.inl"
#include "live_channels.inl"
#include "cameras.inl"
#include "split.inl"
#include "track_sync.inl"
#include "synched_shots.inl"
#include "blade_head.inl"
#include "clip_retime.inl"
#include "shot_insert.inl"
#include "film_gap.inl"
#include "shot_overlays.inl"
#include "game_take_append.inl"
#include "game_take.inl"
#include "bake_split.inl"
#include "scale_bake.inl"
#include "scene_models.inl"
#include "game_entities.inl"
#include "game_entity_writer.inl"
#include "tree_groups.inl"
#include "scene_tree.inl"
#include "scene_tree_writer.inl"
#include "biped.inl"
#include "biped_writer.inl"
#include "procedural_bones.inl"
static void syncGeneratedSpans(){
    for(auto &p:Procedures::extra)p.channels.sync(p.channels);
    for(auto &rig:Biped::active)rig.live.channels.sync(rig.live.channels);
    for(auto &live:ScaleControls::active)live.channels.sync(live.channels);
    for(auto &live:attachedEyes)live.channels.sync(live.channels);
    for(auto &n:createdParticles){
        auto &c=n.live.channels;c.sync(c);
        // Particle gates use their own lifetime clip, independent of the transform span.
    }
    for(auto &l:lights)if(l.added)l.live.channels.sync(l.live.channels);
    for(auto &m:addedModels)m.live.channels.sync(m.live.channels);
    for(auto &g:cameraGroups)for(auto &c:g.cameras)if(c.added)c.live.channels.sync(c.live.channels);
}
// The Qt file dialogs, layout reader and icon loader bypass IFileSystem.
// Use the same stock-folder decision as the engine for these read paths.
static QString stockContentRoot(const char *name){
    using Lookup=bool (*)(const char *,const char *,char *,unsigned);
    auto fs=GetModuleHandleW(L"filesystem_stdio.dll");
    auto lookup=fs?reinterpret_cast<Lookup>(GetProcAddress(fs,"SfmRetailContent")):nullptr;
    char dir[MAX_PATH]={};
    if(lookup && lookup(name,"GAME",dir,sizeof(dir)))
        return QDir::fromNativeSeparators(QString::fromLocal8Bit(dir));
    return QDir(QString::fromLatin1(name)).absolutePath();
}
static QStringList packedAssets(const char *suffix){
    typedef void (*List)(const char *,void *,void (*)(void *,const char *));
    QStringList names;
    auto fs=GetModuleHandleW(L"filesystem_stdio.dll");
    auto list=fs?reinterpret_cast<List>(GetProcAddress(fs,"SFMListFallbackAssets")):nullptr;
    if(list)list(suffix,&names,[](void *ctx,const char *name){
        static_cast<QStringList*>(ctx)->append(utf(name));
    });
    return names;
}
static QString pickPackedAsset(QWidget *owner,QString title,QStringList files){
    if(files.isEmpty()){
        QMessageBox::information(owner,title,QObject::tr("No matching assets found. Launch with a Source game enabled."));return {};
    }
    QDialog dialog(owner);dialog.setWindowTitle(title);dialog.resize(640,500);
    QVBoxLayout layout(&dialog);
    QLineEdit search;search.setPlaceholderText(QObject::tr("Filter by path"));layout.addWidget(&search);
    files.sort();QStringListModel names(files);QSortFilterProxyModel proxy;
    proxy.setSourceModel(&names);proxy.setFilterCaseSensitivity(Qt::CaseInsensitive);
    QListView view;view.setEditTriggers(QAbstractItemView::NoEditTriggers);
    view.setUniformItemSizes(true);view.setModel(&proxy);layout.addWidget(&view);
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);layout.addWidget(&buttons);
    QObject::connect(&search,SIGNAL(textChanged(QString)),&proxy,SLOT(setFilterFixedString(QString)));
    QObject::connect(&view,SIGNAL(doubleClicked(QModelIndex)),&dialog,SLOT(accept()));
    QObject::connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
    QObject::connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
    if(!dialog.exec())return {};
    return proxy.index(qMax(0,view.currentIndex().row()),0).data().toString();
}
#include "sound_picker.inl"
#include "model_browser.inl"
#include "workshop_items.inl"
#include "recovery_startup.inl"
#include "session_overrides.inl"
#include "recovery_browser.inl"
#include "session_picker.inl"
#include "shared_menus.inl"
static QString gameModeFromDirName(const QString &name){
    const QString lower=name.toLower();
    if(lower==QLatin1String("portal2") || lower==QLatin1String("sfm_portal2"))return QStringLiteral("Portal 2");
    if(lower==QLatin1String("hl2") || lower==QLatin1String("sfm_hl2"))return QStringLiteral("HL2");
    if(lower==QLatin1String("tf2") || lower==QLatin1String("tf"))return QStringLiteral("TF2");
    if(lower==QLatin1String("tf_movies"))return QStringLiteral("TF Movies");
    return {};
}
static QString gameModeFromModule(const wchar_t *moduleName){
    HMODULE mod=GetModuleHandleW(moduleName);
    if(!mod)return {};
    wchar_t buf[4096]={};
    DWORD len=GetModuleFileNameW(mod,buf,4096);
    if(!len || len>=4096)return {};
    QDir dir=QFileInfo(QString::fromWCharArray(buf,int(len))).dir();
    if(auto mode=gameModeFromDirName(dir.dirName());!mode.isEmpty())return mode;
    if(!dir.dirName().compare(QLatin1String("bin"),Qt::CaseInsensitive) && dir.cdUp())
        return gameModeFromDirName(dir.dirName());
    return {};
}
static QString activeGameModeLabel(){
    if(auto mode=gameModeFromModule(L"client.dll");!mode.isEmpty())return mode;
    if(auto mode=gameModeFromModule(L"server.dll");!mode.isEmpty())return mode;
    QFile gameInfo(QDir(activeModDirectory()).filePath(QStringLiteral("gameinfo.txt")));
    if(gameInfo.open(QIODevice::ReadOnly|QIODevice::Text)){
        const QString text=QString::fromUtf8(gameInfo.readAll());
        static const QRegularExpression gameBinRe(
            QStringLiteral("^[ \\t]*GameBin[ \\t]+\"?([^\"\\r\\n]+)\"?"),
            QRegularExpression::MultilineOption|QRegularExpression::CaseInsensitiveOption);
        auto m=gameBinRe.match(text);
        if(m.hasMatch()){
            const QStringList parts=QDir::fromNativeSeparators(m.captured(1).trimmed()).split('/',Qt::SkipEmptyParts);
            for(int i=parts.size()-1;i>=0;--i){
                if(auto mode=gameModeFromDirName(parts[i]);!mode.isEmpty())return mode;
            }
        }
    }
    const QString modName=QFileInfo(activeModDirectory()).fileName().toLower();
    if(auto mode=gameModeFromDirName(modName);!mode.isEmpty())return mode;
    if(modName==QLatin1String("usermod"))return QStringLiteral("TF2");
    return {};
}
static QString editorWindowTitle(){
    const QString base=QStringLiteral("Horse Filmmaker [x64 Alpha]");
    const QString mode=activeGameModeLabel();
    return mode.isEmpty()?base:base+QStringLiteral(" - ")+mode;
}
#include "clip_delete.inl"
#include "frustum_delete.inl"
#include "manage_takes.inl"
#include "hidden_cleanup.inl"
#include "merge_clips.inl"
#include "muted_cleanup.inl"
#include "orphan_cleanup.inl"
#include "trim_handles.inl"
#include "log_cleanup.inl"
#include "static_bake.inl"
#include "set_delete.inl"
#include "set_duplicate.inl"
#include "transfer.inl"
#include "element_link_copy.inl"
#include "element_group_writer.inl"
#include "element_delete_writer.inl"
#include "element_value_drop.inl"
// The host and editor window are recreated after a structural edit.
// Never hold a CDmElement pointer or transient handle on the clipboard.
struct ElementClipboard {
    QByteArray token,id,bytes,type;
    QVector<QByteArray> roots,types,values;
    int valueKind=0;
    QString file;
    QSet<QByteArray> borrowed;
    static const char *mime(){return "application/x-sfm-element-token";}
    bool active()const{
        auto data=QApplication::clipboard()->mimeData();
        return !token.isEmpty() && data && data->data(mime())==token;
    }
};
static ElementClipboard elementClipboard;
#include "clip_paste.inl"
#include "clip_bin_data.inl"
#include "clip_bin_place.inl"
#include "clip_bin_replace.inl"
#include "mute_to_sequence.inl"
#include "compact_track.inl"
#include "sound_transfer.inl"
#include "ripple_writer.inl"
#include "track_group_writer.inl"
#include "track_visibility_writer.inl"
#include "aux_batch_writer.inl"
#include "stick_aux_writer.inl"
#include "stick_position.inl"
#include "aux_paste.inl"
#include "command_trigger_writer.inl"
#include "set_paste.inl"
#include "camera_set.inl"
#include "existing_set.inl"
#include "reattach_light.inl"
#include "reattach.inl"
#include "rebuild_groups.inl"
#include "export.inl"
#include "transform_graph.inl"
#include "weighted_curve.h"
#include "graph_tangent_storage.inl"
    // Indices are native interpolator IDs, not packed graph key types.
static QString motionFalloffName(int type){
        static const char *names[]={
            "Default","Catmull-Rom (Norm X)","Ease In","Ease Out","Ease In/Out",
            "B-Spline","Linear","Kochanek-Bartels","Kochanek-Bartels Early",
            "Kochanek-Bartels Late","Simple Cubic","Catmull-Rom",
            "Catmull-Rom (Norm)","Catmull-Rom (Tangent)","Exponential Decay","Hold"
        };
        return type>=0 && type<16?QObject::tr(names[type]):QObject::tr("Mixed");
    }

static bool nonlinearFalloff(){return motionDefaults.falloff[0]!=6 || motionDefaults.falloff[1]!=6;}
static float motionWeight(int t,const int *edge){
    if(t<edge[0] || t>edge[3])return 0;
    if(t>=edge[1] && t<=edge[2])return 1;
    int side=t>edge[2];
    double w=side?(double(edge[3])-t)/(double(edge[3])-edge[2]):
                  (double(t)-edge[0])/(double(edge[1])-edge[0]);
    int type=motionDefaults.falloff[side];
    return type==6?float(w):QtMotionFalloff(float(w),type);
}
// Sample curved ramps independently of frame rate. The last tick before
// a Hold must remain flat even on a selection just one frame wide.
static QVector<int> falloffTicks(const int *edge){
    QVector<int> ticks;
    for(int i:{0,2}){
        int type=motionDefaults.falloff[i/2];
        qint64 span=qint64(edge[i+1])-edge[i];
        if(type==6 || span<2)continue;
        ticks<<edge[i]+1<<edge[i+1]-1;
        if(type==15)continue;
        int n=int(qMin<qint64>(span,type==14?256:96));
        for(int j=1;j<n;++j)ticks<<int(edge[i]+(span*j+n/2)/n);
    }
    return ticks;
}
static bool prepareMotionSpan(const QtLog&,int,Samples&,int,int,SampleMask&,int&);
static bool prepareMotionSpan(const QtLog&,Keys&,int,int,SampleMask&,int&);
#include <functional>
class Timestrip;
using FloatReplay=std::function<bool(const int*,int&)>;
struct FaceState;
static bool floatingPush(QUndoStack&,int,const QString&,const QStringList&,const FloatReplay&,const FaceState *prepared=nullptr);
namespace Floating {
    static Timestrip *strip=nullptr;
    static bool enabled=true,autoKeyBookmarks=false;
    static bool active();
    static void reset();
    static void finish(QUndoStack&,bool abort=false);
    static void change(QUndoStack&,QUndoCommand*,bool retime=false,int shift=0);
    static bool preview(bool retime=false,int shift=0);
    static MotionRange selection();
    static void restore();
    static int attachedHead();
}
#include "timeline.h"
#include "timeline.moc"
static QPair<qint64,qint64> motionCut(int first,int last){
    if(Floating::strip)return Floating::strip->selectionCut(first,last);
    return {qRound64(first*10000./s.fps),qRound64(last*10000./s.fps)};
}
static MotionRange editedMotionRange(){
    return Floating::strip?Floating::strip->editingSelection():motionDefaults.selection;
}
static QSet<QString> newPresetOwners(){
    QSet<QString> ids;
    for(const auto &g:cameraGroups)for(const auto &c:g.cameras)if(c.added)ids<<c.id;
    for(const auto &l:lights)if(l.added)ids<<l.id;
    return ids;
}
#include "user_presets.inl"
#include "presets.inl"
#include "faceposer_export.inl"
#include "speech.inl"
#include "sequence.inl"
#include "tfitems.inl"
#include "gobo.inl"
#include "overlay_dialog.inl"
#include "viewport.h"
#include "viewport.moc"
#include "clip_history.inl"
#include "viewport_bars.inl"
#include "strip_controls.inl"
class Change : public QUndoCommand {
    QString key;
    float was,now;
    void set(float value){if(value<0)s.edits.remove(key);else s.edits[key]=value;++s.revision;}
public:
    Change(QString k,float v):key(k),was(s.get(k,-1)),now(v){setText(k.section('/',-1));}
    void redo(){set(now);}
    int id()const{return 1;}
    bool mergeWith(const QUndoCommand *other){
        const Change *change=static_cast<const Change*>(other);
        if(change->key!=key || key.endsWith("/@hidden") || now<0 || change->now<0)return false;
        now=change->now;return true;
    }
    void undo(){set(was);}
};
#include "animation_file.inl"
#include "taunt_writer.inl"
#include "motion_paste_clock.inl"
#include "procedural.inl"
#include "motion_samples.inl"
#include "floating_layer.inl"
#include "motion_span.inl"
#include "shot_presets.inl"
static bool useSheets;
class PanelBar : public QTabBar {
public:
    PanelBar(){
        CQTabbedWindowTabBarStyle *paint=new CQTabbedWindowTabBarStyle;
        paint->setParent(this);
        paint->LoadIcons_6a1c50();
        setStyle(paint);
        setExpanding(false);
        setDrawBase(false);
        setMinimumHeight(32);
    }
    QSize tabSizeHint(int index)const{
        return QSize(qMax(136,QTabBar::tabSizeHint(index).width()+4),28);
    }
};
// A component row is a selection on its owning transform, not a new DAG.
enum { ComponentRole=Qt::UserRole+25, StereoPeerRole=Qt::UserRole+26 };
static QTreeWidgetItem *transformRow(QTreeWidgetItem *row){
    while(row && row->data(0,ComponentRole).isValid())row=row->parent();
    return row;
}
static void addComponentRows(QTreeWidget *tree){
    // The retail tree inserts pos and rot records, each with x, y and z.
    QList<QTreeWidgetItem*> controls;
    for(QTreeWidgetItemIterator it(tree);*it;++it){
        auto row=*it;
        if(!row->childCount() && row->data(0,Qt::UserRole+8).isValid() &&
           !row->data(0,SceneTree::TargetRole).isValid())controls<<row;
    }
    for(auto row:controls)for(int i=0;i<2;++i){
        auto part=new QTreeWidgetItem(row,QStringList()<<(i?"rot":"pos"));
        part->setData(0,ComponentRole,i?0x70:0x0e);
        part->setToolTip(0,row->text(0)+" / "+part->text(0));
        for(int axis=0;axis<3;++axis){
            auto item=new QTreeWidgetItem(part,QStringList()<<QString("xyz").mid(axis,1));
            item->setData(0,ComponentRole,2<<(i*3+axis));
            item->setToolTip(0,part->toolTip(0)+" / "+item->text(0));
        }
    }
}
#include "panels.h"
#include "bank_sections.h"
#include "graph_curve_tree.h"
#include "ase_splitter.inl"
#include "screencast_slides.inl"
#include "number_strip.h"
#include "panels.moc"
#include "console.h"
#include "console.moc"
static int progressiveHandle=-1,renderHandle=-1;
static bool gpuResolve=false,occlusionSupported=false;
void QtRenderCapabilities(bool gpu,bool ao){gpuResolve=gpu;occlusionSupported=ao;}
void QtProgressiveSettings(int handle,int render){progressiveHandle=handle;renderHandle=render;}
static int inspectRoot=-1,inspectFilm=-1,inspectCamera=-1;
static ReadElement inspectRead=nullptr;
void QtInspect(ReadElement read,int root,int film,int camera){
    inspectRead=read;inspectRoot=root;inspectFilm=film;inspectCamera=camera;
}
static bool runEditorScript(const QString &source,const QString &filename,int firstLine);
// Emits a CQSFMApplication signal (qApp) to subscribed scripts; script_editor.inl.
static void scriptAppSignal(const char *name);
#include <functional>
#include "script_runtime.h"
#include "script_dags.inl"
#include "ase_fx.inl"
#include "script_window.h"
#include "script_window.moc"
static ScriptWindow *scripts=nullptr;
static ScriptWindow *scriptPanel();
// The tab belongs to the film workspace. The script buffers and output
// survive QtStart replacing that workspace when another film is opened.
class ScriptPage : public QWidget {
public:
    ScriptPage(){
        auto box=new QVBoxLayout(this);
        box->setContentsMargins(0,0,0,0);
    }
    void showEvent(QShowEvent *event)override{
        QWidget::showEvent(event);
        auto panel=scriptPanel();
        if(panel->parentWidget()!=this){
            layout()->addWidget(panel);
            setFocusProxy(panel);
            panel->show();
        }
    }
};
static bool resetSettingsPending=false;
static bool scriptRunning=false,scriptMacro=false;
struct ScriptFlatten {QString id;float threshold;int flags,base;};
#include "layer_batch.inl"
#include "layer_stack.inl"
#include "shared_log_copy.inl"
#include "layer_key_plot.inl"
#include "channel_graph.inl"
static QVector<ScriptFlatten> pendingFlatten;
static int scriptSession=0;
class OcclusionTintButton : public QPushButton {
    Q_OBJECT
public:
    QColor value;
    OcclusionTintButton(){
        setAutoDefault(false);
        connect(this,SIGNAL(clicked()),this,SLOT(choose()));
    }
    void display(QColor color){
        value=color;
        QPixmap swatch(28,14);swatch.fill(value);
        setIconSize(swatch.size());setIcon(QIcon(swatch));setText(value.name().toUpper());
    }
private slots:
    void choose(){
        QColor color=ElementColors::choose(value,this,tr("Occlusion tint"),false);
        if(color.isValid()){color.setAlpha(value.alpha());display(color);}
    }
};
namespace Boards { class Storyboard; class Cards; }
// The native movie host invalidates every document handle on a reload.
// Replace its widget tree while retaining the same foreground HWND.
class EditorFrame final : public QWidget {
public:
    QPointer<QWidget> content;
    bool wasMaximized=false;
    // Normal rectangle of a layout applied while fullscreen; used on leaving it.
    QRect pendingNormal;
    EditorFrame(){
        auto box=new QVBoxLayout(this);
        box->setContentsMargins(0,0,0,0);
        box->setSpacing(0);
        setWindowIcon(QIcon("tools:images/sfm/sfm_app.png"));
        resize(1440,880);
    }
    void closeEvent(QCloseEvent *event)override{
        if(!content || !content->close())event->ignore();
        else event->accept();
    }
};
static EditorFrame *editorFrame=nullptr;
#include "options_panel.inl"

// Keep the retail class name so the isMultiple selector in sfm.qss
// picks up the original frame_multiple.png border.
class CQGraphEditorLineEdit final : public QLineEdit {
    Q_OBJECT
public:
    void setMultiple(bool multiple){
        if(property("isMultiple").toBool()==multiple)return;
        setProperty("isMultiple",multiple);
        // Apply locally too so Qt 6 style caches and optional base sheets
        // cannot mask the multiple-selection frame.
        setStyleSheet(multiple?QStringLiteral("QLineEdit { border-image: url(tools:images/valve_base/frame_multiple.png) 3; border-width: 3px; }"):QString());
        update();
    }
signals:
    void cancelled();
protected:
    bool event(QEvent *e)override{
        if(e->type()==QEvent::ShortcutOverride){
            int key=static_cast<QKeyEvent*>(e)->key();
            if(key==Qt::Key_Escape || key==Qt::Key_Return || key==Qt::Key_Enter){
                e->accept();return true;
            }
        }
        return QLineEdit::event(e);
    }
    void keyPressEvent(QKeyEvent *e)override{
        if(e->key()==Qt::Key_Escape){
            e->accept();setModified(false);emit cancelled();return;
        }
        QLineEdit::keyPressEvent(e);
    }
};

#include "status_bar.h"

class Editor : public QMainWindow {
    struct ScreencastTool;
    friend class Boards::Storyboard;
    friend class Boards::Cards;
    friend void QtRenderError(const char *);
    friend void QtPresent(const unsigned char *,const ViewFraming &,int,bool,int,int);
    friend bool QtPump(EditorRequest &);
    friend void QtRefreshLens(EditorRequest &);
    friend void QtAimWork(EditorRequest &);
    Q_OBJECT
public:
    EditorStatusBar *editorStatus=nullptr;
    Viewport *petCamera=nullptr;
    AnimationSetSplitter *side;
    QAction *showVis,*showSelect;
    QMenu *aseCreateMenu;
    PanelWorkspace *workspace;
    WorkshopItems::CommunityPanel *community;
    int frustumQuery=0,frustumShot=-1,frustumFrame=-1;
    Viewport *frustumView=nullptr;
    QAction *reverseEffectsAction=nullptr,*viewTargetsAction=nullptr;
    bool scrubRequested=false;
    QElapsedTimer scrubClock;
    bool recordedRebuildQueued=false;
    static constexpr int RecordedSettleMs=350;
    QMenu *layouts,*scriptMenu;
    QAction *layoutKeys[10]={};
#include "script_delete.inl"
#include "script_dag_controls.inl"
    bool writeScriptField(const FieldKey &key,const QString &value){return submitField(key,value);}
    AnimationTree *sets;
    QTreeWidget *elements;
    QLineEdit *filter;
    ConsolePanel *console;
    Viewport *viewport,*secondary;
    Timestrip *timeline;
    QButtonGroup *modes;
    QLabel *curveName;
    QComboBox *axisMenu;
    StripControls *stripControls;
    QAction *clipUpAction=nullptr;
    QMenu *graphBar;
    QToolButton *graphNewKey;
    CQGraphEditorLineEdit *graphTime,*graphValue;
    QAction *graphModes[5],*graphShapes[8],*graphAuto,*graphOffset,*graphNormalize;
    bool graphToolbarVisible=true;
    QToolButton *insertKey,*removeKey,*allFrames,*headLock;
    QTreeWidgetItem *restoreSelection=0;
    QString selectedId;
    QPushButton *reset;
    QDoubleSpinBox *fov,*tone;
    QSlider *weight;
    QScrollArea *bank;
#include "bank_controls.inl"
#include "graph_outliner.inl"
    QMap<QString,QTreeWidgetItem*> bankItems;
    QList<CQSlider*> sliders;
    QGroupBox *lens;
    QString bankId;
    QLabel *value,*selected;
    QAction *play,*loop,*mute;
    int repeatMode=0;
    bool reversePreview=false;
    void updateRepeat(){
        const char *images[]={"cp_play_once","cp_play_loop","cp_play_bounce"};
        const QString labels[]={tr("Play Once"),tr("Play Loop"),tr("Play Bounce")};
        loop->setIcon(icon(images[repeatMode]));loop->setText(labels[repeatMode]);
        loop->setToolTip(labels[repeatMode]+tr(" (click to cycle Once, Loop, Bounce)"));
    }
    MovieExport *movie=0;
    PreviewMix audio;
    NarrationTake *take=nullptr;
    bool inGame=false;
    GameCommand gameCommand=NoGameCommand;
    GameRecordSettings recordSettings;
    QVector<GameCameraSample> gameSamples;
    GameTakeTracks gameTracks;
    QString takeName,recordShot;
    CameraPose gamePose={};
    QAction *drawInGame,*teleportFov,*gameMode;
    void clipsReady(){
        // Session settings carry across structural reloads (refinement_controls.inl).
        const bool structural=ClipHistory::journal.switched;
        if(!structural){sessionSettingNames.clear();carriedSessionSettings.clear();savedSessionSettings.clear();sessionSettingsSaved=false;}
        restoreClipView();
        seedShotLevel();
        if(structural && restoreSessionSettings())sessionSettingsChanged();
        int unavailable=0;
        for(auto &c:s.clips)if(c.lane && !waves.contains(c.wave))++unavailable;
        mute->setProperty("hadWaves",!waves.isEmpty());
        mute->setChecked(waves.isEmpty() || !qgetenv("SFM_QT_SILENT").isEmpty());
        const QString dest=QString::fromLocal8Bit(qgetenv("SFM_QT_MOVIE"));
        static bool firstOpen=true;
        if(firstOpen){
            firstOpen=false;
            QString path=QString::fromLocal8Bit(qgetenv("SFM_QT_ADJUSTMENTS"));
            if(!path.isEmpty()){
                auto error=loadProject(path);
                if(!error.isEmpty()){
                    if(dest.isEmpty())QMessageBox::warning(this,tr("Open adjustments"),error);
                    else{
                        QFile log("sfm-movie.log");
                        if(log.open(QIODevice::WriteOnly|QIODevice::Append))log.write(("Qt adjustments: "+error+"\n").toLocal8Bit());
                        closed=true;return;
                    }
                }
            }
        }
        if(ExportTeam::helperIndex()){
            helper=std::make_unique<ExportTeam>();
            if(!helper->join() || !helper->index)closed=true;
        }else if(HdrExport::worker()){
            HdrExport::Request job;
            if(!job.load()){
                HdrExport::report(tr("Invalid HDR 3 export request or frame range."));closed=true;return;
            }
            layoffShotOverlay=job.shotOverlay<0?-1:int(job.shotOverlay!=0);
            beginMovie(job.path,job.first,job.stop,job.mix,true,job.width,job.height,job.poster,
                       job.dpi,job.layout,job.depth,job.encoding,job.cuts);
            layoffShotOverlay=-1;
        }else if(!dest.isEmpty()){
            int count=qgetenv("SFM_QT_COUNT").toInt();
            if(count<=0 || count>s.count-s.frame)closed=true;
            else{
                bool poster=qgetenv("SFM_QT_POSTER")=="1";
                int width=qgetenv("SFM_QT_OUTPUT_WIDTH").toInt(),height=qgetenv("SFM_QT_OUTPUT_HEIGHT").toInt();
                beginMovie(dest,s.frame,s.frame+(poster?1:count),!mute->isChecked(),true,width,height,poster,poster?exportDpi():0,poster?0:qgetenv("SFM_QT_STEREO").toInt(),qgetenv("SFM_QT_DEPTH")=="1",MovieEncoding::unattended());
            }
        }
        mute->setToolTip(unavailable?tr("Mute session mix (%1 missing or unsupported clips)").arg(unavailable):tr("Mute session mix"));
        mute->setProperty("toolTipExtra",unavailable?tr("\n%1 missing or unsupported clips").arg(unavailable):QString());
    }
    void sound(){
        if(!running || mute->isChecked())audio.stop();
        else if(!audio.play(timeline->playBounds().second,timeline->playBounds().first,reversePreview,{},0,0,qAbs(shuttle.rate)))statusBar()->showMessage(tr("Could not open audio output."),5000);
    }
    QUndoStack history;
    bool restoredUnsaved=false,loadedAdjustments=false;
    bool cleanProject()const{return history.isClean() && !restoredUnsaved;}
    void savedProject(){
        SessionRecovery::finish();
        recordSavedSessionSettings();
        auto &j=ClipHistory::journal;
        ++j.generation;
        // Saving may reserialize IDs. Undo and redo should still recognize
        // the saved state when returning to the same snapshot.
        if(!history.index() && j.floor.file)j.floor.generation=j.generation;
        else if(!history.index() && !loadedAdjustments && j.basis.file){
            j.basis.generation=j.generation;
            if(!j.back.isEmpty() && j.back.last().to.file==j.basis.file)
                j.back.last().to.generation=j.generation;
            if(!j.forward.isEmpty() && j.forward.last().from.file==j.basis.file)
                j.forward.last().from.generation=j.generation;
        }
        restoredUnsaved=false;history.setClean();dirty(true);
    }
    QElapsedTimer timer;
    QAction *fixedFps=nullptr;
    qint64 playbackFrame=0;
    Shuttle shuttle;
    void syncPlaybackClock(){
        if(!running || !fixedFps->isChecked()){QtEngineFrameSync(0);return;}
        if(!QtEngineFrameSync(float(s.fps))){
            QSignalBlocker block(fixedFps);fixedFps->setChecked(false);
            statusBar()->showMessage(tr("The engine could not enable fixed frame playback."),5000);
        }
    }
    qint64 start=0;
    int shown=-1,lastShot=-2,lastRevision=-1,lastClipRevision=-1;
    bool running=false,closed=false,syncing=false;
    int reviewReturn=-1;
    float mutedEngineVolume=-1;
    QAction *reviewAction=nullptr,*recordStateAction=nullptr;
    bool preferMotionEditor=true;
    int activeLayout=1;
    ScreencastSlides *slides=nullptr;
    // A fresh session may restore Graph mode without invoking graphMode().
    // Structural undo/redo reloads must not flatten the restored layers again.
    bool firstGraphActivation=!ClipHistory::journal.switched;
    QString control,project;
    QByteArray nextFile,nextMap;
    bool openRequested=false,closeRequested=false;
    // A menu script waiting for inserted models to be written into the session.
    // Static: the reload that writes them replaces this Editor instance.
    static inline QString deferredScript,deferredObject;static inline void *deferredFilm=nullptr;static inline int deferredTicks=0;
    int nextFrame=0;
    QMap<int,QTreeWidgetItem*> models;
    QByteArray lastItems;
    QSettings settings;
    ScreencastTool *screencast=nullptr;
    OptionsPanel *optionsPanel=nullptr;
    QAction *snapTargetsAction=nullptr,*snapFramesAction=nullptr;
    QMap<QString,std::function<void(bool)>> timelineFlagSetters;
    explicit Editor(EditorFrame *frame,QList<QWidget*> &detached):QMainWindow(frame),settings(HdrExport::settingsPath(),QSettings::IniFormat){
        TimeDisplay::globalMode=TimeDisplay::read(settings,"Global",TimeDisplay::Timecode);
        // QMainWindow sets Qt::Window even when given a parent.
        setWindowFlags(Qt::Widget);
        setObjectName("SFMMainWindow");
        editorStatus=new EditorStatusBar(this);
        setStatusBar(editorStatus);
        frame->setWindowModified(false);
        documentTitle();
        resize(frame->size());
        activeLayout=qBound(1,settings.value("ActiveLayout",1).toInt(),10);
        workspace=new PanelWorkspace(this);setCentralWidget(workspace);
        slides=new ScreencastSlides(settings,this);
        workspace->registerPage(PanelWorkspace::Slides,slides);
        workspace->registerPage(PanelWorkspace::Scripts,new ScriptPage);
        installHistory();
        community=new WorkshopItems::CommunityPanel(settings,[this]{pause();});
        workspace->registerPage(PanelWorkspace::Workshop,community);
        QWidget *second=new QWidget;workspace->registerPage(PanelWorkspace::Secondary,second);
        QVBoxLayout *secondaryLayout=new QVBoxLayout(second);
        secondaryLayout->setContentsMargins(3,3,3,3);secondaryLayout->setSpacing(2);
        secondary=new Viewport(true);secondaryLayout->addWidget(secondary);
        QWidget *ase=new QWidget;ase->setObjectName("QAnimationSetEditor");
        workspace->registerPage(PanelWorkspace::Sets,ase);
        QVBoxLayout *a=new QVBoxLayout(ase);a->setContentsMargins(1,1,1,1);a->setSpacing(1);
        auto toolbar=new QHBoxLayout;toolbar->setSpacing(2);a->addLayout(toolbar);
        auto button=[&](QString key,QString tip){
            auto tool=new QToolButton;auto images=icon(key);
            QPixmap active("tools:images/sfm/icon_"+key+"_activated.png");
            if(!active.isNull())images.addPixmap(active,QIcon::Active);
            tool->setIcon(images);tool->setIconSize(QSize(40,32));
            tool->setFixedSize(40,32);tool->setToolTip(tip);tool->setPopupMode(QToolButton::InstantPopup);
            toolbar->addWidget(tool);return tool;
        };
        auto plus=button("cp_plus_menu",tr("Add"));
        auto addMenu=aseCreateMenu=new QMenu(plus);plus->setMenu(addMenu);
        addMenu->addAction(tr("Create Animation Set for New Camera"),this,[this]{createCameraAnimationSet();});
        addMenu->addAction(tr("Create Animation Set for New Light"),this,[this]{createLightAtSceneCamera();});
        addMenu->addAction(tr("Create Animation Set for New Model"),this,SLOT(newModel()));
        addMenu->addAction(tr("Create Animation Set for New Particle System"),this,SLOT(newParticle()));
        addMenu->addAction(tr("Create Animation Set(s) for Existing Element(s)"),this,SLOT(createExistingSets()));
        // OnAboutToShowPlusMenu: the five create entries need a current shot.
        connect(addMenu,&QMenu::aboutToShow,this,[this]{
            for(auto action:aseCreateMenu->actions()){if(action->isSeparator())break;action->setEnabled(s.shotId!=-1);}
        });
        addMenu->addSeparator();
        createPresetAction=addMenu->addAction(tr("Create Preset"),this,SLOT(createFacePreset()));
        createPresetAction->setEnabled(false);
        filter=new QLineEdit;filter->setPlaceholderText(tr("Filter"));toolbar->addWidget(filter,1);
        filter->setClearButtonEnabled(true);
        auto filterColors=filter->palette();
        filterColors.setColor(QPalette::PlaceholderText,QColor(165,165,165));
        filter->setPalette(filterColors);
        filter->setToolTip(tr("Filter by set and control names (Ctrl+F). Enter or Shift+Enter moves between matches. Ctrl+Enter selects all matches. Ctrl+Shift+Enter adds them. Escape clears."));
        initFilterActions(toolbar);
        auto findSet=new QShortcut(QKeySequence::Find,ase);
        findSet->setContext(Qt::WidgetWithChildrenShortcut);
        connect(findSet,&QShortcut::activated,this,[this]{filter->setFocus();filter->selectAll();});
        auto gear=button("gear",tr("Tools"));
        auto aseTools=new QMenu(gear);gear->setMenu(aseTools);
        pasteSetsAction=aseTools->addAction(tr("Paste Animation Set(s)"),this,SLOT(pasteSets()));
        pasteSetsAction->setEnabled(Transfer::buffer.sets());
        connect(aseTools,&QMenu::aboutToShow,this,[this]{pasteSetsAction->setEnabled(Transfer::buffer.sets());});
        aseTools->addSeparator();
        initSceneViews(aseTools);
        showVis=aseTools->addAction(tr("Show 'Visible' Column"));
        showSelect=aseTools->addAction(tr("Show 'Selectable' Column"));
        for(auto action:{showVis,showSelect})action->setCheckable(true);
        showVis->setChecked(settings.value("AnimationSetEditor/visible",true).toBool());
        showSelect->setChecked(settings.value("AnimationSetEditor/selectable",true).toBool());
        // Retail gear menu (animsetedit ctor) ends at the two column toggles.
        // The x64 entries follow after a separator: details, layout, presets.
        aseTools->addSeparator();
        transformDetails=aseTools->addAction(tr("Show Transform Details"));
        transformDetails->setCheckable(true);
        transformDetails->setChecked(settings.value("AnimationSetEditor/TransformDetails",false).toBool());
        connect(transformDetails,SIGNAL(toggled(bool)),this,SLOT(toggleTransformDetails(bool)));
        side=new AnimationSetSplitter(aseTools,settings);a->addWidget(side,1);
        sets=new AnimationTree;sets->setHeaderHidden(true);side->addWidget(sets);
        // Retail: the tree is NoFocus and CQAnimationSetEditor is StrongFocus.
        // A tree click focuses the panel; sets->setFocus()/hasFocus() follow.
        ase->setFocusPolicy(Qt::StrongFocus);sets->setFocusProxy(ase);
        sets->setMinimumWidth(96);
        connect(showVis,SIGNAL(toggled(bool)),this,SLOT(setColumns()));
        connect(showSelect,SIGNAL(toggled(bool)),this,SLOT(setColumns()));
        setColumns();
        connect(sets,SIGNAL(branchSelectability(QList<QByteArray>,bool)),this,SLOT(changeBranchSelectability(QList<QByteArray>,bool)));
        connect(sets,SIGNAL(groupSelectability(QByteArray,bool)),this,SLOT(changeGroupSelectability(QByteArray,bool)));
        auto setShortcut=[&](const char *shortcut,void (Editor::*member)()){
            auto key=new QShortcut(QKeySequence(shortcut),ase);
            key->setContext(Qt::WidgetShortcut);
            key->setAutoRepeat(false);
            connect(key,&QShortcut::activated,this,member);
        };
        setShortcut("Ctrl+C",&Editor::copySets);setShortcut("Ctrl+X",&Editor::cutSets);
        setShortcut("Ctrl+D",&Editor::duplicateSets);
        setShortcut("Delete",&Editor::deleteSets);
        // CQAnimationSetEditor constructor settings keys. Attach the same
        // actions to the panel so bindings also work with the menus closed.
        auto aseBinding=[this,ase](QAction *action,const char *name){
            action->setObjectName(name);action->setProperty("aseCommand",true);
            action->setAutoRepeat(false);
            if(action==pasteSetsAction){
                action->setShortcut(QKeySequence::Paste);
                action->setShortcutContext(Qt::WidgetShortcut);ase->addAction(action);
            }else{
                action->setShortcutContext(Qt::WidgetWithChildrenShortcut);ase->addAction(action);
            }
            registerBinding(action,tr("Animation Set Editor"),true);
        };
        const char *creationKeys[]={"CreateAnimationSetForNewCamera","CreateAnimationSetForNewLight",
            "CreateAnimationSetForNewModel","CreateAnimationSetForNewParticleSystem",
            "CreateAnimationSetForExistingElement","CreatePreset"};
        int creationIndex=0;
        for(auto action:addMenu->actions())if(!action->isSeparator() && creationIndex<6)
            aseBinding(action,creationKeys[creationIndex++]);
        // x64 entry, added after the retail keys above are assigned. Above the
        // separator, so both the "+" and right-click menus list it.
        auto mapSets=new QAction(tr("Create Animation Sets for Map Entities"),addMenu);
        for(auto action:addMenu->actions())if(action->isSeparator()){addMenu->insertAction(action,mapSets);break;}
        connect(mapSets,&QAction::triggered,this,[this]{createMapEntitySets();});
        aseBinding(pasteSetsAction,"PasteAnimationSets");
        aseBinding(hiddenControls,"ToggleHiddenControls");aseBinding(sceneHierarchy,"ToggleSceneHierarchy");
        aseBinding(showVis,"ShowVisibleColumn");aseBinding(showSelect,"ShowSelectableColumn");
        aseBinding(transformDetails,"ShowTransformDetails");
        connect(sets,SIGNAL(lockClicked(QString,int)),this,SLOT(toggleSceneLock(QString,int)),Qt::QueuedConnection);
        connect(sets,SIGNAL(lockDropped(QString,QString,bool,int)),this,SLOT(dropLock(QString,QString,bool,int)),Qt::QueuedConnection);
        connect(sets,&AnimationTree::setsReordered,this,[this](const QString &target,bool below){dropSetOrder(target,below);},Qt::QueuedConnection);
        sets->setIndentation(14);sets->setAlternatingRowColors(false);sets->setIconSize(QSize(14,14));
        presetSplit=new QSplitter(Qt::Vertical);side->addWidget(presetSplit);
        presetSplit->setObjectName("AnimationSetEditorVerticalSplitter");presetSplit->setHandleWidth(8);
        presetSplit->setProperty("handleDelta",-12);
        side->setCollapsible(0,false);side->setCollapsible(1,true);
        QWidget *inspector=new QWidget;presetSplit->addWidget(inspector);
        inspector->setMinimumWidth(115);inspector->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
        QVBoxLayout *ins=new QVBoxLayout(inspector);ins->setContentsMargins(1,1,1,1);
        selected=new QLabel(tr("Select a control"));ins->addWidget(selected);selected->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        initPresets(aseTools);initProcedural();initModelControls(ins);
        bank=new QScrollArea;bank->setObjectName("QAnimationSetControlSliderBox");
        bank->setStyleSheet("QScrollArea#QAnimationSetControlSliderBox {border:1px solid #414141;background:#262627;}");
        bank->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);bank->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        bank->setMinimumHeight(90);bank->setWidgetResizable(true);ins->addWidget(bank,1);
        QHBoxLayout *slider=new QHBoxLayout;ins->addLayout(slider);
        weight=new QSlider(Qt::Horizontal);weight->setRange(0,1000);weight->setEnabled(false);slider->addWidget(weight);
        value=new QLabel;slider->addWidget(value);
        reset=new QPushButton(tr("Reset control"));ins->addWidget(reset);
        properties=new QPushButton(tr("Light properties..."));ins->addWidget(properties);
        deleteLight=new QPushButton(tr("Delete light"));ins->addWidget(deleteLight);
        connect(properties,SIGNAL(clicked()),this,SLOT(editLight()));
        connect(deleteLight,SIGNAL(clicked()),this,SLOT(removeLight()));
        connect(reset,SIGNAL(clicked()),this,SLOT(resetControl()));
        connect(sets,SIGNAL(itemDoubleClicked(QTreeWidgetItem*,int)),this,SLOT(particleClicked(QTreeWidgetItem*)));
        connect(sets,SIGNAL(itemSelectionChanged()),this,SLOT(motionRowsChanged()));
        connect(sets,SIGNAL(currentItemChanged(QTreeWidgetItem*,QTreeWidgetItem*)),this,SLOT(treeChanged()));
        connect(sets,SIGNAL(visibilityClicked(QTreeWidgetItem*)),this,SLOT(toggleModel(QTreeWidgetItem*)));
        connect(weight,SIGNAL(valueChanged(int)),this,SLOT(adjustWeight(int)));
        connect(weight,SIGNAL(sliderPressed()),this,SLOT(startSlider()));
        connect(weight,SIGNAL(sliderReleased()),this,SLOT(endSlider()));
        connect(filter,&QLineEdit::textChanged,this,&Editor::search);
        lens=new QGroupBox(tr("Shot camera"));ins->addWidget(lens);
        QFormLayout *form=new QFormLayout(lens);
        form->setRowWrapPolicy(QFormLayout::WrapLongRows);form->setContentsMargins(3,4,3,3);form->setSpacing(2);
        fov=new PropertyNumbers::Decimal;fov->setRange(1,179);fov->setSingleStep(1);
        tone=new PropertyNumbers::Decimal;tone->setRange(0,100);tone->setSingleStep(.05);tone->setDecimals(3);
        form->addRow(tr("Field of view"),fov);form->addRow(tr("Tone map scale"),tone);
        QPushButton *resetCamera=new QPushButton(tr("Clear lens overrides"));form->addRow(resetCamera);
        connect(resetCamera,SIGNAL(clicked()),this,SLOT(resetLens()));
        connect(fov,SIGNAL(editingFinished()),this,SLOT(changeLens()));
        connect(tone,SIGNAL(editingFinished()),this,SLOT(changeLens()));
        ins->setSpacing(2);
        initElements();
        QWidget *primary=new QWidget;workspace->registerPage(PanelWorkspace::Primary,primary);
        QVBoxLayout *view=new QVBoxLayout(primary);view->setContentsMargins(3,3,3,3);view->setSpacing(2);
        viewport=new Viewport;view->addWidget(viewport);
        buildHandles(view,secondaryLayout);
        for(auto *panel:{viewport,secondary})buildCameraMenu(panel);
        console=new ConsolePanel;workspace->registerPage(PanelWorkspace::Console,console);
        connect(workspace,SIGNAL(activated(int)),this,SLOT(panelActivated(int)));
        QWidget *strip=new QWidget;
        strip->setObjectName("TimestripEditor");workspace->registerPage(PanelWorkspace::Timeline,strip);
        QVBoxLayout *layout=new QVBoxLayout(strip);layout->setContentsMargins(2,0,2,2);layout->setSpacing(0);
        auto tools=stripControls=new StripControls;layout->addWidget(tools);
        auto tool=[&](const QString &key,const QString &tip,bool checkable){
            QIcon image=icon(key);
            image.addFile("tools:images/sfm/icon_"+key+"_activated.png",QSize(32,32),QIcon::Normal,QIcon::On);
            // createcontrols_19e950.cpp supplies *_disabled art where it exists (Up).
            if(QFile::exists("tools:images/sfm/icon_"+key+"_disabled.png"))
                image.addFile("tools:images/sfm/icon_"+key+"_disabled.png",QSize(32,32),QIcon::Disabled);
            QToolButton *b=new QToolButton;b->setFixedSize(32,32);b->setIconSize(QSize(32,32));
            b->setCheckable(checkable);b->setAutoRaise(true);b->setIcon(image);b->setToolTip(tip);
            b->setParent(tools);return b;
        };
        modes=new QButtonGroup(this);
        // The shortcut suffixes come from the Windows menu actions (RetailToolTip).
        modes->addButton(tool("mode_timeline",tr("Clip Editor"),true),0);
        modes->addButton(tool("mode_motioneditor",tr("Motion Editor"),true),1);
        modes->addButton(tool("mode_grapheditor",tr("Graph Editor"),true),2);
        modes->button(0)->setChecked(true);refreshRecordHint();
        connect(modes,SIGNAL(idClicked(int)),this,SLOT(editorMode(int)));
        for(int i=0;i<3;++i)modes->button(i)->move(i*32,4);
        auto marker=tool("bookmark",tr("Bookmarks"),false);
        connect(marker,SIGNAL(clicked()),this,SLOT(addBookmark()));
        marker->setFixedWidth(40);marker->setPopupMode(QToolButton::MenuButtonPopup);
        auto markOptions=new QMenu(marker);marker->setMenu(markOptions);
        // OnAboutToShowBookmarkMenu 0x19e590 shows CQBookmarkManager's full menu,
        // the same one as the bookmark ruler. Hand over to that menu.
        markOptions->addAction(tr("Bookmarks"))->setEnabled(false);
        connect(markOptions,&QMenu::aboutToShow,this,[this,marker,markOptions]{
            QTimer::singleShot(0,markOptions,&QMenu::close);
            const QPoint at=marker->mapToGlobal(QPoint(0,marker->height()));
            QMetaObject::invokeMethod(this,[this,at]{timeline->markMenu(-1,s.frame,at,false);},Qt::QueuedConnection);
        });
        auto groups=tool("cp_plus_menu",tr("Add Track Group"),false);groups->setFixedWidth(40);
        auto groupOptions=new QMenu(groups);groups->setMenu(groupOptions);groups->setPopupMode(QToolButton::InstantPopup);
        groupOptions->addAction(tr("Add Track Group..."),this,[this]{editTrackStructure(TrackGroupEdit::AddGroup,{},0);});
        groupOptions->addAction(tr("New Sound Track..."),this,SLOT(newSoundTrack()));
        // OnAboutToShowAddTrackgroupMenu 0x16e950: film and overlay clips at the head.
        groupOptions->addSeparator();
        // Film clips go through the existing shot-insertion dialog; overlay
        // clips are new film clips at the head, as AddOverlayToTrack does.
        auto addFilmClip=groupOptions->addAction(tr("Add Film Clip"),this,[this]{browserAddShot();});
        auto addOverlayClip=groupOptions->addAction(tr("Add Overlay Clip"),this,[this]{importOverlayClips(s.frame);});
        addOverlayClip->setObjectName("ImportOverlays");
        connect(groupOptions,&QMenu::aboutToShow,this,[this,addFilmClip,addOverlayClip]{
            const bool ok=s.count>0 && !movie && !take && !inGame && !openRequested;
            addFilmClip->setEnabled(ok);addOverlayClip->setEnabled(ok);
        });
        auto up=tool("timeline_up",tr("Up"),false);tools->up=up;
        up->setObjectName("TimelineUp");up->setEnabled(false);
        auto repeatButton=tool("cp_play_once",tr("Play Once"),false);repeatButton->setDefaultAction(loop);
        auto muteButton=tool("mute",tr("Mute"),true);muteButton->setDefaultAction(mute);
        // createcontrols_19e950.cpp:63-74: fixed tips, not the cycling action text.
        RetailToolTip::bind(repeatButton,tr("Play Repeat - Once, Loop, Bounce"),loop);
        RetailToolTip::bind(muteButton,tr("Mute"),mute);
        auto snapButton=tool("snap",tr("Snap"),true);
        auto snapFrameButton=tool("snap_frame",tr("Snap Frame"),true);
        headLock=tool("timeline_head",tr("Toggle Playhead Locked"),true);
        auto timelineTools=tool("gear",tr("Tools"),false);
        timelineTools->setFixedWidth(40);// unk_19dad0 0x19dad0: the strip gear is 40 px wide.
        auto stripOptions=new QMenu(timelineTools);
        timelineTools->setMenu(stripOptions);timelineTools->setPopupMode(QToolButton::InstantPopup);
        insertKey=tool("grapheditor_newkey_linear",tr("Add Key at Head"),false);
        removeKey=tool("grapheditor_xxx",tr("Delete selected keys (Delete). Alt+Delete removes keys without changing playback."),false);
        // Numeric fields retain the retail width and share the main strip.
        auto number=[&](const QString &name,const QString &tip){
            auto box=new CQGraphEditorLineEdit;
            PropertyNumbers::expressionMenu(box);
            box->setPlaceholderText(name);box->setAccessibleName(name);
            box->setToolTip(tip+tr("\nRight-click for Math. Enter applies the edit. Escape cancels it."));
            connect(box,&CQGraphEditorLineEdit::cancelled,this,[this]{refreshGraphNumbers();timeline->setFocus();});
            auto colors=box->palette();
            colors.setColor(QPalette::PlaceholderText,QColor(160,160,160));box->setPalette(colors);
            box->setFixedSize(60,20);box->setAlignment(Qt::AlignRight);box->setMaxLength(48);
            box->setParent(tools);connect(box,SIGNAL(editingFinished()),this,SLOT(commitGraphNumber()));
            return box;
        };
        graphTime=number(tr("Frame"),tr("Shot frame. Try 12 or +=2."));
        graphValue=number(tr("Value"),tr("Key value in original units. Try 0.5 or *=2."));
        graphTime->setObjectName("graphTime");graphValue->setObjectName("graphValue");
        graphBar=stripOptions->addMenu(tr("Graph Tools"));
        graphBar->setObjectName("GraphTools");
        tools->more=new QToolButton(tools);
        tools->more->setText(QStringLiteral("\u00bb"));
        tools->more->setToolTip(tr("Graph Tools"));
        tools->more->setPopupMode(QToolButton::InstantPopup);
        tools->more->setMenu(graphBar);
        auto action=[&](QString name,QString label,bool check){
            auto image=icon(name);
            if(check)image.addFile("tools:images/sfm/icon_"+name+"_activated.png",QSize(32,32),QIcon::Normal,QIcon::On);
            auto a=graphBar->addAction(image,label);
            a->setCheckable(check);a->setObjectName(name);
            auto b=new QToolButton(tools);
            b->setAutoRaise(true);b->setFixedSize(32,32);b->setIconSize(QSize(32,32));
            b->setDefaultAction(a);tools->graphButtons.append(b);
            connect(a,&QAction::triggered,this,&Editor::graphAction);return a;
        };
        auto primaryGraphModes=new QActionGroup(this);
        const char *toolsById[]={"select","move","pan","scale","zoom"};
        const QString hints[]={tr("Select (Q)"),tr("Move (W or middle drag)"),tr("Pan (E or Alt+middle drag)"),
                               tr("Scale (R or Ctrl+right drag)"),tr("Zoom (T or Alt+right drag)")};
        for(int i=0;i<5;++i){
            graphModes[i]=action(QString("grapheditor_")+toolsById[i],hints[i],true);
            primaryGraphModes->addAction(graphModes[i]);
        }
        graphModes[0]->setChecked(true);graphBar->addSeparator();
        for(int i=0;i<8;++i)
            graphShapes[i]=action(Timestrip::shapeIcon(i),tr("%1 (%2)").arg(Timestrip::shapeName(i)).arg(i+1),false);
        graphBar->addSeparator();
        graphOffset=action("grapheditor_offset",tr("Toggle offset mode"),true);
        graphAuto=action("grapheditor_autoframe",tr("Automatically frame curves on selection (F to frame now)"),true);
        graphAuto->setChecked(true);
        graphNormalize=action("grapheditor_unitize",tr("Normalize curve display"),true);
        int savedNewKey=qBound(0,settings.value("GraphNewKeyMode",0).toInt(),3);
        tools->keyLabel=new QLabel(tr("Keymode"),tools);
        graphNewKey=tools->keyChoice=new QToolButton(tools);
        graphNewKey->setObjectName("newKeyMode");
        graphNewKey->setPopupMode(QToolButton::InstantPopup);
        graphNewKey->setToolButtonStyle(Qt::ToolButtonTextOnly);
        {
            // CreateTabbedToolButton_69cca0(100x32, icon_cp_keymode / _activated),
            // createwidgets_d54c0.cpp:58-60. Text-only like retail.
            QIcon keyIcon;const QSize keySize(100,32);
            const QString off="tools:images/sfm/icon_cp_keymode.png",on="tools:images/sfm/icon_cp_keymode_activated.png";
            keyIcon.addFile(off,keySize,QIcon::Normal,QIcon::Off);keyIcon.addFile(on,keySize,QIcon::Normal,QIcon::On);
            keyIcon.addFile(off,keySize,QIcon::Selected,QIcon::Off);keyIcon.addFile(on,keySize,QIcon::Selected,QIcon::On);
            graphNewKey->setIcon(keyIcon);graphNewKey->setIconSize(keySize);graphNewKey->setFixedSize(keySize);
        }
        graphNewKey->setToolTip(tr("Interpolation for new graph keys"));
        graphBar->addSeparator();
        auto keyModes=graphBar->addMenu(tr("New Key Mode"));
        auto choices=new QActionGroup(keyModes);
        for(int i=0;i<4;++i){
            auto choice=keyModes->addAction(newKeyLabel(i));
            choice->setCheckable(true);choices->addAction(choice);
            choice->setChecked(savedNewKey==i);
            connect(choice,&QAction::triggered,this,[this,i]{timeline->setNewKeyMode(i);timeline->setFocus();});
        }
        graphNewKey->setMenu(keyModes);graphNewKey->setText(newKeyLabel(savedNewKey));
        allFrames=tool("timeselectionmode",QString(),true);
        // unk_19e040.cpp 0x19e2c0: the tooltip names the current attachment state. The button's
        // checked state mirrors motionDefaults.selection.relative (creation, toggleTimeAttachment,
        // motionAttached and preset restore all set it), so toggled keeps the text in step.
        connect(allFrames,&QToolButton::toggled,allFrames,[button=allFrames](bool attached){
            button->setToolTip(attached?tr("Timeselection Mode: Attached to Head"):tr("Timeselection Mode: Detached from Head"));
        });
        allFrames->setChecked(motionDefaults.selection.relative);
        allFrames->setToolTip(motionDefaults.selection.relative?tr("Timeselection Mode: Attached to Head"):tr("Timeselection Mode: Detached from Head"));
        auto writeModeButton=new QToolButton(tools);
        writeModeButton->setObjectName("motionWriteMode");
        writeModeButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
        writeModeButton->setPopupMode(QToolButton::InstantPopup);
        writeModeButton->setText(tr("Transform"));
        {
            // createcontrols_19e950.cpp:126-136: m_pModeButton is a 100x32
            // CreateTabbedToolButton_69cca0 with the keymode art, text-only.
            QIcon modeIcon;const QSize modeSize(100,32);
            const QString off="tools:images/sfm/icon_cp_keymode.png",on="tools:images/sfm/icon_cp_keymode_activated.png";
            modeIcon.addFile(off,modeSize,QIcon::Normal,QIcon::Off);modeIcon.addFile(on,modeSize,QIcon::Normal,QIcon::On);
            modeIcon.addFile(off,modeSize,QIcon::Selected,QIcon::Off);modeIcon.addFile(on,modeSize,QIcon::Selected,QIcon::On);
            writeModeButton->setIcon(modeIcon);writeModeButton->setIconSize(modeSize);writeModeButton->setFixedSize(modeSize);
        }
        writeModeButton->setToolTip(tr("Transform rotates the path about the head pivot. Overwrite blends toward a pose. Offset preserves the path."));
        auto writeModeMenu=new QMenu(writeModeButton);
        writeModeButton->setMenu(writeModeMenu);
        axisMenu=new QComboBox;
        axisMenu->addItems(QStringList()<<"Position X"<<"Position Y"<<"Position Z"<<"Pitch"<<"Yaw"<<"Roll");
        axisMenu->setParent(tools);
        connect(axisMenu,SIGNAL(currentIndexChanged(int)),this,SLOT(selectControl()));
        connect(axisMenu,SIGNAL(activated(int)),this,SLOT(selectAxisRow(int)));
        curveName=new QLabel(tools);
        tools->marker=marker;tools->groups=groups;tools->head=headLock;tools->snap=snapButton;
        tools->frameSnap=snapFrameButton;tools->repeat=repeatButton;tools->mute=muteButton;tools->gear=timelineTools;
        tools->time=graphTime;tools->value=graphValue;tools->insert=insertKey;
        tools->remove=removeKey;tools->attach=allFrames;tools->writeMode=writeModeButton;tools->axis=axisMenu;tools->caption=curveName;
        tools->ready=true;tools->arrange();
        curveName->setMinimumWidth(10);curveName->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        timeline=new Timestrip(&history);
        timeline->setAcceptDrops(true);
        timeline->filmDrop=[this](QStringList ids,Timestrip::BinDrop dest,bool placed,bool shift){
            dropFilmRefs(ids,dest,placed,shift);
        };
        viewport->strip=timeline;secondary->strip=timeline;
        timeline->installWriteModeMenu(writeModeMenu);
        auto writeModeFallback=stripOptions->addMenu(tr("Write Mode"));
        timeline->installWriteModeMenu(writeModeFallback);
        connect(stripOptions,&QMenu::aboutToShow,this,[this,writeModeFallback]{writeModeFallback->menuAction()->setVisible(timeline->mode==1);});
        connect(timeline,&Timestrip::writeModeChanged,this,[this,writeModeButton](int mode){
            writeModeButton->setText(mode==3?tr("Transform"):mode==2?tr("Overwrite"):tr("Offset"));
        });
        timeline->configureRulers(settings,[this](int value){setTimeDisplay(value);});
        timeline->commitSynced=[this](ClipChanges edits,QMap<QString,int> starts,QString label,int follow){
            commitSyncedClips(edits,starts,label,follow);
        };
        timeline->commitEdge=[this](int i,ClipState state,float scale,bool before,QString label){
            commitClipEdge(i,state,scale,before,label);
        };
        timeline->changeAux=[this](int lane,int i,QString op,ClipState a,float scale){editAuxClip(lane,i,op,a,scale);};
        timeline->overlayProperties=[this](QString id,bool attached,bool remove){
            if(attached)filmOverlay(id,remove);else editMaterialOverlay(id);
        };
        timeline->addTrackClip=[this](int lane,int frame){insertTimelineClip(lane,frame);};
        timeline->soundXML=[this](QStringList ids){exportSoundXML(ids);};
        timeline->filmCleanup=[this](QStringList ids,QByteArray op){
            if(ids!=timeline->clipIds)return;
            if(op!="merge" && op!="reduce" && !op.startsWith("sample")){
                QStringList shots;
                for(const auto &c:s.clips)if(!c.lane && ids.contains(c.id))shots<<c.id;
                ids=shots;
            }
            if(op=="importAnimations" || op=="exportAnimations"){
                filmAnimations(ids,op=="exportAnimations");return;
            }
            cleanTimeline(ids,op);
        };
        timeline->reduceTarget=[this](QString id){
            if(!id.isEmpty())cleanTimeline({id},"reduce",id);
        };
        timeline->trimTarget=[this](QString id,bool group){
            if(!id.isEmpty())cleanTimeline({id},group?"trimGroup":"trimTrack",id);
        };
        timeline->groupUtility=[this](QString id,QByteArray op){if(!id.isEmpty())cleanTimeline({id},op,id);};
        timeline->soundsToSequence=[this](QStringList ids){if(!ids.isEmpty())cleanTimeline(ids,"sequence");};
        timeline->filmTrackCommand=[this](QByteArray op){
            if(op=="addFilm")browserAddShot();
            else if(op=="addOverlay")importOverlayClips(s.frame);
            else if(op=="editShotList")editShotList();
            else if(op=="exportShotList")exportShotList();
            else if(op=="sequence"){
                QStringList shots;for(const auto &c:s.clips)if(!c.lane)shots<<c.id;
                if(!shots.isEmpty())cleanTimeline(shots,"sequence");
            }else if(op=="renameMovie")renameActiveMovie();
        };
        timeline->cleanupSounds=[this](int lane){removeMutedSoundsFromTrack(lane);};
        timeline->editTrackStructure=[this](TrackGroupEdit::Op op,QString group,int lane){editTrackStructure(op,group,lane);};
        timeline->dragTrackRow=[this](QString group,int lane,QString anchor,bool after){dragTrackStructure(group,lane,anchor,after);};
        // Film strip throw (CMovieDoc::StartThrowWithScale): 0 pauses.
        // A throw never wraps: outside the play range, or at its end in the
        // throw direction, it pauses instead of using startShuttle's restart.
        timeline->filmStripThrow=[this](int rate){
            auto bounds=timeline->playBounds();
            const bool inside=rate>0?s.frame>=bounds.first && s.frame<bounds.second-1
                                    :s.frame>bounds.first && s.frame<bounds.second;
            if(!rate || !inside){if(running)pause();}else startShuttle(rate);
        };
        timeline->inspectTrackElement=[this](int handle,QString title){pinElement(handle,title);};
        timeline->cleanupSoundGroup=[this](QString id){removeMutedSoundsFromTrack(0,id);};
        timeline->clipboardAux=[this](QString op,int lane,int frame){auxClipboard(op,lane,frame);};
        timeline->batchAux=[this](QString op,QMap<QString,int> starts,bool mute){editAuxBatch(op,starts,mute);};
        timeline->transferAux=[this](Clip clip,int lane){moveTrackItems(clip,lane);};
        timeline->transferSounds=[this](int i,int lane){moveSoundsToTrack(i,lane);};
        Floating::strip=timeline;tools3d.timeline=timeline;layout->addWidget(buildClipBrowser());
        timeline->visibilityAction=new QAction(tr("Show/Hide Track Groups..."),timeline);
        auto visibility=timeline->visibilityAction;
        visibility->setObjectName("ToggleVisibilityTrackGroups");
        visibility->setShortcut(QKeySequence(Qt::Key_T));
        visibility->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        visibility->setAutoRepeat(false);
        registerBinding(visibility,tr("Clip Editor"),true);
        strip->addAction(visibility);
        connect(visibility,&QAction::triggered,this,&Editor::showTrackGroupVisibility);
        auto firstTool=stripOptions->actions().value(0);
        stripOptions->insertAction(firstTool,visibility);
        stripOptions->insertSeparator(firstTool);
        auto autoMarks=new QAction(tr("AutoKey Bookmarks Mode"),stripOptions);
        autoMarks->setObjectName("ToggleAutoKeyBookmarksMode");
        autoMarks->setCheckable(true);autoMarks->setChecked(Floating::autoKeyBookmarks);
        autoMarks->setStatusTip(tr("Add bookmarks at the Motion Editor selection edges when finishing an edit."));
        connect(autoMarks,&QAction::toggled,this,[](bool on){Floating::autoKeyBookmarks=on;});
        stripOptions->insertAction(firstTool,autoMarks);
        fixedFps=new QAction(tr("Engine Synced to Fixed FPS"),stripOptions);
        fixedFps->setObjectName("EngineSyncedToFixedFPS");
        fixedFps->setCheckable(true);
        fixedFps->setStatusTip(tr("Advance one movie frame per engine frame during playback."));
        connect(fixedFps,&QAction::toggled,this,[this]{
            if(running){start=playbackFrame;timer.restart();syncPlaybackClock();}
        });
        stripOptions->insertAction(firstTool,fixedFps);
        stripOptions->insertSeparator(firstTool);
        auto leave=stripOptions->addAction(tr("Up to Parent Clip"),timeline,&Timestrip::leaveShot);
        leave->setShortcut(QKeySequence("U"));leave->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        leave->setObjectName("ZoomOut");registerBinding(leave,tr("Clip Editor"),true);
        strip->addAction(leave);leave->setEnabled(false);
        connect(up,&QToolButton::clicked,leave,&QAction::trigger);RetailToolTip::bind(up,tr("Up"),leave);
        timeline->clipLevelChanged=[this,leave,up]{
            bool active=timeline->insideClip();
            up->setEnabled(active);leave->setEnabled(active && !timeline->mode);
            clipBrowserMode(timeline->mode);
        };
        clipUpAction=leave;
        timeline->filmPreview=[this](const QString &id){return browser?browser->preview(id):QPixmap();};
        // Retail Qt 0xd73a0/0xd74d0: full-width time strips with a fixed 200 px
        // outliner column between them (230 px was the VGUI SetGraphDisplayArea).
        // placeGraphOutliner overlays it on the timeline's canvas band.
        layout->addWidget(timeline,1);
        graphOutliner=new GraphCurveTree;
        graphOutliner->setParent(strip);
        graphOutliner->setItemDelegate(new GraphRowDelegate(graphOutliner));
        QWidget::setTabOrder(graphOutliner,timeline);
        timeline->geometryChanged=[this]{placeGraphOutliner();};
        graphOutliner->layerMenu=[this](QMenu &menu,QTreeWidgetItem *item,GraphCurveTree::RowCommands &commands){
            graphLayerMenu(menu,item,commands);
        };
        graphOutliner->picked=[this]{graphOutlinerPicked();};
        graphOutliner->frame=[this]{timeline->frameOutliner();};
        graphOutliner->returnFocus=[this]{timeline->setFocus();};
        connect(graphOutliner,&QTreeWidget::itemSelectionChanged,this,[this]{
            if(!graphOutlinerSyncing && timeline->mode==2)graphOutliner->queueSelection();
        });
        graphOutliner->setVisible(false);
        connect(timeline,SIGNAL(playbackRange(int,int)),this,SLOT(playbackRange(int,int)));
connect(timeline,SIGNAL(newKeyModeChanged(int)),this,SLOT(setNewKeyMode(int)));
connect(timeline,&Timestrip::graphToolbarChanged,this,[this](bool v){graphToolbarVisible=v;stripControls->showGraph=v;stripControls->arrange();});
        connect(timeline,&Timestrip::graphOutlinerChanged,this,[this](bool v){setGraphOutlinerShown(v);});
        connect(timeline,&Timestrip::graphToggleRequested,this,[this](int i){
            QAction *actions[]={graphOffset,graphAuto,graphNormalize};
            if(i>=0 && i<3)actions[i]->trigger();
        });
        connect(timeline,&Timestrip::graphRowsChanged,this,[this]{
            // Isolation changes the focused projection without changing the
            // control selection. Reflect it without starting a new selection.
            if(timeline->mode==2 && timeline->curve && timeline->curve->component){
                const QSignalBlocker block(axisMenu);
                axisMenu->setCurrentIndex(timeline->curve->componentIndex);
            }
            syncGraphOutlinerSelection();
            if(timeline->mode==2)refreshOutlinerCaption();
        });
        graphOutlinerVisible=settings.value("GraphEditor/ShowOutliner",true).toBool();
        if(timeline->graphOutlinerShown()!=graphOutlinerVisible)timeline->setGraphOutlinerShown(graphOutlinerVisible);
if(timeline->graphNewKeyMode()!=savedNewKey)timeline->setNewKeyMode(savedNewKey);
        connect(timeline,SIGNAL(bookmarkList()),this,SLOT(editBookmarks()));
        connect(timeline,&Timestrip::bookmarkSets,this,&Editor::editBookmarkSets);
        // Retail defaults each session; clear values older x64 builds saved.
        timeline->showSoundwave=false;settings.remove("MotionEditor/ShowSoundwave");
        connect(timeline,SIGNAL(soundwaveChanged(bool)),this,SLOT(storeSoundwave(bool)));
        connect(timeline,SIGNAL(sampleOperation(int)),this,SLOT(changeSampleRate(int)));
        connect(timeline,SIGNAL(filterSamples(bool)),this,SLOT(openSampleFilter(bool)));
        timeline->attachMotionMarks=true;settings.remove("MotionEditor/BookmarksAttachedToLogs");
        connect(timeline,SIGNAL(motionMarksAttached(bool)),this,SLOT(storeMarkAttachment(bool)));
        connect(timeline,SIGNAL(motionTiming(int)),this,SLOT(retimeMotion(int)));
        connect(timeline,SIGNAL(deleteSelectedMotion(bool)),this,SLOT(deleteMotion(bool)));
        connect(timeline,SIGNAL(copySelectedMotion()),this,SLOT(copyMotion()));
        connect(timeline,SIGNAL(pasteSelectedMotion()),this,SLOT(pasteMotion()));
        connect(timeline,SIGNAL(editing()),this,SLOT(stopPlayback()));
        connect(timeline,SIGNAL(enableKeyCurves(QString)),this,SLOT(enableInterpolation(QString)));
        connect(timeline,SIGNAL(logLayer(QString,bool)),this,SLOT(editLogLayer(QString,bool)));
        connect(timeline,&Timestrip::editLowerLayers,this,[this](QString id){
            auto problem=editLowerLayerKeys(id);
            if(!problem.isEmpty())QMessageBox::warning(this,tr("Edit Lower Layers"),problem);
        });
        connect(timeline,&Timestrip::flattenLayers,this,&Editor::flattenSelectedLayers);
        auto flattenOnSelect=new QAction(tr("Automatically Flatten Layers in Graph Editor"),this);
        timeline->automaticGraphFlatten=flattenOnSelect;
        flattenOnSelect->setCheckable(true);
        flattenOnSelect->setChecked(OptionsStore::open().value("GraphEditor/AutoFlatten",settings.value("GraphEditor/AutoFlatten",true)).toBool());
        flattenOnSelect->setStatusTip(tr("Merge the layers of selected tracks on Graph Editor entry and selection changes."));
        connect(flattenOnSelect,&QAction::toggled,this,[this](bool on){
            settings.setValue("GraphEditor/AutoFlatten",on);
            {QSettings opts=OptionsStore::open();opts.setValue("GraphEditor/AutoFlatten",on);}
            if(on)queueGraphFlatten();
            if(optionsPanel)optionsPanel->refreshLiveIfClean();
        });
        timeline->locked=settings.value("headIsLocked",true).toBool();
        headLock->setChecked(timeline->locked);
        timeline->headAction=new QAction(timeline->locked?tr("Unlock Head"):tr("Lock Head"),timeline);
        timeline->headAction->setObjectName("ToggleHeadLocked");
        connect(timeline->headAction,&QAction::triggered,headLock,&QToolButton::toggle);
        RetailToolTip::bind(headLock,tr("Toggle Playhead Locked"),timeline->headAction);
        connect(headLock,SIGNAL(toggled(bool)),this,SLOT(lockHead(bool)));
        connect(insertKey,SIGNAL(clicked()),this,SLOT(keyHere()));
        connect(removeKey,SIGNAL(clicked()),this,SLOT(removeHere()));
        connect(timeline,SIGNAL(graphToolPicked(int)),this,SLOT(graphToolPicked(int)));
        connect(timeline,SIGNAL(graphEntryChanged()),this,SLOT(refreshGraphNumbers()),Qt::QueuedConnection);
        connect(allFrames,SIGNAL(clicked()),this,SLOT(toggleTimeAttachment()));
        // CQTimestripEditor::CreateControls 0x19e950: global (category -1) action
        // "Timeselection Mode", id ToggleTimeSelectionMode, Unk_19e770 flips attach.
        {
            auto timeSelectionMode=new QAction(tr("Timeselection Mode"),this);
            timeSelectionMode->setObjectName("ToggleTimeSelectionMode");
            registerBinding(timeSelectionMode,tr("Desktop"),true);addAction(timeSelectionMode);
            connect(timeSelectionMode,&QAction::triggered,this,[this]{toggleTimeAttachment();});
        }
        connect(timeline,SIGNAL(motionAttached(bool)),allFrames,SLOT(setChecked(bool)));
        connect(timeline,SIGNAL(motionFalloffPicked(int,int)),this,SLOT(setMotionFalloff(int,int)));
        selectControl();
        connect(timeline,SIGNAL(shotProperties(int)),this,SLOT(shotProperties(int)));
        connect(timeline,SIGNAL(inspectClip(int)),this,SLOT(inspectClip(int)));
        connect(timeline,SIGNAL(speechClip(int)),this,SLOT(extractClip(int)));
        connect(timeline,SIGNAL(soundProperties(int)),this,SLOT(soundProperties(int)));
        connect(timeline,SIGNAL(narrate(int)),this,SLOT(narrateTrack(int)));
        connect(timeline,SIGNAL(addSoundAt(int,int)),this,SLOT(addSoundAt(int,int)));
        connect(&history,SIGNAL(indexChanged(int)),this,SLOT(refreshMonitor()));
        connect(timeline,SIGNAL(splitAt(int)),this,SLOT(splitClip(int)));
        connect(timeline,SIGNAL(structureClip(int,int)),this,SLOT(structureClip(int,int)));
        connect(timeline,SIGNAL(pasteClipHere(int,int)),this,SLOT(pasteClipHere(int,int)));
        connect(timeline,SIGNAL(seek(int)),this,SLOT(seek(int)));
        QMenu *file=menuBar()->addMenu(tr("&File"));
        // Retail captions and keys (createmenus_aa9f0.cpp:45-57): Save As... has none.
        migrateFileMenuBindings(settings);
        migrateMenuReorgBindings(settings);
        // File, Edit (undo and clipboard) and Help come from SharedMenus, the same
        // definition SessionHome uses. This table is what each command does here.
        QHash<QByteArray,std::function<void()>> handlers;
        handlers["NewDocument"]=[this]{newSession();};
        handlers["NewBlankStage"]=[this]{newSessionImpl(true);};
        handlers["OpenDocument"]=[this]{openSession();};
        handlers["SaveDocument"]=[this]{saveCurrent();};
        handlers["SaveAsDocument"]=[this]{saveSessionAs();};
        handlers["CloseDocument"]=[this]{
            if(movie || take || scriptRunning || inGame || openRequested)return;
            pause();
            if(!canLeave() || openRequested)return;
            closeRequested=openRequested=true;
        };
        handlers["LoadMap"]=[this]{loadMap();};
        handlers["ImportRenderSettings"]=[this]{importSettings(false);};
        handlers["ImportMovieSettings"]=[this]{importSettings(true);};
        handlers["ImportShotsFromSession"]=[this]{importShots();};
        handlers["ImportPackedSound"]=[this]{importPackedSound();};
        handlers["ImportSound"]=[this]{importSound();};
        handlers["ImportSequence"]=[this]{importSequence();};
        handlers["ImportModelAnimation"]=[this]{importModelAnimation();};
        handlers["ImportShotCameraAnimation"]=[this]{importCameraAnimation();};
        handlers["ExportMovie"]=[this]{exportMovie();};
        handlers["ExportPoster"]=[this]{exportPoster();};
        handlers["ExportImage"]=[this]{still();};
        handlers["ExportImageToClipboard"]=[this]{copyViewportImage();};
        handlers["ExportRenderSettings"]=[this]{exportSettings(false);};
        handlers["ExportMovieSettings"]=[this]{exportSettings(true);};
        handlers["ExportActiveSequence"]=[this]{exportTimelinePart({},ClipBindings::ExportSequence);};
        handlers["ExportEditedSession"]=[this]{exportDmx();};
        handlers["PackageWorkshopFiles"]=[this]{workshopPackage();};
        handlers["ExportSound"]=[this]{exportSound();};
        handlers["ExportFinalCutProXML"]=[this]{exportSoundXML({});};
        handlers["ExportShotList"]=[this]{exportShotList();};
        handlers["ExportModelAnimation"]=[this]{exportModelAnimation();};
        handlers["ExportShotCameraAnimation"]=[this]{exportCameraAnimation();};
        handlers["OpenAdjustments"]=[this]{load();};
        handlers["SaveAdjustments"]=[this]{save();};
        handlers["SaveAdjustmentsAs"]=[this]{saveAs();};
        handlers["QuitApplication"]=[this]{editorFrame->close();};
        handlers["Undo"]=[this]{routeEdit(4,true);};
        handlers["Redo"]=[this]{routeEdit(5,true);};
        for(int i=0;i<4;++i)handlers[QByteArray(i==0?"Cut":i==1?"Copy":i==2?"Paste":"Delete")]=[this,i]{routeEdit(i,true);};
        handlers["KeyboardShortcuts"]=[this]{openKeyboardShortcuts();};
        handlers["AboutSfm"]=[this]{aboutSfm();};
        handlers["AboutQt"]=[]{QApplication::aboutQt();};
        SharedMenus::Host host;
        host.window=this;
        host.command=[this,handlers](QMenu *menu,const QString &caption,const char *id,const QKeySequence &key)->QAction*{
            auto action=menu->addAction(caption);
            action->setObjectName(id);action->setShortcut(key);
            const QByteArray name(id);
            if(name=="Undo")undoClipAction=action;
            else if(name=="Redo")redoClipAction=action;
            else for(int i=0;i<4;++i)if(name==(i==0?"Cut":i==1?"Copy":i==2?"Paste":"Delete"))editCommands[i]=action;
            auto handler=handlers.constFind(name);
            if(handler==handlers.cend()){action->setEnabled(false);return action;}
            connect(action,&QAction::triggered,this,[run=handler.value()]{run();});
            return action;
        };
        host.recent=[this](QMenu *menu){recent=menu->addMenu(tr("Recent"));rememberSession();};
        host.recovery=[this](QMenu *menu){installRecovery(menu);setAcceptDrops(true);};
        host.dlc=[this](QMenu *menu){
            // mainwindow_file_r18.cpp:61-64 + OnAboutToShowFileMenu: Install/Uninstall per Steam DLC
            // (workshop_dlc.inl), with the <No DLC Available> placeholder when Steam lists none.
            WorkshopItems::installDlc(menu,this);
        };
        host.denyUndo=[this](int op){routeEdit(op,true);};
        host.fileBuilt=[this](QMenu *menu,QMenu *importMenu,QMenu *exportMenu){
            for(auto item:menu->actions())if(item->objectName()=="CloseDocument")
                connect(menu,&QMenu::aboutToShow,this,[this,item]{
                    item->setEnabled(!movie && !take && !scriptRunning && !inGame && !openRequested);
                });
            // Keep the two Settings pairs independently assignable even with identical captions.
            for(auto sub:{importMenu,exportMenu})for(auto item:sub->actions()){
                if(item->isSeparator())continue;
                item->setShortcutContext(Qt::ApplicationShortcut);
                item->setProperty("bindingGroup",sub->title());
                registerBinding(item,tr("Desktop"),true);
            }
        };
        host.community=[this](QMenu *menu){
            WorkshopItems::install(menu,this,settings,[this]{pause();});
            // Package Workshop Files sits with publishing. It was registered with the
            // Export group, so only its menu changes.
            QMenu *community=nullptr,*exportMenu=nullptr;
            for(auto item:menu->actions())if(item->menu()){
                if(item->menu()->title()==tr("Community"))community=item->menu();
                else if(item->menu()->title()==tr("Export"))exportMenu=item->menu();
            }
            if(community && exportMenu)for(auto packaged:exportMenu->actions())if(packaged->objectName()=="PackageWorkshopFiles"){
                exportMenu->removeAction(packaged);
                community->addSeparator();
                community->addAction(packaged);
                break;
            }
        };
        SharedMenus::buildFile(host,file);
        QMenu *edit=menuBar()->addMenu(tr("&Edit"));
        installEditCommands(edit,host);
        connect(&history,SIGNAL(indexChanged(int)),this,SLOT(editIndexChanged(int)));
        refreshEditMenu();
        connect(&history,SIGNAL(cleanChanged(bool)),this,SLOT(dirty(bool)));
        // Grouped submenus; captions are unchanged so saved shortcuts keep working.
        QMenu *createMenu=edit->addMenu(tr("Create"));
        createMenu->addAction(tr("New Camera from View..."),this,SLOT(newCamera()),QKeySequence("Ctrl+Shift+C"));
        createMenu->addAction(tr("New Light..."),this,SLOT(newLight()),QKeySequence("Ctrl+Shift+L"));
        createMenu->addAction(tr("New Sound Track..."),this,SLOT(newSoundTrack()));
        createMenu->addAction(tr("Add Track Group..."),this,[this]{editTrackStructure(TrackGroupEdit::AddGroup,{},0);});
        createMenu->addAction(tr("Create Animation Set for New Model..."),this,SLOT(newModel()),QKeySequence("Ctrl+I"));
        createMenu->addAction(tr("Create or Select View Target"),this,SLOT(viewTarget()));
        QMenu *particleMenu=edit->addMenu(tr("Particles"));
        particleMenu->addAction(tr("New Particle System..."),this,SLOT(newParticle()));
        particleMenu->addAction(tr("Delete Particle System"),this,SLOT(deleteParticle()));
        particleMenu->addAction(tr("Particle Systems..."),this,SLOT(particleSystems()));
        QMenu *animationMenu=edit->addMenu(tr("Animation"));
        animationMenu->addAction(tr("Lock Control To..."),this,SLOT(lockControl()));
        animationMenu->addAction(tr("Unlock Control"),this,SLOT(unlockControl()));
        animationMenu->addAction(tr("Extract Phonemes..."),this,SLOT(extractPhonemes()));
        animationMenu->addAction(tr("Set Skin and Body Groups..."),this,SLOT(modelAppearance()));
        animationMenu->addAction(tr("Shared Animation Logs..."),this,[this]{
            auto issue=manageSharedAnimation();
            if(!issue.isEmpty())QMessageBox::warning(this,tr("Shared Animation Logs"),issue);
        });
        addFalloffMenu(animationMenu);
        QMenu *rigMenu=edit->addMenu(tr("Rig"));
        rigMenu->addAction(tr("Apply Biped Rig"),this,SLOT(applyBiped()));
        rigMenu->addAction(tr("Bake Motion and Remove Biped Rig"),this,SLOT(bakeBiped()));
        rigMenu->addAction(tr("Remove Biped Rig and Restore Original Motion"),this,SLOT(removeBiped()));
        QMenu *presetMenu=edit->addMenu(tr("Presets"));
        presetMenu->addAction(tr("Procedural Presets"),this,SLOT(showProcedural()));
        presetMenu->addAction(tr("Facial Presets"),this,SLOT(showFacePresets()));
        presetMenu->addAction(tr("Manage Presets..."),this,&Editor::managePresets);
        for(auto sub:{createMenu,particleMenu,animationMenu,rigMenu,presetMenu})sub->menuAction()->setProperty("bindAll",true);
        edit->addSeparator();
        installPositionActions(edit);
        edit->addAction(tr("Edit Shot List..."),this,[this]{editShotList();});
        QMenu *viewMenu=menuBar()->addMenu(tr("&View"));
        // mainwindow_view_r18.cpp: the retail block (Fullscreen | viewport controls)
        // comes first; the x64 view options follow after a separator.
        // mainwindow_viewshow_r20.cpp:12 relabels ToggleFullscreen instead of checking it.
        auto fullscreen=viewMenu->addAction(tr("Show Fullscreen"));
        fullscreen->setObjectName("ToggleFullscreen");fullscreen->setShortcutContext(Qt::ApplicationShortcut);
        connect(viewMenu,&QMenu::aboutToShow,this,[this,fullscreen](){fullscreen->setText(editorFrame->isFullScreen()?tr("Show Normal"):tr("Show Fullscreen"));});
        connect(fullscreen,&QAction::triggered,this,[this](){
            if(editorFrame->isFullScreen()){
                const QRect normal=editorFrame->pendingNormal;editorFrame->pendingNormal=QRect();
                if(editorFrame->wasMaximized)editorFrame->showMaximized();
                else{editorFrame->showNormal();if(normal.isValid())editorFrame->setGeometry(normal);}
            }else{
                editorFrame->pendingNormal=QRect();
                editorFrame->wasMaximized=editorFrame->isMaximized();editorFrame->showFullScreen();
            }
        });
        viewMenu->addSeparator();
        QMenu *viewportSub=viewMenu->addMenu(tr("Viewport"));
        QMenu *timelineSub=viewMenu->addMenu(tr("Timeline"));
        QMenu *hintsSub=viewMenu->addMenu(tr("Hints"));
        for(auto sub:{viewportSub,timelineSub,hintsSub})sub->menuAction()->setProperty("bindAll",true);
        for(int i=0;i<2;++i){
            const char *key=i?"SecondaryViewport/showControls":"PrimaryViewport/showControls";
            auto action=viewportSub->addAction(i?tr("Show Secondary Viewport Controls"):tr("Show Primary Viewport Controls"));
            action->setObjectName(i?"ToggleSecondaryViewportControls":"TogglePrimaryViewportControls");
            action->setShortcutContext(Qt::ApplicationShortcut);
            action->setCheckable(true);action->setChecked(settings.value(key,true).toBool());
            connect(action,&QAction::toggled,this,[this,i,key](bool visible){
                viewFooters[i]->setControlsVisible(visible);settings.setValue(key,visible);settings.sync();
            });
            // mainwindow_viewshow_r20.cpp re-reads showControls each time the menu opens.
            connect(viewMenu,&QMenu::aboutToShow,action,[this,action,key]{
                QSignalBlocker block(action);action->setChecked(settings.value(key,true).toBool());
            });
        }
        auto timeMenu=timelineSub->addMenu(tr("Time Display"));
        TimeDisplay::choices(timeMenu,TimeDisplay::globalMode,[this](int mode){setTimeDisplay(mode);});
        connect(timeMenu,&QMenu::aboutToShow,this,[timeMenu]{
            timeMenu->actions().at(TimeDisplay::globalMode)->setChecked(true);
        });
        // CQSFMController::ToggleTimeDisplay_a05c0: (mode+1)%4 through SetTimeDisplayMode.
        auto cycleTime=timelineSub->addAction(tr("Toggle Time Display"),QKeySequence("Ctrl+T"),this,[this]{
            setTimeDisplay((TimeDisplay::globalMode+1)%4);
            const QString names[]={tr("Total Seconds"),tr("Total Frames"),tr("Timecode:Seconds"),tr("Timecode:Frames")};
            statusBar()->showMessage(tr("Time display: %1").arg(names[TimeDisplay::globalMode]),1800);
        });
        cycleTime->setObjectName("ToggleTimeDisplay");
        {
            // CQSFMController::SetActiveViewportTool (ViewportTool_t 0-5, ids 0x52-0x57).
            auto tools=viewportSub->addMenu(tr("Tool"));
            auto group=new QActionGroup(tools);
            // Short captions; migrateMenuReorgBindings moves bindings saved under the old long ones.
            const struct {const char *label,*id,*key;int mode;} entries[]={
                {"Selection Tool","SetActiveToolSelection","Q",ViewTools::Select},
                {"Translation Tool","SetActiveToolMove","W",ViewTools::Move},
                {"Global Translation Tool","SetActiveToolGlobalMove","Shift+W",ViewTools::MoveWorld},
                {"Rotation Tool","SetActiveToolRotate","E",ViewTools::Rotate},
                {"Global Rotation Tool","SetActiveToolGlobalRotate","Shift+E",ViewTools::RotateWorld},
                {"Screen Tool","SetActiveToolScreen","R",ViewTools::Screen}};
            for(const auto &entry:entries){
                const int mode=entry.mode;
                auto action=tools->addAction(tr(entry.label),QKeySequence(entry.key),this,[this,mode]{
                    if(movie || take || inGame || openRequested || viewport->dragging() || secondary->dragging())return;
                    applyHandleMode(mode);
                });
                action->setObjectName(entry.id);action->setCheckable(true);group->addAction(action);
                if(mode==ViewTools::Screen)Viewport::screenToolAction=action;
            }
            connect(tools,&QMenu::aboutToShow,this,[this,tools]{
                const auto items=tools->actions();
                const int order[]={ViewTools::Select,ViewTools::Move,ViewTools::MoveWorld,ViewTools::Rotate,ViewTools::RotateWorld,ViewTools::Screen};
                for(int i=0;i<items.size() && i<6;++i)items[i]->setChecked(order[i]==tools3d.mode);
            });
        }
        auto snapTargets=snapTargetsAction=timelineSub->addAction(tr("Toggle Snap"));
        snapTargets->setObjectName("ToggleSnap");
        snapTargets->setShortcut(QKeySequence("Alt+N"));
        snapTargets->setCheckable(true);
        snapTargets->setChecked(timeline->snapClips=settings.value("snapping",true).toBool());
        connect(snapTargets,&QAction::toggled,this,[this](bool on){
            timeline->snapClips=on;settings.setValue("snapping",on);
            statusBar()->showMessage(on?tr("Clip snapping enabled"):tr("Clip snapping disabled"),1800);
            if(optionsPanel)optionsPanel->refreshLiveIfClean();
        });
        auto snapFrames=snapFramesAction=timelineSub->addAction(tr("Toggle Snap To Frame"));
        snapFrames->setObjectName("ToggleSnapToFrame");
        snapFrames->setShortcut(QKeySequence("Alt+R"));
        snapFrames->setCheckable(true);
        snapFrames->setChecked(timeline->snapToFrame=settings.value("Timeline/SnapToFrame",true).toBool());
        connect(snapFrames,&QAction::toggled,this,[this](bool on){
            timeline->snapToFrame=on;settings.setValue("Timeline/SnapToFrame",on);
            statusBar()->showMessage(on?tr("Snap to frame enabled"):tr("Snap to frame disabled"),1800);
            if(optionsPanel)optionsPanel->refreshLiveIfClean();
        });
        // createcontrols_19e950.cpp:76-82: fixed "Snap"/"Snap Frame" tips plus the live shortcut.
        auto bindSnapButton=[](QToolButton *button,QAction *item,const QString &tip){
            item->setIcon(button->icon());
            button->setDefaultAction(item);
            RetailToolTip::bind(button,tip,item);
        };
        bindSnapButton(snapButton,snapTargets,tr("Snap"));bindSnapButton(snapFrameButton,snapFrames,tr("Snap Frame"));
        timeline->bladeAtHead=[this](QStringList ids,bool bake){bladeAtHead(ids,bake);};
        timeline->selectSynchedShots=[this](QStringList ids,bool blade){
            selectSynchedShots(ids,blade);
        };
        timeline->editClipEffects=[this](QStringList ids,QByteArray op){editClipEffects(ids,op);};
        timeline->editClipTiming=[this](QStringList ids,QByteArray op){editClipTiming(ids,op);};
        timeline->editClipLabels=[this](QStringList ids,QByteArray field){editClipLabels(ids,field);};
        timeline->soundCommand=[this](int i,QString op){selectedSoundCommand(i,op);};
        auto waveOnSelect=timelineSub->addAction(tr("Show Waveform on Select"));
        waveOnSelect->setObjectName("ToggleShowWaveformOnSelect");
        timeline->showWaveOnSelect=settings.value("ShowWaveformOnSelect",true).toBool();
        auto waveLabel=[this,waveOnSelect]{
            waveOnSelect->setText(timeline->showWaveOnSelect?tr("Hide Waveform on Select"):tr("Show Waveform on Select"));
        };
        waveLabel();
        auto applyWave=[this,waveLabel](bool on){
            if(timeline->showWaveOnSelect==on)return;
            timeline->showWaveOnSelect=on;
            settings.setValue("ShowWaveformOnSelect",on);waveLabel();timeline->update();
        };
        timelineFlagSetters.insert(QStringLiteral("ShowWaveformOnSelect"),applyWave);
        connect(waveOnSelect,&QAction::triggered,this,[this,applyWave]{
            applyWave(!timeline->showWaveOnSelect);
            if(optionsPanel)optionsPanel->refreshLiveIfClean();
        });
        auto browserToggle=timelineSub->addAction(tr("Show Clip Browser"));
        browserToggle->setCheckable(true);
        browserToggle->setChecked(settings.value("Timeline/ClipBrowser",true).toBool());
        connect(browserToggle,&QAction::toggled,this,[this](bool on){
            settings.setValue("Timeline/ClipBrowser",on);clipBrowserMode(timeline->mode);
        });
        stripOptions->addAction(browserToggle);
        timelineSub->addAction(timeline->visibilityAction);
        auto trackOption=[this,timelineSub,stripOptions](QString label,QString key,bool Timestrip::*option){
            auto a=timelineSub->addAction(label);
            a->setCheckable(true);
            timeline->*option=settings.value(key,false).toBool();
            a->setChecked(timeline->*option);
            connect(a,&QAction::toggled,this,[this,key,option](bool on){
                settings.setValue(key,on);
                timeline->*option=on;
                timeline->refreshTrackVisibility();
            });
            stripOptions->addAction(a);
        };
        trackOption(tr("Show Shot Tracks Alongside Movie Tracks"),"Timeline/ShowShotTracks",&Timestrip::showShotTracks);
        trackOption(tr("Show Hidden Track Groups"),"Timeline/ShowHiddenGroups",&Timestrip::showHiddenGroups);
        auto graphAxisMenu=graphBar->addMenu(tr("Transform Axis"));
        auto axisGroup=new QActionGroup(graphAxisMenu);
        for(int i=0;i<axisMenu->count();++i){
            auto a=graphAxisMenu->addAction(axisMenu->itemText(i));
            a->setCheckable(true);axisGroup->addAction(a);
            connect(a,&QAction::triggered,this,[this,i]{axisMenu->setCurrentIndex(i);selectAxisRow(i);timeline->setFocus();});
        }
        auto addHere=graphBar->addAction(tr("Add Key at Head"),this,&Editor::keyHere);
        auto deleteHere=graphBar->addAction(tr("Delete Keys"),this,&Editor::removeHere);
        graphBar->addSeparator();
        auto toolbarOption=graphBar->addAction(tr("Show Toolbar"));
        auto outlinerOption=graphBar->addAction(tr("Show Outliner"));
        toolbarOption->setCheckable(true);outlinerOption->setCheckable(true);
        connect(toolbarOption,&QAction::triggered,timeline,&Timestrip::setGraphToolbarShown);
        connect(outlinerOption,&QAction::triggered,timeline,&Timestrip::setGraphOutlinerShown);
        graphBar->addAction(timeline->graphBindings.actions.at(GraphBindings::ToggleDisplayGrid));
        graphBar->addAction(timeline->graphBindings.actions.at(GraphBindings::AddRevolutions));
        // CQGraphEditorWindow slot 50 (0xd4f50) lists these in the Tools menu.
        graphBar->addSeparator();
        auto previewEdit=graphBar->addAction(timeline->graphBindings.actions.at(GraphBindings::TogglePreviewEditTime)->text());
        auto pasteConnect=graphBar->addAction(timeline->graphBindings.actions.at(GraphBindings::TogglePasteConnectMode)->text());
        previewEdit->setCheckable(true);pasteConnect->setCheckable(true);
        connect(previewEdit,&QAction::triggered,this,[this](bool on){timeline->editPreview=on;});
        connect(pasteConnect,&QAction::triggered,this,[this](bool on){timeline->setPasteConnect(on);});
        auto pasteModes=graphBar->addMenu(tr("Paste Mode"));
        QList<QAction*> pasteItems;
        for(int i:{2,1,0}){
            auto a=pasteModes->addAction(timeline->graphBindings.actions.at(GraphBindings::SetPasteModeMerge+i)->text());
            a->setCheckable(true);a->setData(i);pasteItems<<a;
            connect(a,&QAction::triggered,this,[this,i]{timeline->setPasteMode(i);});
        }
        connect(graphBar,&QMenu::aboutToShow,this,[this,previewEdit,pasteConnect,pasteItems]{
            previewEdit->setChecked(timeline->editPreview);pasteConnect->setChecked(timeline->pasteConnect);
            for(auto a:pasteItems)a->setChecked(a->data().toInt()==timeline->pasteMode);
        });
        connect(graphBar,&QMenu::aboutToShow,this,[this,toolbarOption,outlinerOption,graphAxisMenu,addHere,deleteHere]{
            toolbarOption->setChecked(timeline->graphToolbarShown());
            outlinerOption->setChecked(timeline->graphOutlinerShown());
            graphAxisMenu->menuAction()->setVisible(stripControls->showAxis);
            if(axisMenu->currentIndex()>=0)graphAxisMenu->actions().at(axisMenu->currentIndex())->setChecked(true);
            addHere->setEnabled(insertKey->isEnabled());deleteHere->setEnabled(removeKey->isEnabled());
        });
        {
            // CQGraphEditorWindow::Slot50_d4f50, called from OnAboutToShowToolMenu for the
            // Graph Editor: Show Outliner | Preview Edit Time, Paste Connect Mode, Paste Mode
            // (Overwrite, Insert, Merge) | Tool, Tangents, Options, checked by live state.
            // The x64 Graph Tools overflow and transport toggles follow below a separator.
            using G=GraphBindings;
            auto top=stripOptions->actions().value(0);
            QList<QAction*> block;
            auto bindingText=[this](int cmd,bool key){
                auto b=timeline->graphBindings.actions.at(cmd);
                auto shortcut=b->shortcut().toString(QKeySequence::NativeText);
                return key && !shortcut.isEmpty()?b->text()+"\t"+shortcut:b->text();
            };
            auto add=[&](QAction *a){stripOptions->insertAction(top,a);block<<a;return a;};
            auto separator=[&]{auto a=new QAction(stripOptions);a->setSeparator(true);add(a);};
            auto outliner=add(new QAction(bindingText(G::ToggleShowOutliner,false),stripOptions));
            connect(outliner,&QAction::triggered,timeline,&Timestrip::setGraphOutlinerShown);
            separator();
            auto preview=add(new QAction(bindingText(G::TogglePreviewEditTime,false),stripOptions));
            connect(preview,&QAction::triggered,this,[this](bool on){timeline->editPreview=on;});
            auto connectMode=add(new QAction(bindingText(G::TogglePasteConnectMode,false),stripOptions));
            connect(connectMode,&QAction::triggered,this,[this](bool on){timeline->setPasteConnect(on);});
            for(auto a:{outliner,preview,connectMode})a->setCheckable(true);
            auto pasteMenu=new QMenu(tr("Paste Mode"),stripOptions);
            add(pasteMenu->menuAction());
            QList<QAction*> pasteChecks;
            for(int i:{2,1,0}){
                auto a=pasteMenu->addAction(bindingText(G::SetPasteModeMerge+i,false));
                a->setCheckable(true);a->setData(i);pasteChecks<<a;
                connect(a,&QAction::triggered,this,[this,i]{timeline->setPasteMode(i);});
            }
            separator();
            auto toolMenu=new QMenu(tr("Tool"),stripOptions);add(toolMenu->menuAction());
            QList<QAction*> toolChecks;
            for(int i=0;i<5;++i){
                auto a=toolMenu->addAction(QString());a->setCheckable(true);toolChecks<<a;
                connect(a,&QAction::triggered,this,[this,i]{if(!graphModes[i]->isChecked())graphModes[i]->trigger();});
            }
            auto tangentMenu=new QMenu(tr("Tangents"),stripOptions);add(tangentMenu->menuAction());
            QList<QAction*> tangentItems;
            for(int i=0;i<8;++i){
                auto a=tangentMenu->addAction(QString());tangentItems<<a;
                connect(a,&QAction::triggered,this,[this,i]{graphShapes[i]->trigger();});
            }
            auto optionMenu=new QMenu(tr("Options"),stripOptions);add(optionMenu->menuAction());
            QAction *const toggles[]={graphOffset,graphAuto,graphNormalize};
            QList<QAction*> optionChecks;
            for(int i=0;i<3;++i){
                auto a=optionMenu->addAction(bindingText(G::ToggleOffsetMode+i,false));a->setCheckable(true);optionChecks<<a;
                connect(a,&QAction::triggered,this,[toggle=toggles[i]]{toggle->trigger();});
            }
            separator();
            connect(stripOptions,&QMenu::aboutToShow,this,[=]{
                const bool graph=timeline->mode==2;
                for(auto a:block)a->setVisible(graph);
                if(!graph)return;
                outliner->setChecked(timeline->graphOutlinerShown());
                preview->setChecked(timeline->editPreview);connectMode->setChecked(timeline->pasteConnect);
                for(auto a:pasteChecks)a->setChecked(a->data().toInt()==timeline->pasteMode);
                for(int i=0;i<5;++i){
                    toolChecks[i]->setText(bindingText(G::SetPrimaryOperationSelect+i,true));
                    toolChecks[i]->setChecked(graphModes[i]->isChecked());
                }
                for(int i=0;i<8;++i){tangentItems[i]->setText(bindingText(G::TangentsLinear+i,true));tangentItems[i]->setEnabled(graphShapes[i]->isEnabled());}
                for(int i=0;i<3;++i)optionChecks[i]->setChecked(toggles[i]->isChecked());
            });
        }
        graphBar->menuAction()->setVisible(timeline->mode==2);
        stripOptions->addAction(loop);stripOptions->addAction(mute);
        stripOptions->addAction(snapTargets);stripOptions->addAction(snapFrames);
        stripOptions->addSeparator();stripOptions->addAction(waveOnSelect);
        // Checkable items: the caption no longer flips between Show and Hide.
        auto displayOption=[this,hintsSub,stripOptions](QString key,QString show,QString,bool *flag){
            auto action=hintsSub->addAction(show);
            stripOptions->addAction(action);
            action->setObjectName("Toggle"+key);
            action->setCheckable(true);
            *flag=settings.value(key,*flag).toBool();
            action->setChecked(*flag);
            auto setFlag=[this,action,flag,key](bool on){
                if(*flag==on)return;
                *flag=on;
                settings.setValue(key,on);
                action->setChecked(on);
                if(!timeline->showToolTips)QToolTip::hideText();
                timeline->update();
            };
            timelineFlagSetters.insert(key,setFlag);
            connect(action,&QAction::triggered,this,[this,flag,setFlag]{
                setFlag(!*flag);
                if(optionsPanel)optionsPanel->refreshLiveIfClean();
            });
        };
        displayOption("ShowToolTips",tr("Show ToolTips"),tr("Hide ToolTips"),&timeline->showToolTips);
        displayOption("ShowSnapMarker",tr("Show Snap Marker"),tr("Hide Snap Marker"),&timeline->showSnapMarker);
        displayOption("ShowOffFrameWarning",tr("Show Off Frame Warning"),tr("Hide Off Frame Warning"),&timeline->showOffFrameWarning);
        stripOptions->addSeparator();stripOptions->addAction(timeline->headAction);
        timeline->installMotionViewMenu(stripOptions);
        {
            // CQTimestripEditor::OnAboutToShowToolMenu 0x19e500 rebuilds the menu
            // for the active editor. Hide the Clip Editor entries in the Motion
            // and Graph editors; transport toggles stay as x64 overflow items.
            QList<QAction*> clipOnly{visibility,autoMarks,fixedFps,leave,browserToggle,waveOnSelect,timeline->headAction};
            bool afterOverflow=false;
            for(auto a:stripOptions->actions()){
                if(a==waveOnSelect)afterOverflow=true;
                if(afterOverflow && !a->property("motionViewProxy").toBool() && !clipOnly.contains(a))clipOnly<<a;
            }
            for(auto a:timelineSub->actions())if(a->text().startsWith(tr("Show Shot Tracks")) || a->text().startsWith(tr("Show Hidden Track")))clipOnly<<a;
            connect(stripOptions,&QMenu::aboutToShow,this,[this,stripOptions,clipOnly]{
                const bool clip=timeline->mode==0;
                for(auto a:clipOnly)if(stripOptions->actions().contains(a))a->setVisible(clip);
                stripOptions->menuAction()->setVisible(true);
            });
            connect(stripOptions,&QMenu::aboutToHide,this,[clipOnly]{for(auto a:clipOnly)a->setVisible(true);});
        }
        for(int step:{-1,1}){
            auto bump=new QAction(step<0?tr("Bump Selected Clips Back One Frame"):tr("Bump Selected Clips Forward One Frame"),timeline);
            bump->setShortcut(QKeySequence(step<0?"Alt+Left":"Alt+Right"));
            bump->setShortcutContext(Qt::WidgetShortcut);
            // Retail BumpSelectedClips* are global. Alt+Left/Right stay with the
            // Clip Editor here because the Element Viewer uses them for history.
            bump->setObjectName(step<0?"BumpSelectedClipsBackOneFrame":"BumpSelectedClipsForwardOneFrame");
            timeline->addAction(bump);
            connect(bump,&QAction::triggered,this,[this,step]{timeline->bumpClips(step);});
            registerBinding(bump,tr("Clip Editor"),true);
        }
        timeline->installMotionViewMenu(viewMenu);
        // Retail order: mainwindow_windows_r18.cpp:19-159. x64 panels and tools
        // follow the retail block so the familiar entries keep their places.
        QMenu *v=menuBar()->addMenu(tr("&Windows"));
        menuBar()->insertAction(viewMenu->menuAction(),v->menuAction());
        // Menu and key commands take focus (ShowObject); programmatic show*() calls do not.
        auto elementViewer=v->addAction(tr("Element Viewer"),this,[this]{workspace->open(PanelWorkspace::Elements,true);});
        elementViewer->setShortcut(QKeySequence(Qt::Key_F9));
        elementViewer->setShortcutContext(Qt::ApplicationShortcut);
        v->addSeparator();
        // createcontrols_19e950.cpp:36-60: the mode buttons carry the main window's
        // editor actions, so their tooltips show the bound key.
        RetailToolTip::bind(modes->button(0),QString(),v->addAction(tr("Clip Editor"),this,SLOT(clipMode()),QKeySequence(Qt::Key_F2)));
        RetailToolTip::bind(modes->button(1),QString(),v->addAction(tr("Motion Editor"),this,SLOT(motionMode()),QKeySequence(Qt::Key_F3)));
        RetailToolTip::bind(modes->button(2),QString(),v->addAction(tr("Graph Editor"),this,SLOT(graphMode()),QKeySequence(Qt::Key_F4)));
        v->addAction(tr("Animation Set Editor"),this,[this]{workspace->open(PanelWorkspace::Sets,true);});
        v->addSeparator();
        v->addAction(tr("Primary Viewport"),this,[this]{workspace->open(PanelWorkspace::Primary,true);});
        v->addAction(tr("Secondary Viewport"),this,[this]{workspace->open(PanelWorkspace::Secondary,true);});
        v->addSeparator();
        v->addAction(tr("Clip Bin"),this,[this]{showClipBin();});
        v->addAction(tr("Storyboard"),this,SLOT(showStoryboard()));
        v->addAction(tr("Comic Editor"),this,SLOT(showComic()));
        consoleBackquoteAction(v->addAction(tr("Console"),this,SLOT(showConsole()),QKeySequence(Qt::Key_QuoteLeft)));
        v->addAction(tr("Script Editor"),this,SLOT(showScripts()));
        auto showHistory=v->addAction(tr("History"),this,[this]{workspace->open(PanelWorkspace::History,true);});
        showHistory->setObjectName("ShowHistory");
        showHistory->setShortcutContext(Qt::ApplicationShortcut);
        auto showWorkshop=v->addAction(tr("Workshop"),this,[this]{workspace->open(PanelWorkspace::Workshop,true);});
        showWorkshop->setObjectName("ShowWorkshop");
        showWorkshop->setShortcutContext(Qt::ApplicationShortcut);
        workspace->extensionMenu=v->addMenu(tr("Script Windows"));
        workspace->extensionMenu->menuAction()->setVisible(false);
        v->addSeparator();
        auto petAction=v->addAction(tr("Particle Editor Tool"),this,[this]{openParticleTool();});
        petAction->setObjectName("SwitchToParticleEditorTool");
        v->addAction(gameMode);
        v->addAction(tr("Options..."),this,[this]{openOptions(-1);})->setObjectName("ShowOptions");
        v->addSeparator();
        for(int i=1;i<=10;++i){
            // mainwindow_windows_r18.cpp:122-141 names them "Layout N"; nameLayoutKeys()
            // renames them to the slot names when the Windows menu opens.
            auto action=layoutKeys[i-1]=new QAction(tr("Layout %1").arg(i),this);
            action->setObjectName(QString("ActivateLayout%1").arg(i));	// retail CreateLayoutAction_ad0d0 id
            action->setShortcut(QKeySequence(Qt::CTRL | (Qt::Key_F1+i-1)));
            action->setShortcutContext(Qt::ApplicationShortcut);
            addAction(action);
            // Bindings saved under the former "Switch to Layout N" name keep working.
            // Legacy KeyboardShortcuts/ values move to the ActionBindings path and the
            // legacy keys are dropped: nameLayoutKeys() renames the binding, so a later
            // revert could no longer find "KeyboardShortcuts/Layout N".
            const QString now=QString("ActionBindings/")+tr("Desktop")+"/"+action->text();
            for(const QString &old:{QString("ActionBindings/")+tr("Desktop")+"/"+tr("Switch to Layout %1").arg(i),
                                    QString("KeyboardShortcuts/")+tr("Switch to Layout %1").arg(i),
                                    QString("KeyboardShortcuts/")+action->text()}){
                if(!settings.contains(old))continue;
                if(!settings.contains(now))settings.setValue(now,settings.value(old));
                settings.remove(old);
            }
            registerBinding(action,tr("Desktop"),true);
            if(i==10){
                auto updateFirst=[this,action]{slides->setFirstShortcutHint(action->shortcut());};
                connect(action,&QAction::changed,this,updateFirst);updateFirst();
            }
            connect(action,&QAction::triggered,this,[this,i](){
                if(i==10 && workspace->active(PanelWorkspace::Slides)){slides->firstSlide();return;}
                activateNumberedLayout(i);
            });
        }
        {
            // mainwindow_windows_r18.cpp:111-157: the fixed Layouts commands are
            // bindable retail actions; layoutMenu() re-adds them by id.
            const std::pair<const char*,const char*> layoutCommands[]={
                {"Return to Default Layout","ShowDefaultLayout"},{"Save Layout","SaveCurrentLayout"},
                {"Rename Layout...","RenameLayout"},{"Reset Layouts","ResetLayouts"},
                {"Import Layout...","ImportLayout"},{"Export Layout...","ExportLayout"}};
            for(const auto &command:layoutCommands){
                auto action=new QAction(tr(command.first),this);
                action->setObjectName(command.second);action->setShortcutContext(Qt::ApplicationShortcut);
                addAction(action);registerBinding(action,tr("Desktop"),true);
                const QByteArray id(command.second);
                connect(action,&QAction::triggered,this,[this,id]{
                    if(id=="ShowDefaultLayout"){pause();loadStockLayout(activeLayout);refreshElements();refreshConsole();}
                    else if(id=="SaveCurrentLayout"){saveNumberedLayout(activeLayout);settings.sync();}
                    else if(id=="RenameLayout")renameNumberedLayout();
                    else if(id=="ResetLayouts")resetNumberedLayouts();
                    else if(id=="ImportLayout")importNumberedLayout();
                    else if(id=="ExportLayout")exportNumberedLayout();
                });
            }
        }
        layouts=v->addMenu(tr("Layouts"));
        connect(layouts,SIGNAL(aboutToShow()),this,SLOT(layoutMenu()));
        v->addAction(tr("Show All Windows"),this,[this](){
            raise();
            for(auto shell:workspace->floating.keys())if(shell && shell->isVisible())shell->raise();
        });
        {
            // Retail ids for the Windows entries (mainwindow_windows_r18.cpp:19-104).
            const std::pair<QString,const char*> windowIds[]={
                {tr("Element Viewer"),"ShowElementViewer"},{tr("Clip Editor"),"ShowTimeline"},
                {tr("Motion Editor"),"ShowMotionEditor"},{tr("Graph Editor"),"ShowGraphEditor"},
                {tr("Animation Set Editor"),"ShowAnimationSetEditor"},{tr("Primary Viewport"),"ShowPrimaryViewport"},
                {tr("Secondary Viewport"),"ShowSecondaryViewport"},{tr("Console"),"ShowConsole"},
                {tr("Script Editor"),"ShowScriptEditor"},{tr("Enter Game Mode"),"EnterGameMode"},
                {tr("Show All Windows"),"ShowAllWindows"}};
            for(auto a:v->actions())for(const auto &entry:windowIds)
                if(a->objectName().isEmpty() && a->text()==entry.first){a->setObjectName(entry.second);break;}
        }
        // Commands that used to sit in Windows now live in View.
        viewportSub->addSeparator();
        QAction *switchCamera=viewportSub->addAction(tr("Toggle Primary Camera"),viewport,SLOT(toggleCamera()),QKeySequence(Qt::Key_F5));
        switchCamera->setIcon(icon("cp_camera"));
        viewportSub->addAction(allControls);
        viewportSub->addSeparator();
        auto bigView=viewportSub->addAction(tr("Maximize viewport"),this,SLOT(maxViewport()),QKeySequence("Shift+F11"));
        viewportSub->addAction(tr("Scene Camera Clipping..."),this,SLOT(cameraClippingDialog()));
        viewportSub->addAction(tr("Render Settings..."),this,SLOT(refinementDialog()));
        timelineSub->addSeparator();
        auto bigTimeline=timelineSub->addAction(tr("Maximize timeline"),QKeySequence("Ctrl+F11"),this,[this]{
            workspace->maximize(PanelWorkspace::Timeline);
        });
        connect(v,&QMenu::aboutToShow,this,[this,petAction]{
            nameLayoutKeys();
            // mainwindow_windows_r18.cpp:88 enables it only when the tool can open.
            petAction->setEnabled(!movie && !take && !inGame && !scriptRunning && !openRequested);
        });
        connect(viewMenu,&QMenu::aboutToShow,this,[this,bigView,bigTimeline]{
            bigView->setText(workspace->focusedPage(PanelWorkspace::Primary)?tr("Restore viewport layout"):tr("Maximize viewport"));
            bigTimeline->setText(workspace->focusedPage(PanelWorkspace::Timeline)?tr("Restore timeline layout"):tr("Maximize timeline"));
        });
        QMenu *t=menuBar()->addMenu(tr("&Playback"));
        // Keep the established labels, whose text keys saved overrides, and
        // expose the retail CQSFMController ids in the shortcut editor.
        auto togglePlay=t->addAction(tr("Play / Pause"),this,SLOT(toggle()),QKeySequence(Qt::Key_Space));
        togglePlay->setObjectName("TogglePlay");
        // The viewport's drag filter swallows shortcuts; Toggle Play stays live
        // during camera navigation like retail HandleShortcut_a52a0.
        for(auto *panel:{viewport,secondary})if(panel)panel->togglePlayKey=[togglePlay,panel](QKeyEvent *e){
            const QKeySequence pressed(e->keyCombination());
            for(const auto &key:togglePlay->shortcuts())if(key==pressed){if(togglePlay->isEnabled()){panel->commitSceneDrag();togglePlay->trigger();}return true;}
            return false;
        };
        t->addAction(tr("Previous frame"),this,SLOT(back()),QKeySequence(Qt::Key_Left))->setObjectName("JumpToPreviousFrame");
        t->addAction(tr("Next frame"),this,SLOT(forward()),QKeySequence(Qt::Key_Right))->setObjectName("JumpToNextFrame");
        auto transportKey=[this,t](QString name,const char *id,QKeySequence key,auto fn){
            auto action=t->addAction(name,key,this,[this,fn]{
                if(!movie && !take && !inGame && !openRequested && s.count>0)fn();
            });
            action->setObjectName(id);
        };
        transportKey(tr("Jump To Previous Half Second"),"JumpToPreviousHalfSecond",QKeySequence("Ctrl+Left"),[this]{seek(s.frame-qMax(1,qRound(s.fps*.5)));});
        transportKey(tr("Jump To Next Half Second"),"JumpToNextHalfSecond",QKeySequence("Ctrl+Right"),[this]{seek(s.frame+qMax(1,qRound(s.fps*.5)));});
        transportKey(tr("Jump to Clip Top"),"JumpToClipTop",QKeySequence(Qt::Key_Up),[this]{jumpCut(-1,true);});
        transportKey(tr("Jump to Next Clip Top"),"JumpToNextClipTop",QKeySequence(Qt::Key_Down),[this]{jumpCut(1,true);});
        transportKey(tr("Jump To Previous Edit"),"JumpToPreviousEdit",QKeySequence("Ctrl+Up"),[this]{jumpCut(-1,false);});
        transportKey(tr("Jump To Next Edit"),"JumpToNextEdit",QKeySequence("Ctrl+Down"),[this]{jumpCut(1,false);});
        // Retail JumpToMovieStart_a18f0/JumpToMovieEnd_a1990 use the strip's visible edges when the head is
        // unlocked or its lock is overridden, outside AS_PLAYBACK. The Clip Editor is AS_PLAYBACK and the
        // Motion/Graph editors (AS_RECORD/AS_CURVEEDIT) always override the lock, so only the mode decides.
        auto stripEdges=[this]{return timeline->mode!=0;};
        transportKey(tr("Jump To Sequence Top"),"JumpToSequenceTop",QKeySequence(Qt::Key_Home),[this,stripEdges]{
            seek(stripEdges()?qBound(0,timeline->left,s.count-1):0);});
        transportKey(tr("Jump To Sequence Bottom"),"JumpToSequenceBottom",QKeySequence(Qt::Key_End),[this,stripEdges]{
            seek(stripEdges()?qBound(0,timeline->left+timeline->span-1,s.count-1):s.count-1);});
        t->addSeparator();
        auto rateKey=[this,&transportKey](QString name,const char *id,int key,int direction,bool faster){
            transportKey(name,id,QKeySequence(key),[this,direction,faster]{
                startShuttle(Shuttle::next(running,reversePreview,shuttle.rate,direction,faster));
            });
        };
        rateKey(tr("Play Faster"),"PlayFaster",Qt::Key_Period,1,true);
        rateKey(tr("Play Slower"),"PlaySlower",Qt::CTRL|Qt::Key_Period,1,false);
        rateKey(tr("Play Reverse Faster"),"PlayReverseFaster",Qt::Key_Comma,-1,true);
        rateKey(tr("Play Reverse Slower"),"PlayReverseSlower",Qt::CTRL|Qt::Key_Comma,-1,false);
        reviewAction=t->addAction(tr("Toggle Review"),QKeySequence("Ctrl+Space"),this,[this]{toggleReview();});
        reviewAction->setObjectName("ToggleReview");
        reviewAction->setToolTip(tr("Play the shot under the playhead, then return the playhead when playback stops"));
        t->addAction(mute);
        t->addSeparator();
        QMenu *recordMenu=t->addMenu(tr("Record"));
        recordStateAction=recordMenu->addAction(tr("Cycle Record State"),QKeySequence(Qt::Key_Tab),this,[this]{cycleRecordState();});
        recordStateAction->setObjectName("CycleRecordState");
        // Unbound by default; assignable in the keyboard settings (MenuBindings/RecordGame).
        auto recordGameAction=recordMenu->addAction(tr("Record Game..."),this,SLOT(recordGame()));
        recordGameAction->setObjectName("RecordGame");recordGameAction->setProperty("bindingGroup",recordMenu->title());
        recordGameAction->setShortcutContext(Qt::ApplicationShortcut);
        registerBinding(recordGameAction,tr("Desktop"),true);
        recordMenu->addAction(tr("Record Narration..."),this,SLOT(recordDialog()),QKeySequence("Y"))->setAutoRepeat(false);
        // Retail createshortcutactions_a2b60 (0x47): C is a controller-wide
        // key, not only the Clip Editor's 0xc1 entry. Same guarded path.
        createMenu->addAction(tr("Create Camera At Head"),QKeySequence(Qt::Key_C),this,[this]{
            if(timeline->createCameraAtHead)timeline->createCameraAtHead();
        })->setObjectName("CreateCameraAtHead");
        QMenu *rangeMenu=t->addMenu(tr("Playback Range"));
        playInAction=rangeMenu->addAction(tr("Set playback start"),this,SLOT(markIn()),QKeySequence("I"));
        playOutAction=rangeMenu->addAction(tr("Set playback end"),this,SLOT(markOut()),QKeySequence("O"));
        refreshPositionActions();
        rangeMenu->addAction(tr("Use shot or motion selection"),this,SLOT(useSelection()),QKeySequence("Shift+L"));
        rangeMenu->addAction(tr("Clear playback range"),this,SLOT(clearRange()),QKeySequence("Alt+X"));
        QMenu *markMenu=t->addMenu(tr("Bookmarks"));
        for(auto sub:{recordMenu,rangeMenu,markMenu})sub->menuAction()->setProperty("bindAll",true);
        {
            auto createMark=markMenu->addAction(tr("Add bookmark at playhead"),this,SLOT(addBookmark()),QKeySequence("M"));
            createMark->setObjectName("CreateBookmarkAtHead");
            // createcontrols_19e950.cpp:106-108: "Bookmarks" carries GetBookmarkAction.
            RetailToolTip::bind(qobject_cast<QToolButton*>(stripControls->marker),tr("Bookmarks"),createMark);
        }
        markMenu->addAction(tr("Add bookmark with note..."),this,SLOT(noteBookmark()),QKeySequence("Alt+M"));
        markMenu->addAction(tr("Previous bookmark"),this,SLOT(prevBookmark()),QKeySequence(Qt::Key_BracketLeft))->setObjectName("JumpToPreviousMarker");
        markMenu->addAction(tr("Next bookmark"),this,SLOT(nextBookmark()),QKeySequence(Qt::Key_BracketRight))->setObjectName("JumpToNextMarker");
        markMenu->addAction(tr("Edit Bookmarks..."),this,SLOT(editBookmarks()));
        markMenu->addAction(tr("Edit Bookmark Sets..."),this,&Editor::editBookmarkSets);
        // Timeline navigation moved here from Playback.
        timelineSub->addAction(tr("Zoom in"),this,SLOT(zoomIn()),QKeySequence("="));
        timelineSub->addAction(tr("Zoom out"),this,SLOT(zoomOut()),QKeySequence("-"));
        timelineSub->addAction(tr("Frame Clips"),this,SLOT(fit()),QKeySequence("F"))->setObjectName("FrameClips");
        scriptMenu=menuBar()->addMenu(tr("&Scripts"));
        connect(scriptMenu,SIGNAL(aboutToShow()),this,SLOT(fillScripts()));
        QMenu *help=menuBar()->addMenu(tr("&Help"));
        QMenu *castMenu=nullptr;
        host.helpExtras=[this,&castMenu](QMenu *menu){
            // One Screencast submenu: settings and slides here, capture commands added below.
            castMenu=menu->addMenu(tr("Screencast"));
            castMenu->addAction(tr("Screencast Settings"),this,[this](){openScreencast();})->setObjectName("ScreencastSettings");
            castMenu->addAction(tr("Screencast Slides"),this,[this](){workspace->open(PanelWorkspace::Slides);})->setObjectName("ScreencastSlides");
            castMenu->addSeparator();
            castMenu->menuAction()->setProperty("bindAll",true);
            menu->addSeparator();
            menu->addAction(tr("Reset Settings"),this,[this]{resetAllSettings();})->setObjectName("ResetQtSettings");
            menu->addSeparator();
        };
        SharedMenus::buildHelp(host,help);
        {
            // Retail binds the first Recent entry as "MostRecentDocument".
            auto latest=new QAction(tr("Open Most Recent Document"),this);
            latest->setObjectName("MostRecentDocument");addAction(latest);registerBinding(latest,tr("Desktop"),true);
            connect(latest,&QAction::triggered,this,[this]{
                for(const auto &path:recentSessions(settings))
                    if(QFileInfo(path)!=QFileInfo(s.file)){
                        // A missing entry is reported and pruned by openFile; rebuild Open Recent.
                        const bool missing=!QFileInfo(path).isFile();
                        pause();openFile(path);if(missing)rememberSession();return;
                    }
                statusBar()->showMessage(tr("No other recent document is available."),4000);
            });
        }
        statusBar()->showMessage(s.map+"     |     "+QString::number(s.count)+" frames     |     "+QDir::toNativeSeparators(s.file));
        screencast=new ScreencastTool(this);screencast->target=this;screencast->load(settings);
        screencast->notify=[this](const QString &text,bool error){
            statusBar()->showMessage(text,error?9000:4000);
            if(error)editorWarning("screencast",text);
        };
        {
            // CQSFMController actions 0x88-0x94 (ids 0x4e-0x51).
            auto cast=castMenu;
            auto add=[&](const QString &label,const char *id,const char *key,auto fn){
                auto action=cast->addAction(label,QKeySequence(key),this,fn);
                action->setObjectName(id);action->setShortcutContext(Qt::ApplicationShortcut);
                screencast->ownActions<<action;
                return action;
            };
            add(tr("Create Screenshot for Screencast"),"MakeScreenshotForScreencast","F12",[this]{screencast->takeScreenshot(0);});
            add(tr("Create Screencast"),"CreateScreencast","Shift+F12",[this]{screencast->runCreate(true);});
            add(tr("Reset Screencast Session"),"ResetScreencastSession","Alt+F12",[this]{screencast->resetSession();});
            auto toggle=add(tr("Toggle Screencast Active"),"ToggleScreencastActive","Ctrl+F12",[this]{screencast->toggleActive(settings);});
            toggle->setCheckable(true);
            connect(cast,&QMenu::aboutToShow,this,[this,toggle]{QSignalBlocker block(toggle);toggle->setChecked(screencast->active);});
        }
        timeline->createClipGroup=[this]{groupSelectedClips();};
        timeline->exportPart=[this](QString id,int command){exportTimelinePart(id,command);};
        timeline->exportClips=[this](QStringList ids,bool sound){exportClipSelection(ids,sound);};
        timeline->clipFileCommand=[this](int command){runClipFileCommand(command);};
        timeline->activateMovie=[this](QString id){requestSequence(id);};
        timeline->overMovieView=[this](QPoint global){
            auto hit=clipDropWidget(global);
            return hit && (hit==viewport || hit==secondary || viewport->isAncestorOf(hit) || secondary->isAncestorOf(hit));
        };
        timeline->createCameraAtHead=[this]{
            if(movie || take || inGame || scriptRunning || openRequested || shown!=s.frame || s.shotId==-1)return;
            createCamera(viewport,true);
        };
        for(auto action:timeline->clipBindings.actions)registerBinding(action,tr("Clip Editor"),true);
        for(auto action:timeline->motionBindings.actions)registerBinding(action,tr("Motion Editor"),true);
        for(auto action:timeline->graphBindings.actions){
            registerBinding(action,tr("Graph Editor"),true);
            connect(action,&QAction::changed,this,[this]{refreshGraphHints();});
        }
        refreshGraphHints();
        applyKeyboardShortcuts();
        if(!frame->isVisible())restoreEditorGeometry(frame,settings);
        if(!workspace->read(settings,"Workspace/",&detached)){
            defaultLayout();
            // Migrate the previous fixed splitters on first launch.
            if(settings.contains("columns"))workspace->main->restoreState(settings.value("columns").toByteArray());
            if(auto rows=qobject_cast<QSplitter*>(workspace->main->widget(1))){
                if(settings.contains("rows"))rows->restoreState(settings.value("rows").toByteArray());
            }
            if(settings.value("second",false).toBool())showSecondary();
        }else{
            restoreSetLayout();
            restoreMode(settings.value("mode",0).toInt());
            refreshConsole();
        }
    }

    ~Editor(){
        delete particleTool;particleTool=nullptr;petCamera=nullptr;
        if(elementData)settings.setValue("ElementViewer/DataHeader",elementData->header()->saveState());
        if(running)QtEngineFrameSync(0);
        stopAudition();
        qApp->removeEventFilter(this);
        viewport->stopDrag();secondary->stopDrag();
        Floating::reset();Floating::strip=nullptr;
        delete take;take=nullptr;
        tools3d=ViewTools();worldHandles.clear();delete movie;audio.stop();
    }
#include "export_sizes.inl"
    void beginMovie(const QString &dest,int first,int stop,bool mix,bool batch,int width=0,int height=0,bool poster=false,int dpi=0,int layout=0,bool depth=false,MovieEncoding encoding=MovieEncoding(),const ExportCuts &cuts={}){
        if(movie)return;
        if(!SessionMaps::levelLoaded){
            statusBar()->showMessage(tr("Load a map before rendering."),5000);
            if(batch)closed=true;
            return;
        }
        pause();
        if(const auto missing=unavailableShotLevel(first,stop,cuts);!missing.isEmpty()){
            editorWarning("export",missing);
            if(!batch)QMessageBox::warning(this,tr("Export Movie"),missing);
            if(batch)closed=true;
            return;
        }
        // CMovieDoc::StartLayoff: SessionMovieClearDecals sends r_cleardecals.
        if(exportClearDecals && consoleService.submit)consoleService.submit("r_cleardecals");
        const auto suffix=QFileInfo(dest).suffix().toLower();
        int target=suffix=="tga"?2:suffix=="pfm"?3:suffix=="exr"?100:suffix=="png"?5:suffix=="jpg"?8:6;
        if(batch && !width && !height && (depth || target==3 || target==100 || encoding.hdr())){width=1280;height=720;}
        if(!batch)rememberExportSize(poster,width,height,dpi,layout,target,depth);
        if(!HdrExport::worker() && !QtFloatOutputAvailable() && (depth || target==3 || target==100 || encoding.hdr())){
            if(!encoding.codec){if(batch)closed=true;return;}
            QByteArray snapshot;int editorOnly=0;
            auto err=renderSession(snapshot,editorOnly);
            bool cancelled=false;
            if(err.isEmpty()){
                HdrExport::Request job{dest,s.file,first,stop,width,height,dpi,layout,mix,poster,depth,encoding,cuts};
                job.shotOverlay=layoffShotOverlay;
                err=job.run(this,snapshot,cancelled);
                // As finishMovie: the head stays on the last frame laid off.
                if(job.written>0){s.frame=job.playhead(s.frame);++s.revision;++s.clipRevision;}
            }
            if(!err.isEmpty()){
                editorWarning("export",err);
                if(!batch)QMessageBox::warning(this,tr("HDR 3 export"),err);
            }else statusBar()->showMessage(cancelled?tr("Export cancelled"):tr("Exported %1").arg(dest),10000);
            // EndLayoff_2b5190: post-render commands follow a completed user export.
            if(!batch && err.isEmpty() && !cancelled)runPendingRenderCommands(dest);
            if(batch)closed=true;
            return;
        }
        auto job=new MovieExport(this,dest,first,stop,mix,batch,width,height,poster,dpi,layout,depth,encoding);
        job->setCuts(cuts);
        auto error=job->validateDestination();
        if(error.isEmpty())error=job->prepareRecovery(this);
        if(job->declined){delete job;return;}
        movie=job;
        if(!error.isEmpty()){finishMovie(error);return;}
        if(mix)warnOmittedAudio(first,stop,cuts);
        if(movie->next==stop){finishMovie(QString());return;}
        s.frame=movie->cuts.source(movie->next);++s.revision;++s.clipRevision;
        // The level of a session decides where its decals are, so only a film
        // on one level can be shared.
        if(gOptions.autoLoadShotMaps?shotLevelStop(stop)==stop:SessionMaps::same(SessionMaps::live(),s.map))
            job->share([this](const QString &path){
                QByteArray session;int editorOnly=0;
                auto err=renderSession(session,editorOnly);
                return err.isEmpty()?SessionFile::writeBytes(path,session):err;
            });
        else job->alone();
        timeline->presentFrame(true);
    }
    // This process is a hidden helper of another one's export.
    std::unique_ptr<ExportTeam> helper;
    void helpExport(){
        if(!helper->alive(0) || helper->cancelled()){closed=true;return;}
        helper->beat();
        if(!helper->ready())return;
        const auto &board=*helper->board;
        MovieEncoding encoding;
        encoding.codec=movieCodecById(board.codec);
        encoding.crf=board.crf;encoding.bits=board.bits;encoding.chroma=QString::fromLatin1(board.chroma);
        if(!encoding.codec || board.first<0 || board.first+board.total>s.count){closed=true;return;}
        if(bool(board.lighting)!=lightingEnabled())lightingAction->setChecked(board.lighting!=0);
        layoffShotOverlay=board.overlay;
        auto job=new MovieExport(this,QString::fromWCharArray(board.folder)+"/helper."+encoding.codec->suffix,
            board.first,board.first+board.total,false,true,board.width,board.height,false,0,0,false,encoding);
        layoffShotOverlay=-1;
        job->joinTeam(std::move(helper));
        movie=job;
    }
    void finishMovie(QString err){
        // The next segment of a shared export starts on a later tick.
        if(err.isEmpty() && movie->finishSegment())return;
        auto job=movie;movie=0;
        s.frame=job->resume;++s.revision;++s.clipRevision;
        // The HDR 3 parent reads this final count to place its playhead.
        if(HdrExport::worker())HdrExport::progress(job->next-job->first);
        bool cancel=job->cancelled(),batch=job->batch;
        const bool shared=job->shared()!=nullptr;
        err=job->finishExport(this,err,cancel);
        // Other processes may have rendered the end of a shared export.
        if(shared && s.frame!=job->resume){s.frame=job->resume;++s.revision;++s.clipRevision;}
        QString path=job->path;
        const auto retained=job->retainedFolder;
        if(!err.isEmpty()){
            const QString codec=job->encodingName();
            editorWarning("export",tr("'%1', %2, frames %3-%4, output frame %5: %6")
                .arg(path,codec).arg(job->first).arg(job->cuts.source(job->stop-1)).arg(job->cuts.source(job->next)).arg(err));
        }
        delete job;
        // EndLayoff_2b5190: post-render commands follow a completed user export.
        if(!batch && err.isEmpty() && !cancel)runPendingRenderCommands(path);
        pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
        if(batch){
            HdrExport::report(err);
            if(ExportTeam::helperIndex()){closed=true;return;}
            QFile log("sfm-movie.log");
            if(err.isEmpty() && log.open(QIODevice::WriteOnly|QIODevice::Append))log.write(("Qt movie: "+path+"\n").toLocal8Bit());
            closed=true;return;
        }
        if(!err.isEmpty())QMessageBox::warning(this,tr("Export Movie"),err);
        else if(cancel && !retained.isEmpty())statusBar()->showMessage(tr("Export cancelled. Resume by exporting to the same name. Files kept in %1").arg(retained),20000);
        else statusBar()->showMessage(cancel?tr("Export cancelled"):tr("Exported %1").arg(QDir::toNativeSeparators(path)),10000);
    }
    void trackWork(EditorRequest &request){
        if(!workParent.id.isEmpty()){
            if(workParent.shot!=s.shotId || !transforms.contains(workParent.id))clearWorkLock();
            else if(hasWork && worldHandles.contains(workParent.id)){
                workParent.follow(worldHandles[workParent.id]);request.work=workPose;
            }
        }
        if(autoAim->isChecked() && aimAtHandle())request.work=workPose;
    }
    // r2x_qt.cpp:80-85 (open() without a pause) and viewport_toggle_pr.cpp:19-27:
    // opening Render Settings and toggling Progressive Refinement leave the
    // transport running. holdTransport spans a synchronous edit; the
    // one-shot flag skips only the dialog's opening pause().
    bool holdTransport=false,holdTransportOnce=false;
    void pause(){
        if(running && holdTransport)return;
        if(holdTransportOnce){holdTransportOnce=false;if(running)return;}
        const bool wasRunning=running;
        if(running){
            running=false;timeline->stopRunningSelection();syncPlaybackClock();sound();
            for(auto *panel:{viewport,secondary})if(panel)panel->setTransformPathPlaying(false);
        }
        play->setIcon(pressedIcon("cp_play"));play->setToolTip(play->text());
        // CMovieDoc::Pause_2b4790 returns to where review began.
        if(timeline->review.second>timeline->review.first){
            timeline->review={0,0};
            const int back=qBound(0,reviewReturn,qMax(0,s.count-1));reviewReturn=-1;
            if(back!=s.frame){s.frame=back;scrubRequested=true;timeline->reveal();}
        }else if(wasRunning && !(fixedFps && fixedFps->isChecked())){
            // Pause_2b4790 +0x143: the head snap keeps an unlocked head in view.
            const int head=timeline->pausedHead(s.frame);
            if(head!=s.frame){s.frame=head;scrubRequested=true;timeline->reveal();}
        }
    }
    // CMovieDoc::ToggleReview_2b8b10: play the shot under the head from its
    // first frame, then restore the head when playback stops.
    void toggleReview(){
        if(movie || take || inGame || openRequested || s.count<=0)return;
        if(running){if(timeline->review.second>timeline->review.first)pause();return;}
        const Clip *shot=nullptr;
        for(const auto &c:s.clips)if(!c.lane && c.begin<=s.frame && s.frame<c.end){shot=&c;break;}
        if(!shot || shot->end<=shot->begin)return;
        const int back=s.frame,first=qMax(0,shot->begin),end=qMin(s.count,shot->end);
        if(end<=first)return;
        seek(first);
        reviewReturn=back;timeline->review={first,end};
        startShuttle(8);
        if(!running){timeline->review={0,0};reviewReturn=-1;seek(back);return;}
        statusBar()->showMessage(tr("Reviewing shot: frames %1 to %2").arg(first).arg(end-1),2500);
    }
    // CQSFMController::OnRecordKey_9bef0: Clip editor <-> the last used
    // Motion or Graph editor (controller +0x208, default Motion).
    void cycleRecordState(){
        if(movie || take || inGame || openRequested)return;
        if(timeline->mode==0){if(preferMotionEditor)motionMode();else graphMode();}
        else clipMode();
    }
    // CQTimestripEditor::Unk_19e3c0 marks the Tab target with *_preselected.
    void refreshRecordHint(){
        if(auto clip=modes->button(0)){
            // Retail draws the unchecked Clip Editor button with its preselected art.
            QIcon image;
            image.addFile("tools:images/sfm/icon_mode_timeline_preselected.png",QSize(32,32),QIcon::Normal,QIcon::Off);
            image.addFile("tools:images/sfm/icon_mode_timeline_activated.png",QSize(32,32),QIcon::Normal,QIcon::On);
            clip->setIcon(image);
        }
        const char *keys[]={"mode_motioneditor","mode_grapheditor"};
        for(int i=0;i<2;++i){
            auto button=modes->button(i+1);if(!button)continue;
            const bool preferred=(i==0)==preferMotionEditor;
            QIcon image;
            image.addFile(QString("tools:images/sfm/icon_%1%2.png").arg(keys[i],preferred?"_preselected":""),QSize(32,32),QIcon::Normal,QIcon::Off);
            image.addFile(QString("tools:images/sfm/icon_%1_activated.png").arg(keys[i]),QSize(32,32),QIcon::Normal,QIcon::On);
            button->setIcon(image);
            // RetailToolTip appends the bound key, then this x64 note.
            button->setToolTip(i?tr("Graph Editor"):tr("Motion Editor"));
            button->setProperty("toolTipExtra",preferred?tr("\nTab switches here from the Clip Editor."):QString());
        }
    }
    void tick(){
        if(helper)helpExport();
        if(!deferredScript.isEmpty())runDeferredScript();
        if(timeline->viewPreview>=0 && (running || movie || take || openRequested || inGame || particleTool))
            timeline->endViewPreview(false);
        // The viewport Shift preview keeps the manipulator and path drawn (retail states 8/9).
        bool hidden=running || movie || take;
        if(selectionAudio.device){
            if(movie || take || openRequested)selectionAudio.stop();
            else selectionAudio.pump();
        }
        scrubSoundTick();
        if(tools3d.hidden!=hidden){tools3d.hidden=hidden;refreshHandles();}
        if(movie){
            if(HdrExport::worker() && !ExportTeam::helperIndex()){
                HdrExport::progress(movie->next-movie->first);
                HdrExport::cancelled=QFile::exists(HdrExport::folder+"/cancel");
            }
            QString teamError;
            if(movie->cancelled())finishMovie(QString());
            else if(movie->shared() && movie->teamDone(teamError,lightingEnabled()))finishMovie(teamError);
            else if(movie->holding())return;
            else if(movie->stalled())finishMovie(tr("The renderer did not produce a frame for 90 seconds."));
            else {
                const int frame=movie->cuts.source(movie->next+(movie->pendingReadback>=0?1:0));
                if(frame!=s.frame){
                    s.frame=frame;
                    static QElapsedTimer timelineClock;
                    static const MovieWriter *lastMovie=nullptr;
                    if(lastMovie!=movie || !timelineClock.isValid() || movie->next>=movie->stop || timelineClock.elapsed()>=150){
                        lastMovie=movie;
                        timelineClock.restart();
                        timeline->presentFrame(true);
                    }
                }
            }
            return;
        }
        if(take){tickNarration();return;}
        if(particleTool){
            petCamera->advance();particleTool->filmTransport();
        }else{viewport->advance();secondary->advance();recoverAtIdle();}
        if(!running)return;
        auto bounds=timeline->playBounds();
        if(fixedFps->isChecked())playbackFrame=shuttle.advance(playbackFrame);
        else playbackFrame=shuttle.elapsed(start,timer.elapsed(),s.fps);
        const auto position=PreviewPosition::at(playbackFrame,bounds.first,bounds.second,repeatMode);
        bool reverse=position.reverse!=(shuttle.rate<0);
        if(repeatMode==2 && position.frame==bounds.first)reverse=false;
        else if(repeatMode==2 && position.frame==bounds.second-1)reverse=true;
        bool turn=reverse!=reversePreview || (repeatMode==1 && (reverse?position.frame>s.frame:position.frame<s.frame));
        s.frame=position.frame;reversePreview=reverse;
        timeline->advanceRunningSelection(turn);
        if(position.finished){pause();return;}
        if(turn)sound();
        audio.playbackStart=bounds.first;audio.playbackEnd=bounds.second;audio.pump();
    }
    void present(bool frameChanged,bool refined){
        if(browser && !movie)browser->framePresented(refined);
        for(auto h:viewHeaders)h->refresh(shown);
        timeline->presentFrame(frameChanged);viewport->update();
        if(particleTool){
            petCamera->refresh();petCamera->update();particleTool->filmTransport();
        }
    }
    QTreeWidgetItem *controlGroup(QTreeWidgetItem *parent,const ControlFolder &folder){
        QString path;
        foreach(QString part,folder.path.split(QChar(31),Qt::SkipEmptyParts)){
            if(!path.isEmpty())path+=QChar(31);path+=part;
            QTreeWidgetItem *sub=0;
            for(int i=0;i<parent->childCount();++i){
                auto item=parent->child(i);
                if(item->data(0,Qt::UserRole+3).toString()==part){sub=item;break;}
            }
            if(!sub){
                sub=new QTreeWidgetItem(parent,QStringList()<<part);
                sub->setData(0,Qt::UserRole+3,part);
                sub->setForeground(0,QBrush(QColor::fromRgb(path==folder.path?folder.color:folderColors.value(path,0xc8c8c8))));
                sub->setSizeHint(0,QSize(1,18));
            }
            parent=sub;
        }
        return parent;
    }
    FieldKey arrayFocus;
    void populate(){
        if(!arrayFocus.guid.isEmpty() && inspectRead){
            auto request=arrayFocus;arrayFocus={};
            QTimer::singleShot(0,this,[this,request]{restoreArray(request);});
        }
        syncing=true;
        QByteArray key=QByteArray::number(SceneTree::revision)+"/"+QByteArray::number(ScaleControls::revision)+"/"+QByteArray::number(lockRevision)+"/"+QByteArray::number(eyeRevision)+"/"+QByteArray::number(particleRevision)+"/"+cameraGroups.value(s.uid(s.shotId)).selected.toLatin1();
        // Recorded game models (projectiles, gibs) come and go from frame to
        // frame. They only fill the "Recorded models" folder, so keep them
        // in a separate part of the key and do not rebuild the whole tree
        // for them while the playhead is moving.
        QByteArray recorded;
        for(const auto &item:s.items)if(item.kind!=3)
            (item.kind==1?recorded:key)+=QByteArray::number(item.id)+item.name.toUtf8()+'\0'+item.animationSet.toLatin1()+'\0';
        const int split=key.size();key+='\1'+recorded;
        const bool viewChanged=sceneViewChanged();
        bool rebuild=viewChanged || s.shotId!=lastShot || lastItems!=key || lastLightRevision!=lightRevision;
        const bool recordedOnly=rebuild && !viewChanged && s.shotId==lastShot && lastLightRevision==lightRevision &&
            lastItems.size()>split && lastItems.at(split)=='\1' && lastItems.left(split)==key.left(split);
        // Any other change can alter what the preset books bind to.
        if(rebuild && !recordedOnly)++ShotPresets::epoch();
        if(recordedOnly && (running || (scrubClock.isValid() && scrubClock.elapsed()<RecordedSettleMs))){
            rebuild=false;
            if(!recordedRebuildQueued){
                recordedRebuildQueued=true;
                QTimer::singleShot(RecordedSettleMs,this,[this]{
                    recordedRebuildQueued=false;
                    if(!closed && !openRequested && !movie)populate();
                });
            }
        }
        lastLightRevision=lightRevision;
        if(lastClipRevision!=s.clipRevision){timeline->newShot();lastClipRevision=s.clipRevision;}
        if(browser)browser->refresh();
        if(rebuild){
            if(lastShot!=s.shotId){timeline->newShot(true);selectedId.clear();}
            else if(pendingTarget.isEmpty())saveSceneView();
            restoreSelection=0;
            // Active models can change during a shot. Retain transforms by
            // their stable IDs even when the model tree has to be rebuilt.
            QString keepTransform,keepSystem,keepObject;
            const bool restoringRows=!pendingControlSelection.isEmpty();
            QSet<QString> openObjects,selectedRows=pendingControlSelection;
            pendingControlSelection.clear();
            if(selectedRows.isEmpty() && lastShot==s.shotId && focusObject.isEmpty() && pickModel.isEmpty() && pendingTarget.isEmpty()){
                const auto rows=rememberedControls();
                if(rows.size()>1)for(auto row:rows)selectedRows<<rowIdentity(row);
                selectedRows.remove(QString());
            }
            if(lastShot==s.shotId){
                keepObject=objectId(sets->currentItem());
                for(auto id:sceneRows.keys())if(unfilteredOpen(sceneRows[id]))openObjects.insert(id);
            }
            auto shot=s.uid(s.shotId);
            hierarchy=SceneTree::current(shot);sceneRows.clear();
            QMap<int,QString> objects;
            for(auto &l:lights)if(l.shot==shot)objects[l.handle]=l.id;
            for(auto &c:cameraGroups.value(shot).cameras)objects[c.handle]=c.id;
            QSet<QString> openSystems;
            bool systemsExpanded=false;
            if(lastShot==s.shotId){
                keepTransform=currentTransform;
                auto current=sets->currentItem();
                if(current)keepSystem=current->data(0,Qt::UserRole+12).toString();
                for(QTreeWidgetItemIterator iter(sets);*iter;++iter){
                    auto item=*iter;
                    QString id=item->data(0,Qt::UserRole+12).toString();
                    if(id.isEmpty())continue;
                    if(unfilteredOpen(item))openSystems.insert(id);
                    if(unfilteredOpen(item->parent()))systemsExpanded=true;
                }
            }
            QSet<QString> expanded;
            for(auto it=models.constBegin();it!=models.constEnd();++it)if(unfilteredOpen(it.value()))expanded.insert(it.value()->text(0));
            QMap<QString,QTreeWidgetItem*> groups;
            QSet<QString> linked;
            lastShot=s.shotId;lastItems=key;control.clear();
            faceLibrary=FaceLibrary();shotPresets=ShotPresets();faceGesture=PresetBlend();stopFaceDrag();
            forgetBank();curveRows.clear();bank->hide();
            sets->clear();models.clear();refreshElements();
            QTreeWidgetItem *others=0;
            for(int i=0;i<s.items.size();++i){
                Item c=s.items[i];
                QString path=c.info;
                if(c.kind>1)continue;
                if(c.kind==1 && models.contains(c.id))continue;
                if(c.kind==1 && !others){others=new QTreeWidgetItem(sets,QStringList()<<tr("Recorded models"));others->setData(0,Qt::UserRole+22,true);}
                QTreeWidgetItem *it=new QTreeWidgetItem(QStringList()<<c.name);
                if(c.kind)others->addChild(it);else sets->addTopLevelItem(it);
                it->setToolTip(0,path);
                if(!c.animationSet.isEmpty())it->setData(0,SceneTree::SetElementRole,c.animationSet);
                groups[c.name]=it;
                auto target=c.id!=-1?s.uid(c.id):objects.value(c.target,s.ids.value(c.target));
                putObject(it,target);
                if(expanded.contains(c.name))it->setExpanded(true);
                // CQAnimationSetControlModel::data uses the target type, never the display name.
                if(c.id!=-1)it->setIcon(0,icon("model_item"));
                else if(lights.contains(target))it->setIcon(0,icon("light_item"));
                else if(particles.contains(target))it->setIcon(0,icon("particle_item"));
                else if(cameraGroups.value(shot).cameras.contains(target))it->setIcon(0,icon("camera_item"));
                if(c.id==-1)continue;
                models[c.id]=it;it->setData(0,Qt::UserRole,c.id);
            }
            QMultiMap<int,Curve*> ordered;
            for(auto i=curves.begin();i!=curves.end();++i)if(i->shot==s.shotId)ordered.insert(flexFolder(i.value()).order,&i.value());
            for(auto i=ordered.constBegin();i!=ordered.constEnd();++i){
                Curve *c=i.value();
                QTreeWidgetItem *group=models.value(c->scaleOwner!=-1?c->scaleOwner:c->rigOwner!=-1?c->rigOwner:c->eyeOwner!=-1?c->eyeOwner:c->model);
                if(!group && !c->setOwner.isEmpty())group=sceneRows.value(c->setOwner);
                if(!group && !c->camera.isEmpty())group=sceneRows.value(c->camera);
                if(!group){
                    group=groups.value(c->group);
                    if(!group)group=groups[c->group]=new QTreeWidgetItem(sets,QStringList()<<c->group);
                }
                // A stereo control has one tree entry, two native logs.
                // Either log may appear first in the channels clip.
                if(curveRows.contains(c->id))continue;
                auto peer=curveFor(stereoPeer(c->id));
                if(peer && !stereoLeft(c->id))qSwap(c,peer);
                auto label=peer?stereoName(c->id):c->name;
                auto child=new QTreeWidgetItem(controlGroup(group,flexFolder(*c)),QStringList()<<label);
                child->setData(0,Qt::UserRole+2,c->id);curveRows[c->id]=child;
                if(peer){
                    child->setData(0,StereoPeerRole,peer->id);curveRows[peer->id]=child;
                    if(peer->model!=-1)linked.insert(peer->flex());
                }
                if(c->model!=-1){
                    child->setData(0,Qt::UserRole+1,c->flex());
                    child->setData(0,Qt::UserRole+4,c->model);
                    linked.insert(c->flex());
                }
                child->setToolTip(0,tr("%1 / %2\n%3 keys").arg(c->group,c->name).arg(c->keys.size()));
                if(peer)child->setToolTip(0,child->toolTip(0)+tr("\n%1 / %2\n%3 keys").arg(peer->group,peer->name).arg(peer->keys.size()));
                if((c->id==selectedId || (peer && peer->id==selectedId)) && savedCurrentControl.isEmpty())restoreSelection=child;
            }
            for(auto it=models.constBegin();it!=models.constEnd();++it){
                const auto &weights=s.weights[it.key()];
                QTreeWidgetItem *face=0;
                for(auto j=weights.constBegin();j!=weights.constEnd();++j){
                    QString k=s.flex(it.key(),j.key());
                    if(linked.contains(k))continue;
                    if(!face)face=new QTreeWidgetItem(it.value(),QStringList()<<tr("Flex controllers"));
                    auto child=new QTreeWidgetItem(face,QStringList()<<j.key());
                    child->setData(0,Qt::UserRole+1,k);child->setData(0,Qt::UserRole+4,it.key());
                }
            }
            populateBones();populateTransforms();populateLights(groups);populateParticles();addComponentRows(sets);arrangeObjects(keepObject,openObjects);labelLocks();
            static_cast<AnimationTree*>(sets)->refreshIndicators();
            if(!openSystems.isEmpty() || systemsExpanded || !keepTransform.isEmpty() || !keepSystem.isEmpty()){
                for(QTreeWidgetItemIterator iter(sets);*iter;++iter){
                    auto item=*iter;auto id=item->data(0,Qt::UserRole+12).toString();
                    if(!id.isEmpty()){
                        if(openSystems.contains(id))item->setExpanded(true);
                        if(systemsExpanded)item->parent()->setExpanded(true);
                    }
                    if(!restoreSelection && ((!keepTransform.isEmpty() && item->data(0,Qt::UserRole+8).toString()==keepTransform) ||
                        (!keepSystem.isEmpty() && keepSystem==id)))restoreSelection=item;
                }
            }
            restoreSceneView();
            if(restoreSelection){
                for(auto p=restoreSelection->parent();p;p=p->parent())p->setExpanded(true);
                sets->setCurrentItem(restoreSelection);
            }
            if(!selectedRows.isEmpty() && (!restoreSelection || selectedRows.contains(rowIdentity(restoreSelection)))){
                for(QTreeWidgetItemIterator it(sets);*it;++it)
                    if(!controlSuppressed(*it) && selectedRows.contains(rowIdentity(*it))){
                        if(restoringRows)for(auto p=(*it)->parent();p;p=p->parent())p->setExpanded(true);
                        (*it)->setSelected(true);
                    }
            }
            for(auto action:aseCreateMenu->actions()){
                if(action->isSeparator())break;
                action->setEnabled(s.shotId!=-1);
            }
            restoreSetView();
        }
        if(rebuild || lastRevision!=s.revision){
            if(!rebuild)static_cast<AnimationTree*>(sets)->refreshSelectability();
            for(auto id:lights.keys()){
                auto item=sceneRows.value(id);if(!item)continue;
                if(!id.isEmpty() && lights.contains(id) && !(lights[id].driven&DriveVisibility))
                    item->setCheckState(0,lights[id].state.visible?Qt::Checked:Qt::Unchecked);
            }
            for(auto i=models.constBegin();i!=models.constEnd();++i)
                i.value()->setCheckState(0,QtVisible(i.key())?Qt::Checked:Qt::Unchecked);
            refreshDagEyes();
        }
        static_cast<AnimationTree*>(sets)->setWorkParent(workParent.id);
        viewport->refresh();secondary->refresh();
        for(auto h:viewHeaders)h->refresh(s.frame);
        syncLensSpins(rebuild);
        const bool restoreGraph=rebuild && pendingGraphFilter.shot>=0 && s.shotId>=0;
        if(restoreGraph)resumeGraphFilter();
        selectControl();lastRevision=s.revision;
        if(restoreGraph && graphFilter.shot>=0)focusRestoredGraphRow();
        if(rebuild && pendingGraphView.span && s.shotId>=0)resumeGraphView();
        syncing=false;
        if(firstGraphActivation){
            firstGraphActivation=false;
            if(timeline->mode==2)queueGraphFlatten();
        }
    }
    void push(QString k,float v){
        if(!syncing && !k.isEmpty() && s.get(k,-1)!=v)history.push(new Change(k,v));
    }
    void dragEnterEvent(QDragEnterEvent *e){
        QString path=e->mimeData()->urls().size()==1?e->mimeData()->urls().first().toLocalFile():QString();
        if(path.endsWith(".dmx",Qt::CaseInsensitive) || path.endsWith(".mdl",Qt::CaseInsensitive) || supportedSoundPath(path))
            e->acceptProposedAction();
    }
    void dropEvent(QDropEvent *e){
        if(e->mimeData()->urls().size()!=1)return;
        QString path=e->mimeData()->urls().first().toLocalFile();
        e->acceptProposedAction();
        if(path.endsWith(".mdl",Qt::CaseInsensitive))insertModel(path);
        else if(supportedSoundPath(path))soundDialog(0,s.frame,path);
        else openFile(path);
    }
    void saveLayout(){
        if(resetSettingsPending){
            settings.clear();settings.sync();
            QSettings scriptSettings("../qt-scripts.ini",QSettings::IniFormat);
            scriptSettings.clear();scriptSettings.sync();
            return;
        }
        saveNumberedLayout(activeLayout);
        settings.setValue("Viewport/Tool",tools3d.mode);settings.setValue("Viewport/Handles",tools3d.all);
        community->save(settings);
        workspace->write(settings,"Workspace/");
        saveSetLayout();settings.setValue("mode",timeline->mode);
        saveEditorGeometry(editorFrame,settings);settings.sync();
    }
    void closeEvent(QCloseEvent *ev){
        if(particleTool){particleTool->close();ev->ignore();return;}
        if(movie || scriptRunning || take || inGame){ev->ignore();return;}
        pause();
        if(!canLeave(true)){ev->ignore();return;}
        if(optionsPanel && !optionsPanel->confirmClose()){ev->ignore();return;}
        if(scripts && !scripts->confirmClose()){ev->ignore();return;}
        SessionRecovery::finish();saveLayout();closed=true;ev->accept();
    }
    bool canLeave(bool quitting=false){
        if(cleanProject())return true;
        int answer=documentPrompt(quitting);
        if(answer==0){saveCurrent();return cleanProject();}
        return answer==2;
    }
public slots:
private:
#include "filemenu.inl"
#include "clip_controls.inl"
#include "history_panel.inl"
#include "clip_labels.inl"
#include "retime_controls.inl"
#include "trim_dialog.inl"
#include "track_cleanup.inl"
#include "track_group_controls.inl"
#include "track_visibility.inl"
#include "aux_clip_controls.inl"
#include "aux_batch_controls.inl"
#include "stick_controls.inl"
#include "aux_clipboard.inl"
#include "overlay_track.inl"
#include "overlay_controls.inl"
#include "clip_effect_controls.inl"
#include "frustum_controls.inl"
#include "shot_list.inl"
#include "clip_browser.inl"
#include "clip_bin.inl"
#include "help_extras.inl"
#include "settings_io.inl"
#include "layer_edit.inl"
#include "static_channels.inl"
#include "layer_dialog.inl"
#include "shared_log_dialog.inl"
#include "set_controls.inl"
#include "ase_reorder.inl"
#include "clip_export.inl"
#include "track_group_files.inl"
#include "transfer_controls.inl"
#include "map_controls.inl"
#include "shot_levels.inl"
#include "recovery.inl"
#include "work_lock.inl"
#include "handle_controls.inl"
#include "scene_tree_controls.inl"
#include "ase_search.inl"
#include "dag_visibility.inl"
#include "lock_controls.inl"
#include "preset_controls.inl"
#include "remap_slider.inl"
#include "control_entry.inl"
#include "face_drag.inl"
#include "animated_capture.inl"
#include "anchor_controls.inl"
#include "preset_edit.inl"
#include "preset_manager.inl"
#include "procedural_controls.inl"
#include "motion_sample_controls.inl"
#include "generate_samples.inl"
#include "motion_filter_dialogs.inl"
#include "falloff_ui.inl"
#include "speech_controls.inl"
#include "transform_controls.inl"
#include "model_controls.inl"
#include "map_entities.inl"
#include "sound_picker_controls.inl"
#include "sound_controls.inl"
#include "sound_audition.inl"
#include "narration_controls.inl"
#include "game_take_controls.inl"
#include "camera_controls.inl"
#include "existing_set_controls.inl"
#include "lens_edits.inl"
#include "light_controls.inl"
#include "element_viewer.inl"
#include "refinement_controls.inl"
#include "animation_file_controls.inl"
#include "film_animations.inl"
#include "taunt_controls.inl"
#include "particle_controls.inl"
#include "sound_xml.inl"
#include "particle_create_controls.inl"
#include "ase_fx_controls.inl"
#include "particle_definition_controls.inl"
#include "pet_tool.inl"
#include "edit_clip_commands.inl"
#include "edit_graph_commands.inl"
#include "edit_tree_commands.inl"
#include "edit_commands.inl"
public slots:
    void showScripts();
    void showStoryboard();
    void captureStoryboard();
    void resumeStoryboard();
    void showComic();
    void runMenuScript();
    void fillScripts();
    void scriptFolder();
    void removeDagConstraints(){runEditorScript("sfm.RemoveConstraints()",QString(),1);}
    void inspectChildren(QTreeWidgetItem *item);
    void inspectValue();
    void shotProperties(int);
    void chooseTint();
    void inspectClip(int);
    void applyInspected();
    void revertInspected();
    void editInspected(QTreeWidgetItem*,int);
    void filterFields();
    void refreshElements();
    void elementMenu(QPoint point);
    void setMenu(QPoint point);
    void extractPhonemes(){extractDialog(-1);}
    void extractClip(int i){extractDialog(i);}
    void speechFilter(int mode){
        auto box=qobject_cast<QWidget*>(sender()->property("settings").value<QObject*>());
        if(box)box->setEnabled(!mode);
    }
    void repeatModelAnimation(){animationDialog(true,false,true);}
    void repeatCameraAnimation(){animationDialog(true,true,true);}
    void importModelAnimation(){animationDialog(true,false);}
    void exportModelAnimation(){animationDialog(false,false);}
    void importCameraAnimation(){animationDialog(true,true);}
    void exportCameraAnimation(){animationDialog(false,true);}
    void bakeProcedures(){setProcedures(false);}
    void enableProcedures(){setProcedures(true);}
    void setProcedures(bool enable){
        pause();int handle=selectedCharacter();
        if(handle==-1 || shown!=s.frame)return;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        auto error=Procedures::change(handle,history,enable);
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty()){QMessageBox::warning(this,tr("Procedural Bones"),error);return;}
        populate();
        statusBar()->showMessage(enable?tr("Live procedural bones enabled."):tr("Procedural motion baked to editable bone keys."),6000);
    }
    void bakeBiped(){
        pause();int handle=selectedCharacter();
        if(handle==-1 || shown!=s.frame){statusBar()->showMessage(tr("Select a rigged character in the current shot."),6000);return;}
        QApplication::setOverrideCursor(Qt::WaitCursor);
        auto error=Biped::bake(s.uid(handle),history);
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty()){QMessageBox::warning(this,tr("Bake Biped Motion"),error);return;}
        populate();if(models.contains(handle))sets->setCurrentItem(models[handle]);
        statusBar()->showMessage(tr("Rig motion baked onto the skeleton. Undo to return to the editable rig."),6000);
    }
    void removeBiped(){
        pause();int handle=selectedCharacter();
        auto id=s.uid(handle);
        if(handle==-1 || shown!=s.frame || !Biped::known(id)){
            statusBar()->showMessage(tr("Select a character with a supported biped rig."),6000);return;
        }
        if(!Biped::freeHandles(Biped::current(id))){
            statusBar()->showMessage(tr("Unlock the rig and its dependent controls before removing it."),6000);return;
        }
        history.push(new Biped::Remove(id));
        populate();if(models.contains(handle))sets->setCurrentItem(models[handle]);
        statusBar()->showMessage(tr("Original motion restored. Undo to recover your rig edits."),6000);
    }
    void applyBiped(){
        pause();int handle=selectedCharacter();
        if(handle==-1 || shown!=s.frame){statusBar()->showMessage(tr("Select a biped character in the current shot."),6000);return;}
        auto id=s.uid(handle);
        QApplication::setOverrideCursor(Qt::WaitCursor);
        auto err=Biped::install(id);
        QApplication::restoreOverrideCursor();
        if(!err.isEmpty()){QMessageBox::warning(this,tr("Apply Biped Rig"),err);return;}
        history.push(new Biped::Add(id));
        populate();pickControl(Biped::active.value(id).live.poses.first());
        statusBar()->showMessage(tr("Biped rig applied. Select the hand and foot controls to pose the limbs."),7000);
    }
    void importSequence(){importSelectedSequence(false);}
    void importSelectedSequence(bool partial){
        pause();auto shot=speechShot();int handle=selectedCharacter();
        if(!shot || s.frame<shot->begin || s.frame>=shot->end || !models.contains(handle)){
            statusBar()->showMessage(tr("Select a model in the Animation Set Editor at the current shot."),5000);return;
        }
        auto id=s.uid(handle);
        AddedModel m;m.name=models[handle]->text(0);m.shot=s.uid(s.shotId);
        if(addedModels.contains(id)){
            auto &current=addedModels[id];m.path=current.path;m.pose=current.pose;
        }else{
            m.path=s.recorded.value(id).path;
            auto property=[&](const char *name){
                FieldData field={};int v=0;
                if(fieldAccess && fieldAccess(s.film,handle,nullptr,name,-1,field,2,nullptr))memcpy(&v,field.value,4);
                return v;
            };
            m.pose.skin=property("skin");m.pose.body=property("body");
        }
        QString modelIssue;
        if(!validModel(m,false,&modelIssue)){
            editorWarning("sequence",tr("Model '%1' (%2), shot '%3': %4").arg(m.name,m.path,s.shot,modelIssue));
            statusBar()->showMessage(tr("The selected studio model is unavailable."),6000);return;
        }
        auto selection=selectedAnimationChannels();
        SequencePicker picker(this,m,timeline,handle,partial?&selection.parts:nullptr);
        if(!picker.model){statusBar()->showMessage(tr("No sequences available for %1.").arg(m.name),6000);return;}
        if(partial){
            bool root=false,bones=false;
            for(auto &t:transforms)if(t.shot==s.shotId && t.model==handle){
                int mask=selection.parts.value(t.id);
                if(t.bone==-1 && (mask&0x0e) && (mask&0x70))root=true;
                if(t.bone>=0 && mask)bones=true;
            }
            if(!bones && !root){QMessageBox::information(this,picker.windowTitle(),tr("Select bone controls or the complete root transform."));return;}
            if(!root)picker.root.removeItem(1);
            if(!bones){picker.root.setCurrentIndex(1);picker.root.setEnabled(false);}
            picker.setWindowTitle(tr("Import Sequence into Selected Controls  -  %1").arg(m.name));
            picker.layout()->addWidget(new QLabel(tr("Only selected bone channels will change. An axis selects its entire position or rotation channel.")));
        }
        QSet<QString> eligible;
        for(const auto &t:transforms)if(t.model==handle && (!partial || selection.parts.value(t.id)) && canAnimateStatic(t.id))
            eligible.insert(t.id);
        int staticBones=0;
        for(const auto &guid:eligible)if(transforms[guid].bone>=0)++staticBones;
        if(staticBones){
            auto info=new QLabel(staticBones==1?tr("1 static bone will receive animation channels."):
                tr("%1 static bones will receive animation channels.").arg(staticBones));
            info->setToolTip(tr("Position and rotation channels are created together. Unselected components and poses outside the range retain their original values."));
            picker.layout()->addWidget(info);
        }
        if(!picker.exec())return;
        SequenceSkips skipped;
        QVector<SequenceTrack> animated;
        QMap<QString,Samples> created;
        auto error=bakeSequence(picker,handle,m,skipped,eligible,animated,created,partial?&selection.parts:nullptr);
        if(error.isEmpty()){
            auto label=tr("Import Sequence - %1").arg(picker.label());
            if(created.isEmpty()){
                history.beginMacro(label);
                for(auto &track:animated)track.commit(history);
                history.endMacro();
            }else{
                QSet<QString> ids;
                for(const auto &guid:eligible)if(created.contains(staticId(guid,0)) || created.contains(staticId(guid,1)))ids.insert(guid);
                error=createTransformChannels(ids,label,created,animated,picker.root.currentData().toInt()==1 && picker.holdEnd());
            }
        }
        if(!error.isEmpty() || skipped.total)
            editorWarning("sequence",tr("'%1' on '%2' (%3), shot '%4', frames %5-%6. %7 %8")
                .arg(picker.label(),m.name,m.path,s.shot).arg(picker.first).arg(picker.last).arg(error,skipped.summary()));
        if(!error.isEmpty()){QMessageBox::warning(this,picker.windowTitle(),error);return;}
        selectControl();timeline->update();
        auto msg=tr("Imported %1 on %2 at frames %3 to %4.").arg(picker.label(),m.name).arg(picker.first).arg(picker.last);
        if(skipped.total)msg+=tr(" Skipped %1 channels. See the console for details.").arg(skipped.total);
        statusBar()->showMessage(msg,9000);
    }
    void showProcedural(){
        if(timeline->mode!=1)motionMode();
        revealPresets();faceGroup->setCurrentIndex(0);selectControl();
    }
    // Retail SetShowSoundwave_1190a0 / SetBookmarksAttachedToLogs_119150 only
    // read the key, so both options reset each session; drop any stored value.
    void storeSoundwave(bool){settings.remove("MotionEditor/ShowSoundwave");}
    void changeSampleRate(int op){processSamples(op);}
    void openSampleFilter(bool jitter){filterSamplesDialog(jitter);}
    void previewSampleFilter(){previewFilterSamples();}
    void finishSampleFilter(int result){endFilterSamples(result);}
    void storeMarkAttachment(bool){settings.remove("MotionEditor/BookmarksAttachedToLogs");}
    void deleteMotion(bool cut){removeSamples(cut);}
    void retimeMotion(int stage){handleTimeDrag(stage);}
    void copyMotion(){
        if(timeline->mode!=1)return;
        motionCopy.clear();prepareMotion(Procedural::None);motionGesture=Procedural::Gesture();
        statusBar()->showMessage(tr("Copied %1 motion channels.").arg(motionCopy.size()),4200);syncProcedural();
    }
    void pasteMotion(){
        if(timeline->mode!=1)return;
        const int depth=history.index();
        prepareMotion(Procedural::Paste);applyProcedure(1);
        // PasteSamples_119900 records CUndoScopeGuard("Paste Samples"); the
        // procedural Paste slider keeps "Apply 'Paste' Preset".
        if(history.index()>depth)if(auto command=history.command(history.index()-1))
            if(command->text()==tr("Apply '%1' Preset").arg(Procedural::names[Procedural::Paste])){
                const_cast<QUndoCommand*>(command)->setText(tr("Paste Samples"));
                if(workspace->active(PanelWorkspace::History))refreshHistory();
                refreshEditMenu();
            }
        motionGesture=Procedural::Gesture();timeline->update();selectControl();
    }
    void beginProcedure(){
        const bool paused=!running;
        prepareMotion(static_cast<CQSlider*>(sender())->id.toInt());
        if(paused && motionGesture.id)timeline->beginHoldEdgePreview();
    }
    void blendProcedure(int amount){
        if(timeline->mode!=1 || !motionGesture.id)return;
        applyProcedure(amount/1000.f);timeline->update();
    }
    void endProcedure(){
        auto bar=static_cast<CQSlider*>(sender());bar->blockSignals(true);bar->setValue(0);bar->blockSignals(false);
        motionGesture=Procedural::Gesture();timeline->endHoldEdgePreview();selectControl();
    }
    void enableAnimatedPresets(bool enabled){
        settings.setValue("AnimationSetEditor/AnimatedPresets",enabled);
        faceGesture=PresetBlend();populatePresets();
    }
    void createFacePreset(){
        if(faceOwners.isEmpty()){warnPreset(tr("Select controls on one or more animation sets."));return;}
        newPresetDialog();
    }
    void faceGroupOptions(){
        auto button=qobject_cast<QWidget*>(sender());if(button)presetActions(-1,button->mapToGlobal(QPoint(0,button->height())));
    }
    void groupTabOptions(QPoint at){
        auto tabs=faceGroup->findChild<QTabBar*>();
        if(!tabs)return;
        int index=tabs->tabAt(tabs->mapFrom(faceGroup,at));
        if(index<0)return;
        faceGroup->setCurrentIndex(index);presetActions(-1,faceGroup->mapToGlobal(at));
    }
    void facePoseOptions(QPoint at){
        auto bar=static_cast<CQSlider*>(sender());if(bar)presetActions(bar->id.toInt(),bar->mapToGlobal(at));
    }
    void showFacePresets(){chooseFaceModel();}
    void faceTabChanged(){selectControl();revealActiveSlider();}
    void presetCategory(){
        if(sender()==faceGroup && !groupName().isEmpty())preferredGroup=groupName();
        faceGesture=PresetBlend();populatePresets();
    }
    void beginPreset(){
        const bool paused=!running;
        pause();
        auto bar=static_cast<CQSlider*>(sender());
        int group=faceGroup->currentIndex(),index=bar->id.toInt();
        faceGesture=PresetBlend();
        if(group<0 || group>=shotPresets.groups.size() || index<0 || index>=shotPresets.groups[group].poses.size())return;
        auto pose=selectedPose(shotPresets.groups[group].poses[index]);
        if(!resolveAnchors(pose)){
            statusBar()->showMessage(tr("Unable to apply this anchor. Check for locked, scaled or missing transforms."),6000);return;
        }
        if(!group && timeline->mode==2){
            QMap<int,AddedModel> defaults;
            for(const auto &id:presetBones){
                auto t=transforms.constFind(id);
                if(t==transforms.constEnd() || currentLink(id).flags)continue;
                for(int r=0;r<2;++r){
                    PoseKey value={};
                    if(presetPart(id,r) && controlDefault(*t,r,value,defaults))pose.bones[r][id]=value;
                }
            }
        }
        // In Graph mode the tree names physical rotation axes. Convert
        // these to the QAngle components used when stamping a pose.
        if(timeline->mode==2)for(auto it=pose.parts.begin();it!=pose.parts.end();++it){
            int bits=it.value();it.value()=bits&0x0e;
            for(int i=3;i<6;++i)if(bits&(2<<i))it.value()|=2<<componentAxis(i);
        }
        if(beginGraphKeyBlend(pose))return;
        faceGesture.begin(pose,balance->value(),timeline,motionDefaults);
        if(paused && faceGesture.gesture)timeline->beginHoldEdgePreview();
        if(!faceGesture.gesture)statusBar()->showMessage(tr("Cannot apply this preset. Check the selected channels, locks, clip range and stereo balance."),5000);
    }
    void blendPreset(int amount){
        if(timeline->blendGraphKeys(amount/1000.f))return;
        if(faceGesture.gesture && faceGesture.mode==timeline->mode){
            faceGesture.update(history,amount/1000.f);timeline->update();
        }
    }
    void endPreset(){
        auto bar=static_cast<CQSlider*>(sender());bar->blockSignals(true);bar->setValue(0);bar->blockSignals(false);
        faceGesture=PresetBlend();timeline->endKeyBlend();timeline->endHoldEdgePreview();selectControl();
    }
    void toggleSceneLock(QString child,int parts){
        if(!controlLabels.contains(child) || !parts || shown!=s.frame)return;
        pause();
        // CQAnimationSetControlModel::setData clears an existing override,
        // including a custom parent. The context menu can unlock one part.
        bool unlock=currentLink(child).flags!=0;
        auto parent=unlock?QString():sceneLockRoots.value(s.shotId);
        auto error=changeLock(child,parent,unlock?0:parts,0);
        if(!error.isEmpty())statusBar()->showMessage(error,7000);
    }
    void dropLock(QString child,QString parent,bool wholeSets,int parts){
        pause();
        if(!controlLabels.contains(child) || !controlLabels.contains(parent) || shown!=s.frame)return;
        if(wholeSets && models.contains(transforms.value(child).model) && models.contains(transforms.value(parent).model)){
            lockSets(transforms.value(child).model,transforms.value(parent).model);return;
        }
        // 0x84110 locks any two sets (LockTransformControls_8ec70). Camera,
        // light and DAG sets resolve to their root transforms here.
        if(wholeSets)parts=3;
        if(parts<1 || parts>3)return;
        auto error=changeLock(child,parent,parts,0);
        if(!error.isEmpty()){statusBar()->showMessage(error,7000);return;}
        pickControl(child);
        QString name=controlLabels.value(child);
        if(parts!=3)name+=parts==1?" / pos":" / rot";
        statusBar()->showMessage(tr("Locked %1 to %2").arg(name,controlLabels.value(parent)),5000);
    }
    void lockControl(){lockDialog(false);}
    void unlockControl(){lockDialog(true);}
    void unlockStill(){lockDialog(true,true);}
    void lockParent(){auto link=currentLink(selectedDag());if(!link.parent.isEmpty())pickControl(link.parent);}
    void handleButton(){
        auto b=static_cast<HandleButton*>(sender());
        int mode=b->mode;
        if((mode==ViewTools::Move || mode==ViewTools::Rotate) && b->doubleClicked)++mode;
        switchHandle(mode);
    }
    void switchHandle(int mode){
        if((mode==ViewTools::Move || mode==ViewTools::Rotate) && QApplication::keyboardModifiers()&Qt::ShiftModifier)++mode;
        applyHandleMode(mode);
    }
    void applyHandleMode(int mode){
        tools3d.mode=mode;
        for(auto button:handles)button->refresh();
        refreshHandles();
        if(mode!=ViewTools::Select)statusBar()->showMessage(tr("Hold Ctrl to pick. During a screen move, Shift snaps to surfaces and Ctrl snaps to controls. Shift slows axis drags."),5000);
    }
    void lockedHandle(const QString &reason){statusBar()->showMessage(reason,6500);}
    bool lightingEnabled()const{return lightingAction->isChecked();}
    bool flipping()const{return stereoFlip->isChecked();}
    void toggleStereoFlip(bool on){
        ++s.revision;
        if(!on)return;
        FieldKey key={{},"on"};FieldChange field;
        bool refining=progressiveHandle!=-1 && fieldRead(progressiveHandle,key,field) &&
            (field.type==4?field.value.at(0)!=0:fieldText(field).toInt()!=0);
        statusBar()->showMessage(refining?tr("Stereo Flip needs Progressive Refinement turned off in Render Settings."):
            tr("Stereo Flip alternates eyes in the scene camera."),7000);
    }
    bool progressiveRefinementOn()const{
        if(progressiveHandle==-1)return false;
        FieldKey key={{},"on"};FieldChange field;
        return fieldRead(progressiveHandle,key,field) &&
            (field.type==4?field.value.at(0)!=0:fieldText(field).toInt()!=0);
    }
    void toggleProgressiveRefinement(bool on){
        if(progressiveHandle==-1)return;
        FieldKey key={{},"on"};FieldChange field;
        bool exists=fieldRead(progressiveHandle,key,field);
        int type=exists?field.type:4;
        QString text=type==4?(on?"true":"false"):QString::number(on);
        holdTransport=true;
        // viewport_toggle_pr.cpp:19-27: SetSessionProgressiveRefinementEnabled
        // only, which records no undo step (setSessionField).
        FieldChange before;
        setSessionField(progressiveHandle,"on",type,text,key,before);
        holdTransport=false;
        ++s.revision;
    }
    void toggleShotIdOverlay(bool on){showShotIdOverlay=on;refreshHandles();}
    void toggleCameraFrustum(bool on){showCameraFrustum=on;refreshHandles();}
    void requestFrustumDelete(Viewport *panel,int kind){
        if(!panel->available() || !panel->lightId.isEmpty() || movie || take || inGame || openRequested ||
           shown!=s.frame || s.shotId==-1 || panel->frame.isNull())return;
        pause();
        frustumView=panel;frustumQuery=kind;frustumFrame=s.frame;frustumShot=s.shotId;
        statusBar()->showMessage(tr("Checking render bounds at frame %1...").arg(s.frame),3000);
    }
    void unloadMap(){
        if(movie || take || inGame || openRequested || !SessionMaps::levelLoaded)return;
        pause();
        // autoLevel stays: the host would load any level that differs from
        // the one just unloaded.
        SessionMaps::gate=SessionMaps::Gate();
        SessionMaps::levelLoaded=false;
        SessionMaps::unloadRequested=true;
        SessionMaps::reloadRequested=false;
        statusBar()->showMessage(tr("Unloading map."),5000);
    }
    void showHandles(bool value){tools3d.all=value;refreshHandles();}
    void pickHandle(QString id,bool extend){pickControl(id,extend);}
    void followAxis(int axis){if(timeline->mode)axisMenu->setCurrentIndex(axis);}
    // Graph rotation curves use physical XYZ (roll, pitch, yaw). DmeLog
    // motion masks index QAngle (pitch, yaw, roll) in the Motion Editor.
    int componentAxis(int native)const{
        if(timeline->mode==2 && native>=3)return native==3?5:native-1;
        return native;
    }
    void selectAxisRow(int axis){
        auto row=sets->currentItem();
        if(!row || !row->isSelected() || !row->data(0,ComponentRole).isValid())return;
        for(int i=0;i<6;++i)if(componentAxis(i)==axis && !(row->data(0,ComponentRole).toInt()&(2<<i))){
            auto target=transformRow(row)->child(i/3)->child(i%3);
            sets->setCurrentItem(target);sets->scrollToItem(target);return;
        }
    }
    void refreshDrawMask(){
        auto menu=qobject_cast<QMenu*>(sender());if(!menu)return;
        FieldKey key;bool exists;
        int mask=drawMask(menu,key,exists);
        for(auto a:menu->actions()){
            a->setEnabled(renderHandle!=-1 && !movie && !take && !inGame);
            a->setChecked((mask&a->data().toInt())!=0);
        }
    }
    void toggleDrawMask(bool enabled){
        auto action=qobject_cast<QAction*>(sender());
        auto menu=action?qobject_cast<QMenu*>(action->parent()):nullptr;
        if(!menu || renderHandle==-1 || movie || take || inGame)return;
        FieldKey key;bool exists;int mask=drawMask(menu,key,exists),bit=action->data().toInt();
        auto text=QString::number(enabled?mask|bit:mask&~bit);
        // A renderSettings mask: SetSessionSetting, no undo step.
        const QByteArray name=key.name;FieldChange before;
        setSessionField(renderHandle,name,exists?0:2,text,key,before);
    }
    void enterGameMode(){
        if(inGame || movie || take || scriptRunning || openRequested || QApplication::activeModalWidget())return;
        if(SessionMaps::gate.phase!=SessionMaps::Gate::Idle)return;
        if(!SessionMaps::levelLoaded){statusBar()->showMessage(tr("Load a map before entering Game Mode."),5000);return;}
        pause();viewport->stopDrag();secondary->stopDrag();gameCommand=EnterGame;
    }
    void teleportPlayer(){
        auto view=sender()->property("secondary").toBool()?secondary:viewport;
        if(!view->available()){statusBar()->showMessage(tr("No camera in this viewport."),5000);return;}
        pause();gamePose=view->currentPose();gameCommand=TeleportToView;
    }
    void resetPlayer(){gameCommand=ResetPlayer;}
    void viewportMenu(QPoint pos){
        pause();auto panel=sender()==secondary?secondary:viewport;
        QMenu menu(panel);
        // ShowViewportMenu 0x1ac960 order: Render Settings, Progressive Refinement |
        // Enable Lighting, Display, Draw Game Entities, Draw Tool Objects | Game,
        // Delete | Reset Pivot, Center Pivot In View | Load/Unload Map. The x64
        // control, camera and creation items follow the retail block.
        menu.addAction(panel->viewKeys.caption(RenderView),this,SLOT(refinementDialog()));
        menu.addAction(progressiveAction);
        menu.addSeparator();
        addViewportDisplayMenu(&menu,panel);
        addGameMenu(&menu,panel,true);
        auto deleteMenu=menu.addMenu(tr("Delete"));
        auto modelsOut=deleteMenu->addAction(tr("Models Outside Camera Frustum"));
        auto particlesOut=deleteMenu->addAction(tr("Particles Outside Camera Frustum"));
        bool canCull=panel->available() && panel->lightId.isEmpty() && !movie && !take && !inGame &&
                     !openRequested && shown==s.frame && s.shotId!=-1 && !panel->frame.isNull();
        modelsOut->setEnabled(canCull);particlesOut->setEnabled(canCull);
        menu.addSeparator();
        auto reset=menu.addAction(tr("Reset Pivot"));
        auto pivot=menu.addAction(panel->viewKeys.caption(CenterView,tr("Center Pivot In View")));
        reset->setVisible(hasPivotControl());pivot->setVisible(hasPivotControl());
        menu.addSeparator();
        // ShowViewportMenu 0x1ac960 offers neither map item while a map is loading.
        if(SessionMaps::reloadRequested || SessionMaps::unloadRequested){}
        else if(!SessionMaps::levelLoaded)menu.addAction(tr("Load Map..."),this,SLOT(loadMap()));
        else menu.addAction(tr("Unload Map"),this,SLOT(unloadMap()));
        if(const int shot=shotAt(s.frame);shot>=0)shotLevelMenu(menu,{s.clips[shot].id});
        menu.addSeparator();
        auto nearby=panel->controlsBy(pos);QMap<QAction*,QString> controls;
        if(!nearby.isEmpty()){
            auto list=menu.addMenu(tr("Select control"));
            if(nearby.size()>1 && tools3d.timeline && !tools3d.hidden)list->addSection(tr("Cycle with Ctrl+Alt+Wheel"));
            for(auto id:nearby){
                auto h=worldHandles.value(id);auto t=transforms.constFind(id);
                if(t==transforms.constEnd())continue;
                QString name=panel->controlLabel?panel->controlLabel(id):h.name;
                auto pick=list->addAction(name.replace("&","&&"));controls[pick]=id;
                connect(pick,&QAction::hovered,panel,[panel,id]{panel->previewControl(id);});
                if(id==tools3d.selected){pick->setCheckable(true);pick->setChecked(true);}
            }
            connect(list,&QMenu::aboutToHide,panel,[panel]{panel->previewControl({});});
        }
        bool selected=worldHandles.contains(tools3d.selected);
        auto frame=menu.addAction(panel->viewKeys.caption(FrameView,tr("Frame Selected Controls")));
        auto aim=menu.addAction(panel->viewKeys.caption(AimView,tr("Aim Work Camera at Manipulator")));
        frame->setEnabled(canFrameControls());aim->setEnabled(selected);
        auto follow=menu.addAction(tr("Set Work Camera Lock"));follow->setEnabled(selected);
        menu.addAction(releaseWork);
        menu.addAction(panel->directEdit);menu.addAction(panel->aimAction);menu.addAction(allControls);

        auto clear=menu.addAction(tr("Clear Selection"));clear->setEnabled(selected);
        menu.addSeparator();
        auto work=menu.addAction(panel->viewKeys.caption(ToggleView,panel->useWork?tr("Switch to Scene Camera"):tr("Switch to Work Camera")));
        auto observer=menu.addAction(tr("Move Work Camera to Map Start"));
        observer->setEnabled(panel->available());
        auto create=menu.addAction(panel->viewKeys.caption(NewViewCamera,tr("New Camera from View...")));
        auto focus=menu.addAction(tr("Focus Scene Camera on Selected Control"));
        focus->setEnabled(selected && inspectCamera!=-1);
        menu.addAction(tr("Scene Camera Clipping..."),this,SLOT(cameraClippingDialog()));
        menu.addSeparator();
        menu.addAction(tr("New Particle System..."),this,SLOT(newParticle()));
        menu.addAction(tr("New Light..."),this,SLOT(newLight()));
        progressiveAction->blockSignals(true);
        progressiveAction->setChecked(progressiveRefinementOn());
        progressiveAction->setEnabled(progressiveHandle!=-1);
        progressiveAction->blockSignals(false);
        auto action=menu.exec(panel->mapToGlobal(pos));
        if(!action)return;
        if(action==follow)attachWork(tools3d.selected,panel);
        if(controls.contains(action))pickControl(controls.value(action));
        if(action==reset)navigateToControl(panel,3);
        if(action==frame || action==aim || action==pivot)navigateToControl(panel,action==frame?0:action==aim?1:2);
        if(action==clear){sets->setCurrentItem(nullptr);selectControl();refreshHandles();}
        if(action==work)panel->toggleCamera();
        if(action==observer){
            CameraPose point={};
            if(QtMapView(SessionMaps::live().toLocal8Bit(),point)){
                clearWorkLock();autoAim->setChecked(false);
                panel->copyAndUseWork();workPose=point;++s.revision;
            }else statusBar()->showMessage(tr("No observer or player start found on this map."),5000);
        }
        if(action==create)createCamera(panel);
        if(action==focus)focusOnSelection();
        if(action==modelsOut)requestFrustumDelete(panel,1);
        if(action==particlesOut)requestFrustumDelete(panel,2);
    }
    void newLight(){lightDialog(true);}
    void editLight(){lightDialog(false);}
    void removeLight(){
        if(!lights.contains(selectedLight))return;
        auto l=lights.value(selectedLight);
        if(!l.added)runSetCommand(l.id,false);
        else if(allowRemoval(l.live))history.push(new LightChange(l,true));
    }
    void refreshMonitor(){
        if(shotPresets.shot==s.shotId && shotPresets.version!=UserPresets::revision)selectControl();
        updateMonitor();if(viewedRevision!=fieldRevision){timeline->update();refreshElements();}}
    void fillCameras(){cameraList(qobject_cast<QMenu*>(sender()));}
    void switchShotCamera(){
        auto action=qobject_cast<QAction*>(sender());if(!action)return;
        viewObjectIn(action->property("secondary").toBool()?secondary:viewport,action->data().toString());
    }
    void dropViewObject(QString id){viewObjectIn(qobject_cast<Viewport*>(sender()),id);}
    void fillLightViews(){lightViewList(qobject_cast<QMenu*>(sender()));}
    void viewCameraMenu(){cameraActions(qobject_cast<QMenu*>(sender()));}
    void selectViewSet(){
        auto panel=sender()->property("secondary").toBool()?secondary:viewport;
        activateViewSet(panel);
    }
    // "atScene" marks the retail camera-menu New Camera (CreateNewCamera 0x1b0480).
    void newCamera(){createCamera(sender() && sender()->property("secondary").toBool()?secondary:viewport,sender() && sender()->property("atScene").toBool());}
    void recordDialog(){beginNarration(0);}
    void browseGameDemo(){
        auto dialog=QApplication::activeModalWidget();
        auto edit=dialog?dialog->findChild<QLineEdit*>("demoFileLineEdit"):nullptr;
        if(!edit)return;
        auto dir=settings.value("recordDemoFolder",s.modPath).toString();
        auto path=QFileDialog::getOpenFileName(dialog,tr("Choose Demo"),dir,tr("Source demos (*.dem)"));
        if(!path.isEmpty()){
            settings.setValue("recordDemoFolder",QFileInfo(path).absolutePath());
            edit->setText(QDir::fromNativeSeparators(path));
        }
    }
    void recordGame(){beginGameTake();}
    void narrateTrack(int lane){beginNarration(lane);}
    void narrationDone(int result){finishNarration(result==QDialog::Accepted);}
    void newSoundTrack(){
        if(timeline->mode || !timeline->insideClip()){createSoundTrack();return;}
        QString key;
        for(const auto &id:s.groupOrder){
            const auto &g=s.timelineGroups.value(id);
            if(g.parent==timeline->clipParent() && g.name=="Sound"){key=id;break;}
        }
        editTrackStructure(TrackGroupEdit::AddSound,key,0);
    }
    void importPackedSound(){
        insertPickedSounds(0,s.frame,true);
    }
    void importSound(){soundDialog(0,s.frame,QString());}
    void addSoundAt(int lane,int frame){soundDialog(lane,frame,QString());}
    void soundProperties(int i){soundDialog(0,0,QString(),i);}
    void viewTarget(){selectEyes();}
    void lookAtCamera(){placeEyeTarget(false);}
    void lookAhead(){placeEyeTarget(true);}
    void modelAppearance(){appearanceDialog();}
    void newModel(){insertModel(QString());}
    void applyPose(){if(sender()==skin || sender()==part)changeAppearance();else transformEdit(0);}
    void setTransformKey(){if(canAnimateStatic(currentTransform))animateStaticTransforms({currentTransform});else transformEdit(1);}
    void removeTransformKey(){transformEdit(2);}
    void matchWork(){transformEdit(3);}
    void clearBone(){referencePose();}
    void refreshBody(){if(!settingPose){settingPose=true;updatePart();settingPose=false;}}
    void deleteAdded(){
        if(!addedModels.contains(currentModel))return;
        if(Biped::active.contains(currentModel)){statusBar()->showMessage(tr("Remove the biped rig before deleting its model."),5000);return;}
        if(allowRemoval(addedModels.value(currentModel).live)){
            pause();auto id=currentModel;
            history.beginMacro(tr("Delete model"));
            if(MaterialSets::edits.contains(id))history.push(new MaterialSets::Change(id,{}));
            history.push(new ModelChange(addedModels.value(id),true));
            history.endMacro();
        }
    }
    void markRecovery(){
        if(!recoveryPending)recoveryClock.start();
        lastEdit.start();recoveryPending=!cleanProject();
    }
    void listRecovery(){fillRecovery();}
    void browseRecovery(){
        pause();
        openFile(browseAutosaves(this,SessionRecovery::folder()));
    }
    void refreshFalloff(){showFalloffMenu();}
    void triggerFalloff(){chooseMotionFalloff();}
    void makeRecovery(){
        if(movie || openRequested)return;
        // sfm_controller_r7c.cpp:58-59 posts "Autosaving..." and shows a wait
        // cursor before writing the copy.
        pause();statusBar()->showMessage(tr("Autosaving..."));statusBar()->repaint();
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString err=writeRecovery();QApplication::restoreOverrideCursor();recoveryClock.start();
        if(!err.isEmpty() && err!=lastRecoveryError)
            editorWarning("autosave",tr("Session '%1', recovery target '%2': %3")
                .arg(s.file,recoveryTarget.isEmpty()?recoveryDir():recoveryTarget,err));
        lastRecoveryError=err;
        statusBar()->showMessage(err.isEmpty()?tr("Recovery copy saved. Use File > Open Autosave to restore it."):
            tr("Autosave failed. %1").arg(err),10000);
    }
    void openRecent(){openRecentImpl();}
    void openSession(){openSessionImpl();}
    void newSession(){newSessionImpl();}
    void dirty(bool clean){editorFrame->setWindowModified(!clean || restoredUnsaved);if(clean && !restoredUnsaved)recoveryPending=false;}
    void panelActivated(int page){
        if(page==PanelWorkspace::Scripts && scripts)scripts->setFocus(Qt::ActiveWindowFocusReason);
        if(page==PanelWorkspace::Console){refreshConsole();console->input->setFocus();}
        if(page==PanelWorkspace::Elements)refreshElements();
        if(page==PanelWorkspace::History)refreshHistory();
        if(page==PanelWorkspace::Primary || page==PanelWorkspace::Secondary)++s.revision;
    }
    void restoreMode(int n){
        n=qBound(0,n,2);modes->button(n)->setChecked(true);timeline->setMode(n);syncLensSpins(true);selectControl();clipBrowserMode(n);
    }
    // mainwindow_r14.cpp:31-57 OnAboutToShowWindowsMenu: the bound "Layout N"
    // commands take their slot names, so Keyboard Shortcuts lists those.
    void nameLayoutKeys(){
        for(int i=1;i<=10;++i){
            auto action=layoutKeys[i-1];if(!action)continue;
            const QString name=numberedLayoutName(i);
            action->setText(name);
            for(auto &b:bindings)if(b.action==action)b.name=name;
        }
    }
    void layoutMenu(){
        layouts->clear();
        // The fixed commands are persistent bindable actions created with the Windows menu.
        auto command=[this](const char *id){return findChild<QAction*>(id,Qt::FindDirectChildrenOnly);};
        layouts->addAction(command("ShowDefaultLayout"));
        layouts->addAction(command("SaveCurrentLayout"));
        layouts->addSeparator();
        for(int i=1;i<=10;++i){
            QString title=numberedLayoutName(i);
            auto key=layoutKeys[i-1]->shortcut().toString(QKeySequence::NativeText);
            QString label=title.replace("&","&&");
            if(!key.isEmpty())label+="\t"+key;
            auto action=layouts->addAction(label,this,[this,i](){activateNumberedLayout(i);});
            action->setCheckable(true);action->setChecked(i==activeLayout);
        }
        layouts->addSeparator();
        layouts->addAction(command("RenameLayout"));
        layouts->addAction(command("ResetLayouts"));
        layouts->addSeparator();
        layouts->addAction(command("ImportLayout"));
        layouts->addAction(command("ExportLayout"));
        layouts->addSeparator();
        auto list=settings.value("SavedNames").toStringList();
        for(auto name:list){
            auto a=layouts->addAction(QString(name).replace("&","&&"),this,SLOT(loadNamedLayout()));a->setData(name);
        }
        layouts->addAction(tr("Save Layout As..."),this,SLOT(saveNamedLayout()));
        if(!list.isEmpty())layouts->addAction(tr("Delete Saved Layout..."),this,SLOT(removeNamedLayout()));
    }
    QString numberedLayoutName(int i)const{
        QString title=settings.value(QString("LayoutSlotNames/%1").arg(i)).toString();
        if(title.isEmpty() && i<=5){
            QSettings file(stockContentRoot("platform")+QString("/tools/layouts/sfm/layout%1.ini").arg(i),QSettings::IniFormat);
            title=file.value("Name").toString();
        }
        return title.isEmpty()?(i==1?tr("Default"):tr("Custom Layout %1").arg(i-1)):title;
    }
    QString numberedLayoutKey(int i)const{return QString("LayoutSlots/%1/").arg(i);}
    // restorelayout.cpp:36-44: a layout's RecordingState sets the session state.
    // recordingstate.h AS_RECORD 2, AS_PLAYBACK 3, AS_CURVEEDIT 4 are the Motion,
    // Clip and Graph editor tabs (ShowEditorTab_9a820 ids). AS_OFF/AS_PREVIEW
    // (stock Default and Motion Editing store 0) pick no editor tab, so the x64
    // 'mode' key or the slot's own default applies to them.
    static int layoutMode(const QSettings &file,const QString &path,int fallback){
        const int state=file.value(path+"RecordingState",-1).toInt();
        if(state==2)return 1;
        if(state==3)return 0;
        if(state==4)return 2;
        return file.value(path+"mode",fallback).toInt();
    }
    static int layoutRecordingState(int mode){return mode==1?2:mode==2?4:3;}
    void importNumberedLayout(){
        QString name=editorFilePicker(this,settings,tr("Import Layout"),QString(),false,"Layout",tr("ini (*.ini);;All Files (*.*)"),"ini");
        if(name.isEmpty())return;
        QSettings input(name,QSettings::IniFormat);
        bool ok=false;int index=input.value("Index").toInt(&ok);
        QString label=input.value("Name").toString().trimmed();
        if(input.value("Version").toInt()!=1 || !ok || index<0 || index>9 || label.isEmpty()){
            QMessageBox::warning(this,tr("Import Layout"),tr("This is not a supported SFM layout file."));return;
        }
        QString path=QString("Layouts_9/%1/").arg(index+1);
        if(!input.contains(path+"MainWindow/Splitters/size")){
            QMessageBox::warning(this,tr("Import Layout"),tr("The layout has no main window arrangement."));return;
        }
        QTemporaryFile temporary;
        if(!temporary.open()){
            QMessageBox::warning(this,tr("Import Layout"),tr("Could not create a temporary layout backup."));return;
        }
        QString backupName=temporary.fileName();temporary.close();
        QSettings backup(backupName,QSettings::IniFormat);
        workspace->write(backup,"Workspace/");backup.sync();
        QByteArray columns=side->columns(),stack=side->stackState(),rows=presetSplit->saveState();int mode=timeline->mode;
        if(backup.status()!=QSettings::NoError){
            QMessageBox::warning(this,tr("Import Layout"),tr("Could not save a temporary layout backup."));return;
        }
        pause();
        if(!workspace->read(input,path)){
            workspace->read(backup,"Workspace/");
            side->restorePanes(columns,stack);presetSplit->restoreState(rows);restoreMode(mode);
            refreshElements();refreshConsole();
            QMessageBox::warning(this,tr("Import Layout"),tr("The layout contains no supported editor panels."));return;
        }
        applyLayoutWindow(&input,path);
        resetSetLayout();
        side->restorePanes(input.value(path+"setColumns").toByteArray(),input.value(path+"setStack").toByteArray());
        presetSplit->restoreState(input.value(path+"setRows").toByteArray());
        restoreMode(layoutMode(input,path,index==2?1:index==3?2:0));
        settings.setValue(QString("LayoutSlotNames/%1").arg(activeLayout),label);
        saveNumberedLayout(activeLayout);settings.sync();refreshElements();refreshConsole();
        statusBar()->showMessage(tr("Imported layout %1").arg(label),5000);
    }
    void exportNumberedLayout(){
        QString name=editorFilePicker(this,settings,tr("Export Layout %1").arg(numberedLayoutName(activeLayout)),
            numberedLayoutName(activeLayout)+".ini",true,"Layout",tr("ini (*.ini);;All Files (*.*)"),"ini");
        if(name.isEmpty())return;
        QSettings output(name,QSettings::IniFormat);output.clear();
        QString path=QString("Layouts_9/%1/").arg(activeLayout);
        workspace->write(output,path);
        output.setValue("Version",1);output.setValue("Name",numberedLayoutName(activeLayout));
        output.setValue("Index",activeLayout-1);output.setValue("Layouts_9/size",10);
        writeLayoutWindow(&output,path);
        output.setValue(path+"mode",timeline->mode);output.setValue(path+"RecordingState",layoutRecordingState(timeline->mode));
        output.setValue(path+"setColumns",side->columns());output.setValue(path+"setStack",side->stackState());output.setValue(path+"setRows",presetSplit->saveState());
        output.sync();
        if(output.status()!=QSettings::NoError)QMessageBox::warning(this,tr("Export Layout"),tr("Could not save the layout."));
        else statusBar()->showMessage(tr("Exported layout %1").arg(numberedLayoutName(activeLayout)),5000);
    }
    void saveNumberedLayout(int i){
        if(resetSettingsPending)return;
        auto path=numberedLayoutKey(i);
        workspace->write(settings,path);saveSetLayout(path);
        settings.setValue(path+"mode",timeline->mode);settings.setValue(path+"RecordingState",layoutRecordingState(timeline->mode));
        writeLayoutWindow(&settings,path);
        settings.setValue("ActiveLayout",i);
    }
    // layoutio.cpp:91-103 SaveLayout: every layout records the main window's
    // per-mille desktop rectangle and fullscreen state. x64: the normal
    // rectangle and isMaximized are kept so a maximized window stays maximized.
    void writeLayoutWindow(QSettings *file,const QString &path){
        const bool full=editorFrame->isFullScreen(),maximized=full?editorFrame->wasMaximized:editorFrame->isMaximized();
        QRect normal=full && editorFrame->pendingNormal.isValid()?editorFrame->pendingNormal:
            full || maximized?editorFrame->normalGeometry():editorFrame->geometry();
        file->setValue(path+"WindowPercentageGeometry",PanelWorkspace::percentageGeometry(normal));
        file->setValue(path+"MainWindow/isFullscreen",full);
        file->setValue(path+"MainWindow/isMaximized",maximized);
    }
    // layoutio.cpp:37-57 RestoreLayout: fullscreen, otherwise the stored rectangle.
    // Slots saved before per-layout geometry existed leave the window alone, and
    // data without isMaximized (stock presets, older files) keeps the current
    // maximized/fullscreen state. Rectangles off every connected screen are
    // moved onto the primary one.
    static QRect onScreenRect(QRect rect){
        if(!rect.isValid())return rect;
        const QRect title(rect.x(),rect.y(),rect.width(),qMin(rect.height(),30));
        for(auto screen:QGuiApplication::screens())if(screen && screen->availableGeometry().intersects(title))return rect;
        const QRect desktop=PanelWorkspace::desktopBounds();
        rect.setSize(rect.size().boundedTo(desktop.size()));
        rect.moveCenter(desktop.center());
        return rect;
    }
    void applyLayoutWindow(QSettings *file,const QString &path){
        const bool hasMaximized=file->contains(path+"MainWindow/isMaximized"),full=editorFrame->isFullScreen();
        const bool maximized=hasMaximized?file->value(path+"MainWindow/isMaximized").toBool():
            full?editorFrame->wasMaximized:editorFrame->isMaximized();
        QRect rect;
        if(file->contains(path+"WindowPercentageGeometry"))
            rect=onScreenRect(PanelWorkspace::desktopGeometry(file->value(path+"WindowPercentageGeometry").toRect()));
        if(file->value(path+"MainWindow/isFullscreen",false).toBool()){
            editorFrame->wasMaximized=maximized;
            if(full){
                if(rect.isValid())editorFrame->pendingNormal=rect;
            }else{
                editorFrame->pendingNormal=QRect();
                if(rect.isValid()){
                    if(editorFrame->isMaximized())editorFrame->pendingNormal=rect;
                    else editorFrame->setGeometry(rect);
                }
                editorFrame->showFullScreen();
            }
        }else if(file->contains(path+"WindowPercentageGeometry")){
            if(!hasMaximized && (full || editorFrame->isMaximized())){
                if(full && rect.isValid())editorFrame->pendingNormal=rect;
                return;
            }
            editorFrame->pendingNormal=QRect();
            if(full || (editorFrame->isMaximized() && !maximized))editorFrame->showNormal();
            if(rect.isValid() && !editorFrame->isMaximized())editorFrame->setGeometry(rect);
            if(maximized && !editorFrame->isMaximized())editorFrame->showMaximized();
        }
    }
    // controller.cpp:155-176 LoadLayoutFromFile/ImportLayoutFile: an installed
    // preset restores its window state, names the active slot after itself and
    // is saved to it. Slots without a preset get the built-in default unsaved.
    void loadStockLayout(int i){
        QSettings file(stockContentRoot("platform")+QString("/tools/layouts/sfm/layout%1.ini").arg(i),QSettings::IniFormat);
        const QString name=file.value("Name").toString(),path=QString("Layouts_9/%1/").arg(i);
        const bool stock=file.value("Version").toInt()==1 && !name.isEmpty() && file.contains(path+"MainWindow/Splitters/size");
        workspace->preset(i);resetSetLayout();restoreMode(layoutMode(file,path,i==3?1:i==4?2:0));
        if(!stock)return;
        applyLayoutWindow(&file,path);
        settings.setValue(QString("LayoutSlotNames/%1").arg(activeLayout),name);
        saveNumberedLayout(activeLayout);settings.sync();
    }
    // controller.cpp:81-101 OnActivateLayout: switching never saves the outgoing
    // layout, and choosing the active slot again reverts it to its saved state.
    void activateNumberedLayout(int i){
        if(i<1 || i>10)return;
        pause();
        activeLayout=i;settings.setValue("ActiveLayout",i);
        auto path=numberedLayoutKey(i);
        if(workspace->read(settings,path)){
            restoreSetLayout(path);restoreMode(layoutMode(settings,path,0));
            applyLayoutWindow(&settings,path);
        }else loadStockLayout(i);
        settings.sync();
        refreshElements();refreshConsole();
    }
    // controller.cpp:212-221 OnRenameLayout: untitled prompt, then the active
    // layout is saved whether or not the name changed.
    void renameNumberedLayout(){
        bool ok=false;
        QString name=QInputDialog::getText(this,QString(),tr("Set Name for Layout"),QLineEdit::Normal,numberedLayoutName(activeLayout),&ok,
            Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint).trimmed();
        if(ok && !name.isEmpty())settings.setValue(QString("LayoutSlotNames/%1").arg(activeLayout),name);
        saveNumberedLayout(activeLayout);settings.sync();
    }
    // controller.cpp:113-121 OnResetLayouts: no confirmation prompt.
    void resetNumberedLayouts(){
        settings.remove("LayoutSlots");settings.remove("LayoutSlotNames");
        activeLayout=1;settings.setValue("ActiveLayout",1);loadStockLayout(1);
        saveNumberedLayout(activeLayout);settings.sync();refreshElements();refreshConsole();
    }
    QString layoutKey(QString name)const{return "Saved/"+QString::fromLatin1(name.toUtf8().toHex())+"/";}
    void saveNamedLayout(){
        pause();auto names=settings.value("SavedNames").toStringList();
        QString name=QInputDialog::getText(this,tr("Save Layout"),tr("Layout name")).trimmed();
        if(name.isEmpty())return;
        if(names.contains(name) && QMessageBox::question(this,tr("Save Layout"),tr("Replace the saved layout %1?").arg(name),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        if(!names.contains(name))names<<name;
        auto path=layoutKey(name);workspace->write(settings,path);
        settings.setValue(path+"mode",timeline->mode);saveSetLayout(path);
        settings.setValue("SavedNames",names);settings.sync();
        statusBar()->showMessage(settings.status()==QSettings::NoError?tr("Saved layout %1").arg(name):tr("Could not save layout"),5000);
    }
    void removeNamedLayout(){
        auto names=settings.value("SavedNames").toStringList();
        auto name=QInputDialog::getItem(this,tr("Delete Saved Layout"),tr("Layout to delete"),names,0,false);
        if(name.isEmpty())return;
        settings.remove(layoutKey(name));names.removeAll(name);settings.setValue("SavedNames",names);settings.sync();
    }
    void loadNamedLayout(){
        pause();auto a=qobject_cast<QAction*>(sender());if(!a)return;
        auto path=layoutKey(a->data().toString());
        if(!workspace->read(settings,path)){defaultLayout();return;}
        restoreSetLayout(path);
        restoreMode(settings.value(path+"mode").toInt());refreshElements();refreshConsole();
    }
    void defaultLayout(){
        workspace->preset(1);resetSetLayout();
    }
    void changeBranchSelectability(QList<QByteArray> ids,bool enabled){
        editControlGroupFlags(QSet<QByteArray>(ids.cbegin(),ids.cend()),true,enabled,true);
    }
    void changeGroupSelectability(QByteArray guid,bool enabled){
        editControlGroupFlags({guid},true,enabled);
    }
    void createExistingSets(){attachExistingSets();}
    void changeSceneView(){updateSceneView();}
    void toggleTransformDetails(bool show){
        settings.setValue("AnimationSetEditor/TransformDetails",show);
        poseDetails->setVisible(show);
        poseBox->setVisible(show && !currentTransform.isEmpty());
    }
    void setColumns(){
        auto tree=static_cast<AnimationTree*>(sets);
        tree->setVisibleColumnVisible(showVis->isChecked());
        tree->setSelectableColumnVisible(showSelect->isChecked());
        settings.setValue("AnimationSetEditor/visible",showVis->isChecked());
        settings.setValue("AnimationSetEditor/selectable",showSelect->isChecked());
    }
    void showSets(){workspace->open(PanelWorkspace::Sets);}
    void showElements(){workspace->open(PanelWorkspace::Elements);}
    void showView(){workspace->open(PanelWorkspace::Primary);}
    void showSecondary(){workspace->open(PanelWorkspace::Secondary);}
    void showConsole(){
        // console.h: backquote toggles (OnBackquoteHasBeenPressed), the menu only opens.
        if(takeConsoleBackquote() && console->backquoteActive(workspace)){console->restoreFromBackquote(workspace);return;}
        console->noteShow(workspace);
        workspace->open(PanelWorkspace::Console);console->input->setFocus();
    }
    void showTimeline(){workspace->open(PanelWorkspace::Timeline);}
    void editorMode(int n){
        // ShowEditorTab_9a820 (sfm_controller_r1b.cpp:7-17): the recording
        // state only switches when it differs; the active editor's F-key
        // just shows the Timeline page and playback keeps running.
        if(n==timeline->mode){showTimeline();modes->button(n)->setChecked(true);return;}
        pause();showTimeline();modes->button(n)->setChecked(true);
        if(n==1 || n==2){preferMotionEditor=n==1;refreshRecordHint();}
        timeline->setMode(n);syncLensSpins(true);selectControl();refreshHandles();clipBrowserMode(n);
    }
    void clipMode(){editorMode(0);}
    void motionMode(){editorMode(1);}
    void graphMode(){const bool switching=timeline->mode!=2;editorMode(2);if(switching)queueGraphFlatten();}
    void enableInterpolation(QString id){
        auto error=changeLogLayer(id,false,true);
        if(!error.isEmpty())QMessageBox::warning(this,tr("Enable Key Interpolation"),error);
    }
    void flattenSelectedLayers(QStringList ids,int minimumDepth){
        if(ids.isEmpty() || minimumDepth<2)return;
        pause();
        QDialog dialog(this);dialog.setWindowTitle(tr("Flatten Animation Layers"));
        auto layout=new QFormLayout(&dialog);
        auto note=new QLabel(tr("Merge the chosen layer and all layers above it on %1 track(s). Lower layers are preserved. Curved motion may be resampled.").arg(ids.size()));
        note->setWordWrap(true);layout->addRow(note);
        auto base=new PropertyNumbers::Integer;base->setRange(1,minimumDepth-1);
        base->setSpecialValueText(tr("1 (base layer)"));layout->addRow(tr("Merge into layer"),base);
        auto reduce=new QCheckBox(tr("Reduce redundant keys"));reduce->setChecked(true);layout->addRow(reduce);
        auto threshold=new PropertyNumbers::Decimal;threshold->setDecimals(7);threshold->setRange(0,1);threshold->setSingleStep(0.0001);threshold->setValue(0.0001);
        layout->addRow(tr("Reduction threshold"),threshold);
        connect(reduce,&QCheckBox::toggled,threshold,&QWidget::setEnabled);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Ok)->setText(tr("Flatten"));
        layout->addRow(buttons);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        if(dialog.exec()!=QDialog::Accepted)return;
        auto error=flattenGraphTracks(ids,reduce->isChecked()?float(threshold->value()):-1.f,base->value()-1);
        if(!error.isEmpty())QMessageBox::warning(this,tr("Flatten Animation Layers"),error);
    }
    void editLogLayer(QString id,bool add){
        pause();
        if(!add){
            QString target;int depth=0,count=0;
            if(auto c=curveFor(id)){
                target=c->group+" / "+c->name;depth=c->b.layerCount;count=int(c->keys.size());
            }else if(auto m=motions.constFind(id);m!=motions.cend()){
                target=transforms.value(m->target).graphName()+(m->rotation?tr(" / Rotation"):tr(" / Position"));
                depth=m->log.layerCount;count=int(m->keys.size());
            }
            if(depth<2)return;
            QMessageBox confirm(QMessageBox::Question,tr("Remove Top Layer"),
                tr("Remove layer %1 from %2?\n\nThis removes %3 playback samples and reveals the underlying layers.")
                    .arg(depth).arg(target).arg(count),QMessageBox::Yes|QMessageBox::No,this);
            confirm.setTextFormat(Qt::PlainText);confirm.setDefaultButton(QMessageBox::No);
            if(confirm.exec()!=QMessageBox::Yes)return;
        }
        auto error=changeLogLayer(id,add);
        if(!error.isEmpty())QMessageBox::warning(this,tr("Animation Layers"),error);
    }
    void stopPlayback(){pause();}
    void lockHead(bool on){
        timeline->locked=on;timeline->lastHeadFrame=s.frame;
        timeline->headAction->setText(on?tr("Unlock Head"):tr("Lock Head"));
        settings.setValue("headIsLocked",on);
        if(running)sound();
        timeline->update();
    }
    void keyHere(){if(!timeline->curve && canAnimateStatic(currentTransform)){animateStaticTransforms({currentTransform});return;}timeline->addKey();timeline->setFocus();}
    void removeHere(){timeline->deleteKey();timeline->setFocus();}
    static QString newKeyLabel(int m){
        static const char *labels[]={"Curve Fit","Linear","Spline","Stepped"};
        return tr(labels[qBound(0,m,3)]);
    }
    void setNewKeyMode(int m){
        graphNewKey->setText(newKeyLabel(m));
        graphNewKey->menu()->actions().at(m)->setChecked(true);
        settings.setValue("GraphNewKeyMode",m);
        settings.sync();
    }
    void refreshGraphHints(){
        using G=GraphBindings;
        auto hint=[&](int i){
            const auto action=timeline->graphBindings.actions.at(i);
            auto key=action->shortcut().toString(QKeySequence::NativeText);
            return action->text()+(key.isEmpty()?QString():" ("+key+")");
        };
        const QString dragHints[]={QString(),tr("Middle drag"),tr("Alt+middle drag"),tr("Ctrl+right drag"),tr("Alt+right drag")};
        for(int i=0;i<5;++i){
            auto label=hint(G::SetPrimaryOperationSelect+i);
            graphModes[i]->setText(label);
            graphModes[i]->setToolTip(label+(i?"\n"+dragHints[i]:QString()));
        }
        for(int i=0;i<8;++i)graphShapes[i]->setText(hint(G::TangentsLinear+i));
        insertKey->setToolTip(hint(G::AddKeyAtHead)+"\n"+hint(G::InsertAtHead));
        removeKey->setToolTip(hint(G::DeleteSelectedKeys)+"\n"+hint(G::RemoveSelectedKeys)+tr(" keeps sampled motion."));
        graphAuto->setText(hint(G::ToggleAutoFrameMode));
        graphAuto->setToolTip(graphAuto->text()+"\n"+hint(G::FrameSelection));
        graphOffset->setText(hint(G::ToggleOffsetMode));
        graphNormalize->setText(hint(G::ToggleCurveNormalization));
    }
    void graphToolPicked(int i){if(i>=0 && i<5)graphModes[i]->setChecked(true);}
    void graphAction(){
        auto a=sender();
        if(a==graphOffset)timeline->setGraphOffset(graphOffset->isChecked());
        else if(a==graphAuto)timeline->setAutoFrame(graphAuto->isChecked());
        else if(a==graphNormalize)timeline->setGraphNormalized(graphNormalize->isChecked());
        else{
            for(int i=0;i<5;++i)if(a==graphModes[i])timeline->setGraphTool(i);
            for(int i=0;i<8;++i)if(a==graphShapes[i])timeline->shapeGraph(Timestrip::shapeId(i));
        }
        timeline->setFocus();
    }
    void refreshGraphNumbers(){
        if(timeline->mode!=2)return;
        removeKey->setEnabled(timeline->hasGraphSelection());
        if(timeline->curve)refreshOutlinerCaption();
        const auto readout=timeline->graphReadout();
        bool enabled=timeline->graphNumberEnabled();
        graphTime->setMultiple(readout.multiple);
        for(auto box:{graphTime,graphValue}){
            if(box->hasFocus() && box->isModified())continue;
            box->setEnabled(enabled || readout.count);
            box->setReadOnly(!enabled);
            auto text=readout.text(box==graphTime);
            if(box->text()!=text)box->setText(text);
        }
    }
    void commitGraphNumber(){
        auto box=qobject_cast<QLineEdit*>(sender());
        if(!box)return;
        if(!box->isModified()){
            if(box->hasFocus())timeline->setFocus();
            return;
        }
        auto text=box->text();box->setModified(false);
        if(timeline->mode==2 && !text.trimmed().isEmpty())timeline->editGraphNumber(box==graphTime,text);
        refreshGraphNumbers();
        if(box->hasFocus()){timeline->setFocus();}
    }
    void frameGraph(){timeline->frameGraph();timeline->setFocus();}
    void toggleTimeAttachment(){timeline->toggleMotionAttachment();allFrames->setChecked(motionDefaults.selection.relative);timeline->setFocus();}
    void setMotionFalloff(int side,int type){applyMotionFalloff(side,type);}
    void startSlider(){pause();timeline->beginSlider();}
    void endSlider(){stopFaceDrag();stereoGesture=FaceBlend();timeline->endSlider();selectControl();}
    void maxViewport(){workspace->maximize();}
    void refreshConsole(){
        if(workspace->active(PanelWorkspace::Console)){
            auto scroll=console->output->verticalScrollBar();
            if(!console->output->textCursor().hasSelection())scroll->setValue(scroll->maximum());
        }
    }
    void playbackRange(int a,int b){
        pause();
        a=qBound(0,a,s.count-1);b=qBound(a+1,b,s.count);
        if(s.playIn!=a || s.playEnd!=b)history.push(new PlaybackEdit(a,b));
        timeline->update();statusBar()->showMessage(tr("Playback frames %1 to %2").arg(a).arg(b-1),4000);
    }
    void markIn(){playbackRange(s.frame,s.frame>=s.playEnd?s.count:s.playEnd);}
    void markOut(){playbackRange(s.frame<s.playIn?0:s.playIn,s.frame+1);}
    void clearRange(){playbackRange(0,s.count);}
    void useSelection(){timeline->chooseRange();}
    void addBookmark(){timeline->setMark(-1,s.frame,false);}
    void noteBookmark(){timeline->setMark(-1,s.frame,true);}
    void prevBookmark(){if(timeline->mode==1)timeline->jumpMotionBookmark(false);else timeline->jumpMark(-1);}
    void nextBookmark(){if(timeline->mode==1)timeline->jumpMotionBookmark(true);else timeline->jumpMark(1);}
private:
#include "bookmark_sets.inl"
public slots:
    void editBookmarks(){
        pause();auto t=timeline->currentMarks();if(!t)return;
        // CQEditBookmarksDialog (src/dialogs_qt/bookmarks.cpp).
        QDialog dialog(this);dialog.setObjectName("EditActiveBookmarksWindow");dialog.setWindowTitle(tr("Edit Active Bookmarks"));dialog.resize(710,365);
        QVBoxLayout layout(&dialog);
        int owner=timeline->insideClip()?timeline->clipIndexOf(timeline->clipParent()):-1;
        QLabel title(timeline->mode?s.shot:(owner>=0?s.clips.at(owner).name:tr("Movie")));
        title.setTextFormat(Qt::PlainText);
        if(t->list.active>=0 && t->list.active<t->list.sets.size())title.setText(title.text()+"   /   "+t->list.sets[t->list.active].name);
        layout.addWidget(&title);
        enum { FrameColumn, TimeColumn, DurationColumn, NameColumn, NoteColumn };
        struct BookmarkRow:QTreeWidgetItem {
            enum { SortValue=Qt::UserRole, MarkId };
            using QTreeWidgetItem::QTreeWidgetItem;
            bool operator<(const QTreeWidgetItem &other)const override{
                const int column=treeWidget()->sortColumn();
                if(column>=FrameColumn && column<=DurationColumn)
                    return data(column,SortValue).toDouble()<other.data(column,SortValue).toDouble();
                return QTreeWidgetItem::operator<(other);
            }
        };
        struct BookmarkDelegate:QStyledItemDelegate {
            using QStyledItemDelegate::QStyledItemDelegate;
            QWidget *createEditor(QWidget *parent,const QStyleOptionViewItem &option,const QModelIndex &index)const override{
                if(index.column()!=NameColumn && index.column()!=NoteColumn)return nullptr;
                return QStyledItemDelegate::createEditor(parent,option,index);
            }
        };
        QTreeWidget table;table.setRootIsDecorated(false);
        table.setHeaderLabels(QStringList()<<tr("Frame")<<tr("Time")<<tr("Duration")<<tr("Name")<<tr("Note"));
        table.setItemDelegate(new BookmarkDelegate(&table));
        table.setEditTriggers(QAbstractItemView::DoubleClicked|QAbstractItemView::EditKeyPressed);
        table.setSelectionMode(QAbstractItemView::ExtendedSelection);
        table.setColumnWidth(FrameColumn,110);table.setColumnWidth(TimeColumn,100);table.setColumnWidth(DurationColumn,110);
        table.setColumnWidth(NameColumn,140);
        table.header()->setSortIndicator(FrameColumn,Qt::AscendingOrder);layout.addWidget(&table);
        // UpdateTotalLabel_e78d0: a bold count under the table.
        QLabel total;total.setObjectName("StatusLabel");
        QFont totalFont=total.font();totalFont.setBold(true);total.setFont(totalFont);
        layout.addWidget(&total);
        QDialogButtonBox buttons(QDialogButtonBox::Close);
        auto selectAll=buttons.addButton(tr("Select All"),QDialogButtonBox::ActionRole);
        auto go=buttons.addButton(tr("Go to"),QDialogButtonBox::ActionRole);
        auto edit=buttons.addButton(tr("Edit..."),QDialogButtonBox::ActionRole);
        auto del=buttons.addButton(tr("Delete"),QDialogButtonBox::ActionRole);
        auto add=buttons.addButton(tr("Add..."),QDialogButtonBox::ActionRole);
        connect(go,&QPushButton::clicked,&dialog,&QDialog::accept);
        connect(edit,&QPushButton::clicked,&dialog,[&]{dialog.done(2);});
        connect(del,&QPushButton::clicked,&dialog,[&]{dialog.done(3);});
        connect(add,&QPushButton::clicked,&dialog,[&]{dialog.done(4);});
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        connect(&table,&QTreeWidget::itemDoubleClicked,&dialog,[&](QTreeWidgetItem *,int column){
            if(column<=DurationColumn)dialog.accept();
        });
        const auto markId=[](const QTreeWidgetItem *row){return row->data(FrameColumn,BookmarkRow::MarkId).toByteArray();};
        const auto markIndex=[&](const QTreeWidgetItem *row){
            if(!row)return -1;
            const auto id=markId(row);
            const auto &marks=t->marks();
            for(int i=0;i<marks.size();++i)if(marks[i].id==id)return i;
            return -1;
        };
        connect(&table,&QTreeWidget::itemChanged,&dialog,[&](QTreeWidgetItem *row,int column){
            if(column!=NameColumn && column!=NoteColumn)return;
            const int i=markIndex(row);
            if(i<0)return;
            auto next=t->list;
            auto &mark=next.ensure()[i];
            auto &value=column==NameColumn?mark.name:mark.note;
            value=row->text(column);
            timeline->editMarks(t,next,tr("Change Attribute of Bookmark"));
        });
        const auto updateButtons=[&]{
            const bool hasCurrent=table.currentItem()!=nullptr;
            go->setEnabled(hasCurrent);edit->setEnabled(hasCurrent);
            del->setEnabled(!table.selectedItems().isEmpty());
        };
        connect(&table,&QTreeWidget::currentItemChanged,&buttons,updateButtons);
        connect(&table,&QTreeWidget::itemSelectionChanged,&buttons,updateButtons);
        connect(selectAll,&QPushButton::clicked,&table,&QTreeWidget::selectAll);
        // OnRowSelected seeks to the row and keeps the dialog open.
        connect(&table,&QTreeWidget::currentItemChanged,&dialog,[&](QTreeWidgetItem *row){
            const int i=markIndex(row);
            if(i>=0)timeline->goMark(i);
        });
        layout.addWidget(&buttons);
        // Slot53_10be20/Slot54_e7500: geometry and header state persist under
        // the objectName group; the header key carries the column count.
        const QString headerKey=QStringLiteral("tableheader_%1").arg(table.columnCount());
        settings.beginGroup(dialog.objectName());
        dialog.restoreGeometry(settings.value("geometry").toByteArray());
        table.header()->restoreState(settings.value(headerKey).toByteArray());
        settings.endGroup();
        const auto saveLayout=[&]{
            settings.beginGroup(dialog.objectName());
            settings.setValue("geometry",dialog.saveGeometry());
            settings.setValue(headerKey,table.header()->saveState());
            settings.endGroup();
        };
        for(;;){
            {
                const QSignalBlocker loading(&table);
                table.setSortingEnabled(false);table.clear();
                const auto &marks=t->marks();
                const int selected=timeline->selectedIndex();
                QTreeWidgetItem *selectedRow=nullptr;
                for(int i=0;i<marks.size();++i){
                    const auto &m=marks[i];
                    const double frame=t->exactFrame(m.tick);
                    const double duration=t->exactFrame(m.tick+m.length)-frame;
                    auto row=new BookmarkRow(&table,QStringList()<<t->frameText(m.tick)<<TimeDisplay::fromFrame(frame,s.fps,TimeDisplay::globalMode,true)
                        <<MarkTrack::formatFrame(duration)<<m.name<<m.note);
                    row->setData(FrameColumn,BookmarkRow::MarkId,m.id);
                    row->setData(FrameColumn,BookmarkRow::SortValue,frame);
                    row->setData(TimeColumn,BookmarkRow::SortValue,frame);
                    row->setData(DurationColumn,BookmarkRow::SortValue,duration);
                    row->setFlags(row->flags()|Qt::ItemIsEditable);
                    if(i==selected)selectedRow=row;
                    if(timeline->markSelected(m.id))row->setSelected(true);
                }
                table.setSortingEnabled(true);
                total.setText(tr("Total %1 bookmarks.").arg(marks.size()));
                if(!selectedRow)selectedRow=table.topLevelItem(0);
                if(selectedRow)table.setCurrentItem(selectedRow,FrameColumn,QItemSelectionModel::Select|QItemSelectionModel::Rows);
            }
            updateButtons();
            const int action=dialog.exec();saveLayout();if(!action)return;
            if(action==4){timeline->setMark(-1,s.frame,true);continue;}
            if(action==3){
                QSet<QByteArray> ids;
                for(auto row:table.selectedItems())ids.insert(markId(row));
                if(ids.isEmpty())continue;
                auto next=t->list;auto &entries=next.ensure();
                for(int i=entries.size()-1;i>=0;--i)if(ids.contains(entries[i].id))entries.remove(i);
                timeline->editMarks(t,next,ids.size()>1?tr("Remove Bookmarks"):tr("Remove Bookmark"));
                continue;
            }
            const int i=markIndex(table.currentItem());
            if(i<0)continue;
            if(action==QDialog::Accepted){timeline->goMark(i);return;}
            if(action==2)timeline->setMark(i,t->frame(t->marks()[i].tick),true);
        }
    }
    void zoomIn(){timeline->zoom(.66,s.frame);}
    void zoomOut(){timeline->zoom(1.5,s.frame);}
    void fit(){
        if(sets->hasFocus() && canFrameControls()){
            navigateToControl(secondary->hasFocus()?secondary:viewport,0);return;
        }
        if(timeline->mode==2 && timeline->hasFocus()){timeline->frameGraph();return;}
        if(timeline->mode)timeline->fitShot();else timeline->frameClips();
    }
    void frameHandle(){navigateToControl(sender()->property("secondary").toBool()?secondary:viewport,0);}
    void aimHandle(){navigateToControl(sender()->property("secondary").toBool()?secondary:viewport,1);}
    void clearWorkLock(){
        workParent=WorkParent();releaseWork->setEnabled(false);releaseWork->setToolTip(QString());
        ++s.revision;
    }
    // Per-view Auto Aim (createcontrols_1b0740 144-149, viewport_area_r2 48-54):
    // turning it on switches only the sending view to the work camera and aims it.
    void toggleAim(bool enabled){
        auto panel=sender() && sender()->property("secondary").toBool()?secondary:viewport;
        framedParts.clear();
        if(enabled && !panel->useWork)panel->toggleCamera();
        // autoAim summarizes both views. Clearing it unchecks both (work lock, map start).
        if(enabled)autoAim->setChecked(true);
        else if(!viewport->aimAction->isChecked() && !secondary->aimAction->isChecked())autoAim->setChecked(false);
        ++s.revision;
    }
    void freezeParticles(){
        pause();
        QStringList ids;
        for(auto item:sets->selectedItems()){
            auto id=item->data(0,Qt::UserRole+12).toString();
            if(!id.isEmpty() && !ids.contains(id))ids<<id;
        }
        if(ids.isEmpty())ids<<selectedParticleId();
        int count=0,unsupported=0;
        for(auto id:ids){
            auto p=particles.constFind(id);
            if(p==particles.constEnd() || p->shot!=s.shotId)continue;
            // The menu item is always listed (retail); report layouts freezeAt cannot edit.
            if(!p->valid(p->current)){++unsupported;continue;}
            auto v=p->freezeAt(s.frame);
            if(v.isEmpty())continue;
            if(!count++)history.beginMacro(tr("Freeze Particle Systems"));
            history.push(new ParticleTimesEdit(p.value(),v));
        }
        if(count)history.endMacro();
        statusBar()->showMessage(count?tr("Froze %1 particle system(s) at frame %2.").arg(count).arg(s.frame):
            unsupported?tr("Cannot freeze: the particle system is locked or has missing, layered, or multiple timing intervals."):
            tr("Place the playhead after the particle start and before simulation ends."),5000);
    }
    void editSelectedParticle(){
        auto p=particles.find(selectedParticleId());if(p!=particles.end())editParticle(p.value());
    }
    void jumpToParticle(){
        auto p=particles.find(selectedParticleId());if(p!=particles.end() && p->valid(p->current))seek(p->firstFrame());
    }
    void newParticle(){createEffect();}
    void deleteParticle(){removeEffect();}
    void particleSystems(){chooseParticle();}
    void particleClicked(QTreeWidgetItem *item){
        if(!item)return;
        auto p=particles.find(item->data(0,Qt::UserRole+12).toString());
        if(p!=particles.end())editParticle(p.value());
    }
    void refinementDialog(){holdTransportOnce=true;showRefinement();holdTransportOnce=false;}
    void cameraClippingDialog(){showCameraClipping();}
    void openOptions(int tabIndex=-1){
        scriptPanel();
        if(!optionsPanel)return;
        workspace->open(PanelWorkspace::Options,true);
        if(tabIndex>=0)optionsPanel->openTab(tabIndex);
        else optionsPanel->refreshLiveIfClean();
        refreshBindings();
    }
    void installOptionsPage(QWidget *keyboardWidget){
        OptionsHostCallbacks cb;
        cb.layoutSettings=&settings;
        cb.hasSession=true;
        cb.keyboardWidget=keyboardWidget;
        cb.keyboardDirty=[this]{return hasStagedBindings();};
        cb.keyboardApply=[this]{applyStagedBindings();};
        cb.keyboardRevert=[this]{revertStagedBindings();};
        cb.keyboardDefaults=[this]{stageDefaultBindings();};
        cb.showStatus=[this](const QString &msg){statusBar()->showMessage(msg,5000);};
        cb.onResetAllSettings=[this]{resetAllSettings();};
        cb.beforeRestart=[this]{
            if(particleTool)particleTool->close();
            if(movie || scriptRunning || take || inGame)return false;
            pause();
            if(!canLeave(true))return false;
            if(scripts && !scripts->confirmClose())return false;
            SessionRecovery::finish();
            saveLayout();
            return true;
        };
        cb.sessionInfo=[this]{return qMakePair(s.file,s.frame);};
        cb.setAutosaveMinutes=[this](int m){autoMinutes=m;recoveryClock.start();};
        cb.getTimeDisplayMode=[]{return TimeDisplay::globalMode;};
        cb.setTimeDisplayMode=[this](int m){setTimeDisplay(m);};
        cb.getViewportControls=[this](int i){return settings.value(i?"SecondaryViewport/showControls":"PrimaryViewport/showControls",true).toBool();};
        cb.setViewportControls=[this](int i,bool on){
            const char *key=i?"SecondaryViewport/showControls":"PrimaryViewport/showControls";
            viewFooters[i]->setControlsVisible(on);
            settings.setValue(key,on);
        };
        cb.getAutoFlatten=[this]{return timeline && timeline->automaticGraphFlatten?timeline->automaticGraphFlatten->isChecked():true;};
        cb.setAutoFlatten=[this](bool on){if(timeline && timeline->automaticGraphFlatten)timeline->automaticGraphFlatten->setChecked(on);};
        cb.getGraphNewKeyMode=[this]{return timeline?timeline->graphNewKeyMode():0;};
        cb.setGraphNewKeyMode=[this](int m){if(timeline)timeline->setNewKeyMode(m);};
        cb.getTimelineFlag=[this](const QString &key){
            if(key==QLatin1String("snapping"))return timeline->snapClips;
            if(key==QLatin1String("Timeline/SnapToFrame"))return timeline->snapToFrame;
            if(key==QLatin1String("ShowWaveformOnSelect"))return timeline->showWaveOnSelect;
            if(key==QLatin1String("ShowToolTips"))return timeline->showToolTips;
            if(key==QLatin1String("ShowSnapMarker"))return timeline->showSnapMarker;
            if(key==QLatin1String("ShowOffFrameWarning"))return timeline->showOffFrameWarning;
            return settings.value(key,false).toBool();
        };
        cb.setTimelineFlag=[this](const QString &key,bool on){
            if(key==QLatin1String("snapping")){if(snapTargetsAction)snapTargetsAction->setChecked(on);}
            else if(key==QLatin1String("Timeline/SnapToFrame")){if(snapFramesAction)snapFramesAction->setChecked(on);}
            else if(timelineFlagSetters.contains(key))timelineFlagSetters.value(key)(on);
        };
        cb.onRunConsoleCommand=[this]{showConsole();};
        cb.onRefreshAfterApply=[this]{
            setEngineWindowShown(!gOptions.autoHideEngine);
            ++s.revision;
            if(timeline)timeline->update();
            if(viewport)viewport->update();
            if(secondary)secondary->update();
        };
        optionsPanel=new OptionsPanel(std::move(cb));
        onBindingsDirty=[this]{if(optionsPanel)optionsPanel->notifyExternalKeyboardDirty();};
        workspace->registerPage(PanelWorkspace::Options,optionsPanel);
        workspace->canClosePage=[this](int id){
            if(id==PanelWorkspace::Options && optionsPanel)return optionsPanel->confirmClose();
            return true;
        };
    }
    void resetAllSettings(){
        auto answer=QMessageBox::question(this,tr("Reset Settings"),
            tr("Reset editor, Options, and Script Editor preferences? Defaults take effect after restarting SFM. Preference changes made before restarting will also be cleared."),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No);
        if(answer!=QMessageBox::Yes)return;
        settings.clear();settings.sync();
        QSettings optSettings=OptionsStore::open();
        optSettings.clear();optSettings.sync();
        QSettings scriptSettings("../qt-scripts.ini",QSettings::IniFormat);
        scriptSettings.clear();scriptSettings.sync();
        if(settings.status()!=QSettings::NoError || optSettings.status()!=QSettings::NoError || scriptSettings.status()!=QSettings::NoError){
            QMessageBox::warning(this,tr("Reset Settings"),tr("Some preferences could not be cleared."));return;
        }
        OptionsStore::loadRuntimeFromDisk();
        resetSettingsPending=true;
        if(scripts)scripts->resetPreferences();
        statusBar()->showMessage(tr("Settings reset. Restart SFM to use defaults."),8000);
    }
    void inspectViewCamera(){
        inspectViewportTarget(sender() && sender()->property("secondary").toBool()?secondary:viewport);
    }
    void inspectViewportTarget(Viewport *panel){
        if(panel->useWork)return;
        if(lights.contains(panel->lightId)){
            const auto &l=lights[panel->lightId];pinElement(l.handle,l.name);
        }else if(inspectCamera!=-1)pinElement(inspectCamera,s.camera);
    }
public:
    int structureCount=0; // duration of the last session finishStructure validated
public slots:
    void seek(int n){
        pause();int old=s.frame;s.frame=qBound(0,n,s.count-1);
        if(s.frame!=old){scrubRequested=true;if(!timeline->restoringHead)timeline->autoFalloffOnSeek();}
        if(openRequested && timeline->edgeHeadSeeking){
            auto &pending=ClipHistory::journal.pending;
            // Keep the jump inside the edited session (finishStructure clamps the same way).
            const int target=structureCount>0?qMin(s.frame,structureCount-1):s.frame;
            nextFrame=target;if(pending.action>0)pending.step.to.frame=target;
        }
        timeline->reveal();
    }
    void back(){seek(s.frame-1);}
    void forward(){seek(s.frame+1);}
    // CQSFMController::ToggleMute_a09c0 also sets the engine "volume" convar.
    // Unlike retail's fixed 1.0, unmuting restores the volume it replaced.
    void muteToggle(){
        sound();
        if(!consoleService.submit)return;
        if(mute->isChecked()){
            if(mutedEngineVolume>=0)return;
            struct Read{float value;bool found;} read{1.f,false};
            if(consoleService.complete)consoleService.complete("volume",[](void *context,const char *name,const char *value,const char *){
                auto r=static_cast<Read*>(context);bool ok=false;
                if(!r->found && name && value && !_stricmp(name,"volume")){float v=QByteArray(value).toFloat(&ok);if(ok){r->value=v;r->found=true;}}
            },&read);
            if(read.found && read.value<=0)return;
            mutedEngineVolume=read.value;
            consoleService.submit("volume 0");
        }else if(mutedEngineVolume>=0){
            consoleService.submit(QByteArray("volume ")+QByteArray::number(mutedEngineVolume,'g',4));
            mutedEngineVolume=-1;
        }
    }
    void jumpCut(int direction,bool includeGaps){
        // Retail GoToPrevShot/NextShot visit both frames bordering a cut.
        if(!includeGaps){
            const Clip *first=nullptr,*current=nullptr,*next=nullptr;
            for(const auto &clip:s.clips)if(!clip.lane && clip.end>clip.begin){
                if(!first || clip.begin<first->begin)first=&clip;
                if(clip.begin<=s.frame && s.frame<clip.end)current=&clip;
                if(clip.begin>s.frame && (!next || clip.begin<next->begin))next=&clip;
            }
            if(!current){if(first)seek(first->begin);return;}
            if(direction<0){
                if(s.frame>current->begin)seek(current->begin);
                else if(current!=first)seek(current->begin-1);
            }else if(s.frame<current->end-1)seek(current->end-1);
            else if(next)seek(next->begin);
            return;
        }
        int target=direction<0?0:s.count-1;
        auto consider=[&](int f){
            if(direction<0 && f<s.frame)target=qMax(target,f);
            if(direction>0 && f>s.frame)target=qMin(target,f);
        };
        for(const auto &clip:s.clips)if(!clip.lane){
            consider(clip.begin);
            consider(clip.end);
        }
        seek(target);
    }
    void startShuttle(int speed){
        if(movie || take || inGame || openRequested || s.count<=0)return;
        auto bounds=timeline->playBounds();
        if(speed<0){
            if(s.frame<=bounds.first || s.frame>=bounds.second)s.frame=bounds.second-1;
        }else if(s.frame>=bounds.second-1 || s.frame<bounds.first)s.frame=bounds.first;
        stopAudition();shuttle.reset(speed);reversePreview=speed<0;playbackFrame=start=s.frame;
        timer.start();running=true;syncPlaybackClock();sound();play->setIcon(pressedIcon("cp_pause"));
        for(auto *panel:{viewport,secondary})if(panel)panel->setTransformPathPlaying(true);
        auto label=tr("Playback %1x").arg(speed/8.);
        play->setToolTip(label);statusBar()->showMessage(label,2000);
    }
    void toggle(){
        if(running){pause();return;}
        startShuttle(8);
    }
    void transport(){
        int cmd=sender()->property("step").toInt();
        if(cmd==3){toggle();return;}
        auto bounds=timeline->playBounds();
        int n=cmd==0?bounds.first:cmd==6?bounds.second-1:cmd<3?0:s.count-1;
        if(cmd==2)n=s.frame-1;
        if(cmd==4)n=s.frame+1;
        for(int i=0;i<s.clips.size();i++){
            Clip c=s.clips[i];if(c.lane)continue;
            if(cmd==1 && c.begin<s.frame)n=qMax(n,c.begin);
            if(cmd==5 && c.begin>s.frame)n=qMin(n,c.begin);
        }
        seek(n);
    }
    void toggleModel(QTreeWidgetItem *i){
        if(syncing || !i)return;
        auto object=objectId(i);
        if(dagEyes.contains(object)){
            auto eye=dagEyes.value(object);
            bool visible=i->checkState(0)==Qt::Checked;
            if(visible==eye.shown)return;
            auto error=writeDagEye(object,eye,visible);
            if(!error.isEmpty()){
                QSignalBlocker block(sets);
                if(auto row=sceneRows.value(object))row->setCheckState(0,eye.shown?Qt::Checked:Qt::Unchecked);
                statusBar()->showMessage(error,6000);
            }else if(dagEyes.contains(object))dagEyes[object].shown=visible;
            return;
        }
        QString id=i->data(0,Qt::UserRole+9).toString();
        if(lights.contains(id)){
            auto l=lights.value(id);l.state.visible=i->checkState(0)==Qt::Checked;
            if(!(l.driven&DriveVisibility) && l.state.visible!=lights[id].state.visible)history.push(new LightChange(l));
            return;
        }
        if(!i->data(0,Qt::UserRole).isValid())return;
        push(s.flex(i->data(0,Qt::UserRole).toInt(),"@hidden"),i->checkState(0)==Qt::Checked?-1:1);
    }
    void revealActiveSlider(){
        if(!bank->isVisible() || selectedId.isEmpty())return;
        for(auto bar:sliders)if(!bar->isHidden() && (bar->id==selectedId || (bar->linked && bar->peer==selectedId))){
            bank->widget()->layout()->activate();
            bank->ensureWidgetVisible(bar,0,4);break;
        }
    }
    void motionRowsChanged(){
        if(!syncing && filteringSets)updateFilterCount();
        if(!syncing){Floating::finish(history);bankId.clear();selectControl();queueGraphFlatten();}
    }
    void treeChanged(){
        if(syncing)return;
        if(filteringSets)updateFilterCount();
        bankId.clear();selectControl();queueGraphFlatten();revealActiveSlider();
    }
    void bankPressed(){
        auto bar=static_cast<CQSlider*>(sender());
        bar->balance=balance->value();
        bankId=bar->linked && selectedId==bar->peer?bar->peer:bar->id;
        selectControl();pause();
        if(startFaceDrag(bar))return;
        timeline->beginSlider();
        if(bar->linked)startStereo(bar);
    }
    void bankAdjusted(int v){
        auto *bar=static_cast<CQSlider*>(sender());
        if(!bankItems.contains(bar->id))return;
        if(updateFaceDrag(bar,v))return;
        if(bar->linked){
            if(!bar->isSliderDown() || !stereoGesture.gesture){pause();startStereo(bar);}
            if(stereoGesture.mode!=timeline->mode)return;
            auto c=curveFor(bar->id);if(!c)return;
            if(stereoGesture.targets.contains(bar->id))stereoGesture.targets[bar->id]=v/c->sliderScale();
            if(stereoGesture.targets.contains(bar->peer))stereoGesture.targets[bar->peer]=float(bar->peerValue);
            stereoGesture.update(history,1);bar->update();timeline->update();return;
        }
        if(bankId!=bar->id){bankId=bar->id;selectControl();}
        adjustWeight(v);
    }
    void selectControl(){
        auto selection=syncBank();
        auto it=transformRow(selection);
        bool showBank=!bankItems.isEmpty();
        bank->setVisible(showBank);
        weight->setVisible(!showBank);value->setVisible(!showBank);
        control=it?it->data(0,Qt::UserRole+1).toString():QString();
        QString id=it?it->data(0,Qt::UserRole+2).toString():QString();
        if(it && it->data(0,StereoPeerRole).isValid()){
            auto peer=it->data(0,StereoPeerRole).toString();
            if(bankId==peer || (bankId.isEmpty() && selectedId==peer))id=peer;
        }
        if(!syncing || it)selectedId=id;
        Curve *c=curveFor(id);
        if(c && c->model!=-1)control=c->flex();
        lens->setVisible((!showBank || (c && !c->camera.isEmpty() &&
            c->camera==cameraGroups.value(s.uid(s.shotId)).selected)));
        int mode=timeline->mode;
        auto pose=transforms.constFind(it?it->data(0,Qt::UserRole+8).toString():QString());
        if(mode==2 && !c && !selectedParts.isEmpty()){
            auto available=[&](const TransformData &t,int r){
                if(!(selectedParts.value(t.id)&(r?0x70:0xe)))return false;
                auto m=t.part(r);return m && m->animated;
            };
            if(pose==transforms.constEnd() || (!available(*pose,0) && !available(*pose,1)))
                for(auto i=selectedParts.constBegin();i!=selectedParts.constEnd();++i){
                    auto candidate=transforms.constFind(i.key());
                    if(candidate!=transforms.constEnd() && (available(*candidate,0) || available(*candidate,1))){
                        pose=candidate;break;
                    }
                }
        }
        bool usePose=mode && pose!=transforms.constEnd();
        const bool filtered=restoreGraphFilter();
        if(!filtered)graphFilter=GraphFilter();
        stripControls->showAxis=filtered?graphFilter.axis>=0:usePose;
        const bool isolated=!filtered && refreshIsolatedGraph(selectedScalars,selectedParts);
        if(!filtered && !isolated && usePose){
            int axis=axisMenu->currentIndex();
            int mask=selection?selection->data(0,ComponentRole).toInt():0;
            if(mode==2 && selectedParts.contains(pose->id)){
                mask=selectedParts.value(pose->id);
                for(int r=0;r<2;++r){
                    auto m=pose->part(r);
                    if(!m || !m->animated)mask&=~(r?0x70:0xe);
                }
            }
            if(mask){
                int preferred=-1;
                for(int i=0;i<6;++i)if(mask&(2<<i)){
                    if(preferred<0 || componentAxis(i)==axis)preferred=componentAxis(i);
                }
                if(preferred>=0 && preferred!=axis){
                    bool blocked=axisMenu->blockSignals(true);
                    axisMenu->setCurrentIndex(axis=preferred);axisMenu->blockSignals(blocked);
                }
            }
            timeline->transformAxis(pose->part(axis/3),axis);
        }else if(!filtered && !isolated)timeline->setCurve(c);
        if(mode==2){
            if(!filtered && !isolated)timeline->setGraphRows(selectedScalars,selectedParts);
            refreshGraphOutliner();
        }
        refreshLightChips(mode);
        QSet<QString> hiddenSides;
        for(auto bar:sliders)if(!bar->peer.isEmpty() && linkSides->isChecked())hiddenSides.insert(bar->peer);
        for(auto bar:sliders){
            auto log=curveFor(bar->id);if(!log)continue;
            bar->linked=!bar->peer.isEmpty() && linkSides->isChecked();
            bool visible=!hiddenSides.contains(bar->id) && (selectedScalars.contains(bar->id) || bar->linked);
            bar->setVisible(visible);sliderLines.value(bar)->setVisible(visible);
            bar->setNeutral(log->neutral);
            bar->active=id==bar->id || (bar->linked && id==bar->peer);
            if(bar->linked && !bar->isSliderDown())if(auto peer=curveFor(bar->peer)){
                float rv=peer->sample(peer->time(s.frame));
                bar->peerNeutral=peer->neutral;
                bar->peerValue=mode?rv:s.get(peer->flex(),rv);
            }
            bar->setEnabled(mode || log->model!=-1);
            if(!bar->isSliderDown()){
                float v=log->sample(log->time(s.frame));
                if(!mode && log->model!=-1)v=s.get(log->flex(),v);
                bar->blockSignals(true);bar->setValue(log->sliderValue(v));bar->blockSignals(false);
            }
            bar->update();
        }
        if(timeline->visibilityAction)timeline->visibilityAction->setShortcut(mode?QKeySequence():QKeySequence(Qt::Key_T));
        if(clipUpAction)clipUpAction->setEnabled(!mode && timeline->insideClip());
        graphBar->menuAction()->setVisible(mode==2);
        stripControls->mode=mode;stripControls->showGraph=graphToolbarVisible;stripControls->arrange();
        placeGraphOutliner();
        for(auto b:graphShapes)b->setEnabled(timeline->curve!=nullptr);
        if(mode==2)refreshGraphNumbers();
        insertKey->setEnabled(c!=0);removeKey->setEnabled(timeline->hasGraphSelection());
        QString name=it && (c || !control.isEmpty())?it->text(0):tr("Select a control");
        selected->setText(name+(c && !mode && control.isEmpty()?tr(" (F3 / F4 to edit)"):QString()));
        if(c && mode && !c->camera.isEmpty() && cameraGroups.value(s.uid(s.shotId)).selected!=c->camera)
            selected->setText(name+tr(" (inactive camera)"));
        else if(c && mode && ((c->attribute=="fieldofview" && s.edits.contains(lensKey("fov"))) ||
           (c->attribute=="tonemapscale" && s.edits.contains(lensKey("tone"))) || s.edits.contains(c->flex())))selected->setText(name+tr(" (Clip Editor override active)"));
        curveName->setText(!mode?s.shot:c?QString("%1 / %2    %3 keys").arg(c->group,c->name).arg(c->keys.size()):QString());
        bool enabled=mode?c!=0:!control.isEmpty();
        weight->setEnabled(enabled);
        reset->setEnabled(enabled || (usePose && timeline->curve));
        reset->setText(mode?tr("Restore original curve"):tr("Reset control"));
        if(usePose){
            Curve *track=timeline->curve;
            const bool seed=!track && canAnimateStatic(currentTransform);
            insertKey->setEnabled(track || seed);removeKey->setEnabled(timeline->hasGraphSelection());
            curveName->setText(track?tr("%1   /   %2 keys").arg(track->name).arg(track->keys.size()):seed?tr("Static / Insert key to animate"):tr("Static or unavailable axis"));
        }
        if(mode==2 && (filtered || timeline->curve)){
            refreshOutlinerCaption();
            insertKey->setEnabled(timeline->curve!=nullptr);
            removeKey->setEnabled(timeline->hasGraphSelection());
        }else{
            if(mode && timeline->curve && timeline->curve->b.layerCount>1)
                curveName->setText(curveName->text()+tr("   /   Editing layer %1").arg(timeline->curve->b.layerCount));
            curveName->setToolTip(curveName->text());
        }
        showPose(it);showLight(it);syncPresets(showBank);syncProcedural();
        if(!it){
            selected->hide();weight->hide();value->hide();reset->hide();lens->hide();
        }else selected->setVisible(!showBank && !poseBox->isVisible());
        reset->setVisible(reset->isEnabled() && !reset->isHidden());
        QSet<QString> rotations,positions;
        for(auto row:sets->selectedItems()){
            if(row->data(0,SceneTree::TargetRole).isValid())continue;
            auto owner=transformRow(row);if(!owner)continue;
            const auto id=owner->data(0,Qt::UserRole+8).toString();
            if(id.isEmpty())continue;
            int mask=selectedParts.value(id,0x7e);
            if(mask&0x70)rotations.insert(id);
            if(mask&0xe)positions.insert(id);
        }
        if(tools3d.highlightedParts!=selectedParts){
            tools3d.highlightedParts=selectedParts;refreshHandles();
        }
        if(rotations!=tools3d.explicitTransforms || positions!=tools3d.explicitPositions){
            tools3d.explicitTransforms=rotations;tools3d.explicitPositions=positions;refreshHandles();
        }
        if(tools3d.selected!=currentTransform || (!framedParts.isEmpty() && framedParts!=selectedParts)){
            tools3d.selected=currentTransform;framedParts.clear();refreshHandles();if(autoAim->isChecked())++s.revision;
        }
        if(!enabled){value->clear();return;}
        float v;
        if(mode)v=c->sample(c->time(s.frame));
        else v=s.get(control,s.weights.value(it->data(0,Qt::UserRole+4).toInt()).value(c?c->name:it->text(0)));
        if(!weight->isSliderDown()){
            weight->blockSignals(true);
            if(c && mode)weight->setRange(c->sliderValue(c->sliderLow),c->sliderValue(c->sliderHigh));else weight->setRange(0,1000);
            weight->setValue(c && mode?c->sliderValue(v):qRound(1000*v));weight->blockSignals(false);
            value->setText(QString::number(v,'f',c && mode && c->sliderScale()>1000?6:3));
        }
    }
    void adjustWeight(int v){
        pause();
        auto c=timeline->mode?timeline->curve:nullptr;
        double scale=c?c->sliderScale():1000.;
        if(timeline->mode)timeline->setValue(float(v/scale),timeline->sliderDrag);
        else push(control,float(v/scale));
        value->setText(QString::number(v/scale,'f',scale>1000?6:3));
    }
    void resetControl(){
        if(timeline->mode)timeline->resetCurve();else push(control,-1);
    }
    void changeLens(){
        if(!syncing)editLensSpin(sender());
    }
    void resetLens(){
        history.beginMacro(tr("Clear lens overrides"));push(lensKey("tone"),-1);push(lensKey("fov"),-1);history.endMacro();
    }
    void loadMap(){
        const bool queued=SessionMaps::reloadRequested;
        loadMapDialog();
        if(!queued && SessionMaps::reloadRequested)scriptAppSignal("LevelLoadingStarted");
    }
    void exportSound(){soundExportDialog();}
private:
#include "viewport_still.inl"
#include "movie_export_controls.inl"
public slots:
    void workshopPackage(){pause();packageWorkshopFiles(this);}
    void exportMovie(){movieExportDialog();}
    void exportPoster(){posterExportDialog();}
    void copyViewportImage(){copyViewportFrame();}
    void editIndexChanged(int index){
        Floating::indexChanged(history);
        if(!syncing && !openRequested && timeline->mode==2 && timeline->curve)
            refreshOutlinerCaption();
        // Removing a bookmark can leave all playback samples unchanged.
        // Refresh independently of the movie revision in that case.
        if(!syncing && !currentTransform.isEmpty() && !poseBox->isHidden()){
            updateAxisKeys();timeline->update();
        }
        if(timeline->mode==1 && proceduralBars.size()>Procedural::Drop)
            proceduralBars.at(Procedural::Drop)->setEnabled(Floating::active());
        if(index>0 && index==history.count())ClipHistory::journal.forward.clear();
        refreshEditMenu();
    }
    // A graph key drag or box select owns the selection until it ends:
    // a selection step undone or redone mid-gesture could not apply.
    bool graphGestureActive()const{return timeline && timeline->mode==2 && (timeline->drag || timeline->box);}
    void undoEdit(){
        if(openRequested || movie || graphGestureActive())return;
        pause();
        auto &j=ClipHistory::journal;
        timeline->cancelFloatingPreview();
        if(history.canUndo())history.undo();
        else if(!j.back.isEmpty())historyJump(int(j.back.size())-2,true);
    }
    void redoEdit(){
        if(openRequested || movie || graphGestureActive())return;
        pause();
        auto &j=ClipHistory::journal;
        timeline->cancelFloatingPreview();
        if(history.canRedo())history.redo();
        else if(!j.forward.isEmpty())scheduleStructure(2,j.forward.last());
    }
    void importShots(){
        pause();
        auto path=sessionPicker(this,settings,tr("Import Shots from Session"),QFileInfo(s.file).absolutePath(),false,"ImportShots");
        if(path.isEmpty())return;
        QString error;
        try{error=chooseShots(path);}catch(const std::exception &e){error=utf(e.what());}
        if(!error.isEmpty())QMessageBox::warning(this,tr("Import Shots"),error);
    }
    void copySets(){transferSets(9);}
    void cutSets(){transferSets(10);}
    void duplicateSets(){transferSets(18);}
    void deleteSets(){transferSets(17);}
    void pasteSets(){transferSets(15);}
    void pasteSetsAligned(){transferSets(16);}
    void pasteClipHere(int lane,int frame){editTimeline(-1,14,lane,frame);}
    void structureClip(int index,int op){editTimeline(index,op,0,s.frame);}
    void editTimeline(int index,int op,int lane,int frame){
        pause();
        int frames=0;
        if(op==4 || op==5){
            bool ok=false;
            frames=QInputDialog::getInt(this,tr("Insert Shot"),tr("Duration in frames"),qMax(1,qRound(s.fps*5)),1,1000000,1,&ok);
            if(!ok)return;
        }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{error=op>=9?transferClip(index,op,lane,frame):applyStructure(index,op,frames);}
        catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,tr("Edit Clip"),error);
    }
    void splitClip(int index){
        pause();
        if(index<0 || index>=s.clips.size())return;
        QString path=sessionPicker(this,settings,tr("Split clip and open new session"),
            QFileInfo(s.file).absolutePath()+"/"+QFileInfo(s.file).completeBaseName()+"_cut.dmx",
            true,"SplitClip");
        if(path.isEmpty())return;
        if(!path.endsWith(".dmx",Qt::CaseInsensitive))path+=".dmx";
        QString err=exportCopy(path,&s.clips[index]);
        if(!err.isEmpty()){QMessageBox::warning(this,tr("Split clip"),err);return;}
        openFile(path);
        if(openRequested)nextFrame=s.frame;
    }
    void exportDmx(){
        pause();
        QString path=sessionPicker(this,settings,tr("Export edited session to new DMX"),
            QDir::homePath()+"/"+QFileInfo(s.file).completeBaseName()+"_edited.dmx",true,"ExportSession");
        if(path.isEmpty())return;
        if(!path.endsWith(".dmx",Qt::CaseInsensitive))path+=".dmx";
        QString err=exportCopy(path);
        if(!err.isEmpty())QMessageBox::warning(this,tr("Export animation"),err);
        else statusBar()->showMessage(tr("Exported %1").arg(QDir::toNativeSeparators(path)),10000);
    }
    void still(){
        // ExportViewportImage (0xa1af0) samples the focused viewport before entering the modal loop.
        captureViewportImage([this](const QImage &image){saveStill(image);});
    }
    void saveStill(const QImage &image){
        const QString path=editorFilePicker(this,settings,tr("Export Image from Viewport"),
            QFileInfo(s.shot).fileName()+"_"+QString::number(shown)+".png",true,"ExportImage",
            tr("Images (*.png *.jpg *.jpeg);;All Files (*.*)"),"png");
        if(path.isEmpty())return;
        const auto suffix=QFileInfo(path).suffix().toLower();
        if(suffix!="png" && suffix!="jpg" && suffix!="jpeg"){
            QMessageBox::warning(this,tr("Export"),tr("Use a .png, .jpg or .jpeg filename."));return;
        }
        // Encode beside the destination so a failed write leaves the previous image intact.
        // QTemporaryFile keeps its native handle until it is destroyed, which blocks the
        // rename below, so only the name is taken from it.
        QString temporary;
        {
            QTemporaryFile out(path+".XXXXXX");
            if(out.open()){temporary=out.fileName();out.setAutoRemove(false);}
        }
        bool ok=!temporary.isEmpty();
        if(ok){
            const auto bgr=image.convertToFormat(QImage::Format_BGR888);
            ok=!bgr.isNull() && encodeWicImage(temporary,bgr.constBits(),bgr.width(),bgr.height(),
                0,suffix=="png",UINT(bgr.bytesPerLine())) &&
                MoveFileExW(reinterpret_cast<LPCWSTR>(temporary.utf16()),
                            reinterpret_cast<LPCWSTR>(path.utf16()),MOVEFILE_REPLACE_EXISTING);
            if(!ok)QFile::remove(temporary);
        }
        if(!ok)QMessageBox::warning(this,tr("Export"),tr("Could not write %1.").arg(path));
        else statusBar()->showMessage(tr("Exported %1").arg(QDir::toNativeSeparators(path)),5000);
    }
    void saveCurrent(){if(project.isEmpty())saveDmx(false);else save();}
    void saveSessionAs(){saveDmx(true);}
    void saveAs(){
        Floating::finish(history);
        pause();
        QString path=QFileDialog::getSaveFileName(this,tr("Save adjustments"),QDir::homePath()+"/"+QFileInfo(s.file).completeBaseName()+".sfmedit","SFM adjustments (*.sfmedit);;Legacy SFM Qt adjustments (*.sfmqt)");
        if(path.isEmpty())return;
        if(!path.endsWith(".sfmedit",Qt::CaseInsensitive) && !path.endsWith(".sfmqt",Qt::CaseInsensitive)){
            path+=".sfmedit";
            if(QFile::exists(path) && QMessageBox::question(this,tr("Save"),tr("Replace %1?").arg(path),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        }
        project=path;save();
    }
    void save(){
        Floating::finish(history);
        pause();
        if(project.isEmpty()){saveAs();return;}
        if(storeProject(project)){savedProject();documentTitle();statusBar()->showMessage(tr("Saved adjustments to %1").arg(project),6000);}
        else if(!silentDialog(tr("Save"),tr("Could not write adjustments.")))QMessageBox::warning(this,tr("Save"),tr("Could not write adjustments."));
    }
    bool storeProject(const QString &path,bool temporary=false){
        QString basis=temporary?s.basePath:durableAdjustmentBasis(ClipHistory::journal.adjustmentSource(path));
        if(basis.isEmpty())return false;
        QSettings out(path,QSettings::IniFormat);out.clear();out.setValue("Session",basis);out.setValue("Fingerprint",s.fingerprint);out.setValue("Frames",s.count);
        out.setValue("SessionPathHex",QString::fromLatin1(QFileInfo(basis).absoluteFilePath().toUtf8().toHex()));
        out.beginGroup("Adjustments");
        for(auto i=s.edits.constBegin();i!=s.edits.constEnd();++i)out.setValue(i.key(),i.value());
        out.endGroup();SceneTree::store(out);Procedures::store(out);out.setValue("BipedRigs",QStringList(Biped::active.keys()));out.setValue("RemovedRigs",Biped::detachedIds());MaterialSets::store(out);storeFields(out);storeParticles(out);storeNewParticles(out);ParticleDefs::store(out);storeGraphMasks(out);storeLogs(out);storeClips(out);storeModels(out);UserPresets::store(out,newPresetOwners());out.setValue("ScaleControls",QStringList(ScaleControls::active.keys()));out.setValue("EyeTargets",QStringList(attachedEyes.keys()));storeTransforms(out);storeLocks(out);storeLights(out);storeBookmarks(out);storeSounds(out);storeCameras(out);
        out.setValue("MotionFalloffLeft",motionDefaults.falloff[0]);
        out.setValue("MotionFalloffRight",motionDefaults.falloff[1]);
        QStringList selectionTimes;
        for(int t:motionDefaults.selection.ticks)selectionTimes<<QString::number(t);
        selectionTimes<<QString::number(int(motionDefaults.selection.relative));
        out.setValue("MotionSelection",selectionTimes);
        out.setValue("SessionMap",s.map);
        out.setValue("PlayIn",s.playIn);out.setValue("PlayEnd",s.playEnd);out.sync();
        return out.status()==QSettings::NoError;
    }
    void load(){
        pause();if(!canLeave())return;
        QString path=QFileDialog::getOpenFileName(this,tr("Open adjustments"),QDir::homePath(),"SFM adjustments (*.sfmedit *.sfmqt);;All files (*.*)");
        if(path.isEmpty())return;
        auto error=loadProject(path);
        if(!error.isEmpty())QMessageBox::warning(this,tr("Open adjustments"),error);
    }
    QString loadProject(const QString &path){
        // Validation happens first. Native material, camera or control
        // creation can still fail after the previous set has been detached.
        QTemporaryFile previous(QDir::tempPath()+"/sfm-restore-XXXXXX.sfmedit");
        QString oldProject=project;
        bool unsaved=!cleanProject(),changed=false;
        auto error=applyProject(path,&previous,changed);
        if(changed)loadedAdjustments=true;
        if(error.isEmpty())return error;
        if(!changed){
            editorWarning("adjustments",tr("Open '%1' against '%2': %3").arg(path,s.file,error));
            return error;
        }
        // Commands referring to the detached native objects are no longer safe.
        history.clear();
        bool rollbackStarted=false;
        auto restore=applyProject(previous.fileName(),nullptr,rollbackStarted);
        project=oldProject;
        restoredUnsaved=unsaved || !restore.isEmpty();
        dirty(history.isClean());documentTitle();markRecovery();
        if(restore.isEmpty()){
            error+=tr("\nThe previous adjustments were restored. Undo history was reset.");
            editorWarning("adjustments",tr("Open '%1' against '%2': %3").arg(path,s.file,error));
            return error;
        }
        previous.setAutoRemove(false);
        error+=tr("\nCould not restore all previous changes. %1\nRecovery adjustments saved at %2")
            .arg(restore,QDir::toNativeSeparators(previous.fileName()));
        editorWarning("adjustments",tr("Open '%1' against '%2': %3").arg(path,s.file,error));
        return error;
    }
    QString applyProject(const QString &path,QTemporaryFile *previous,bool &changed){
        QSettings in(path,QSettings::IniFormat);
        if(s.fingerprint.isEmpty() || in.value("Fingerprint").toByteArray()!=s.fingerprint || in.value("Frames").toInt()!=s.count)
            return tr("The adjustment file expects '%1' (%2 frames, fingerprint %3). Current session has %4 frames, fingerprint %5.")
                .arg(in.value("Session").toString()).arg(in.value("Frames").toInt())
                .arg(QString::fromLatin1(in.value("Fingerprint").toByteArray().left(12))).arg(s.count)
                .arg(QString::fromLatin1(s.fingerprint.left(12)));
        bool leftOk=false,rightOk=false;
        int leftType=in.value("MotionFalloffLeft",originalMotion.falloff[0]).toInt(&leftOk);
        int rightType=in.value("MotionFalloffRight",originalMotion.falloff[1]).toInt(&rightOk);
        if(!leftOk || !rightOk || leftType<0 || rightType<0 || leftType>15 || rightType>15)
            return tr("Invalid time selection falloff.");
        auto selectionTimes=originalMotion.selection;
        if(in.contains("MotionSelection")){
            auto times=in.value("MotionSelection").toStringList();
            if(times.size()!=5 || (times[4]!="0" && times[4]!="1"))return tr("Invalid time selection.");
            selectionTimes.relative=times[4]=="1";
            for(int i=0;i<4;++i){
                bool ok=false;selectionTimes.ticks[i]=times[i].toInt(&ok);
                if(!ok)return tr("Invalid time selection.");
            }
            if(!selectionTimes.valid())return tr("Invalid time selection.");
        }
        QString projectMap=in.value("SessionMap",SessionMaps::basis).toString();
        if(!SessionMaps::valid(projectMap))return tr("That map is not mounted.");
        SceneTree::State hierarchy;
        if(!SceneTree::load(in,hierarchy))return tr("Invalid scene hierarchy.");
        AddedModels pendingModels;
        QString modelError;
        if(!readModels(in,pendingModels,&modelError))return modelError.isEmpty()?tr("A model has invalid adjustment data."):modelError;
        UserPresets::Books presetBooks;
        ClipChanges pending;SoundChanges soundEdits;CameraChanges cameras;
        QMap<QString,Samples> edits;NewLayerIds layers;QMap<QString,Keys> logs;
        for(const auto &m:pendingModels)m.expect(layers);
        auto scales=in.value("ScaleControls").toStringList();
        if(!ScaleControls::expect(scales,layers))return tr("Invalid scale controls.");
        Procedures::ChannelLists helpers;
        if(!Procedures::read(in,layers,helpers))return tr("Invalid procedural channels.");
        auto removed=in.value("RemovedRigs").toStringList();
        if(removed.removeDuplicates())return tr("Duplicate removed rig.");
        for(auto id:removed){
            if(!Biped::savedRigs.contains(id))Biped::known(id);
            if(!Biped::savedRigs.contains(id))return tr("Cannot find the original biped rig.");
            const auto &driven=Biped::savedRigs[id].rig.driven;
            for(auto it=driven.constBegin();it!=driven.constEnd();++it)
                for(int j=0;j<2;++j)if(it.value()&(1<<j))layers.released.insert(staticId(it.key(),j));
        }
        for(auto id:Biped::detachedIds())if(!removed.contains(id)){
            const auto &saved=Biped::savedRigs[id];
            for(auto key:saved.scalars.keys())layers.floats[key]="value";
            for(auto key:saved.handles.keys())layers.transforms.insert(key);
            for(const auto &m:saved.tracks)if(m.animated)layers.poses[m.id]=m.rotation;
        }
        auto bipeds=in.value("BipedRigs").toStringList();
        if(bipeds.removeDuplicates())return tr("Duplicate biped rig.");
        for(auto id:bipeds){
            Biped::State state;auto error=Biped::layout(id,pendingModels,state);
            if(!error.isEmpty())return error;
            for(auto &p:state.parts){
                GeneratedSet::expectTransform(layers,id,p.name);
                if(p.roll[0])layers.floats[layerKey(id,p.roll)]="value";
            }
        }
        auto eyeTargets=in.value("EyeTargets").toStringList();
        if(eyeTargets.removeDuplicates())return tr("Duplicate view target.");
        for(auto id:eyeTargets){
            if(!eyeCandidate(id))return tr("Cannot find the model for a view target.");
            expectEyes(layers,eyeKey(id));
        }
        NewParticles additions;
        if(!readNewParticles(in,additions,layers))return tr("Invalid new particle system.");
        Lights pendingLights;
        QMap<QString,MarkList> pendingBooks;
        int begin=in.value("PlayIn",0).toInt(),end=in.value("PlayEnd",s.count).toInt();
        if(begin<0 || end<=begin || end>s.count || !loadBookmarks(in,pendingBooks) || !readLights(in,pendingLights,layers) || !readClips(in,pending) || !soundEdits.read(in,pending) ||
           !cameras.read(in,layers) || !readTransforms(in,layers,edits) || !readLogs(in,layers,logs))return tr("Invalid or unavailable animation data.");
        QSet<QString> sceneIds;
        for(const auto &list:cameras.created)for(const auto &c:list)sceneIds<<c.id;
        for(const auto &l:pendingLights)if(l.added)sceneIds<<l.id;
        if(!UserPresets::read(in,pendingModels,presetBooks,sceneIds))return tr("Invalid saved presets.");
        ParticleDefs::Library instances;
        if(!ParticleDefs::restore(in,instances,additions.keys()))return tr("Invalid particle definition.");
        ParticleEdits particleEdits;
        if(!readParticles(in,particleEdits))return tr("Invalid particle timing data.");
        FieldMap fields;
        MaterialSets::Sets materialSets;
        QSet<QByteArray> pendingOwners;
        if(!MaterialSets::read(in,pendingModels,materialSets,pendingOwners))return tr("Invalid override materials.");
        if(!readFields(in,fields,pendingOwners))return tr("Invalid Element Viewer attribute.");
        for(auto it=fields.constBegin();it!=fields.constEnd();++it){
            auto name=it.key().name.toLower();
            if((name=="viewtargetdag" || name=="eyes_convergence" || name=="localviewtargetfactor") &&
               eyeTargets.contains(QString::fromLatin1(it.key().guid.toHex())))
                return tr("The adjustment file contains conflicting eye controls.");
        }
        SampleMasks masks;TangentRows savedTangents;
        // Detached handles retain their layer identity while outside the
        // live scene. Include their base ticks for bookmark-only edits.
        for(auto id:Biped::detachedIds())if(!removed.contains(id))
            for(const auto &m:Biped::savedRigs[id].tracks)
                if(m.animated && !edits.contains(m.id))edits.insert(m.id,m.base);
        if(!readGraphMasks(in,masks,logs,edits,savedTangents))return tr("Invalid graph sample times.");
        ParentMap links;
        if(!readLocks(in,layers,links))return tr("Invalid control locks.");
        if(in.status()!=QSettings::NoError)return tr("Could not read adjustments.");
        if(previous){
            if(!previous->open())return tr("Could not create the temporary adjustment backup.");
            previous->close();
            if(!storeProject(previous->fileName(),true))return tr("Could not save the temporary adjustment backup.");
        }
        changed=true;
        const auto baseline=lockBase;
        if(!installLinks(baseline))return tr("Cannot restore the original control locks.");
        for(auto id:Biped::active.keys())Biped::remove(id);
        for(auto id:Biped::savedRigs.keys())Biped::switchSaved(id,!removed.contains(id));
        for(auto id:Procedures::extra.keys())Procedures::detach(id);
        applyClips(pending);
        for(auto id:helpers.keys())if(!Procedures::attach(id,helpers.value(id)))return tr("Cannot restore procedural bone channels.");
        // Camera replacement may detach the last child of a generated scene.
        // Restore all incoming parents before creating models, effects and lights.
        struct RootCleanup {
            ~RootCleanup(){
                for(auto &g:cameraGroups)if(g.createdRoot!=-1)
                    g.host.syncRoot(g.host.shot,g.createdRoot,false);
            }
        } rootCleanup;
        if(!cameras.apply())return tr("Cannot restore cameras in this scene.");
        QSet<QString> neededRoots;
        for(const auto &m:pendingModels)neededRoots.insert(m.shot);
        for(const auto &n:additions)neededRoots.insert(n.shot);
        for(const auto &l:pendingLights)if(l.added)neededRoots.insert(l.shot);
        for(const auto &id:neededRoots){
            auto g=cameraGroups.find(id);
            if(g==cameraGroups.end() || !g->host.syncRoot || !g->host.syncRoot(g->host.shot,g->createdRoot,true))
                return tr("Cannot restore the scene for a saved animation set.");
        }
        for(auto id:ScaleControls::active.keys())ScaleControls::install(id,false);
        for(auto id:attachedEyes.keys())installEyes(id,false);
        for(auto id:eyeTargets)if(!installEyes(id,true))return tr("Cannot create saved eye controls.");
        for(auto id:MaterialSets::edits.keys())if(!MaterialSets::install(id,{},true))return tr("Cannot restore original materials.");
        const auto previousModels=addedModels;
        for(const auto &m:previousModels)putModel(m,false);
        for(const auto &m:pendingModels)if(!putModel(m,true))return tr("Cannot create a saved model and its animation channels.");
        for(auto id:scales)if(!ScaleControls::install(id,true))return tr("Cannot restore a scale control.");
        for(auto id:createdParticles.keys())putParticle(createdParticles.value(id),false);
        for(const auto &n:additions)if(!putParticle(n,true))return tr("Cannot restore a particle system.");
        if(!restoreLights(pendingLights))return tr("Cannot create a saved light and its animation channels.");
        for(auto i=curves.begin();i!=curves.end();++i)i->apply(logs.value(i.key(),i->base));
        soundEdits.apply();updateMonitor();
        s.playIn=begin;s.playEnd=end;
        for(auto it=markTracks.begin();it!=markTracks.end();++it)it->apply(pendingBooks.value(it.key(),it->base));
        for(auto &m:motions)m.apply(edits.value(m.id,m.base));
        // Derive the base rig from the restored original animation, then
        // overlay only those handle channels the user edited.
        for(auto id:bipeds){
            auto error=Biped::install(id);if(!error.isEmpty())return error;
            for(auto key:Biped::active[id].live.scalars)if(logs.contains(key))curves[key].apply(logs.value(key));
            for(auto key:Biped::active[id].live.poses)
                for(int r=0;r<2;++r)for(auto driver:transforms[key].drivers[r])
                    if(edits.contains(driver))motions[driver].apply(edits.value(driver));
        }
        for(auto i=materialSets.constBegin();i!=materialSets.constEnd();++i)
            if(!MaterialSets::install(i.key(),i.value(),false))return tr("Cannot restore material overrides.");
        if(!restoreFields(fields))return tr("Cannot restore Element Viewer attributes.");
        if(!syncRemapNeutrals(logs))return tr("Invalid rescaled camera values in adjustments.");
        ParticleDefs::edited=instances;++particleRevision;
        for(auto &p:particles)p.apply(particleEdits.value(p.id,p.base));
        if(!installLinks(links))return tr("Cannot resolve a control lock in this shot.");
        SceneTree::replace(hierarchy);
        UserPresets::edits=presetBooks;++UserPresets::revision;
        generatedTicks=masks;graphTangentState=savedTangents;
        motionDefaults.selection=selectionTimes;allFrames->setChecked(selectionTimes.relative);
        restoreMotionFalloff(leftType,rightType);
        restoredUnsaved=false;history.clear();dirty(true);s.edits.clear();in.beginGroup("Adjustments");
        foreach(QString k,in.allKeys()){
            float v=in.value(k).toFloat();
            QStringList parts=k.split('/');
            for(int j=0;j<qMin(2,parts.size()-1);++j){
                bool numeric=false;int handle=parts[j].toInt(&numeric);
                if(numeric)parts[j]=s.uid(handle);
            }
            if(qIsFinite(v) && v>=0 && v<180)s.edits[parts.join("/")]=v;
        }
        s.map=projectMap;refreshElements();project=path;documentTitle();++s.revision;return QString();
    }
};
#include "element_slots.inl"
#include "storyboard.inl"
static QApplication *app=0;
static Editor *window=0;
#include "script_editor.inl"
static void disconnectGraphs(){
    if(!window)return;
    window->timeline->transformAxis(nullptr,0);
    window->lastItems.clear();
}
static HWND engineWindow=0;
// Windows > Engine Window > Auto Hide Engine Window (retail controller m_bF6).
static void setEngineWindowShown(bool shown){if(engineWindow)ShowWindow(engineWindow,shown?SW_SHOWNOACTIVATE:SW_HIDE);}
static bool autoHideEngineWindow(){return gOptions.autoHideEngine;}
#include "game_view.inl"
static BOOL CALLBACK findEngine(HWND h,LPARAM){
    DWORD pid;GetWindowThreadProcessId(h,&pid);
    char type[128]={};GetClassNameA(h,type,128);
    if(pid==GetCurrentProcessId() && !strcmp(type,"Valve001")){engineWindow=h;return FALSE;}
    return TRUE;
}
static QString edgeShotId;
#include "engine_notices.inl"
#include "session_home.inl"
#include "console_commands.inl"
static QList<QWidget*> releaseSessionViews(){
    ScriptForms::unload();
    ++scriptSession;
    QList<QWidget*> detached;
    inspectRead=nullptr;inspectRoot=inspectFilm=inspectCamera=-1;
    if(window){
        editorFrame->setUpdatesEnabled(false);
        window->saveLayout();
        if(!resetSettingsPending)detached=window->workspace->releaseWindows();
        if(scripts){scripts->hide();scripts->setParent(nullptr);}
        delete window;window=0;
        markTracks.clear();movieMarks.clear();lockEdits.clear();lockBase.clear();Biped::active.clear();Biped::savedRigs.clear();Procedures::extra.clear();clearModels();cameraGroups.clear();clearTransforms();curves.clear();flexLogs.clear();waves.clear();hasWork=false;scenePose=workPose=CameraPose{};s=Session{};
    }
    particles.clear();clearFields();originalTicks.clear();generatedTicks.clear();waveWarnings.clear();
    return detached;
}
static void initializeEditorApplication(){
    if(!app){
        static int argc=1;static char name[]="sfm";static char *argv[]={name,0};
        OptionsStore::migrateFromLayoutIfNeeded();
        OptionsStore::loadRuntimeFromDisk();
        const bool cliSheet=QString::fromWCharArray(GetCommandLineW()).split(' ').contains("-qtstylesheet",Qt::CaseInsensitive);
        useSheets=cliSheet || gOptions.stylesheetPreset==QLatin1String("valve");
        if(qEnvironmentVariableIsEmpty("QT_SCALE_FACTOR")){
            const int percent=gOptions.interfaceScale;
            if(percent!=100)qputenv("QT_SCALE_FACTOR",QByteArray::number(percent/100.));
        }
        app=new QApplication(argc,argv);app->setQuitOnLastWindowClosed(false);
        CQTabbedStyle *style=0;
        if(!useSheets){
            style=new CQTabbedStyle;
            QApplication::setStyle(style);
        }
        const auto tools=stockContentRoot("platform")+"/tools";
        QDir::setSearchPaths("tools",{tools});
        QDir::setSearchPaths("toolimages",{tools+"/images"});
        if(style)style->LoadIcons_6a1c50();
        QFont font=app->font();font.setPixelSize(11);app->setFont(font);
        if(useSheets){
            QString css;
            foreach(QString key,QStringList()<<"valve_base"<<"sfm"<<"propertyeditor"){
                QFile file("tools:stylesheets/"+key+".qss");
                if(file.open(QIODevice::ReadOnly))css+=QString::fromUtf8(file.readAll())+"\n";
            }
            app->setStyleSheet(css);
        }else if(gOptions.stylesheetPreset==QLatin1String("small")){
            QFile file("tools:stylesheets/small.qss");
            if(file.open(QIODevice::ReadOnly))app->setStyleSheet(QString::fromUtf8(file.readAll()));
        }
    }
}
static void showSessionHome(){
    sessionHome=new SessionHome(editorFrame);
    editorFrame->content=sessionHome;
    editorFrame->layout()->addWidget(sessionHome);
    editorFrame->setWindowModified(false);
    editorFrame->setWindowTitle(editorWindowTitle());
    sessionHome->show();
    editorFrame->layout()->activate();editorFrame->setUpdatesEnabled(true);
    sessionHome->recentList->setFocus();
}
void QtStartHome(){
    initializeEditorApplication();
    OptionsStore::applyStartupConVars();
    EnumWindows(findEngine,0);
    if(!editorFrame)editorFrame=new EditorFrame;
    QSettings preferences("../qt-layout.ini",QSettings::IniFormat);
    restoreEditorGeometry(editorFrame,preferences);
    showSessionHome();
    editorFrame->show();editorFrame->raise();editorFrame->activateWindow();
    // Hidden only once the editor covers it: no gap, and the foreground passes to the editor.
    if(engineWindow && autoHideEngineWindow())ShowWindow(engineWindow,SW_HIDE);
    QTimer::singleShot(0,sessionHome,[]{
        if(!EngineNotices::startup())return;
        if(!sessionHome || sessionHome->openRequested || sessionHome->closed)return;
        sessionHome->startDocument();
    });
}
void QtCloseSession(){
    if(!window)return;
    SessionRecovery::finish();
    const auto map=s.map;
    window->settings.setValue("SessionFolder",QFileInfo(s.file).absolutePath());
    for(auto shell:releaseSessionViews())delete shell;
    s.map=map;
    ClipHistory::journal=ClipHistory::Journal();
    SessionFile::pending={};SessionFile::prepared={};
    edgeShotId.clear();
    showSessionHome();
    scriptAppSignal("DocumentClosed");
}
void QtStart(void *film,const char *path,const char *map,int count,double fps,int frame){
    const bool structural=ClipHistory::journal.pending.action!=0;
    if(window && !structural && window->nextFile==path)SessionRecovery::finish();
    auto detached=releaseSessionViews();
    if(sessionHome){
        editorFrame->setUpdatesEnabled(false);
        delete sessionHome;sessionHome=nullptr;
    }
    initializeEditorApplication();
    OptionsStore::applyStartupConVars();
    SessionMaps::levelLoaded=true;
    SessionMaps::unloadRequested=SessionMaps::reloadRequested=false;
    SessionMaps::gate=SessionMaps::Gate();SessionMaps::pinNext=false;SessionMaps::pinned.clear();
    // A structural undo reload keeps the level being viewed.
    if(!structural){SessionMaps::autoLevel.clear();SessionMaps::autoFailed.clear();}
    s.film=film;s.file=QString::fromLocal8Bit(path);s.map=utf(map);SessionMaps::basis=s.map;s.count=count;s.playEnd=count;s.fps=fps;s.frame=frame;s.shotId=-1;
    s.basePath=s.file=QFileInfo(s.file).absoluteFilePath();
    auto &loaded=SessionFile::pending;
    if(loaded.data.isEmpty())SessionFile::readSource(s.file,loaded);
    const bool converted=loaded.converted;
    s.diskHash=loaded.hash;s.basis=loaded.data;
    s.fingerprint=converted?SessionFile::digest(s.basis).toHex():loaded.hash;
    ParticleDefs::reset();SceneTree::reset();
    s.edits=loaded.overrides;UserPresets::reset();
    if(loaded.end>loaded.first && loaded.end<=s.count){s.playIn=loaded.first;s.playEnd=loaded.end;}
    loaded=SessionFile::Loaded();
    ClipHistory::journal.begin(QString::fromLocal8Bit(path));
    if(converted){
        // The updater may generate new IDs. Keep its exact editable bytes
        // across Undo and adjustment saves instead of converting twice.
        auto &j=ClipHistory::journal;
        j.converted=true;
        j.basis.generation=j.generation;
        j.basis.put(s.basis);
    }
    EnumWindows(findEngine,0);
    const bool first=!editorFrame;
    if(first)editorFrame=new EditorFrame;
    const bool recovered=!structural && SessionRecovery::snapshot(s.file);
    if(recovered && !SessionRecovery::opening.marker.isEmpty() &&
       !s.file.compare(SessionRecovery::opening.path,Qt::CaseInsensitive) && s.diskHash==SessionRecovery::opening.hash)
        SessionRecovery::active=SessionRecovery::opening;
    if(recovered && SessionRecovery::active.marker.isEmpty()){
        for(const auto &r:SessionRecovery::available())
            if(!r.path.compare(s.file,Qt::CaseInsensitive) && r.hash==s.diskHash){SessionRecovery::active=r;break;}
    }
    SessionRecovery::opening={};
    window=new Editor(editorFrame,detached);
    if(recovered){
        window->restoredUnsaved=true;window->dirty(false);
        window->statusBar()->showMessage(QObject::tr("Opened an autosave. Save As will create a separate session."),15000);
    }
    for(auto unused:detached)delete unused;
    editorFrame->content=window;
    editorFrame->layout()->addWidget(window);
    window->show();
    editorFrame->layout()->activate();
    editorFrame->setUpdatesEnabled(true);
    if(first && !HdrExport::worker()){
        editorFrame->show();editorFrame->raise();editorFrame->activateWindow();
    }
    if(converted)window->statusBar()->showMessage(QObject::tr("Converted to SFM session 20. Save As will open on the first save."),15000);
    if(engineWindow && (autoHideEngineWindow() || HdrExport::worker()))ShowWindow(engineWindow,SW_HIDE);
    // loaddocument_a0dd0.cpp:109 EmitDocumentLoaded; structural undo reloads are not new documents.
    if(!structural)scriptAppSignal("DocumentLoaded");
}
const char *QtCurrentPath(){
    if(sessionHome)return nullptr;
    static QByteArray path;
    auto &request=ClipHistory::journal.pending;
    path=(request.action?request.rollback.path():s.file).toLocal8Bit();return path.isEmpty()?nullptr:path.constData();
}
// The document a File > Open (or Recent, Session Home) request names, for
// QtOpenError's retail "Document was not opened" box. Empty for close and
// structural undo/redo reloads.
static QString openErrorDocument;
const char *QtPendingSession(const char **map,int *frame,const char **operation,const char **document){
    if(sessionHome){
        if(!sessionHome->openRequested)return nullptr;
        openErrorDocument=QString::fromLocal8Bit(sessionHome->nextFile);
        sessionHome->openRequested=false;
        *map=sessionHome->nextMap.constData();*frame=0;*operation="open";
        return *document=sessionHome->nextFile.constData();
    }
    if(!window->openRequested)return 0;
    if(window->closeRequested){
        openErrorDocument.clear();
        *map="";*frame=0;*operation="close";*document="";
        return "";
    }
    static QByteArray label,path;
    const auto &request=ClipHistory::journal.pending;
    label="open";
    if(request.action)label=QByteArray(request.action<0?"undo ":request.action==1?"edit ":"redo ")+request.step.label.toLocal8Bit();
    path=request.action?request.document.toLocal8Bit():window->nextFile;
    openErrorDocument=request.action?QString():QString::fromLocal8Bit(window->nextFile);
    *operation=label.constData();*document=path.constData();
    if(request.action)window->captureSessionSettings();
    window->openRequested=false;
    *map=window->nextMap.constData();*frame=window->nextFrame;window->nextFrame=0;return window->nextFile.constData();
}
void QtOpenError(const char *reason){
    SessionRecovery::opening={};
    Editor::deferredScript.clear();
    if(sessionHome){SessionFile::pending={};SessionFile::prepared={};}
    const QString requested=openErrorDocument;openErrorDocument.clear();
    // A map that is not mounted keeps the current session and map (x64 notice).
    const bool mapRetained=!qstrncmp(reason,"That map is not mounted",23) ||
        !qstrncmp(reason,"The requested map is no longer available",40);
    if(mapRetained || requested.isEmpty()){
        QMessageBox::warning(editorFrame,QObject::tr("Open session"),utf(reason));return;
    }
    // loaddocument_a0dd0.cpp:96-102: a failed engine load is a critical box
    // naming the file. The x64 detail (rollback or close) follows it.
    QMessageBox box(QMessageBox::Critical,QObject::tr("Document was not opened"),
        QObject::tr("Document was not opened because there was an error reading the file \n\n%1").arg(QDir::toNativeSeparators(requested)),
        QMessageBox::Ok,editorFrame);
    box.setInformativeText(utf(reason));box.exec();}
void QtClipsReady(){window->clipsReady();}
void QtCameraPose(const CameraPose &pose){scenePose=pose;}
void QtScene(const char *sequence,int shotTicks,int shot,const char *name,const char *camera,float fov,float tone){
    s.sequence=utf(sequence);s.shotTicks=shotTicks;
    s.shotId=shot;s.shot=utf(name);s.camera=utf(camera);s.fov=fov;s.tone=tone;
    s.items.clear();s.weights.clear();worldHandles.clear();eyePoints.clear();
}
void QtItem(int k,int id,const char *name,const char *type,const char *detail,int target,const void *animationSet){
    Item it={k,id,utf(name),utf(type),utf(detail),target,animationSet?clipGuid(animationSet):QString()};s.items.append(it);
}
void QtFlex(int id,const char *name,float v){s.weights[id][utf(name)]=v;}
void QtEndScene(){readGraphTangents();window->populate();}
void QtSampleProgress(int pass,int total){
    if(auto job=window->movie)job->sample(pass,total);
}
bool QtTakeMapUnload(){
    const bool requested=SessionMaps::unloadRequested;
    SessionMaps::unloadRequested=false;
    return requested;
}
bool QtTakeMapReload(){
    const bool requested=SessionMaps::reloadRequested;
    SessionMaps::reloadRequested=false;
    return requested;
}
// The host loads a level on the engine thread and only calls back at its
// loading checkpoints. Keep the window painted and counted as responding
// without running Qt's event loop over a half-loaded scene.
void QtLoadHeartbeat(int){
    static bool inside=false;
    // The engine also reports progress for in-game precaches, which can run
    // under an editor call that is still changing widget data.
    if(inside || !window || QtMapLoadState(nullptr)==0)return;
    inside=true;
    MSG message;
    PeekMessageW(&message,nullptr,0,0,PM_NOREMOVE);
    for(auto view:{window->viewport,window->secondary})if(view && view->isVisible())view->repaint();
    window->statusBar()->repaint();
    inside=false;
}
void QtMapUnloaded(){
    SessionMaps::levelLoaded=false;
    // A shot level failed to load: fall back to the session level.
    if(SessionMaps::gate.phase!=SessionMaps::Gate::Idle){
        SessionMaps::autoFailed.insert(SessionMaps::gate.level.toLower());
        SessionMaps::autoLevel.clear();
        SessionMaps::gate=SessionMaps::Gate();
    }
    if(!window)return;
    window->shown=-1;
    for(auto view:{window->viewport,window->secondary}){
        view->frame=QImage();view->edgeFrame=QImage();view->update();
    }
}
void QtMapLoaded(bool loaded){
    SessionMaps::levelLoaded=loaded;
    // moviedoc_lvl_r10.cpp:137 EmitLevelLoadingFinished.
    if(loaded && window)scriptAppSignal("LevelLoadingFinished");
}
void QtRenderStatus(int sample,int total){
    if(!window || !window->editorStatus)return;
    // renderframebegininteractive_2b23c0.cpp:265: a finished interactive refinement.
    static bool refining=false;
    if(window->movie){refining=false;if(total>0)window->movie->refinementPasses=total;}
    else if(sample<total)refining=true;
    else if(refining){refining=false;scriptAppSignal("InteractiveRenderFinished");}
    if(window->movie){
        static QElapsedTimer statusClock;
        if(sample>0 && sample<total && statusClock.isValid() && statusClock.elapsed()<100)return;
        statusClock.restart();
    }
    window->editorStatus->setSamples(sample,total);
}
// Only a resolved, overlay-free mono color frame can lead the writer.
// The job owns the pending ID so cancellation cannot leak it to a new job.
bool QtQueueResolved(int frame){
    auto job=window->movie;
    if(!job || job->pendingReadback>=0 || job->cuts.source(job->next)!=frame || job->next+1>=job->stop || job->cuts.source(job->next+1)!=frame+1)return false;
    job->pendingReadback=frame;
    job->sample(1,1);
    return true;
}
// A command-line export may also have a visible editor. Only make a small
// preview when there's a viewport to display it. Never quantize the
// encoder's floating-point source when displaying an SDR preview.
static void QtExportPreview(const unsigned char *image,int w,int h,int frame,const float *rgb=nullptr){
    const bool noPreview=qEnvironmentVariableIsSet("SFM_NO_EXPORT_PREVIEW") || gOptions.noExportPreview;
    if(noPreview || !window->movie || (!image && !rgb) || w<=0 || h<=0 || editorFrame->isMinimized() ||
       (!window->viewport->isVisible() && !window->secondary->isVisible()))return;
    static QElapsedTimer previewClock;
    static const MovieWriter *lastPreviewMovie=nullptr;
    auto job=window->movie;
    const bool edge=lastPreviewMovie!=job || !previewClock.isValid() || job->next<=job->first+1 || job->next>=job->stop;
    const int intervalMs=job->batch?250:150;
    if(!edge && previewClock.elapsed()<intervalMs)return;
    lastPreviewMovie=job;
    previewClock.restart();
    QSize size(w,h);
    if(w>1280 || h>720)size.scale(1280,720,Qt::KeepAspectRatio);
    QImage preview(size,QImage::Format_RGB32);
    if(preview.isNull())return;
    if(image){
        QImage source(image,w,h,3*w,QImage::Format_BGR888);
        QPainter painter(&preview);
        painter.drawImage(preview.rect(),source);
    }else{
        auto channel=[](float value){return int(qBound(0.f,value,1.f)*255.f+.5f);};
        for(int y=0;y<size.height();++y){
            auto row=rgb+size_t(y*h/size.height())*w*3;
            auto dest=reinterpret_cast<QRgb*>(preview.scanLine(y));
            for(int x=0;x<size.width();++x){
                auto p=row+3*(x*w/size.width());
                dest[x]=qRgb(channel(p[0]),channel(p[1]),channel(p[2]));
            }
        }
    }
    const auto framing=CameraFraming(size.width(),size.height(),float(w)/h);
    window->viewport->setImage(preview,framing);
    window->shown=frame;
    if(window->secondary->isVisible() && (!window->viewport->available() ||
       window->viewport->sameCamera(window->secondary))){
        window->secondary->setImage(preview,framing);
    }
}
bool QtFinishResolved(const unsigned char *image,int w,int h,int frame,const float *rgb,const float *depth,const float *passes){
    auto job=window->movie;
    if(!job)return false;
    if(job->pendingReadback!=frame){
        window->finishMovie(QObject::tr("Unexpected GPU readback order."));
        return false;
    }
    job->pendingReadback=-1;
    auto error=job->submit(image,w,h,frame,rgb,depth,passes);
    if(error.isEmpty())QtExportPreview(image,w,h,frame,rgb);
    if(!error.isEmpty() || job->cancelled()){
        window->finishMovie(error);
        return false;
    }
    return true;
}
void QtRenderError(const char *message){
    if(!window->thumbnailTarget.isEmpty()){window->thumbnailResult({},utf(message));return;}
    if(window->movie)window->finishMovie(utf(message));
    else window->statusBar()->showMessage(utf(message),7000);
}
void QtExportEye(const unsigned char *image,int w,int h,int frame,int eye,const float *rgb,const float *depth,const float *passes){
    auto job=window->movie;
    if(!job)return;
    QString err=job->submitEye(image,w,h,frame,eye,rgb,depth,passes);
    if(err.isEmpty() && eye!=2)QtExportPreview(image,w,h,frame,rgb);
    if(!err.isEmpty() || job->cancelled() || job->next==job->stop)window->finishMovie(err);
}

void QtPresent(const unsigned char *image,const ViewFraming &framing,int frame,bool second,int pass,int total){
    const int w=framing.width,h=framing.height;
    if(total>1 && !window->movie){
        if(window->levelWarning.isEmpty() || window->statusBar()->currentMessage()!=window->levelWarning)
            window->statusBar()->showMessage(QObject::tr("Refining frame %1     Sample %2 of %3").arg(frame).arg(pass).arg(total),1400);
    }
    // A completed export frame goes directly to the output writer.
    // Avoid full QImage rgbSwapped() and full editor UI updates every frame.
    if(!second && window->movie){
        auto job=window->movie;
        if(pass<total){job->sample(pass,total);return;}
        QString err=job->submit(image,w,h,frame);
        if(err.isEmpty())QtExportPreview(image,w,h,frame);
        if(!err.isEmpty() || job->cancelled() || job->next==job->stop)window->finishMovie(err);
        return;
    }
    QImage rgb=QImage(image,w,h,3*w,QImage::Format_RGB888).rgbSwapped();
    if(framing.still){window->presentStill(rgb,frame,pass,total);return;}
    if(!edgeShotId.isEmpty()){
        if(!window->thumbnailTarget.isEmpty()){
            if(!second && edgeShotId==window->thumbnailTarget && frame==window->thumbnailFrame)
                window->thumbnailResult(rgb);
            return;
        }
        // Preserve the published frame and its selection for release or Escape.
        if(!second)window->viewport->setEdgeImage(rgb,framing);
        if(second || framing.shared)window->secondary->setEdgeImage(rgb,framing);
        return;
    }
    if(!second){
        tools3d.frame=frame;
        window->captureVisitedShot(rgb,framing,frame);
        (window->petCamera?window->petCamera:window->viewport)->setImage(rgb,framing);
        bool newlyShown=window->shown!=frame;
        window->shown=frame;window->present(newlyShown,total>1 && pass==total);
        if(newlyShown)window->selectControl();
        if(auto job=window->movie){
            if(pass<total){job->sample(pass,total);return;}
            QString err=job->submit(image,w,h,frame);
            if(!err.isEmpty() || job->cancelled() || job->next==job->stop)window->finishMovie(err);
            return;
        }
    }
    // The host decides which viewports share an image, from this request.
    if(second || framing.shared)window->secondary->setImage(rgb,framing);
}
void QtConsoleLine(const char *text,int r,int g,int b,bool utf8){
    if(window && window->console)
        window->console->append(utf8?QString::fromUtf8(text):QString::fromLocal8Bit(text),r,g,b,utf8);
    else if(sessionHome && sessionHome->console)	// Session Home's Windows > Console
        sessionHome->console->append(utf8?QString::fromUtf8(text):QString::fromLocal8Bit(text),r,g,b,utf8);
}
void QtPreviewCommands(int frame,const void *shot){
    if(!window || frame!=s.frame || window->movie || window->take || window->inGame ||
       window->openRequested || !consoleService.submit || QApplication::activeModalWidget())return;
    for(auto it=s.armedTriggers.cbegin();it!=s.armedTriggers.cend();++it){
        auto track=s.tracks.find(it.key().first);
        if(track==s.tracks.end() || it.key().second>=track->elements.size())continue;
        auto &c=track->elements[it.key().second];
        const bool active=c.armed && c.ref.triggerAt && (!c.ref.ownerShot || c.ref.ownerShot==shot) &&
            c.ref.triggerAt(c.ref,c.filmTime(frame),c.triggerText.constData());
        if(active && !c.active)consoleService.submit(c.triggerText.constData());
        c.active=active;
    }
}
bool QtPump(EditorRequest &request){
    const bool exporting=!sessionHome && window && window->movie!=nullptr;
    static QElapsedTimer pumpClock;
    static bool wasExporting=false;
    bool didProcessEvents=false;
    if(!exporting || !wasExporting || !pumpClock.isValid() || window->movie->next>=window->movie->stop || pumpClock.elapsed()>=50){
        app->processEvents(QEventLoop::AllEvents,8);
        pumpClock.restart();
        didProcessEvents=true;
    }
    wasExporting=exporting;
    if(sessionHome)return !sessionHome->closed;
    if(window->console->needsUpdate())++s.revision;
    if(window->closed)return false;
    window->tick();
    if(!exporting || didProcessEvents)ScriptForms::pump();
    static QElapsedTimer idle;
    if(!idle.isValid() || request.frame!=s.frame || request.revision!=s.revision ||
       window->running || QApplication::mouseButtons()!=Qt::NoButton)idle.start();
    request.exporting=window->movie!=nullptr;
    request.pendingReadback=window->movie?window->movie->pendingReadback:-1;
    request.exportStop=window->movie?window->movie->stop:0;
    if(auto job=window->movie;job && !job->cuts.spans.isEmpty()){
        // The GPU readback queue predicts frame+1. Flush at every cut.
        int next=job->next+(job->pendingReadback>=0?1:0)+1;
        request.exportStop=next<job->stop && job->cuts.source(next)==s.frame+1?
            job->cuts.source(job->stop):s.frame+1;
    }
    if(window->movie && gOptions.autoLoadShotMaps)request.exportStop=window->shotLevelStop(request.exportStop);
    request.exportHold=window->helper || (window->movie && window->movie->holding());
    if(auto job=window->movie;job && job->shared()){
        // The host has filled the plan since the last pump.
        if(request.exportPlanned)job->planned=true;
        request.exportPlan=job->wantsPlan()?job->plan.data():nullptr;
        request.exportPlanFirst=job->first;request.exportPlanCount=int(job->plan.size());
        request.exportSegment=job->segmentSerial;request.exportFirst=job->first;
        request.exportEvents=job->shared()->events;
        request.exportVars=job->shared()->vars;request.exportVarsSize=sizeof(job->shared()->vars);
    }else{request.exportPlan=nullptr;request.exportSegment=0;}
    request.exportPlanned=false;
    request.stereoFlip=!window->petCamera && !window->movie && window->flipping() && !editorFrame->isMinimized();
    request.imageSequence=window->movie && window->movie->imageSequence();
    request.poster=window->movie && window->movie->isPoster();
    request.exrPasses=window->movie?window->movie->passMask():0;
    request.floatColor=window->movie && window->movie->floatColor();
    request.depth=window->movie && window->movie->depth;
    request.stereo=window->movie && window->movie->layout!=0;
    request.outputWidth=window->movie?window->movie->eyeWidth:0;
    request.outputHeight=window->movie?window->movie->outputHeight:0;
    request.refine=request.exporting || (!window->running && !window->take && idle.elapsed()>=240);
    const bool canPreview=!window->petCamera && !request.exporting && !window->running && !window->take && !window->inGame;
    int previewFrame=canPreview?window->timeline->bookmarkRenderFrame():-1;
    if(canPreview && previewFrame<0)previewFrame=window->timeline->motionRenderFrame();
    const bool previewScrub=previewFrame>=0 && request.frame!=previewFrame;
    request.frame=previewFrame>=0?previewFrame:canPreview?window->timeline->graphRenderFrame():s.frame;
    request.lightingEnabled=window->lightingEnabled();
    request.showViewTargets=window->viewTargetsAction->isChecked() && !request.exporting;
    const auto previousClip=request.edgeClip;
    const int previousGlobal=request.edgeGlobal,previousMedia=request.edgeMedia;
    const auto previousElement=request.previewElement;
    const int oldStart=request.previewStart,oldDuration=request.previewDuration,oldOffset=request.previewOffset;
    request.edgeClip=nullptr;request.previewElement=nullptr;
    edgeShotId=canPreview && previewFrame<0?window->timeline->requestEdgePreview(request):QString();
    // The viewport Shift preview runs over the whole movie (mousemoveevent.cpp
    // 195-208). Another shot's frame goes through the edge preview; a muted or
    // empty spot holds the nearest frame of the current shot.
    if(canPreview && previewFrame>=0 && previewFrame==window->timeline->viewPreview &&
       window->timeline->viewPreviewOutsideShot()){
        edgeShotId=window->timeline->requestViewShotPreview(request);
        if(edgeShotId.isEmpty())request.frame=window->timeline->viewPreviewInShot();
    }
    request.rebuildingThumbnail=false;
    if(auto id=window->requestThumbnail(request,canPreview && previewFrame<0 && request.frame==s.frame);!id.isEmpty())
        edgeShotId=id;
    if(previousClip!=request.edgeClip || previousElement!=request.previewElement){
        for(auto view:{window->viewport,window->secondary}){
            view->edgeFrame=QImage();view->update();
        }
        ++s.revision;
    }else if(request.edgeClip && (request.edgeGlobal!=previousGlobal || request.edgeMedia!=previousMedia ||
             (request.previewElement && (request.previewStart!=oldStart || request.previewDuration!=oldDuration ||
                                         request.previewOffset!=oldOffset))))
        ++s.revision;
    if(request.edgeClip)request.refine=request.stereoFlip=request.showViewTargets=false;
    // moviedoc.cpp:15560-15567: the focal plane, a focal-distance drag or the
    // Alt pivot depth plane keep the interactive view at one sample (no
    // progressive refinement or motion blur); re-render once as it engages.
    {
        static bool focalGate=false;
        const bool gate=!request.exporting && (window->viewport->showingFocalPlane() || window->secondary->showingFocalPlane());
        if(gate)request.refine=false;
        if(gate && !focalGate)++s.revision;
        focalGate=gate;
    }
    request.triggerEffectsInReverse=window->reverseEffectsAction->isChecked();
    request.scrubbing=(window->scrubRequested || previewScrub) && !window->running && !request.exporting;
    if(request.scrubbing)window->scrubClock.restart();
    window->scrubRequested=false;
    request.frustumQuery=0;
    if(window->frustumQuery){
        if(!request.edgeClip && !request.exporting && !window->running && !window->inGame && !window->take && !window->openRequested &&
           window->frustumFrame==request.frame && window->frustumShot==s.shotId){
            request.frustumQuery=window->frustumQuery;
            ++s.revision; // Force a new center sample even after a shutter pass.
        }
        window->frustumQuery=0;
    }
    // The host lays the images out for these and redraws when they change.
    request.fitViews=true;
    request.surfaces[0]=(window->petCamera?window->petCamera:window->viewport)->surface();
    request.surfaces[1]=window->petCamera?ViewSurface():window->secondary->surface();
    window->requestStill(request,canPreview && previewFrame<0 && request.frame==s.frame);
    window->shotFrameHeld=false;
    window->serviceShotLevels(request);
    if(window->shotFrameHeld)edgeShotId.clear();
    request.revision=s.revision;request.clipRevision=s.clipRevision;
    return true;
}
void QtFrustumResult(int kind,int shot,int frame,float nearZ,float farZ,const FrustumObject *objects,int count,int skipped){
    if(window)window->finishFrustumDelete(kind,shot,frame,nearZ,farZ,objects,count,skipped);
}
void QtRefreshLens(EditorRequest &request){
    // The native override pass accepts any editor-only camera pose.
    // A light can occupy either view without taking over the shared work camera.
    auto a=window->petCamera?window->petCamera:window->viewport,b=window->secondary;
    if(!request.edgeClip){a->updateLight();b->updateLight();}
    request.useWork=a->available() && a->overrideView();
    request.secondaryWork=b->available() && b->overrideView();
    request.distinctViews=!a->sameCamera(b);
    request.primaryLight=!a->lightId.isEmpty();request.secondaryLight=!b->lightId.isEmpty();
    request.showSecondary=!window->petCamera && b->isVisible();request.secondPass=false;
    request.work=a->currentPose();request.secondaryPose=b->currentPose();
    request.draftLight=-1;
    if(!window->movie && !window->petCamera && !request.edgeClip && !request.exporting && !request.rebuildingThumbnail){
        a->publishLightDraft(request);
        b->publishLightDraft(request);
    }
    if(window->movie || request.rebuildingThumbnail)request.useWork=request.showSecondary=false;
    if(request.rebuildingThumbnail)request.primaryLight=request.secondaryLight=request.secondaryWork=false;
    window->thumbnailScene=!request.edgeClip && !request.useWork && !request.stereoFlip && !request.exporting;
    request.fov=s.get(lensKey("fov",edgeShotId),-1);
    request.tone=s.get(lensKey("tone",edgeShotId),-1);
}
void QtAimWork(EditorRequest &request){
    if(window->petCamera)return;
    if(window->movie || request.rebuildingThumbnail)return;
    if(window->viewport->dragging() || window->secondary->dragging()){
        // Keep navigation independent. A transform drag may aim the work
        // view, but must not recapture the work camera parent offset.
        if(!(window->viewport->transforming() || window->secondary->transforming()) ||
           !window->autoAim->isChecked() || !window->aimAtHandle())return;
    }else window->trackWork(request);
    request.work=window->viewport->currentPose();
    request.secondaryPose=window->secondary->currentPose();
}
static QString renderChannel(int id,const QString &field){
    if(samplingPose && !edgeShotId.isEmpty())return edgeShotId+"/"+s.uid(id)+"/"+field;
    return s.flex(id,field);
}
bool QtVisible(int id){return s.edits.isEmpty() || !s.edits.contains(renderChannel(id,"@hidden"));}
float QtWeight(int id,const char *name,float v){return s.edits.isEmpty()?v:s.get(renderChannel(id,utf(name)),v);}
void QtStop(){edgeShotId.clear();resetSettingsPending=false;ScriptForms::unload();shutdownPython();delete scripts;scripts=nullptr;Transfer::buffer=Transfer::Source();ClipHistory::journal=ClipHistory::Journal();particles.clear();delete window;window=0;delete sessionHome;sessionHome=nullptr;delete editorFrame;editorFrame=nullptr;markTracks.clear();movieMarks.clear();lockEdits.clear();lockBase.clear();Biped::active.clear();Biped::savedRigs.clear();Procedures::extra.clear();clearModels();cameraGroups.clear();clearTransforms();curves.clear();flexLogs.clear();waves.clear();hasWork=false;scenePose=workPose=CameraPose{};s=Session{};consoleDocument=nullptr;consoleHistory.clear();delete app;app=0;}
#include "editor.moc"

const EditorHostApi *g_sfmHostApi = nullptr;

static void SfmRecordSoundTrampoline(const GameSoundEventView &v) {
    GameSoundEvent e;
    e.name = v.name ? v.name : "";
    e.time = v.time; e.stop = v.stop;
    e.duration = v.duration; e.delay = v.delay; e.volume = v.volume;
    for (int i = 0; i < 3; ++i) { e.origin[i] = v.origin[i]; e.direction[i] = v.direction[i]; }
    e.pitch = v.pitch; e.channel = v.channel; e.flags = v.flags; e.level = v.level;
    e.isStatic = v.isStatic; e.looping = v.looping; e.stopped = v.stopped; e.narration = v.narration;
    ::QtRecordSound(e);
}

static void SfmRecordTempTrampoline(const GameTempEventView &v) {
    GameTempEvent e;
    e.name = v.name ? v.name : "";
    e.frame = v.frame; e.modelId = v.modelId; e.fraction = v.fraction;
    if (v.fields && v.fieldCount > 0) {
        for (int i = 0; i < v.fieldCount; ++i) {
            const auto &sf = v.fields[i];
            GameTempValue dv;
            dv.kind = GameTempValue::Kind(sf.kind);
            dv.integer = sf.integer;
            dv.number = sf.number;
            dv.text = sf.text ? sf.text : "";
            for (int c = 0; c < 4; ++c) dv.color[c] = sf.color[c];
            e.fields.emplace(sf.key ? sf.key : "", std::move(dv));
        }
    }
    ::QtRecordTemp(e);
}

extern "C" __declspec(dllexport) bool SfmFrontendBind(uint32_t abiVersion, const EditorHostApi *host, EditorFrontendApi *out) {
    if (abiVersion != SFM_EDITOR_ABI_VERSION || !host || host->structSize != sizeof(EditorHostApi) || !out)
        return false;
    g_sfmHostApi = host;
    EditorFrontendApi api{};
    api.abiVersion = SFM_EDITOR_ABI_VERSION;
    api.structSize = sizeof(EditorFrontendApi);
    api.QtAimWork = &::QtAimWork;
    api.QtAnimationGroup = &::QtAnimationGroup;
    api.QtAnimationGroupStyle = &::QtAnimationGroupStyle;
    api.QtAudioReadWarning = &::QtAudioReadWarning;
    api.QtBindConsole = &::QtBindConsole;
    api.QtBindConsoleFlush = &::QtBindConsoleFlush;
    api.QtBindFields = &::QtBindFields;
    api.QtBoneGroup = &::QtBoneGroup;
    api.QtBookmarks = &::QtBookmarks;
    api.QtCacheSourceMap = &::QtCacheSourceMap;
    api.QtCameraGroup = &::QtCameraGroup;
    api.QtCameraPose = &::QtCameraPose;
    api.QtChannelTarget = &::QtChannelTarget;
    api.QtClip = &::QtClip;
    api.QtClipsReady = &::QtClipsReady;
    api.QtCloseSession = &::QtCloseSession;
    api.QtConsoleExportImage = &::QtConsoleExportImage;
    api.QtConsoleLine = &::QtConsoleLine;
    api.QtConsoleReleaseMouseCapture = &::QtConsoleReleaseMouseCapture;
    api.QtConsoleStyleSheet = &::QtConsoleStyleSheet;
    api.QtConsoleWatchFileRemove = &::QtConsoleWatchFileRemove;
    api.QtControlGroup = &::QtControlGroup;
    api.QtCurrentPath = &::QtCurrentPath;
    api.QtDrivenField = &::QtDrivenField;
    api.QtElementId = &::QtElementId;
    api.QtEndScene = &::QtEndScene;
    api.QtExportEye = &::QtExportEye;
    api.QtEyeOwner = &::QtEyeOwner;
    api.QtEyePoint = &::QtEyePoint;
    api.QtFilmOverlay = &::QtFilmOverlay;
    api.QtFinishResolved = &::QtFinishResolved;
    api.QtFlex = &::QtFlex;
    api.QtFlushSoundSampleCache = &::QtFlushSoundSampleCache;
    api.QtFrustumResult = &::QtFrustumResult;
    api.QtGameClose = &::QtGameClose;
    api.QtGameCommand = &::QtGameCommand;
    api.QtGameOpen = &::QtGameOpen;
    api.QtGamePump = &::QtGamePump;
    api.QtGameStandby = &::QtGameStandby;
    api.QtGameStartRequested = &::QtGameStartRequested;
    api.QtGameStatus = &::QtGameStatus;
    api.QtGraphBookmarks = &::QtGraphBookmarks;
    api.QtInspect = &::QtInspect;
    api.QtItem = &::QtItem;
    api.QtLight = &::QtLight;
    api.QtLightComponent = &::QtLightComponent;
    api.QtLightDriven = &::QtLightDriven;
    api.QtMapLoaded = &::QtMapLoaded;
    api.QtMapUnloaded = &::QtMapUnloaded;
    api.QtModelHost = &::QtModelHost;
    api.QtMotionDefaults = &::QtMotionDefaults;
    api.QtNarrationPath = &::QtNarrationPath;
    api.QtOpenEditable = &::QtOpenEditable;
    api.QtOpenError = &::QtOpenError;
    api.QtOriginalModel = &::QtOriginalModel;
    api.QtParticleCatalog = &::QtParticleCatalog;
    api.QtParticleData = &::QtParticleData;
    api.QtParticleFactories = &::QtParticleFactories;
    api.QtParticleInstances = &::QtParticleInstances;
    api.QtParticleKeys = &::QtParticleKeys;
    api.QtParticleTransform = &::QtParticleTransform;
    api.QtPendingSession = &::QtPendingSession;
    api.QtPresent = &::QtPresent;
    api.QtPreviewCommands = &::QtPreviewCommands;
    api.QtProgressiveSettings = &::QtProgressiveSettings;
    api.QtPump = &::QtPump;
    api.QtQueueResolved = &::QtQueueResolved;
    api.QtRecordEnd = &::QtRecordEnd;
    api.QtRecordEntity = &::QtRecordEntity;
    api.QtRecordGroup = &::QtRecordGroup;
    api.QtRecordParticle = &::QtRecordParticle;
    api.QtRecordProgress = &::QtRecordProgress;
    api.QtRecordSample = &::QtRecordSample;
    api.QtRecordSound = &SfmRecordSoundTrampoline;
    api.QtRecordTemp = &SfmRecordTempTrampoline;
    api.QtRefreshLens = &::QtRefreshLens;
    api.QtRegisterLog = &::QtRegisterLog;
    api.QtRenderCapabilities = &::QtRenderCapabilities;
    api.QtRenderError = &::QtRenderError;
    api.QtRenderStatus = &::QtRenderStatus;
    api.QtRequestedMap = &::QtRequestedMap;
    api.QtSessionMap = &::QtSessionMap;
    api.QtLoadHeartbeat = &::QtLoadHeartbeat;
    api.QtRestoreMap = &::QtRestoreMap;
    api.QtRigOwner = &::QtRigOwner;
    api.QtSampleProgress = &::QtSampleProgress;
    api.QtScaleLayer = &::QtScaleLayer;
    api.QtScaledLens = &::QtScaledLens;
    api.QtScaledLightCone = &::QtScaledLightCone;
    api.QtScene = &::QtScene;
    api.QtSceneCamera = &::QtSceneCamera;
    api.QtScriptPaths = &::QtScriptPaths;
    api.QtSessionFilm = &::QtSessionFilm;
    api.QtSessionOpenError = &::QtSessionOpenError;
    api.QtSetOwner = &::QtSetOwner;
    api.QtStart = &::QtStart;
    api.QtStartHome = &::QtStartHome;
    api.QtStartupParticles = &::QtStartupParticles;
    api.QtStereoControl = &::QtStereoControl;
    api.QtStop = &::QtStop;
    api.QtTakeMapReload = &::QtTakeMapReload;
    api.QtTakeMapUnload = &::QtTakeMapUnload;
    api.QtTimeSample = &::QtTimeSample;
    api.QtTimelineElement = &::QtTimelineElement;
    api.QtTimelineGroup = &::QtTimelineGroup;
    api.QtTimelineTrack = &::QtTimelineTrack;
    api.QtTrackHost = &::QtTrackHost;
    api.QtTransform = &::QtTransform;
    api.QtTransformLayer = &::QtTransformLayer;
    api.QtValidPresetBinary = &::QtValidPresetBinary;
    api.QtVisible = &::QtVisible;
    api.QtWave = &::QtWave;
    api.QtWeight = &::QtWeight;
    api.QtWorldHandle = &::QtWorldHandle;
    *out = api;
    return true;
}
