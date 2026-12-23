// Both rig baking and DAG edits produce shot-media ticks. Convert them to
// each channel's own clock and preserve animation beyond the shot boundaries.
static QString writeScriptKeys(SessionFile::DmxWriter &doc,const dmx::Document &src,const QByteArray &data,
                               const QMap<int,int> &layerUsers,int channel,int clip,bool rotation,
                               QVector<PoseKey> &keys,const QByteArray &label,bool overlay=false){
    using namespace SessionFile;
    int tf=src[clip].ref("timeFrame"),log=src[channel].ref("log");
    if(tf<0 || keys.isEmpty())return QObject::tr("Missing channel timing or sampled animation.");
    double start=src.num(tf,"start"),duration=src.num(tf,"duration"),offset=src.num(tf,"offset");
    float scale=float(src.num(tf,"scale",1));
    if(!(scale>0 && start<=keys.first().tick && start+duration>keys.last().tick))
        return QObject::tr("A destination clip does not cover the shot.");
    int count=0;
    for(auto &k:keys){
        double local=std::floor(float(k.tick-start+offset)*scale+.5f);
        if(!(local>INT_MIN && local<INT_MAX))return QObject::tr("Baked key time out of range.");
        k.tick=int(local);
        if(count && k.tick<=keys[count-1].tick){
            for(int j=0;j<(rotation?4:3);++j)
                if(qAbs(k.v[j]-keys[count-1].v[j])>1e-5f)return QObject::tr("Channel time scale would merge different poses.");
            continue;
        }
        keys[count++]=k;
    }
    keys.resize(count);
    QByteArray times=word(count),values=word(count);
    for(const auto &k:keys){
        times+=word(k.tick);
        values.append((const char*)k.v,rotation?16:12);
    }
    const auto &layers=src[log].refs("layers");
    const bool curved=src[log].ref("curveinfo")>=0;
    int layer=!overlay && !curved && layers.size()==1?layers[0]:-1;
    if(layer>=0){
        auto old=src[layer].find("times");
        if(!old || old->kind!=21 || layerUsers.value(layer)!=1)layer=-1;
        else if(old->count){
            int first,last;
            memcpy(&first,data.constData()+old->data,4);
            memcpy(&last,data.constData()+old->data+4*(old->count-1),4);
            if(first<keys.first().tick || last>keys.last().tick)layer=-1;
        }
    }
    // Preserve pre-roll, post-roll and existing layered data under
    // a finite new layer when the old keys extend beyond this shot.
    bool extra=layer<0;
    if(extra){
        layer=doc.add(rotation?"DmeQuaternionLogLayer":"DmeVector3LogLayer",label);
        doc.appendRefs(src,log,"layers",QVector<int>()<<layer);
    }
    auto set=[&](const char *field,int kind,const QByteArray &bytes){
        if(extra)doc.set(layer,field,kind,bytes);
        else doc.replaceField(src,layer,field,kind,bytes);
    };
    set("times",21,times);set("values",rotation?27:24,values);
    // Force linear segments on sampled layers so the log's default spline
    // cannot overshoot. Preserve all authored curve words underneath.
    QByteArray words=word(curved?count:0);
    if(curved)for(int j=0;j<count;++j)words+=word(0x0606);
    set("curvetypes",16,words);set("compressed",6,word(0));
    if(!extra && src[layer].find("segmentInterpolation"))set("segmentInterpolation",18,word(0));
    return {};
}

