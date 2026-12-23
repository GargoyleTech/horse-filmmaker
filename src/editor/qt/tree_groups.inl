// The viewport can pick only controls whose DmeControlGroup and all
// containing groups are selectable. The ASE itself remains editable.
static QSet<QString> unpickableControls,suppressedControls;
namespace TreeGroups {
struct Group {
    QByteArray id;
    bool selectable=true;
    QByteArray visibility;
    bool visible=true;
};
static QMap<int,QMap<QString,Group> > groups;
enum { SuppressedRole=Qt::UserRole+23, HiddenRole=Qt::UserRole+24,
       VisibilityIdRole=Qt::UserRole+27, ParentHiddenRole=Qt::UserRole+28 };
static QSet<QByteArray> visibilityOwners,selectableOwners;
static QMap<QString,QStringList> shotOrder;
static void clear(){
    groups.clear();unpickableControls.clear();suppressedControls.clear();visibilityOwners.clear();selectableOwners.clear();shotOrder.clear();
}
// Reuse the scene graph's DMX read. Never bind a synthesized folder to a
// different set's group or collapse duplicate paths onto a single element.
static void scan(const dmx::Document &src,int index,const QString &path,QMap<QString,Group> &map,QSet<int> &seen,int depth){
    if(index<0 || depth>128 || seen.contains(index))return;
    seen.insert(index);
    const auto &node=src[index];
    if(node.type!="DmeControlGroup")return;
    Group group;
    if(!map.contains(path)){
        // CDmeControlGroup::OnConstruction supplies true for both
        // switches even when the serializer omitted the member.
        auto attr=node.find("selectable");
        if(!attr || attr->kind==4){
            group.id=QByteArray(node.guid.data(),16);
            selectableOwners.insert(group.id);
            if(attr)group.selectable=src.num(index,"selectable",1)!=0;
        }
        auto visible=node.find("visible");
        if(!visible || visible->kind==4){
            group.visibility=QByteArray(node.guid.data(),16);
            if(visible)group.visible=src.num(index,"visible",1)!=0;
            visibilityOwners.insert(group.visibility);
        }
    }
    map[path]=group;
    // Duplicate parents also make every path below them ambiguous.
    QMap<QString,int> children;
    for(int child:node.refs("children"))if(child>=0){
        const auto &name=src[child].name;
        auto part=QString::fromUtf8(name.data(),int(name.size()));
        if(part.isEmpty() || part.contains(QChar(31)))continue;
        children.insert(part,children.contains(part)?-1:child);
    }
    for(auto it=children.cbegin();it!=children.cend();++it)
        if(it.value()>=0)scan(src,it.value(),path.isEmpty()?it.key():path+QChar(31)+it.key(),map,seen,depth+1);
}
static void read(const dmx::Document &src){
    for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeFilmClip"){
        auto &order=shotOrder[clipGuid(src[i].guid.data())];
        for(int set:src[i].refs("animationSets"))if(set>=0){
            for(auto name:{"gameModel","light","camera","particleSystem","dag"}){
                int target=src[set].ref(name);if(target<0)continue;
                order<<clipGuid(src[target].guid.data());break;
            }
        }
    }else if(src[i].type=="DmeAnimationSet"){
        int root=src[i].ref("rootControlGroup");
        if(root<0)continue;
        QSet<int> seen;
        scan(src,root,QString(),groups[i],seen,0);
    }
}
static bool visible(const Group &g){
    if(g.visibility.isEmpty())return true;
    auto edit=fieldEdits.constFind(FieldKey{g.visibility,"visible"});
    if(edit!=fieldEdits.constEnd() && edit->type==4 && edit->value.size()==1)return edit->value.at(0)!=0;
    return g.visible;
}
static bool enabled(const Group &g){
    auto edit=fieldEdits.constFind(FieldKey{g.id,"selectable"});
    if(edit!=fieldEdits.constEnd() && edit->type==4 && edit->value.size()==1)return edit->value.at(0)!=0;
    return g.selectable;
}
}
