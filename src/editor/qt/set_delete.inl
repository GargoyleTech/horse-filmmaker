// The Animation Set Editor identifies rows by the scene target's GUID.
// Recorded lights and particles can have channels but no animation set.
namespace SetDelete {
using namespace SessionFile;
static QString id(const dmx::Element &e){return clipGuid(e.guid.data());}
static bool target(const dmx::Element &e){
    return e.type=="DmeGameModel" || e.type=="DmeProjectedLight" || e.type=="DmeGameParticleSystem" || e.type=="DmeCamera";
}
static QString removeGraph(QByteArray &bytes,const QString &shotId,const QString &setId,bool &removedActive){
    dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
    if(auto a=src[0].find(overlayName))if(a->kind!=6 || !src.binary(*a).empty())
        return QObject::tr("Cannot update the session's shot settings.");
    int shot=-1,object=-1,set=-1,n=int(src.nodes.size());
    QVector<int> refs(n,0),placements(n,0);
    for(int i=0;i<n;++i){
        const auto &e=src[i];
        if(e.type=="DmeFilmClip" && id(e)==shotId)shot=i;
        if((target(e) || e.type=="DmeDag") && id(e)==setId)object=i;
        for(auto &a:e.attrs)for(int j:a.refs)if(j>=0){
            ++refs[j];
            if(a.name=="scene" || a.name=="children")++placements[j];
        }
    }
    if(shot<0 || object<0)return QObject::tr("Select a model, light, camera or particle system in this shot.");
    for(int a:src[shot].refs("animationSets"))if(a>=0){
        for(auto key:{"gameModel","light","particleSystem","camera","dag"})if(src[a].ref(key)==object){
            if(set>=0 || src[a].type!="DmeAnimationSet")return QObject::tr("Multiple sets use this scene object.");
            set=a;
        }
    }
    if(src[object].type=="DmeDag"){
        if(set<0 || object==src[shot].ref("scene"))
            return QObject::tr("Select a DAG with its own animation set.");
        for(int child:src[object].refs("children"))if(child>=0)
            return QObject::tr("Move or remove the child objects before deleting their DAG animation set.");
    }
    // Locate the single parent in this shot, including user-created groups.
    bool camera=src[object].type=="DmeCamera";
    int selected=src[shot].ref("camera");
    removedActive=camera && selected==object;
    auto usable=[&](int j){
        if(j<0 || j==object || src[j].type!="DmeCamera")return false;
        int tf=src[j].ref("transform");
        return tf>=0 && src[tf].type=="DmeTransform";
    };
    int fallback=usable(selected)?selected:-1;
    int scene=src[shot].ref("scene"),parent=-1;
    QMap<int,int> ancestors;
    QList<int> work;work<<scene;
    while(!work.isEmpty()){
        int p=work.takeLast();
        if(p<0)continue;
        for(int j:src[p].refs("children")){
            if(camera && fallback<0 && usable(j))fallback=j;
            if(j==object){
                if(parent>=0)return QObject::tr("This object has multiple scene parents.");
                parent=p;
            }else if(j>=0 && j!=scene && (src[j].type=="DmeDag" || target(src[j])) && !ancestors.contains(j)){
                ancestors.insert(j,p);work<<j;
            }
        }
    }
    // A recorded default camera sometimes belongs directly to the shot,
    // without a scene parent or an animation set. Historical camera-stack
    // snapshots are not playable alternatives to the shot camera.
    if(camera){
        // Switching away from a parentless default camera can remove its
        // only shot reference in the materialized snapshot. Its stable ID
        // still belongs to this shot, unless an earlier delete removed it.
        auto g=cameraGroups.constFind(shotId);
        QString base=g==cameraGroups.constEnd()?QString():g->base;
        const auto &monitors=src[shot].refs("monitorCameras");
        if(parent<0 && !removedActive && set<0 && base!=setId && !ClipDelete::contains(monitors,object))
            return QObject::tr("The selected camera is outside the shot.");
        if(fallback<0 && !base.isEmpty())for(int i=0;i<n;++i)
            if(usable(i) && id(src[i])==base){fallback=i;break;}
        if(fallback<0)for(int a:src[shot].refs("animationSets"))if(a>=0 && usable(src[a].ref("camera"))){
            fallback=src[a].ref("camera");break;
        }
        if(fallback<0)for(int i:monitors)if(usable(i)){fallback=i;break;}
        if(fallback<0)return QObject::tr("Keep at least one camera in the shot.");
    }else if(parent<0)return QObject::tr("The selected object is outside the shot scene.");
    if(removedActive){
        // eraseElements rewrites every reference using this parsed table.
        // Redirect the single camera edge before compacting the indices.
        for(auto &a:src.nodes[shot].attrs)if(a.name=="camera" && a.kind==1 && a.refs.size()==1)
            a.refs[0]=fallback;
    }
    for(int p=parent;p>=0;p=ancestors.value(p,-1))
        if(placements[p]!=1)return QObject::tr("This scene group is shared. Separate it before deleting the set.");

    // Follow owned state, never the far end of a lock, channel or model input.
    // Channels targeting bones, flex operators and particle gates may exist
    // only on the track. Include them even if the set has no control for them.
    QSet<int> owned,required;
    auto gather=[&](){
        while(!work.isEmpty()){
            int i=work.takeLast();if(i<0 || owned.contains(i))continue;
            const auto &e=src[i];
            if(i==0 || (target(e) && i!=object) || (e.type=="DmeAnimationSet" && i!=set) ||
               e.type=="DmeFilmClip" || e.type=="DmeTrack" ||
               e.type=="DmeTrackGroup" || e.type=="DmeChannelsClip" || e.type=="DmeSoundClip")
                throw std::runtime_error("This set has dependencies on other scene objects.");
            if(e.type.find("Rig")!=dmx::View::npos || e.type.find("Constraint")!=dmx::View::npos)
                throw std::runtime_error("Detach the rig or constraint before deleting this set.");
            owned.insert(i);
            if(i==object || i==set || e.type=="DmeChannel" || e.type=="DmeDag" ||
               e.type=="DmeTransform" || e.type=="DmeTransformControl" ||
               e.type=="DmeGlobalFlexControllerOperator")required.insert(i);
            for(const auto &a:e.attrs){
                if(a.name=="overrideParent" || a.name=="controlModels" ||
                   (e.type=="DmeChannel" && (a.name=="fromElement" || a.name=="toElement")))continue;
                for(int j:a.refs)if(j>=0)work<<j;
            }
        }
    };
    work<<object<<set;gather();
    for(int i=0;i<n;++i)if(src[i].type=="DmeChannel" && owned.contains(src[i].ref("toElement")))work<<i;
    gather();
    for(int i:owned)if(src[i].type=="DmeChannel"){
        for(const char *key:{"fromElement","toElement"}){
            int j=src[i].ref(key);
            if(j>=0 && !owned.contains(j))return QObject::tr("A channel connects this set to another object.");
        }
    }

    // Filter individual channels in mixed recordings. Entirely private
    // channel clips can also be removed, leaving their reusable tracks.
    QSet<int> partial,trackParents;
    for(int group:src[shot].refs("trackGroups"))if(group>=0)
        for(int track:src[group].refs("tracks"))if(track>=0)
            for(int clip:src[track].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip"){
                const auto &channels=src[clip].refs("channels");
                int count=0;for(int ch:channels)if(owned.contains(ch))++count;
                if(!count)continue;
                if(refs[group]!=1 || refs[track]!=1 || refs[clip]!=1)
                    return QObject::tr("An animation track is shared with another clip.");
                if(count!=int(channels.size()) || !src[clip].refs("trackGroups").empty()){
                    partial.insert(clip);continue;
                }
                owned.insert(clip);trackParents.insert(track);
                int tf=src[clip].ref("timeFrame");
                if(tf>=0 && refs[tf]==1)owned.insert(tf);
            }

    // Only these array edges may be removed. Rescue shared resources
    // transitively, including presets, materials and embedded definitions.
    for(int i=0;i<n;++i)if(!owned.contains(i)){
        for(const auto &a:src[i].attrs)for(int r:a.refs)if(owned.contains(r)){
            if(a.kind==15 && (
               (i==shot && a.name=="animationSets" && r==set) ||
               (camera && i==shot && a.name=="monitorCameras" && r==object) ||
               (i==parent && a.name=="children" && r==object) ||
               (partial.contains(i) && a.name=="channels" && src[r].type=="DmeChannel") ||
               (trackParents.contains(i) && a.name=="children" && src[r].type=="DmeChannelsClip")))continue;
            work<<r;
        }
    }
    while(!work.isEmpty()){
        int i=work.takeLast();
        if(!owned.remove(i))continue;
        if(required.contains(i))return QObject::tr("Another object depends on this set. Remove its locks or shared controls first.");
        for(auto &a:src[i].attrs)for(int j:a.refs)if(owned.contains(j))work<<j;
    }
    DmxWriter out;out.import(src,bytes);
    if(camera){
        const auto &monitors=src[shot].refs("monitorCameras");
        int index=int(src.num(shot,"activeMonitor",-1));
        if(index>=0 && index<int(monitors.size())){
            int next=monitors[index]==object?-1:index-int(std::count(monitors.begin(),monitors.begin()+index,object));
            if(next!=index)out.replaceField(src,shot,"activeMonitor",2,word(next));
        }
    }
    out.eraseElements(src,owned);
    bytes=out.encode();
    return {};
}
}

