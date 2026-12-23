    // Absolute text entry is independent of stereo drag balance. Store the
    // pair as one edit, skipping any untouched component.
    void editNumbers(const QStringList &ids,const QVector<float> &start,const QVector<float> &values,bool reset,const QString &control){
        FaceState before,after;
        QMap<QString,float> offsets;
        QMap<QString,float> cleared;
        int bounds[6]={},budget=2500000;
        int mode=timeline->mode;
        if(mode==1 && !timeline->motionSelection(bounds))return;
        bool changed=false;
        for(int n=0;n<ids.size();++n){
            auto c=curveFor(ids[n]);
            if(!c || c->shot!=s.shotId || (!mode && c->model==-1))return;
            float value=values[n];
            if((!reset || mode==1) && start[n]==value)continue;
            if(!qIsFinite(value) || !validLensSample(c,c->attribute,value) ||
               (c->model!=-1 && (value<c->sliderLow || value>c->sliderHigh))){
                statusBar()->showMessage(tr("Value outside the supported range for %1.").arg(c->name),5000);return;
            }
            if(c->model!=-1){
                before.overrides[c->flex()]=s.get(c->flex(),-1);
                after.overrides[c->flex()]=mode?-1:value;
            }
            changed=true;
            if(!mode)continue;
            auto keys=c->keys;
            auto mask=generatedTicks.value(c->id);
            before.keys[c->id]=keys;before.masks[c->id]=mask;
            if(mode==2){
                int tick=c->time(s.frame);keys[tick]=value;mask.remove(tick);
            }else{
                offsets[c->id]=value-start[n];
                QString key;
                if(c->model!=-1)key=c->flex();
                if(!c->camera.isEmpty() && c->camera==cameraGroups.value(s.uid(s.shotId)).selected){
                    if(c->attribute=="fieldofview")key=lensKey("fov");
                    if(c->attribute=="tonemapscale")key=lensKey("tone");
                }
                if(!key.isEmpty()){before.overrides[key]=s.get(key,-1);cleared[key]=-1;}
                continue;
            }
            after.keys[c->id]=keys;after.masks[c->id]=mask;
        }
        if(!changed)return;
        // CQFloatControlSlider::SetValue(s) (0x81030/0x813a0), also used by
        // ResetToDefault, opens motion_editor_controller_r10.cpp's
        // CUndoScopeGuard("Modify %s", control name).
        auto title=tr("Modify %1").arg(control.isEmpty()?QStringLiteral("<NULL>"):control);
        int gesture=nextGesture();
        if(mode==1){
            // CQFloatControlSlider / CQStereoControlSlider (0x81030, 0x813a0).
            // Capture the deltas once, before the head or selection moves.
            auto stamp=[offsets,cleared](const int *range,int &budget,FaceState &out){
                out.overrides=cleared;
                for(auto i=offsets.cbegin();i!=offsets.cend();++i){
                    auto c=curveFor(i.key());
                    if(!c || c->shot!=s.shotId)return false;
                    MotionControlGrid grid;
                    if(!grid.prepare(c,range,budget,false))return false;
                    auto keys=grid.keys;
                    for(auto it=keys.lowerBound(grid.edge[0]);it!=keys.end() && it.key()<=grid.edge[3];++it){
                        float w=motionWeight(it.key(),grid.edge);
                        if(w<=0)continue;
                        float old=it.value();
                        it.value()+=w*i.value();
                        if(c->model!=-1)it.value()=qBound(qMin(old,c->sliderLow),it.value(),qMax(old,c->sliderHigh));
                        if(!qIsFinite(it.value()) || !validLensSample(c,c->attribute,it.value()))return false;
                    }
                    out.keys[c->id]=keys;out.masks[c->id]=grid.mask;
                }
                return true;
            };
            auto replay=[stamp](const int *range,int &budget){
                FaceState next;
                if(!stamp(range,budget,next))return false;
                next.apply();return true;
            };
            if(floatingPush(history,gesture,title,offsets.keys(),replay)){
                selectControl();timeline->update();return;
            }
            if(!stamp(bounds,budget,after)){
                statusBar()->showMessage(tr("Unable to offset all selected samples. Check the time selection and camera range."),5000);return;
            }
        }
        history.push(new FaceCommand(gesture,title,before,after));
        selectControl();timeline->update();
    }
    void sliderEntry(CQSlider *bar,QContextMenuEvent *menu){
        pause();
        QStringList ids;ids<<bar->id;if(bar->linked)ids<<bar->peer;
        QVector<float> start,defaults;
        for(auto id:ids){
            auto c=curveFor(id);if(!c)return;
            float v=c->sample(c->time(s.frame));
            start<<(timeline->mode?v:s.get(c->flex(),v));
            defaults<<c->neutral;
        }
        int frame=s.frame,shot=s.shotId,mode=timeline->mode;
        const auto first=curveFor(bar->id);
        const QString control=bar->linked && !bar->pairedName.isEmpty()?bar->pairedName:first?first->name:QString();
        if(menu){
            // Retail menu titles: "Float Control Slider Menu" and
            // "Stereo Control Slider Menu" (CQStereoControlSlider lists
            // only Set To Default).
            QMenu options(ids.size()==1?tr("Float Control Slider Menu"):tr("Stereo Control Slider Menu"));
            auto restore=options.addAction(tr("Set To Default"));
            // CQFloatControlSlider (0x83130) always lists the remap entry.
            // Keep it visible and explain why it is disabled instead.
            QAction *remap=nullptr;
            if(ids.size()==1){
                remap=options.addAction(tr("Remap Slider Range"));
                if(!canRemap(curveFor(ids.first()))){
                    remap->setEnabled(false);options.setToolTipsVisible(true);
                    const auto why=tr("This control is not driven by a remappable slider range operator.");
                    remap->setToolTip(why);remap->setStatusTip(why);
                }
            }
            auto choice=options.exec(menu->globalPos());
            if(!choice || shot!=s.shotId || frame!=s.frame || timeline->mode!=mode)return;
            if(choice==remap){if(auto c=curveFor(ids.first()))remapSlider(c);}
            else if(choice==restore)editNumbers(ids,start,defaults,true,control);
            return;
        }
        QStringList hints;
        if(bar->linked)hints<<tr("Left")<<tr("Right");else hints<<tr("Value");
        new NumberStrip(bar,start,hints,[=](const QVector<float> &values){
            if(shot==s.shotId && frame==s.frame && timeline->mode==mode && frame==shown)
                editNumbers(ids,start,values,false,control);
        });
    }
    // Prefer defaults saved on the control. A channel without an explicit
    // default can still use the character's reference skeleton.
    bool controlDefault(const TransformData &t,bool rotation,PoseKey &result,QMap<int,AddedModel> &defaults){
        indexSliderBindings();
        auto owner=transformDefaults.value(staticId(t.id,rotation));
        if(!owner.isEmpty()){
            FieldKey attr={owner,rotation?"defaultOrientation":"defaultPosition"};
            FieldChange value;
            if(fieldRead(-1,attr,value) && value.type==(rotation?13:10) && validField(attr,value)){
                memcpy(result.v,value.value.constData(),rotation?16:12);return true;
            }
        }
        if(t.bone>=0){
            if(!defaults.contains(t.model)){
                AddedModel model;auto uid=s.uid(t.model);
                model.name="default";model.shot=s.uid(s.shotId);
                model.path=addedModels.contains(uid)?addedModels.value(uid).path:s.recorded.value(uid).path;
                if(!validModel(model))model.bones.clear();
                defaults[t.model]=model;
            }
            auto &bones=defaults[t.model].bones;
            if(t.bone<bones.size()){
                auto &b=bones[t.bone];
                if(!rotation)result={0,{b.x,b.y,b.z,0}};
                else TransformGraph::store(result,boneRotation(b));
                return true;
            }
        }
        return false;
    }
    // Numeric entry changes only the authored components. An existing key
    // can differ from the evaluated pose on a hold or a curved segment.
    void writePoseFields(Motion *m,const ModelPose &pose,int parts,const QString &label){
        const int axes=(parts>>(m->rotation?4:1))&7;
        if(!axes)return;
        int tick=m->tick(),i=m->index(tick);
        bool exists=i<m->keys.size() && m->keys.at(i).tick==tick;
        PoseKey k={tick,{pose.x,pose.y,pose.z,0}};
        float target[]={pose.pitch,pose.yaw,pose.roll};
        if(m->rotation)TransformGraph::storeAngles(k,target,k);
        PoseKey base=k;
        if(exists)base=m->keys.at(i);
        else if(!m->keys.isEmpty()){
            TransformGraph g;g.motion=m;g.fallback=k;base=g.sample(m->keys,tick);base.tick=tick;
        }
        k.curve=base.curve;
        if(m->rotation){
            float angles[3];TransformGraph::angles(base,angles);
            for(int j=0;j<3;++j)if(axes&(1<<j))angles[j]=target[j];
            TransformGraph::storeAngles(k,angles,base);
        }else maskTransform(k,base,false,parts);
        Samples next=m->keys;
        if(exists)next[i]=k;else next.insert(i,k);
        if(!m->animated){
            if(next!=m->keys){auto command=new TransformCommand(m,next);command->setText(label);history.push(command);}
            return;
        }
        SampleMask masks[3];bool changed=next!=m->keys;
        for(int j=0;j<3;++j){
            masks[j]=graphAxisMask(m->id,j);
            if(axes&(1<<j))changed|=masks[j].remove(tick);
            else if(!exists)masks[j].insert(tick);
        }
        if(!changed)return;
        auto shared=masks[0]&masks[1]&masks[2];
        auto command=new TransformCommand(m,next,0,&shared,masks);command->setText(label);history.push(command);
    }
    void transformEntry(int rotation,QContextMenuEvent *menu,int field=-1,float number=0){
        pause();
        auto t=transforms.find(currentTransform);
        if(t==transforms.end() || shown!=s.frame)return;
        auto m=t->part(rotation);if(!m)return;
        int frame=s.frame,shot=s.shotId,mode=timeline->mode;
        const int writeMode=timeline->writeMode;
        auto id=currentTransform,layer=m->id;
        ModelPose p={};t->ref.sample(t->ref.transform,p);
        QVector<float> v;QStringList hint;
        if(rotation){v<<p.roll<<p.pitch<<p.yaw;hint<<tr("Roll")<<tr("Pitch")<<tr("Yaw");}
        else{v<<p.x<<p.y<<p.z;hint<<"X"<<"Y"<<"Z";}
        const int allowed=tools3d.channelParts(id)&(rotation?0x70:0x0e);
        // The inline fields are roll, pitch, yaw in both editing modes.
        const int enabled=rotation?(((allowed&0x40)>>6)|((allowed&0x30)>>3)):allowed>>1;
        // motion_editor_controller_r10.cpp:95/:114 (Slot13/Slot14):
        // "Modify %s - pos" and "Modify %s - rot" with the control name.
        QString control=t->name;
        if(control.contains('(') && control.endsWith(')')){control=control.section('(',1);control.chop(1);}
        const QString label=(rotation?tr("Modify %1 - rot"):tr("Modify %1 - pos")).arg(control);
        auto apply=[=](const QVector<float> &values){
            if(id!=currentTransform || frame!=s.frame || shot!=s.shotId || shown!=frame || mode!=timeline->mode)return;
            auto found=transforms.find(id);if(found==transforms.end())return;
            auto motion=found->part(rotation);if(!motion || motion->id!=layer)return;
            int parts=0;
            auto pose=p;
            float *fields[]={&pose.x,&pose.y,&pose.z,&pose.roll,&pose.pitch,&pose.yaw};
            const int bits[]={2,4,8,64,16,32};
            for(int i=0;i<3;++i){
                int j=i+(rotation?3:0);
                if(!(allowed&bits[j]) || values[i]==v[i])continue;
                *fields[j]=values[i];parts|=bits[j];
            }
            if(!parts)return;
            if(mode==1 && motion->animated){
                // Capture the delta and absolute pose before floating replay.
                auto quat=[](const ModelPose &p){
                    return QQuaternion::fromAxisAndAngle(0,0,1,p.yaw)*QQuaternion::fromAxisAndAngle(0,1,0,p.pitch)*QQuaternion::fromAxisAndAngle(1,0,0,p.roll);
                };
                const QQuaternion delta=(quat(pose)*quat(p).conjugated()).normalized();
                const QVector3D shift(pose.x-p.x,pose.y-p.y,pose.z-p.z);
                const auto targetRot=quat(pose).normalized();
                const QVector3D targetPos(pose.x,pose.y,pose.z);
                auto stamp=[layer,id,frame,rotation,parts,delta,shift,writeMode,targetRot,targetPos](const int *bounds,int &budget,QUndoStack *record){
                    auto it=motions.find(layer);
                    if(it==motions.end() || it->target!=id || it->rotation!=bool(rotation) || !it->animated)return false;
                    auto m=&it.value();
                    HandleTrack edit;
                    if(!edit.prepareTrack(m,PoseKey{},bounds,frame,budget))return false;
                    if(!edit.weighted)return true;
                    auto next=edit.seed;
                    for(int i=0;i<next.size();++i){
                        float w=edit.weights[i];if(!w)continue;
                        auto &k=next[i];
                        if(rotation){
                            auto q=writeMode==MotionStamp::Overwrite?
                                MotionStamp::blend(TransformGraph::rotation(edit.edgeAt(k.tick)),targetRot,w):
                                QQuaternion::slerp(QQuaternion(),delta,w)*TransformGraph::rotation(k);
                            TransformGraph::store(k,q.normalized());
                        }else if(writeMode==MotionStamp::Overwrite){
                            MotionStamp::store(k,MotionStamp::blend(MotionStamp::point(edit.edgeAt(k.tick)),targetPos,w));
                        }else for(int axis=0;axis<3;++axis)k.v[axis]+=shift[axis]*w;
                        maskTransform(k,edit.seed.at(i),rotation,parts);
                        for(int axis=0;axis<(rotation?4:3);++axis)if(!qIsFinite(k.v[axis]))return false;
                    }
                    if(next==edit.seed || next==m->keys)return true;
                    // A vector/quaternion has one log. Added samples must
                    // not introduce bookmarks on unselected components.
                    SampleMask masks[3],shared;
                    int axes=(parts>>(rotation?4:1))&7;
                    auto old=asSet(graphTimes(m->keys)),now=asSet(graphTimes(next));
                    for(int axis=0;axis<3;++axis){
                        masks[axis]=graphAxisMask(layer,axis)&now;
                        if(!(axes&(1<<axis)))masks[axis]|=now-old;
                        else if(edit.motionMask())masks[axis]|=*edit.motionMask();
                    }
                    shared=masks[0]&masks[1]&masks[2];
                    if(record)record->push(new TransformCommand(m,next,0,&shared,masks));
                    else TransformCommand(m,next,0,&shared,masks).redo();
                    return true;
                };
                auto replay=[stamp](const int *bounds,int &budget){return stamp(bounds,budget,nullptr);};
                if(!floatingPush(history,nextGesture(),label,QStringList{layer},replay)){
                    int bounds[6],budget=2500000;
                    if(!timeline->motionSelection(bounds) || !stamp(bounds,budget,&history))return;
                }
            }else writePoseFields(motion,pose,parts,label);
            timeline->update();
        };
        if(field>=0){
            if(field<3 && (enabled&(1<<field))){
                auto values=v;values[field]=number;apply(values);
            }
            return;
        }
        if(menu){
            auto base=motions.constFind(staticId(id,rotation));
            if(base==motions.constEnd() || base->base.isEmpty())return;
            auto k=base->base.first();
            QMenu options;
            QMap<int,AddedModel> defaults;
            bool known=!currentLink(id).flags && controlDefault(*t,rotation,k,defaults);
            auto action=options.addAction(known?tr("Set To Default"):tr("Reset to session transform"));
            action->setEnabled(allowed!=0);
            options.addSeparator();
            QMap<QAction*,QPushButton*> commands;
            for(auto button:{keyPose,unkeyPose,cameraMatch,lookThrough,straightAhead,resetBone,removeModel}){
                if(button->isHidden())continue;
                auto item=options.addAction(button->text());
                commands[item]=button;item->setEnabled(button->isEnabled());
            }
            options.addSeparator();options.addAction(transformDetails);
            auto choice=options.exec(menu->globalPos());
            if(!choice || currentTransform!=id || shot!=s.shotId || frame!=s.frame)return;
            if(commands.contains(choice)){commands[choice]->click();return;}
            if(choice!=action)return;
            QVector<float> values;
            if(rotation){float a[3];TransformGraph::angles(k,a);values<<a[2]<<a[0]<<a[1];}
            else values<<k.v[0]<<k.v[1]<<k.v[2];
            apply(values);
        }else if(enabled)new NumberStrip(poseLabels[rotation].value(id),v,hint,apply,enabled);
    }
    bool filterControlEntry(QObject *watched,QEvent *event){
        bool dbl=event->type()==QEvent::MouseButtonDblClick && static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton;
        auto menu=event->type()==QEvent::ContextMenu?static_cast<QContextMenuEvent*>(event):nullptr;
        if(dbl || menu){
            auto target=transformLabels.value(watched);
            if(!target.first.isEmpty()){
                bankId=target.first;
                if(timeline->mode && axisMenu->currentIndex()/3!=target.second)
                    axisMenu->setCurrentIndex(3*target.second);
                selectControl();
                if(currentTransform==target.first && poseLabels[target.second].value(bankId)==watched)
                    transformEntry(target.second,menu);
                return true;
            }
            for(auto bar:sliders)if(watched==bar){
                sliderEntry(bar,menu);return true;
            }
        }
        return false;
    }
