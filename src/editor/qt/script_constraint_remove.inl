// Rig members must be removed with the rig. Check before evaluating a
// bake as well as before removal so both commands explain the same conflict.
static QString constraintRigConflict(const dmx::Document &src,const QSet<int> &operators){
    if(operators.isEmpty())return {};
    for(const auto &rig:src.nodes)if(rig.type=="DmeRig"){
        for(int list:rig.refs("animSetList"))if(list>=0){
            for(int op:src[list].refs("elementList"))if(operators.contains(op)){
                QString name=QString::fromUtf8(rig.name.data(),int(rig.name.size()));
                int slave=src[op].ref("slave");
                int dag=slave<0?-1:src[slave].ref("target");
                if(dag<0){
                    // An IK's base slave has no target. Name its start joint.
                    slave=src[op].ref("startJoint");
                    dag=slave<0?-1:src[slave].ref("target");
                }
                QString target=dag<0?QString():QString::fromUtf8(src[dag].name.data(),int(src[dag].name.size()));
                if(target.isEmpty())target=QObject::tr("the selected transform");
                if(name.isEmpty())name=QObject::tr("an attached rig");
                return QObject::tr("The constraint on %1 belongs to %2. Open the model’s Rig menu to bake the rig’s motion or restore the original motion.").arg(target,name);
            }
        }
    }
    return {};
}

