namespace SessionFile {
// CQAnimationSetEditorController::RebuildControlGroups (0x8c820).
// Preserve the root and reuse matching paths so links to groups stay valid.
static QByteArray rebuildControlGroups(const QByteArray &before,const QString &shotId,const QString &modelId){
    if(defaultFolders.isEmpty())throw std::runtime_error("Could not load cfg/sfm_defaultanimationgroups.txt.");
    const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    int shot=-1,set=-1;
    for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeFilmClip" && SceneTree::guid(src,i)==shotId){
        shot=i;
        for(int a:src[i].refs("animationSets"))if(a>=0 && SceneTree::guid(src,src[a].ref("gameModel"))==modelId){
            if(set>=0)throw std::runtime_error("Multiple sets share this game model.");
            set=a;
        }
    }
    if(set<0)throw std::runtime_error("Select an animation set attached to a game model.");
    int root=src[set].ref("rootControlGroup");
    if(root<0)throw std::runtime_error("This set has no root control group.");
    QSet<QString> hidden;
    for(int rig:src[shot].refs("rigs"))if(rig>=0)
        for(int entry:src[rig].refs("animSetList"))if(entry>=0 && src[entry].ref("animationSet")==set)
            if(auto names=src[entry].find("hiddenGroups"))for(auto name:names->strings)
                hidden.insert(QString::fromUtf8(name.data(),int(name.size())).toLower());

    QMap<int,int> parentCount,slaveForTarget;
    for(const auto &e:src.nodes){
        if(e.type=="DmeControlGroup")for(int c:e.refs("children"))++parentCount[c];
        if(e.type=="DmeAnimationSet")++parentCount[e.ref("rootControlGroup")];
        if(e.type=="DmeFilmClip")for(int a:e.refs("animationSets"))++parentCount[a];
        int slave=e.ref("slave");if(slave<0)continue;
        int dag=src[slave].ref("target");if(dag<0)continue;
        for(int target:e.refs("targets"))if(target>=0)slaveForTarget[target]=src[dag].ref("transform");
    }
    if(parentCount.value(set)>1)throw std::runtime_error("Cannot rebuild a set shared by multiple shots.");
    const QChar sep(31);
    QMap<QString,int> existing;
    QSet<int> visited;
    auto scan=[&](auto &&self,int group,const QString &path,int depth)->void{
        if(depth>128 || visited.contains(group) || parentCount.value(group)>1 || src[group].type!="DmeControlGroup")
            throw std::runtime_error("Shared or invalid control group hierarchy.");
        visited.insert(group);existing.insert(path,group);
        for(int child:src[group].refs("children"))if(child>=0)
            self(self,child,(path.isEmpty()?QString():path+sep)+SceneTree::name(src[child]),depth+1);
    };
    scan(scan,root,{},0);
    QMap<int,QString> names,joint;
    for(int c:src[set].refs("controls"))if(c>=0){
        QString name=SceneTree::name(src[c]).toLower();
        if(name.startsWith("bone ") && name.endsWith(')') && name.contains('('))
            name=name.mid(name.indexOf('(')+1,name.size()-name.indexOf('(')-2);
        names[c]=name;
        for(auto field:{"positionChannel","orientationChannel"}){
            int ch=src[c].ref(field);if(ch<0)continue;
            int t=src[ch].ref("toElement");if(t>=0)joint[t]=name;
        }
    }
    QMap<QString,QVector<int>> members;
    QSet<QString> used;
    for(int c:src[set].refs("controls"))if(c>=0){
        auto key=names.value(c);
        int ch=src[c].ref("channel");
        int slave=ch<0?-1:slaveForTarget.value(src[ch].ref("toElement"),-1);
        bool constraint=joint.contains(slave);
        if(constraint)key=joint.value(slave);
        int suffix=key.indexOf("_scale");if(suffix>=0)key.truncate(suffix);
        if(ignoredControls.contains(key))continue;
        QString path=defaultFolders.value(key).path;
        if(path.isEmpty())path=constraint?"Root":"Unknown";
        members[path]<<c;
        while(!path.isEmpty()){
            used.insert(path);
            int cut=path.lastIndexOf(sep);if(cut<0)break;
            path.truncate(cut);
        }
    }
    QStringList order=groupOrder;
    for(QString fallback:{"Root","Unknown"})if(!order.contains(fallback))order<<fallback;
    DmxWriter out;out.import(src,before);
    QMap<QString,int> nodes;nodes[QString()]=root;
    QMap<int,QVector<int>> children;
    for(auto path:order)if(used.contains(path) && !nodes.contains(path)){
        int cut=path.lastIndexOf(sep);
        auto parent=cut<0?QString():path.left(cut);
        auto label=path.mid(cut+1);
        if(!nodes.contains(parent))throw std::runtime_error("Invalid default group mapping.");
        int id=existing.value(path,-1);
        if(id<0)id=out.add("DmeControlGroup",label.toUtf8());
        nodes[path]=id;
        children[nodes.value(parent)]<<id;
    }
    if(nodes.size()!=used.size()+1)throw std::runtime_error("Incomplete group mapping.");
    auto color=[](unsigned value){
        QByteArray b;b+=char(value>>16);b+=char(value>>8);b+=char(value);b+=char(value>>24);return b;
    };
    for(auto it=nodes.cbegin();it!=nodes.cend();++it){
        int id=it.value();
        auto write=[&](const char *field,int kind,const QByteArray &data){
            if(id<int(src.nodes.size()))out.replaceField(src,id,field,kind,data);
            else out.set(id,field,kind,data);
        };
        const auto &path=it.key();
        auto list=members.value(path);
        // Retail moves each mapped control to the tail in config order.
        auto rank=[&](int c){
            auto rule=defaultFolders.constFind(names.value(c));
            return rule!=defaultFolders.cend() && rule->path==path?rule->order:-1;
        };
        std::stable_sort(list.begin(),list.end(),[&](int a,int b){return rank(a)<rank(b);});
        write("children",15,indexList(children.value(id)));
        write("controls",15,indexList(list));
        if(id==root)continue;
        auto style=groupStyles.value(path);
        write("groupColor",8,color(style.group));write("controlColor",8,color(style.control));
        write("visible",4,flag((style.flags&1) && !hidden.contains(path.section(sep,-1).toLower())));
        write("selectable",4,flag(style.flags&2));write("snappable",4,flag(style.flags&4));
    }
    return out.encode();
}
}
