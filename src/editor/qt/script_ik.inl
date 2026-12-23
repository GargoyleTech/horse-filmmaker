// The script selected goal, start and end. Resolve their original GUIDs and
// the inferred mid joint after committing handle creation and parent changes.
static QString writeScriptIK(QByteArray &after,const ScriptConstraint &spec){
    using namespace SessionFile;
    if(spec.dags.size()!=4 || spec.offsets.size()!=29)return QObject::tr("Incomplete IK chain.");
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        QMap<QString,int> ids;
        for(int i=0;i<int(src.nodes.size());++i)ids[clipGuid(src[i].guid.data())]=i;
        int shot=ids.value(spec.shot,-1);
        if(shot<0 || src[shot].type!="DmeFilmClip")return QObject::tr("Missing IK shot.");

        int goal=ids.value(spec.dags[0],-1),pole=ids.value(spec.upSpace,-1);
        int bones[]={ids.value(spec.dags[3],-1),ids.value(spec.dags[2],-1),ids.value(spec.dags[1],-1)};
        QSet<int> scene,ops;
        QVector<int> todo;
        QMap<int,QVector<int>> inputs;
        todo<<src[shot].ref("scene")<<src[shot].ref("camera");
        auto collect=[&](int i){
            for(int op:src[i].refs("operators"))if(op>=0)ops<<op;
        };
        collect(shot);
        int active=-1;
        for(int a:src[shot].refs("animationSets"))if(a>=0){
            if(a==ids.value(spec.active,-1))active=a;
            collect(a);
            for(auto key:{"gameModel","light","camera","particleSystem","dag"})todo<<src[a].ref(key);
        }
        while(!todo.isEmpty()){
            int dag=todo.last();todo.pop_back();
            if(dag<0 || scene.contains(dag))continue;
            scene<<dag;
            int alt=src[dag].ref("overrideParent");
            if(alt>=0)inputs[dag]<<alt;
            for(int child:src[dag].refs("children"))if(child>=0){
                inputs[child]<<dag;todo<<child;
            }
        }
        if(!scene.contains(goal) || (!spec.upSpace.isEmpty() && !scene.contains(pole)))
            return QObject::tr("Missing IK goal or pole target in this shot.");
        for(int i=0;i<3;++i){
            int bone=bones[i];
            if(!scene.contains(bone) || src[bone].ref("transform")<0 ||
               (i && !inputs.value(bone).contains(bones[i-1])))
                return QObject::tr("Missing or reparented IK joint.");
        }
        int upper=src[bones[0]].ref("transform"),lower=src[bones[1]].ref("transform");
        if(upper==lower)return QObject::tr("IK needs distinct transforms.");
        for(int op:ops){
            const auto &e=src[op];
            if(e.type.find("ConstraintOperator")==dmx::View::npos)continue;
            QVector<int> drivers;
            for(int t:e.refs("targets"))if(t>=0)drivers<<src[t].ref("target");
            drivers<<e.ref("pvTarget")<<e.ref("upSpaceTarget");
            auto connect=[&](int slave){
                if(slave<0)return true;
                int dag=src[slave].ref("target");
                if(dag<0)return true;
                inputs[dag]+=drivers;
                int transform=src[dag].ref("transform");
                return (transform!=upper && transform!=lower) || e.type=="DmeRigPointConstraintOperator";
            };
            if(!connect(e.ref("slave")) || !connect(e.ref("startJoint")) || !connect(e.ref("midJoint")))
                return QObject::tr("A constraint already drives an IK joint rotation.");
            for(int slave:e.refs("twistJoints"))if(!connect(slave))
                return QObject::tr("A twist constraint already drives an IK joint.");
        }
        QSet<int> seen;
        todo<<goal<<pole;
        while(!todo.isEmpty()){
            int dag=todo.last();todo.pop_back();
            if(dag<0 || seen.contains(dag))continue;
            int transform=src[dag].ref("transform");
            if(transform==upper || transform==lower)return QObject::tr("IK would introduce a dependency cycle.");
            seen<<dag;todo+=inputs.value(dag);
        }

        // The IK command takes its animation set and weight group from the
        // goal control, falling back to the script's current animation set.
        int owner=active<0?shot:active,control=-1;
        for(int a:src[shot].refs("animationSets"))if(a>=0)
            for(int c:src[a].refs("controls"))if(c>=0)
                for(auto key:{"positionChannel","orientationChannel"}){
                    int channel=src[c].ref(key);
                    if(channel<0)continue;
                    int dest=src[channel].ref("toElement");
                    if(dest>=0 && (dest==src[goal].ref("transform") ||
                       (src[dest].type=="DmeConstraintSlave" && src[dest].ref("target")==goal))){
                        owner=a;control=c;
                    }
                }
        QSet<int> direct,shared;
        for(int f=0;f<int(src.nodes.size());++f)if(src[f].type=="DmeFilmClip"){
            if(f!=shot && owner!=shot)for(int a:src[f].refs("animationSets"))if(a==owner)
                return QObject::tr("Another shot shares this IK animation set.");
            auto &channels=f==shot?direct:shared;
            for(int g:src[f].refs("trackGroups"))if(g>=0)
                for(int t:src[g].refs("tracks"))if(t>=0)
                    for(int c:src[t].refs("children"))if(c>=0 && src[c].type=="DmeChannelsClip")
                        for(int ch:src[c].refs("channels"))if(ch>=0 && src[ch].str("toAttribute")=="orientation"){
                            int dest=src[ch].ref("toElement");
                            if(dest==upper || dest==lower)channels<<ch;
                        }
        }

        DmxWriter doc;doc.import(src,after);
        auto values=[&](int first,int n){
            return QByteArray(reinterpret_cast<const char*>(spec.offsets.constData()+first),4*n);
        };
        int op=doc.add("DmeRigIKConstraintOperator",spec.name);
        QByteArray zero=real(0)+real(0)+real(0),identity=zero+real(1);
        int base=doc.add("DmeConstraintSlave","slave");
        doc.set(base,"target",1,word(-1));doc.set(base,"position",10,zero);doc.set(base,"orientation",13,identity);
        doc.set(op,"slave",1,word(base));doc.set(op,"mode",2,word(0));
        const char *keys[]={"startJoint","midJoint","endJoint"};
        int joints[3];
        for(int i=0;i<3;++i){
            int slave=joints[i]=doc.add("DmeConstraintSlave",keys[i]);
            doc.set(slave,"target",1,word(bones[i]));
            doc.set(slave,"position",10,values(i*7,3));
            doc.set(slave,"orientation",13,values(i*7+3,4));
            doc.set(op,keys[i],1,word(slave));
        }
        doc.set(op,"startOffset",13,values(21,4));doc.set(op,"midOffset",13,values(25,4));
        doc.set(op,"pvTarget",1,word(pole));
        doc.set(op,"poleVector",10,real(spec.up[0])+real(spec.up[1])+real(spec.up[2]));
        int target=doc.add("DmeConstraintTarget",QByteArray(src[goal].name.data(),int(src[goal].name.size())));
        doc.set(target,"target",1,word(goal));doc.set(target,"targetWeight",3,real(1));
        doc.set(target,"vecOffset",10,zero);doc.set(target,"oOffset",13,identity);
        doc.set(op,"targets",15,refs({target}));
        // Preserve the source log and input control as the zero-weight pose.
        for(int ch:direct){
            if(shared.contains(ch))return QObject::tr("Another shot shares this IK channel.");
            int index=src[ch].ref("toElement")==upper?0:1;
            doc.replaceField(src,ch,"toElement",1,word(joints[index]));
        }
        doc.appendRefs(src,owner,"operators",QVector<int>()<<op);
        QVector<int> members;members<<op;
        if(spec.controls && owner!=shot){
            auto error=writeScriptWeights(doc,src,shot,owner,control,spec,QVector<int>()<<goal,QVector<int>()<<target,members);
            if(!error.isEmpty())return error;
        }
        if(!spec.rig.isEmpty()){
            int entry=-1;
            for(int rig:src[shot].refs("rigs"))if(rig>=0 && rig==ids.value(spec.rig,-1))
                for(int list:src[rig].refs("animSetList"))if(list>=0 && src[list].ref("animationSet")==owner)entry=list;
            if(entry<0)return QObject::tr("This rig cannot own the IK goal's animation set.");
            doc.appendRefs(src,entry,"elementList",members);
        }
        after=doc.encode();
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
