// Detach a scene rig using the animation-set membership recorded at creation.
// Its targets and slave DAGs are references to the source animation, not
// private descendants. An unrelated inbound reference cancels the edit.
static QString removeScriptRigs(QByteArray &after,const QString &shotId,const QStringList &rigIds){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(after.begin(),after.end()));
        int shot=-1,count=int(src.nodes.size());
        QSet<int> rigs;
        const QSet<QString> requested(rigIds.begin(),rigIds.end());
        auto name=[&](int i){return QByteArray(src[i].name.data(),int(src[i].name.size()));};
        for(int i=0;i<count;++i){
            if(src[i].type=="DmeFilmClip" && clipGuid(src[i].guid.data())==shotId)shot=i;
            if(src[i].type=="DmeRig" && requested.contains(clipGuid(src[i].guid.data())))rigs<<i;
        }
        auto contains=[&](int i,const char *key,int item){
            for(int r:src[i].refs(key))if(r==item)return true;
            return false;
        };
        if(shot<0 || rigs.isEmpty() || rigs.size()!=requested.size())
            return QObject::tr("This shot has no matching scene rig.");

        QSet<int> gone,sets,groups,dags,channels,operators,controls,samples;
        QMap<int,int> owner,reconnect;
        QMap<int,QSet<QByteArray>> hidden;
        // Validate the union before inspecting inbound links. Handles in
        // one selected rig may be parented or constrained to another.
        for(int rig:rigs){
            if(!contains(shot,"rigs",rig) || src[rig].ref("transform")<0)
                return QObject::tr("This shot has no matching scene rig.");
            QSet<int> rigSets;
            gone<<rig;dags<<rig;
            for(int list:src[rig].refs("animSetList")){
                if(list<0 || gone.contains(list) || src[list].type!="DmeRigAnimSetElements")
                    return QObject::tr("The rig has a missing animation set entry.");
                int set=src[list].ref("animationSet");
                if(set<0 || rigSets.contains(set) || !contains(shot,"animationSets",set))
                    return QObject::tr("The rig is not local to this shot.");
                rigSets<<set;sets<<set;gone<<list;
                if(auto names=src[list].find("hiddenGroups")){
                    if(names->kind!=19)return QObject::tr("Unrecognized rig visibility data.");
                    for(auto s:names->strings)hidden[set]<<QByteArray(s.data(),int(s.size()));
                }
                for(int i:src[list].refs("elementList")){
                    if(i<0 || gone.contains(i))return QObject::tr("Ambiguous rig element ownership.");
                    const auto &type=src[i].type;
                    if(type=="DmeRigHandle" || type=="DmeDag")dags<<i;
                    else if(type=="DmeControlGroup")groups<<i;
                    else if(type=="DmeChannel")channels<<i;
                    else if(type=="DmElement" || type=="DmeTransformControl")controls<<i;
                    else if(type=="DmeExpressionOperator" || type=="DmeConnectionOperator" ||
                            type=="DmeRigPointConstraintOperator" || type=="DmeRigOrientConstraintOperator" ||
                            type=="DmeRigParentConstraintOperator" || type=="DmeRigAimConstraintOperator" ||
                            type=="DmeRigIKConstraintOperator" || type=="DmeRigRotationConstraintOperator")operators<<i;
                    else return QObject::tr("This rig contains an unsupported element.");
                    gone<<i;owner[i]=set;
                }
            }
            if(rigSets.isEmpty())return QObject::tr("The rig has no animation sets.");
        }

        QSet<int> local,shared;
        for(int f=0;f<count;++f)if(src[f].type=="DmeFilmClip"){
            if(f!=shot){
                for(int rig:rigs)if(contains(f,"rigs",rig))return QObject::tr("Another shot shares this rig.");
                for(int set:src[f].refs("animationSets"))if(sets.contains(set))
                    return QObject::tr("Another shot shares the rig's animation set.");
            }
            auto &scope=f==shot?local:shared;
            QVector<int> todo;todo<<src[f].ref("scene");
            while(!todo.isEmpty()){
                int i=todo.last();todo.pop_back();
                if(i<0 || scope.contains(i))continue;
                scope<<i;
                for(int child:src[i].refs("children"))todo<<child;
            }
            for(int g:src[f].refs("trackGroups"))if(g>=0){
                scope<<g;
                for(int t:src[g].refs("tracks"))if(t>=0){
                    scope<<t;
                    for(int c:src[t].refs("children"))if(c>=0 && src[c].type=="DmeChannelsClip"){
                        scope<<c;
                        for(int ch:src[c].refs("channels"))if(ch>=0)scope<<ch;
                    }
                }
            }
        }
        local.subtract(shared);
        for(int dag:dags){
            int transform=src[dag].ref("transform");
            if(!local.contains(dag) || transform<0 || src[transform].type!="DmeTransform")
                return QObject::tr("A rig node is missing or shared with another shot.");
            for(int child:src[dag].refs("children"))if(child>=0 && !dags.contains(child))
                return QObject::tr("Reparent the other scene objects under the rig before detaching it.");
            gone<<transform;
        }
        for(int op:operators){
            auto &e=src[op];
            for(auto key:{"slave","startJoint","midJoint","endJoint"}){
                int binding=e.ref(key);
                if(binding<0)continue;
                if(src[binding].type!="DmeConstraintSlave")return QObject::tr("Invalid rig driver.");
                gone<<binding;
                int dag=src[binding].ref("target");
                if(dag<0 || dags.contains(dag))continue;
                int t=src[dag].ref("transform");
                if(t<0 || src[t].type!="DmeTransform" || gone.contains(t) || shared.contains(dag))
                    return QObject::tr("The rig drives an unavailable or shared transform.");
                reconnect[binding]=t;
            }
            for(auto key:{"targets","input","outputs"})for(int ref:e.refs(key))if(ref>=0){
                if(src[ref].type!="DmeConstraintTarget" && src[ref].type!="DmeAttributeReference")
                    return QObject::tr("Unsupported rig operator connection.");
                gone<<ref;
            }
        }
        for(int ch:channels){
            if(!local.contains(ch))return QObject::tr("A rig channel is missing or used by another shot.");
            int log=src[ch].ref("log");
            if(log<0)continue;
            samples<<log;
            for(int layer:src[log].refs("layers"))if(layer>=0)samples<<layer;
            int info=src[log].ref("curveinfo");if(info>=0)samples<<info;
        }
        // Empty tracks are removed only when created exclusively for rig channels.
        auto emptied=[&](int i,const char *key,const QSet<int> &removed){
            if(src[i].refs(key).empty())return false;
            for(int member:src[i].refs(key))if(!removed.contains(member))return false;
            return true;
        };
        QSet<int> clips,tracks,trackGroups;
        for(int g:src[shot].refs("trackGroups"))if(local.contains(g)){
            for(int t:src[g].refs("tracks"))if(local.contains(t)){
                for(int c:src[t].refs("children"))if(local.contains(c) && src[c].type=="DmeChannelsClip" &&
                    src[c].refs("trackGroups").empty() && emptied(c,"channels",channels)){
                    clips<<c;gone<<c;
                    int tf=src[c].ref("timeFrame");if(tf>=0)samples<<tf;
                }
                if(src[t].name=="animSetEditorChannels" && emptied(t,"children",clips)){tracks<<t;gone<<t;}
            }
            if(src[g].name=="channelTrackGroup" && emptied(g,"tracks",tracks)){trackGroups<<g;gone<<g;}
        }
        // Retain any shared layers, curves, logs, and clip time frames.
        QVector<int> keep;
        for(int i=0;i<count;++i)if(!gone.contains(i) && !samples.contains(i))
            for(const auto &a:src[i].attrs)for(int ref:a.refs)if(samples.contains(ref))keep<<ref;
        while(!keep.isEmpty()){
            int i=keep.last();keep.pop_back();
            if(samples.remove(i))for(const auto &a:src[i].attrs)for(int ref:a.refs)if(samples.contains(ref))keep<<ref;
        }
        gone.unite(samples);

        // A script may move controls or whole subgroups under a temporary
        // group. Keep those user elements, even when they have no keys.
        DmxWriter edit;edit.import(src,after);
        QMap<int,int> parents,groupSet,fingers;
        QVector<int> ordered;
        for(int set=0;set<count;++set)if(src[set].type=="DmeAnimationSet"){
            QVector<int> todo;todo<<src[set].ref("rootControlGroup");
            while(!todo.isEmpty()){
                int g=todo.last();todo.pop_back();
                if(g<0)continue;
                if(groupSet.contains(g)){
                    if(sets.contains(set) || sets.contains(groupSet[g]))return QObject::tr("A rig control group is shared.");
                    continue;
                }
                groupSet[g]=set;
                if(sets.contains(set)){
                    ordered<<g;
                    if(!groups.contains(g) && name(g)=="Fingers")fingers[set]=g;
                }
                auto &children=src[g].refs("children");
                for(auto it=children.rbegin();it!=children.rend();++it)if(*it>=0){
                    parents[*it]=g;todo<<*it;
                }
            }
        }
        QMap<int,QVector<int>> movedGroups,movedControls;
        for(int g:ordered){
            int set=groupSet[g];
            if(!groups.contains(g)){
                if(hidden.value(set).contains(name(g)))edit.replaceField(src,g,"visible",4,flag(true));
                continue;
            }
            int parent=parents.value(g,-1);
            while(groups.contains(parent))parent=parents.value(parent,-1);
            if(parent<0 || owner.value(g,-1)!=set)return QObject::tr("Invalid rig group hierarchy.");
            for(int c:src[g].refs("controls"))if(c>=0 && !controls.contains(c))movedControls[parent]<<c;
            for(int child:src[g].refs("children"))if(child>=0 && !groups.contains(child)){
                int dest=parent;
                // Stock rig_biped_simple temporarily moves these two groups
                // from Fingers and turns off viewport selection for them.
                if(fingers.contains(set) && ((name(g)=="RightArm" && name(child)=="RightFingers") ||
                                            (name(g)=="LeftArm" && name(child)=="LeftFingers"))){
                    dest=fingers[set];
                    edit.replaceField(src,child,"selectable",4,flag(true));
                }
                movedGroups[dest]<<child;
            }
        }
        for(int g:movedGroups.keys())edit.appendRefs(src,g,"children",movedGroups[g]);
        for(int g:movedControls.keys())edit.appendRefs(src,g,"controls",movedControls[g]);

        // Reject arbitrary links (including another rig's elementList or a
        // lock on a handle) instead of removing references from unrelated data.
        for(int i=0;i<count;++i)if(!gone.contains(i)){
            const auto &e=src[i];
            for(const auto &a:e.attrs)for(int r:a.refs)if(gone.contains(r)){
                if(a.kind==15){
                    if(i==shot && ((a.name=="rigs" && rigs.contains(r)) ||
                                   (a.name=="trackGroups" && trackGroups.contains(r))))continue;
                    if(a.name=="operators" && operators.contains(r) && owner.value(r,-1)==i)continue;
                    if(a.name=="controls" && controls.contains(r) && owner.value(r,-1)==groupSet.value(i,i))continue;
                    if(a.name=="children" && groups.contains(r) && owner.value(r,-1)==groupSet.value(i,-1))continue;
                    if(local.contains(i)){
                        if(a.name=="children" && dags.contains(r) && e.ref("transform")>=0)continue;
                        if(e.type=="DmeChannelsClip" && a.name=="channels" && channels.contains(r))continue;
                        if(e.type=="DmeTrack" && a.name=="children" && clips.contains(r))continue;
                        if(e.type=="DmeTrackGroup" && a.name=="tracks" && tracks.contains(r))continue;
                    }
                }
                if(e.type!="DmeChannel" || !local.contains(i) || a.name!="toElement" || !reconnect.contains(r) ||
                   (e.str("toAttribute")!="position" && e.str("toAttribute")!="orientation"))
                    return QObject::tr("Another element still depends on this rig (%1).").arg(QString::fromUtf8(name(i)));
                edit.replaceField(src,i,"toElement",1,word(reconnect.value(r)));
            }
        }
        // Reference indices must be remapped from the reconnected graph.
        auto bytes=edit.encode();
        dmx::Document changed(dmx::Bytes(bytes.begin(),bytes.end()));
        DmxWriter out;out.import(changed,bytes);out.eraseElements(changed,gone);
        after=out.encode();
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
