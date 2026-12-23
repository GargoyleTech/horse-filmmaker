// Standalone binary 5 definition graphs. Imported sessions keep their
// original nodes untouched. Each edited graph gets private IDs at every
// level so loading it cannot replace a running effect or a mounted PCF.
static int particleRevision=0;
namespace ParticleDefs {
using namespace SessionFile;
struct Definition {
    QByteArray bytes,uid;
    QString name;
};
using Library=QMap<QString,Definition>;
static Library original,edited;
static IMovieParticleInstances *client=nullptr;
static IMovieParticleFactories *factories=nullptr;
static QByteArray raw(dmx::View v){return QByteArray(v.data(),int(v.size()));}
static Definition get(const QString &id){return edited.value(id,original.value(id));}
static int copyNode(DmxWriter &out,const dmx::Document &src,const QByteArray &data,int index,
                    QMap<int,int> &indices,int depth=0,QVector<int> *published=nullptr){
    if(index<0 || depth>64 || indices.size()>16384)throw std::runtime_error("Invalid particle reference.");
    if(indices.contains(index)){
        if(indices[index]<0)throw std::runtime_error("Cyclic particle definition.");
        return indices[index];
    }
    auto &node=src[index];
    bool def=node.type=="DmeParticleSystemDefinition";
    if(!def && (depth==0 || (node.type!="DmeParticleChild" && node.type!="DmeParticleOperator" && node.type!="DmElement")))
        throw std::runtime_error("Unexpected particle element.");
    indices[index]=-1;
    int dst=out.add(raw(node.type),raw(node.name));
    if(def){
        // Session instances resolve by GUID. A PCF must also be discoverable
        // through the name dictionary, including all child definitions.
        if(published)published->append(dst);
        out.set(dst,"preventNameBasedLookup",4,flag(!published));
    }
    for(auto &attr:node.attrs){
        auto key=raw(attr.name);
        if(def && key.toLower()=="preventnamebasedlookup")continue;
        if(published && key.toLower()=="name" && attr.kind==5)continue;
        QByteArray value;
        if(attr.base()==1){
            if(attr.kind==15)value+=word(int(attr.count));
            for(int r:attr.refs){
                if(r==-2)throw std::runtime_error("External particle reference.");
                value+=word(r<0?-1:copyNode(out,src,data,r,indices,depth+1,published));
            }
        }else if(attr.kind==5)value=out.text(raw(attr.strings.at(0)));
        else{
            auto next=&attr+1;
            int end=next==node.attrs.data()+node.attrs.size()?int(node.end):
                int(next->data)-5-(next->kind>14?4:0);
            int start=int(attr.data)-(attr.kind>14?4:0);
            value=data.mid(start,end-start);
        }
        out.set(dst,key,attr.kind,value);
    }
    indices[index]=dst;
    return dst;
}
static int append(DmxWriter &out,const dmx::Document &src,const QByteArray &bytes,int root){
    QMap<int,int> indices;
    return copyNode(out,src,bytes,root,indices);
}
static Definition extract(const dmx::Document &src,const QByteArray &bytes,int root){
    DmxWriter out;append(out,src,bytes,root);
    auto data=out.encode("dmx 1");
    dmx::Document doc(dmx::Bytes(data.begin(),data.end()));
    return {data,raw(doc[0].guid),QString::fromUtf8(raw(doc[0].name))};
}
static Definition read(const QByteArray &data){
    dmx::Document src(dmx::Bytes(data.begin(),data.end()));
    return extract(src,data,0);
}
static void reset(){
    edited.clear();original.clear();
    if(!s.basis.contains("DmeParticleSystemDefinition"))return;
    try{
        dmx::Document src(dmx::Bytes(s.basis.begin(),s.basis.end()));
        for(auto &n:src.nodes)if(n.type=="DmeGameParticleSystem" && n.ref("particleSystemDefinition")>=0){
            try{original[clipGuid(n.guid.data())]=extract(src,s.basis,n.ref("particleSystemDefinition"));}
            catch(const std::exception &){continue;}
        }
    }catch(const std::exception &){}
}
static Definition snapshot(const QString &effect){
    QByteArray data;
    if(!client || !client->Snapshot(effect.toUtf8(),&data,[](void *ctx,const void *p,int n){
        *static_cast<QByteArray*>(ctx)=QByteArray((const char*)p,n);
    }))throw std::runtime_error("The particle client could not copy this effect.");
    return read(data);
}
static int write(DmxWriter &doc,const Definition &def){
    if(def.bytes.isEmpty())return -1;
    dmx::Document graph(dmx::Bytes(def.bytes.begin(),def.bytes.end()));
    return append(doc,graph,def.bytes,0);
}
// The definition editor changes values, preserving the graph structure.
// Reuse private nodes on save to keep IDs stable across repeated edits.
// A shared graph is copied so other systems retain the original values.
static bool updatePrivate(DmxWriter &out,const dmx::Document &src,int owner,const Definition &value){
    int root=src[owner].ref("particleSystemDefinition");
    if(root<0)return false;
    dmx::Document graph(dmx::Bytes(value.bytes.begin(),value.bytes.end()));
    QMap<int,int> nodes;
    QSet<int> targets;
    QList<QPair<int,int>> work;work<<qMakePair(0,root);
    while(!work.isEmpty()){
        auto item=work.takeLast();
        int a=item.first,b=item.second;
        if(nodes.contains(a)){if(nodes[a]!=b)return false;continue;}
        if(targets.contains(b) || graph[a].type!=src[b].type || graph[a].name!=src[b].name)return false;
        nodes[a]=b;targets.insert(b);
        for(auto &field:graph[a].attrs){
            auto old=src[b].find(field.name);
            if(field.name=="preventNameBasedLookup" && !old)continue;
            if(!old || old->kind!=field.kind || field.refs.size()!=old->refs.size())return false;
            for(size_t i=0;i<field.refs.size();++i){
                int x=field.refs[i],y=old->refs[i];
                if(x>=0 && y>=0)work<<qMakePair(x,y);
                else if(x!=y)return false;
            }
        }
    }
    for(int i=0;i<int(src.nodes.size());++i)if(!targets.contains(i))
        for(auto &field:src[i].attrs){
            if(i==owner && field.name=="particleSystemDefinition")continue;
            for(int ref:field.refs)if(targets.contains(ref))return false;
        }
    for(auto it=nodes.constBegin();it!=nodes.constEnd();++it){
        for(auto &field:graph[it.key()].attrs){
            if(!fieldWidth(field.kind) && field.kind!=5)continue;
            QByteArray payload=field.kind==5?out.text(raw(field.strings.at(0))):
                value.bytes.mid(int(field.data),fieldWidth(field.kind));
            out.replaceField(src,it.value(),raw(field.name).constData(),field.kind,payload);
        }
    }
    return true;
}
static void writeExisting(DmxWriter &doc,const dmx::Document &src){
    if(edited.isEmpty())return;
    for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeGameParticleSystem"){
        auto id=clipGuid(src[i].guid.data());
        if(!edited.contains(id))continue;
        if(!updatePrivate(doc,src,i,edited.value(id)))
            doc.replaceField(src,i,"particleSystemDefinition",1,word(write(doc,edited.value(id))));
        doc.replaceField(src,i,"particleSystemType",5,doc.text(""));
    }
}
static void store(QSettings &out){
    out.beginGroup("ParticleInstances");
    for(auto it=edited.constBegin();it!=edited.constEnd();++it)
        if(particles.contains(it.key()))out.setValue(it.key(),it.value().bytes);
    out.endGroup();
}
static bool restore(QSettings &in,Library &next,const QStringList &additions){
    in.beginGroup("ParticleInstances");
    bool valid=true;
    try{
        foreach(QString id,in.childKeys()){
            if(!additions.contains(id) && (!particles.contains(id) || particles[id].added)){valid=false;break;}
            next[id]=read(in.value(id).toByteArray());
        }
    }catch(const std::exception &){valid=false;}
    in.endGroup();return valid;
}
class Change:public QUndoCommand {
    QString id;
    Definition before,after;
    void set(const Definition &value){
        if(value.bytes.isEmpty())edited.remove(id);else edited[id]=value;
        ++particleRevision;++s.revision;
    }
public:
    Change(QString key,Definition value):id(key),before(edited.value(id)),after(value){
        setText(get(key).bytes.isEmpty()?QObject::tr("Instance Particle System"):QObject::tr("Edit Particle System Definition"));
    }
    void undo(){set(before);}
    void redo(){set(after);}
};
}
void QtParticleInstances(IMovieParticleInstances *client){ParticleDefs::client=client;}
void QtParticleFactories(IMovieParticleFactories *client){ParticleDefs::factories=client;}
bool QtParticleData(int handle,const void *element,const void *&uid,const void *&bytes,int &size){
    if(ParticleDefs::edited.isEmpty() && ParticleDefs::original.isEmpty())return false;
    auto id=clipGuid(element);
    if(!particles.contains(id))for(auto &p:particles)if(p.added && p.handle==handle){id=p.id;break;}
    auto def=ParticleDefs::get(id);
    if(def.bytes.isEmpty())return false;
    uid=def.uid.constData();bytes=def.bytes.constData();size=def.bytes.size();
    return true;
}
