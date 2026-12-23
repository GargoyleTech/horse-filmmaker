#include "adjustment_counts.h"
// Structural edits reference scene objects by their persistent DMX IDs.
// Keep the hierarchy independent of temporary tree rows and native handles.
namespace SceneTree {
enum {TargetRole=Qt::UserRole+20, GroupRole=Qt::UserRole+21, SetElementRole=Qt::UserRole+29};
static QString guid(const dmx::Document &src,int i){return i<0?QString():clipGuid(src[i].guid.data());}
static QString name(const dmx::Element &e){return QString::fromUtf8(e.name.data(),int(e.name.size()));}
struct Node {
    QString parent,label;
    QStringList children;
    int index=-1,set=-1;
    bool folder=false,created=false,visible=false,plain=false,dagSet=false;
    // Rename AnimationSet (0x1d74c0) renames a model or particle system's
    // group DAG even when its name differs from the set's name.
    bool renamesGroup=false;
    // A DmeDag can host children and own animation controls at the same time.
    bool groupOnly()const{return folder && !dagSet;}
};
// A plain group can be removed without baking another space into
// every child. Other references (animation, constraints, etc.) veto it.
static QVector<int> referenceCounts(const dmx::Document &src){
    QVector<int> counts(int(src.nodes.size()));
    for(auto &e:src.nodes)for(auto &a:e.attrs)for(int j:a.refs)if(j>=0)++counts[j];
    return counts;
}
static bool plainGroup(const dmx::Document &src,int i,const QVector<int> &counts){
    auto &e=src[i];int t=e.ref("transform");
    if(t<0 || counts[i]!=1 || counts[t]!=1 || e.ref("shape")>=0 || e.ref("overrideParent")>=0 ||
       !src.num(i,"visible",1) || src.num(t,"scale",1)!=1)return false;
    auto p=src[t].find("position"),q=src[t].find("orientation");
    if(!p || p->kind!=10 || !q || q->kind!=13)return false;
    for(int k=0;k<3;++k)if(src.number(*p,0,k)!=0 || src.number(*q,0,k)!=0)return false;
    return fabs(src.number(*q,0,3))==1;
}
// x64: retail CreateAnimationSetAndLight (0x223710) adds new lights to the
// scene's FindOrAddChild("Lights"). Before the session is saved the tree and
// writeLights must agree on that group's id, so Rename Dag, Group Selected
// Dags and drops onto the row survive the save and a session restore. Derive
// it from the scene DAG's id and skip any id the document already uses (a
// renamed or moved earlier group).
static QByteArray lightsGroupGuid(const dmx::Document &src,int scene){
    if(scene<0 || scene>=int(src.nodes.size()))return QUuid::createUuid().toRfc4122();
    QSet<QByteArray> used;
    for(const auto &e:src.nodes)used.insert(QByteArray((const char*)e.guid.data(),16));
    const QByteArray seed((const char*)src[scene].guid.data(),16);
    for(int salt=0;salt<1000;++salt){
        QCryptographicHash hash(QCryptographicHash::Md5);
        hash.addData(QByteArrayLiteral("x64 scene Lights group"));hash.addData(seed);
        if(salt)hash.addData(QByteArray::number(salt));
        auto id=hash.result();
        if(id.size()==16 && !used.contains(id))return id;
    }
    return QUuid::createUuid().toRfc4122();
}
struct Graph {
    QString root;
    QMap<QString,Node> nodes;
    QSet<QString> dirty;
    QSet<int> detached;
    // Where new lights go: an existing reusable "Lights" child, a pending
    // one (lightsVirtual) or, when empty, the scene root itself because a
    // "Lights" child exists that writeLights may not reuse.
    QString lights;
    bool lightsVirtual=false;
    void scan(const dmx::Document &src,int i,QString parent,int depth,const QVector<int> &counts){
        if(i<0 || depth>240)return;
        auto id=guid(src,i);
        if(nodes.contains(id))return;
        auto &e=src[i];
        Node n;n.index=i;n.parent=parent;n.label=name(e);
        n.folder=parent.isEmpty() || e.type=="DmeDag";
        n.visible=e.type=="DmeGameModel" || e.type=="DmeCamera" || e.type=="DmeGameParticleSystem" || e.type=="DmeProjectedLight";
        if(n.folder && !parent.isEmpty())n.plain=plainGroup(src,i,counts);
        nodes.insert(id,n);
        if(!n.folder)return; // never expand the bones or particle control points
        auto &list=e.refs("children");
        bool show=false;
        for(int j:list){
            auto child=guid(src,j);
            n.children<<child;
            scan(src,j,id,depth+1,counts);
            if(nodes.value(child).visible)show=true;
        }
        // Keep helper DAGs (rig handles, pivots, etc.) out of the set tree.
        n.visible=show || (list.empty() && n.plain && !n.label.startsWith("rig_",Qt::CaseInsensitive));
        nodes[id]=n;
    }
    void read(const dmx::Document &src,int shot,const QVector<int> &counts){
        int scene=src[shot].ref("scene");root=guid(src,scene);
        if(scene<0)return;
        scan(src,scene,QString(),0,counts);
        int cam=src[shot].ref("camera");
        if(cam>=0 && !nodes.contains(guid(src,cam))){
            Node n;n.index=cam;n.label=name(src[cam]);n.visible=true;
            nodes[guid(src,cam)]=n;
        }
        for(int a:src[shot].refs("animationSets"))if(a>=0){
            for(auto attr:{"gameModel","light","camera","particleSystem","dag"}){
                int i=src[a].ref(attr);if(i<0)continue;
                auto id=guid(src,i);auto &node=nodes[id];
                node.set=a;node.index=i;node.label=name(src[a]);node.visible=true;
                node.dagSet=src[i].type=="DmeDag";
                node.renamesGroup=src[i].type=="DmeGameModel" || src[i].type=="DmeGameParticleSystem";
                break;
            }
        }
        // Mirror writeLights' lightsGroup: reuse a qualifying "Lights"
        // child, add one when the scene has none, else use the root.
        const auto *sceneAttr=src[shot].find("scene");
        if(!sceneAttr || sceneAttr->kind!=1 || !sceneAttr->strings.empty())return;
        int group=existingLightsGroup(src,shot);
        if(group>=0){lights=guid(src,group);return;}
        for(int child:src[scene].refs("children"))
            if(child>=0 && child<int(src.nodes.size()) && src[child].type=="DmeDag" && src[child].name=="Lights")return;
        // Shots sharing one scene DAG share writeLights' group, but only one
        // graph may create it on save (SceneTree::write): the first shot in
        // document order owns the pending row; the others show their new
        // lights at the root until the saved group exists.
        for(int i=0;i<shot;++i)if(src[i].type=="DmeFilmClip" && src[i].ref("scene")==scene){
            const auto *other=src[i].find("scene");
            if(other && other->kind==1 && other->strings.empty())return;
        }
        lights=clipGuid(lightsGroupGuid(src,scene).constData());lightsVirtual=true;
    }
    void add(QString id,QString label,QString parent=QString()){
        if(parent.isEmpty())parent=root;
        if(nodes.contains(id) || parent.isEmpty() || !nodes.contains(parent))return;
        Node n;n.parent=parent;n.label=label;n.visible=true;n.set=-2;
        nodes[id]=n;nodes[parent].children<<id;
        if(parent!=root)nodes[parent].visible=true;
    }
    // The pending Lights group exists only once a light (or a saved
    // hierarchy edit) needs it, as FindOrAddChild creates it on demand.
    // It is identity and unsaved, so it counts as a created group.
    bool ensureLights(){
        if(lights.isEmpty())return false;
        if(nodes.contains(lights))return nodes.value(lights).folder;
        if(!lightsVirtual || root.isEmpty() || !nodes.contains(root))return false;
        Node n;n.parent=root;n.label="Lights";n.folder=n.created=n.visible=n.plain=true;
        nodes.insert(lights,n);nodes[root].children<<lights;dirty<<root;
        return true;
    }
    void addLight(const QString &id,const QString &label,bool atRoot){
        if(!atRoot && ensureLights())add(id,label,lights);
        else add(id,label);
    }
};
struct Operation {
    QString shot,id,anchor,label;
    QStringList members;
};
struct State {
    QVector<Operation> ops;
    QMap<QString,QString> names;
    bool empty()const{return ops.isEmpty() && names.isEmpty();}
    bool apply(const QString &shot,Graph &graph)const{
        auto &nodes=graph.nodes;
        for(const auto &op:ops)if(op.shot==shot){
            // An edit of the pending Lights group outlives its lights (as
            // the retail group does) and must validate before any exist.
            if(!graph.lights.isEmpty() && (op.anchor==graph.lights || op.id==graph.lights))graph.ensureLights();
            if(op.anchor.isEmpty()){
                // Dissolve an identity group in sibling order.
                if(!nodes.contains(op.id))return false;
                auto node=nodes.value(op.id);
                if(!node.folder || node.parent.isEmpty() || !node.plain)return false;
                auto &list=nodes[node.parent].children;int pos=list.indexOf(op.id);
                if(pos<0)return false;
                list.removeAt(pos);
                for(auto id:node.children){list.insert(pos++,id);nodes[id].parent=node.parent;}
                if(!node.created)graph.detached<<node.index;
                nodes.remove(op.id);graph.dirty.insert(node.parent);continue;
            }
            if(nodes.contains(op.id) || !nodes.contains(op.anchor) || !nodes[op.anchor].folder)return false;
            Node group;group.folder=group.created=group.visible=group.plain=true;group.parent=op.anchor;group.label=op.label;
            auto &list=nodes[op.anchor].children;
            auto selected=asSet(op.members);
            auto pivot=op.members.first();
            // A generated model may have been deleted since the group was made.
            if(!list.contains(pivot))for(auto id:list)if(selected.contains(id)){pivot=id;break;}
            QStringList next;
            for(auto id:list){
                if(id==pivot)next<<op.id;
                if(!selected.contains(id))next<<id;
                else{
                    if(id.isEmpty() || nodes.value(id).parent!=op.anchor || !nodes.value(id).visible)return false;
                    group.children<<id;nodes[id].parent=op.id;
                }
            }
            if(!next.contains(op.id))next<<op.id;
            list=next;nodes.insert(op.id,group);
            graph.dirty<<op.anchor<<op.id;
        }
        for(auto it=names.constBegin();it!=names.constEnd();++it)if(nodes.contains(it.key()))nodes[it.key()].label=it.value();
        return true;
    }
};
static State edits;
static QMap<QString,Graph> base;
static int revision=0;
static void reset(){
    TreeGroups::clear();
    edits=State();base.clear();++revision;
    if(s.basis.isEmpty())return;
    try{
        dmx::Document src(dmx::Bytes(s.basis.begin(),s.basis.end()));
        auto counts=referenceCounts(src);
        TreeGroups::read(src);
        for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeFilmClip" && src[i].ref("scene")>=0)
            base[guid(src,i)].read(src,i,counts);
    }catch(const std::exception &){base.clear();}
}
// writeLights asks this for each new light. Its first group edit decides:
// one made under the Lights group needs the light written there; one made
// before this group existed in the tree (sessions stored by older builds)
// expects the light as a direct scene child.
static bool lightLeavesGroup(const QString &shot,const QString &id){
    for(const auto &op:edits.ops)if(op.shot==shot && !op.anchor.isEmpty() && op.members.contains(id))
        return op.anchor!=base.value(shot).lights;
    return false;
}
static Graph current(const QString &shot){
    auto graph=base.value(shot);
    for(auto &m:addedModels)if(m.shot==shot)graph.add(m.id,m.name);
    for(auto &c:cameraGroups.value(shot).cameras)if(c.added)graph.add(c.id,c.name);
    for(auto &p:createdParticles)if(p.shot==shot)graph.add(p.id,p.name);
    for(auto &l:lights)if(l.shot==shot && l.added)graph.addLight(l.id,l.name,lightLeavesGroup(shot,l.id));
    // Keep the new objects even if a stored edit no longer applies.
    const auto unedited=graph;
    if(!edits.apply(shot,graph))return unedited;
    return graph;
}
static void replace(const State &value){edits=value;++revision;++s.revision;}
struct Command:QUndoCommand{
    State before,after;
    Command(QString title,const State &value):before(edits),after(value){setText(title);}
    void redo(){replace(after);}
    void undo(){replace(before);}
};
static bool validName(QString label){
    return !label.trimmed().isEmpty() && label.size()<=128 && !label.contains(QChar(0)) && !label.contains('\n') && !label.contains('\r');
}
// atoi without overflow: optional blanks and sign, then ASCII digits.
static int leadingNumber(const QString &text){
    int i=0;
    while(i<text.size() && (text[i]==' ' || text[i]=='\t'))++i;
    bool negative=false;
    if(i<text.size() && (text[i]=='+' || text[i]=='-'))negative=text[i++]=='-';
    qint64 value=0;
    for(;i<text.size() && text[i]>='0' && text[i]<='9';++i)value=qMin<qint64>(value*10+(text[i].unicode()-'0'),INT_MAX-1);
    return int(negative?-value:value);
}
// SplitStringIntoBaseAndIntegerSuffix (0x35de60).
static int splitNameSuffix(const QString &name,QString &base){
    int length=int(name.size());
    while(length>0 && name[length-1]>='0' && name[length-1]<='9')--length;
    base=name.left(length);
    return length<name.size()?leadingNumber(name.mid(length)):0;
}
// GenerateUniqueNameIndex (0x35fc10): a case-insensitive prefix match
// counts as 1 when exact, else as the number after it; return max+1.
static int uniqueNameIndex(const QString &base,const QStringList &names,int start){
    int index=start;
    for(const auto &name:names){
        if(!name.startsWith(base,Qt::CaseInsensitive))continue;
        int value=name.size()==base.size()?1:leadingNumber(name.mid(base.size()));
        if(value>=index)index=qMin(value,INT_MAX-1)+1;
    }
    return index;
}
static void store(QSettings &out){
    QByteArray data;QDataStream st(&data,QIODevice::WriteOnly);
    st<<edits.names<<qint32(edits.ops.size());
    for(const auto &op:edits.ops)st<<op.shot<<op.id<<op.anchor<<op.label<<op.members;
    out.setValue("SceneHierarchy",data);
}
static bool load(QSettings &in,State &next){
    auto data=in.value("SceneHierarchy").toByteArray();if(data.isEmpty())return true;
    if(data.size()>16*1024*1024)return false;
    QRegExp key("[a-f0-9]{32}");
    QDataStream st(&data,QIODevice::ReadOnly);
    AdjustmentCounts counts;
    qint32 count=0;st>>next.names>>count;
    if(!counts.outer(st,count,50000))return false;
    for(auto it=next.names.constBegin();it!=next.names.constEnd();++it)
        if(!key.exactMatch(it.key()) || !validName(it.value()))return false;
    QSet<QString> shots;
    for(int i=0;i<count;++i){
        Operation op;st>>op.shot>>op.id>>op.anchor>>op.label>>op.members;
        if(!base.contains(op.shot) || !key.exactMatch(op.id))return false;
        if(!op.anchor.isEmpty() && (!key.exactMatch(op.anchor) || !validName(op.label) || op.members.isEmpty()))return false;
        for(auto id:op.members)if(!key.exactMatch(id))return false;
        next.ops<<op;shots<<op.shot;
    }
    for(auto shot:shots){auto graph=base.value(shot);if(!next.apply(shot,graph))return false;}
    return st.status()==QDataStream::Ok && st.atEnd();
}
} // namespace SceneTree
