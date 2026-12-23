static void expectEyes(NewLayerIds &layers,const QString &id){
    GeneratedSet::expectTransform(layers,id,"viewTarget");
    layers.floats[layerKey(id,"localViewTargetFactor")]="localviewtargetfactor";
    layers.floats[layerKey(id,"eyes_convergence")]="value";
}
static void registerEyes(GeneratedSet &live,const QString &id,int shot,int model,const QString &name,const LiveEyes &eyes){
    live.transform(id,shot,model,-2,"viewTarget",eyes.target);
    live.scalar(id,shot,-1,name,"localViewTargetFactor",0,eyes.local,1200,0);
    live.scalar(id,shot,-1,name,"eyes_convergence",.5f,eyes.convergence,1201,.5f);
    for(auto field:{"localViewTargetFactor","eyes_convergence"}){
        auto guid=layerId(id,field);
        QtControlGroup(guid.constData(),"",field[0]=='l'?1200:1201,0x68bdc9);
        QtEyeOwner(guid.constData(),model);
    }
}
// Stable IDs survive undo and reload. Handles belong to the open document.
struct AddedModel {
    struct Heel {int bone;float pos[3];};
    QMap<QByteArray,Heel> heels;
    bool eyes=false,procedures=true;
    bool hasEyeFlex()const{
        bool capable=false;
        for(auto &f:flex){
            auto name=QByteArray(f.name).toLower();
            if(name=="eyes_updown" || name=="eyes_rightleft")capable=true;
            if(name=="localviewtargetfactor" || name=="eyes_convergence" || name=="viewtarget")return false;
        }
        return capable;
    }
    QString id,shot,name,path;
    ModelPose pose={};
    int handle=-1,skins=1;
    QVector<BonePose> base,bones;
    QSet<int> procedural;
    QVector<FlexPose> flex;
    QMap<int,ModelPose> offsets;
    QStringList bodyNames,skinLabels;
    QVector<QStringList> partLabels;
    QVector<int> bases,counts;
    GeneratedSet live;
    // Map entities: the studio sequence posing the new skeleton (empty keeps
    // the bind pose), the cycle within it and the static root scale.
    QString sequence;
    float cycle=0,scale=1;
    QByteArray boneLabel(int i)const{return "bone "+QByteArray::number(i)+" ("+QByteArray(bones[i].name)+")";}
    void expect(NewLayerIds &ids)const{
        if(eyes)expectEyes(ids,id);
        GeneratedSet::expectTransform(ids,id,"rootTransform");
        for(int i=0;i<bones.size();++i)GeneratedSet::expectTransform(ids,id,boneLabel(i));
        for(const auto &f:flex)ids.floats[layerKey(id,f.name)]="flexweight";
    }
};
typedef QMap<QString,AddedModel> AddedModels;
static AddedModels addedModels;
static QMap<QString,GeneratedSet> attachedEyes;
static QMap<QString,ModelHost> modelHosts;
static QStringList modelRoots;
#include "lights.inl"
#include "particle_sets.inl"
#include "material_sets.inl"
#include "scale_sets.inl"
#include "scale_writer.inl"
static void clearModels(){ScaleControls::active.clear();MaterialSets::clear();attachedEyes.clear();particlePoints.clear();numericParticlePoints.clear();createdParticles.clear();particleRoots.clear();lights.clear();modelHosts.clear();addedModels.clear();modelRoots.clear();}
void QtModelHost(const void *id,const ModelHost &host,const char *paths){
    modelHosts.insert(clipGuid(id),host);
    if(modelHosts.size()!=1)return;
    foreach(QString path,QString::fromLocal8Bit(paths).split(';',Qt::SkipEmptyParts)){
        QDir fx(path);if(fx.cd("particles") && !particleRoots.contains(fx.absolutePath(),Qt::CaseInsensitive))particleRoots<<fx.absolutePath();
        QDir dir(path);if(!dir.cd("models"))continue;
        QString folder=dir.absolutePath();
        if(!modelRoots.contains(folder,Qt::CaseInsensitive))modelRoots.append(folder);
    }
}
#include "skeleton.inl"
static bool validModel(AddedModel &m,bool describe=false,QString *problem=nullptr,QVector<StudioMenuPart> *menuParts=nullptr){
    auto fail=[&](const QString &description){
        if(problem)*problem=description;
        return false;
    };
    const auto h=modelHosts.value(m.shot);
    if(!h.shot || m.name.trimmed().isEmpty() || m.name.size()>128 || m.name.contains(QChar(0))
       || !m.path.startsWith("models/",Qt::CaseInsensitive) || !m.path.endsWith(".mdl",Qt::CaseInsensitive)
       || m.path.contains("..") || m.path.contains(':') || m.path.contains('\\') || m.path.contains(QChar(0))
       || m.path.toUtf8().size()>=250 || m.pose.skin<0 || m.pose.body<0)
        return fail(QObject::tr("Enter a valid mounted model path under models/."));
    for(float f:{m.pose.x,m.pose.y,m.pose.z,m.pose.pitch,m.pose.yaw,m.pose.roll})
        if(!qIsFinite(f) || fabs(f)>1000000)return fail(QObject::tr("The model transform is out of range."));
    QByteArray data;
    const auto read=h.read(m.path.toUtf8(),&data,[](void *d,const char *p,int n){static_cast<QByteArray*>(d)->append(p,n);});
    if(read!=ModelRead::Ok){
        if(!problem)return false;
        const QString stem=m.path.chopped(4);
        switch(read){
            case ModelRead::MissingModel:return fail(QObject::tr("The model was not found in mounted content.\n%1").arg(m.path));
            case ModelRead::InvalidModel:return fail(QObject::tr("The MDL header or file size is invalid.\n%1").arg(m.path));
            case ModelRead::MissingVvd:return fail(QObject::tr("Missing vertex data.\n%1.vvd").arg(stem));
            case ModelRead::InvalidVvd:return fail(QObject::tr("The VVD header or checksum does not match the model.\n%1.vvd").arg(stem));
            case ModelRead::MissingVtx:return fail(QObject::tr("Missing DirectX 9 mesh data.\n%1.dx90.vtx").arg(stem));
            case ModelRead::InvalidVtx:return fail(QObject::tr("The VTX header or checksum does not match the model.\n%1.dx90.vtx").arg(stem));
            default:return false;
        }
    }
    if(!readSkeleton(m,data,menuParts))return fail(QObject::tr("This MDL version or skeleton is unsupported.\n%1").arg(m.path));
    if(m.pose.skin>=m.skins)return fail(QObject::tr("The selected skin is unavailable.\n%1").arg(m.path));
    if(describe)describeAppearance(m,data,menuParts);
    return true;
}
#include "eye_sets.inl"
// Pose m.bones from the first frame of m.sequence with the model's default
// pose parameters, as a freshly spawned map entity stands. A label the model
// does not have falls back to sequence 0 (and clears the name).
static bool poseSequence(AddedModel &m,int fallback=0){
    struct Choice {QString wanted;int index;SequenceMix mix;} choice={m.sequence,-1,{}};
    auto model=QtOpenSequences(m.path.toUtf8(),m.bones.size(),&choice,
        [](void *c,const char *label,int index,bool){
            auto &choice=*static_cast<Choice*>(c);
            if(!choice.wanted.compare(QString::fromUtf8(label),Qt::CaseInsensitive))choice.index=index;
        },
        [](void *c,const char *,int index,float,float,float value){
            if(index>=0 && index<24)static_cast<Choice*>(c)->mix.pose[index]=value;
        });
    if(!model){m.sequence.clear();return false;}
    if(choice.index<0){m.sequence.clear();choice.index=qMax(0,fallback);}
    choice.mix.index[0]=choice.index;
    QVector<BonePose> pose=m.base;
    bool ok=QtSequenceSample(model,choice.mix,m.cycle,0,pose.data(),pose.size(),nullptr,nullptr,nullptr);
    if(!ok && choice.index){
        choice.mix.index[0]=0;
        ok=QtSequenceSample(model,choice.mix,m.cycle,0,pose.data(),pose.size(),nullptr,nullptr,nullptr);
    }
    QtCloseSequences(model);
    if(ok)m.bones=pose;
    return ok;
}
static bool putModel(const AddedModel &m,bool present){
    auto host=modelHosts.value(m.shot);
    auto old=addedModels.value(m.id);
    if(!host.shot)return false;
    bool create=present && old.handle==-1;
    QVector<LiveTransform> parts(create?m.bones.size()+1:0);
    QVector<QtLog> logs(create?m.flex.size():0);
    LiveModel bound={old.live.channels,parts.data(),logs.data()};
    LiveEyes eyes={};if(create && m.eyes)bound.eyes=&eyes;
    bound.scale=m.scale;
    if(create){
        bound.channels.clock.film=s.film;
        bound.channels.clock.fps=s.fps;
    }
    if(!present && old.handle!=-1){
        for(auto id:old.live.poses)if(ScaleControls::active.contains(id))ScaleControls::install(id,false);
        old.live.clear();
    }
    int handle=host.apply(host.shot,old.handle,m.name.toUtf8(),m.path.toUtf8(),present?&m.pose:nullptr,
                          m.bones.constData(),m.bones.size(),m.flex.constData(),m.flex.size(),bound);
    if(present && handle==-1)return false;
    if(present){
        QtModelProcedures(handle,m.procedures);
        AddedModel copy=m;copy.handle=handle;
        copy.live=old.live;s.ids[handle]=m.id;
        if(create){
            auto &live=copy.live;
            live.channels=bound.channels;
            int shot=cameraGroups.value(m.shot).shot;
            live.transform(m.id,shot,handle,-1,"rootTransform",parts[0]);
            for(int i=0;i<m.bones.size();++i)live.transform(m.id,shot,handle,i,m.boneLabel(i),parts[i+1]);
            for(int i=0;i<m.flex.size();++i){
                auto &f=m.flex[i];live.scalar(m.id,shot,handle,m.name,f.name,f.neutral,logs[i],i,f.neutral);
            }
            // Mirror the exact pairing used by the live model and DMX writers.
            for(int i=0;i<m.flex.size();++i)if(QtFlexSide(m.flex.constData(),m.flex.size(),i)==1){
                QByteArray label=m.flex[i].name+5;
                auto left=layerId(m.id,m.flex[i].name),right=layerId(m.id,"right_"+label);
                QtStereoControl(shot,left.constData(),right.constData(),label.constData());
            }
            if(m.eyes)registerEyes(live,m.id,shot,handle,m.name,eyes);
        }
        addedModels[m.id]=copy;
    }else{addedModels.remove(m.id);s.ids.remove(old.handle);}
    ++s.revision;return true;
}
class ModelChange:public QUndoCommand{
    AddedModel before,after;
    SetKeys saved;
    QStringList scales;
    bool remove;
public:
    ModelChange(const AddedModel &m,bool deleting=false):before(addedModels.value(m.id)),after(m),remove(deleting){
        if(remove){
            saved.capture(before.live);
            for(auto id:before.live.poses)if(ScaleControls::active.contains(id)){
                scales<<id;saved.capture(ScaleControls::active[id]);
            }
        }
        setText((remove?QObject::tr("Delete %1"):before.id.isEmpty()?QObject::tr("Add %1"):QObject::tr("Transform %1")).arg(m.name));
    }
    void redo(){putModel(after,!remove);}
    void undo(){
        if(before.id.isEmpty()){putModel(after,false);return;}
        if(!putModel(before,true) || !remove)return;
        for(auto id:scales)ScaleControls::install(id,true);
        saved.restore();
    }
};
static void storeModels(QSettings &out){
    out.beginGroup("NewModels");
    for(const auto &m:addedModels){
        QByteArray data;QDataStream stream(&data,QIODevice::WriteOnly);
        const auto &p=m.pose;
        stream<<m.shot<<m.name<<m.path<<p.x<<p.y<<p.z<<p.pitch<<p.yaw<<p.roll<<p.skin<<p.body;
        stream<<int(m.offsets.size());
        for(int i:m.offsets.keys()){
            auto d=m.offsets.value(i);stream<<i<<d.x<<d.y<<d.z<<d.pitch<<d.yaw<<d.roll;
        }
        stream<<m.eyes<<m.procedures;
        stream<<m.sequence<<m.cycle<<m.scale;
        out.setValue(m.id,data);
    }
    out.endGroup();
}
static bool readModels(QSettings &in,AddedModels &result,QString *error){
    in.beginGroup("NewModels");
    foreach(QString id,in.childKeys()){
        if(!QRegExp("[a-f0-9]{32}").exactMatch(id))return false;
        AddedModel m;m.id=id;
        QByteArray data=in.value(id).toByteArray();QDataStream stream(&data,QIODevice::ReadOnly);
        auto &p=m.pose;
        stream>>m.shot>>m.name>>m.path>>p.x>>p.y>>p.z>>p.pitch>>p.yaw>>p.roll>>p.skin>>p.body;
        if(stream.status()!=QDataStream::Ok)return false;
        if(!validModel(m,false,error)){
            if(error)*error=QObject::tr("Model '%1' (%2) in shot %3: %4").arg(m.name,m.path,m.shot,*error);
            return false;
        }
        if(!stream.atEnd()){
            int count=0;stream>>count;if(count<0 || count>m.bones.size())return false;
            for(int k=0;k<count;++k){
                int i=-1;ModelPose d={};stream>>i>>d.x>>d.y>>d.z>>d.pitch>>d.yaw>>d.roll;
                if(i<0 || i>=m.bones.size())return false;
                for(float v:{d.x,d.y,d.z,d.pitch,d.yaw,d.roll})if(!qIsFinite(v) || fabs(v)>1000000)return false;
                poseBone(m,i,d);
            }
        }
        if(!stream.atEnd())stream>>m.eyes;
        if(!stream.atEnd())stream>>m.procedures;
        if(!stream.atEnd())stream>>m.sequence>>m.cycle>>m.scale;
        if(stream.status()!=QDataStream::Ok || !stream.atEnd() || (m.eyes && !m.hasEyeFlex()))return false;
        if(!qIsFinite(m.cycle) || !qIsFinite(m.scale) || m.cycle<0 || m.cycle>1 || m.scale<=0 || m.scale>1000)return false;
        if(!m.sequence.isEmpty()){
            poseSequence(m);
            // Offsets are relative to the bind pose and win over the sequence.
            const auto offsets=m.offsets;
            for(auto it=offsets.cbegin();it!=offsets.cend();++it)poseBone(m,it.key(),it.value());
        }
        result.insert(id,m);
    }
    in.endGroup();return true;
}
static QByteArray finishScene(SessionFile::DmxWriter&,const dmx::Document&,const QString&);
// Resolve the parent once for all generated objects. A newly created scene
// has no index in src, so its children are written directly to the new DAG.
static void appendSceneChildren(SessionFile::DmxWriter &doc,const dmx::Document &src,
                                const QMap<int,QVector<int>> &byShot){
    using namespace SessionFile;
    QMap<int,QVector<int>> existing;
    for(auto it=byShot.cbegin();it!=byShot.cend();++it){
        const int shot=it.key();
        const auto *attr=src[shot].find("scene");
        if(attr && (attr->kind!=1 || !attr->strings.empty()))throw std::runtime_error("Invalid or external scene.");
        int scene=src[shot].ref("scene");
        if(scene>=0){existing[scene]+=it.value();continue;}
        scene=doc.add("DmeDag","scene");
        int root=doc.add("DmeTransform","unnamed");
        doc.set(root,"position",10,real(0)+real(0)+real(0));
        doc.set(root,"orientation",13,real(0)+real(0)+real(0)+real(1));
        doc.set(scene,"transform",1,word(root));doc.set(scene,"shape",1,word(-1));
        doc.set(scene,"visible",4,flag(true));
        doc.set(scene,"children",15,indexList(it.value()));
        doc.replaceField(src,shot,"scene",1,word(scene));
    }
    for(auto it=existing.cbegin();it!=existing.cend();++it)doc.appendRefs(src,it.key(),"children",it.value());
}
static QString exportModels(const QByteArray &data,QByteArray &result,const QString &omitBiped){
    using namespace SessionFile;
    try{
        dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        DmxWriter doc;doc.import(src,data);
        writeFields(doc,src,data);
        writeParticles(doc,src);ParticleDefs::writeExisting(doc,src);
        writeGraphBookmarks(doc,src);
        QMap<QString,int> shots,materialModels;
        QMap<int,QVector<int> > children,sets,clips;
        for(int i=0;i<int(src.nodes.size());++i)
            if(src[i].type=="DmeFilmClip")shots[clipGuid(src[i].guid.data())]=i;
        for(const auto &m:addedModels){
            int shot=shots.value(m.shot,-1);
            if(shot<0)return QObject::tr("Model parent shot is missing.");
            auto name=m.name.toUtf8();const auto &p=m.pose;
            int model=doc.add("DmeGameModel",name,QByteArray::fromHex(m.id.toLatin1()));
            materialModels[m.id]=model;
            int transform=doc.add("DmeTransform","unnamed");
            int set=doc.add("DmeAnimationSet",name);
            ChannelWriter writer(doc,name);writer.character=true;m.live.write(writer);
            writer.modelTransform(transform,"rootTransform",real(p.x)+real(p.y)+real(p.z),orientation({p.x,p.y,p.z,p.pitch,p.yaw,p.roll,0,0}));
            if(m.scale!=1)doc.set(transform,"scale",3,real(m.scale));
            doc.set(model,"transform",1,word(transform));doc.set(model,"modelName",5,doc.text(m.path.toUtf8()));
            doc.set(model,"evaluateProceduralBones",4,flag(m.procedures));
            doc.set(model,"visible",4,flag(true));doc.set(model,"skin",2,word(p.skin));doc.set(model,"body",2,word(p.body));
            doc.set(model,"shape",1,word(-1));
            QVector<int> operators;
            for(const auto &f:m.flex){
                float weight=f.neutral;
                operators.append(writer.flex(model,f.name,f.neutral,weight,QtFlexSide(m.flex.constData(),m.flex.size(),int(&f-m.flex.constData()))));
            }
            doc.set(model,"globalFlexControllers",15,indexList(operators));
            writeSkeleton(doc,model,m,writer);
            doc.set(set,"gameModel",1,word(model));
            int tf=src[shot].ref("timeFrame");
            double length=src.num(tf,"duration")*src.num(tf,"scale",1);
            if(!(length>0 && length<=INT_MAX))return QObject::tr("Unsupported shot length.");
            auto &span=m.live.channels;
            clips[shot].append(writer.finish(set,span.start,span.duration,span.start));
            children[shot].append(model);sets[shot].append(set);
        }
        if(camerasChanged())writeCameras(doc,src,shots,children,sets,clips);
        if(bookmarksChanged())writeBookmarks(doc,src,shots);
        writeAttachedEyes(doc,src,shots,sets,clips);
        writeNewParticles(doc,src,shots,children,sets,clips);
        writeLights(doc,src,shots,children,sets,clips);
        if(soundsChanged())writeSounds(doc,src);
        appendSceneChildren(doc,src,children);
        for(int shot:sets.keys()){
            doc.appendRefs(src,shot,"animationSets",sets[shot]);
            doc.appendRefs(src,shot,"trackGroups",QVector<int>()<<channelTrack(doc,clips[shot]));
        }
        MaterialSets::write(doc,src,materialModels);
        result=writeScales(finishScene(doc,src,omitBiped));return {};
    }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
}
