    // A lens can be driven by a log or be a plain scalar on an older camera.
    struct LensControl {
        QString layer;
        FieldKey key;
        float value=0,base=0,scale=1;
        bool valid=false;
    };
    LensControl lensControl(QByteArray attr,bool activeOnly=false){
        LensControl lens;
        auto group=cameraGroups.constFind(s.uid(s.shotId));
        if(group==cameraGroups.constEnd() || group->selected.isEmpty())return lens;
        int handle=group->cameras.value(group->selected).handle;
        if(handle==-1)return lens;
        bool driven=false;
        const auto name=QString::fromLatin1(attr.toLower());
        for(auto it=curves.constBegin();it!=curves.constEnd();++it){
            if(it->shot!=s.shotId || it->camera!=group->selected || it->attribute!=name)continue;
            driven=true;
            if(activeOnly && !QtLensActive(it->b,s.frame))continue;
            if(lens.valid)return LensControl();
            if(!lensScaleFor(it.value(),lens.base,lens.scale))return LensControl();
            lens.layer=it.key();lens.value=lens.base+lens.scale*it->sample(it->time(s.frame));lens.valid=true;
        }
        // No active take or an ambiguous driver must never turn a
        // current-frame edit into an edit of the entire camera.
        if(!driven){
            FieldChange field;lens.key.name=attr;
            if(fieldRead(handle,lens.key,field) && field.type==3){
                lens.value=fieldText(field).toFloat();lens.valid=true;
            }
        }
        return qIsFinite(lens.value)?lens:LensControl();
    }
    bool setLens(const LensControl &lens,float value,int frame=-1){
        if(!lens.valid || !qIsFinite(value))return false;
        if(lens.value==value)return true;
        if(lens.layer.isEmpty())return submitField(lens.key,QString::number(value,'g',9));
        if(frame<0)frame=s.frame;
        auto c=curveFor(lens.layer);if(!c || !QtLensActive(c->b,frame))return false;
        float key=(value-lens.base)/lens.scale;if(!qIsFinite(key))return false;
        int tick=c->time(frame);
        auto next=c->keys;next[tick]=key;
        auto mask=generatedTicks.value(c->id);mask.remove(tick);
        history.push(new KeyEdit(c,next,0,&mask));return true;
    }
