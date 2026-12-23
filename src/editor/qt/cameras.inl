struct ShotCamera{
    QString id,name,transform;
    CameraPose pose={};
    int handle=-1;
    bool added=false;
    GeneratedSet live;
    CameraOptics optics;
};
struct CameraGroup{
    ShotCameraHost host={};
    int shot=-1,createdRoot=-1;
    QString base,selected;
    QSet<QString> groups;
    QMap<QString,ShotCamera> cameras;
    bool select(const QString &id){
        auto it=cameras.constFind(id);
        if(!id.isEmpty() && it==cameras.constEnd())return false;
        if(!host.select(host.shot,id.isEmpty()?-1:it->handle))return false;
        selected=id;shotCamera[shot]=id.isEmpty()?QString():it->transform;
        ++s.revision;return true;
    }
    bool add(ShotCamera c){
        LiveCamera binding={};binding.optics=c.optics;
        binding.channels.clock.film=s.film;
        binding.channels.clock.fps=s.fps;
        c.handle=host.insert(host.shot,c.name.toUtf8(),c.pose,binding);
        if(c.handle==-1)return false;
        if(binding.createdRoot!=-1)createdRoot=binding.createdRoot;
        c.live.channels=binding.channels;
        c.live.transform(c.id,shot,-1,-1,"transform",binding.transform);
        c.transform=c.live.poses.first();
        float defaults[11]={c.pose.fov,c.pose.focus};
        for(int i=2;i<11;++i)defaults[i]=c.optics.extra[i-2];
        auto camera=QByteArray::fromHex(c.id.toLatin1());
        static_assert(sizeof(binding.lens)/sizeof(*binding.lens)==sizeof(lensFields)/sizeof(*lensFields));
        static_assert(sizeof(defaults)/sizeof(*defaults)==sizeof(lensFields)/sizeof(*lensFields));
        for(int i=0;i<int(sizeof(lensFields)/sizeof(*lensFields));++i){
            c.live.scalar(c.id,shot,-1,c.name,lensFields[i],defaults[i],binding.lens[i],i,defaults[i]);
            QtChannelTarget(layerId(c.id,lensFields[i]).constData(),camera.constData(),lensFields[i]);
        }
        cameras.insert(c.id,c);++s.revision;return true;
    }
    void remove(const QString &id){
        if(selected==id || !cameras.value(id).added)return;
        auto c=cameras.take(id);c.live.clear();host.remove(host.shot,c.handle,c.live.channels.group);
        if(createdRoot!=-1)host.syncRoot(host.shot,createdRoot,false);
        ++s.revision;
    }
    bool changed()const{
        if(base!=selected)return true;
        for(const auto &c:cameras)if(c.added)return true;
        return false;
    }
};
static QMap<QString,CameraGroup> cameraGroups;
// Resolve an audio sample to one unambiguous picture shot and camera.
// A failed or unsupported evaluation leaves the listener unavailable.
static bool audioListenerAt(qint64 sample,CameraPose &pose,QString *shotIdentity){
    if(!s.film || sample<0)return false;
    double ticks=double(sample)*10000.0/PreviewMix::Rate;
    if(!qIsFinite(ticks) || ticks>=INT_MAX)return false;
    int globalTick=qRound(ticks);
    const Clip *active=nullptr;
    for(const auto &clip:s.clips){
        if(clip.lane || s.pictureGroupMuted || clip.state.muted || clip.state.trackMuted || !clip.ref.clip || !clip.ref.tick)continue;
        int filmTick=clip.ref.tick(clip.ref.film,globalTick);
        if(filmTick>=clip.state.start && filmTick<clip.state.end()){
            if(active)return false;
            active=&clip;
        }
    }
    if(!active)return false;
    auto group=cameraGroups.constFind(active->id);
    if(group==cameraGroups.constEnd() || group->host.shot!=active->ref.clip)return false;
    auto camera=group->cameras.constFind(group->selected);
    if(camera==group->cameras.constEnd() || camera->handle<0)return false;
    int mediaTick;
    bool ok=QtAudioShotTime(s.film,active->ref.clip,globalTick,mediaTick) &&
            QtSampleAudioListener(s.film,active->ref.clip,camera->handle,mediaTick,pose);
    if(ok && shotIdentity)*shotIdentity=active->id+"/"+camera->id;
    return ok;
}
void QtRecordGroup(int shot,const char *name){cameraGroups[s.uid(shot)].groups<<utf(name).toLower();}
void QtCameraGroup(int shot,const ShotCameraHost &host){
    auto &group=cameraGroups[s.uid(shot)];group.host=host;group.shot=shot;
}
void QtSceneCamera(int shot,int handle,const char *name,const void *id,const void *transform,bool active){
    auto &group=cameraGroups[s.uid(shot)];
    ShotCamera c{clipGuid(id),utf(name),clipGuid(transform),{},handle,false};
    group.cameras.insert(c.id,c);
    if(active){group.base=group.selected=c.id;shotCamera[shot]=c.transform;}
}
class CameraEdit:public QUndoCommand{
    QString shot,before;
    ShotCamera next;
    bool insert,activate;
public:
    // activate=false (CreateAnimationSetAndCamera) adds without SetCamera.
    CameraEdit(const ShotCamera &c,bool create,bool activate=true):shot(s.uid(s.shotId)),before(cameraGroups[shot].selected),next(c),insert(create),activate(activate||!create){
        // Retail undo names: CreateNewCameraNoScene 0x17c3c0 "Create Camera",
        // CQViewportEditor::SetSceneCamera 0x1b0270 "Set Scene Camera".
        setText(create?QObject::tr("Create Camera"):QObject::tr("Set Scene Camera"));
    }
    void undo(){auto &g=cameraGroups[shot];if(g.select(before) && insert)g.remove(next.id);}
    void redo(){auto &g=cameraGroups[shot];if(!insert || g.add(next)){if(activate)g.select(next.id);}}
};
static QString lensKey(const QString &field,const QString &shot=QString()){
    const QString id=shot.isEmpty()?s.uid(s.shotId):shot;
    auto g=cameraGroups.constFind(id);
    if(g==cameraGroups.constEnd() || g->selected==g->base)return id+"/"+field;
    return id+"/"+g->selected+"/"+field;
}
static bool camerasChanged(){
    for(const auto &g:cameraGroups)if(g.changed())return true;
    return false;
}
static bool validCamera(const CameraPose &p){
    for(float f:{p.x,p.y,p.z,p.pitch,p.yaw,p.roll,p.fov,p.focus})if(!qIsFinite(f) || fabs(f)>1.e7)return false;
    return p.fov>0 && p.fov<180 && p.focus>=0;
}
static bool validOptics(const CameraOptics &o){
    if(!qIsFinite(o.nearZ) || !qIsFinite(o.farZ) || o.nearZ<=0 || o.farZ<=o.nearZ || o.shutterTicks<0)return false;
    for(float f:o.extra)if(!qIsFinite(f))return false;
    return true;
}
static void storeCameras(QSettings &out){
    // Keep the old variable-length camera record readable by earlier builds.
    out.beginGroup("CameraOpticsV1");
    for(const auto &g:cameraGroups)for(const auto &c:g.cameras)if(c.added){
        QByteArray raw;QDataStream stream(&raw,QIODevice::WriteOnly);
        for(float value:c.optics.extra)stream<<value;
        stream<<c.optics.nearZ<<c.optics.farZ<<qint32(c.optics.shutterTicks);
        out.setValue(c.id,raw);
    }
    out.endGroup();
    out.beginGroup("ShotCameras");
    for(auto it=cameraGroups.constBegin();it!=cameraGroups.constEnd();++it){
        if(!it->changed())continue;
        QByteArray raw;QDataStream stream(&raw,QIODevice::WriteOnly);stream<<it->selected;
        for(const auto &c:it->cameras)if(c.added){
            auto &p=c.pose;
            stream<<c.id<<c.name<<p.x<<p.y<<p.z<<p.pitch<<p.yaw<<p.roll<<p.fov<<p.focus;
        }
        out.setValue(it.key(),raw);
    }
    out.endGroup();
}
struct CameraChanges{
    QMap<QString,QString> selections;
    QMap<QString,QList<ShotCamera> > created;
    bool read(QSettings &in,NewLayerIds &layers){
        QMap<QString,CameraOptics> savedOptics;
        in.beginGroup("CameraOpticsV1");
        for(const auto &id:in.childKeys()){
            QDataStream stream(in.value(id).toByteArray());
            CameraOptics optics;qint32 shutter=0;
            for(float &value:optics.extra)stream>>value;
            stream>>optics.nearZ>>optics.farZ>>shutter;optics.shutterTicks=shutter;
            if(stream.status()!=QDataStream::Ok || !stream.atEnd() || !validOptics(optics)){in.endGroup();return false;}
            savedOptics.insert(id,optics);
        }
        in.endGroup();
        in.beginGroup("ShotCameras");
        for(auto shot:in.childKeys()){
            auto g=cameraGroups.constFind(shot);if(g==cameraGroups.constEnd())return false;
            QSet<QString> ids;
            for(const auto &c:g->cameras)if(!c.added)ids<<c.id;
            QByteArray data=in.value(shot).toByteArray();QDataStream stream(data);
            QString id;stream>>id;
            while(!stream.atEnd()){
                ShotCamera c;c.added=true;auto &p=c.pose;
                stream>>c.id>>c.name>>p.x>>p.y>>p.z>>p.pitch>>p.yaw>>p.roll>>p.fov>>p.focus;
                if(stream.status()!=QDataStream::Ok || !validCamera(p) || ids.contains(c.id) ||
                   !QRegExp("[a-f0-9]{32}").exactMatch(c.id) || c.name.isEmpty() || c.name.size()>128 || c.name.contains(QChar(0)))return false;
                if(layers.poses.contains(layerKey(c.id,"transform/position")))return false;
                GeneratedSet::expectTransform(layers,c.id,"transform");
                for(auto attr:lensFields)layers.floats[layerKey(c.id,attr)]=QString::fromLatin1(attr).toLower();
                c.optics=savedOptics.value(c.id);
                ids<<c.id;created[shot]<<c;
            }
            if(stream.status()!=QDataStream::Ok || (!ids.contains(id) && !(id.isEmpty() && g->base.isEmpty())))return false;
            selections[shot]=id;
        }
        in.endGroup();return true;
    }
    bool apply(){
        for(auto it=cameraGroups.begin();it!=cameraGroups.end();++it){
            if(!it->changed() && !selections.contains(it.key()))continue;
            if(!it->select(it->base))return false;
            for(auto id:it->cameras.keys())it->remove(id);
            for(const auto &c:created.value(it.key()))if(!it->add(c))return false;
            if(!it->select(selections.value(it.key(),it->base)))return false;
        }
        return true;
    }
};
// CopyCurrentCameraIntoShot 0x2ad230 and AddCamera 0x2a6340 (MoveCameraIntoClip)
// parent new cameras under the scene root's FindOrAddChild("Cameras"). Saved
// camera poses are relative to the scene, so, as for lights, an existing group
// is reused only while its transform is a static identity and it is visible.
// The scene tree shows new cameras as scene children; camera_set.inl installs
// this check so a camera Group Selected Dags regrouped stays a scene child in
// the file, where SceneTree::write's group op finds it.
static bool (*camerasGroupedInTree)(const QString &id)=nullptr;
static int existingCamerasGroup(const dmx::Document &src,int shot){
    const auto *sceneAttr=src[shot].find("scene");
    if(!sceneAttr || sceneAttr->kind!=1 || !sceneAttr->strings.empty())return -1;
    const int scene=src[shot].ref("scene");
    if(scene<0)return -1;
    const auto *children=src[scene].find("children");
    if(!children || children->kind!=15 || !children->strings.empty())return -1;
    for(int child:src[scene].refs("children")){
        if(child<0 || child>=int(src.nodes.size()))continue;
        const auto &e=src[child];
        if(e.type!="DmeDag" || e.name!="Cameras")continue;
        const auto *list=e.find("children");
        if(list && (list->kind!=15 || !list->strings.empty()))return -1;
        const auto *ta=e.find("transform");
        if(!ta || ta->kind!=1 || !ta->strings.empty())return -1;
        const int t=e.ref("transform");
        if(e.ref("overrideParent")>=0)return -1;
        if(t<0 || src[t].type!="DmeTransform")return -1;
        const auto *pos=src[t].find("position");const auto *rot=src[t].find("orientation");
        if(!pos || pos->kind!=10 || !rot || rot->kind!=13)return -1;
        for(int k=0;k<3;++k)if(qAbs(src.number(*pos,0,k))>1e-5)return -1;
        for(int k=0;k<3;++k)if(qAbs(src.number(*rot,0,k))>1e-6)return -1;
        if(qAbs(src.number(*rot,0,3)-1)>1e-6)return -1;
        const auto *scale=src[t].find("scale");
        if(scale && (scale->kind!=3 || qAbs(src.num(t,"scale",1)-1)>1e-6))return -1;
        const auto *visible=e.find("visible");
        if(visible && (visible->kind!=4 || src.num(child,"visible",1)==0))return -1;
        for(const auto &n:src.nodes)if(n.type=="DmeChannel" && (n.ref("toElement")==t || n.ref("toElement")==child))return -1;
        return child;
    }
    return -1;
}
static void writeCameras(SessionFile::DmxWriter &doc,const dmx::Document &src,const QMap<QString,int> &shots,
    QMap<int,QVector<int> > &childrenByShot,QMap<int,QVector<int> > &sets,QMap<int,QVector<int> > &clips){
    using namespace SessionFile;
    // Per shot: the "Cameras" group and the new cameras to append to it.
    QMap<int,int> groupByShot,groupByScene;QSet<int> newGroups;QMap<int,QVector<int> > grouped;
    auto camerasGroup=[&](int shot){
        if(groupByShot.contains(shot))return groupByShot.value(shot);
        const auto *sceneAttr=src[shot].find("scene");
        const int scene=sceneAttr && sceneAttr->kind==1 && sceneAttr->strings.empty()?src[shot].ref("scene"):-1;
        if(scene>=0 && groupByScene.contains(scene))return groupByShot[shot]=groupByScene.value(scene);
        // A "Cameras" child that does not qualify keeps new cameras at the root
        // rather than adding a second group with the same name.
        bool otherGroup=false;
        if(scene>=0)for(int child:src[scene].refs("children"))
            if(child>=0 && child<int(src.nodes.size()) && src[child].type=="DmeDag" && src[child].name=="Cameras")otherGroup=true;
        int group=existingCamerasGroup(src,shot);
        if(group<0 && !otherGroup){
            group=doc.add("DmeDag","Cameras");
            int t=doc.add("DmeTransform","unnamed");
            doc.set(t,"position",10,real(0)+real(0)+real(0));
            doc.set(t,"orientation",13,real(0)+real(0)+real(0)+real(1));
            doc.set(group,"transform",1,word(t));doc.set(group,"shape",1,word(-1));
            doc.set(group,"visible",4,flag(true));
            newGroups.insert(group);childrenByShot[shot].append(group);
        }
        groupByShot[shot]=group;if(scene>=0)groupByScene[scene]=group;
        return group;
    };
    QMap<QString,int> ids;
    for(int i=0;i<int(src.nodes.size());++i)if(src[i].type=="DmeCamera")ids[clipGuid(src[i].guid.data())]=i;
    for(auto it=cameraGroups.constBegin();it!=cameraGroups.constEnd();++it)if(it->changed()){
        int shot=shots.value(it.key(),-1);
        if(shot<0)throw std::runtime_error("Missing camera shot.");
        for(const auto &c:it->cameras)if(c.added){
            int tf=src[shot].ref("timeFrame");
            if(tf<0)throw std::runtime_error("Missing time frame for a new camera.");
            double length=src.num(tf,"duration")*src.num(tf,"scale",1);
            if(!(length>0 && length<=INT_MAX))throw std::runtime_error("Unsupported camera shot length.");
            auto name=c.name.toUtf8();auto &p=c.pose;
            int camera=doc.add("DmeCamera",name,QByteArray::fromHex(c.id.toLatin1()));
            ids[c.id]=camera;
            int transform=doc.add("DmeTransform","unnamed");
            int set=doc.add("DmeAnimationSet",name);
            doc.set(set,"camera",1,word(camera));
            cameraFields(doc,camera,transform,p,c.optics);
            ChannelWriter writer(doc,name);c.live.write(writer);
            writer.transform(transform,"transform",real(p.x)+real(p.y)+real(p.z),orientation(p));
            writer.lens(camera,p,c.optics);
            auto &span=c.live.channels;
            clips[shot].append(writer.finish(set,span.start,span.duration,span.start));
            const int group=camerasGroupedInTree && camerasGroupedInTree(c.id)?-1:camerasGroup(shot);
            if(group>=0)grouped[group].append(camera);else childrenByShot[shot].append(camera);
            sets[shot].append(set);
        }
        if(it->selected!=it->base){
            auto field=src[shot].find("camera");
            if(field && (field->kind!=1 || !field->strings.empty()))throw std::runtime_error("Invalid or external camera.");
            int cam=ids.value(it->selected,-1);
            if(cam<0)throw std::runtime_error("Missing scene camera.");
            doc.replaceField(src,shot,"camera",1,word(cam));
        }
    }
    // Shots can share a scene, so fill or extend each group exactly once.
    for(auto it=grouped.cbegin();it!=grouped.cend();++it){
        if(newGroups.contains(it.key()))doc.set(it.key(),"children",15,indexList(it.value()));
        else doc.appendRefs(src,it.key(),"children",it.value());
    }
}
