// A missing entry uses the session's array. An empty entry explicitly
// removes it. New material elements retain their GUID across model undo.
namespace MaterialSets {
struct Node {
    QByteArray guid,path;
    QByteArray label()const{return path.mid(path.lastIndexOf('/')+1);}
};
using List=QVector<Node>;
using Sets=QMap<QString,List>;
static Sets edits;
static QMap<QString,QByteArray> originals;
static void clear(){edits.clear();originals.clear();materialOwners.clear();}
static int handle(const QString &id){
    if(addedModels.contains(id))return addedModels.value(id).handle;
    auto it=s.recorded.constFind(id);return it==s.recorded.constEnd()?-1:it->handle;
}
static bool snapshot(const QString &id){
    if(originals.contains(id))return true;
    int h=handle(id),n=QtGetMaterials(h,nullptr,0);
    if(n<0 || n>8192)return false;
    QByteArray ids(n*16,0);
    if(n && QtGetMaterials(h,ids.data(),n)!=n)return false;
    originals[id]=ids;return true;
}
static bool install(const QString &id,const List &list,bool original){
    if(!snapshot(id))return false;
    QByteArray ids;
    if(original)ids=originals.value(id);
    else for(auto &node:list)ids+=node.guid;
    if(!QtSetMaterials(handle(id),ids.constData(),ids.size()/16))return false;
    for(const auto &node:edits.take(id))materialOwners.remove(node.guid);
    if(!original){
        edits[id]=list;
        for(auto &node:list)materialOwners.insert(node.guid);
    }
    ++fieldRevision;++s.revision;return true;
}
struct Build {
    List nodes;
    FieldMap defaults;
    static void receive(void *ptr,const char *name,const char *field,int type,const void *raw){
        auto &b=*static_cast<Build*>(ptr);
        if(!field){
            QByteArray path(name);path.replace('\\','/');
            if(path.toLower().startsWith("materials/"))path.remove(0,10);
            if(path.toLower().endsWith(".vmt"))path.chop(4);
            b.nodes.append(Node{QUuid::createUuid().toRfc4122(),path});
        }else if(!b.nodes.isEmpty()){
            FieldChange f;f.type=type;f.added=true;f.value=QByteArray((const char*)raw,fieldWidth(type));
            b.defaults[{b.nodes.last().guid,field}]=f;
        }
    }
};
static bool prepare(const List &list){
    for(const auto &n:list)if(n.path.isEmpty() || n.path.size()>1024 || n.path.contains('\0') || n.guid.size()!=16 ||
        originalOwner(n.guid) || !QtMaterialNode(s.film,n.guid.constData(),n.label(),n.path))return false;
    return true;
}
class Change:public QUndoCommand {
    QString id;
    List before,after;
    bool restoreBefore,restoreAfter;
    FieldMap oldFields,newFields;
    void change(const List &list,bool original,FieldMap &retained,const FieldMap &next){
        QSet<QByteArray> ids;
        for(auto &node:edits.value(id))ids.insert(node.guid);
        retained.clear();
        for(auto it=fieldEdits.constBegin();it!=fieldEdits.constEnd();++it)
            if(ids.contains(it.key().guid))retained.insert(it.key(),it.value());
        for(auto it=retained.constBegin();it!=retained.constEnd();++it){
            auto f=it.value();if(f.added)f=FieldChange();else f.value=f.base;
            applyField(it.key(),f);
        }
        install(id,list,original);
        for(auto it=next.constBegin();it!=next.constEnd();++it)applyField(it.key(),it.value());
    }
public:
    Change(QString model,const Build &b):id(model),before(edits.value(model)),after(b.nodes),
        restoreBefore(!edits.contains(model)),restoreAfter(b.nodes.isEmpty() && originals.value(model).isEmpty()),newFields(b.defaults){
        setText(after.isEmpty()?QObject::tr("Delete Empty Dag"):QObject::tr("Add Override Materials"));
    }
    void redo(){change(after,restoreAfter,oldFields,newFields);}
    void undo(){change(before,restoreBefore,newFields,oldFields);}
};
static QString toggle(const QString &id,QUndoStack &history){
    int h=handle(id);Build build;
    if(h==-1 || !snapshot(id))return QObject::tr("Could not access this model's material list.");
    if(!QtGetMaterials(h,nullptr,0)){
        if(!QtMaterialNames(h,&build,Build::receive) || build.nodes.isEmpty())
            return QObject::tr("No mounted materials were found for this model.");
        if(!prepare(build.nodes))return QObject::tr("Could not create override materials.");
    }
    history.push(new Change(id,build));return {};
}
static void store(QSettings &out){
    out.beginWriteArray("OverrideMaterials",edits.size());int row=0;
    for(auto i=edits.constBegin();i!=edits.constEnd();++i){
        out.setArrayIndex(row++);out.setValue("model",i.key());
        out.beginWriteArray("materials",i->size());int j=0;
        for(auto &n:i.value()){
            out.setArrayIndex(j++);out.setValue("guid",n.guid);out.setValue("path",n.path);
        }
        out.endArray();
    }
    out.endArray();
}
static bool read(QSettings &in,const AddedModels &added,Sets &pending,QSet<QByteArray> &owners){
    int count=in.beginReadArray("OverrideMaterials");
    if(count<0 || count>65536)return false;
    for(int i=0;i<count;++i){
        in.setArrayIndex(i);auto id=in.value("model").toString();
        if(pending.contains(id) || (!added.contains(id) && !s.recorded.contains(id)))return false;
        int n=in.beginReadArray("materials");if(n<0 || n>8192)return false;
        auto &list=pending[id];
        for(int j=0;j<n;++j){
            in.setArrayIndex(j);
            Node node{in.value("guid").toByteArray(),in.value("path").toByteArray()};
            if(owners.contains(node.guid))return false;
            owners.insert(node.guid);list.append(node);
        }
        in.endArray();
        if(!prepare(list))return false;
    }
    in.endArray();return in.status()==QSettings::NoError;
}
static void write(SessionFile::DmxWriter &doc,const dmx::Document &src,QMap<QString,int> models){
    using namespace SessionFile;
    if(edits.isEmpty())return;
    for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeGameModel")models[clipGuid(src[i].guid.data())]=i;
    for(auto it=edits.constBegin();it!=edits.constEnd();++it){
        int model=models.value(it.key(),-1);if(model<0)throw std::runtime_error("Missing material owner.");
        QVector<int> ids;
        for(auto &n:it.value()){
            int node=doc.add("DmeMaterial",n.label(),n.guid);ids<<node;
            if(!fieldEdits.contains({n.guid,"mtlName"}))doc.set(node,"mtlName",5,doc.text(n.path));
            for(auto f=fieldEdits.lowerBound({n.guid,{}});f!=fieldEdits.end() && f.key().guid==n.guid;++f)
                doc.set(node,f.key().name.constData(),f->type,f->type==5?doc.text(f->value):f->value);
        }
        if(model<int(src.nodes.size()))doc.replaceField(src,model,"materials",15,indexList(ids));
        else doc.set(model,"materials",15,indexList(ids));
    }
}
}
