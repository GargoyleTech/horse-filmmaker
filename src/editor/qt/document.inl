#include "doc/session_upgrade.h"
// Binary 5 uses little-endian 32-bit indices even on a 64-bit host.
namespace SessionFile {
static QByteArray word(int value){return QByteArray(reinterpret_cast<const char*>(&value),4);}
static QByteArray real(float value){return QByteArray(reinterpret_cast<const char*>(&value),4);}
static QByteArray flag(bool value){return QByteArray(1,char(value));}
static QByteArray refs(std::initializer_list<int> items){
    QByteArray data=word(int(items.size()));for(int i:items)data+=word(i);return data;
}
class DmxWriter {
    struct Node {int count=0;QByteArray attributes;};
    QMap<QByteArray,int> symbols;
    QByteArray names,headers;
    int symbolCount=0;
    QMap<int,QMap<int,int> > insertions;
    QVector<Node> nodes;
public:
    QMap<int,int> dags;
    QMap<int,QString> transformIds;
    QByteArray text(const QByteArray &str){
        auto it=symbols.constFind(str);
        if(it!=symbols.constEnd())return word(it.value());
        int index=symbolCount++;symbols.insert(str,index);names+=str;names+='\0';return word(index);
    }
    // Preserve every imported index, including duplicate strings and external
    // references. Append new nodes after the last imported node.
    void import(const dmx::Document &src,const QByteArray &data){
        int start=int(src.header.size())+1;
        memcpy(&symbolCount,data.constData()+start,4);
        names=data.mid(start+4,int(src.tableEnd)-start-4);
        // Reuse these strings, or every edit appends its own copies to the
        // saved table. A repeated string keeps its first index.
        symbols.clear();
        int index=0;
        for(qsizetype at=0;at<names.size();++index){
            const QByteArray str(names.constData()+at);
            if(!symbols.contains(str))symbols.insert(str,index);
            at+=str.size()+1;
        }
        headers=data.mid(int(src.tableEnd)+4,int(src.nodes.size())*24);
        for(auto &e:src.nodes){
            Node n;n.count=int(e.attrs.size());n.attributes=data.mid(int(e.begin)+4,int(e.end-e.begin)-4);
            nodes.append(n);
        }
    }
    // Only on a fresh import, before any offsets in this node change.
    void renameProperty(const dmx::Document &src,int id,const dmx::Attr &a,const QByteArray &name){
        auto &node=src[id];
        int start=int(a.data)-5-(a.kind>14?4:0)-int(node.begin)-4;
        if(start<0 || start+4>nodes[id].attributes.size() ||
           nodes[id].attributes.size()!=int(node.end-node.begin)-4)
            throw std::runtime_error("Invalid attribute name offset.");
        nodes[id].attributes.replace(start,4,text(name));
    }
    void removeProperty(const dmx::Document &src,int id,const dmx::Attr &a){
        const auto &node=src[id];
        auto next=&a+1;
        int start=int(a.data)-5-(a.kind>14?4:0);
        int end=next==node.attrs.data()+node.attrs.size()?int(node.end):int(next->data)-5-(next->kind>14?4:0);
        if(start<int(node.begin)+4 || end<=start || end>int(node.end) ||
           nodes[id].attributes.size()!=int(node.end-node.begin)-4)
            throw std::runtime_error("Invalid attribute bounds.");
        nodes[id].attributes.remove(start-int(node.begin)-4,end-start);
        --nodes[id].count;
    }
    void replaceField(const dmx::Document &src,int id,const char *field,int type,const QByteArray &value){
        replaceFieldFrom(src,id,id,field,type,value);
    }
    // A cloned node starts with the source's serialized attributes, so its
    // original offsets come from that source while edits target the clone.
    void replaceFieldFrom(const dmx::Document &src,int source,int target,const char *field,int type,const QByteArray &value){
        auto &e=src[source];auto a=e.find(field);
        if(!a){set(target,field,type,value);return;}
        if(a->kind!=type || (type==15 && !a->strings.empty()))throw std::runtime_error("Unsupported bookmark attribute.");
        int start=int(a->data-e.begin)-4;
        // Attributes are stored consecutively. This also covers one-byte
        // booleans, vector values and variable-length string arrays.
        int len=int(e.end-a->data);
        if(a+1!=e.attrs.data()+e.attrs.size()){
            auto next=a+1;
            len=int(next->data-a->data)-5-(next->kind>14?4:0);
        }
        if(type>14){start-=4;len+=4;}
        if(len<0)throw std::runtime_error("Invalid attribute size.");
        auto &offsets=insertions[target];int delta=0;
        for(auto it=offsets.constBegin();it!=offsets.constEnd() && it.key()<=start;++it)delta+=it.value();
        offsets[start+len]+=value.size()-len;
        nodes[target].attributes.replace(start+delta,len,value);
    }
    void rename(int id,const QByteArray &name){headers.replace(id*24+4,4,text(name));}
    void assignGuid(int id,const QByteArray &guid){
        if(id<0 || id>=nodes.size() || guid.size()!=16)throw std::runtime_error("Invalid element ID.");
        headers.replace(id*24+8,16,guid);
    }
    void appendRefs(const dmx::Document &src,int id,const char *key,const QVector<int> &items){
        const auto &e=src[id];auto a=e.find(key);
        QByteArray data;
        for(int item:items)data+=word(item);
        if(!a){set(id,key,15,word(items.size())+data);return;}
        if(a->kind!=15 || !a->strings.empty())throw std::runtime_error("Unsupported external scene references");
        int start=int(a->data-e.begin)-4;
        auto &offsets=insertions[id];
        int delta=0;
        for(auto it=offsets.constBegin();it!=offsets.constEnd() && it.key()<=start;++it)delta+=it.value();
        offsets[start+int(a->count)*4]+=data.size();start+=delta;
        auto &attr=nodes[id].attributes;
        attr.replace(start-4,4,word(int(a->count)+items.size()));
        attr.insert(start+int(a->count)*4,data);
    }
    int add(const QByteArray &kind,const QByteArray &name,QByteArray guid=QUuid::createUuid().toRfc4122()){
        headers+=text(kind);headers+=text(name);headers+=guid;
        nodes.append(Node());return nodes.size()-1;
    }
    // Copy an imported node after any edits to its attributes. References
    // continue to point at the same dependencies, but its identity is new.
    int duplicateNode(int index){
        if(index<0 || index>=nodes.size())throw std::runtime_error("Invalid element to duplicate.");
        Node copy=nodes[index];
        QByteArray header=headers.mid(index*24,8);
        if(header.size()!=8)throw std::runtime_error("Invalid element header.");
        headers+=header+QUuid::createUuid().toRfc4122();
        nodes.append(copy);return nodes.size()-1;
    }
    void set(int index,const QByteArray &key,int type,const QByteArray &value){
        if(key=="transform" && type==1 && value.size()==4){int t;memcpy(&t,value.constData(),4);dags[t]=index;}
        Node &node=nodes[index];node.attributes+=text(key)+char(type)+value;++node.count;
    }
    // Remove just the verified private graph of a detached rig. All other
    // nodes (including unrelated unreachable ones) retain their GUID and
    // relative order. Only the element references are renumbered.
    void eraseElements(const dmx::Document &src,const QSet<int> &erased){
        if(erased.isEmpty())return;
        QVector<int> map(nodes.size(),-1);
        int count=0;
        for(int i=0;i<nodes.size();++i)if(!erased.contains(i))map[i]=count++;
        if(map[0]!=0 || count+erased.size()!=nodes.size())throw std::runtime_error("Invalid rig graph.");
        QByteArray kept;kept.reserve(24*count);
        for(int i=0;i<nodes.size();++i)if(map[i]>=0){
            const auto &e=src[i];auto &raw=nodes[i].attributes;
            for(auto it=e.attrs.rbegin();it!=e.attrs.rend();++it){
                if(it->refs.empty())continue;
                int pos=int(it->data-e.begin)-4,cursor=pos,ext=0,n=0;
                QByteArray data;
                for(int r:it->refs){
                    if(r==-2){
                        int len=5+int(it->strings.at(ext++).size());
                        data+=raw.mid(cursor,len);cursor+=len;++n;continue;
                    }
                    cursor+=4;
                    if(r>=0 && map.at(r)<0){
                        if(it->kind!=15)throw std::runtime_error("Another object still uses a rig element.");
                        continue;
                    }
                    data+=word(r<0?r:map.at(r));++n;
                }
                if(it->kind==15){pos-=4;data.prepend(word(n));}
                raw.replace(pos,cursor-pos,data);
            }
            kept+=headers.mid(24*i,24);
            if(i!=map[i])nodes[map[i]]=nodes[i];
        }
        headers.swap(kept);nodes.resize(count);
    }
#include "duplicate_graph.inl"
    QByteArray encode(QByteArray format="sfm_session 20")const{
        QByteArray bytes("<!-- dmx encoding binary 5 format "+format+" -->\n");bytes+='\0';
        bytes+=word(symbolCount)+names+word(nodes.size())+headers;
        for(const auto &node:nodes)bytes+=word(node.count)+node.attributes;
        return bytes;
    }
};
#include "default_session.inl"
#include "animation_writer.inl"
static QByteArray orientation(const CameraPose &p){
    const double k=.008726646259971647;
    double sp=sin(k*p.pitch),cp=cos(k*p.pitch),sy=sin(k*p.yaw),cy=cos(k*p.yaw),sr=sin(k*p.roll),cr=cos(k*p.roll);
    return real(sr*cp*cy-cr*sp*sy)+real(cr*sp*cy+sr*cp*sy)+real(cr*cp*sy-sr*sp*cy)+real(cr*cp*cy+sr*sp*sy);
}
static void cameraFields(DmxWriter &doc,int camera,int transform,const CameraPose &cam,const CameraOptics &optics=CameraOptics{}){
    doc.set(camera,"transform",1,word(transform));doc.set(camera,"shape",1,word(-1));
    doc.set(camera,"visible",4,flag(true));doc.set(camera,"children",15,refs({}));
    doc.set(camera,"fieldOfView",3,real(cam.fov));doc.set(camera,"znear",3,real(optics.nearZ));
    doc.set(camera,"aperture",3,real(optics.extra[2]));doc.set(camera,"shutterSpeed",7,word(optics.shutterTicks));
    doc.set(camera,"zfar",3,real(optics.farZ));doc.set(camera,"focalDistance",3,real(cam.focus));
    doc.set(camera,"eyeSeparation",3,real(optics.extra[7]));
    doc.set(camera,"zeroParallaxDistance",3,real(optics.extra[8]));
    doc.set(camera,"SSAOBias",3,real(optics.extra[4]));doc.set(camera,"SSAOStrength",3,real(optics.extra[5]));doc.set(camera,"SSAORadius",3,real(optics.extra[6]));
    doc.set(camera,"bloomWidth",3,real(optics.extra[3]));
    doc.set(camera,"toneMapScale",3,real(optics.extra[0]));doc.set(camera,"bloomScale",3,real(optics.extra[1]));
    doc.set(transform,"position",10,real(cam.x)+real(cam.y)+real(cam.z));doc.set(transform,"orientation",13,orientation(cam));
}
static QByteArray build(const QString &name,const QString &map,float fps,int seconds,CameraPose cam){
    DmxWriter doc;
    defaultSession(doc,name,map,fps,seconds*10000);
    int scene=doc.add("DmeDag","scene");
    int origin=doc.add("DmeTransform","unnamed");
    int camera=doc.add("DmeCamera","camera1");
    int transform=doc.add("DmeTransform","unnamed");
    doc.set(scene,"children",15,refs({camera}));doc.set(scene,"visible",4,flag(true));
    doc.set(scene,"transform",1,word(origin));doc.set(scene,"shape",1,word(-1));
    doc.set(origin,"position",10,real(0)+real(0)+real(0));doc.set(origin,"orientation",13,real(0)+real(0)+real(0)+real(1));
    cameraFields(doc,camera,transform,cam);
    int set=doc.add("DmeAnimationSet","camera1");
    doc.set(set,"camera",1,word(camera));
    ChannelWriter writer(doc,"camera1");
    writer.transform(transform,"transform",real(cam.x)+real(cam.y)+real(cam.z),orientation(cam));
    writer.lens(camera,cam);
    int clip=writer.finish(set,0,seconds*10000);
    int group=channelTrack(doc,QVector<int>()<<clip);
    doc.set(13,"trackGroups",15,refs({group}));doc.set(13,"animationSets",15,refs({set}));
    return doc.encode();
}
// Some older sessions store a BSP filename. IEngineTool expects the
// level relative to maps/ with no extension, as in the map picker.
static QByteArray levelName(QByteArray name){
    const auto normalized=sfm_core::normalizeLevelName(std::string_view(name.constData(),size_t(name.size())));
    return QByteArray(normalized.data(),int(normalized.size()));
}
static QString validate(const QByteArray &data,QString &map){
    std::string mapUtf8;
    const auto err=sfm_core::validateSessionBytes(reinterpret_cast<const uint8_t*>(data.constData()),size_t(data.size()),mapUtf8);
    if(!err.empty())return QString::fromUtf8(err.data(),int(err.size()));
    map=QString::fromUtf8(mapUtf8.data(),int(mapUtf8.size()));
    return QString();
}
static QString writeBytes(const QString &dest,const QByteArray &data){
    if(QFile::exists(dest))return QObject::tr("Choose a new name. A file already exists there.");
    QTemporaryFile out(dest+".XXXXXX");
    if(!out.open() || out.write(data)!=data.size() || !out.flush())return out.errorString();
    out.close();
    if(!out.rename(dest))return out.errorString();
    out.setAutoRemove(false);return QString();
}
static QString writeNew(const QString &dest,const QByteArray &data){
    QString map;QString err=validate(data,map);if(!err.isEmpty())return err;
    return writeBytes(dest,data);
}
} // namespace SessionFile
#include "maps.inl"