#include "view_motion.inl"
    bool editViewportCamera(CameraPose before,CameraPose after,bool commit,QString lightId={}){
        auto fail=[this](QString why){statusBar()->showMessage(why,5000);return false;};
        if(movie || take || inGame || openRequested || particleTool || syncing || shown!=s.frame ||
           s.shotId==-1 || !validCamera(after))
            return fail(tr("Finish the current operation before editing the camera or light."));
        pause();
        const bool light=!lightId.isEmpty();
        auto lamp=lights.constFind(lightId);
        QString id=shotCamera.value(s.shotId);
        if(light){
            if(lamp==lights.cend() || lamp->shot!=s.uid(s.shotId) || lamp->handle<0)
                return fail(tr("Select a light in the current shot."));
            id.clear();
            for(const auto &item:std::as_const(transforms)){
                if(item.shot!=s.shotId || item.model!=lamp->handle || item.bone!=-1)continue;
                if(!id.isEmpty())return fail(tr("The light has more than one transform."));
                id=item.id;
            }
        }
        auto t=transforms.constFind(id);
        if(t==transforms.cend() || t->shot!=s.shotId || !t->ref.local || !t->ref.dag)
            return fail(tr("The active shot has no editable transform for this view."));
        // BeginCameraManipulation 0x1a3080. Static transforms remain
        // editable in the Clip Editor, animated ones need a key handler.
        if(!t->drivers[0].isEmpty() || !t->drivers[1].isEmpty()){
            if(timeline->mode==0)return fail(tr("Switch to the Motion Editor or Graph Editor to move an animated camera or light."));
            if(s.frame<timeline->first || s.frame>timeline->last)
                return fail(tr("Select the shot containing the playhead before editing this camera or light."));
            if(timeline->mode==1){
                int bounds[6];
                if(!timeline->motionSelection(bounds) || s.frame<bounds[0] || s.frame>bounds[3] ||
                   (s.frame==bounds[0] && s.frame<bounds[1]) || (s.frame==bounds[3] && s.frame>bounds[2]))
                    return fail(tr("Move the playhead inside the time selection before editing this camera or light."));
            }
        }
        if(!commit)return true;
        bool move=before.x!=after.x || before.y!=after.y || before.z!=after.z;
        bool rotate=before.pitch!=after.pitch || before.yaw!=after.yaw || before.roll!=after.roll;
        bool zoom=before.fov!=after.fov;
        if(!move && !rotate && !zoom)return true;
        ModelPose local={};
        if((move && !t->part(0)) || (rotate && !t->part(1)) ||
           !t->ref.local(t->ref.dag,after,local))
            return fail(tr("The view transform is locked or has no unique active channel."));
        for(float value:{local.x,local.y,local.z,local.pitch,local.yaw,local.roll})
            if(!qIsFinite(value))return fail(tr("The parent produced an invalid transform."));
        ViewMotion edit;
        edit.owner=id;edit.frame=s.frame;edit.mode=timeline->writeMode;
        edit.interpolate=tools3d.interpolateFalloff;
        edit.to=local;edit.zoom=after.fov-before.fov;
        const bool motion=timeline->mode==1;
        if(motion && rotate && edit.mode==MotionStamp::Transform && t->part(1)->animated){
            auto position=t->part(0);
            if(!position || !position->animated || position->log.clip!=t->part(1)->log.clip)
                return fail(tr("Transform mode needs matching position and rotation channels."));
            move=true;
        }
        if(move && t->part(0)->animated)edit.position=t->part(0)->id;
        if(rotate && t->part(1)->animated)edit.orientation=t->part(1)->id;
        bool staticCone=false;
        SceneLight next;
        LensControl plain;
        if(zoom && light){
            // CameraHelper::ContinueRecording adds the same angular delta
            // to both cone axes, preserving the difference on a shaped beam.
            next=*lamp;
            for(int axis=1;axis<=2;++axis){
                const auto &param=lightParams[axis];
                LensControl lens;
                bool driven=lamp->driven&(axis==1?DriveHorizontal:DriveVertical);
                for(const auto &c:std::as_const(curves)){
                    if(c.shot!=s.shotId || (c.lightOwner.isEmpty()?c.setOwner:c.lightOwner)!=lightId)continue;
                    bool scaled=!c.coneField.isEmpty();
                    bool normalized=c.generated && c.attribute=="value" && !c.name.compare(param.name,Qt::CaseInsensitive);
                    if(!normalized && (scaled?c.coneField:c.attribute).compare(param.name,Qt::CaseInsensitive))continue;
                    driven=true;
                    if(!QtLensActive(c.b,s.frame))continue;
                    if(lens.valid || !c.b.write)return fail(tr("The light cone has conflicting or read-only channels."));
                    lens.layer=c.id;lens.valid=true;
                    if(scaled){
                        if(!lensScaleFor(c,lens.base,lens.scale))
                            return fail(tr("The light uses a custom %1 expression. Edit its input in the Animation Set Editor.").arg(param.name));
                    }else if(normalized){lens.base=param.low;lens.scale=param.high-param.low;}
                    lens.value=lens.base+lens.scale*c.sample(c.time(s.frame));
                }
                if(driven && !lens.valid)return fail(tr("No editable %1 channel is active for this light.").arg(param.name));
                float &value=axis==1?next.state.fov:next.state.vertical;
                float changed=(driven?lens.value:value)+edit.zoom;
                if(!(changed>0 && changed<180))return fail(tr("Both light cone angles must stay between 0 and 180 degrees."));
                if(driven)edit.lenses<<lens;
                else{value=changed;staticCone=true;}
            }
        }else if(zoom){
            auto lens=lensControl("fieldOfView",true);
            if(!lens.valid || s.edits.contains(lensKey("fov")))
                return fail(tr("Clear any FOV override and check the active camera lens channel before zooming."));
            if(lens.layer.isEmpty())plain=lens;
            else edit.lenses<<lens;
        }
        // Retail labels every viewport camera or looked-through light change
        // "Modify Camera": CUndoScopeGuard in BeginCameraManipulation_1a3080
        // (viewport_area_r5f.cpp:49), CModifyStaticCameraOperation
        // (modcam_ctor.cpp:42) and the animated CModifyCameraOperation (camctor.cpp:129).
        const QString title=tr("Modify Camera");
        const bool hasStatic=staticCone || plain.valid || (move && edit.position.isEmpty()) || (rotate && edit.orientation.isEmpty());
        const auto layers=edit.layers();
        const bool range=motion && !layers.isEmpty();
        if(Floating::active() && (hasStatic || !range))
            return fail(tr("Finish the floating modification layer before editing a static property."));
        int bounds[6],budget=2500000;
        if(range){
            if(!timeline->motionSelection(bounds) || !t->ref.local(t->ref.dag,before,edit.from))
                return fail(tr("Select a valid time range for the viewport edit."));
            if(!hasStatic){
                auto replay=[edit](const int *span,int &remaining){return edit.stamp(span,remaining,nullptr);};
                if(floatingPush(history,nextGesture(),title,layers,replay))return true;
            }
        }
        ViewMotion::Pending pending;
        if(range && !edit.stamp(bounds,budget,&pending))
            return fail(tr("Check the active channels, time range and field of view limits."));
        if(!range)for(const auto &lens:edit.lenses){
            auto c=curveFor(lens.layer);
            if(!c || !QtLensActive(c->b,s.frame))return fail(tr("The active field of view channel changed."));
            int tick=c->time(s.frame);
            auto keys=c->keys;keys[tick]=(lens.value+edit.zoom-lens.base)/lens.scale;
            auto mask=generatedTicks.value(lens.layer);mask.remove(tick);
            pending.emplace_back(new KeyEdit(c,keys,0,&mask));
        }
        history.beginMacro(title);
        bool ok=!plain.valid || setLens(plain,after.fov);
        if(ok)for(auto &command:pending)history.push(command.release());
        if(ok && staticCone)history.push(new LightChange(next));
        if(ok)for(int r=0;r<2;++r){
            if(!(r?rotate:move))continue;
            auto m=transforms[id].part(r);
            if(!range || !m->animated)putSample(history,m,local);
        }
        history.endMacro();
        if(!ok)return fail(tr("Check the active channels, time range and field of view limits."));
        return true;
    }
    void focusOnSelection(){
        if(!worldHandles.contains(tools3d.selected))return;
        HandleView view(QRect(0,0,1280,720),scenePose);
        float distance=HandleView::dot(worldHandles.value(tools3d.selected).pivot-view.eye,view.f);
        if(distance<=0){statusBar()->showMessage(tr("The selected control is behind the scene camera."),4000);return;}
        if(setLens(lensControl("focalDistance",true),distance))
            statusBar()->showMessage(tr("Focused %1 at %2 units").arg(s.camera).arg(distance,0,'f',2),3000);
        else statusBar()->showMessage(tr("No editable focal distance for the current scene camera."),4000);
    }
    void showCameraClipping(){
        pause();
        const auto nearLens=lensControl("znear",true),farLens=lensControl("zfar",true);
        auto editable=[](const LensControl &lens){
            return lens.valid && (!lens.layer.isEmpty() || originalOwner(lens.key.guid));
        };
        if(!editable(nearLens) || !editable(farLens)){
            statusBar()->showMessage(tr("Select a saved scene camera with editable clipping planes."),6000);
            return;
        }
        QDialog dialog(this);dialog.setWindowTitle(tr("Scene Camera Clipping"));
        QFormLayout form(&dialog);
        QLabel camera(s.camera);camera.setTextFormat(Qt::PlainText);form.addRow(tr("Camera"),&camera);
        QDoubleSpinBox nearPlane,farPlane;
        auto add=[&](const QString &label,QDoubleSpinBox &box,const LensControl &lens){
            box.setDecimals(4);box.setRange(1.,qMax(1000000.,double(lens.value)));
            box.setValue(lens.value);box.setSuffix(tr(" units"));
            form.addRow(label+(lens.layer.isEmpty()?QString():tr(" (key at frame %1)").arg(s.frame)),&box);
        };
        add(tr("Near plane"),nearPlane,nearLens);nearPlane.setSingleStep(.25);
        add(tr("Far plane"),farPlane,farLens);farPlane.setSingleStep(100);
        const double oldNear=nearPlane.value(),oldFar=farPlane.value();
        QLabel validation;validation.setWordWrap(true);form.addRow(&validation);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel|QDialogButtonBox::RestoreDefaults);
        form.addRow(&buttons);
        connect(buttons.button(QDialogButtonBox::RestoreDefaults),&QPushButton::clicked,&dialog,[&]{
            nearPlane.setValue(3);farPlane.setValue(16384.*std::sqrt(3.));
        });
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,[&]{
            if(float(farPlane.value())>float(nearPlane.value()))dialog.accept();
            else validation.setText(tr("The far plane must be farther away than the near plane."));
        });
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        if(!dialog.exec() || (nearPlane.value()==oldNear && farPlane.value()==oldFar))return;
        history.beginMacro(tr("Scene Camera Clipping"));
        bool ok=true;
        if(nearPlane.value()!=oldNear)ok=setLens(nearLens,float(nearPlane.value()));
        if(farPlane.value()!=oldFar)ok=setLens(farLens,float(farPlane.value())) && ok;
        history.endMacro();
        if(!ok)statusBar()->showMessage(tr("Some clipping settings could not be changed."),6000);
    }
    // CMovieDoc::SetSessionSetting (moviedoc.cpp:1681-1690) writes every
    // session render setting under CDisableUndoScopeGuard, so retail records
    // no undo step. The x64 modified flag follows the undo stack, so an
    // applied setting marks the document unsaved outside it (restoredUnsaved,
    // cleared by savedProject) and Save, autosave and the close prompt still
    // see it. key and before return the resolved field and its prior state
    // (type 0 when the field was created) for a dialog Cancel.
    bool setSessionField(int owner,const QByteArray &name,int type,const QString &text,FieldKey &key,FieldChange &before,bool markDirty=true){
        key={{},name,-1};before=FieldChange();
        if(owner==-1)return false;
        FieldChange next;
        if(fieldRead(owner,key,before)){
            next=before;
            if(!parseField(text,next) || !validField(key,next))return false;
            if(next.value==before.value)return true;
            if(!materialOwners.contains(key.guid) && !originalOwner(key.guid))return false;
            if(!applyField(key,next)){applyField(key,before);return false;}
        }else{
            key={{},name,-1};before=FieldChange();
            next.type=type;next.added=true;
            if(!checkNewField(owner,key,type) || !parseField(text,next) || !validField(key,next) || !applyField(key,next))return false;
        }
        // No undo push means no indexChanged, so refresh the Element Viewer
        // here (refreshMonitor) for previews and committed values alike.
        if(const char role=sessionSettingRole(owner))sessionSettingNames.insert(QByteArray(1,role)+name);
        if(markDirty)sessionSettingsChanged();
        refreshMonitor();
        return true;
    }
    void sessionSettingsChanged(){restoredUnsaved=true;dirty(false);markRecovery();}
    // Retail undo never touches session settings, but x64 structural undo,
    // redo and history jumps reload DMX snapshots taken before a later
    // setting change. Every setting written here is read back from the live
    // film just before such a reload (QtPendingSession) and re-applied once
    // it finishes (clipsReady), so the reload keeps the current values.
    // 'p' marks the progressive-refinement element, 'r' renderSettings.
    // Static: a reload deletes this Editor (releaseSessionViews) and the new
    // one's clipsReady restores them. A lone "u" entry carries the unsaved
    // marker (restoredUnsaved), which the new Editor otherwise starts without.
    static inline QSet<QByteArray> sessionSettingNames;
    static inline QList<QPair<QByteArray,QString>> carriedSessionSettings;
    // The tracked settings as last saved (savedProject), so a reload back to
    // the saved state is not marked modified. Cleared on a non-structural load.
    static inline QMap<QByteArray,QString> savedSessionSettings;
    static inline bool sessionSettingsSaved=false;
    QString sessionSettingText(const QByteArray &id)const{
        const int owner=id.at(0)=='p'?progressiveHandle:renderHandle;
        FieldKey key={{},id.mid(1),-1};FieldChange field;
        if(owner==-1 || !fieldRead(owner,key,field))return QString();
        return QString::number(field.type)+':'+fieldText(field);
    }
    void recordSavedSessionSettings(){
        savedSessionSettings.clear();sessionSettingsSaved=true;
        for(const auto &id:sessionSettingNames)savedSessionSettings.insert(id,sessionSettingText(id));
    }
    static char sessionSettingRole(int owner){
        return owner==-1?0:owner==progressiveHandle?'p':owner==renderHandle?'r':0;
    }
