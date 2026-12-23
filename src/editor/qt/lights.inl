static const char *const lightFieldsAnimated[]={"intensity","horizontalFOV","verticalFOV"};
struct SceneLight {
    QString shot,id,name;
    QString texture="effects/gobo_radial";
    bool full=true,uber=false,volumetric=false,frustum=false;
    // Added light from a Lights record without the attenuation flag (pre-297):
    // keeps the old 1/0/0 attenuation and 0..1000 ranges (lightParam).
    bool legacyAttenuation=false;
    // Added light from a record without the table flag (pre-305): keeps the
    // old SDK slider ranges (intensity 0..10) instead of the shipped table.
    bool legacyRanges=false;
    int tableAge()const{return lightTableAge(legacyAttenuation,legacyRanges);}
    int handle=-1;
    bool added=false;
    int driven=0;
    GeneratedSet live;
    LightState state={},base={};
    bool dirty()const{return added || memcmp(&state,&base,sizeof state)!=0;}
};
typedef QMap<QString,SceneLight> Lights;
static Lights lights;
static int lightRevision;
void QtLight(const void *shot,const void *id,int handle,const char *name,const LightState &state){
    SceneLight l;l.id=clipGuid(id);l.shot=clipGuid(shot);l.name=utf(name);l.handle=handle;l.state=l.base=state;
    lights.insert(l.id,l);
}
void QtLightDriven(const void *id,const char *attr){
    auto i=lights.find(clipGuid(id));if(i==lights.end())return;
    for(int k=0;k<3;++k)if(!qstricmp(attr,lightFieldsAnimated[k])){i->driven|=1<<k;return;}
    if(!qstricmp(attr,"color"))i->driven|=DriveColor;
    if(!qstricmp(attr,"minDistance"))i->driven|=DriveNear;
    if(!qstricmp(attr,"maxDistance"))i->driven|=DriveFar;
    if(!qstricmp(attr,"visible"))i->driven|=DriveVisibility;
    if(!qstricmp(attr,"castsShadows"))i->driven|=DriveShadow;
}
static bool validLight(const SceneLight &l){
    auto &p=l.state;
    if(l.added && (l.texture.isEmpty() || l.texture.toUtf8().size()>=240 || l.texture.startsWith('/') ||
        l.texture.contains("..") || l.texture.contains(QChar(0)) || l.texture.contains(':') || l.texture.contains('\\')))return false;
    if(!modelHosts.contains(l.shot) || l.name.isEmpty() || l.name.size()>128 || l.name.contains(QChar(0)))return false;
    for(float f:{p.pose.x,p.pose.y,p.pose.z,p.pose.pitch,p.pose.yaw,p.pose.roll,p.fov,p.vertical,p.distance,p.nearZ,p.intensity})
        if(!qIsFinite(f) || fabs(f)>1e6)return false;
    for(int c:{p.red,p.green,p.blue})if(c<0 || c>255)return false;
    return p.fov>0 && p.vertical>0 && p.fov<180 && p.vertical<180 && p.nearZ>0 && p.distance>p.nearZ && p.intensity>=0;
}
static void putLight(SceneLight l,bool present){
    auto host=modelHosts.value(l.shot);if(!host.shot)return;
    auto old=lights.value(l.id);
    l.live=old.live;
    bool create=present && l.added && old.handle==-1;
    auto texture=l.texture.toUtf8();
    LiveLight bound={};bound.channels=old.live.channels;
    bound.texture=texture.constData();bound.full=l.full;bound.uber=l.uber;bound.volumetric=l.volumetric;bound.frustum=l.frustum;
    bound.tableAge=l.tableAge();
    if(create){
        bound.channels.clock.film=s.film;
        bound.channels.clock.fps=s.fps;
    }
    if(!present && l.added)l.live.clear();
    l.handle=host.light(host.shot,old.handle,l.name.toUtf8(),l.added,present?&l.state:nullptr,bound,create?0:old.driven);
    if(!present){lights.remove(l.id);++lightRevision;}
    else if(l.handle!=-1){
        if(create){
            l.live.channels=bound.channels;l.driven=DriveIntensity|DriveHorizontal|DriveVertical;
            int shot=cameraGroups.value(l.shot).shot;
            l.live.transform(l.id,shot,l.handle,-1,"transform",bound.transform);
            if(l.full)l.driven|=DriveNear|DriveFar|DriveColor;
            // Retail g_lightControlParams order, all in the set's one group
            // (CreateAnimationSet(CDmeProjectedLight*)): no folders or tint.
            for(int order=0;order<(l.full?LightParamCount:3);++order){
                const int i=l.full?lightParamAt(order):order;
                float value;auto p=lightParam(l.state,i,value,l.tableAge());
                auto id=layerId(l.id,p.name);
                l.live.scalar(l.id,shot,-1,l.name,p.name,l.full?p.normalized(value):value,bound.values[i],order,l.full?p.normalized(p.neutral):value);
                QtChannelTarget(id.constData(),nullptr,!l.full?p.name:p.component?p.component:p.scaled()?"value":p.name);
                if(auto c=curveFor(layerKey(l.id,p.name)))c->lightOwner=l.id;
                QtControlGroup(id.constData(),"",order,0);
            }
            ++lightRevision;
        }
        lights.insert(l.id,l);
    }
    ++s.revision;
}
class LightChange:public QUndoCommand {
    SceneLight before,after;
    SetKeys saved;
    bool deleting;
public:
    LightChange(SceneLight next,bool remove=false):before(lights.value(next.id)),after(next),deleting(remove){
        if(remove)saved.capture(before.live);
        setText((remove?QObject::tr("Delete %1"):before.id.isEmpty()?QObject::tr("Add %1"):QObject::tr("Edit %1")).arg(next.name));
        // SetLightShadows 0x1d6020 names its undo after the direction.
        if(!remove && !before.id.isEmpty() && before.state.shadows!=next.state.shadows){
            auto same=next.state;same.shadows=before.state.shadows;
            if(!memcmp(&same,&before.state,sizeof same))
                setText(next.state.shadows?QObject::tr("Enable Shadows"):QObject::tr("Disable Shadows"));
        }
    }
    void redo(){putLight(after,!deleting);}
    void undo(){if(before.id.isEmpty())putLight(after,false);else{putLight(before,true);if(deleting)saved.restore();}}
};
static void storeLights(QSettings &out){
    out.beginGroup("Lights");
    for(const auto &l:lights)if(l.dirty()){
        QByteArray data;QDataStream stream(&data,QIODevice::WriteOnly);
        auto &p=l.state;auto &v=p.pose;
        stream<<l.shot<<l.name<<l.added<<v.x<<v.y<<v.z<<v.pitch<<v.yaw<<v.roll<<p.intensity<<p.fov<<p.vertical<<p.distance<<p.nearZ
              <<p.red<<p.green<<p.blue<<p.shadows<<p.visible;
        if(l.added)stream<<l.full<<l.texture<<l.uber<<l.volumetric<<l.frustum<<l.legacyAttenuation<<l.legacyRanges;
        out.setValue(l.id,data);
    }
    out.endGroup();
}
static bool readLights(QSettings &in,Lights &pending,NewLayerIds &layers){
    in.beginGroup("Lights");
    foreach(QString id,in.childKeys()){
        if(!QRegExp("[a-f0-9]{32}").exactMatch(id))return false;
        SceneLight l=lights.value(id);l.id=id;
        auto &p=l.state;auto &v=p.pose;
        QByteArray data=in.value(id).toByteArray();QDataStream stream(&data,QIODevice::ReadOnly);
        stream>>l.shot>>l.name>>l.added>>v.x>>v.y>>v.z>>v.pitch>>v.yaw>>v.roll>>p.intensity>>p.fov>>p.vertical>>p.distance>>p.nearZ
              >>p.red>>p.green>>p.blue>>p.shadows>>p.visible;
        if(l.added){
            l.full=false;l.texture="effects/gobo_radial";l.uber=l.volumetric=l.frustum=false;
            if(!stream.atEnd())stream>>l.full>>l.texture>>l.uber;
            if(!stream.atEnd())stream>>l.volumetric>>l.frustum;
            // Records from round 297 on carry the attenuation flag; older
            // ones were built with 1/0/0 attenuation on 0..1000 sliders.
            l.legacyAttenuation=true;
            if(!stream.atEnd())stream>>l.legacyAttenuation;
            // Records from round 305 on carry the table flag; older ones
            // used the SDK g_lightControlParams ranges.
            l.legacyRanges=true;
            if(!stream.atEnd())stream>>l.legacyRanges;
        }
        if(!stream.atEnd() || stream.status()!=QDataStream::Ok || !validLight(l))return false;
        auto old=lights.value(id);
        if(l.added?(!old.id.isEmpty() && !old.added):(old.added || old.shot!=l.shot))return false;
        if(l.added){
            GeneratedSet::expectTransform(layers,id,"transform");
            for(int i=0;i<(l.full?LightParamCount:3);++i){
                auto &p=lightParams[i];
                layers.floats[layerKey(id,p.name)]=QString::fromLatin1(!l.full?p.name:p.component?p.component:p.scaled()?"value":p.name).toLower();
            }
        }
        pending.insert(id,l);
    }
    in.endGroup();return true;
}
static bool restoreLights(const Lights &pending){
    const auto old=lights;
    for(auto l:old)if(l.dirty()){
        l.state=l.base;putLight(l,!l.added);
    }
    for(auto l:pending){putLight(l,true);if(!lights.contains(l.id))return false;}
    return true;
}
static QMap<QByteArray,QPair<int,QByteArray> > lightFields(const LightState &p){
    using namespace SessionFile;
    QMap<QByteArray,QPair<int,QByteArray> > a;
    a["color"]=qMakePair(8,word(int(0xff000000u)|(p.blue<<16)|(p.green<<8)|p.red));
    a["intensity"]=qMakePair(3,real(p.intensity));
    a["horizontalFOV"]=qMakePair(3,real(p.fov));a["verticalFOV"]=qMakePair(3,real(p.vertical));
    a["maxDistance"]=qMakePair(3,real(p.distance));a["minDistance"]=qMakePair(3,real(p.nearZ));
    a["castsShadows"]=qMakePair(4,flag(p.shadows));a["visible"]=qMakePair(4,flag(p.visible));
    return a;
}
static QString patchLights(const dmx::Document &doc,QMap<int,Patch> &patches){
    for(auto &node:doc.nodes)if(node.type=="DmeProjectedLight"){
        auto l=lights.value(clipGuid(node.guid.data()));
        if(l.added || !l.dirty())continue;
        auto before=lightFields(l.base),after=lightFields(l.state);
        for(auto key:after.keys())if(after[key]!=before[key]){
            auto attr=node.find(key.constData());
            if(!attr || attr->kind!=after[key].first)return QObject::tr("Unsupported light property on %1.").arg(l.name);
            QByteArray data=after[key].second;if(key=="color")data.chop(1);
            patches[int(attr->data)]={int(data.size()),data};
        }
    }
    return QString();
}
static void writeLightChannels(SessionFile::ChannelWriter &writer,int light,const LightState &state,
    const QMap<QByteArray,QPair<int,QByteArray>> &fields,int tableAge){
    using namespace SessionFile;
    auto &doc=writer.d;
    auto pass=[&](int source,const char *from,QByteArray name){
        int ch=doc.add("DmeChannel",name+"_channel");writer.channels<<ch;
        doc.set(ch,"fromElement",1,word(source));doc.set(ch,"fromAttribute",5,doc.text(from));
        doc.set(ch,"toElement",1,word(light));doc.set(ch,"toAttribute",5,doc.text(name));
        doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));doc.set(ch,"mode",2,word(1));
    };
    int pack=doc.add("DmePackColorOperator","color_pack");writer.operators<<pack;
    doc.set(pack,"color",8,fields.value("color").second);pass(pack,"color","color");
    for(int order=0;order<LightParamCount;++order){
        const int i=lightParamAt(order);
        float value;auto p=lightParam(state,i,value,tableAge);
        auto target=light;auto attr=p.name;
        if(p.component){
            target=pack;attr=p.component;
            doc.set(pack,attr,3,real(value));
        }else{
            if(!fields.contains(p.name))doc.set(light,p.name,3,real(value));
            if(p.scaled()){
                target=doc.add("DmeExpressionOperator",QByteArray(p.name)+"_rescale");writer.operators<<target;
                attr="value";
                doc.set(target,"expr",5,doc.text("lerp(value, lo, hi)"));
                doc.set(target,"value",3,real(p.normalized(value)));doc.set(target,"result",3,real(value));
                doc.set(target,"lo",3,real(p.low));doc.set(target,"hi",3,real(p.high));
                pass(target,"result",p.name);
            }
        }
        writer.scalar(target,attr,p.name,p.normalized(p.neutral),p.normalized(value));
        // One flat group as in retail; the transform (no entry) sorts last.
        writer.folders[writer.controls.last()]={QString(),0,order};
    }
}
// CreateAnimationSetAndLight (0x10223710) parents new lights under the scene
// root's FindOrAddChild("Lights"). Light poses are relative to the scene, so
// an existing group is reused only while its transform is a static identity;
// otherwise the light stays a direct scene child and keeps its world pose.
// The tree shows new lights under that group (SceneTree::Graph::addLight,
// declared after this file); lightLeavesGroup keeps a light that an older
// stored Group Selected Dags edit moved from the scene root there instead.
// lightsGroupedInTree is no longer consulted.
static bool (*lightsGroupedInTree)(const QString &id)=nullptr;
// Shared with the tree's Lights row (scene_tree.inl).
namespace SceneTree {static QByteArray lightsGroupGuid(const dmx::Document &src,int scene);static bool lightLeavesGroup(const QString &shot,const QString &id);}
static int existingLightsGroup(const dmx::Document &src,int shot){
    const auto *sceneAttr=src[shot].find("scene");
    if(!sceneAttr || sceneAttr->kind!=1 || !sceneAttr->strings.empty())return -1;
    const int scene=src[shot].ref("scene");
    if(scene<0)return -1;
    const auto *children=src[scene].find("children");
    if(!children || children->kind!=15 || !children->strings.empty())return -1;
    for(int child:src[scene].refs("children")){
        if(child<0 || child>=int(src.nodes.size()))continue;
        const auto &e=src[child];
        if(e.type!="DmeDag" || e.name!="Lights")continue;
        const auto *list=e.find("children");
        if(list && (list->kind!=15 || !list->strings.empty()))return -1;
        const auto *ta=e.find("transform");
        if(!ta || ta->kind!=1 || !ta->strings.empty())return -1;
        // ApplyLightProperties applies the same test to the live DAG.
        if(e.ref("overrideParent")>=0)return -1;
        const int t=e.ref("transform");
        if(t<0 || src[t].type!="DmeTransform")return -1;
        const auto *pos=src[t].find("position");const auto *rot=src[t].find("orientation");
        if(!pos || pos->kind!=10 || !rot || rot->kind!=13)return -1;
        for(int k=0;k<3;++k)if(qAbs(src.number(*pos,0,k))>1e-5)return -1;
        for(int k=0;k<3;++k)if(qAbs(src.number(*rot,0,k))>1e-6)return -1;
        if(qAbs(src.number(*rot,0,3)-1)>1e-6)return -1;
        const auto *scale=src[t].find("scale");
        if(scale && (scale->kind!=3 || qAbs(src.num(t,"scale",1)-1)>1e-6))return -1;
        for(const auto &n:src.nodes)if(n.type=="DmeChannel" && n.ref("toElement")==t)return -1;
        // A hidden or visibility-animated group would hide lights that are
        // visible live, so they stay direct scene children instead.
        const auto *visible=e.find("visible");
        if(visible && (visible->kind!=4 || src.num(child,"visible",1)==0))return -1;
        for(const auto &n:src.nodes)if(n.type=="DmeChannel" && n.ref("toElement")==child)return -1;
        return child;
    }
    return -1;
}
static void writeLights(SessionFile::DmxWriter &doc,const dmx::Document &src,const QMap<QString,int> &shots,
    QMap<int,QVector<int> > &childrenByShot,QMap<int,QVector<int> > &sets,QMap<int,QVector<int> > &clips){
    using namespace SessionFile;
    // Per shot: the light group element and the lights to append to it.
    QMap<int,int> groupByShot,groupByScene;QMap<int,bool> newGroup;QMap<int,QVector<int> > grouped;
    auto lightsGroup=[&](int shot){
        if(groupByShot.contains(shot))return groupByShot.value(shot);
        bool noExistingGroup=true;
        const auto *sceneAttr=src[shot].find("scene");
        const int scene=sceneAttr && sceneAttr->kind==1 && sceneAttr->strings.empty()?src[shot].ref("scene"):-1;
        // Shots sharing one scene DAG share its group.
        if(scene>=0 && groupByScene.contains(scene)){
            const int group=groupByScene.value(scene);
            groupByShot[shot]=group;return group;
        }
        // Only a src group whose transform cannot move the scene pose qualifies;
        // a "Lights" child with any other transform keeps lights at the root.
        if(scene>=0)for(int child:src[scene].refs("children"))
            if(child>=0 && child<int(src.nodes.size()) && src[child].type=="DmeDag" && src[child].name=="Lights")noExistingGroup=false;
        int group=existingLightsGroup(src,shot);
        if(group>=0){newGroup[shot]=false;}
        else if(noExistingGroup){
            group=doc.add("DmeDag","Lights",SceneTree::lightsGroupGuid(src,scene));
            int t=doc.add("DmeTransform","unnamed");
            doc.set(t,"position",10,real(0)+real(0)+real(0));
            doc.set(t,"orientation",13,real(0)+real(0)+real(0)+real(1));
            doc.set(group,"transform",1,word(t));doc.set(group,"shape",1,word(-1));
            doc.set(group,"visible",4,flag(true));
            newGroup[shot]=true;childrenByShot[shot].append(group);
        }
        groupByShot[shot]=group;if(scene>=0)groupByScene[scene]=group;
        return group;
    };
    for(const auto &l:lights)if(l.added){
        int shot=shots.value(l.shot,-1);
        if(shot<0)throw std::runtime_error("Missing light shot.");
        auto name=l.name.toUtf8();
        int id=doc.add("DmeProjectedLight",name,QByteArray::fromHex(l.id.toLatin1()));
        int t=doc.add("DmeTransform","unnamed");
        auto &p=l.state.pose;
        doc.set(t,"position",10,real(p.x)+real(p.y)+real(p.z));doc.set(t,"orientation",13,orientation({p.x,p.y,p.z,p.pitch,p.yaw,p.roll,0,0}));
        doc.set(id,"transform",1,word(t));doc.set(id,"children",15,refs({}));doc.set(id,"shape",1,word(-1));
        doc.set(id,"texture",5,doc.text(l.texture.toUtf8()));doc.set(id,"uberlight",4,flag(l.uber));
        doc.set(id,"volumetric",4,flag(l.volumetric));doc.set(id,"drawShadowFrustum",4,flag(l.frustum));
        if(!l.full)doc.set(id,"ambientIntensity",3,real(0));
        auto fields=lightFields(l.state);
        for(auto key:fields.keys())doc.set(id,key,fields[key].first,fields[key].second);
        int set=doc.add("DmeAnimationSet",name);
        doc.set(set,"light",1,word(id));
        ChannelWriter writer(doc,name);l.live.write(writer);
        writer.transform(t,"transform",real(p.x)+real(p.y)+real(p.z),orientation({p.x,p.y,p.z,p.pitch,p.yaw,p.roll,0,0}));
        if(l.full){writer.character=true;writeLightChannels(writer,id,l.state,fields,l.tableAge());}
        else{
            const float values[]={l.state.intensity,l.state.fov,l.state.vertical};
            for(int i=0;i<3;++i)writer.scalar(id,lightFieldsAnimated[i],lightFieldsAnimated[i],values[i],values[i]);
        }
        auto &span=l.live.channels;
        clips[shot].append(writer.finish(set,span.start,span.duration,span.start));
        sets[shot].append(set);
        const int group=SceneTree::lightLeavesGroup(l.shot,l.id)?-1:lightsGroup(shot);
        if(group>=0)grouped[group].append(id);else childrenByShot[shot].append(id);
    }
    // Shots can share a scene, so append to each group exactly once.
    QSet<int> created;
    for(auto it=groupByShot.cbegin();it!=groupByShot.cend();++it)if(newGroup.value(it.key()))created.insert(it.value());
    for(auto it=grouped.cbegin();it!=grouped.cend();++it){
        if(created.contains(it.key()))doc.set(it.key(),"children",15,indexList(it.value()));
        else doc.appendRefs(src,it.key(),"children",it.value());
    }
}
