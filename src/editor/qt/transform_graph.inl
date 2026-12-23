// Project a single coordinate of a native log for the graph tools.
// Quaternion angles unwrap relative to the preceding display sample.
struct TransformGraph {
    Curve display={};
    Motion *motion=nullptr;
    int axis=0;
    Samples source;
    PoseKey fallback={};
    static QQuaternion rotation(const PoseKey &k){return QQuaternion(k.v[3],k.v[0],k.v[1],k.v[2]);}
    static void store(PoseKey &k,const QQuaternion &q){
        k.v[0]=q.x();k.v[1]=q.y();k.v[2]=q.z();k.v[3]=q.scalar();
    }
    static void angles(const PoseKey &k,float *a){
        // Keep the small horizontal projection near vertical. Computing
        // the basis in float loses yaw and roll before the actual pole.
        const double x=k.v[0],y=k.v[1],z=k.v[2],w=k.v[3];
        const double fx=w*w+x*x-y*y-z*z,fy=2*(x*y+w*z),fz=2*(x*z-w*y);
        const double flat=hypot(fx,fy),deg=57.29577951308232;
        a[0]=float(atan2(-fz,flat)*deg);
        if(flat>1.e-7){
            a[1]=float(atan2(fy,fx)*deg);
            a[2]=float(atan2(2*(y*z+w*x),w*w-x*x-y*y+z*z)*deg);
        }else{
            a[1]=float(atan2(2*(w*z-x*y),w*w-x*x+y*y-z*z)*deg);
            a[2]=0;
        }
    }
    float component(const PoseKey &k)const{
        if(!motion->rotation)return k.v[axis];
        float a[3];angles(k,a);return a[axis];
    }
    static void storeAngles(PoseKey &k,const float *a,const PoseKey &reference){
        // Compose in double precision before storing the four native floats.
        constexpr double halfRad=0.008726646259971648;
        const double p=std::remainder(double(a[0]),360.)*halfRad;
        const double y=std::remainder(double(a[1]),360.)*halfRad;
        const double r=std::remainder(double(a[2]),360.)*halfRad;
        const double cp=cos(p),sp=sin(p),cy=cos(y),sy=sin(y),cr=cos(r),sr=sin(r);
        QQuaternion q(float(cr*cp*cy+sr*sp*sy),float(sr*cp*cy-cr*sp*sy),
                      float(cr*sp*cy+sr*cp*sy),float(cr*cp*sy-sr*sp*cy));
        if(QQuaternion::dotProduct(q,rotation(reference))<0)q=-q;
        store(k,q);
    }
    void setComponent(PoseKey &k,float v)const{
        if(!motion->rotation){k.v[axis]=v;return;}
        float a[3];angles(k,a);a[axis]=v;
        storeAngles(k,a,k);
    }
    PoseKey sample(const Samples &data,int t)const{
        auto i=std::lower_bound(data.constBegin(),data.constEnd(),t,[](const PoseKey &k,int t){return k.tick<t;});
        if(motion && motion->log.below && (data.isEmpty() || t<data.first().tick || t>data.last().tick)){
            PoseKey k={};k.tick=t;
            if(motion->log.below(motion->log,t,k.v))return k;
        }
        if(data.isEmpty())return fallback;
        if(i!=data.constEnd() && i->tick==t)return *i;
        if(motion && motion->log.sampleTransform){
            PoseKey k={};k.tick=t;
            if(motion->log.sampleTransform(motion->log,t,k.v))return k;
        }
        if(i==data.constEnd() || i==data.constBegin()){
            auto k=i==data.constEnd()?data.last():*i;k.curve=0;return k;
        }
        auto prev=i-1;float blend=float((double(t)-prev->tick)/(double(i->tick)-prev->tick));
        int side=QtHeldSide(prev->curve,i->curve);
        PoseKey k=side>0?*i:*prev;k.curve=0;
        if(side)return k;
        if(motion->rotation)store(k,QQuaternion::slerp(rotation(k),rotation(*i),blend));
        else for(int j=0;j<3;++j)k.v[j]+=(i->v[j]-k.v[j])*blend;
        return k;
    }
    void sync(){
        if(!motion || motion->keys==source)return;
        project(motion->keys);
    }
    void project(const Samples &data){
        source=data;display.keys.clear();
        // Start on the same turn in previews, the outliner, and undo.
        bool anchor=motion->rotation && !motion->base.isEmpty();
        double last=anchor?component(motion->base.first()):0;
        for(const auto &k:std::as_const(source)){
            float v=component(k);
            if(motion->rotation && (anchor || !display.keys.isEmpty()))v+=360*std::round((last-v)/360.);
            display.keys.insert(k.tick,v);last=v;
            if(motion->curved)display.keys.words[k.tick]=k.curve;
        }
    }
    void bind(Motion *m,int channel){
        motion=m;axis=channel%3;
        if(!m)return;
        display.id=graphAxisId(m->id,axis);
        static const char *labels[]={"X","Y","Z","Pitch","Yaw","Roll"};
        display.name=transforms.value(m->target).graphName()+" / "+labels[axis+(m->rotation?3:0)];
        display.shot=s.shotId;display.model=-1;
        display.b=m->log;display.keys.clear();source.clear();
        display.componentIndex=axis+(m->rotation?3:0);
        display.component=[](const float *v,int index){
            if(index<3)return v[index];
            PoseKey k={};memcpy(k.v,v,16);
            float a[3];angles(k,a);return a[index-3];
        };
        auto &stat=motions[staticId(m->target,m->rotation)];
        fallback=stat.base.first();display.neutral=component(fallback);
        sync();
    }
    Samples materialize(const Keys &changes,const QMap<int,PoseKey> *poses)const{
        Samples next;next.reserve(changes.size());
        for(auto i=changes.constBegin();i!=changes.constEnd();++i){
            int tick=i.key();
            if(poses && poses->contains(tick)){auto k=poses->value(tick);if(!motion->curved)k.curve=0;next.append(k);continue;}
            PoseKey k=sample(source,tick);
            if(!display.keys.contains(tick) || display.keys.value(tick)!=i.value())setComponent(k,i.value());
            k.tick=tick;next.append(k);
        }
        return next;
    }
    void commit(QUndoStack &history,const Keys &changes,int gesture,const QMap<int,PoseKey> *poses,const SampleMask *mask){
        auto next=materialize(changes,poses);
        if(!(motion->keys==next) || (mask && *mask!=generatedTicks.value(motion->id)))history.push(new TransformCommand(motion,next,gesture,mask));
        sync();
    }
};

