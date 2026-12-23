// Editing keeps native 1/10000-second ticks, including sub-frame keys.
// Commands own value snapshots. CDmeTypedLogLayer owns the playback data.
// Keep interpolation with the sample through history, previews and retiming.
// Linear logs have no words. Zero on a curved log is an authored default.
struct Keys:QMap<int,float> {
    QMap<int,int> words;
    int remove(int t){words.remove(t);return QMap<int,float>::remove(t);}
    void clear(){words.clear();QMap<int,float>::clear();}
    iterator erase(iterator it){words.remove(it.key());return QMap<int,float>::erase(it);}
    bool operator==(const Keys &other)const{return static_cast<const QMap<int,float>&>(*this)==static_cast<const QMap<int,float>&>(other) && words==other.words;}
    bool operator!=(const Keys &other)const{return !(*this==other);}
};
// SFM stores graph bookmarks on the log, independently of the denser
// layer samples used at playback. Keep the distinction through undo and save.
using SampleMask=QSet<int>;
using SampleMasks=QMap<QString,SampleMask>;
static SampleMasks generatedTicks,originalTicks;
// CGraphCurveKey state flags are modified, unified, weighted. Selection
// lives in the view and never belongs in the saved key state.
struct TangentState {
    int flags=6,inMode=0,outMode=0,inTime=0,outTime=0;
    float inDelta=0,outDelta=0;
    bool operator==(const TangentState &s)const{
        return flags==s.flags && inMode==s.inMode && outMode==s.outMode &&
            inTime==s.inTime && outTime==s.outTime && inDelta==s.inDelta && outDelta==s.outDelta;
    }
};
using TangentKeys=QMap<int,TangentState>;
using TangentRows=QMap<QString,TangentKeys>;
static TangentRows graphTangentState;
class TangentCommand:public QUndoCommand {
    QString id;
    TangentKeys before,after;
    void set(const TangentKeys &data){
        if(data.isEmpty())graphTangentState.remove(id);
        else graphTangentState[id]=data;
    }
public:
    TangentCommand(const QString &row,const TangentKeys &data):id(row),before(graphTangentState.value(row)),after(data){}
    void undo(){set(before);}
    void redo(){set(after);}
};
// The layer mask contains samples hidden on every axis. Individual axes
// only need an override if more samples are hidden on that component.
static QString graphAxisId(const QString &layer,int axis){return layer+"~"+QString::number(axis);}
static SampleMask graphAxisMask(const QString &layer,int axis){
    return generatedTicks.value(graphAxisId(layer,axis),generatedTicks.value(layer));
}
// A detached transform may have axis overrides without a shared entry.
static QStringList graphMaskIds(const QString &layer){
    QStringList ids;ids<<layer;
    for(int axis=0;axis<3;++axis)ids<<graphAxisId(layer,axis);
    return ids;
}
static void setMask(const QString &id,const SampleMask &ticks){
    if(ticks.isEmpty())generatedTicks.remove(id);
    else generatedTicks[id]=ticks;
}
struct MaskEdit {
    SampleMask before,after;
    MaskEdit(const QString &id,const SampleMask *mask):before(generatedTicks.value(id)),after(mask?*mask:before){}
};
// Return only exposed lower-layer breakpoints. Include the tick just
// outside either end of the top span. A layer cut is discontinuous.
// Range edits extending the top beyond one end may also cover a gap
// between the old and new spans. Retain the motion in that gap.
static QVector<int> exposedTicks(const QtLog &log,int lo,int hi,int first,int last,bool bridge=false){
    QVector<int> result;
    if(!log.lowerTicks || lo>hi)return result;
    auto collect=[&](int a,int b){
        if(a>b)return;
        result.append(a);
        log.lowerTicks(log,a,b,&result,[](void *ctx,int t){static_cast<QVector<int>*>(ctx)->append(t);});
        result.append(b);
    };
    if(first>last)collect(lo,hi);
    else{
        if(lo<first)collect(lo,bridge?first-1:qMin(hi,first-1));
        if(hi>last)collect(bridge?last+1:qMax(lo,last+1),hi);
    }
    std::sort(result.begin(),result.end());
    result.erase(std::unique(result.begin(),result.end()),result.end());
    return result;
}
static QVector<int> layerTicks(const QtLog &log,const Keys &keys,int lo,int hi,bool bridge=false){
    return exposedTicks(log,lo,hi,keys.isEmpty()?1:keys.constBegin().key(),keys.isEmpty()?0:(keys.constEnd()-1).key(),bridge);
}
// Also used by the Motion Editor clipboard and animated presets.
// Test quarters as well as the midpoint to catch symmetric ease curves.
template<class Sampler> static bool sampleFloatInterval(Sampler &sink,const PoseKey &a,const PoseKey &b){
    qint64 span=qint64(b.tick)-a.tick;
    if(span<=1)return sink.push(b);
    // A symmetric ease can pass a midpoint check despite substantial
    // curvature on both sides. Probe both quarters as well.
    PoseKey middle={};
    bool split=false;
    for(int part:{2,1,3}){
        qint64 delta=span*part/4;
        if(!delta || (part!=2 && delta==span/2))continue;
        PoseKey p={};
        if(!sink.sample(int(a.tick+delta),p))return false;
        if(part==2)middle=p;
        double line=a.v[0]+(double(b.v[0])-a.v[0])*delta/span;
        if(qAbs(line-p.v[0])>1.e-5+2.e-6*qAbs(line)){split=true;break;}
    }
    return split?sampleFloatInterval(sink,a,middle) && sampleFloatInterval(sink,middle,b):sink.push(b);
}