public:
    void captureSessionSettings(){
        carriedSessionSettings.clear();
        for(const auto &id:sessionSettingNames){
            const int owner=id.at(0)=='p'?progressiveHandle:renderHandle;
            FieldKey key={{},id.mid(1),-1};FieldChange field;
            if(owner!=-1 && fieldRead(owner,key,field))
                carriedSessionSettings.append(qMakePair(id,QString::number(field.type)+':'+fieldText(field)));
        }
        if(restoredUnsaved && !sessionSettingNames.isEmpty())carriedSessionSettings.append(qMakePair(QByteArray("u"),QString()));
    }
private:
    // Returns true when a carried value differed from the loaded snapshot.
    bool restoreSessionSettings(){
        bool changed=false;
        for(const auto &entry:carriedSessionSettings){
            const QByteArray &id=entry.first;
            if(id=="u"){if(!sessionSettingsSaved)changed=true;continue;}
            if(sessionSettingsSaved){
                auto saved=savedSessionSettings.constFind(id);
                if(saved==savedSessionSettings.cend() || *saved!=entry.second)changed=true;
            }
            const int owner=id.at(0)=='p'?progressiveHandle:renderHandle;
            const int split=entry.second.indexOf(':');
            const int type=entry.second.left(split).toInt();
            const QString text=entry.second.mid(split+1);
            FieldKey key={{},id.mid(1),-1};FieldChange current;
            if(owner==-1 || (fieldRead(owner,key,current) && fieldText(current)==text))continue;
            FieldChange before;
            if(setSessionField(owner,id.mid(1),type,text,key,before,false) && !sessionSettingsSaved)changed=true;
        }
        carriedSessionSettings.clear();
        return changed;
    }
    // Open Render Settings dialog; reopening raises it. A child of the
    // editor, so a session reload (which replaces the Editor) destroys it.
    QPointer<QDialog> refinementOpen;
    void showRefinement(){
        if(refinementOpen){refinementOpen->show();refinementOpen->raise();refinementOpen->activateWindow();return;}
        pause();
        // Ui_ProgressiveRefinementDialog (uidialogs.cpp). Every control applies
        // at once (updateProgressiveRefinementSettings), and Cancel restores.
        // Retail CQProgressiveRefinementDialog (progressive.cpp:69-70, uidialogs.cpp:766-775):
        // title-only frame with no close button, no size grip and a fixed-size layout.
        // r2x_qt.cpp:80-85 opens it with open(): window modal, so QtPump keeps
        // returning engine frames and playback continues behind it.
        auto dlg=new QDialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        dlg->setAttribute(Qt::WA_DeleteOnClose);refinementOpen=dlg;
        dlg->setWindowTitle(tr("Progressive Refinement Settings"));dlg->setSizeGripEnabled(false);
        auto form=new QVBoxLayout(dlg);form->setSizeConstraint(QLayout::SetFixedSize);
        struct State {
            QGroupBox *group,*ao;QCheckBox *dof,*motion,*aa,*overrideSpeed,*only;
            QComboBox *depthQuality,*blurQuality,*mode;
            QDoubleSpinBox *shutter,*sessionTone,*distance,*opening,*glow,*radius,*aoBias,*aoStrength,*aoRadius,*eyes,*plane;
            OcclusionTintButton *tint;
            LensControl focus,aperture,bloom,width,bias,strength,range,separation,parallax;
            QColor oldTint;FieldKey tintKey;bool canTint=false;int openFrame=0,openShot=-1;
            QMap<const LensControl*,double> lensApplied;
            double oldSpeed=0,oldTone=1,oldBias=0,oldStrength=0,oldRange=0,oldGlow=0,oldRadius=0,oldDistance=0,oldOpening=0,oldEyes=0,oldPlane=0;
            int oldMode=0;bool oldOnly=false;
            bool started=false,ok=true,applied=false,applying=false,refinementTouched=false;
            int appliedIndex=-1;
            QMap<QByteArray,QPair<FieldKey,FieldChange>> originals;
        };
        auto st=std::make_shared<State>();
        st->openFrame=s.frame;st->openShot=s.shotId;
        st->group=new QGroupBox(tr("Progressive Refinement"));st->group->setCheckable(true);
        auto settings=new QGridLayout(st->group);
        auto read=[](QByteArray name,double fallback=0.,int owner=progressiveHandle)->double{
            FieldKey key={{},name};FieldChange f;
            if(owner==-1 || !fieldRead(owner,key,f))return fallback;
            if(f.type==4)return f.value[0]?1.:0.;
            return fieldText(f).toDouble();
        };
        // The constructor 0x101df0 reads the settings at 0x100510 through
        // the IsSession*Enabled and SessionOverride*Quality getters, which
        // all require "on". A disabled session therefore opens unchecked.
        const bool on=read("on")!=0;
        st->group->setChecked(on);
        // The uic grid indents the rows with a 16 pixel spacer in column 0.
        settings->addItem(new QSpacerItem(16,68,QSizePolicy::Fixed,QSizePolicy::Minimum),0,0,3,1);
        st->dof=new QCheckBox(tr("Depth Of Field"));st->motion=new QCheckBox(tr("Motion Blur"));st->aa=new QCheckBox(tr("Subpixel Jitter AA"));
        st->depthQuality=new QComboBox;st->blurQuality=new QComboBox;
        auto quality=[&](int row,QCheckBox *enabled,QComboBox *box,QByteArray key,int levels){
            enabled->setChecked(on && read("use"+key)!=0);
            box->addItem(tr("Use Camera Settings"));
            for(int i=0;i<levels;++i)box->addItem(tr("%1 (override)").arg(8<<i));
            QByteArray prop="override"+key+"Quality";
            if(on && read(prop))box->setCurrentIndex(1+qBound(0,int(read(prop+"Value")),levels-1));
            connect(enabled,SIGNAL(toggled(bool)),box,SLOT(setEnabled(bool)));box->setEnabled(enabled->isChecked());
            settings->addWidget(enabled,row,1);settings->addWidget(new QLabel(tr("# Samples")),row,2);settings->addWidget(box,row,3);
        };
        quality(0,st->dof,st->depthQuality,"DepthOfField",8);
        quality(1,st->motion,st->blurQuality,"MotionBlur",6);
        settings->setColumnStretch(3,1);
        st->overrideSpeed=new QCheckBox(tr("Override shutter speed"));auto shutter=st->shutter=new QDoubleSpinBox;
        st->overrideSpeed->setChecked(read("overrideShutterSpeed")!=0);
        shutter->setDecimals(6);shutter->setRange(0,100);shutter->setSuffix(tr(" s"));shutter->setSingleStep(.001);
        // SessionOverrideShutterSpeedValue defaults to half a frame.
        shutter->setValue(read("overrideShutterSpeedValue",.5/(s.fps>0?s.fps:24)));
        st->oldSpeed=shutter->value();
        connect(st->overrideSpeed,SIGNAL(toggled(bool)),shutter,SLOT(setEnabled(bool)));shutter->setEnabled(st->overrideSpeed->isChecked());
        // Retail lists antialiasing after the sample rows. The shutter
        // override is an x64 addition, so it follows the retail controls.
        st->aa->setChecked(on && read("useAntialiasing")!=0);settings->addWidget(st->aa,2,1,1,3);
        settings->addWidget(st->overrideSpeed,3,1);settings->addWidget(shutter,3,2,1,2);
        st->group->setEnabled(progressiveHandle!=-1);form->addWidget(st->group);
        st->ao=new QGroupBox(tr("Ambient Occlusion"));st->ao->setCheckable(true);
        auto effects=new QGridLayout(st->ao);
        effects->addItem(new QSpacerItem(16,38,QSizePolicy::Fixed,QSizePolicy::Minimum),0,0,2,1);
        auto modeLabel=new QLabel(tr("Ambient Occlusion Mode:"));modeLabel->setMinimumWidth(164);
        st->mode=new QComboBox;st->mode->addItems(QStringList()<<tr("AO Only")<<tr("Outline Only")<<tr("AO & Outline"));
        st->oldMode=int(read("ambientOcclusionMode",1,renderHandle));
        st->mode->setCurrentIndex(qBound(0,st->oldMode-1,2));st->ao->setChecked(st->oldMode!=0);
        st->only=new QCheckBox(tr("Show Ambient Occlusion"));st->oldOnly=read("showAmbientOcclusion",0,renderHandle)!=0;
        st->only->setChecked(st->oldOnly);
        effects->addWidget(modeLabel,0,1);effects->addWidget(st->mode,0,2);effects->addWidget(st->only,1,2);
        effects->setColumnStretch(2,1);
        // Retail uidialogs.cpp:825-857 never disables this group; float HDR is
        // only a render-time test (moviedoc.cpp:14190), so the values stay
        // editable and saved without --hdr 3.
        st->ao->setEnabled(renderHandle!=-1);form->addWidget(st->ao);
        // x64 additions follow the two retail groups.
        auto exposure=new QFormLayout;
        auto sessionTone=st->sessionTone=new QDoubleSpinBox;
        double sessionValue=read("toneMapScale",1,renderHandle);
        sessionTone->setDecimals(5);sessionTone->setSingleStep(.05);
        sessionTone->setRange(0,qMax(1000.,sessionValue));sessionTone->setValue(sessionValue);
        sessionTone->setEnabled(renderHandle!=-1);
        sessionTone->setToolTip(tr("Multiplies each camera's tone map scale for the whole session. A value of 1 preserves the camera setting."));
        st->oldTone=sessionTone->value();
        exposure->addRow(tr("Session tone map scale"),sessionTone);form->addLayout(exposure);
        auto camera=new QGroupBox(tr("Scene camera   %1").arg(s.camera));auto lenses=new QFormLayout(camera);
        st->focus=lensControl("focalDistance",true);st->aperture=lensControl("aperture",true);
        st->bloom=lensControl("bloomScale",true);st->width=lensControl("bloomWidth",true);
        st->bias=lensControl("SSAOBias",true);st->strength=lensControl("SSAOStrength",true);st->range=lensControl("SSAORadius",true);
        st->separation=lensControl("eyeSeparation",true);st->parallax=lensControl("zeroParallaxDistance",true);
        auto addLens=[&](QString title,QDoubleSpinBox *&box,const LensControl &lens,double limit,double step){
            box=new QDoubleSpinBox;
            box->setDecimals(step<.001?6:4);box->setRange(0,qMax(limit,double(lens.value)));box->setSingleStep(step);
            box->setValue(lens.value);box->setEnabled(lens.valid);
            lenses->addRow(title+(lens.layer.isEmpty()?QString():tr("  (key at frame %1)").arg(s.frame)),box);
        };
        addLens(tr("Focal distance"),st->distance,st->focus,1000000,1);
        addLens(tr("Aperture"),st->opening,st->aperture,128,.1);
        addLens(tr("Eye separation"),st->eyes,st->separation,1000000,.05);
        addLens(tr("Zero-parallax distance"),st->plane,st->parallax,1000000,1);
        st->eyes->setSuffix(tr(" units"));st->plane->setSuffix(tr(" units"));st->plane->setMinimum(.0001);
        st->eyes->setToolTip(tr("Distance between the stereo eyes. Set to zero for identical views."));
        st->plane->setToolTip(tr("Distance from the camera where the left and right images align."));
        addLens(tr("Bloom scale"),st->glow,st->bloom,10,.01);
        addLens(tr("Bloom width"),st->radius,st->width,128,.5);
        addLens(tr("Occlusion bias"),st->aoBias,st->bias,1,.0001);
        addLens(tr("Occlusion strength"),st->aoStrength,st->strength,20,.05);
        addLens(tr("Occlusion radius"),st->aoRadius,st->range,1000,1);
        st->tintKey={{},"SSAOTint"};FieldChange tintField;
        auto tint=st->tint=new OcclusionTintButton;
        st->canTint=inspectCamera!=-1 && fieldRead(inspectCamera,st->tintKey,tintField)
                     && tintField.type==8 && originalOwner(st->tintKey.guid);
        if(st->canTint){
            const auto *v=reinterpret_cast<const unsigned char*>(tintField.value.constData());
            tint->display(QColor(v[0],v[1],v[2],v[3]));
        }else tint->setText(tr("Unavailable"));
        st->oldTint=tint->value;
        tint->setEnabled(st->canTint);
        tint->setToolTip(tr("Tints occluded areas on Phong materials. The isolated occlusion layer stays grayscale."));
        lenses->addRow(tr("Occlusion tint"),tint);
        if(!gpuResolve){st->glow->setEnabled(false);st->radius->setEnabled(false);}
        st->oldBias=st->aoBias->value();st->oldStrength=st->aoStrength->value();st->oldRange=st->aoRadius->value();
        st->oldGlow=st->glow->value();st->oldRadius=st->radius->value();
        st->oldDistance=st->distance->value();st->oldOpening=st->opening->value();
        st->oldEyes=st->eyes->value();st->oldPlane=st->plane->value();
        form->addWidget(camera);
        auto help=new QLabel(progressiveHandle!=-1?
            tr("Refinement runs when the scene camera is paused and during movie export. Higher sample counts take longer."):
            tr("This session has no progressive refinement settings."));
        if(!gpuResolve)help->setText(tr("CPU rendering is active. Bloom and occlusion are unavailable."));
        else if(!occlusionSupported)help->setText(tr("Ambient occlusion settings are saved with the session, but the viewport and export draw them only with floating-point HDR (start the Qt editor with --hdr 3)."));
        help->setWordWrap(true);help->setMinimumWidth(381);form->addWidget(help);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        connect(buttons,SIGNAL(accepted()),dlg,SLOT(accept()));
        connect(buttons,SIGNAL(rejected()),dlg,SLOT(reject()));form->addWidget(buttons);
        // Session settings apply at once with no undo step, as retail
        // ApplySettings_1005a0 (progressive.cpp:23-40) writes them through
        // SetSessionSetting; Cancel restores the opening values like
        // done(Rejected). The x64 scene camera rows are element edits and
        // keep one "Render Settings" undo step that each change replaces.
        // The lambdas hold only this (which owns the dialog) and the shared
        // state, never stack locals, since the dialog outlives this call.
        auto revert=[this,st]{
            if(st->applied && history.index()==st->appliedIndex && history.canUndo())history.undo();
            st->applied=false;
            for(auto it=st->originals.constBegin();it!=st->originals.constEnd();++it)applyField(it->first,it->second);
            st->originals.clear();
        };
        auto apply=[this,st,read,revert]{
        auto begin=[&](){if(!st->started){history.beginMacro(tr("Render Settings"));st->started=true;}};
        auto write=[&](QByteArray name,int type,double value,int owner=progressiveHandle,double fallback=0.){
            if(owner==-1 || value==read(name,fallback,owner))return;
            FieldKey key={{},name};FieldChange f;
            if(fieldRead(owner,key,f))type=f.type;
            QString text=type==4?(value?"true":"false"):QString::number(value,'g',9);
            FieldChange before;
            st->ok=setSessionField(owner,name,type,text,key,before,false) && st->ok;
            const QByteArray slot=QByteArray::number(owner)+':'+name;
            if(!key.guid.isEmpty() && !st->originals.contains(slot))st->originals.insert(slot,qMakePair(key,before));
        };
        auto change=[&](QByteArray key,const QCheckBox *enabled,const QComboBox *box){
            write("use"+key,4,enabled->isChecked());
            QByteArray prop="override"+key+"Quality";int choice=box->currentIndex();
            write(prop,4,choice>0);
            if(choice>0)write(prop+"Value",2,choice-1);
        };
        // Playback continues behind the dialog, so a keyed lens row always
        // keys the frame named in its label. After a shot change the rows
        // still name the opening shot's camera: new values are refused,
        // but values already applied are re-applied rather than dropped.
        auto lens=[&](const LensControl &control,double value){
            // Refuse before opening the macro, so a refused edit adds no undo step.
            if(s.shotId!=st->openShot && !(st->lensApplied.contains(&control) && st->lensApplied.value(&control)==value)){st->ok=false;return;}
            begin();
            const bool done=setLens(control,float(value),st->openFrame);
            if(done)st->lensApplied.insert(&control,value);
            st->ok=done && st->ok;
        };
        if(st->applying)return;
        st->applying=true;
        revert();
        st->started=false;st->ok=true;
        // The gated initial state differs from the stored flags while
        // refinement is off, so they are written only after a retail
        // control changes (updateProgressiveRefinementSettings 0x1007d0).
        if(st->refinementTouched){
            write("on",4,st->group->isChecked());
            change("DepthOfField",st->dof,st->depthQuality);change("MotionBlur",st->motion,st->blurQuality);
            write("useAntialiasing",4,st->aa->isChecked());
        }
        write("overrideShutterSpeed",4,st->overrideSpeed->isChecked());
        if(st->shutter->value()!=st->oldSpeed || (st->overrideSpeed->isChecked() && read("overrideShutterSpeedValue",-1)<0))
            write("overrideShutterSpeedValue",3,st->shutter->value());
        if(st->sessionTone->value()!=st->oldTone)write("toneMapScale",3,st->sessionTone->value(),renderHandle,1);
        if(st->canTint && st->tint->value!=st->oldTint){
            begin();
            const auto color=st->tint->value;
            st->ok=submitField(st->tintKey,QString("%1 %2 %3 %4").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha())) && st->ok;
        }
        if(st->ao->isEnabled()){
            int nextMode=st->ao->isChecked()?st->mode->currentIndex()+1:0;
            if(nextMode!=st->oldMode)write("ambientOcclusionMode",2,nextMode,renderHandle,1);
            bool nextOnly=st->ao->isChecked() && st->only->isChecked();
            if(st->only->isChecked()!=st->oldOnly || nextMode!=st->oldMode)write("showAmbientOcclusion",2,nextOnly,renderHandle);
        }
        if(st->aoBias->value()!=st->oldBias)lens(st->bias,st->aoBias->value());
        if(st->aoStrength->value()!=st->oldStrength)lens(st->strength,st->aoStrength->value());
        if(st->aoRadius->value()!=st->oldRange)lens(st->range,st->aoRadius->value());
        if(st->distance->value()!=st->oldDistance)lens(st->focus,st->distance->value());
        if(st->opening->value()!=st->oldOpening)lens(st->aperture,st->opening->value());
        if(st->eyes->value()!=st->oldEyes)lens(st->separation,st->eyes->value());
        if(st->plane->value()!=st->oldPlane)lens(st->parallax,st->plane->value());
        if(st->glow->value()!=st->oldGlow)lens(st->bloom,st->glow->value());
        if(st->radius->value()!=st->oldRadius)lens(st->width,st->radius->value());
        if(st->started){
            history.endMacro();
            // A macro whose edits were all refused holds no commands: drop it so a
            // refused change adds no undo step and leaves the modified flag alone
            // (Qt 6 deletes an obsolete command on undo).
            auto top=const_cast<QUndoCommand*>(history.command(history.index()-1));
            if(top && !top->childCount()){top->setObsolete(true);history.undo();}
            else{st->applied=true;st->appliedIndex=history.index();}
        }
        st->started=false;st->applying=false;
        ++s.revision;
        };
        auto refinementChanged=[st,apply]{st->refinementTouched=true;apply();};
        for(auto box:{st->dof,st->motion,st->aa})connect(box,&QCheckBox::toggled,dlg,refinementChanged);
        for(auto box:{st->overrideSpeed,st->only})connect(box,&QCheckBox::toggled,dlg,apply);
        connect(st->group,&QGroupBox::toggled,dlg,refinementChanged);
        connect(st->ao,&QGroupBox::toggled,dlg,apply);
        for(auto box:{st->depthQuality,st->blurQuality})connect(box,&QComboBox::currentIndexChanged,dlg,refinementChanged);
        connect(st->mode,&QComboBox::currentIndexChanged,dlg,apply);
        for(auto field:{st->shutter,st->sessionTone,st->distance,st->opening,st->glow,st->radius,st->aoBias,st->aoStrength,st->aoRadius,st->eyes,st->plane}){
            field->setKeyboardTracking(false);
            connect(field,&QDoubleSpinBox::valueChanged,dlg,apply);
        }
        connect(st->tint,&QPushButton::clicked,dlg,apply);
        // finished is emitted by accept()/reject() (OK, Cancel, Escape) only;
        // destroying the dialog with the Editor on a session reload skips it.
        connect(dlg,&QDialog::finished,this,[this,st,apply,revert](int result){
            if(result!=QDialog::Accepted){revert();refreshMonitor();return;}
            apply();
            if(!st->originals.isEmpty())sessionSettingsChanged();
            if(!st->ok)statusBar()->showMessage(tr("Some render settings could not be changed."),6000);
        });
        dlg->open();
    }
