// Session edit for the stock multi-DAG scripts. Resolve GUIDs in the
// serialized movie, since native element handles change when it is reopened.
static QString writeScriptConstraint(QByteArray &after,const ScriptConstraint &spec){
    const auto &shotId=spec.shot;const auto &dagIds=spec.dags;const auto &offsets=spec.offsets;
    const auto &name=spec.name;int kind=spec.kind;float weight=spec.weight;
    using namespace SessionFile;
    static const char *types[]={"DmeRigPointConstraintOperator","DmeRigOrientConstraintOperator",
        "DmeRigParentConstraintOperator","DmeRigAimConstraintOperator"};
    const int parts[]={1,2,3,2}; // position, orientation, or both
    if(kind<0 || kind>3 || dagIds.size()<2 || offsets.size()!=dagIds.size()*7+4 || name.contains('\0'))
        return QObject::tr("Invalid constraint or selection.");
    for(float v:offsets)if(!std::isfinite(v))return QObject::tr("The constraint offset is invalid.");
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        int shot=-1;
        for(int i=0;i<int(src.nodes.size());++i)
            if(src[i].type=="DmeFilmClip" && clipGuid(src[i].guid.data())==shotId){shot=i;break;}
        if(shot<0)return QObject::tr("The current shot is missing.");

        // A DAG depends on both its natural parent and any control lock.
        // Also include cameras and animation sets outside the scene tree.
        QMap<int,QVector<int>> dependencies;
        QMap<QString,int> dags;
        QSet<int> seen,operators;
        QVector<int> todo;
        todo<<src[shot].ref("scene")<<src[shot].ref("camera");
        auto collect=[&](int owner){
            for(int op:src[owner].refs("operators"))if(op>=0)operators.insert(op);
        };
        collect(shot);
        for(int set:src[shot].refs("animationSets"))if(set>=0){
            collect(set);
            for(auto key:{"gameModel","light","camera","particleSystem","dag"})todo<<src[set].ref(key);
        }
        while(!todo.isEmpty()){
            int i=todo.last();todo.pop_back();
            if(i<0 || seen.contains(i))continue;
            seen.insert(i);
            int t=src[i].ref("transform");
            if(t>=0 && src[t].type=="DmeTransform")dags[clipGuid(src[i].guid.data())]=i;
            int parent=src[i].ref("overrideParent");
            if(parent>=0)dependencies[i]<<parent;
            for(int child:src[i].refs("children"))if(child>=0){
                dependencies[child]<<i;todo<<child;
            }
        }
        QVector<int> selected;
        QSet<int> transformsUsed;
        for(const auto &id:dagIds){
            int i=dags.value(id,-1);
            if(i<0)return QObject::tr("A selected DAG is missing from the current shot.");
            int t=src[i].ref("transform");
            if(transformsUsed.contains(t))return QObject::tr("Choose distinct transforms for the constraint.");
            transformsUsed.insert(t);selected<<i;
        }
        int child=selected.last();selected.pop_back();int transform=src[child].ref("transform");
        int mask=parts[kind],existing=-1;
        int upSpace=spec.upSpace.isEmpty()?-1:dags.value(spec.upSpace,-1);
        if(!spec.upSpace.isEmpty() && upSpace<0)return QObject::tr("Aim reference is outside this shot.");
        for(int op:operators){
            const auto &e=src[op];
            if(e.type.find("ConstraintOperator")==dmx::View::npos)continue;
            int binding=e.ref("slave");
            // The stock weighted helper adds targets in separate calls.
            // Preserve the old base channels and every existing weight log.
            if(kind!=3 && e.type==types[kind] && binding>=0 && src[binding].ref("target")==child){
                if(existing>=0)return QObject::tr("Multiple constraints already drive this transform.");
                existing=op;
                for(int t:e.refs("targets"))if(t>=0 && selected.contains(src[t].ref("target")))
                    return QObject::tr("This target is already connected. Edit its existing weight control.");
                continue;
            }
            QVector<int> inputs;
            for(int t:e.refs("targets"))if(t>=0)inputs<<src[t].ref("target");
            inputs<<e.ref("pvTarget")<<e.ref("upSpaceTarget");
            auto addOutput=[&](int binding,int bits){
                if(binding<0)return true;
                int output=src[binding].ref("target");
                if(output<0)return true;
                if(src[output].ref("transform")==transform && (mask&bits))return false;
                for(int input:inputs)if(input>=0)dependencies[output]<<input;
                return true;
            };
            int bits=e.type==types[0]?1:e.type==types[2]?3:2;
            if(!addOutput(e.ref("slave"),bits) || !addOutput(e.ref("startJoint"),2) ||
               !addOutput(e.ref("midJoint"),2))
                return QObject::tr("Another constraint drives this component of the selected transform.");
            for(int joint:e.refs("twistJoints"))if(!addOutput(joint,2))
                return QObject::tr("A twist constraint drives this rotation.");
        }
        todo=selected;if(upSpace>=0)todo<<upSpace;seen.clear();
        while(!todo.isEmpty()){
            int i=todo.last();todo.pop_back();
            if(seen.contains(i))continue;
            if(src[i].ref("transform")==transform)return QObject::tr("The constraint would create a cycle.");
            seen.insert(i);todo+=dependencies.value(i);
        }

        DmxWriter doc;doc.import(src,after);
        // Retail registers each operator with the controlled animation
        // set. A shot can also own free DAGs without a set.
        int owner=shot,control=-1,active=-1;
        for(int a:src[shot].refs("animationSets"))if(a>=0){
            if(clipGuid(src[a].guid.data())==spec.active)active=a;
            for(auto key:{"gameModel","light","camera","particleSystem","dag"})if(src[a].ref(key)==child)owner=a;
            for(int ctrl:src[a].refs("controls"))if(ctrl>=0)
                for(auto key:{"positionChannel","orientationChannel"}){
                    int ch=src[ctrl].ref(key);
                    if(ch<0)continue;
                    int target=src[ch].ref("toElement");
                    if(target==transform || (target>=0 && src[target].type=="DmeConstraintSlave" && src[target].ref("target")==child)){
                        owner=a;control=ctrl;
                    }
                }
        }
        if(owner==shot && active>=0)owner=active;
        if(owner!=shot)for(int i=0;i<int(src.nodes.size());++i)if(i!=shot && src[i].type=="DmeFilmClip")
            for(int set:src[i].refs("animationSets"))if(set==owner)
                return QObject::tr("A second shot shares this animation set.");
        if(existing>=0){
            for(int i=0;i<int(src.nodes.size());++i)for(const auto &a:src[i].attrs)for(int ref:a.refs)
                if(ref==existing && (i!=owner || a.name!="operators"))
                    return QObject::tr("A rig or another object owns the existing constraint.");
        }
        int op=existing>=0?existing:doc.add(types[kind],name);
        int slave=existing>=0?src[op].ref("slave"):doc.add("DmeConstraintSlave","slave");
        auto data=[&](int first,int count){
            return QByteArray(reinterpret_cast<const char*>(offsets.constData()+first),count*4);
        };
        if(existing<0){
            doc.set(slave,"target",1,word(child));
            doc.set(slave,"position",10,data(0,3));doc.set(slave,"orientation",13,data(3,4));
            doc.set(op,"slave",1,word(slave));doc.set(op,"mode",2,word(0));
        }
        QVector<int> targets;
        for(int i=0;i<selected.size();++i){
            int dag=selected[i],base=7*(i+1);
            auto label=src[dag].name;
            auto guid=i==0 && existing<0 && !spec.targetGuid.isEmpty()?QByteArray::fromHex(spec.targetGuid.toLatin1()):QUuid::createUuid().toRfc4122();
            int target=doc.add("DmeConstraintTarget",QByteArray(label.data(),int(label.size())),guid);
            doc.set(target,"target",1,word(dag));doc.set(target,"targetWeight",3,real(weight));
            doc.set(target,"vecOffset",10,data(base,3));doc.set(target,"oOffset",13,data(base+3,4));
            targets<<target;
        }
        if(existing<0)doc.set(op,"targets",15,indexList(targets));
        else doc.appendRefs(src,op,"targets",targets);
        if(kind==3){
            doc.set(op,"aimOffset",13,data(offsets.size()-4,4));
            doc.set(op,"upVector",10,real(spec.up[0])+real(spec.up[1])+real(spec.up[2]));
            doc.set(op,"upSpaceTarget",1,word(upSpace));
        }

        // Match DisconnectSlaveChannels. The existing log now supplies
        // the base pose when the constraint's total weight is below one.
        // Keep the undriven component connected directly to the transform.
        QSet<int> channels,shared;
        for(int f=0;f<int(src.nodes.size());++f)if(src[f].type=="DmeFilmClip"){
            auto &list=f==shot?channels:shared;
            for(int g:src[f].refs("trackGroups"))if(g>=0)
                for(int t:src[g].refs("tracks"))if(t>=0)
                    for(int c:src[t].refs("children"))if(c>=0 && src[c].type=="DmeChannelsClip")
                        for(int ch:src[c].refs("channels"))if(ch>=0 && src[ch].ref("toElement")==transform)
                            list.insert(ch);
        }
        for(int ch:channels){
            auto key=src[ch].str("toAttribute");
            int bit=key=="position"?1:key=="orientation"?2:0;
            if(!(bit&mask))continue;
            if(shared.contains(ch))return QObject::tr("Another shot shares a driven animation channel.");
            doc.replaceField(src,ch,"toElement",1,word(slave));
        }
        if(existing<0)doc.appendRefs(src,owner,"operators",QVector<int>()<<op);
        QVector<int> members;members<<op;
        if(spec.controls && owner!=shot){
            auto settings=spec;
            if(existing>=0)settings.name=QByteArray(src[existing].name.data(),int(src[existing].name.size()));
            auto error=writeScriptWeights(doc,src,shot,owner,control,settings,selected,targets,members);
            if(!error.isEmpty())return error;
        }
        if(!spec.rig.isEmpty()){
            int list=-1;
            for(int rig:src[shot].refs("rigs"))if(rig>=0 && clipGuid(src[rig].guid.data())==spec.rig)
                for(int entry:src[rig].refs("animSetList"))if(entry>=0 && src[entry].ref("animationSet")==owner)list=entry;
            if(list<0 || existing>=0)return QObject::tr("The rig cannot own this constraint on the selected animation set.");
            doc.appendRefs(src,list,"elementList",members);
        }
        after=doc.encode();
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
