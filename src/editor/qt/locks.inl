bool QtLockWouldCycle(void *child,void *parent);
// Native DAG references are transient. Keep transform identities in commands,
// including when an animation set is destroyed and later recreated by undo.
struct ParentLink {
    QString parent;
    int flags=0;
    bool operator==(const ParentLink &b)const{return parent==b.parent && flags==b.flags;}
};
using ParentMap=QMap<QString,ParentLink>;
static ParentMap lockEdits,lockBase;
static int lockRevision=0;
static ParentLink currentLink(const QString &id){
    ParentLink link;
    auto it=transforms.constFind(id);
    if(it!=transforms.constEnd()){
        auto target=QtLockTarget(it->ref.dag,link.flags);
        if(target)link.parent=handleIds.value(target);
    }
    return link;
}
static bool applyLink(const QString &id,const ParentLink &link){
    auto c=transforms.constFind(id),p=transforms.constFind(link.parent);
    if(c==transforms.constEnd() || !c->ref.dag || (link.flags && (p==transforms.constEnd() || !p->ref.dag || p->shot!=c->shot)))return false;
    auto old=currentLink(id);
    if(old==link)return true;
    if((old.flags && old.parent.isEmpty()) || !QtLockSet(c->ref.dag,link.flags?p->ref.dag:nullptr,link.flags))return false;
    if(!lockBase.contains(id))lockBase[id]=old;
    if(lockBase.value(id)==link){lockEdits.remove(id);lockBase.remove(id);}
    else lockEdits[id]=link;
    ++s.revision;++lockRevision;return true;
}
class ParentCommand:public QUndoCommand{
    QString child;
    ParentLink before,after;
public:
    ParentCommand(QString id,ParentLink a,ParentLink b):child(id),before(a),after(b){}
    void redo(){applyLink(child,after);}
    void undo(){applyLink(child,before);}
};
static void storeLocks(QSettings &out){
    out.beginGroup("Locks");
    for(auto it=lockEdits.constBegin();it!=lockEdits.constEnd();++it)
        out.setValue(it.key(),QString::number(it->flags)+it->parent);
    out.endGroup();
}
static bool readLocks(QSettings &in,const NewLayerIds &added,ParentMap &links){
    auto known=[&](QString id){
        return added.transforms.contains(id) || (transforms.contains(id) && !motions[staticId(id,false)].generated && transforms[id].ref.dag);
    };
    in.beginGroup("Locks");
    for(auto id:in.childKeys()){
        auto value=in.value(id).toString();
        ParentLink l={value.mid(1),value.left(1).toInt()};
        if(!known(id) || value.isEmpty() || !value.at(0).isDigit() || l.flags>3 || (l.flags?!known(l.parent):!l.parent.isEmpty()))return false;
        links[id]=l;
    }
    in.endGroup();
    for(auto id:links.keys()){
        QSet<QString> seen;
        while(links.contains(id)){
            if(seen.contains(id))return false;
            seen.insert(id);id=links.value(id).parent;
        }
    }
    return true;
}
static bool installLinks(const ParentMap &links){
    // Clear previous parents first. A valid reversal can otherwise look cyclic.
    for(auto id:links.keys())if(!applyLink(id,{}))return false;
    for(auto id:links.keys())if(!applyLink(id,links.value(id)))return false;
    return true;
}
static bool canDetach(const QStringList &poses){
    for(auto it=lockEdits.constBegin();it!=lockEdits.constEnd();++it)
        if(poses.contains(it->parent) && !poses.contains(it.key()))return false;
    return true;
}
static void writeLinks(SessionFile::DmxWriter &doc,const dmx::Document &src){
    if(lockEdits.isEmpty())return;
    using namespace SessionFile;
    QMap<QString,int> dags;
    for(int i=0;i<int(src.nodes.size());++i){
        int t=src[i].ref("transform");
        if(t>=0 && t<int(src.nodes.size()) && src[t].type=="DmeTransform")
            dags[clipGuid(src[t].guid.data())]=i;
    }
    for(auto i=doc.transformIds.constBegin();i!=doc.transformIds.constEnd();++i)
        if(doc.dags.contains(i.key()))dags[i.value()]=doc.dags.value(i.key());
    for(auto it=lockEdits.constBegin();it!=lockEdits.constEnd();++it){
        int child=dags.value(it.key(),-1),parent=dags.value(it->parent,-1);
        if(child<0 || (it->flags && parent<0))throw std::runtime_error("Missing scene node for a control lock.");
        auto set=[&](const char *key,int type,QByteArray value){
            if(child<int(src.nodes.size()))doc.replaceField(src,child,key,type,value);
            else doc.set(child,key,type,value);
        };
        set("overrideParent",1,word(parent));set("overridePos",4,flag(it->flags&1));set("overrideRot",4,flag(it->flags&2));
    }
}
