// Bind each preset to the actual log IDs of one character. The model in
// the session may expose only a subset of the controls from the .pre file.
// Absolute transforms must stay separate from local targets until the
// gesture starts. Each owner contributes its own reference frame.
struct AnchorPose {
    QString id;
    PoseKey saved[2]={};
    Samples reference[2];
    QMap<QString,Samples> motion[2];
    bool moving()const{return !reference[0].isEmpty();}
    QMap<QString,PoseKey> world[2];
    QMap<QString,float> face; // populated when merging owners for the slider
};
struct FacePose {
    QString name;
    QMap<QString,float> targets;
    QMap<QString,PoseKey> bones[2];
    QMap<QString,Samples> animation[3]; // scalar, local position, local rotation
    QVector<AnchorPose> anchors;
    QMap<QString,int> parts; // Per-transform ASE selection during a gesture
    bool animated()const{for(const auto &a:anchors)if(a.moving())return true;return !animation[0].isEmpty() || !animation[1].isEmpty() || !animation[2].isEmpty();}
};
struct FaceGroup {
    QString name;
    QVector<FacePose> poses;
};
#include "scene_preset_values.inl"
struct FaceLibrary {
    int model=-1,shot=-1;
    QMap<QString,QString> channels;
    QMap<QString,QString> boneNames[2],boneIds[2];
    static void bindBone(void *ctx,const char *label,const void *guid,bool rotation){
        if(!guid || !label || !*label)return;
        auto &lib=*static_cast<FaceLibrary*>(ctx);
        lib.bindTransform(utf(label),clipGuid(guid),rotation);
    }
    void bindTransform(QString name,QString id,bool rotation){
        auto t=transforms.constFind(id);
        if(t==transforms.constEnd() || t->shot!=shot || t->model!=model)return;
        boneNames[rotation][id]=name;
        boneIds[rotation][name.toLower()]=id;
    }
    static void receiveTransform(void *ctx,const char *category,const char *label,const void *guid,bool rotation,const float *values){
        if(!guid || !category || !*category || !label || !*label || !values)return;
        auto &lib=*static_cast<FaceLibrary*>(ctx);
        QString group=utf(category),name=utf(label),id=clipGuid(guid);
        if(lib.skip.contains(group.toLower()) || !transforms.contains(id))return;
        PoseKey k={};
        memcpy(k.v,values,rotation?16:12);
        int g=lib.groupIndex(group);
        if(g<0){g=lib.groups.size();lib.groups.append(FaceGroup{group,{}});}
        auto &poses=lib.groups[g].poses;
        int index=UserPresets::find(poses,name);
        if(index<0){index=poses.size();poses.append(FacePose{name,{}});}
        auto &targets=poses[index].bones[rotation];
        if(!targets.contains(id))targets.insert(id,k);
    }
    QString animatedId(int part,const QString &name)const{
        return !part?channels.value(name.toLower()):boneIds[part-1].value(name.toLower());
    }
    static void receiveAnimation(void *ctx,const char *category,const char *label,const char *control,
                                 int part,const PoseKey *keys,int count){
        if(part<0 || part>6 || !category || !label || !control || !keys || count<1 || count>1000000)return;
        auto &lib=*static_cast<FaceLibrary*>(ctx);
        int field=part>2?1+(part-3)%2:part;
        QString group=utf(category),name=utf(label),id=part>2?lib.pairId(utf(control)):lib.animatedId(part,utf(control));
        if(id.isEmpty() || lib.skip.contains(group.toLower()) || group.isEmpty() || name.isEmpty())return;
        Samples data(count);std::copy(keys,keys+count,data.begin());
        if(!UserPresets::validSamples(field,data))return;
        int g=lib.groupIndex(group);
        if(g<0){g=lib.groups.size();lib.groups.append(FaceGroup{group,{}});}
        auto &poses=lib.groups[g].poses;
        int index=UserPresets::find(poses,name);
        if(index<0){index=poses.size();poses.append(FacePose{name,{}});}
        auto &p=poses[index];
        if(!p.targets.isEmpty() || !p.bones[0].isEmpty() || !p.bones[1].isEmpty())return;
        if(part>2){
            if(p.anchors.isEmpty()){
                if(part>4 || p.animated())return;
                AnchorPose a;a.id=id;p.anchors.append(a);
            }
            auto &a=p.anchors.first();
            if(part<=4){
                if(a.id==id && a.reference[field-1].isEmpty())a.reference[field-1]=data;
            }else if(a.moving() && !a.motion[field-1].contains(id))a.motion[field-1].insert(id,data);
            return;
        }
        if(part && !p.anchors.isEmpty())return;
        if(!p.animation[part].contains(id))p.animation[part].insert(id,data);
    }
    QString pairId(QString name)const{
        auto id=boneIds[0].value(name.toLower());
        return id==boneIds[1].value(name.toLower())?id:QString();
    }
    static void receiveAnchor(void *ctx,const char *category,const char *label,const char *control,bool reference,const float *values){
        auto &lib=*static_cast<FaceLibrary*>(ctx);
        QString group=utf(category),name=utf(label),id=lib.pairId(utf(control));
        if(id.isEmpty() || lib.skip.contains(group.toLower()))return;
        int g=lib.groupIndex(group);
        if(g<0){g=lib.groups.size();lib.groups.append(FaceGroup{group,{}});}
        auto &poses=lib.groups[g].poses;
        int index=UserPresets::find(poses,name);
        if(reference && index<0){
            index=poses.size();poses.append(FacePose{name,{}});
            AnchorPose a;a.id=id;poses[index].anchors.append(a);
        }
        if(index<0 || poses[index].anchors.isEmpty())return;
        auto &a=poses[index].anchors.first();
        for(int r=0;r<2;++r){
            PoseKey v={};memcpy(v.v,values+(r?3:0),r?16:12);
            if(reference)a.saved[r]=v;
            else a.world[r].insert(id,v);
        }
    }
    static void receiveAnchorFace(void *ctx,const char *category,const char *label,const char *control,int fields,const float *v){
        auto &lib=*static_cast<FaceLibrary*>(ctx);
        int g=lib.groupIndex(utf(category));if(g<0)return;
        const auto &poses=lib.groups[g].poses;
        int p=UserPresets::find(poses,utf(label));
        if(p>=0 && !poses[p].anchors.isEmpty())receive(ctx,category,label,control,fields,v);
    }
    void fillBones(FacePose &target,const UserPresets::Pose &source)const{
        if(source.anchored()){
            AnchorPose a;a.id=pairId(source.anchor);
            if(a.id.isEmpty())return;
            if(source.animated()){
                for(int r=0;r<2;++r){
                    a.reference[r]=source.anchorSamples[r];
                    const auto &tracks=source.animation[r+1];
                    for(auto it=tracks.cbegin();it!=tracks.cend();++it){
                        auto id=pairId(it.key());
                        if(!id.isEmpty())a.motion[r][id]=it.value();
                    }
                }
                target.anchors.append(a);
                return;
            }
            memcpy(a.saved[0].v,source.anchorPosition.constData(),12);
            memcpy(a.saved[1].v,source.anchorOrientation.constData(),16);
            target.anchors.append(a);
        }
        for(int r=0;r<2;++r)for(auto i=source.bones[r].constBegin();i!=source.bones[r].constEnd();++i){
            auto id=boneIds[r].value(i.key().toLower());
            if(id.isEmpty() || i.value().size()!=(r?16:12))continue;
            PoseKey k={};memcpy(k.v,i.value().constData(),i.value().size());
            if(!source.anchored())target.bones[r].insert(id,k);
            else if(pairId(i.key())==id)target.anchors.first().world[r].insert(id,k);
        }
    }
    int version=-1;
    QSet<QString> skip;
    QVector<FaceGroup> groups;
    struct Mounted {
        QString name;
        bool visible;
        QStringList files,names;
    };
    QVector<Mounted> mounted;
    QVector<FaceGroup> hiddenGroups;
    static void recordMounted(void *context,const char *path,const char *category,bool visible,const char *label){
        auto &lib=*static_cast<FaceLibrary*>(context);
        const QString name=utf(category);
        if(!UserPresets::validName(name) || lib.skip.contains(name.toLower()))return;
        int i=UserPresets::find(lib.mounted,name);
        if(i<0){i=int(lib.mounted.size());lib.mounted.append(Mounted{name,visible});}
        auto &item=lib.mounted[i];
        // Same-name visible files already merge in the playback library.
        // Never leak hidden-only poses into that merged export.
        if(item.visible && !visible)return;
        if(!item.visible && visible)item=Mounted{name,true};
        if(!label)item.files.append(utf(path));
        else if(auto pose=utf(label);UserPresets::validName(pose) && !item.names.contains(pose,Qt::CaseInsensitive))
            item.names.append(pose);
    }
    bool hasMounted(const QString &name)const{return UserPresets::find(mounted,name)>=0;}
    int groupIndex(const QString &name)const{
        for(int i=0;i<groups.size();++i)if(!groups[i].name.compare(name,Qt::CaseInsensitive))return i;
        return -1;
    }
    static float stereoWeight(float value,float balance,int side,float neutral){
        float w=qBound(0.f,2.f*(side?balance:1.f-balance),1.f);
        return neutral+w*(value-neutral);
    }
    UserPresets::Weights resolvedWeights(const UserPresets::Pose &pose)const{
        auto result=pose.weights;
        for(auto it=pose.balances.cbegin();it!=pose.balances.cend();++it){
            for(int side=0;side<2;++side){
                auto name=(side?"right_":"left_")+it.key();
                if(result.contains(name))continue;
                auto c=curveFor(channels.value(name.toLower()));
                if(!c)continue;
                auto v=stereoWeight(pose.weights.value(it.key()),it.value(),side,c->neutral);
                if(qIsFinite(v) && v>=0 && v<=1)result.insert(name,v);
            }
        }
        return result;
    }
    void updateWeights(UserPresets::Pose &pose,const UserPresets::Weights &capture)const{
        // A partial update writes explicit sides, keeping the original
        // fallback for a peer that is missing from this particular model.
        QMap<QString,float> values;
        for(auto it=capture.cbegin();it!=capture.cend();++it)values[it.key().toLower()]=it.value();
        auto mask=resolvedWeights(pose);
        for(auto it=mask.cbegin();it!=mask.cend();++it){
            auto found=values.constFind(it.key().toLower());
            if(found!=values.cend())pose.weights[it.key()]=found.value();
        }
        for(const auto &stem:pose.balances.keys()){
            if(!channels.contains(stem.toLower()) && values.contains("left_"+stem.toLower()) &&
               values.contains("right_"+stem.toLower()) && pose.weights.contains("left_"+stem) &&
               pose.weights.contains("right_"+stem)){
                pose.weights.remove(stem);pose.balances.remove(stem);
            }
        }
    }
    static void receive(void *context,const char *category,const char *label,const char *control,int fields,const float *v){
        auto &lib=*static_cast<FaceLibrary*>(context);
        QString group=utf(category),name=utf(label),key=utf(control).toLower();
        if(name.isEmpty() || key.isEmpty() || lib.skip.contains(group.toLower()))return;
        auto &map=lib.channels;
        auto add=[&](const QString &key,float value){
            auto channel=map.value(key);
            if(channel.isEmpty() || !qIsFinite(value) || value<0 || value>1)return;
            int g=lib.groupIndex(group);
            if(g<0){g=lib.groups.size();lib.groups.append(FaceGroup{group,{}});}
            auto &poses=lib.groups[g].poses;
            int index=0;while(index<poses.size() && poses[index].name.compare(name,Qt::CaseInsensitive))++index;
            if(index==poses.size())poses.append(FacePose{name,{}});
            auto &targets=poses[index].targets;
            // Embedded session values take precedence over mounted defaults.
            if(!targets.contains(channel))targets[channel]=value;
        };
        if(fields&1)add(key,v[0]);
        for(int side=0;side<2;++side){
            auto target=(side?"right_":"left_")+key;
            auto c=curveFor(map.value(target));if(!c)continue;
            if(fields&(2<<side))add(target,v[1+side]);
            else if(fields&1){
                // ValueBalanceToLeftRight in dmeanimationset.h scales from
                // neutral, which is commonly 0.5 on bipolar controllers.
                add(target,stereoWeight(v[0],v[3],side,c->neutral));
            }
        }
        if(fields&16)add("multi_"+key,v[4]);
    }
    static void receiveImportedTransform(void *ctx,const char *group,const char *pose,const char *name,bool rotation,const float *values){
        auto &lib=*static_cast<FaceLibrary*>(ctx);
        auto id=lib.boneIds[rotation].value(utf(name).toLower());
        auto guid=QByteArray::fromHex(id.toLatin1());
        if(guid.size()==16)receiveTransform(ctx,group,pose,guid.constData(),rotation,values);
    }
    static void finishMounted(void *context,void *values,bool visible){
        auto &lib=*static_cast<FaceLibrary*>(context);
        auto &scratch=*static_cast<FaceLibrary*>(values);
        auto &output=visible?lib.groups:lib.hiddenGroups;
        for(auto &source:scratch.groups){
            int mount=UserPresets::find(lib.mounted,source.name);
            if(mount<0 || lib.mounted[mount].visible!=visible)continue;
            int i=UserPresets::find(output,source.name);
            if(i<0){output.append(std::move(source));continue;}
            auto &poses=output[i].poses;
            for(auto &p:source.poses){
                int j=UserPresets::find(poses,p.name);
                if(j<0){poses.append(std::move(p));continue;}
                auto &prior=poses[j];
                // An anchor and its world targets are one coordinate frame.
                // Likewise a time series cannot augment a static pose.
                if(!prior.anchors.isEmpty() || !p.anchors.isEmpty() || prior.animated()!=p.animated())continue;
                auto fill=[](auto &dest,const auto &src){
                    for(auto it=src.cbegin();it!=src.cend();++it)
                        if(!dest.contains(it.key()))dest.insert(it.key(),it.value());
                };
                if(p.animated()){
                    for(int part=0;part<3;++part)fill(prior.animation[part],p.animation[part]);
                }else{
                    fill(prior.targets,p.targets);
                    for(int axis=0;axis<2;++axis)fill(prior.bones[axis],p.bones[axis]);
                }
            }
        }
        scratch.groups.clear();
    }
    void load(int handle,bool includeBones=false){
        *this=FaceLibrary();model=handle;shot=s.shotId;version=UserPresets::revision;
        QSet<QString> duplicates;
        for(auto &c:curves)if(c.shot==shot && c.model==model && model!=-1){
            auto key=c.name.toLower();
            if(channels.contains(key))duplicates.insert(key);
            else channels[key]=c.id;
        }
        for(auto &key:duplicates)channels.remove(key);
        auto film=cameraGroups.value(s.uid(shot)).host.shot;
        if(includeBones){
            auto added=addedModels.constFind(s.uid(handle));
            if(added!=addedModels.constEnd()){
                for(int j=0;j<added->live.poses.size() && j<=added->bones.size();++j){
                    auto name=j?utf(added->boneLabel(j-1)):QString("rootTransform");
                    for(int r=0;r<2;++r)bindTransform(name,added->live.poses[j],r);
                }
            }else QtReadTransformBindings(film,model,this,bindBone);
        }
        // Even sets without compatible channels can have named model presets.
        bool bound=!channels.isEmpty() || !boneNames[0].isEmpty() || !boneNames[1].isEmpty();
        FacePose rest={QObject::tr("Default"),{}};
        for(auto &id:channels)if(auto c=curveFor(id))rest.targets[id]=c->neutral;
        if(bound)groups.append(FaceGroup{QObject::tr("Procedural"),QVector<FacePose>()<<rest});
        QString path=s.originalModels.value(handle);
        auto m=addedModels.constFind(s.uid(handle));if(m!=addedModels.constEnd())path=m->path;
        auto owner=s.uid(handle);
        for(auto &g:UserPresets::base.value(owner))skip.insert(g.name.toLower());
        auto custom=UserPresets::current(owner);
        for(auto &g:custom)skip.insert(g.name.toLower());
        if(bound && includeBones){
            QtReadTransformPresets(film,model,this,receiveTransform);
            QtReadAnimatedPresets(film,model,this,receiveAnimation);
            QtReadAnchoredPresets(film,model,this,receiveAnchor,receiveAnchorFace);
        }
        FaceLibrary scratch;scratch.channels=channels;scratch.skip=skip;
        for(int r=0;r<2;++r)scratch.boneIds[r]=boneIds[r];
        QtMountedReader reader{recordMounted,&scratch,includeBones?receiveImportedTransform:nullptr,
                               includeBones?receiveAnimation:nullptr,includeBones?receiveAnchor:nullptr,
                               includeBones?receiveAnchorFace:nullptr,finishMounted};
        QtReadFacePresets(film,model,path.toUtf8(),this,receive,&reader);
        if(!bound)return;
        appendCustom(custom,includeBones);
    }
    void appendCustom(const UserPresets::Groups &custom,bool includeBones){
        for(auto &g:custom){
            if(!g.visible)continue;
            FaceGroup group{g.name,{}};
            for(auto &pose:g.poses){
                FacePose target{pose.name,{}};
                const auto weights=resolvedWeights(pose);
                for(auto it=weights.constBegin();it!=weights.constEnd();++it){
                    QString channel=channels.value(it.key().toLower());
                    if(!channel.isEmpty())target.targets[channel]=it.value();
                }
                if((pose.animated() || pose.anchored()) && !includeBones)continue;
                if(pose.anchored() && pairId(pose.anchor).isEmpty())continue;
                if(includeBones){
                    fillBones(target,pose);
                    for(int part=0;part<3;++part)for(auto i=pose.animation[part].constBegin();i!=pose.animation[part].constEnd();++i){
                        if(part && pose.anchored())continue;
                        auto id=animatedId(part,i.key());
                        if(!id.isEmpty())target.animation[part].insert(id,i.value());
                    }
                }
                group.poses.append(target);
            }
            groups.append(group);
        }
    }
    UserPresets::Pose capture(QString name,bool nonDefault=false,QStringList *unavailable=nullptr)const{
        UserPresets::Pose result;result.name=name;
        if(shot!=s.shotId)return result;
        for(auto id:channels)if(auto c=curveFor(id)){
            float v=c->model==-1?sceneCaptureValue(*c):s.get(c->flex(),c->sample(c->time(s.frame)));
            if(nonDefault && qAbs(v-c->neutral)<.00001f)continue;
            if(!qIsFinite(v) || (c->model==-1 && !normalizedScenePreset(*c,v))){
                if(unavailable)unavailable->append(id);
                continue;
            }
            result.weights[presetChannelName(*c)]=qBound(0.f,v,1.f);
        }
        return result;
    }
    UserPresets::Group copyGroup(const FaceGroup &group)const{
        UserPresets::Group result;result.name=group.name;
        for(auto &target:group.poses){
            UserPresets::Pose p;p.name=target.name;
            for(auto i=target.targets.constBegin();i!=target.targets.constEnd();++i)
                if(auto c=curveFor(i.key()))p.weights[presetChannelName(*c)]=i.value();
            for(int r=0;r<2;++r)for(auto i=target.bones[r].constBegin();i!=target.bones[r].constEnd();++i){
                auto name=boneNames[r].value(i.key());if(name.isEmpty())continue;
                p.bones[r][name]=QByteArray(reinterpret_cast<const char*>(i.value().v),r?16:12);
            }
            for(int part=0;part<3;++part)for(auto i=target.animation[part].constBegin();i!=target.animation[part].constEnd();++i){
                QString name;
                if(part)name=boneNames[part-1].value(i.key());
                else if(auto c=curveFor(i.key()))name=presetChannelName(*c);
                if(!name.isEmpty())p.animation[part].insert(name,i.value());
            }
            if(!target.anchors.isEmpty()){
                const auto &a=target.anchors.first();
                p.anchor=boneNames[0].value(a.id);
                if(p.anchor.isEmpty())continue;
                if(a.moving()){
                    for(int r=0;r<2;++r){
                        p.anchorSamples[r]=a.reference[r];
                        for(auto it=a.motion[r].cbegin();it!=a.motion[r].cend();++it){
                            auto name=boneNames[0].value(it.key());
                            if(!name.isEmpty())p.animation[r+1][name]=it.value();
                        }
                    }
                    p.separateAnchor=!p.animation[1].contains(p.anchor);
                }else{
                    p.anchorPosition=QByteArray(reinterpret_cast<const char*>(a.saved[0].v),12);
                    p.anchorOrientation=QByteArray(reinterpret_cast<const char*>(a.saved[1].v),16);
                    for(int r=0;r<2;++r)for(auto it=a.world[r].constBegin();it!=a.world[r].constEnd();++it){
                        auto name=boneNames[0].value(it.key());
                        if(!name.isEmpty())p.bones[r][name]=QByteArray(reinterpret_cast<const char*>(it.value().v),r?16:12);
                    }
                    p.separateAnchor=!p.bones[0].contains(p.anchor);
                }
            }
            if(UserPresets::validPose(p))result.poses.append(p);
        }
        return result;
    }
    UserPresets::Group importGroup(const QByteArray &data)const{
        FaceLibrary temp;temp.channels=channels;
        temp.boneIds[0]=boneIds[0];temp.boneIds[1]=boneIds[1];
        const bool bones=!boneIds[0].isEmpty() || !boneIds[1].isEmpty();
        QtMountedReader reader{nullptr,&temp,bones?receiveImportedTransform:nullptr,
            receiveAnimation,receiveAnchor,receiveAnchorFace,nullptr};
        QtImportPresetGroup(data.constData(),int(data.size()),receive,reader);
        if(temp.groups.size()!=1)return {};
        return copyGroup(temp.groups.first());
    }
};

