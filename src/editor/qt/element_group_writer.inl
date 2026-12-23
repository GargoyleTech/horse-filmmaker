namespace SessionFile {
struct GroupEdge {QByteArray owner,name,child;int index;};

// Work from the serialized selection so pending edits are part of both undo
// snapshots. Resolve and verify every edge before changing any array.
static QByteArray groupElements(const QByteArray &before,const QVector<GroupEdge> &edges,
                                int &group,int *focus=nullptr){
    if(edges.isEmpty())throw std::runtime_error("Select a scene object to group.");
    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
    QHash<QByteArray,int> ids;
    for(int i=0;i<int(src.nodes.size());++i){
        QByteArray id(src[i].guid.data(),16);
        ids.insert(id,ids.contains(id)?-1:i);
    }
    using Slot=QPair<int,QByteArray>;
    QMap<Slot,QSet<int>> remove;
    QSet<int> selected;
    QVector<int> members;
    Slot destination;
    auto dag=[&](int id){
        return id>=0 && QtLinkAccepts("DmeDag",QByteArray(src[id].type.data(),int(src[id].type.size())).constData());
    };
    for(const auto &edge:edges){
        int owner=ids.value(edge.owner,-1),child=ids.value(edge.child,-1);
        if(owner<0 || !dag(child) || selected.contains(child))
            throw std::runtime_error("Choose distinct scene objects in the current document.");
        auto a=src[owner].find(edge.name.constData());
        if(!a || !a->strings.empty() || a->kind!=(edge.index<0?1:15) || edge.index< -1 ||
           size_t(qMax(0,edge.index))>=a->refs.size() || a->refs[qMax(0,edge.index)]!=child)
            throw std::runtime_error("The selected reference changed. Refresh the Element Viewer.");
        destination=Slot(owner,edge.name);
        remove[destination].insert(edge.index);
        selected.insert(child);members.append(child);
    }
    if(!dag(destination.first))throw std::runtime_error("The destination must belong to a scene node.");
    QSet<int> visited;
    QVector<int> queue=members;
    while(!queue.isEmpty()){
        int id=queue.takeLast();
        if(visited.contains(id))continue;
        visited.insert(id);
        if(id==destination.first)throw std::runtime_error("A group cannot be placed inside its own hierarchy.");
        for(int child:src[id].refs("children"))if(child>=0){
            if(selected.contains(child))throw std::runtime_error("Select only the top-level objects to group.");
            queue.append(child);
        }
    }
    DmxWriter out;out.import(src,before);
    group=out.add("DmeDag","group");
    int transform=out.add("DmeTransform","unnamed");
    out.set(group,"transform",1,word(transform));out.set(group,"visible",4,flag(true));
    out.set(group,"shape",1,word(-1));out.set(group,"children",15,indexList(members));
    out.set(transform,"position",10,real(0)+real(0)+real(0));
    out.set(transform,"orientation",13,real(0)+real(0)+real(0)+real(1));
    if(focus)*focus=-1;
    for(auto it=remove.cbegin();it!=remove.cend();++it){
        const int owner=it.key().first;
        auto name=it.key().second.constData();
        bool dest=it.key()==destination;
        if(it.value().contains(-1)){
            out.replaceField(src,owner,name,1,word(dest?group:-1));continue;
        }
        QVector<int> remaining;
        const auto &links=src[owner].refs(name);
        for(int i=0;i<int(links.size());++i)if(!it.value().contains(i))remaining.append(links[i]);
        if(dest){
            if(focus)*focus=int(remaining.size());
            remaining.append(group);
        }
        out.replaceField(src,owner,name,15,indexList(remaining));
    }
    return out.encode();
}
}
