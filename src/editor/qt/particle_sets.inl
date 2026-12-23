#include "adjustment_counts.h"
static IMovieParticleCatalog *particleCatalog=nullptr;
static QStringList particleRoots;
static QMap<QString,QMap<int,QString>> particlePoints;
static QMap<QString,quint64> numericParticlePoints;
void QtParticleCatalog(IMovieParticleCatalog *c){
    if(c!=particleCatalog)numericParticlePoints.clear();
    particleCatalog=c;
}
// Retail ReadParticleConfigFile(file,true,true) for "particleFiles" entries
// (Unk_28bd80 at session load, Unk_00184bd0 when one is added). Catalog Load
// imports the PCF on the first unknown name and precaches each definition.
bool QtStartupParticles(const char *file){
    if(!particleCatalog || !file || !*file)return false;
    QList<QByteArray> names;
    particleCatalog->List(file,&names,[](void *ctx,const char *name){
        if(name && *name)static_cast<QList<QByteArray>*>(ctx)->append(QByteArray(name));
    });
    bool loaded=!names.isEmpty();
    for(const auto &name:names)loaded=particleCatalog->Load(file,name.constData()) && loaded;
    return loaded;
}
static void registerParticlePoint(const QString &owner,int point,const QString &transform){
    particlePoints[owner][point]=transform;
    // Legacy transforms can all be named "unnamed". Keep serialized names
    // untouched and use the indexed slot for the graph's display label.
    auto t=transforms.find(transform);
    if(t!=transforms.end())t->particlePoint=point;
}
void QtParticleTransform(const void *id,int point,const void *t){
    registerParticlePoint(clipGuid(id),point,clipGuid(t));
}
static QByteArray pointName(int i){return i<0?QByteArray("transform"):"controlPoint"+QByteArray::number(i);}
struct NewParticle {
    QString id,shot,name,type,file;
    int seed=1;
    float scale=1;
    quint64 mask=1,numeric=0;
    QVector<ModelPose> poses;
    QVector<int> times;
    GeneratedSet live;
    void expect(NewLayerIds &layers)const{
        for(int i=-1;i<poses.size()-1;++i)
            if(i<0 || (mask&(1ULL<<i)))GeneratedSet::expectTransform(layers,id,pointName(i));
    }
};
using NewParticles=QMap<QString,NewParticle>;
static NewParticles createdParticles;
static bool validParticle(const NewParticle &n){
    if(!modelHosts.contains(n.shot) || !QRegExp("[a-f0-9]{32}").exactMatch(n.id) ||
       n.name.trimmed().isEmpty() || n.type.isEmpty() || n.name.size()>128 || n.type.size()>255 ||
       n.name.contains(QChar(0)) || n.type.contains(QChar(0)) || n.seed<=0 ||
       !qIsFinite(n.scale) || n.scale<0 || n.scale>100 || n.poses.size()<2 || n.poses.size()>65 ||
       !n.mask || (n.poses.size()<65 && (n.mask>>(n.poses.size()-1))))return false;
    if(!n.file.isEmpty() && (!n.file.startsWith("particles/") || !n.file.endsWith(".pcf",Qt::CaseInsensitive) ||
       n.file.contains(':') || n.file.contains("..") || n.file.contains('\\') || n.file.contains(QChar(0)) ||
       n.file.toUtf8().size()>=250))return false;
    for(auto &p:n.poses)for(float f:{p.x,p.y,p.z,p.pitch,p.yaw,p.roll})if(!qIsFinite(f)||fabs(f)>1.e6)return false;
    auto &v=n.times;
    return v.size()==6 && particleSpanFits(v[0],v[5]) && v[0]==v[2] && v[0]==v[4] && v[0]<=v[3] && v[3]<=v[5] && v[0]<=v[1] &&
           v[1]<=v[5] && v[5]<INT_MAX && (createdParticles.contains(n.id) || !particles.contains(n.id));
}
static bool putParticle(NewParticle n,bool present){
    auto host=modelHosts.value(n.shot);if(!host.shot)return false;
    LiveParticle live={};
    if(!present){
        if(!createdParticles.contains(n.id))return false;
        auto old=createdParticles.take(n.id);auto track=particles.take(n.id);
        live.channels=old.live.channels;old.live.clear();particlePoints.remove(n.id);
        host.particle(host.shot,track.handle,nullptr,live);
    }else{
        if(particles.contains(n.id) || !validParticle(n))return false;
        n.live=GeneratedSet();
        auto name=n.name.toUtf8(),file=n.file.toUtf8(),type=n.type.toUtf8();
        ParticleSpec spec={name.constData(),type.constData(),file.constData(),int(n.poses.size())-1,n.seed,n.mask,n.scale,n.poses.constData()};
        live.channels.clock.film=s.film;live.channels.clock.fps=s.fps;
        QVector<LiveTransform> parts(n.poses.size());live.parts=parts.data();
        int handle=host.particle(host.shot,-1,&spec,live);
        if(handle==-1)return false;
        n.live.channels=live.channels;
        auto &p=particles[n.id];p.id=n.id;p.name=n.name;p.type=n.type;p.handle=handle;
        p.shot=cameraGroups.value(n.shot).shot;p.added=true;p.base=p.current=n.times;
        QtParticleSpan(live.gates[2],n.times[4],n.times[5]);
        for(int i=0;i<3;++i){
            auto &g=p.gate[i];
            g.clock=live.gates[i];g.low=n.times[4]-2;g.high=n.times[5]+1;
            g.first=n.times[i*2];g.last=n.times[i*2+1];
            g.ticks<<g.first-1<<g.first;g.values<<0.f<<1.f;
            if(g.last!=g.first){g.ticks<<g.last;g.values<<1.f;}
            g.ticks<<g.last+1;g.values<<0.f;g.set(g.first,g.last);
        }
        for(int i=-1;i<spec.count;++i)if(i<0 || (n.mask&(1ULL<<i))){
            n.live.transform(n.id,p.shot,handle,-1,pointName(i),live.parts[i+1]);
            registerParticlePoint(n.id,i,n.live.poses.last());
        }
        createdParticles.insert(n.id,n);
    }
    ++particleRevision;++s.revision;return true;
}
static NewParticle snapshotParticle(QString id){
    auto n=createdParticles.value(id);n.times=particles.value(id).current;return n;
}
class CreateParticleEdit:public QUndoCommand {
    NewParticle n;SetKeys saved;bool remove;
public:
    CreateParticleEdit(NewParticle value,bool deleting=false):n(value),remove(deleting){
        if(remove)saved.capture(n.live);
        // Creation uses the retail undo name from CreateAnimationSetAndParticleSystem_225240.
        setText(remove?QObject::tr("Delete %1").arg(n.name):QObject::tr("Create AnimationSet And ParticleSystem"));
    }
    void redo(){putParticle(n,!remove);}
    void undo(){if(putParticle(n,remove) && remove)saved.restore();}
};
class ParticleRate:public QUndoCommand {
    QString id;float before,after;
    void set(float v){
        auto it=createdParticles.find(id);if(it==createdParticles.end())return;
        it->scale=v;modelHosts.value(it->shot).particleScale(particles.value(id).handle,v);++s.revision;
    }
public:
    ParticleRate(QString key,float value):id(key),before(createdParticles.value(key).scale),after(value){}
    void redo(){set(after);}
    void undo(){set(before);}
};
static void storeNewParticles(QSettings &out){
    out.beginGroup("NewParticles");
    for(const auto &n:createdParticles){
        QByteArray raw;QDataStream st(&raw,QIODevice::WriteOnly);
        st<<n.shot<<n.name<<n.type<<n.file<<n.seed<<n.scale<<n.mask<<n.numeric<<qint32(n.poses.size());
        for(auto &p:n.poses)st<<p.x<<p.y<<p.z<<p.pitch<<p.yaw<<p.roll;
        for(int t:particles[n.id].current)st<<t;
        out.setValue(n.id,raw);
    }
    out.endGroup();
}
static bool readNewParticles(QSettings &in,NewParticles &out,NewLayerIds &layers){
    in.beginGroup("NewParticles");
    foreach(QString id,in.childKeys()){
        NewParticle n;n.id=id;
        auto data=in.value(id).toByteArray();QDataStream st(&data,QIODevice::ReadOnly);
        AdjustmentCounts counts;
        qint32 count=0;
        st>>n.shot>>n.name>>n.type>>n.file>>n.seed>>n.scale>>n.mask>>n.numeric>>count;
        if(!counts.outer(st,count,65) || count<2)return false;
        for(int i=0;i<count;++i){
            ModelPose p={};st>>p.x>>p.y>>p.z>>p.pitch>>p.yaw>>p.roll;n.poses<<p;
        }
        for(int i=0;i<6;++i){int t=0;st>>t;n.times<<t;}
        if(st.status()!=QDataStream::Ok || !st.atEnd() || !validParticle(n))return false;
        n.expect(layers);out[id]=n;
    }
    in.endGroup();return true;
}
static int writeParticleTiming(SessionFile::DmxWriter &doc,int p,const QVector<int> &times){
    using namespace SessionFile;
    ChannelWriter timing(doc,"particle timing");
    int index=0;
    for(QByteArray field:{"simulating","emitting","visible"}){
        int a=times[index],b=times[index+1];index+=2;
        int ch=doc.add("DmeChannel",field),log=doc.add("DmeBoolLog",field),layer=doc.add("DmeBoolLogLayer",field);
        timing.channels<<ch;doc.set(p,field,4,flag(true));
        doc.set(ch,"fromElement",1,word(p));doc.set(ch,"toElement",1,word(p));
        doc.set(ch,"fromAttribute",5,doc.text(field));doc.set(ch,"toAttribute",5,doc.text(field));
        doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));
        doc.set(ch,"mode",2,word(3));doc.set(ch,"log",1,word(log));
        doc.set(log,"layers",15,refs({layer}));doc.set(log,"curveinfo",1,word(-1));
        doc.set(log,"usedefaultvalue",4,flag(false));
        auto &data=timing.samples[field];
        data.times=word(a==b?3:4)+word(a-1)+word(a)+(a==b?QByteArray():word(b))+word(b+1);
        data.values=word(a==b?3:4)+flag(false)+flag(true)+(a==b?QByteArray():flag(true))+flag(false);
        timing.writeSamples(log,layer,field,18,{});
    }
    return timing.channelClip(times[4]-2,times[5]-times[4]+4,times[4]-2);
}
static void writeNewParticles(SessionFile::DmxWriter &doc,const dmx::Document &src,const QMap<QString,int> &shots,
    QMap<int,QVector<int>> &childrenByShot,QMap<int,QVector<int>> &sets,QMap<int,QVector<int>> &clips){
    using namespace SessionFile;
    for(const auto &n:createdParticles){
        int shot=shots.value(n.shot,-1);
        if(shot<0)throw std::runtime_error("Missing particle shot.");
        auto name=n.name.toUtf8();
        int p=doc.add("DmeGameParticleSystem",name,QByteArray::fromHex(n.id.toLatin1()));
        int set=doc.add("DmeAnimationSet",name);
        doc.set(set,"particleSystem",1,word(p));
        int definition=ParticleDefs::write(doc,ParticleDefs::get(n.id));
        doc.set(p,"particleSystemType",5,doc.text(definition<0?n.type.toUtf8():QByteArray()));
        if(!n.file.isEmpty())doc.set(p,"particleSystemFile",5,doc.text(n.file.toUtf8()));
        doc.set(p,"particleSystemDefinition",1,word(definition));
        doc.set(p,"randomSeed",2,word(n.seed));doc.set(p,"simulationTimeScale",3,real(n.scale));
        ChannelWriter writer(doc,name);n.live.write(writer);
        QVector<int> dags,points;
        for(int i=-1;i<n.poses.size()-1;++i){
            if(i>=0 && !(n.mask&(1ULL<<i))){points<<-1;continue;}
            auto key=pointName(i);
            int dag=i<0?p:doc.add("DmeDag",key),t=doc.add("DmeTransform",i<0?QByteArray("unnamed"):key);
            auto &a=n.poses[i+1];
            auto pos=real(a.x)+real(a.y)+real(a.z),rot=orientation({a.x,a.y,a.z,a.pitch,a.yaw,a.roll,0,0});
            doc.set(t,"position",10,pos);doc.set(t,"orientation",13,rot);
            doc.set(dag,"transform",1,word(t));doc.set(dag,"shape",1,word(-1));
            if(i>=0){
                doc.set(dag,"children",15,word(0));doc.set(dag,"visible",4,flag(true));
                dags<<dag;points<<t;
            }
            writer.transform(t,key,pos,rot);
        }
        doc.set(p,"children",15,indexList(dags));doc.set(p,"controlPoints",15,indexList(points));
        doc.set(p,"controlModels",15,word(0));
        auto &span=n.live.channels;
        clips[shot].append(writer.finish(set,span.start,span.duration,span.start));
        clips[shot].append(writeParticleTiming(doc,p,particles[n.id].current));
        childrenByShot[shot]<<p;sets[shot]<<set;
    }
}
