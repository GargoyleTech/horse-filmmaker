// Scale is an optional property on the transform itself, not a flex.
namespace ScaleControls {
static QMap<QString,GeneratedSet> active;
static int revision=0;
static QString key(const QString &id){return layerKey(id,"scale");}
static bool candidate(const TransformData &t){
    auto owner=s.uid(t.model);
    return (addedModels.contains(owner) || s.recorded.contains(owner)) && t.model!=-1 && t.bone>=-1 && t.ref.transform && !QtHasScale(t.ref.transform);
}
static bool install(const QString &id,bool on){
    auto t=transforms.value(id);
    if(active.contains(id)==on || !t.ref.transform || (on && !candidate(t)))return false;
    auto host=modelHosts.value(s.uid(t.shot));
    if(!host.shot)return false;
    auto label=(t.bone==-1?QByteArray("rootTransform"):t.name.toUtf8())+"_scale";
    auto live=active.value(id);QtLog log={};
    live.channels.clock.film=s.film;live.channels.clock.fps=s.fps;
    if(!QtInstallScale(host.shot,t.ref.transform,label.constData(),on,live.channels,log))return false;
    auto guid=QByteArray::fromHex(id.toLatin1());
    if(on){
        auto layer=layerId(id,"scale");float initial=.1f;
        QtRegisterLog(log,t.shot,-1,"Scale",label.constData(),layer.constData(),1,&live.channels.start,&initial,.1f);
        QtScaleLayer(layer.constData(),guid.constData(),false);
        auto c=curveFor(key(id));c->generated=true;
        live.scalars<<c->id;active.insert(id,live);
        drivenFields[guid].insert("scale");
    }else{
        live.clear();active.remove(id);
        drivenFields[guid].remove("scale");
    }
    ++revision;++s.revision;return true;
}
class Add:public QUndoCommand{
    QString id;
    bool first=true;
public:
    Add(QString target):id(target){setText(QObject::tr("Add Scale Control"));}
    void redo(){if(!first)install(id,true);first=false;}
    void undo(){install(id,false);}
};
static bool expect(const QStringList &ids,NewLayerIds &layers){
    for(const auto &id:ids){
        if(!layers.transforms.contains(id)){
            auto t=transforms.constFind(id);
            if(t==transforms.constEnd() || motions.value(staticId(id,false)).generated || (!active.contains(id) && !candidate(*t)))return false;
        }
        if(layers.floats.contains(key(id)))return false;
        layers.floats[key(id)]="value";
    }
    return true;
}
}
void QtScaleLayer(const void *layer,const void *target,bool direct){
    auto c=curveFor(clipGuid(layer));auto it=transforms.constFind(clipGuid(target));
    if(!c || it==transforms.constEnd())return;
    c->scaleOwner=it->model;c->attribute=direct?"scale":"value";
    if(direct)c->sliderHigh=10;
    if(c->path.isEmpty())c->path="Scale";
}
