// Resolve only the DAGs named by this script against the live graph. The
// serialized shot is the authority for ownership, bone links and destinations.
static QString writeScriptMotion(QByteArray &data,const QString &shotId,void *liveShot){
    using namespace SessionFile;
    if(motionOps.isEmpty())return {};
    if(!liveShot)return QObject::tr("The current shot is missing.");
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int shot=-1;
        QMap<int,int> logUsers,layerUsers,transformUsers;
        QSet<int> bones;
        QVector<int> films;
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &e=src[i];
            if(e.type=="DmeFilmClip"){
                films<<i;
                if(clipGuid(e.guid.data())==shotId)shot=i;
            }
            if(e.type=="DmeChannel")++logUsers[e.ref("log")];
            if(e.type=="DmeVector3Log" || e.type=="DmeQuaternionLog")
                for(int layer:e.refs("layers"))++layerUsers[layer];
            if(e.type=="DmeGameModel")for(int bone:e.refs("bones"))if(bone>=0)bones<<bone;
            int transform=e.ref("transform");
            if(transform>=0)++transformUsers[transform];
        }
        int scene=shot<0?-1:src[shot].ref("scene");
        if(scene<0)return QObject::tr("The current shot needs a scene.");
        QMap<QString,int> ids;
        QMap<int,int> original;
        QSet<int> inShot,elsewhere;
        auto collect=[&](int film,QSet<int> &visited){
            QVector<int> todo;
            todo<<src[film].ref("scene")<<src[film].ref("camera");
            for(int set:src[film].refs("animationSets"))if(set>=0)
                for(auto field:{"gameModel","light","camera","particleSystem","dag"})todo<<src[set].ref(field);
            while(!todo.isEmpty()){
                int dag=todo.last();todo.pop_back();
                if(dag<0 || visited.contains(dag))continue;
                visited<<dag;
                int t=src[dag].ref("transform");
                if(film==shot && t>=0 && src[t].type=="DmeTransform")ids[clipGuid(src[dag].guid.data())]=dag;
                for(int child:src[dag].refs("children"))if(child>=0){
                    if(film==shot)original[child]=original.contains(child)?-2:dag;
                    todo<<child;
                }
            }
        };
        collect(shot,inShot);
        for(int film:films)if(film!=shot)collect(film,elsewhere);
        QMap<void*,int> resolved;
        auto resolve=[&](void *ptr){
            if(resolved.contains(ptr))return resolved.value(ptr);
            FieldData field{};
            if(!ptr || !QtScriptDagElement(s.film,ptr,field) || !field.id)return -1;
            QString id=clipGuid(field.id);
            int dag=ids.value(id,-1);
            if(dag<0 || elsewhere.contains(dag) || scriptDag(id)!=ptr)return -1;
            resolved[ptr]=dag;
            return dag;
        };

        // Preserve child order when the script temporarily parks bones at
        // world and subsequently returns them to their original parent.
        QMap<int,int> parent=original;
        QList<int> moved;
        for(const auto &op:motionOps){
            int dag=resolve(op.dag);
            if(dag<0 || dag==scene || transformUsers.value(src[dag].ref("transform"))!=1)
                return QObject::tr("Choose unshared transforms in the active shot.");
            int ref=op.reference?resolve(op.reference):scene;
            if(ref<0)return QObject::tr("The reference DAG is outside this shot or shared with another shot.");
            if(op.kind!=2)continue;
            if(parent.value(dag,-1)==-2 || elsewhere.contains(ref))
                return QObject::tr("The requested parent or child is shared.");
            int depth=0;
            for(int p=ref;p>=0;p=parent.value(p,-1))
                if(p==dag || ++depth>=256)return QObject::tr("The requested parent would create a cycle or an excessively deep hierarchy.");
            parent[dag]=ref;
            moved.removeAll(dag);moved<<dag;
        }
        QSet<int> changed;
        for(int dag:moved){
            int from=original.value(dag,-1),to=parent.value(dag);
            if(from==to)continue;
            if(bones.contains(src[dag].ref("transform")) || bones.contains(dag) || src[dag].type=="DmeJoint")
                return QObject::tr("A script cannot permanently change a model bone's parent.");
            if(from>=0)changed<<from;
            changed<<to;
        }
        DmxWriter doc;doc.import(src,data);
        for(int dag:changed){
            if(elsewhere.contains(dag))return QObject::tr("Another shot shares a modified parent.");
            QByteArray items;
            for(int child:src[dag].refs("children"))
                if(child<0 || !moved.contains(child) || parent.value(child,-1)==dag)items+=word(child);
            for(int child:moved)if(parent.value(child)==dag && original.value(child,-1)!=dag)items+=word(child);
            doc.replaceField(src,dag,"children",15,word(items.size()/4)+items);
        }

        struct Samples {QVector<PoseKey> part[2];};
        using Results=QMap<void*,Samples>;
        Results results;
        if(!QtScriptMotion(s.film,liveShot,s.fps,s.frame,motionOps.constData(),motionOps.size(),
                &results,[](void *ctx,void *dag,int part,const PoseKey &key){(*static_cast<Results*>(ctx))[dag].part[part]<<key;}))
            return QObject::tr("Cannot sample this motion. Check for locks, constraints, animated scale or layered transform channels.");

        // Static components need no channel unless the solved values vary.
        // Never replace a muted or foreign driver with a static transform.
        QMap<int,int> active;
        for(int group:src[shot].refs("trackGroups"))if(group>=0 && !src.num(group,"mute"))
            for(int track:src[group].refs("tracks"))if(track>=0 && !src.num(track,"mute"))
                for(int clip:src[track].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip" && !src.num(clip,"mute"))
                    for(int channel:src[clip].refs("channels"))if(channel>=0)
                        active[channel]=active.contains(channel)?-1:clip;
        QMap<QPair<int,int>,int> channels;
        for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeChannel"){
            auto field=src[i].str("toAttribute");
            if(field!="position" && field!="orientation")continue;
            auto key=qMakePair(src[i].ref("toElement"),field=="position"?0:1);
            channels[key]=channels.contains(key)?-2:i;
        }
        for(auto it=results.begin();it!=results.end();++it){
            int dag=resolved.value(it.key(),-1);
            if(dag<0)return QObject::tr("A motion destination is no longer available.");
            int t=src[dag].ref("transform");
            for(int part=0;part<2;++part){
                auto &keys=it.value().part[part];
                if(keys.isEmpty())continue;
                int channel=channels.value(qMakePair(t,part),-1);
                if(channel==-1){
                    const auto &first=keys.first();
                    for(const auto &k:keys)for(int j=0;j<(part?4:3);++j)
                        if(qAbs(k.v[j]-first.v[j])>1e-5f)return QObject::tr("Create an animation set for the moving child before editing its motion.");
                    doc.replaceField(src,t,part?"orientation":"position",part?13:10,QByteArray((const char*)first.v,part?16:12));
                    continue;
                }
                int clip=active.value(channel,-1);
                if(clip<0)return QObject::tr("A destination channel is muted, shared or outside this shot.");
                int log=src[channel].ref("log");
                if(src.num(channel,"mode")!=3 || log<0 || logUsers.value(log)!=1 ||
                   src[log].type!=(part?"DmeQuaternionLog":"DmeVector3Log") || src[log].ref("curveinfo")>=0)
                    return QObject::tr("Motion editing needs independent linear transform logs in playback mode.");
                auto error=writeScriptKeys(doc,src,data,layerUsers,channel,clip,part!=0,keys,"Script motion");
                if(!error.isEmpty())return error;
            }
        }
        data=doc.encode();return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
