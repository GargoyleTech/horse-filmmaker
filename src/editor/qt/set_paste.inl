namespace SetPaste {
using namespace SessionFile;

// Source arrays are local parsed views. Narrow only their reference lists.
// All scalar and log payloads still come from the untouched clipboard bytes.
static void retain(dmx::Document &src,int i,const char *key,const QSet<int> &keep){
    for(auto &a:src.nodes.at(i).attrs)if(a.name==key){
        if(a.kind!=15)throw std::runtime_error("Invalid array in the source scene.");
        std::vector<dmx::Id> items;
        for(int j:a.refs)if(keep.contains(j))items.push_back(j);
        a.refs.swap(items);a.count=a.refs.size();return;
    }
    throw std::runtime_error("Missing array in the source scene.");
}
static void extend(DmxWriter &out,const dmx::Document &src,int tf,int newTime,
                   const dmx::Document &dst,int shot,int shift){
    // Match EnsureClipExtendsThroughoutParent. A requested move changes
    // playback time, adding preroll alone leaves the existing keys in place.
    int parent=dst[shot].ref("timeFrame");
    double scale=dst.num(parent,"scale",1);
    qint64 offset=qint64(dst.num(parent,"offset")),duration=qint64(dst.num(parent,"duration"));
    double lo=(offset-50000)*scale,hi=(offset+duration+50000)*scale;
    if(!(scale>0 && duration>0 && lo>INT_MIN && hi<INT_MAX))
        throw std::runtime_error("The destination shot has unsupported timing.");
    qint64 moved=qint64(src.num(tf,"start"))+shift;
    qint64 start=qMin(moved,qRound64(lo));
    qint64 end=qMax(moved+qint64(src.num(tf,"duration")),qRound64(hi));
    qint64 media=qint64(src.num(tf,"offset"))+start-moved;
    if(start<=INT_MIN || end>=INT_MAX || end<=start || end-start>=INT_MAX ||
       media<=INT_MIN || media>=INT_MAX || media+end-start>=INT_MAX ||
       src.num(tf,"duration")<=0 || !(src.num(tf,"scale",1)>0))
        throw std::runtime_error("The pasted animation exceeds the session time limit.");
    out.setTick(src,tf,newTime,"start",int(start));
    out.setTick(src,tf,newTime,"duration",int(end-start));
    out.setTick(src,tf,newTime,"offset",int(media));
}

// The copied hierarchy already contains the parent transforms below
// the source scene. Retain its world space across different scene origins.
struct Origin {
    QVector3D position;
    QQuaternion rotation;
    Origin()=default;
    Origin(const dmx::Document &doc,int scene){
        int t=doc[scene].ref("transform");
        if(t<0)return;
        if(doc[scene].ref("overrideParent")>=0 || doc.num(t,"scale",1)!=1)
            throw std::runtime_error("A locked or scaled scene root cannot be transferred.");
        for(auto &e:doc.nodes)if(e.type=="DmeChannel" && e.ref("toElement")==t)
            throw std::runtime_error("Cannot transfer an animated scene root.");
        auto p=doc[t].find("position"),r=doc[t].find("orientation");
        if(p && p->kind==10)position=QVector3D(doc.number(*p),doc.number(*p,0,1),doc.number(*p,0,2));
        if(r && r->kind==13){
            rotation=QQuaternion(doc.number(*r,0,3),doc.number(*r),doc.number(*r,0,1),doc.number(*r,0,2));
            if(!(rotation.lengthSquared()>1.e-10f))throw std::runtime_error("Invalid scene root orientation.");
            rotation.normalize();
        }
    }
};

static QString paste(QByteArray &dest,const QString &destShot,const QByteArray &source,
                     const QString &sourceShot,const QStringList &objects,int shift,QMap<int,int> &copies,const QSet<QString> &replacing={}){
    if(objects.isEmpty())return QObject::tr("Copy at least one animation set.");
    dmx::Document src(dmx::Bytes(source.begin(),source.end())),dst(dmx::Bytes(dest.begin(),dest.end()));
    int shot=Transfer::find(src,sourceShot),target=Transfer::find(dst,destShot);
    int scene=src[shot].ref("scene"),to=dst[target].ref("scene");
    if(src[shot].type!="DmeFilmClip" || dst[target].type!="DmeFilmClip" || to<0)
        return QObject::tr("Select a destination shot with a scene.");
    int uses=0;
    for(auto &n:dst.nodes)if(n.ref("scene")==to)++uses;
    if(uses!=1)return QObject::tr("This scene belongs to multiple shots.");

    auto supported=[](dmx::View t){return t=="DmeGameModel" || t=="DmeProjectedLight" || t=="DmeGameParticleSystem" || t=="DmeCamera";};
    QSet<int> selected,sets,rigs,owned,folders,cameras,detached;
    QMap<int,int> owners;
    for(auto id:objects){
        int i=Transfer::find(src,id);
        if(!supported(src[i].type) && src[i].type!="DmeDag")return QObject::tr("Copy whole animation sets.");
        if(src[i].type=="DmeDag" && (i==scene || src[i].ref("transform")<0))
            return QObject::tr("The selected DAG needs its own scene transform.");
        if(src[i].type=="DmeCamera"){
            if(src[i].ref("transform")<0)return QObject::tr("A copied camera has no transform.");
            cameras.insert(i);
        }
        selected.insert(i);
    }
    for(int a:src[shot].refs("animationSets"))if(a>=0){
        for(auto key:{"gameModel","light","particleSystem","camera","dag"}){
            int object=src[a].ref(key);
            if(!selected.contains(object))continue;
            if(owners.contains(object) || sets.contains(a) || src[a].type!="DmeAnimationSet")
                return QObject::tr("A copied object has ambiguous animation set membership.");
            owners[object]=a;sets.insert(a);
        }
    }
    for(int i:selected)if(src[i].type=="DmeDag" && !owners.contains(i))
        return QObject::tr("A scene folder without an animation set cannot be copied as a set.");
    for(int rig:src[shot].refs("rigs"))if(rig>=0){
        int n=0;
        for(int a:src[rig].refs("animSetList"))if(a>=0 && sets.contains(src[a].ref("animationSet")))++n;
        if(!n)continue;
        if(n!=int(src[rig].refs("animSetList").size()))return QObject::tr("Copy all sets controlled by this rig together.");
        rigs.insert(rig);
    }
    auto counts=SceneTree::referenceCounts(src);
    QList<int> work;if(scene>=0)work<<scene;
    QMap<int,int> parents;
    while(!work.isEmpty()){
        int i=work.takeLast();
        for(int j:src[i].refs("children"))if(j>=0){
            if(j==scene || parents.contains(j))return QObject::tr("The source has a cyclic or shared scene hierarchy.");
            parents[j]=i;work<<j;
        }
    }
    // Some retail shots refer to a camera directly, with no DAG parent.
    // Its transform is in world space, independent of the scene root.
    for(int i:selected)if(!parents.contains(i)){
        const auto &monitors=src[shot].refs("monitorCameras");
        if(!cameras.contains(i) || (!owners.contains(i) && src[shot].ref("camera")!=i &&
           std::find(monitors.begin(),monitors.end(),i)==monitors.end()))
            return QObject::tr("A copied object is missing from its shot.");
        detached.insert(i);
    }
    for(int i:selected)work<<i;
    for(int i:sets)work<<i;
    for(int i:rigs)work<<i;
    QMap<int,int> clipLinks;
    auto collect=[&](){
        while(!work.isEmpty()){
            int i=work.takeLast();
            if(i<0 || owned.contains(i))continue;
            auto &node=src[i];auto t=node.type;
            if(i==0 || i==scene || t=="DmeFilmClip" || t=="DmeSoundClip" ||
               t=="DmeTrack" || t=="DmeTrackGroup" || t=="DmeChannelsClip" ||
               (supported(t) && !selected.contains(i)) || (t=="DmeAnimationSet" && !sets.contains(i)) ||
               (t=="DmeRig" && !rigs.contains(i)))
                throw std::runtime_error("The selected sets depend on another scene object. Copy the related sets together.");
            owned.insert(i);
            for(auto &a:node.attrs){
                if(a.name=="overrideParent" || a.name=="controlModels" ||
                   (t=="DmeChannel" && (a.name=="fromElement" || a.name=="toElement")))continue;
                for(int r:a.refs)if(r>=0){
                    // Some camera sets keep an extra direct reference to
                    // their track clip (e.g. afd_D's "stuff" attribute).
                    if(sets.contains(i) && src[r].type=="DmeChannelsClip")++clipLinks[r];
                    else work<<r;
                }
            }
        }
    };
    collect();
    // A camera with no animation set can still be driven by a lens
    // operator. Trace the input channels in this shot only.
    if(!cameras.isEmpty()){
        QMultiMap<int,int> drivers;
        for(int g:src[shot].refs("trackGroups"))if(g>=0)
            for(int t:src[g].refs("tracks"))if(t>=0 && src.num(t,"clipType")==0)
                for(int clip:src[t].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip")
                    for(int ch:src[clip].refs("channels"))if(ch>=0)
                        drivers.insert(src[ch].ref("toElement"),src[ch].ref("fromElement"));
        QList<int> queue;
        for(int cam:cameras)queue<<cam<<src[cam].ref("transform");
        QSet<int> visited;
        while(!queue.isEmpty()){
            int node=queue.takeLast();
            if(visited.contains(node))continue;
            visited.insert(node);
            for(int input:drivers.values(node))if(input>=0 && !visited.contains(input)){
                auto t=src[input].type;
                if(t=="DmElement" || t=="DmeTransformControl" || t=="DmeExpressionOperator" ||
                   t=="DmePackVector3Operator" || t=="DmePackQuaternionOperator"){
                    queue<<input;work<<input;
                }
            }
        }
        collect();
    }
    // Preserve each selected branch's transform and locks, never its
    // unselected siblings. Shared ancestors are copied only once.
    for(int i:owned)if(parents.contains(i)){
        for(int p=parents.value(i);p!=scene && !owned.contains(p);p=parents.value(p,-1)){
            if(p<0 || src[p].type!="DmeDag" || src[p].ref("shape")>=0)
                return QObject::tr("Select the parent of the copied object too.");
            folders.insert(p);
        }
    }
    const auto visible=owned|folders;
    for(int p:folders){retain(src,p,"children",visible);work<<p;}
    collect();
    for(int i:owned){
        int parent=src[i].ref("overrideParent");
        if(parent>=0 && !owned.contains(parent))return QObject::tr("A lock points outside the selection. Include its parent or unlock the control.");
        for(int r:src[i].refs("controlModels"))
            if(r>=0 && !owned.contains(r))return QObject::tr("Include the particle system's control models in the copy.");
    }

    // Some retail channels (skin, body, sequence) have no UI control,
    // while lights and rigs can be driven by additional pass channels.
    QMap<int,QVector<int>> channels;
    QSet<int> tracks,groups,times;
    for(int g:src[shot].refs("trackGroups"))if(g>=0){
        for(int t:src[g].refs("tracks"))if(t>=0 && src.num(t,"clipType")==0){
            for(int clip:src[t].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip"){
                QVector<int> members;
                for(int ch:src[clip].refs("channels"))if(ch>=0){
                    if(!owned.contains(ch) && !owned.contains(src[ch].ref("toElement")))continue;
                    int from=src[ch].ref("fromElement");
                    if(from>=0 && !owned.contains(from) && src[from].type=="DmElement" && counts[from]==1)work<<from;
                    members<<ch;work<<ch;
                }
                if(members.isEmpty())continue;
                int tf=src[clip].ref("timeFrame");
                if(tf<0 || src[tf].type!="DmeTimeFrame" || !src[clip].refs("trackGroups").empty() ||
                   counts[clip]!=1+clipLinks.value(clip) || counts[t]!=1 || counts[g]!=1)
                    return QObject::tr("Cannot paste shared or nested channel tracks.");
                channels[clip]=members;times.insert(tf);work<<tf;
                tracks.insert(t);groups.insert(g);
            }
        }
    }
    collect();
    for(int i:owned)if(src[i].type=="DmeChannel"){
        for(auto key:{"fromElement","toElement"}){
            int r=src[i].ref(key);
            if(r>=0 && !owned.contains(r))return QObject::tr("A channel connects to an unselected driver or target.");
        }
    }
    for(int i:channels.keys())owned.insert(i);
    for(int t:tracks){retain(src,t,"children",owned);owned.insert(t);}
    for(int g:groups){retain(src,g,"tracks",tracks);owned.insert(g);}
    // Unselected consumer locks and shared preset libraries stay in the
    // original. An outside driver or constraint would change the result.
    for(int i=0;i<int(src.nodes.size());++i)if(!owned.contains(i)){
        for(auto &a:src[i].attrs)for(int r:a.refs)if(owned.contains(r)){
            // A model looking at a camera consumes its transform. It
            // stays attached to the original when only the camera is copied.
            if(cameras.contains(r) && src[i].type=="DmeGameModel" &&
               a.kind==1 && a.name=="viewTargetDag")continue;
            if(cameras.contains(r) && ((src[i].type=="DmeFilmClip" &&
                (a.name=="camera" || a.name=="monitorCameras")) || (i==0 && a.name=="cameraBin")))continue;
            if((i==scene && a.name=="children") || (i==shot && (a.name=="animationSets" ||
               a.name=="trackGroups" || a.name=="operators" || a.name=="inputs" || a.name=="rigs")) ||
               a.name=="overrideParent" || a.name=="controlModels" || a.name=="presetGroups" ||
               (a.name=="particleSystemDefinition" && src[r].type=="DmeParticleSystemDefinition"))continue;
            return QObject::tr("Another element references %1 through %2. Include all related sets.")
                .arg(SceneTree::name(src[r]),QString::fromUtf8(a.name.data(),int(a.name.size())));
        }
    }

    QSet<QString> used;
    if(dst[target].ref("camera")>=0)used.insert(SceneTree::name(dst[dst[target].ref("camera")]).toLower());
    for(int cam:dst[target].refs("monitorCameras"))if(cam>=0)used.insert(SceneTree::name(dst[cam]).toLower());
    for(int a:dst[target].refs("animationSets"))if(a>=0)used.insert(SceneTree::name(dst[a]).toLower());
    QSet<int> seen;work<<to;
    while(!work.isEmpty()){
        int i=work.takeLast();if(i<0 || seen.contains(i))continue;
        seen.insert(i);used.insert(SceneTree::name(dst[i]).toLower());
        for(int j:dst[i].refs("children"))work<<j;
    }
    QMap<int,QByteArray> labels;
    QMap<QString,QByteArray> renamed;
    for(auto id:objects){
        int i=Transfer::find(src,id);
        if(labels.contains(i))continue;
        int a=owners.value(i,-1);
        QString base=SceneTree::name(src[a<0?i:a]);
        if(base.isEmpty())base="set";
        QString name=replacing.contains(base)?base:ClipPaste::distinctName(base,used);
        used.insert(name.toLower());
        labels[i]=name.toUtf8();renamed[base]=labels[i];
        if(a>=0)labels[a]=labels[i];
    }
    for(int i:owned)if(channels.contains(i) || folders.contains(i) || src[i].type=="DmeRigAnimSetElements"){
        QString old=SceneTree::name(src[i]);
        if(renamed.contains(old))labels[i]=renamed.value(old);
    }
    DmxWriter out;out.import(dst,dest);
    auto remap=copyElements(out,src,source,owned,labels,channels);
    for(int tf:times)extend(out,src,tf,remap.value(tf),dst,target,shift);
    auto attach=[&](int original,int destination,const char *key){
        QVector<int> entries;
        for(int i:src[original].refs(key))if(owned.contains(i))entries<<remap.value(i);
        // Bare cameras remain available through scene traversal. Avoid an
        // empty set that would block Create Animation Set after a paste.
        if(!entries.isEmpty())out.appendRefs(dst,destination,key,entries);
    };
    QVector<int> roots,branch,standalone;
    if(scene>=0)for(int r:src[scene].refs("children"))if(owned.contains(r))branch<<remap.value(r);
    for(int r:detached)standalone<<remap.value(r);
    Origin into(dst,to);
    QQuaternion inverse=into.rotation.conjugated();
    auto place=[&](const QVector<int> &entries,const Origin &from){
        auto pos=inverse.rotatedVector(from.position-into.position);
        auto rot=(inverse*from.rotation).normalized();
        if(pos.lengthSquared()<=1.e-10f && rot.vector().lengthSquared()<=1.e-12f){roots+=entries;return;}
        int parent=out.add("DmeDag","Pasted Sets"),tf=out.add("DmeTransform","unnamed");
        out.set(tf,"position",10,real(pos.x())+real(pos.y())+real(pos.z()));
        out.set(tf,"orientation",13,real(rot.x())+real(rot.y())+real(rot.z())+real(rot.scalar()));
        out.set(parent,"children",15,indexList(entries));out.set(parent,"shape",1,word(-1));
        out.set(parent,"transform",1,word(tf));out.set(parent,"visible",4,flag(true));
        roots<<parent;
    };
    if(!branch.isEmpty())place(branch,Origin(src,scene));
    if(!standalone.isEmpty())place(standalone,Origin());
    if(roots.isEmpty())return QObject::tr("The selected sets have no scene roots.");
    out.appendRefs(dst,to,"children",roots);
    for(auto key:{"animationSets","rigs","trackGroups","operators","inputs"})attach(shot,target,key);
    auto result=out.encode();
    dest.swap(result);copies.swap(remap);
    return {};
}
}

static QString pasteSetData(QByteArray &dest,const QString &destShot,const QByteArray &source,
                            const QString &sourceShot,const QStringList &objects,int shift,QMap<int,int> &copies){
    try{return SetPaste::paste(dest,destShot,source,sourceShot,objects,shift,copies);}
    catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