struct Curve {
    QtLog b;
    int shot,model;
    QString name,group,id,path;
    QString camera,attribute,setOwner,lightOwner,coneField;
    QString pairedLayer,pairedLabel;
    bool leftChannel=false;
    int lensOperator=-1,eyeOwner=-1,rigOwner=-1,scaleOwner=-1;
    mutable int lensRevision=-1;
    mutable float lensBase=0,lensScale=1;
    bool generated=false;
    float sliderLow=0,sliderHigh=1;
    double sliderScale()const{return sliderHigh-sliderLow<.1f && qAbs(sliderLow)<1000.f?1000000.:1000.;}
    int sliderValue(float v)const{return qRound(sliderScale()*qBound(sliderLow,v,sliderHigh));}
    int order=1000000;
    unsigned rgb=0;
    float neutral;
    // An expression input with no keys may hold a value that differs
    // from the control default used for reset.
    bool hasEmptyValue=false;
    float emptyValue=0;
    Keys base,keys;
    // Only a transform graph display samples a native vector/rotation
    // through this scalar adapter.
    float (*component)(const float*,int)=nullptr;
    int componentIndex=0;
    bool allowEmpty()const{return b.layerCount>1 && b.below;}
    bool canEraseLastOrMore()const{return keys.size()>1 || (allowEmpty() && !keys.isEmpty());}
    void includeLower(Keys &next,int lo,int hi,SampleMask *mask=nullptr)const{
        for(int t:layerTicks(b,keys,lo,hi,true))if(!next.contains(t)){
            next[t]=sample(t);if(mask)mask->insert(t);
        }
    }
    int time(int f)const{return b.tick(b,f);}
    double frame(int t)const{return b.frame(b,t);}
    float sample(int tick)const{return sample(tick,keys);}
    float sample(int tick,const Keys &keys)const{
        bool lower=b.below && (keys.isEmpty() || tick<keys.constBegin().key() || tick>(keys.constEnd()-1).key());
        if(lower || (component && b.sampleTransform)){
            float v[4]={};
            if((lower?b.below:b.sampleTransform)(b,tick,v)){
                float result=component?component(v,componentIndex):v[0];
                if(component && componentIndex>=3 && !keys.isEmpty()){
                    // Use the same angle branch as the nearby key handles.
                    auto hi=keys.lowerBound(tick);
                    double ref=hi==keys.constEnd()?(hi-1).value():hi.value();
                    if(hi!=keys.constEnd() && hi!=keys.constBegin()){
                        auto lo=hi-1;
                        ref=lo.value()+(ref-lo.value())*(double(tick)-lo.key())/(double(hi.key())-lo.key());
                    }
                    result+=float(360*std::round((ref-result)/360.));
                }
                return result;
            }
        }
        // The preview is published to the native layer before graph paint.
        // Spline and clamped logs can differ even at an authored key time.
        if(b.sampleCurve && !keys.isEmpty())return b.sampleCurve(b,tick);
        if(keys.isEmpty())return hasEmptyValue?emptyValue:neutral;
        auto hi=keys.lowerBound(tick);
        if(hi==keys.constEnd())return (hi-1).value();
        if(hi==keys.constBegin() || hi.key()==tick)return hi.value();
        auto lo=hi-1;
        return lo.value()+(hi.value()-lo.value())*((double(tick)-lo.key())/(double(hi.key())-lo.key()));
    }
    void apply(const Keys &next){
        if(keys==next)return;
        if(b.writeCurve && next.isEmpty() && !allowEmpty())return;
        keys=next;
        if(b.writeCurve){
            // Newly inserted keys inherit the native default. Remove any
            // orphan metadata left by a range replacement.
            QMap<int,int> words;
            for(auto k=keys.constBegin();k!=keys.constEnd();++k)
                words.insert(k.key(),next.words.value(k.key()));
            keys.words=words;
        }else keys.words.clear();
        publish(keys);
    }
    void publish(const Keys &keys)const{
        QVector<int> t;QVector<float> v;
        t.reserve(keys.size());v.reserve(keys.size());
        for(auto i=keys.constBegin();i!=keys.constEnd();++i){t<<i.key();v<<i.value();}
        if(b.writeCurve){
            if(t.isEmpty() && !allowEmpty())return;
            QVector<int> words;words.reserve(t.size());
            for(int tick:t)words.append(keys.words.value(tick));
            b.writeCurve(b,t.size(),t.constData(),v.constData(),words.constData());
        }else b.write(b,t.size(),t.constData(),v.constData());
        ++s.revision;
    }
    QString flex()const{return s.uid(shot)+"/"+s.uid(model)+"/"+name;}
};
static bool validLensSample(const Curve *c,const QString &field,float key);
static QMap<QString,Curve> curves;
static QMap<QString,QString> flexLogs;
static Curve *curveFor(const QString &id){
    auto i=curves.find(id);return i==curves.end()?0:&i.value();
}
void QtRegisterLog(const QtLog &binding,int shot,int model,const char *group,const char *name,
                   const void *guid,int count,const int *times,const float *values,float neutral){
    Curve c;
    c.b=binding;c.shot=shot;c.model=model;c.group=utf(group);c.name=utf(name);
    c.id=QString::fromLatin1(QByteArray((const char*)guid,16).toHex());
    c.neutral=qIsFinite(neutral)?neutral:0;
    for(int i=0;i<count;++i){
        if(!qIsFinite(values[i]) || (i && times[i]<=times[i-1]))return;
        c.keys.insert(times[i],values[i]);
        if(binding.curveWord)c.keys.words.insert(times[i],binding.curveWord(binding,i));
    }
    c.base=c.keys;
    if(curves.contains(c.id))return;
    curves.insert(c.id,c);
    if(model!=-1)flexLogs[c.flex()]=c.id;
}
// Keep both layer IDs on the curves themselves. A generated model can be
// removed and recreated under the same IDs by undo without a scene reload.
void QtStereoControl(int shot,const void *leftLayer,const void *rightLayer,const char *label){
    auto lookup=[](const void *id){return curveFor(QString::fromLatin1(QByteArray((const char*)id,16).toHex()));};
    auto l=lookup(leftLayer),r=lookup(rightLayer);
    if(!l || !r || l==r || l->shot!=shot || r->shot!=shot || l->model!=r->model || l->setOwner!=r->setOwner ||
       !l->pairedLayer.isEmpty() || !r->pairedLayer.isEmpty() || !label || !*label)return;
    l->pairedLayer=r->id;r->pairedLayer=l->id;
    l->leftChannel=true;
    l->pairedLabel=r->pairedLabel=utf(label);
}
static QString stereoPeer(const QString &id){
    auto c=curves.constFind(id);
    if(c==curves.constEnd() || c->pairedLayer.isEmpty())return {};
    auto peer=curves.constFind(c->pairedLayer);
    return peer!=curves.constEnd() && peer->pairedLayer==id && peer->shot==c->shot?c->pairedLayer:QString();
}
static QString stereoName(const QString &id){
    auto c=curves.constFind(id);
    return c!=curves.constEnd()?c->pairedLabel:QString();
}
static bool stereoLeft(const QString &id){
    auto c=curves.constFind(id);
    return c!=curves.constEnd() && c->leftChannel;
}
void QtScaledLightCone(const void *layer,const void *light,const char *field,int op){
    auto guid=[](const void *id){return QString::fromLatin1(QByteArray((const char*)id,16).toHex());};
    if(auto c=curveFor(guid(layer))){
        c->lightOwner=guid(light);c->coneField=utf(field).toLower();
        c->attribute="value";c->lensOperator=op;
    }
}
void QtScaledLens(const void *layer,const void *camera,const char *attribute,int op){
    auto guid=[](const void *id){return QString::fromLatin1(QByteArray((const char*)id,16).toHex());};
    if(auto c=curveFor(guid(layer))){
        c->camera=guid(camera);c->attribute=utf(attribute).toLower();c->lensOperator=op;
    }
}
void QtChannelTarget(const void *layer,const void *camera,const char *attribute){
    auto guid=[](const void *id){return QString::fromLatin1(QByteArray((const char*)id,16).toHex());};
    auto c=curveFor(guid(layer));if(!c)return;
    if(camera)c->camera=guid(camera);
    c->attribute=utf(attribute).toLower();
    if(c->attribute=="fieldofview" || c->attribute=="horizontalfov" || c->attribute=="verticalfov"){c->sliderLow=1;c->sliderHigh=179;}
    else if(c->attribute=="eyes_convergence"){c->sliderLow=-45;c->sliderHigh=45;}
    else if(c->attribute=="intensity")c->sliderHigh=10;
    else if(c->attribute=="focaldistance" || c->attribute=="zeroparallaxdistance")c->sliderHigh=1024;
    else if(c->attribute=="eyeseparation")c->sliderHigh=10;
    else if(c->attribute=="tonemapscale" || c->attribute=="bloomscale")c->sliderHigh=5;
    else if(c->attribute=="ssaobias")c->sliderHigh=.01f;
    else if(c->attribute=="ssaostrength")c->sliderHigh=5;
    else if(c->attribute=="ssaoradius")c->sliderHigh=100;
    else if(c->attribute=="bloomwidth")c->sliderHigh=32;
    else if(c->attribute=="aperture")c->sliderHigh=64;
    for(float v:c->base){
        c->sliderLow=qMin(c->sliderLow,qMax(-1000000.f,v));c->sliderHigh=qMax(c->sliderHigh,qMin(v,1000000.f));
    }
}
void QtControlGroup(const void *guid,const char *path,int order,unsigned color){
    if(Curve *c=curveFor(QString::fromLatin1(QByteArray((const char*)guid,16).toHex()))){
        c->path=utf(path);c->order=order;c->rgb=color;
    }
}
void QtLightComponent(const void *layer,const void *owner,const char *component){
    auto guid=[](const void *id){return QString::fromLatin1(QByteArray((const char*)id,16).toHex());};
    if(auto c=curveFor(guid(layer))){
        c->lightOwner=guid(owner);
        c->attribute=utf(component).toLower();
    }
}
void QtSetOwner(const void *layer,const void *object){
    auto guid=[](const void *id){return QString::fromLatin1(QByteArray((const char*)id,16).toHex());};
    if(auto c=curveFor(guid(layer)))c->setOwner=guid(object);
}
void QtRigOwner(const void *layer,int model){
    if(auto c=curveFor(QString::fromLatin1(QByteArray((const char*)layer,16).toHex())))c->rigOwner=model;
}
void QtEyeOwner(const void *layer,int model){
    if(auto c=curveFor(QString::fromLatin1(QByteArray((const char*)layer,16).toHex()))){
        c->eyeOwner=model;
    }
}
class KeyEdit : public QUndoCommand {
    QString layer;
    Keys before,after;
    int gesture;
public:
    MaskEdit samples;
    KeyEdit(Curve *log,const Keys &next,int drag,const SampleMask *mask=nullptr):layer(log->id),before(log->keys),after(next),gesture(drag),samples(layer,mask){
        if(!mask)for(int t:samples.before)if(!next.contains(t) || next.value(t)!=before.value(t))samples.after.remove(t);
        setText(QObject::tr("Edit %1").arg(log->name));
    }
    void undo(){setMask(layer,samples.before);if(auto c=curveFor(layer))c->apply(before);}
    void redo(){setMask(layer,samples.after);if(auto c=curveFor(layer))c->apply(after);}
    int id()const{return gesture?2:-1;}
    bool mergeWith(const QUndoCommand *cmd){
        auto other=static_cast<const KeyEdit*>(cmd);
        if(layer!=other->layer || gesture!=other->gesture)return false;
        after=other->after;samples.after=other->samples.after;return true;
    }
};
static int nextGesture(){static int n=0;return ++n;}
static void storeLogs(QSettings &out){
    out.beginGroup("FloatLogs");
    for(auto i=curves.constBegin();i!=curves.constEnd();++i){
        if(i->base==i->keys && !(i->generated && !i->keys.isEmpty() && graphTangentState.contains(i.key())))continue;
        QByteArray bytes;
        QDataStream data(&bytes,QIODevice::WriteOnly);
        data.setFloatingPointPrecision(QDataStream::SinglePrecision);
        for(auto j=i->keys.constBegin();j!=i->keys.constEnd();++j)data<<qint32(j.key())<<j.value();
        out.setValue(i.key(),bytes);
        if(i->b.writeCurve){
            QByteArray words;
            QDataStream types(&words,QIODevice::WriteOnly);
            for(auto j=i->keys.constBegin();j!=i->keys.constEnd();++j)types<<qint32(i->keys.words.value(j.key()));
            out.setValue("CurveTypes/"+i.key(),words);
        }
    }
    out.endGroup();
}
struct NewLayerIds {
    QSet<QString> transforms,released;
    QMap<QString,bool> poses;
    QMap<QString,QString> floats;
};
static bool readLogs(QSettings &in,const NewLayerIds &added,QMap<QString,Keys> &pending){
    in.beginGroup("FloatLogs");
    foreach(QString id,in.childKeys()){
        auto c=curveFor(id);
        if((!c || c->generated) && !added.floats.contains(id))return false;
        auto field=added.floats.value(id,c?c->attribute:QString());
        QByteArray bytes=in.value(id).toByteArray();
        if((added.floats.contains(id) && bytes.isEmpty()) || bytes.size()%8 || bytes.size()>64*1024*1024)return false;
        QDataStream data(bytes);data.setFloatingPointPrecision(QDataStream::SinglePrecision);
        Keys &log=pending[id];
        bool curved=c && c->b.writeCurve;
        QByteArray words=in.value("CurveTypes/"+id).toByteArray();
        if(curved?((bytes.isEmpty() && !c->allowEmpty()) || words.size()!=bytes.size()/2):!words.isEmpty())return false;
        QDataStream types(words);
        while(!data.atEnd()){
            qint32 t;float v;data>>t>>v;
            if(data.status()!=QDataStream::Ok || !qIsFinite(v) || (!log.isEmpty() && t<=(log.constEnd()-1).key()))return false;
            // A remapped lens has normalized values in this stream and
            // the corresponding limits in ElementFields. Validate the
            // pair in syncRemapNeutrals once those fields are restored.
            if((!c || c->lensOperator==-1) && !validLensSample(c,field,v))return false;
            if(curved){
                qint32 word;types>>word;
                if(t==INT_MIN || types.status()!=QDataStream::Ok || (unsigned(word)&~0x0f0fu))return false;
                log.words.insert(t,word);
            }
            log.insert(t,v);
        }
    }
    in.endGroup();
    return in.status()==QSettings::NoError;
}