struct FaceState {
    QMap<QString,Keys> keys;
    SampleMasks masks;
    QMap<QString,float> overrides;
    void apply()const{
        for(auto it=keys.constBegin();it!=keys.constEnd();++it)if(auto c=curveFor(it.key())){
            setMask(it.key(),masks.value(it.key()));c->apply(it.value());
        }
        for(auto it=overrides.constBegin();it!=overrides.constEnd();++it){
            if(it.value()<0)s.edits.remove(it.key());else s.edits[it.key()]=it.value();
        }
        ++s.revision;
    }
};
class FaceCommand:public QUndoCommand {
    int gesture;
    FaceState before,after;
public:
    FaceCommand(int id,QString title,const FaceState &a,const FaceState &b):gesture(id),before(a),after(b){setText(title);}
    int id()const{return 417;}
    bool mergeWith(const QUndoCommand *cmd){
        auto other=static_cast<const FaceCommand*>(cmd);
        if(gesture!=other->gesture)return false;
        after=other->after;return true;
    }
    void undo(){before.apply();}
    void redo(){after.apply();}
};
struct FaceBlend {
    int gesture=0,mode=0,frame=0,shot=-1,bounds[6]={};
    QString title;
    FaceState base;
    QMap<QString,float> targets,starts,gains;
    QMap<QString,MotionControlGrid> grids;
    static float sideGain(const Curve &c,int balance){
        if(stereoPeer(c.id).isEmpty())return 1.f;
        return qMin(1.f,(stereoLeft(c.id)?20-balance:balance)*.1f);
    }
    void begin(const FacePose &pose,int balance,Timestrip *timeline){
        *this=FaceBlend();mode=timeline->mode;frame=s.frame;shot=s.shotId;
        gesture=nextGesture();title=QObject::tr("Apply '%1' Preset").arg(pose.name);
        if(mode==1 && !timeline->motionSelection(bounds))return;
        int budget=2500000;
        for(auto it=pose.targets.constBegin();it!=pose.targets.constEnd();++it){
            auto id=it.key();auto c=curveFor(id);
            if(!c || c->shot!=shot || (!mode && c->model==-1))continue;
            // CQAnimationSetEditorController normalizes the slider to 0..1.
            // Match BlendFlexValues for the two sides of paired flexes.
            float gain=sideGain(*c,balance);
            if(gain<=0)continue;
            if(mode==1 && !grids[id].prepare(c,bounds,budget,true)){
                *this=FaceBlend();return;
            }
            gains[id]=gain;
            targets[id]=it.value();
            float at=c->sample(c->time(frame));
            auto key=c->flex();if(c->model!=-1)base.overrides[key]=s.get(key,-1);
            if(mode){
                base.keys[id]=c->keys;base.masks[id]=generatedTicks.value(id);
                starts[id]=at;
            }else starts[id]=s.get(key,s.weights.value(c->model).value(c->name,at));
        }
    }
    static bool stamp(FaceState &out,const MotionControlGrid &grid,float amount,float value){
        auto result=grid.keys;
        for(auto i=result.lowerBound(grid.edge[0]);i!=result.end() && i.key()<=grid.edge[3];++i){
            float w=motionWeight(i.key(),grid.edge);
            if(w>0)i.value()+=amount*w*(value-i.value());
            if(!qIsFinite(i.value()))return false;
        }
        if(result!=grid.keys){out.keys[grid.id]=result;out.masks[grid.id]=grid.mask;}
        return true;
    }
    void update(QUndoStack &history,float blend)const{
        if(!gesture || targets.isEmpty() || s.shotId!=shot || s.frame!=frame)return;
        if(mode==1){
            // The paired slider has already applied the side balance. Keep
            // the resolved values, never the widget or its old sample grid.
            const auto values=targets,weights=gains;
            auto replay=[values,weights,blend](const int *range,int &budget){
                FaceState out;
                for(auto it=values.constBegin();it!=values.constEnd();++it){
                    auto c=curveFor(it.key());if(!c || c->shot!=s.shotId)return false;
                    float amount=blend*weights.value(it.key(),1.f);
                    if(!amount)continue;
                    MotionControlGrid grid;
                    if(!grid.prepare(c,range,budget,true) || !stamp(out,grid,amount,it.value()))return false;
                    if(c->model!=-1)out.overrides[c->flex()]=-1;
                }
                out.apply();return true;
            };
            if(floatingPush(history,gesture,title,values.keys(),replay))return;
        }
        FaceState next=base;
        for(auto it=targets.constBegin();it!=targets.constEnd();++it){
            auto id=it.key();auto c=curveFor(id);if(!c)return;
            float amount=blend*gains.value(id,1.f);
            if(amount==0)continue;
            float value=it.value(),from=starts.value(id);
            if(!mode){next.overrides[c->flex()]=from+amount*(value-from);continue;}
            if(c->model!=-1)next.overrides[c->flex()]=-1;
            auto &keys=next.keys[id];auto &mask=next.masks[id];
            if(mode==2){
                int t=c->time(frame);keys[t]=from+amount*(value-from);mask.remove(t);continue;
            }
            auto prepared=grids.constFind(id);
            if(prepared==grids.constEnd())return;
            if(!stamp(next,prepared.value(),amount,value))return;
        }
        history.push(new FaceCommand(gesture,title,base,next));
    }
};