// Reconnect the base animation before removing an independent constraint.
static QString removeScriptConstraints(QByteArray &after,const QString &shotId,const QStringList &ids){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        QSet<int> owners,operators,gone,targets;
        QMap<int,int> reconnect,targetOwner;
        int shot=-1;
        for(int i=0;i<int(src.nodes.size());++i)
            if(src[i].type=="DmeFilmClip" && clipGuid(src[i].guid.data())==shotId){
                shot=i;owners.insert(i);
                for(int a:src[i].refs("animationSets"))if(a>=0)owners.insert(a);
                break;
            }
        if(owners.isEmpty())return QObject::tr("The current shot is missing.");
        for(int owner:owners)for(int op:src[owner].refs("operators"))if(op>=0 && !operators.contains(op)){
            // Retail RemoveConstraintsFromDag destroys every constraint with
            // any slave on the dag, including the IK start, mid and end
            // joints. Every slave is reconnected to its transform.
            auto &e=src[op];
            QVector<int> slaves;
            for(auto key:{"slave","startJoint","midJoint","endJoint"}){
                int slave=e.ref(key);
                if(slave>=0 && src[slave].type=="DmeConstraintSlave" && !slaves.contains(slave))slaves<<slave;
            }
            for(int slave:e.refs("twistJoints"))
                if(slave>=0 && src[slave].type=="DmeConstraintSlave" && !slaves.contains(slave))slaves<<slave;
            bool selected=false;
            for(int slave:slaves){
                int dag=src[slave].ref("target");
                if(dag>=0 && ids.contains(clipGuid(src[dag].guid.data())))selected=true;
            }
            if(!selected)continue;
            if(e.type!="DmeRigPointConstraintOperator" && e.type!="DmeRigOrientConstraintOperator" &&
               e.type!="DmeRigParentConstraintOperator" && e.type!="DmeRigAimConstraintOperator" &&
               e.type!="DmeRigIKConstraintOperator" && e.type!="DmeRigRotationConstraintOperator")
                return QObject::tr("Use the rig controls to detach the selected rig.");
            for(int slave:slaves){
                int dag=src[slave].ref("target");
                int t=dag<0?-1:src[dag].ref("transform");
                if(dag>=0 && t<0)return QObject::tr("Use the rig controls to detach the selected rig.");
                gone<<slave;
                if(t>=0)reconnect[slave]=t;
            }
            operators<<op;gone<<op;
            for(int entry:e.refs("targets"))if(entry>=0){
                if(src[entry].type!="DmeConstraintTarget")return QObject::tr("Unsupported constraint target.");
                targets<<entry;gone<<entry;targetOwner[entry]=owner;
            }
        }
        if(gone.isEmpty())return {};
        auto conflict=constraintRigConflict(src,operators);
        if(!conflict.isEmpty())return conflict;

        // Only array registrations in this shot can be detached. A shared
        // clip or set must keep its other shot's animation intact.
        QSet<int> localClips,otherClips,otherSets,otherChannels;
        for(int f=0;f<int(src.nodes.size());++f)if(src[f].type=="DmeFilmClip"){
            if(f!=shot)for(int a:src[f].refs("animationSets"))if(a>=0)otherSets<<a;
            auto &clips=f==shot?localClips:otherClips;
            for(int g:src[f].refs("trackGroups"))if(g>=0)
                for(int t:src[g].refs("tracks"))if(t>=0)
                    for(int c:src[t].refs("children"))if(c>=0 && src[c].type=="DmeChannelsClip")clips<<c;
        }
        for(int clip:otherClips)for(int ch:src[clip].refs("channels"))if(ch>=0)otherChannels<<ch;
        localClips.subtract(otherClips);
        owners.subtract(otherSets);
        QMap<int,int> groupOwners;
        for(int a=0;a<int(src.nodes.size());++a)if(src[a].type=="DmeAnimationSet"){
            QSet<int> groups;
            QList<int> todo;todo<<src[a].ref("rootControlGroup");
            while(!todo.isEmpty()){
                int g=todo.takeLast();
                if(g<0 || groups.contains(g) || src[g].type!="DmeControlGroup")continue;
                groups<<g;
                groupOwners[g]=groupOwners.value(g,a)==a?a:-1;
                for(int child:src[g].refs("children"))todo<<child;
            }
        }

        // Follow only the scalar weight path made by CreateWeightChannels
        // and CreateWeightControl. Do not follow a rig's custom driver.
        QSet<int> channels,samples;
        QMap<int,int> controlOwner;
        for(int i=0;i<int(src.nodes.size());++i){
            const auto &ch=src[i];
            if(ch.type!="DmeChannel" || !targets.contains(ch.ref("toElement")) ||
               ch.str("toAttribute")!="targetWeight")continue;
            int control=ch.ref("fromElement"),log=ch.ref("log");
            if(control==-2 || log==-2 || (control>=0 && (src[control].type!="DmElement" ||
               ch.str("fromAttribute")!="value" || src[control].ref("channel")!=i)))
                return QObject::tr("An external driver controls this constraint weight.");
            channels<<i;gone<<i;
            if(control>=0){
                controlOwner[control]=targetOwner.value(ch.ref("toElement"));
                gone<<control;
            }
            if(log<0)continue;
            if(src[log].type!="DmeFloatLog")return QObject::tr("Unsupported weight channel log.");
            samples<<log;
            for(int layer:src[log].refs("layers"))if(layer>=0 && src[layer].type=="DmeFloatLogLayer")
                samples<<layer;
            int info=src[log].ref("curveinfo");
            if(info>=0 && src[info].type=="DmeFloatCurveInfo")samples<<info;
        }
        // A log, layer or curve definition may still belong to another
        // channel. Keep every candidate reachable from a retained element.
        if(!samples.isEmpty()){
            QList<int> keep;
            for(int i=0;i<int(src.nodes.size());++i)if(!gone.contains(i) && !samples.contains(i))
                for(const auto &a:src[i].attrs)for(int ref:a.refs)if(samples.contains(ref))keep<<ref;
            while(!keep.isEmpty()){
                int i=keep.takeLast();
                if(!samples.remove(i))continue;
                for(const auto &a:src[i].attrs)for(int ref:a.refs)if(samples.contains(ref))keep<<ref;
            }
            gone.unite(samples);
        }
        DmxWriter links;links.import(src,after);
        for(int i=0;i<int(src.nodes.size());++i)if(!gone.contains(i)){
            auto &e=src[i];
            for(const auto &a:e.attrs)for(int ref:a.refs)if(gone.contains(ref)){
                if(a.kind==15){
                    if(operators.contains(ref) && owners.contains(i) && a.name=="operators")continue;
                    if(channels.contains(ref) && localClips.contains(i) && a.name=="channels")continue;
                    if(controlOwner.contains(ref) && a.name=="controls"){
                        int set=groupOwners.value(i,i);
                        // A shot-owned operator may place its slider in a
                        // local set. All its registrations must agree.
                        if(owners.contains(set) && (controlOwner[ref]==shot || controlOwner[ref]==set)){
                            controlOwner[ref]=set;continue;
                        }
                    }
                }
                if(e.type!="DmeChannel" || a.name!="toElement" || !reconnect.contains(ref) ||
                   (e.str("toAttribute")!="position" && e.str("toAttribute")!="orientation") || otherChannels.contains(i))
                    return QObject::tr("The constraint or its weight controls are still used by %1 (%2), in the %3 attribute.")
                        .arg(QString::fromUtf8(e.name.data(),int(e.name.size())),
                             QString::fromUtf8(e.type.data(),int(e.type.size())),
                             QString::fromUtf8(a.name.data(),int(a.name.size())));
                int t=reconnect[ref];
                links.replaceField(src,i,"toElement",1,word(t));
                auto mode=e.find("mode");int value=0;
                if(mode && mode->kind==2)memcpy(&value,after.constData()+mode->data,4);
                int control=e.ref("fromElement");
                if(value==1 && control>=0 && src[control].type=="DmeTransformControl"){
                    bool rot=e.str("toAttribute")=="orientation";
                    auto pose=src[t].find(rot?"orientation":"position");
                    if(pose && pose->kind==(rot?13:10))
                        links.replaceField(src,control,rot?"valueOrientation":"valuePosition",pose->kind,
                                           after.mid(int(pose->data),rot?16:12));
                }
            }
        }
        // eraseElements remaps references from its source document.
        // Reparse first so that it sees the new channel endpoints.
        auto bytes=links.encode();
        dmx::Document changed(dmx::Bytes(bytes.begin(),bytes.end()));
        DmxWriter out;out.import(changed,bytes);out.eraseElements(changed,gone);
        after=out.encode();
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
