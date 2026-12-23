// One tab per visible group in the shot, one slider per preset name.
// Channel IDs are resolved on each owning set before merging. Two models
// can supply different expressions under the same group and preset names.
struct ShotPresets {
    QMap<int,QString> sceneNames,sceneIds;
    QMap<QString,int> sceneOwners;
    QString ownerId(int token)const{return sceneIds.contains(token)?sceneIds.value(token):s.uid(token);}
    bool writable(int token)const{
        auto uid=ownerId(token);
        return UserPresets::models.contains(uid) || addedModels.contains(uid) ||
               (sceneIds.contains(token) && newPresetOwners().contains(uid));
    }
    QMap<QString,int> transformOwners;
    struct SceneBindings {
        QMap<QString,FaceLibrary> sets[2];
        void bind(QString owner,bool light,QString name,QString id,int axis){
            if(!UserPresets::validName(name) || !transforms.contains(id) || transforms.value(id).shot!=s.shotId)return;
            auto &set=sets[light][owner];
            set.boneNames[axis][id]=name;
            set.boneIds[axis][name.toLower()]=id;
        }
        static void receive(void *ctx,const void *owner,bool light,const char *label,const void *guid,bool rotation){
            static_cast<SceneBindings*>(ctx)->bind(clipGuid(owner),light,utf(label),clipGuid(guid),rotation);
        }
        void load(){
            const auto &group=cameraGroups.value(s.uid(s.shotId));
            QtScenePresetBindings(group.host.shot,this,receive);
            for(int axis=0;axis<2;++axis){
                for(auto &cam:group.cameras)if(cam.added)bind(cam.id,false,"transform",cam.transform,axis);
                for(auto &l:lights)if(l.added && l.shot==s.uid(s.shotId) && !l.live.poses.isEmpty())
                    bind(l.id,true,"transform",l.live.poses.first(),axis);
            }
        }
    };
    // The anonymous reader also covers miscellaneous DAG sets. Suppress
    // only values now owned by an editable scene book. Otherwise an old
    // preset would reappear under its original name after rename/delete.
    void filterSceneFallback(FaceLibrary &fallback)const{
        for(auto &g:fallback.groups){
            for(auto &p:g.poses)for(auto &axis:p.bones){
                for(auto it=axis.begin();it!=axis.end();){
                    auto owner=transformOwners.constFind(it.key());
                    if(owner!=transformOwners.cend() &&
                       UserPresets::find(UserPresets::base.value(ownerId(owner.value())),g.name)>=0)
                        it=axis.erase(it);
                    else ++it;
                }
            }
            g.poses.removeIf([](const FacePose &p){return p.bones[0].isEmpty() && p.bones[1].isEmpty();});
        }
        fallback.groups.removeIf([](const FaceGroup &g){return g.poses.isEmpty();});
    }
    void sceneLibraries(QList<int> &order){
        // Read each file once per shot rebuild. Keep normalized values in
        // the catalog for PRE export and bind log IDs per destination.
        SceneBindings links;links.load();
        int token=-2;
        for(bool light:{false,true}){
            QMap<QString,QMap<QString,QString>> bindings;
            QMap<QString,QSet<QString>> ambiguous;
            for(const auto &c:curves){
                if(c.shot!=shot || c.model!=-1)continue;
                QString id=light?(c.lightOwner.isEmpty()?c.setOwner:c.lightOwner):c.camera;
                if(id.isEmpty() || (light?!lights.contains(id):!cameraGroups.value(s.uid(shot)).cameras.contains(id)))continue;
                QString key=light?(c.coneField.isEmpty()?c.name.toLower():c.coneField):c.attribute;
                if(key.isEmpty())continue;
                if(bindings[id].contains(key))ambiguous[id]<<key;
                bindings[id][key]=c.id;
            }
            for(const auto &id:links.sets[light].keys())if(!bindings.contains(id))bindings.insert(id,{});
            if(bindings.isEmpty())continue;
            FaceLibrary catalog,scratch;
            auto scalar=[](void *ctx,const char *group,const char *pose,const char *control,int fields,const float *v){
                if(!(fields&1))return;
                auto &lib=*static_cast<FaceLibrary*>(ctx);
                auto key=utf(control).toLower();
                lib.channels[key]=key;
                FaceLibrary::receive(ctx,group,pose,control,1,v);
            };
            // Collect by name once. Resolve each component to its own
            // destination only after the set's bindings have been checked.
            auto transform=[](void *ctx,const char *group,const char *pose,const char *control,bool rotation,const float *v){
                auto &lib=*static_cast<FaceLibrary*>(ctx);
                auto key=utf(control).toLower();if(key.isEmpty())return;
                auto category=utf(group),label=utf(pose);
                int i=lib.groupIndex(category);
                if(i<0){i=lib.groups.size();lib.groups.append(FaceGroup{category,{}});}
                auto &poses=lib.groups[i].poses;
                int j=UserPresets::find(poses,label);
                if(j<0){j=poses.size();poses.append(FacePose{label,{}});}
                auto &value=poses[j].bones[rotation][key];
                memcpy(value.v,v,rotation?16:12);
            };
            auto animated=[](void *ctx,const char *group,const char *pose,const char *control,int part,const PoseKey *keys,int count){
                auto &lib=*static_cast<FaceLibrary*>(ctx);
                auto key=utf(control).toLower();
                if(part<0 || part>2 || key.isEmpty())return;
                if(part)lib.boneIds[part-1][key]=key;else lib.channels[key]=key;
                FaceLibrary::receiveAnimation(ctx,group,pose,control,part,keys,count);
            };
            QtMountedReader reader{FaceLibrary::recordMounted,&scratch,transform,animated,nullptr,nullptr,FaceLibrary::finishMounted};
            QtReadScenePresets(light,&catalog,scalar,reader);
            for(auto id:bindings.keys()){
                FaceLibrary book=catalog;
                book.shot=shot;book.channels=bindings[id];
                const auto &linked=links.sets[light].value(id);
                for(int r=0;r<2;++r){
                    book.boneNames[r]=linked.boneNames[r];book.boneIds[r]=linked.boneIds[r];
                }
                for(auto key:ambiguous.value(id))book.channels.remove(key);
                for(auto list:{&book.groups,&book.hiddenGroups}){
                    for(auto &group:*list){
                        for(auto &p:group.poses){
                            QMap<QString,float> targets;
                            for(auto i=p.targets.cbegin();i!=p.targets.cend();++i){
                                auto c=curveFor(book.channels.value(i.key()));
                                float key;
                                if(c && scenePresetValue(*c,i.value(),key))targets[c->id]=i.value();
                            }
                            p.targets=targets;
                            for(int r=0;r<2;++r){
                                QMap<QString,PoseKey> bound;
                                for(auto i=p.bones[r].cbegin();i!=p.bones[r].cend();++i){
                                    auto tid=book.boneIds[r].value(i.key());
                                    if(!tid.isEmpty())bound[tid]=i.value();
                                }
                                p.bones[r]=bound;
                            }
                            for(int part=0;part<3;++part){
                                QMap<QString,Samples> bound;
                                for(auto i=p.animation[part].cbegin();i!=p.animation[part].cend();++i){
                                    auto tid=book.animatedId(part,i.key());
                                    if(!tid.isEmpty())bound[tid]=i.value();
                                }
                                p.animation[part]=bound;
                            }
                        }
                        group.poses.removeIf([](const FacePose &p){
                            return p.targets.isEmpty() && p.bones[0].isEmpty() && p.bones[1].isEmpty() && !p.animated();
                        });
                    }
                    list->removeIf([](const FaceGroup &g){return g.poses.isEmpty();});
                }
                // Embedded groups reserve their names even when hidden.
                // Mounted data remains untouched when a session overrides it.
                auto local=UserPresets::current(id);
                auto protectedBooks=UserPresets::protectedGroups.value(id);
                auto reserved=[&](const auto &g){
                    return UserPresets::find(local,g.name)>=0 || UserPresets::find(protectedBooks,g.name)>=0;
                };
                book.groups.removeIf(reserved);book.hiddenGroups.removeIf(reserved);book.mounted.removeIf(reserved);
                for(const auto &g:protectedBooks)if(!UserPresets::metadataOnly.contains(g.id))local<<g;
                book.appendCustom(local,true);
                if(book.groups.isEmpty() && book.hiddenGroups.isEmpty() &&
                   !UserPresets::models.contains(id) && !newPresetOwners().contains(id))continue;
                sceneIds[token]=id;book.model=token;book.version=version;
                for(const auto &key:book.channels)sceneOwners[key]=token;
                for(const auto &axis:book.boneNames)for(auto key:axis.keys())transformOwners[key]=token;
                sceneNames[token]=light?lights.value(id).name:cameraGroups.value(s.uid(shot)).cameras.value(id).name;
                owners[token]=book;order<<token--;
            }
        }
    }

