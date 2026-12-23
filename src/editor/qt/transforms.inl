// Keep transform samples as vector/quaternion values. Euler angles only
// exist while the user is editing the numeric fields.
static bool operator==(const PoseKey &a,const PoseKey &b){return !memcmp(&a,&b,sizeof a);}
typedef QVector<PoseKey> Samples;
struct Motion {
    QString id,target;
    bool rotation=false,animated=false,generated=false,curved=false;
    QtLog log={};
    Samples base,keys;
    QByteArray originalPacked; // source fingerprint, retained across edits and undo
    bool (*active)(const QtLog&,int)=nullptr;
    int tick()const{return animated?log.tick(log,s.frame):0;}
    int index(int t)const{
        auto begin=keys.constBegin();
        return int(std::lower_bound(begin,keys.constEnd(),t,[](const PoseKey &k,int t){return k.tick<t;})-begin);
    }
    // Playback and the authored value at a key can differ (incoming Hold,
    // B-splines). Only the editor's key manipulation uses the raw sample.
    bool evaluate(int t,PoseKey &out)const{
        out={};out.tick=t;
        if(log.below && (keys.isEmpty() || t<keys.first().tick || t>keys.last().tick))
            return log.below(log,t,out.v);
        if(!log.sampleTransform || !log.sampleTransform(log,t,out.v))return false;
        int at=index(t);
        if(at<keys.size() && keys.at(at).tick==t)out.curve=keys.at(at).curve;
        return true;
    }
    void apply(const Samples &next);
    void publish(const Samples &keys)const;
};
struct TransformData {
    QString id,name;
    int shot,model,bone;
    TransformRef ref;
    QStringList drivers[2];
    bool blocked[2]={};
    Motion *part(int i)const;
    int particlePoint=-1;
    QString graphName()const{
        if(particlePoint>=0)return QObject::tr("Control point %1").arg(particlePoint);
        if(bone==-1 && (name.isEmpty() || name.compare("unnamed",Qt::CaseInsensitive)==0))
            return QObject::tr("Root transform");
        return name;
    }
};
static QMap<QString,Motion> motions;
static QMap<QString,TransformData> transforms;
static QMap<int,QString> shotCamera,sceneLockRoots;
static QHash<const void*,QString> handleIds;
static void clearTransforms(){graphTangentState.clear();motions.clear();transforms.clear();shotCamera.clear();sceneLockRoots.clear();handleIds.clear();}
static QString staticId(const QString &id,bool r){return id+(r?"_rot":"_pos");}
Motion *TransformData::part(int i)const{
    if(blocked[i])return 0;
    Motion *result=0;
    if(drivers[i].isEmpty())return &motions[staticId(id,i)];
    for(auto &key:drivers[i]){
        auto &m=motions[key];
        if(m.active(m.log,s.frame)){
            if(result)return 0;
            result=&m;
        }
    }
    return result;
}
void Motion::apply(const Samples &next){
    if(next==keys || (curved && next.isEmpty() && !log.below))return;
    keys=next;publish(keys);
}
void Motion::publish(const Samples &keys)const{
    ++s.revision;
    if(!animated){
        auto &ref=transforms[target].ref;
        ref.write(ref.transform,rotation,keys.first());return;
    }
    if(curved){
        if(!keys.isEmpty() || log.below)QtWriteCurveKeys(log,rotation,keys.size(),keys.constData());
        return;
    }
    QVector<int> times;QVector<float> data;
    times.reserve(keys.size());data.reserve(keys.size()*4);
    for(auto &k:keys){times<<k.tick;for(float f:k.v)data<<f;}
    log.write(log,keys.size(),times.constData(),data.constData());
}
void QtTransform(const void *id,int shot,int model,const char *name,int bone,const TransformRef &ref,const PoseKey &pos,const PoseKey &rot){
    QString guid=clipGuid(id);
    if(bone==QtSceneRoot)sceneLockRoots[shot]=guid;
    if(transforms.contains(guid))return;
    TransformData t;t.id=guid;t.shot=shot;t.model=model;t.bone=bone;t.name=utf(name);t.ref=ref;
    transforms.insert(guid,t);handleIds[ref.transform]=guid;
    for(int i=0;i<2;++i){
        Motion m;m.target=guid;m.id=staticId(guid,i);m.rotation=i;m.keys.append(i?rot:pos);m.base=m.keys;
        motions.insert(m.id,m);
    }
}
void QtTransformLayer(const void *id,bool rotation,const QtLog &b,const void *layerId,const PoseKey *keys,int count,bool (*active)(const QtLog&,int),const void *packed,int packedBytes,bool curved){
    auto it=transforms.find(clipGuid(id));if(it==transforms.end())return;
    if(!layerId || count<0){it->blocked[rotation]=true;return;}
    Motion m;m.target=it->id;m.rotation=rotation;m.animated=true;m.id=clipGuid(layerId);m.log=b;m.active=active;
    if(motions.contains(m.id)){it->blocked[rotation]=true;return;}
    m.curved=curved;
    if(packedBytes>0)m.originalPacked=QByteArray(static_cast<const char*>(packed),packedBytes);
    m.keys.reserve(count);
    for(int i=0;i<count;++i){
        if(i && keys[i].tick<=keys[i-1].tick){it->blocked[rotation]=true;return;}
        m.keys.append(keys[i]);
    }
    m.base=m.keys;motions.insert(m.id,m);it->drivers[rotation].append(m.id);
}
static void setAxisMask(const QString &layer,int axis,const SampleMask &ticks){
    auto id=graphAxisId(layer,axis);
    if(ticks==generatedTicks.value(layer))generatedTicks.remove(id);
    else generatedTicks[id]=ticks;
}
class TransformCommand:public QUndoCommand{
    SampleMask beforeAxis[3],afterAxis[3];
    void restore(const Samples &keys,const SampleMask &all,const SampleMask *axes){
        setMask(layer,all);
        for(int i=0;i<3;++i)setAxisMask(layer,i,axes[i]);
        if(motions.contains(layer))motions[layer].apply(keys);
    }
    QString layer;
    Samples before,after;
    int gesture;
public:
    MaskEdit samples;
    TransformCommand(Motion *m,const Samples &data,int drag=0,const SampleMask *mask=nullptr,const SampleMask *axes=nullptr):layer(m->id),before(m->keys),after(data),gesture(drag),samples(layer,mask){
        if(!mask && !samples.before.isEmpty()){
            samples.after.clear();
            for(const auto &k:data)if(samples.before.contains(k.tick)){
                int j=m->index(k.tick);
                if(j<before.size() && before[j]==k)samples.after.insert(k.tick);
            }
        }
        for(int i=0;i<3;++i){
            beforeAxis[i]=graphAxisMask(layer,i);
            if(axes)afterAxis[i]=axes[i];
            else{
                afterAxis[i]=samples.after;
                if(beforeAxis[i]!=samples.before)for(const auto &k:data)
                    if(beforeAxis[i].contains(k.tick) && !samples.before.contains(k.tick))afterAxis[i].insert(k.tick);
            }
        }
        setText(m->rotation?QObject::tr("Rotate"):QObject::tr("Move"));
    }
    int id()const{return gesture?3:-1;}
    bool mergeWith(const QUndoCommand *command){
        auto other=static_cast<const TransformCommand*>(command);
        if(layer!=other->layer || gesture!=other->gesture)return false;
        for(int i=0;i<3;++i)afterAxis[i]=other->afterAxis[i];
        after=other->after;samples.after=other->samples.after;return true;
    }
    void undo(){restore(before,samples.before,beforeAxis);}
    void redo(){restore(after,samples.after,afterAxis);}
};
static void putSample(QUndoStack &history,Motion *m,const ModelPose &p){
    PoseKey key={m->tick(),{p.x,p.y,p.z,0}};
    if(m->rotation){
        auto bytes=SessionFile::orientation({0,0,0,p.pitch,p.yaw,p.roll,0,0});
        memcpy(key.v,bytes.constData(),16);
    }
    int i=m->index(key.tick);
    Samples next=m->keys;
    if(i<next.size() && next[i].tick==key.tick){key.curve=next[i].curve;next[i]=key;}else next.insert(i,key);
    if(!(next==m->keys))history.push(new TransformCommand(m,next));
}
static bool maskChanged(const QString &id);
static void storeTransforms(QSettings &out){
    out.beginGroup("Transforms");
    // Keep the original 20-byte records readable by older adjustment files.
    // Store the optional curve words separately, keyed by the same layer GUID.
    static_assert(offsetof(PoseKey,curve)==20);
    for(auto &m:motions)if(!(m.base==m.keys) || (m.generated && m.animated && !m.keys.isEmpty() &&
            (maskChanged(m.id) || graphTangentState.contains(graphAxisId(m.id,0)) ||
             graphTangentState.contains(graphAxisId(m.id,1)) || graphTangentState.contains(graphAxisId(m.id,2))))){
        QByteArray data,types;data.reserve(m.keys.size()*20);
        for(auto &k:m.keys){
            data.append(reinterpret_cast<const char*>(&k),20);
            if(m.curved)types+=SessionFile::word(k.curve);
        }
        out.setValue(m.id,data);
        if(m.curved)out.setValue("CurveTypes/"+m.id,types);
    }
    out.endGroup();
}
static bool readTransforms(QSettings &in,const NewLayerIds &added,QMap<QString,Samples> &out){
    in.beginGroup("Transforms");
    foreach(QString id,in.childKeys()){
        auto it=motions.constFind(id);
        bool created=added.poses.contains(id);
        if(!created && (it==motions.constEnd() || it->generated))return false;
        bool rotation=created?added.poses.value(id):it->rotation;
        QByteArray raw=in.value(id).toByteArray();
        if((created && raw.isEmpty()) || raw.size()%20 || raw.size()>128*1024*1024)return false;
        auto &keys=out[id];keys.resize(raw.size()/20);
        auto types=in.value("CurveTypes/"+id).toByteArray();
        if(!created && it->curved && keys.isEmpty() && !it->log.below)return false;
        if(types.size()!=(!created && it->curved?4*keys.size():0))return false;
        for(int i=0;i<keys.size();++i){
            memcpy(&keys[i],raw.constData()+i*20,20);
            if(!types.isEmpty())memcpy(&keys[i].curve,types.constData()+i*4,4);
            if(!QtValidTransformWord(keys[i].curve) || keys[i].tick==INT_MIN)return false;
        }
        if(!created && !it->animated && (keys.size()!=1 || keys.first().tick!=0))return false;
        if(!created && !it->animated && (!transforms[it->target].drivers[it->rotation].isEmpty() || (transforms[it->target].blocked[it->rotation] && !added.released.contains(id))))return false;
        for(int i=0;i<keys.size();++i){
            if(i && keys[i].tick<=keys[i-1].tick)return false;
            float norm=0;
            for(float v:keys[i].v){if(!qIsFinite(v) || fabs(v)>1e7)return false;norm+=v*v;}
            if(rotation && fabs(norm-1)>.02f)return false;
        }
    }
    in.endGroup();return true;
}
struct Patch {int length;QByteArray bytes;};
using NewValueArrays=QMap<int,QPair<int,QByteArray>>;
static QString patchTransforms(const dmx::Document &doc,const QByteArray &original,QMap<int,Patch> &patches,NewValueArrays &missing){
    QMap<QString,const dmx::Element*> nodes;
    for(auto &n:doc.nodes)if(n.type=="DmeTransform" || n.type=="DmeVector3LogLayer" || n.type=="DmeQuaternionLogLayer")nodes.insert(clipGuid(n.guid.data()),&n);
    for(const auto &m:motions){
        if(m.generated || m.base==m.keys)continue;
        auto node=nodes.value(m.animated?m.id:m.target);
        if(!node)return QObject::tr("Missing transform in the source session.");
        int bytes=m.rotation?16:12,kind=m.rotation?13:10;
        if(!m.animated){
            auto a=node->find(m.rotation?"orientation":"position");
            if(!a || a->kind!=kind)return QObject::tr("Missing transform attribute.");
            patches[int(a->data)]={bytes,QByteArray((const char*)m.keys.first().v,bytes)};
            continue;
        }
        auto t=node->find("times"),v=node->find("values"),types=node->find("curvetypes"),compressed=node->find("compressed");
        if(!t || t->kind!=21 || (v && v->kind!=kind+14) || int(t->count)!=m.base.size() ||
           (m.curved?(!types || types->kind!=16 || types->count!=t->count):(types && types->count)) ||
           (compressed && compressed->kind!=6))
            return QObject::tr("Unsupported position or orientation encoding.");
        auto block=compressed?doc.binary(*compressed):dmx::View();
        if(block!=dmx::View(m.originalPacked.constData(),m.originalPacked.size()) ||
           (block.empty()?(!v || t->count!=v->count):(v && v->count)))
            return QObject::tr("The source transform layer no longer matches the loaded animation.");
        for(int i=0;i<m.base.size();++i)
            if(doc.number(*t,i)!=m.base[i].tick)return QObject::tr("Source transform key time mismatch.");
        // Edited layers use native SetAllKeys semantics. Do not quantize a
        // second time. An untouched or undone layer bypasses this entire path.
        if(!block.empty())patches[int(compressed->data)]={4+int(block.size()),SessionFile::word(0)};
        if(m.curved){
            for(int i=0;i<m.base.size();++i)if(doc.number(*types,i)!=m.base[i].curve)
                return QObject::tr("Source transform curve type mismatch.");
            QByteArray words=SessionFile::word(m.keys.size());
            for(const auto &k:m.keys)words+=SessionFile::word(k.curve);
            patches[int(types->data)-4]={4+4*int(m.base.size()),words};
        }
        QByteArray times=SessionFile::word(m.keys.size()),values=times;
        int prior=0;
        for(const auto &k:m.keys){
            times+=SessionFile::word(k.tick);
            while(prior<m.base.size() && m.base[prior].tick<k.tick)++prior;
            // The DMX reader normalizes some quaternions. Reuse the encoded
            // components for unchanged keys even within a modified track.
            if(block.empty() && prior<m.base.size() && m.base[prior].tick==k.tick &&
               !memcmp(k.v,m.base[prior].v,bytes))
                values.append(original.constData()+v->data+size_t(prior)*bytes,bytes);
            else values.append(reinterpret_cast<const char*>(k.v),bytes);
        }
        patches[int(t->data)-4]={4+4*int(m.base.size()),times};
        if(v)patches[int(v->data)-4]={4+bytes*int(v->count),values};
        else missing.insert(int(node-doc.nodes.data()),qMakePair(kind+14,values));
    }
    return QString();
}