// During serial deletion the editor's camera groups still describe the
// pre-edit shot. Let encodeOverrides resolve active lens keys from the
// new DMX, just as it does when importing a shot from another session.
namespace SetDelete {
struct SnapshotCameras {
    decltype(cameraGroups) saved;
    SnapshotCameras(){saved.swap(cameraGroups);}
    ~SnapshotCameras(){saved.swap(cameraGroups);}
};
}
static QString deleteSetData(QByteArray &data,const QString &shotId,const QString &setId){
    using namespace SessionFile;
    try{
        Loaded view;view.data=data;
        bool overrides=view.restore();
        if(!overrides && view.data!=data)return QObject::tr("The saved shot settings are stale.");
        bool removedActive=false;
        QString error=SetDelete::removeGraph(view.data,shotId,setId,removedActive);
        if(!error.isEmpty())return error;
        if(overrides){
            ClipDelete::OverrideScope saved;
            SetDelete::SnapshotCameras cameras;
            s.edits=view.overrides;s.playIn=view.first;s.playEnd=view.end;
            // Compact keys refer to the active camera in the input snapshot.
            // Keep the replacement's own explicit lens keys. The writer
            // promotes them to compact keys in the output snapshot.
            if(removedActive){
                s.edits.remove(shotId+"/fov");
                s.edits.remove(shotId+"/tone");
            }
            QString prefix=shotId+"/"+setId+"/";
            auto it=s.edits.lowerBound(prefix);
            while(it!=s.edits.end() && it.key().startsWith(prefix))it=s.edits.erase(it);
            int editorOnly=0;
            error=encodeOverrides(view.data,editorOnly,{});
            if(!error.isEmpty())return error;
        }
        QString map;error=validate(view.data,map);
        if(!error.isEmpty())return error;
        data.swap(view.data);return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
