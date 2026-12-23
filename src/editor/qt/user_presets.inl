#include "adjustment_counts.h"
// Editable presets use model GUIDs and controller names. Layer IDs are
// resolved on demand so copied shots and generated sets can be rebound.
namespace UserPresets {
using Weights=QMap<QString,float>;
struct Pose {
    QString name;
    Weights weights;
    QString id;
    // Store each mask independently. A pose can contain just position,
    // just orientation, or both for a given transform control.
    QMap<QString,QByteArray> bones[2];
    // Times are signed 1/10000 s offsets from the playhead in shot space.
    QMap<QString,Samples> animation[3];
    QString anchor;
    QByteArray anchorPosition,anchorOrientation;
    bool separateAnchor=false;
    // Legacy balance belongs to the unsplit value. Do not expand it until
    // the destination model is known, as the neutral can vary per side.
    Weights balances;
    // World reference tracks also exist when the anchor is a selected control.
    Samples anchorSamples[2];
    bool anchored()const{return !anchor.isEmpty();}
    bool sharedAnchor()const{
        return anchored() && !separateAnchor && (animated()?animation[1].contains(anchor):bones[0].contains(anchor));
    }
    bool animated()const{return !animation[0].isEmpty() || !animation[1].isEmpty() || !animation[2].isEmpty();}
    bool empty()const{return weights.isEmpty() && bones[0].isEmpty() && bones[1].isEmpty() && !animated();}
};
struct Group {QString name;QVector<Pose> poses;QString id;bool visible=true,shared=false,readOnly=false;};
using Groups=QVector<Group>;
using Books=QMap<QString,Groups>;
static Books base,edits,protectedGroups;
static QSet<QString> metadataOnly,sceneTransformGroups;
static QSet<QString> models;
static int revision=0;
static QString nameOf(const dmx::Element &e){return QString::fromUtf8(e.name.data(),int(e.name.size()));}
static bool validName(const QString &name){
    if(name.trimmed().isEmpty() || name.size()>256)return false;
    for(auto c:name)if(!c.isPrint())return false;
    return true;
}
template<class T> static int find(const QVector<T> &items,const QString &name){
    for(int i=0;i<items.size();++i)if(!items[i].name.compare(name,Qt::CaseInsensitive))return i;
    return -1;
}
static Groups current(QString model){return edits.contains(model)?edits.value(model):base.value(model);}
static QString idOf(const dmx::Element &e){return clipGuid(e.guid.data());}
static const char *boneField(int part){return part?"valueOrientation":"valuePosition";}
static bool validBone(int part,const QByteArray &raw){
    if((part!=0 && part!=1) || raw.size()!=(part?16:12))return false;
    double norm=0;
    for(int offset=0;offset<raw.size();offset+=4){
        float f;memcpy(&f,raw.constData()+offset,4);
        if(!qIsFinite(f))return false;
        norm+=double(f)*f;
    }
    return !part || qAbs(norm-1.)<=.0001;
}
static int sampleWidth(int part){return part==0?1:part==1?3:4;}
static bool validSamples(int part,const Samples &samples){
    if(part<0 || part>2 || samples.isEmpty())return false;
    int last=INT_MIN;
    for(const auto &key:samples){
        if(key.tick<=last || key.tick==INT_MAX)return false;
        last=key.tick;
        double length=0;
        for(int j=0;j<sampleWidth(part);++j){
            float f=key.v[j];
            if(!qIsFinite(f) || (!part && (f<0 || f>1)))return false;
            length+=double(f)*f;
        }
        if(part==2 && qAbs(length-1.)>.0001)return false;
    }
    return true;
}
static bool validPose(const Pose &p){
    for(auto it=p.balances.cbegin();it!=p.balances.cend();++it){
        if(!p.weights.contains(it.key()) || !qIsFinite(it.value()) || it.value()<0 || it.value()>1)return false;
        // Prefixes are reserved by the flattened channel representation.
        auto key=it.key().toLower();
        if(key.startsWith("left_") || key.startsWith("right_") || key.startsWith("multi_"))return false;
    }
    // Retail Add Phoneme Group creates named, unassigned static slots.
    if(!validName(p.name) || (p.empty() && (p.anchored() || !p.name.startsWith("p_",Qt::CaseInsensitive))))return false;
    if(!p.anchored() && p.separateAnchor)return false;
    if((!p.anchored() || p.animated()) && (!p.anchorPosition.isEmpty() || !p.anchorOrientation.isEmpty()))return false;
    if((!p.anchored() || !p.animated()) && (!p.anchorSamples[0].isEmpty() || !p.anchorSamples[1].isEmpty()))return false;
    if(p.anchored()){
        if(!validName(p.anchor))return false;
        if(p.animated()){
            if(p.animation[1].keys()!=p.animation[2].keys())return false;
            for(int part=0;part<2;++part){
                if(!validSamples(part+1,p.anchorSamples[part]))return false;
                if(p.sharedAnchor() && p.animation[part+1].value(p.anchor)!=p.anchorSamples[part])return false;
            }
        }else{
            if(!validBone(0,p.anchorPosition) || !validBone(1,p.anchorOrientation) ||
               p.bones[0].keys()!=p.bones[1].keys())return false;
            if(p.sharedAnchor() && (p.bones[0].value(p.anchor)!=p.anchorPosition ||
                                    p.bones[1].value(p.anchor)!=p.anchorOrientation))return false;
        }
        if(p.sharedAnchor())for(auto prefix:{"","left_","right_","multi_"}){
            auto key=QString::fromLatin1(prefix)+p.anchor;
            if(p.weights.contains(key) || p.animation[0].contains(key))return false;
        }
    }
    if(p.animated()){
        if(!p.weights.isEmpty() || !p.bones[0].isEmpty() || !p.bones[1].isEmpty())return false;
        for(int part=0;part<3;++part)
            for(auto it=p.animation[part].constBegin();it!=p.animation[part].constEnd();++it)
                if(!validName(it.key()) || !validSamples(part,it.value()))return false;
        return true;
    }
    for(auto it=p.weights.constBegin();it!=p.weights.constEnd();++it)
        if(!validName(it.key()) || !qIsFinite(it.value()) || it.value()<0 || it.value()>1)return false;
    for(int part=0;part<2;++part)
        for(auto it=p.bones[part].constBegin();it!=p.bones[part].constEnd();++it)
            if(!validName(it.key()) || !validBone(part,it.value()))return false;
    return true;
}
// movieobjects/dmeanimationset.h defines separate pairs per channel.
// Unrecognized fields invalidate editing of the containing group so an
// unrelated save cannot silently turn a richer preset into a partial one.
struct TrackField {const char *values,*times,*prefix;int part,kind;};
static const TrackField trackFields[]={
    {"values","times","",0,17},
    {"leftValues","leftTimes","left_",0,17},
    {"rightValues","rightTimes","right_",0,17},
    {"valuePositions","timePositions","",1,24},
    {"valueOrientations","timeOrientations","",2,27}
};
static bool readAnimation(const dmx::Document &doc,const dmx::Element &e,const QString &name,Pose &pose){
    int pairs=0;
    for(const auto &field:trackFields){
        auto v=e.find(field.values),t=e.find(field.times);
        if(!v && !t)continue;
        if(!v || !t || v->kind!=field.kind || t->kind!=21 || !v->count || t->count!=v->count)return false;
        if(field.part==0 && !*field.prefix &&
           (name.startsWith("left_",Qt::CaseInsensitive) || name.startsWith("right_",Qt::CaseInsensitive)))return false;
        auto id=QString::fromLatin1(field.prefix)+name;
        auto &tracks=pose.animation[field.part];
        if(tracks.contains(id))return false;
        Samples keys;keys.reserve(int(t->count));
        for(size_t i=0;i<t->count;++i){
            PoseKey k={};k.tick=int(doc.number(*t,i));
            for(int j=0;j<sampleWidth(field.part);++j)k.v[j]=float(doc.number(*v,i,j));
            keys.append(k);
        }
        tracks.insert(id,keys);++pairs;
    }
    return pairs && 2*pairs==int(e.attrs.size());
}
static bool groupMetadata(const dmx::Document &doc,int id,Group &group){
    if(id<0 || doc[id].type!="DmePresetGroup")return false;
    auto name=nameOf(doc[id]);
    if(!validName(name) || !name.compare("Procedural",Qt::CaseInsensitive))return false;
    auto flag=[&](const char *key,bool fallback){
        const auto *a=doc[id].find(key);
        return a && a->kind==4?doc.number(*a)!=0:fallback;
    };
    group={name,{},idOf(doc[id]),flag("visible",true),flag("shared",false),flag("readonly",false)};
    return true;
}
static bool readGroup(const dmx::Document &doc,int g,Group &group,const QVector<int> &owners,bool inspect=false){
    if(!groupMetadata(doc,g,group) || (!inspect && (owners[g]!=1 || group.readOnly)))return false;
    auto readable=[&](int i){
        if(i<0 || (!inspect && owners[i]!=1))return false;
        if(!inspect)for(auto key:{"readonly","shared"}){
            const auto *field=doc[i].find(key);
            if(field && (field->kind!=4 || doc.number(*field)))return false;
        }
        return true;
    };
    for(auto key:{"visible","shared","readonly"})if(auto a=doc[g].find(key))if(a->kind!=4)return false;
    if(auto a=doc[g].find("presets"))if(a->kind!=15 || !a->strings.empty())return false;
    for(int p:doc[g].refs("presets")){
        if(!readable(p) || doc[p].type!="DmePreset")return false;
        if(auto field=doc[p].find("procedural"))
            if((field->kind!=2 && field->kind!=4) || doc.number(*field))return false;
        auto animated=doc[p].find("animated");
        if(animated && animated->kind!=4)return false;
        bool motion=doc.num(p,"animated")!=0;
        Pose pose{nameOf(doc[p]),{},idOf(doc[p])};
        if(!validName(pose.name) || find(group.poses,pose.name)>=0)return false;
        int anchor=doc[p].ref("anchor");
        if(auto a=doc[p].find("anchor"))if(a->kind!=1 || anchor<-1)return false;
        if(auto a=doc[p].find("controlValues"))if(a->kind!=15 || !a->strings.empty())return false;
        const auto &controls=doc[p].refs("controlValues");
        if(anchor>=0){
            const auto &node=doc[anchor];
            if(node.type!="DmElement" || node.attrs.size()!=(motion?4:2))return false;
            pose.anchor=nameOf(node);
            if(!validName(pose.anchor))return false;
            pose.separateAnchor=std::find(controls.begin(),controls.end(),anchor)==controls.end();
            // Only the two references from this very preset may alias.
            if(!inspect && owners[anchor]!=(pose.separateAnchor?1:2))return false;
            if(motion){
                // A separate reference is not a target, even when names match.
                Pose reference;
                if(!readAnimation(doc,node,pose.anchor,reference))return false;
                for(int part=0;part<2;++part)
                    pose.anchorSamples[part]=reference.animation[part+1].value(pose.anchor);
            }else for(int part=0;part<2;++part){
                auto a=node.find(boneField(part));if(!a || a->kind!=(part?13:10))return false;
                auto &raw=part?pose.anchorOrientation:pose.anchorPosition;
                for(int j=0;j<(part?4:3);++j)raw+=SessionFile::real(float(doc.number(*a,0,j)));
            }
        }
        QSet<QString> names;
        for(int c:controls){
            if(c<0 || (c!=anchor && !readable(c)) || doc[c].type!="DmElement")return false;
            auto &e=doc[c];QString name=nameOf(e);
            if(!validName(name) || e.attrs.empty() || names.contains(name.toLower()))return false;
            names.insert(name.toLower());
            if(motion){
                if(c==anchor){
                    for(int part=0;part<2;++part)pose.animation[part+1].insert(name,pose.anchorSamples[part]);
                }else if(!readAnimation(doc,e,name,pose))return false;
                continue;
            }
            for(auto &a:e.attrs){
                if(a.name=="valuePosition" || a.name=="valueOrientation"){
                    int part=a.name=="valueOrientation";
                    if(a.kind!=(part?13:10) || pose.bones[part].contains(name))return false;
                    QByteArray raw;
                    for(int j=0;j<(part?4:3);++j)raw+=SessionFile::real(float(doc.number(a,0,j)));
                    pose.bones[part].insert(name,raw);
                    continue;
                }
                if(a.kind!=3)return false;
                QString key;
                if(a.name=="value")key=name;
                else if(a.name=="leftValue")key="left_"+name;
                else if(a.name=="rightValue")key="right_"+name;
                else if(a.name=="multilevel")key="multi_"+name;
                else if(a.name=="balance"){
                    auto value=e.find("value");
                    if(!value || value->kind!=3 || pose.balances.contains(name))return false;
                    pose.balances.insert(name,float(doc.number(a)));
                    continue;
                }else return false;
                float v=doc.number(a);
                if(!qIsFinite(v) || v<0 || v>1 || pose.weights.contains(key))return false;
                pose.weights[key]=v;
            }
        }
        if((motion && !pose.animated()) || !validPose(pose))return false;
        group.poses.append(pose);
    }
    return true;
}
static int presetOwner(const dmx::Element &e){
    if(e.type!="DmeAnimationSet")return -1;
    int result=-1;
    for(auto field:{"gameModel","camera","light"}){
        int id=e.ref(field);
        if(id<0)continue;
        if(result>=0)return -1;
        result=id;
    }
    return result;
}
static void reset(){
    edits.clear();base.clear();models.clear();protectedGroups.clear();metadataOnly.clear();sceneTransformGroups.clear();++revision;
    if(!s.basis.contains("DmeAnimationSet"))return;
    try{
        dmx::Document doc(dmx::Bytes(s.basis.begin(),s.basis.end()));
        QSet<QString> ambiguous,incomplete;
        // An external reference to a value would make an in-place edit
        // change another preset too. Leave those groups in their source graph.
        const auto owners=SceneTree::referenceCounts(doc);
        for(auto &e:doc.nodes)if(int owner=presetOwner(e);owner>=0){
            QString model=idOf(doc[owner]);
            if(models.contains(model)){ambiguous.insert(model);continue;}
            models.insert(model);
            for(int g:e.refs("presetGroups")){
                Group group;
                if(readGroup(doc,g,group,owners)){
                    // Older adjustments could not edit these groups. Record
                    // their identities so old snapshots cannot delete them.
                    if(e.ref("gameModel")<0 && std::any_of(group.poses.cbegin(),group.poses.cend(),[](const Pose &p){
                        return p.anchored() || !p.bones[0].isEmpty() || !p.bones[1].isEmpty() ||
                               !p.animation[1].isEmpty() || !p.animation[2].isEmpty();
                    }))sceneTransformGroups.insert(group.id);
                    base[model].append(group);
                    continue;
                }
                if(!readGroup(doc,g,group,owners,true)){
                    if(!groupMetadata(doc,g,group))continue;
                    for(int pose:doc[g].refs("presets")){
                        if(pose<0 || doc[pose].type!="DmePreset")continue;
                        auto name=nameOf(doc[pose]);
                        if(validName(name))group.poses.append(Pose{name});
                    }
                    incomplete.insert(group.id);
                }
                protectedGroups[model].append(group);
            }
        }
        for(const auto &m:ambiguous){base.remove(m);models.remove(m);protectedGroups.remove(m);}
        for(const auto &groups:protectedGroups)
            for(const auto &group:groups)
                if(incomplete.contains(group.id))metadataOnly.insert(group.id);
    }catch(const std::exception &){base.clear();models.clear();protectedGroups.clear();metadataOnly.clear();}
}
class Change:public QUndoCommand {
    QString model;
    Groups before,after;
    bool wasEdited;
public:
    Change(QString m,const Groups &value,QString title):model(m),before(current(m)),after(value),wasEdited(edits.contains(m)){setText(title);}
    void undo(){if(wasEdited)edits[model]=before;else edits.remove(model);++revision;++s.revision;}
    void redo(){edits[model]=after;++revision;++s.revision;}
};
static int bookVersion(const Group &group){
    for(const auto &pose:group.poses)if(pose.animated() && pose.anchored())return 7;
    for(const auto &pose:group.poses)if(!pose.balances.isEmpty())return 5;
    if(!group.visible || group.shared)return 4;
    for(const auto &pose:group.poses)if(pose.empty())return 4;
    int version=0;
    for(const auto &p:group.poses){
        if(p.anchored())return 3;
        if(p.animated())version=2;
        if(!version && (!p.bones[0].isEmpty() || !p.bones[1].isEmpty()))version=1;
    }
    return version;
}
static void storeSamples(QDataStream &stream,int part,const Samples &keys){
    stream<<qint32(keys.size());
    for(const auto &k:keys){
        stream<<qint32(k.tick);
        stream.writeRawData(reinterpret_cast<const char*>(k.v),4*sampleWidth(part));
    }
}
static bool readSamples(QDataStream &stream,int part,Samples &keys){
    int width=4*sampleWidth(part);
    qint32 n=0;stream>>n;
    if(n<=0 || qint64(n)*(width+4)>stream.device()->bytesAvailable())return false;
    keys.reserve(n);
    for(int j=0;j<n;++j){
        PoseKey key={};qint32 tick=0;stream>>tick;key.tick=tick;
        if(stream.readRawData(reinterpret_cast<char*>(key.v),width)!=width)return false;
        keys.append(key);
    }
    return stream.status()==QDataStream::Ok;
}
static void storeTracks(QDataStream &stream,const Pose &p){
    for(int part=0;part<3;++part){
        const auto &tracks=p.animation[part];
        stream<<qint32(tracks.size());
        for(auto it=tracks.constBegin();it!=tracks.constEnd();++it){
            stream<<it.key();
            storeSamples(stream,part,it.value());
        }
    }
}
static bool readTracks(QDataStream &stream,Pose &p){
    for(int part=0;part<3;++part){
        qint32 count=0;stream>>count;
        if(count<0 || count>65536)return false;
        for(int i=0;i<count;++i){
            QString name;stream>>name;
            if(!validName(name) || p.animation[part].contains(name) ||
               !readSamples(stream,part,p.animation[part][name]))return false;
        }
    }
    return stream.status()==QDataStream::Ok;
}
static void store(QSettings &out,const QSet<QString> &createdScene={}){
    out.beginGroup("FacialPresets");
    for(auto m:edits.keys()){
        if(!models.contains(m) && !addedModels.contains(m) && !createdScene.contains(m))continue;
        QByteArray data;QDataStream stream(&data,QIODevice::WriteOnly);
        const auto &book=edits.constFind(m).value();
        // Original books start with a non-negative group count. A negative
        // marker also records intentional removal of the last transform
        // (-1), animated pose (-2) or static anchor (-3).
        int version=0;
        QMap<QString,QString> origins;
        for(const auto &g:base.value(m)){
            if(sceneTransformGroups.contains(g.id))version=qMax(version,6);
            version=qMax(version,bookVersion(g));
            for(const auto &p:g.poses)origins.insert(p.id,g.id);
        }
        // A transfer is a complete book edit. Older versions may merge
        // omitted groups back into the book, giving a pose two owners.
        for(const auto &g:book)for(const auto &p:g.poses)
            if(!p.id.isEmpty() && origins.value(p.id)!=g.id)version=qMax(version,4);
        for(const auto &g:book)version=qMax(version,bookVersion(g));
        if(version)stream<<qint32(-version);
        stream<<qint32(book.size());
        for(auto &g:book){
            stream<<g.name<<g.id<<qint32(g.poses.size());
            if(version>=4)stream<<g.visible<<g.shared;
            for(auto &p:g.poses){
                stream<<p.name<<p.id<<p.weights;
                if(version)stream<<p.bones[0]<<p.bones[1];
                if(version>=2)storeTracks(stream,p);
                if(version>=3)stream<<p.anchor<<p.anchorPosition<<p.anchorOrientation<<p.separateAnchor;
                if(version>=5)stream<<p.balances;
                // Version 7 stores only independent reference tracks. Shared
                // references are reconstructed from the selected control.
                if(version>=7 && p.animated() && p.anchored() && !p.sharedAnchor())
                    for(int part=0;part<2;++part)storeSamples(stream,part+1,p.anchorSamples[part]);
            }
        }
        out.setValue(m,data);
    }
    out.endGroup();
}
static bool read(QSettings &in,const AddedModels &added,Books &books,const QSet<QString> &createdScene={}){
    in.beginGroup("FacialPresets");
    for(auto m:in.childKeys()){
        if(!models.contains(m) && !added.contains(m) && !createdScene.contains(m))return false;
        auto data=in.value(m).toByteArray();
        QDataStream stream(&data,QIODevice::ReadOnly);
        AdjustmentCounts counts;
        qint32 n=0;stream>>n;
        int version=n>=-7 && n<0?-n:0;
        if(version)stream>>n;
        if(!counts.outer(stream,n,4096))return false;
        auto &book=books[m];QSet<QString> used;
        QMap<QString,QString> parents;
        for(auto &g:base.value(m)){
            parents.insert(g.id,"group");for(auto &p:g.poses)parents.insert(p.id,version>=4?QStringLiteral("pose"):g.id);
        }
        auto accept=[&](QString id,QString parent){
            if(id.isEmpty())return true;
            if(used.contains(id) || !parents.contains(id) || parents.value(id)!=parent)return false;
            used.insert(id);return true;
        };
        for(int i=0;i<n;++i){
            Group g;qint32 count=0;stream>>g.name>>g.id>>count;
            if(version>=4)stream>>g.visible>>g.shared;
            if(!counts.read(stream,count,4096) || !validName(g.name) || !accept(g.id,"group") || find(book,g.name)>=0)return false;
            for(int j=0;j<count;++j){
                Pose p;stream>>p.name>>p.id>>p.weights;
                if(version)stream>>p.bones[0]>>p.bones[1];
                if(version>=2 && !readTracks(stream,p))return false;
                if(version>=3)stream>>p.anchor>>p.anchorPosition>>p.anchorOrientation>>p.separateAnchor;
                if(version>=5)stream>>p.balances;
                if(version>=7 && p.animated() && p.anchored()){
                    for(int part=0;part<2;++part){
                        if(p.sharedAnchor())p.anchorSamples[part]=p.animation[part+1].value(p.anchor);
                        else if(!readSamples(stream,part+1,p.anchorSamples[part]))return false;
                    }
                }
                if(stream.status()!=QDataStream::Ok || !validPose(p) || !accept(p.id,version>=4?QStringLiteral("pose"):g.id) || find(g.poses,p.name)>=0)return false;
                g.poses.append(p);
            }
            book.append(g);
        }
        if(stream.status()!=QDataStream::Ok || !stream.atEnd())return false;
        // Older editors omitted groups containing unsupported pose types.
        // Keep those groups intact when restoring old adjustments.
        if(version<7)for(const auto &g:base.value(m)){
            if(bookVersion(g)<=version && !(version<6 && sceneTransformGroups.contains(g.id)))continue;
            if(used.contains(g.id) || find(book,g.name)>=0)return false;
            for(const auto &p:g.poses)if(used.contains(p.id))return false;
            book.append(g);
        }
    }
    in.endGroup();return true;
}
struct Value {int kind;QByteArray raw;};
using Attributes=QMap<QString,Value>;
using Values=QMap<QString,Attributes>;
static void trackAttributes(Attributes &attrs,const TrackField &field,const Samples &samples){
    QByteArray times=SessionFile::word(samples.size()),values=times;
    for(const auto &k:samples){
        times+=SessionFile::word(k.tick);
        values.append(reinterpret_cast<const char*>(k.v),4*sampleWidth(field.part));
    }
    attrs[field.values]={field.kind,values};
    attrs[field.times]={21,times};
}
static Attributes anchorFields(const Pose &pose){
    Attributes result;
    for(int part=0;part<2;++part){
        if(pose.animated())trackAttributes(result,trackFields[part+3],pose.anchorSamples[part]);
        else result[boneField(part)]={part?13:10,part?pose.anchorOrientation:pose.anchorPosition};
    }
    return result;
}
static Values fields(const Pose &pose){
    Values result;
    for(int part=0;part<3;++part){
        const auto &tracks=pose.animation[part];
        for(auto it=tracks.constBegin();it!=tracks.constEnd();++it){
            QString name=it.key();
            int index=part?part+2:0;
            if(!part && name.startsWith("left_",Qt::CaseInsensitive)){index=1;name=name.mid(5);}
            if(!part && !index && name.startsWith("right_",Qt::CaseInsensitive)){index=2;name=name.mid(6);}
            trackAttributes(result[name],trackFields[index],it.value());
        }
    }
    for(auto it=pose.balances.cbegin();it!=pose.balances.cend();++it)
        result[it.key()]["balance"]={3,SessionFile::real(it.value())};
    const auto &weights=pose.weights;
    for(auto it=weights.constBegin();it!=weights.constEnd();++it){
        QString name=it.key(),field="value";
        if(name.startsWith("left_",Qt::CaseInsensitive)){name=name.mid(5);field="leftValue";}
        else if(name.startsWith("right_",Qt::CaseInsensitive)){name=name.mid(6);field="rightValue";}
        else if(name.startsWith("multi_",Qt::CaseInsensitive)){name=name.mid(6);field="multilevel";}
        result[name][field]={3,SessionFile::real(it.value())};
    }
    for(int part=0;part<2;++part)
        for(auto it=pose.bones[part].constBegin();it!=pose.bones[part].constEnd();++it)
            result[it.key()][boneField(part)]={part?13:10,it.value()};
    return result;
}
static QString write(QByteArray &bytes,const QSet<QString> &createdScene={}){
    using namespace SessionFile;
    if(edits.isEmpty())return {};
    try{
        dmx::Document doc(dmx::Bytes(bytes.begin(),bytes.end()));
        DmxWriter out;out.import(doc,bytes);
        QMap<QString,int> sets,ids;
        QSet<QByteArray> used;
        for(int i=0;i<int(doc.nodes.size());++i){
            auto &e=doc[i];
            used.insert(QByteArray(e.guid.data(),16));
            if(int owner=presetOwner(e);owner>=0){
                auto uid=idOf(doc[owner]);sets[uid]=sets.contains(uid)?-1:i;
            }
            if(e.type=="DmePreset" || e.type=="DmePresetGroup")ids[idOf(e)]=i;
        }
        // Reuse native IDs. Give new records a consistent identity across
        // repeat saves and adjustment reloads, scoped to their owning node.
        QMap<int,QString> owners;
        auto node=[&](int parent,const char *kind,QString name,QString id){
            if(id.isEmpty()){
                auto owner=owners.contains(parent)?owners.value(parent):idOf(doc[parent]);
                QByteArray seed=QByteArray(kind)+"/"+name.toUtf8();
                QByteArray guid=layerId(owner,seed);
                for(int i=1;used.contains(guid);++i)guid=layerId(owner,seed+'\0'+QByteArray::number(i));
                used.insert(guid);
                int index=out.add(kind,name.toUtf8(),guid);
                owners.insert(index,clipGuid(guid.constData()));
                return index;
            }
            int i=ids.value(id,-1);
            if(i<0 || doc[i].type!=kind)throw std::runtime_error("Missing preset element.");
            if(nameOf(doc[i])!=name)out.rename(i,name.toUtf8());
            return i;
        };
        auto replaceList=[&](int i,const char *field,const QVector<int> &items){
            if(i<int(doc.nodes.size()))out.replaceField(doc,i,field,15,indexList(items));
            else out.set(i,field,15,indexList(items));
        };
        auto writeAttributes=[&](int id,const Attributes &attrs){
            for(auto a=attrs.constBegin();a!=attrs.constEnd();++a){
                if(id<int(doc.nodes.size()))out.replaceField(doc,id,a.key().toUtf8(),a->kind,a->raw);
                else out.set(id,a.key().toUtf8(),a->kind,a->raw);
            }
        };
        for(auto it=edits.constBegin();it!=edits.constEnd();++it){
            QString model=it.key();
            if(!models.contains(model) && !addedModels.contains(model) && !createdScene.contains(model))continue;
            int set=sets.value(model,-1);
            if(set<0)return QObject::tr("Cannot locate the animation set for a preset.");
            // An editor-generated animation set can get a fresh GUID on
            // each export. Its model GUID is stable throughout that cycle.
            owners.insert(set,model);
            QSet<QString> editable;
            QMap<QString,Pose> old;
            for(auto &g:base.value(model)){
                editable.insert(g.id);
                for(auto &p:g.poses)old[p.id]=p;
            }
            // Deleted groups remain in the DMX node table. Remove stale
            // ownership of transferred poses so reload sees one parent.
            QSet<QString> keptGroups,keptPoses;
            for(const auto &g:it.value()){
                keptGroups.insert(g.id);
                for(const auto &p:g.poses)if(!p.id.isEmpty())keptPoses.insert(p.id);
            }
            for(const auto &g:base.value(model))if(!keptGroups.contains(g.id)){
                int gid=ids.value(g.id,-1);
                if(gid<0)continue;
                QVector<int> remaining;bool moved=false;
                for(int p:doc[gid].refs("presets")){
                    if(p>=0 && keptPoses.contains(idOf(doc[p])))moved=true;
                    else remaining.append(p);
                }
                if(moved)replaceList(gid,"presets",remaining);
            }
            QVector<int> groups;
            for(auto id:doc[set].refs("presetGroups"))
                if(id<0 || !editable.contains(idOf(doc[id])))groups.append(id);
            for(auto &g:it.value()){
                int gid=node(set,"DmePresetGroup",g.name,g.id);groups.append(gid);
                if(g.id.isEmpty()){
                    out.set(gid,"visible",4,flag(g.visible));out.set(gid,"readonly",4,flag(false));out.set(gid,"shared",4,flag(g.shared));
                }else{
                    if(bool(doc.num(gid,"visible",1))!=g.visible)out.replaceField(doc,gid,"visible",4,flag(g.visible));
                    if(bool(doc.num(gid,"shared"))!=g.shared)out.replaceField(doc,gid,"shared",4,flag(g.shared));
                }
                QVector<int> presets;
                for(auto &pose:g.poses){
                    if(!validPose(pose))return QObject::tr("Invalid control values for preset %1.").arg(pose.name);
                    int pid=node(gid,"DmePreset",pose.name,pose.id);presets.append(pid);
                    auto prior=old.constFind(pose.id);
                    if(prior!=old.constEnd() && prior->animated()!=pose.animated())
                        return QObject::tr("Cannot change the animation type of preset %1.").arg(pose.name);
                    if(prior!=old.constEnd() && (prior->anchor!=pose.anchor || prior->sharedAnchor()!=pose.sharedAnchor()))
                        return QObject::tr("Cannot replace the anchor of preset %1.").arg(pose.name);
                    if(pose.animated() && pose.id.isEmpty())out.set(pid,"animated",4,flag(true));
                    if(prior!=old.constEnd() && prior->weights==pose.weights && prior->balances==pose.balances &&
                       prior->anchorPosition==pose.anchorPosition && prior->anchorOrientation==pose.anchorOrientation &&
                       prior->anchorSamples[0]==pose.anchorSamples[0] && prior->anchorSamples[1]==pose.anchorSamples[1] &&
                       prior->bones[0]==pose.bones[0] && prior->bones[1]==pose.bones[1] &&
                       prior->animation[0]==pose.animation[0] && prior->animation[1]==pose.animation[1] &&
                       prior->animation[2]==pose.animation[2])continue;
                    QMap<QString,int> existing;
                    if(!pose.id.isEmpty())for(int c:doc[pid].refs("controlValues"))existing[nameOf(doc[c])]=c;
                    QVector<int> values;
                    auto controls=fields(pose);
                    int anchor=-1;
                    for(auto c=controls.constBegin();c!=controls.constEnd();++c){
                        int id=existing.value(c.key(),-1);
                        if(id>=0){
                            for(auto &a:doc[id].attrs)if(!c.value().contains(QString::fromUtf8(a.name.data(),int(a.name.size())))){id=-1;break;}
                        }
                        if(id<0)id=node(pid,"DmElement",c.key(),{});
                        values.append(id);
                        if(pose.sharedAnchor() && c.key()==pose.anchor)anchor=id;
                        writeAttributes(id,c.value());
                    }
                    replaceList(pid,"controlValues",values);
                    if(pose.anchored()){
                        int original=pose.id.isEmpty()?-1:doc[pid].ref("anchor");
                        if(!pose.sharedAnchor()){
                            anchor=original>=0?original:node(pid,"DmElement",pose.anchor,{});
                            writeAttributes(anchor,anchorFields(pose));
                        }
                        if(anchor<0 || (original>=0 && anchor!=original))
                            return QObject::tr("Could not preserve the anchor of preset %1.").arg(pose.name);
                        if(original<0)out.set(pid,"anchor",1,word(anchor));
                    }
                }
                replaceList(gid,"presets",presets);
            }
            replaceList(set,"presetGroups",groups);
        }
        bytes=out.encode();return {};
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}
// preset 4 stores independent stereo components. Earlier Valve .pre files
// use a single value/balance pair which cannot represent opposing sides.
static QByteArray encode(const Group &group){
    auto quote=[](QString text){return "\""+text.replace("\\","\\\\").replace("\"","\\\"").toUtf8()+"\"";};
    auto freshId=[](){return QUuid::createUuid().toString().mid(1,36);};
    auto element=[&](const QByteArray &type,const QString &name,int level,QString id=QString()){
        QByteArray indent(level,'\t');
        return indent+"\""+type+"\"\n"+indent+"{\n"+indent+"\t\"id\" \"elementid\" "+
            quote(id.isEmpty()?freshId():id)+"\n"+indent+"\t\"name\" \"string\" "+quote(name)+"\n";
    };
    auto components=[](const char *src,int width){
        QByteArray text;
        for(int j=0;j+4<=width;j+=4){
            float f;memcpy(&f,src+j,4);
            if(j)text+=' ';
            text+=QByteArray::number(f,'g',9);
        }
        return text;
    };
    QByteArray data="<!-- dmx encoding keyvalues2 1 format preset 4 -->\n";
    auto encodeAttributes=[&](const Attributes &attrs,int level){
        QByteArray indent(level,'\t');
        for(auto a=attrs.constBegin();a!=attrs.constEnd();++a){
            bool array=a->kind>14;
            int kind=array?a->kind-14:a->kind;
            QByteArray type=kind==7?"time":kind==13?"quaternion":kind==10?"vector3":"float";
            int width=kind==13?16:kind==10?12:4;
            if(array)type+="_array";
            data+=indent+quote(a.key())+" \""+type+"\"";
            if(array)data+='\n'+indent+'[';
            for(int offset=array?4:0;offset+width<=a->raw.size();offset+=width){
                if(array)data+=(offset==4?"\n":",\n")+indent+'\t';
                else data+=' ';
                data+='"';
                auto src=a->raw.constData()+offset;
                if(kind==7){
                    // DmeTime_t text uses decimal seconds, unlike binary
                    // 5 and the adjustment stream, which both use ticks.
                    int tick;memcpy(&tick,src,4);
                    data+=QByteArray::number(double(tick)/10000.,'f',4);
                }else data+=components(src,width);
                data+='"';
            }
            if(array)data+='\n'+indent+']';
            data+='\n';
        }
    };
    data+=element("DmePresetGroup",group.name,0);
    data+="\t\"presets\" \"element_array\"\n\t[\n";
    bool first=true;
    for(auto &pose:group.poses){
        if(!first)data+=",\n";first=false;
        data+=element("DmePreset",pose.name,2);
        auto anchorId=pose.anchored()?freshId():QString();
        if(pose.animated())data+="\t\t\t\"animated\" \"bool\" \"1\"\n";
        data+="\t\t\t\"controlValues\" \"element_array\"\n\t\t\t[\n";
        auto controls=fields(pose);
        for(auto c=controls.constBegin();c!=controls.constEnd();++c){
            if(c!=controls.constBegin())data+=",\n";
            data+=element("DmElement",c.key(),4,pose.sharedAnchor() && c.key()==pose.anchor?anchorId:QString());
            encodeAttributes(c.value(),5);
            data+="\t\t\t\t}";
        }
        data+="\n\t\t\t]\n";
        if(pose.sharedAnchor()){
            data+="\t\t\t\"anchor\" \"element\" "+quote(anchorId)+"\n";
        }else if(pose.anchored()){
            data+="\t\t\t\"anchor\" "+element("DmElement",pose.anchor,3,anchorId).mid(3);
            encodeAttributes(anchorFields(pose),4);
            data+="\t\t\t}\n";
        }
        data+="\t\t}";
    }
    data+="\n\t]\n}\n";return data;
}
} // namespace UserPresets