// As in dmelog.h MaskValue, filter after interpolation in QAngle order
// (pitch, yaw, roll). Keep each sample's timestamp and interpolation flags.
static void maskTransform(PoseKey &edited,const PoseKey &original,bool rotation,int parts){
    int mask=(parts>>(rotation?4:1))&7;
    if(mask==7)return;
    if(!rotation){
        for(int i=0;i<3;++i)if(!(mask&(1<<i)))edited.v[i]=original.v[i];
        return;
    }
    if(!mask){memcpy(edited.v,original.v,16);return;}
    float a[3],base[3];
    TransformGraph::angles(edited,a);TransformGraph::angles(original,base);
    for(int i=0;i<3;++i)if(!(mask&(1<<i)))a[i]=base[i];
    if(a[0]==base[0] && a[1]==base[1] && a[2]==base[2])memcpy(edited.v,original.v,16);
    else TransformGraph::storeAngles(edited,a,original);
}

// Data-only clipboard. Never retain a CDmElement or log pointer across sessions.
struct GraphBlock {
    struct Entry {int tick;double frame;float value;PoseKey pose;bool generated;};
    struct Run {int lo,hi;QVector<Entry> data;};
    QVector<Run> runs;
    TangentKeys styles;
    int kind=0; // scalar, position or rotation
    double fps=0;
    bool componentOnly=false;
    QVector<Entry> data;
};
// The same snapshot survives an outliner change or a structural reload.
// Names and attribute strings are copied while the source layer is live.
struct GraphChannel {
    QString identity,name,attribute,label;
    int kind=0,axis=0;
};
struct GraphCopy {
    bool sampled=false;
    int sourceFrame=0;
    QMap<QString,GraphBlock> blocks;
    QMap<QString,GraphChannel> channels;
    double range[2]={};
};
static GraphCopy graphClipboard;
struct GraphChange {
    Keys values;
    QMap<int,PoseKey> poses,bakeBase;
    QMap<int,int> movedFrom;
    bool pasted=false;
    TangentKeys styles;
    QSet<int> selection;
    SampleMask generated;
};