// Resolve original channels while the slave bindings still exist. Only
// constraints in this rig contribute outputs. The rest of the shot survives
// the same detach transaction, including keys outside a trimmed shot.
static QString bakeScriptMotion(QByteArray &data,const QString &shotId,const QString &rigId,void *liveShot,
                                const QStringList &selected={},const int *edge=nullptr){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        int shot=-1,rig=-1;
        QMap<int,int> logUsers,layerUsers;
        for(int i=0;i<int(src.nodes.size());++i){
            auto &e=src[i];
            if(e.type=="DmeFilmClip" && clipGuid(e.guid.data())==shotId)shot=i;
            if(e.type=="DmeRig" && clipGuid(e.guid.data())==rigId)rig=i;
            if(e.type=="DmeChannel")++logUsers[e.ref("log")];
            if(e.type=="DmeVector3Log" || e.type=="DmeQuaternionLog")
                for(int layer:e.refs("layers"))++layerUsers[layer];
        }
        if(shot<0 || (rig<0 && selected.isEmpty()) || !liveShot)return QObject::tr("The rig or shot is no longer available.");
        QSet<int> owned;
        if(selected.isEmpty()){
            for(int link:src[rig].refs("animSetList"))if(link>=0)
                for(int i:src[link].refs("elementList"))if(i>=0)owned<<i;
        }else{
            auto collect=[&](int owner){
                for(int op:src[owner].refs("operators"))if(op>=0){
                    int slave=src[op].ref("slave");
                    if(slave<0 || src[slave].type!="DmeConstraintSlave")continue;
                    int dag=src[slave].ref("target");
                    if(dag>=0 && selected.contains(clipGuid(src[dag].guid.data())))owned<<op;
                }
            };
            collect(shot);
            for(int set:src[shot].refs("animationSets"))if(set>=0)collect(set);
            auto conflict=constraintRigConflict(src,owned);
            if(!conflict.isEmpty())return conflict;
        }
        struct Destination {int dag,slave,channel=-1,clip=-1;bool rotation;};
        QVector<Destination> targets;
        QMap<QPair<int,bool>,int> indices;
        for(int op:owned){
            auto &e=src[op];
            auto bind=[&](const char *field,bool rotation){
                int slave=e.ref(field);
                if(slave<0)return;
                int dag=src[slave].ref("target");
                if(dag<0 || owned.contains(dag))return;
                auto key=qMakePair(slave,rotation);
                if(indices.contains(key))return;
                indices[key]=targets.size();
                targets<<Destination{dag,slave,-1,-1,rotation};
            };
            if(e.type=="DmeRigIKConstraintOperator"){
                bind("startJoint",true);bind("midJoint",true);
            }else if(e.type=="DmeRigParentConstraintOperator"){
                bind("slave",false);bind("slave",true);
            }else if(e.type=="DmeRigPointConstraintOperator")bind("slave",false);
            else if(e.type=="DmeRigOrientConstraintOperator" || e.type=="DmeRigAimConstraintOperator" ||
                    e.type=="DmeRigRotationConstraintOperator")bind("slave",true);
            else if(e.type.find("ConstraintOperator")!=dmx::View::npos)return QObject::tr("This rig has an unsupported constraint.");
        }
        if(targets.isEmpty())return QObject::tr("This rig has no driven animation to bake.");
        for(int group:src[shot].refs("trackGroups"))if(group>=0 && !src.num(group,"mute"))
            for(int track:src[group].refs("tracks"))if(track>=0 && !src.num(track,"mute"))
                for(int clip:src[track].refs("children"))if(clip>=0 && src[clip].type=="DmeChannelsClip" && !src.num(clip,"mute"))
                    for(int channel:src[clip].refs("channels"))if(channel>=0 && !owned.contains(channel)){
                        const auto &c=src[channel];auto attr=c.str("toAttribute");
                        if(attr!="position" && attr!="orientation")continue;
                        int slot=indices.value(qMakePair(c.ref("toElement"),attr=="orientation"),-1);
                        if(slot<0)continue;
                        auto &target=targets[slot];
                        if(target.channel>=0)return QObject::tr("Overlapping channels drive a rigged component.");
                        int mode=0;auto a=c.find("mode");
                        if(a && a->kind==2)memcpy(&mode,data.constData()+a->data,4);
                        if(mode!=3)return QObject::tr("The original animation channel must be in playback mode.");
                        target.channel=channel;target.clip=clip;
                    }
        QVector<ScriptBakeOutput> outputs;
        for(auto &target:targets){
            auto &node=src[target.dag];void *dag=scriptDag(clipGuid(node.guid.data()));
            if(!dag || target.channel<0)return QObject::tr("Missing an original %1 channel for %2.")
                .arg(target.rotation?"orientation":"position").arg(QString::fromUtf8(node.name.data(),int(node.name.size())));
            int log=src[target.channel].ref("log");
            if(log<0 || logUsers.value(log)!=1 || src[log].type!=(target.rotation?"DmeQuaternionLog":"DmeVector3Log") ||
               src[log].ref("curveinfo")==-2)return QObject::tr("Baking needs independent position and rotation logs with local interpolation data.");
            outputs<<ScriptBakeOutput{dag,target.rotation,edge?src[target.slave].guid.data():nullptr};
        }
        QVector<int> extra;
        if(edge){
            extra=falloffTicks(edge);
            for(int j=0;j<4;++j)extra<<edge[j];
        }
        struct Results {
            QVector<QVector<PoseKey>> keys;
            const int *edge;
            const QVector<ScriptBakeOutput> &outputs;
        };
        Results results{QVector<QVector<PoseKey>>(targets.size()),edge,outputs};
        if(!QtScriptBakeMotion(s.film,liveShot,s.fps,s.frame,outputs.constData(),outputs.size(),
                &results,[](void *ctx,int i,const PoseKey &k,const PoseKey &base){
                    auto &r=*static_cast<Results*>(ctx);
                    PoseKey pose=k;
                    if(r.edge){
                        if(k.tick<r.edge[0] || k.tick>r.edge[3])return;
                        float weight=motionWeight(k.tick,r.edge);
                        if(r.outputs[i].rotation){
                            auto q=QQuaternion::slerp(TransformGraph::rotation(base),TransformGraph::rotation(k),weight).normalized();
                            if(!r.keys[i].isEmpty() && QQuaternion::dotProduct(q,TransformGraph::rotation(r.keys[i].last()))<0)q=-q;
                            TransformGraph::store(pose,q);
                        }else for(int j=0;j<3;++j)pose.v[j]=base.v[j]+weight*(k.v[j]-base.v[j]);
                    }
                    r.keys[i]<<pose;
                },extra.constData(),int(extra.size()),edge))
            return edge?QObject::tr("Cannot evaluate the constraints over this selection. Check that the driving clips cover the selected interval."):
                QObject::tr("Cannot evaluate the rig over the shot. Check the channel timing and rig inputs.");
        DmxWriter doc;doc.import(src,data);
        for(int i=0;i<targets.size();++i){
            auto &target=targets[i];auto &keys=results.keys[i];
            if(keys.isEmpty())return QObject::tr("The time selection does not intersect this shot.");
            auto error=writeScriptKeys(doc,src,data,layerUsers,target.channel,target.clip,target.rotation,keys,selected.isEmpty()?"Baked rig motion":"Baked constraint motion",edge!=nullptr);
            if(!error.isEmpty())return error;
        }
        data=doc.encode();return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