    int shot=-1,version=-1;
    QMap<int,FaceLibrary> owners;
    QVector<FaceGroup> groups;
    FacePose &pose(const QString &category,const QString &label){
        int g=UserPresets::find(groups,category);
        if(g<0){g=groups.size();groups.append(FaceGroup{category,{}});}
        auto &list=groups[g].poses;
        int index=UserPresets::find(list,label);
        if(index<0){index=list.size();list.append(FacePose{label,{}});}
        return list[index];
    }
    // Recorded game models (projectiles) enter and leave the shot on many
    // frames, and each change rebuilds the scene tree. Reuse each model's
    // library across those rebuilds instead of reparsing its mounted .pre
    // files. Any other kind of tree rebuild bumps the epoch and reloads.
    static int &epoch(){static int value=0;return value;}
    struct BookCache {
        int shot=-1,version=-1,clipRevision=-1,treeRevision=-1,epoch=-1;
        QHash<int,QPair<QByteArray,FaceLibrary>> books;
    };
    static BookCache &bookCache(){static BookCache cache;return cache;}
    static QHash<int,QByteArray> bookSignatures(int shot,const QList<int> &handles){
        QHash<int,QByteArray> result;
        for(int h:handles){
            QString path=s.originalModels.value(h);
            auto m=addedModels.constFind(s.uid(h));
            if(m!=addedModels.constEnd())path=QStringLiteral("+")+m->path;
            result[h]=path.toUtf8()+'\0';
        }
        for(const auto &c:curves)if(c.shot==shot && result.contains(c.model))
            result[c.model]+=c.id.toUtf8()+'\0'+c.name.toUtf8()+'\0';
        return result;
    }
    void load(const QList<int> &handles){
        *this=ShotPresets();
        shot=s.shotId;version=UserPresets::revision;
        auto &cache=bookCache();
        if(cache.shot!=shot || cache.version!=version || cache.clipRevision!=s.clipRevision ||
           cache.treeRevision!=SceneTree::revision || cache.epoch!=epoch()){
            cache=BookCache();
            cache.shot=shot;cache.version=version;cache.clipRevision=s.clipRevision;
            cache.treeRevision=SceneTree::revision;cache.epoch=epoch();
        }
        const auto signatures=bookSignatures(shot,handles);
        pose(QObject::tr("Procedural"),QObject::tr("Default"));
        auto film=cameraGroups.value(s.uid(shot)).host.shot;
        auto order=handles;sceneLibraries(order);order<<-1;
        for(int owner:order){
            auto &book=owners[owner];
            if(owner==-1){QtReadTransformPresets(film,-1,&book,FaceLibrary::receiveTransform);filterSceneFallback(book);}
            else if(!sceneNames.contains(owner)){
                const auto signature=signatures.value(owner);
                auto cached=cache.books.constFind(owner);
                if(cached!=cache.books.constEnd() && cached->first==signature)book=cached->second;
                else{book.load(owner,true);cache.books.insert(owner,qMakePair(signature,book));}
            }
            for(const auto &g:book.groups){
                if(UserPresets::find(groups,g.name)<0)groups.append(FaceGroup{g.name,{}});
                for(const auto &source:g.poses){
                    auto &dest=pose(g.name,source.name);
                    if(!source.anchors.isEmpty()){
                        auto anchored=source.anchors.first();anchored.face=source.targets;
                        dest.anchors.append(anchored);
                    }else for(auto i=source.targets.constBegin();i!=source.targets.constEnd();++i)
                        dest.targets.insert(i.key(),i.value());
                    for(int r=0;r<2;++r)for(auto i=source.bones[r].constBegin();i!=source.bones[r].constEnd();++i)
                        dest.bones[r].insert(i.key(),i.value());
                    for(int part=0;part<3;++part)
                        for(auto i=source.animation[part].constBegin();i!=source.animation[part].constEnd();++i)
                            dest.animation[part].insert(i.key(),i.value());
                }
            }
        }
        owners.remove(-1);
    }
};

