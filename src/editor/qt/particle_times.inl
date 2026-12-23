// A timing edit is one interval in each participating native bool layer.
// Preserve the original arrays verbatim for Undo, including open-ended
// emission logs in older recordings that wrap from INT_MAX to INT_MIN.
bool QtMotionShotTick(const QtLog&,int,bool,int&);
bool QtMotionLayerTick(const QtLog&,int,int&);
static bool particleSpanFits(qint64 first,qint64 last){
    return first-2>-INT_MAX && last+2<INT_MAX && first<=last && last-first+4<INT_MAX;
}
static bool particleShotTick(const QtLog &clock,double frame,bool duration,int &out){
    double tick=frame*10000./clock.fps;
    if(!qIsFinite(tick) || tick<=-INT_MAX || tick>=INT_MAX)return false;
    return QtMotionShotTick(clock,int(qRound64(tick)),duration,out);
}
struct ParticleGate {
    QtLog clock={};
    QString layer,frameId;
    QVector<int> ticks;
    QVector<float> values;
    int first=0,last=0,low=0,high=0;
    double frame(int t)const{
        double f=clock.frame(clock,t);
        // A whole movie frame is often a fractional 1/10000 s tick. Round
        // only when the native clip transforms map back to the very same key.
        int nearest=qRound(f);
        return clock.tick(clock,nearest)==t?double(nearest):f;
    }
    int time(double f)const{
        int shot,tick;
        return particleShotTick(clock,f,false,shot) && QtMotionLayerTick(clock,shot,tick)?tick:INT_MIN;
    }
    bool bounds(int a,int b)const{return a<=b && a>INT_MIN && b<INT_MAX;}
    void set(int a,int b)const{
        if(a==first && b==last){clock.write(clock,ticks.size(),ticks.constData(),values.constData());return;}
        int t[]={a-1,a,b,b+1};float v[]={0,1,1,0};
        if(a==b){t[2]=b+1;v[2]=0;}
        clock.write(clock,a==b?3:4,t,v);
    }
};
struct ParticleTrack {
    int shot=-1,handle=-1;
    QString id,name,type;
    ParticleGate gate[3];
    bool locked=false,added=false;
    QVector<int> base,current;
    int firstFrame()const{
        int f=int(std::floor(gate[0].frame(current[0])));
        return gate[0].clock.tick(gate[0].clock,f)>=current[0]?f:f+1;
    }
    bool dedicated()const{
        if(added)return true;
        auto &vis=gate[2];
        return base.size()==6 && !vis.frameId.isEmpty() && gate[0].clock.clip==vis.clock.clip &&
            gate[1].clock.clip==vis.clock.clip && qint64(base[4])-2==vis.low && qint64(base[5])+1==vis.high;
    }
    bool valid(const QVector<int> &v)const{
        if(locked || v.size()!=base.size() || v.size()<4)return false;
        if(v==base)return true;
        if(v.size()!=4 && v.size()!=6)return false;
        for(int i=0;i<v.size()/2;++i)if(!gate[i].bounds(v[2*i],v[2*i+1]))return false;
        if(dedicated() && (v.size()!=6 || !particleSpanFits(v[4],v[5])))return false;
        // Emission may still be enabled while the simulation is frozen.
        return v.size()==4 || gate[1].frame(v[3])<=gate[2].frame(v[5])+.01;
    }
    bool held()const{
        return current.size()==6 && gate[0].frame(current[1]+1)<gate[2].frame(current[5])+.00001;
    }
    QVector<int> freezeAt(int frame)const{
        if(!valid(current))return {};
        auto v=current;
        auto &g=gate[0];
        int t=g.clock.tick(g.clock,frame);
        if(t<=v[0] || t>v[1])return {};
        v[1]=t-1; // intervals store the last inclusive tick
        return valid(v)?v:QVector<int>();
    }
    void apply(const QVector<int> &v){
        if(current==v)return;
        for(int i=0;i<v.size()/2;++i)gate[i].set(v[2*i],v[2*i+1]);
        if(dedicated())QtParticleSpan(gate[2].clock,v[4],v[5]);
        current=v;++s.revision;
    }
};
static QMap<QString,ParticleTrack> particles;
void QtParticleKeys(const QtLog &clock,const void *frameId,int shot,int handle,const char *name,const char *type,
                    const void *id,int kind,const void *layer,int low,int high,int n,const int *times,const float *values){
    QString key=clipGuid(id);
    auto &p=particles[key];
    if(p.handle!=-1 && (p.shot!=shot || p.handle!=handle))p.locked=true;
    p.shot=shot;p.handle=handle;p.name=utf(name);p.type=utf(type);p.id=key;
    auto &g=p.gate[kind];
    if(!layer || n<1 || !g.layer.isEmpty() || high<=low){p.locked=true;return;}
    if(frameId)g.frameId=clipGuid(frameId);
    g.layer=clipGuid(layer);g.clock=clock;g.low=low;g.high=high;
    int start=-1,stop=-1;
    for(int i=0;i<n;++i){
        g.ticks<<times[i];g.values<<values[i];
        if(values[i]){
            if(stop>=0)p.locked=true; // multiple intervals
            if(start<0)start=i;
        }else if(start>=0 && stop<0)stop=i;
    }
    if(start<0){p.locked=true;return;}
    // Keep finite authored keys even outside the currently exposed shot.
    // Open-ended and wrapped legacy intervals still use the recording limits.
    g.first=times[start]<=-INT_MAX?low:times[start];
    g.last=stop<0 || times[stop]<=-INT_MAX || times[stop]==INT_MAX?high:times[stop]-1;
    if(!g.bounds(g.first,g.last) || g.frame(low)>=g.frame(high))p.locked=true;
    p.base.clear();
    for(auto &gate:p.gate){
        if(gate.layer.isEmpty())break;
        p.base<<gate.first<<gate.last;
    }
    p.current=p.base;
}
class ParticleTimesEdit:public QUndoCommand {
    QString id;QVector<int> before,after;
public:
    ParticleTimesEdit(const ParticleTrack &p,const QVector<int> &next):id(p.id),before(p.current),after(next){
        setText(QObject::tr("Modify Particle System Times"));
    }
    void undo(){particles[id].apply(before);}
    void redo(){particles[id].apply(after);}
};
using ParticleEdits=QMap<QString,QVector<int>>;
static ParticleEdits changedParticles(){
    ParticleEdits changes;
    for(auto &p:particles)if(!p.added && p.current!=p.base)changes[p.id]=p.current;
    return changes;
}
static void storeParticles(QSettings &out){
    auto edits=changedParticles();out.beginGroup("ParticleTimes");
    for(auto it=edits.constBegin();it!=edits.constEnd();++it){
        QStringList values;for(int t:it.value())values<<QString::number(t);
        out.setValue(it.key(),values);
    }
    out.endGroup();
}
static bool readParticles(QSettings &in,ParticleEdits &edits){
    in.beginGroup("ParticleTimes");bool valid=true;
    foreach(QString id,in.childKeys()){
        QVector<int> values;
        foreach(QString v,in.value(id).toStringList()){bool ok=false;values<<v.toInt(&ok);if(!ok)valid=false;}
        auto p=particles.constFind(id);
        if(p==particles.constEnd() || p->added || !p->valid(values)){valid=false;break;}
        edits[id]=values;
    }
    in.endGroup();return valid;
}
static void writeParticles(SessionFile::DmxWriter &doc,const dmx::Document &src){
    using namespace SessionFile;
    QMap<QString,int> layers;
    auto edits=changedParticles();if(edits.isEmpty())return;
    for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeBoolLogLayer")layers.insert(clipGuid(src[i].guid.data()),i);
    for(auto it=edits.constBegin();it!=edits.constEnd();++it){
        auto &p=particles[it.key()];auto &v=it.value();
        if(p.dedicated() && (v[4]!=p.base[4] || v[5]!=p.base[5])){
            int frame=-1;
            for(int i=0;i<int(src.nodes.size());++i)
                if(src[i].type=="DmeTimeFrame" && clipGuid(src[i].guid.data())==p.gate[2].frameId){frame=i;break;}
            if(frame<0)throw std::runtime_error("Missing particle timing clip.");
            doc.replaceField(src,frame,"start",7,word(v[4]-2));
            doc.replaceField(src,frame,"offset",7,word(v[4]-2));
            doc.replaceField(src,frame,"duration",7,word(v[5]-v[4]+4));
        }
        for(int j=0;j<v.size()/2;++j){
            int a=v[2*j],b=v[2*j+1];
            if(a==p.gate[j].first && b==p.gate[j].last)continue;
            int index=layers.take(p.gate[j].layer);
            if(!index)throw std::runtime_error("Missing or shared particle timing layer.");
            int n=a==b?3:4;
            doc.replaceField(src,index,"times",21,word(n)+word(a-1)+word(a)+(n==4?word(b):QByteArray())+word(b+1));
            doc.replaceField(src,index,"values",18,word(n)+flag(false)+flag(true)+(n==4?flag(true):QByteArray())+flag(false));
        }
    }
}