// A single drag can affect multiple characters and both kinds of log.
// Preview from the initial values on each move, including a return to zero.
struct PresetBlend {
    struct Edit:QUndoCommand {
        int gesture;
        Procedural::State before,after;
        Edit(int g,const QString &name,const Procedural::State &a,const Procedural::State &b):
            gesture(g),before(a),after(b){setText(QObject::tr("Apply '%1' Preset").arg(name));}
        int id()const override{return 869;}
        bool mergeWith(const QUndoCommand *other)override{
            auto next=static_cast<const Edit*>(other);
            if(gesture!=next->gesture)return false;
            after=next->after;return true;
        }
        void undo()override{before.publish();}
        void redo()override{after.publish();}
    };
    // Freeze resolved targets, component masks and the original shot-time
    // anchor. Only authored animation tracks are shared with the preset.
    // Prepared grids, live log handles and evaluated samples stay transient.
    struct Input {
        QString id;
        int parts;
        PoseKey target;
        float gain;
        Samples animation;
        bool prepare(Procedural::Channel &channel,const int *bounds,int origin,const MotionRecipe &cfg,int &budget)const{
            channel.parts=parts;
            if(!channel.bindSelection(id,bounds,false) || !QtLensActive(channel.log,bounds[0]) ||
               !QtLensActive(channel.log,bounds[3]) ||
               !channel.prepare(Procedural::Default,0,false,{}, {},cfg,budget))return false;
            // The falloff weight and source animation can both change
            // between keys. Keep original sub-frame samples as well as
            // the frame samples of their product on either ramp.
            // A masked orientation must also preserve the other Euler
            // components at the exact frame ticks inside the hold.
            for(int edge=0;edge<3;++edge){
                if(edge==1 && (channel.width!=4 || !channel.partial()))continue;
                for(int f=bounds[edge]+1;f<bounds[edge+1];++f){
                    if(--budget<0)return false;
                    channel.grid.append(channel.tick(f));
                }
            }
            channel.target.clear();
            if(!animation.isEmpty()){
                // Map the authored shot-time offsets through only the Alt
                // retimes that occurred after this preset was applied.
                Floating::PasteClock clock;
                QVector<int> knots;
                if(!clock.prepare(channel.log,knots,budget))return false;
                for(int t:knots)if(t>=channel.edge[0] && t<=channel.edge[3])channel.grid.append(t);
                for(auto key:animation){
                    qint64 shotTime=qint64(origin)+key.tick;
                    if(shotTime<=-INT_MAX || shotTime>=INT_MAX || --budget<0 ||
                       !clock.layer(channel.log,int(shotTime),key.tick))return false;
                    if(key.tick>=channel.edge[0] && key.tick<=channel.edge[3])channel.grid.append(key.tick);
                    if(!channel.target.isEmpty() && key.tick==channel.target.last().tick)channel.target.last()=key;
                    else channel.target.append(key);
                }
            }else channel.target.append(target);
            std::sort(channel.grid.begin(),channel.grid.end());
            channel.grid.erase(std::unique(channel.grid.begin(),channel.grid.end()),channel.grid.end());
            channel.gain=gain;
            return true;
        }
    };
    QVector<Input> inputs;
    QStringList inputIds;
    int origin=0;
    MotionRecipe recipe;
    int shot=-1,frame=-1,mode=-1,gesture=0;
    QString name;
    Procedural::State base;
    QVector<Procedural::Channel> channels;
    bool modified=false;
    void begin(const FacePose &pose,int balance,Timestrip *timeline,const MotionRecipe &cfg){
        *this=PresetBlend();shot=s.shotId;frame=s.frame;mode=timeline->mode;name=pose.name;
        int bounds[6]={},budget=1000000;
        if(mode==1 && !timeline->motionSelection(bounds))return;
        origin=s.shotTicks;recipe=cfg;
        bool failed=false;
        auto add=[&](const QString &id,PoseKey target,float gain,const Samples *animation=nullptr){
            if(gain<=0 || budget<0)return;
            Procedural::Channel channel;
            auto motion=motions.constFind(id);
            if(motion!=motions.constEnd()){
                channel.parts=pose.parts.value(motion->target,0x7e);
                if(!(channel.parts&(motion->rotation?0x70:0x0e)))return;
            }
            if(mode==1){
                Input input{id,channel.parts,target,gain,animation?*animation:Samples()};
                if(!input.prepare(channel,bounds,origin,cfg,budget)){failed=true;return;}
                inputs.append(input);inputIds.append(id);
            }else{
                channel.id=id;
                if(auto c=curveFor(id)){
                    if(c->shot!=shot)return;
                    channel.width=1;channel.log=c->b;channel.neutral.v[0]=c->neutral;
                    if(c->model!=-1)channel.overrideKey=c->flex();
                    else channel.overrideKey=scenePresetOverride(*c);
                    channel.keys=Procedural::scalar(c->keys);
                    if(!mode && c->model==-1){
                        float lo,scale;
                        if(channel.overrideKey.isEmpty() || !lensScaleFor(*c,lo,scale))return;
                        channel.neutral.v[0]=s.get(channel.overrideKey,lo+scale*c->sample(c->time(frame)));
                        target.v[0]=lo+scale*target.v[0];
                    }else if(!mode)channel.neutral.v[0]=s.get(c->flex(),s.weights.value(c->model).value(c->name,c->sample(c->time(frame))));
                }else{
                    if(!mode || motion==motions.constEnd() || !motion->animated)return;
                    channel.width=motion->rotation?4:3;channel.keys=motion->keys;channel.log=motion->log;
                    channel.neutral=motions[staticId(motion->target,motion->rotation)].base.first();
                }
                channel.target.append(target);channel.gain=gain;
            }
            channel.save(base);
            channels.append(channel);
        };
        for(auto it=pose.targets.constBegin();it!=pose.targets.constEnd();++it){
            auto c=curveFor(it.key());if(!c || c->shot!=shot)continue;
            float value=it.value();
            if(c->model==-1 && !scenePresetValue(*c,value,value))return;
            add(it.key(),PoseKey{0,{value,0,0,0}},FaceBlend::sideGain(*c,balance));
        }
        if(mode)for(int r=0;r<2;++r)for(auto it=pose.bones[r].constBegin();it!=pose.bones[r].constEnd();++it){
            auto t=transforms.constFind(it.key());
            if(t==transforms.constEnd() || t->shot!=shot || currentLink(t->id).flags)return;
            auto m=t->part(r);if(!m || !m->animated)return;
            add(m->id,it.value(),1);
        }
        if(mode==1)for(int part=0;part<3;++part){
            const auto &tracks=pose.animation[part];
            for(auto it=tracks.constBegin();it!=tracks.constEnd();++it){
                if(it->isEmpty())continue;
                if(!part){
                    auto c=curveFor(it.key());
                    if(!c || c->shot!=shot || pose.targets.contains(c->id))continue;
                    if(c->model!=-1)add(c->id,{},FaceBlend::sideGain(*c,balance),&it.value());
                    else{
                        auto converted=it.value();
                        for(auto &key:converted)if(!scenePresetValue(*c,key.v[0],key.v[0]))return;
                        add(c->id,{},1.f,&converted);
                    }
                }else{
                    auto t=transforms.constFind(it.key());
                    if(pose.bones[part-1].contains(it.key()))continue;
                    if(t==transforms.constEnd() || t->shot!=shot || currentLink(t->id).flags)return;
                    auto m=t->part(part-1);if(!m || !m->animated)return;
                    add(m->id,{},1,&it.value());
                }
            }
        }
        if(!failed && !channels.isEmpty() && budget>=0)gesture=nextGesture();
    }
    static bool stamp(const Procedural::Channel &channel,Procedural::State &next,float amount,bool &changed){
        bool invalid=false;
        changed|=channel.render(next,amount*channel.gain,&invalid);
        if(invalid)return false;
        if(!channel.overrideKey.isEmpty() && next.overrides.value(channel.overrideKey,-1)>=0){
            next.overrides[channel.overrideKey]=-1;changed=true;
        }
        return true;
    }
    void update(QUndoStack &history,float amount){
        if(!gesture || shot!=s.shotId || frame!=s.frame)return;
        if(mode==1){
            if(amount<=0 && !modified)return;
            const auto tracks=inputs;
            const auto cfg=recipe;
            const int anchor=origin;
            auto replay=[tracks,cfg,anchor,amount](const int *bounds,int &budget){
                if(amount<=0)return true;
                Procedural::State out;
                bool changed=false;
                for(const auto &input:tracks){
                    Procedural::Channel channel;
                    if(!input.prepare(channel,bounds,anchor,cfg,budget))return false;
                    channel.save(out);
                    if(!stamp(channel,out,amount,changed))return false;
                }
                if(changed)out.publish();
                return true;
            };
            if(floatingPush(history,gesture,QObject::tr("Apply '%1' Preset").arg(name),inputIds,replay)){
                modified=amount>0;return;
            }
        }
        auto next=base;bool changed=false;
        if(amount>0)for(const auto &ch:channels){
            float weight=amount*ch.gain;
            if(mode==1){
                if(!stamp(ch,next,amount,changed))return;
                continue;
            }
            if(!mode){
                float old=ch.neutral.v[0],value=old+weight*(ch.target.first().v[0]-old);
                if(old!=value){next.overrides[ch.overrideKey]=value;changed=true;}
                continue;
            }
            int tick=ch.tick(frame);
            auto original=ch.at(tick);
            auto key=Procedural::blend(original,ch.target.first(),ch.width,weight);
            if(ch.width>1)maskTransform(key,original,ch.width==4,ch.parts);
            key.tick=tick;
            if(ch.width==1){
                next.keys[ch.id][tick]=key.v[0];
                next.masks[ch.id].remove(tick);
                if(!ch.overrideKey.isEmpty())next.overrides[ch.overrideKey]=-1;
            }else{
                auto &keys=next.poses[ch.id];
                auto pos=std::lower_bound(keys.begin(),keys.end(),tick,[](const PoseKey &k,int t){return k.tick<t;});
                const bool existing=pos!=keys.end() && pos->tick==tick;
                if(existing)*pos=key;else keys.insert(pos,key);
                const int selected=(ch.parts>>(ch.width==4?4:1))&7;
                SampleMask hidden[3];
                for(int axis=0;axis<3;++axis){
                    hidden[axis]=base.masks.value(graphAxisId(ch.id,axis),base.masks.value(ch.id));
                    if(selected&(1<<axis))hidden[axis].remove(tick);
                    else if(!existing)hidden[axis].insert(tick);
                }
                next.setMasks(ch.id,hidden);
            }
            changed=true;
        }
        if(changed || modified){history.push(new Edit(gesture,name,base,next));modified=true;}
    }
};
// Declared in shot_insert.inl, which is included before viewport.h. Retail
// new film clips copy the work camera only when one exists. Without an
// active Qt work camera keep the map's template pose.
static bool shotWorkCamera(CameraPose &pose){
    if(!hasWork)return false;
    for(float v:{workPose.x,workPose.y,workPose.z,workPose.pitch,workPose.yaw,workPose.roll})
        if(!qIsFinite(v))return false;
    pose=workPose;
    return true;
}
