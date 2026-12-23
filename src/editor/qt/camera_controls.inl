    void cameraList(QMenu *menu){
        if(!menu)return;
        pause();menu->clear();
        // OnAboutToShowCameraMenu 0x1b1fc0 lists New Camera first. CreateNewCamera
        // 0x1b0480 copies the scene camera at its transform without a name prompt.
        auto create=menu->addAction(tr("New Camera"),this,SLOT(newCamera()));
        create->setProperty("secondary",menu->property("secondary"));create->setProperty("atScene",true);menu->addSeparator();
        const auto group=cameraGroups.value(s.uid(s.shotId));
        for(const auto &c:group.cameras){
            auto label=hierarchy.nodes.value(c.id).label;
            if(label.isEmpty())label=c.name;
            auto act=menu->addAction(icon("camera_item"),label.replace("&","&&"),this,SLOT(switchShotCamera()));
            act->setCheckable(true);act->setChecked(c.id==group.selected);act->setData(c.id);
            act->setProperty("secondary",menu->property("secondary"));
        }
    }
    void createCamera(Viewport *view,bool atHead=false){
        pause();
        auto group=cameraGroups.constFind(s.uid(s.shotId));
        if(group==cameraGroups.constEnd())return;
        const bool firstCamera=group->selected.isEmpty() && !view->available();
        if(firstCamera){
            if(s.shot=="slug" || movie || take || inGame || scriptRunning || openRequested || shown!=s.frame)return;
        }else if(!view->available())return;
        QSet<QString> used;
        for(const auto &c:group->cameras)used<<c.name.toLower();
        int n=1;
        while(used.contains(QString("camera%1").arg(n)))++n;
        ShotCamera c;
        c.name=atHead?QString("camera%1").arg(n):QInputDialog::getText(this,tr("New Camera"),tr("Create a shot camera from this view"),QLineEdit::Normal,
            QString("camera%1").arg(n)).trimmed();
        if(c.name.isEmpty())return;
        if(used.contains(c.name.toLower()) || c.name.size()>128 || c.name.contains(QChar(0))){
            QMessageBox::warning(this,tr("New Camera"),tr("Choose a unique camera name up to 128 characters."));return;
        }
        c.id=QUuid::createUuid().toRfc4122().toHex();c.added=true;
        // CopyCurrentCameraIntoShot uses the identity pose in the absence of a player.
        // CreateNewCamera (viewport_editor_r5.cpp:254-296) copies GetCamera_Slot2, which
        // is the projected light while looking through one: its transform and FOVx only.
        const bool fromLight=atHead && !firstCamera && !view->lightId.isEmpty();
        // On the Work Camera GetCamera_Slot2 (GetCamera_Soft) is the work camera,
        // a DMFILEID_INVALID element: the same fresh-camera branch takes its
        // transform and FOVx only, so the new camera lands at the framed view.
        const bool fromWork=atHead && !firstCamera && !fromLight && view->useWork && hasWork;
        c.pose=firstCamera?CameraPose{0,0,0,0,0,0,30,72}:(fromLight || fromWork)?view->currentPose():atHead?sceneCameraPose():view->currentPose();
        if(atHead && !fromLight && !fromWork && group->host.sampleOptics && group->host.sampleOptics(group->host.shot,c.optics)){
            c.optics.extra[0]=s.get(lensKey("tone"),c.optics.extra[0]);
            if(!validOptics(c.optics)){
                QMessageBox::warning(this,tr("Create Camera"),tr("Check the current camera's clipping planes, shutter and lens values."));return;
            }
        }
        // The light branch creates a fresh CDmeCamera, which keeps the
        // constructor focalDistance of 72 (dmecamera.cpp:39); so does a pose without a focus.
        if(fromLight || fromWork || !(c.pose.focus>0))c.pose.focus=72;
        if(!group->host.local(group->host.shot,c.pose) || !validCamera(c.pose)){
            QMessageBox::warning(this,tr("New Camera"),tr("Cannot place a camera in this scene."));return;
        }
        auto edit=new CameraEdit(c,true);
        // CreateNewCamera 0x1b0480 opens the undo scope "Create New Camera".
        if(atHead && !firstCamera)edit->setText(tr("Create New Camera"));
        history.push(edit);
        if(cameraGroups.value(s.uid(s.shotId)).selected!=c.id){
            QMessageBox::warning(this,tr("New Camera"),tr("Cannot add this camera."));return;
        }
        // CreateNewCamera 0x1b0480 leaves the work camera (SetUseWorkCamera 0x1a74e0(false)).
        view->showScene();
        statusBar()->showMessage(tr("Created %1. Select its transform or lens controls to animate it.").arg(c.name),7500);
    }
    // ASE Add > Create Animation Set for New Camera: retail CreateAnimationSetAndCamera
    // (animationseteditor.cpp:2127-2164). No prompt; cameraN starts one past the
    // current camera's "camera" suffix and is pushed past the Cameras group children
    // and the clip's animation set names (GenerateUniqueNameIndex). The camera takes
    // the shot camera's absolute transform and FOVx only, so every other lens value
    // keeps the CDmeCamera default (focalDistance 72), and the scene camera is unchanged.
    void createCameraAnimationSet(){
        pause();
        const auto shot=s.uid(s.shotId);
        auto group=cameraGroups.constFind(shot);
        if(group==cameraGroups.constEnd())return;
        if(s.shot=="slug" || movie || take || inGame || scriptRunning || openRequested || shown!=s.frame)return;
        const auto current=group->cameras.constFind(group->selected);
        const bool hasCurrent=!group->selected.isEmpty() && current!=group->cameras.constEnd();
        if(hasCurrent && !viewport->available())return;
        int index=1;
        if(hasCurrent && current->name.startsWith("camera",Qt::CaseInsensitive))
            index=SceneTree::leadingNumber(current->name.mid(6))+1;
        QStringList names;
        for(const auto &node:hierarchy.nodes)if(node.set!=-1)names<<node.label;
        for(const auto &c:group->cameras){
            const auto parent=hierarchy.nodes.value(c.id).parent;
            const auto folder=hierarchy.nodes.value(parent);
            if(c.added || (!parent.isEmpty() && folder.folder && folder.label=="Cameras" && folder.parent==hierarchy.root))
                names<<c.name;
        }
        ShotCamera c;
        c.name=QString("camera%1").arg(SceneTree::uniqueNameIndex("camera",names,index));
        c.id=QUuid::createUuid().toRfc4122().toHex();c.added=true;
        c.pose=CameraPose{0,0,0,0,0,0,30,72};
        if(hasCurrent){
            const auto pose=sceneCameraPose();
            c.pose=CameraPose{pose.x,pose.y,pose.z,pose.pitch,pose.yaw,pose.roll,pose.fov,72};
        }
        if(!group->host.shot || !group->host.local(group->host.shot,c.pose) || !validCamera(c.pose)){
            QMessageBox::warning(this,tr("New Camera"),tr("Cannot place a camera in this scene."));return;
        }
        auto edit=new CameraEdit(c,true,false);
        edit->setText(QStringLiteral("CreateAnimationSetAndCamera"));
        filter->clear();showSets();
        history.push(edit);
        if(!cameraGroups.value(shot).cameras.contains(c.id)){
            QMessageBox::warning(this,tr("New Camera"),tr("Cannot add this camera."));return;
        }
        statusBar()->showMessage(tr("Created %1. Select its transform or lens controls to animate it.").arg(c.name),7500);
    }
    void viewObjectIn(Viewport *panel,QString id){
        if(!panel || !panel->available() || movie || openRequested || shown!=s.frame)return;
        pause();
        auto shot=s.uid(s.shotId);
        auto &group=cameraGroups[shot];
        if(group.cameras.contains(id)){
            if(group.selected!=id)history.push(new CameraEdit(group.cameras.value(id),false));
            panel->showScene();
        }else if(lights.contains(id) && lights.value(id).shot==shot){
            panel->lookThrough(id);
            if(panel->lightId.isEmpty())statusBar()->showMessage(tr("This light has no usable view."),4000);
        }
    }
    void lightViewList(QMenu *menu){
        if(!menu)return;
        menu->clear();pause();
        auto panel=menu->property("secondary").toBool()?secondary:viewport;
        for(const auto &l:lights)if(l.shot==s.uid(s.shotId)){
            QString label=hierarchy.nodes.value(l.id).label;
            auto act=menu->addAction(icon("light_item"),QString(label.isEmpty()?l.name:label).replace("&","&&"),this,SLOT(switchShotCamera()));
            act->setData(l.id);act->setProperty("secondary",panel==secondary);
            act->setCheckable(true);act->setChecked(l.id==panel->lightId);
        }
        if(menu->actions().isEmpty())menu->addAction(tr("No lights in this shot"))->setEnabled(false);
    }
    // Camera menu in OnAboutToShowCameraMenu 0x1b1fc0 order: Switch, Copy |
    // Change Scene Camera | Animation Set | Show Camera in Element Viewer, Auto Aim.
    // The x64 lens, light, lock, direct edit and guide entries keep their neighbours.
    void buildCameraMenu(Viewport *panel){
        auto menu=panel->camera->menu();
        const bool second=panel==secondary;
        menu->addSeparator();
        connect(panel,SIGNAL(viewObject(QString)),this,SLOT(dropViewObject(QString)));
        // viewportarea.cpp:830 drops with SetCurrentMovie(pClip,true): ask before changing maps.
        connect(panel,&Viewport::sequenceDropped,this,[this](QString id){requestSequence(id,true);},Qt::QueuedConnection);
        auto cameras=menu->addMenu(tr("Change Scene Camera"));
        cameras->setProperty("secondary",second);
        connect(cameras,SIGNAL(aboutToShow()),this,SLOT(fillCameras()));
        auto lightViews=menu->addMenu(tr("Look Through Light"));
        lightViews->setProperty("secondary",second);
        connect(lightViews,SIGNAL(aboutToShow()),this,SLOT(fillLightViews()));
        panel->createFirstCamera=[this,panel]{createCamera(panel,true);};
        // x64: the prompted camera from the current view stays beside the retail list.
        auto newCameraAction=menu->addAction(tr("New Camera from View..."),this,SLOT(newCamera()));
        newCameraAction->setProperty("secondary",second);
        viewHint(newCameraAction,NewViewCamera);
        menu->addSeparator();
        auto select=menu->addAction(tr("Select Animation Set"),this,SLOT(selectViewSet()));
        select->setObjectName("viewSet");select->setProperty("secondary",second);
        menu->addSeparator();
        auto inspect=menu->addAction(tr("Show Camera in Element Viewer"),this,SLOT(inspectViewCamera()));
        inspect->setObjectName("inspectView");inspect->setProperty("secondary",second);
        menu->addAction(panel->aimAction);
        menu->addAction(releaseWork);menu->addAction(panel->directEdit);
        menu->addSeparator();
        menu->addAction(panel->thirdsAction);menu->addAction(panel->safeAction);
        menu->setProperty("secondary",second);
        connect(menu,SIGNAL(aboutToShow()),this,SLOT(viewCameraMenu()));
    }
    QString viewTargetId(Viewport *panel)const{
        if(panel->useWork)return {};
        if(!panel->lightId.isEmpty())return panel->lightId;
        return cameraGroups.value(s.uid(s.shotId)).selected;
    }
    void cameraActions(QMenu *menu){
        if(!menu)return;
        auto panel=menu->property("secondary").toBool()?secondary:viewport;
        auto id=viewTargetId(panel);
        auto inspect=menu->findChild<QAction*>("inspectView");
        if(inspect){
            inspect->setEnabled(!id.isEmpty());
            inspect->setText(viewport->viewKeys.caption(InspectView,lights.contains(id)?tr("Show Light in Element Viewer"):tr("Show Camera in Element Viewer")));
        }
        auto entry=menu->findChild<QAction*>("viewSet");
        if(entry){
            // 0x1b1fc0 hides the animation set entry on the work camera.
            entry->setVisible(!panel->useWork);
            entry->setEnabled(!id.isEmpty() && hierarchy.nodes.contains(id));
            bool create=hierarchy.nodes.value(id).set==-1 && cameraGroups.value(s.uid(s.shotId)).cameras.contains(id);
            entry->setText(create?viewport->viewKeys.caption(MakeViewSet,tr("Create Animation Set")):tr("Select Animation Set"));
        }
        if(menu->actions().contains(progressiveAction)){
            auto pr=progressiveAction;
            pr->blockSignals(true);
            pr->setChecked(progressiveRefinementOn());
            pr->setEnabled(progressiveHandle!=-1);
            pr->blockSignals(false);
        }
    }
    // OnCameraAnimationSet (viewport_editor_r5.cpp:221-251) creates the set under
    // "Create Animation Set" if needed, then roots the Element Viewer on it
    // (MakeRootInElementViewer 0x9a8f0, ShowElement 0x9a710). x64 also keeps
    // selecting the Animation Set Editor row.
    void activateViewSet(Viewport *panel){
        auto id=viewTargetId(panel);
        if(id.isEmpty())return;
        if(cameraGroups.value(s.uid(s.shotId)).cameras.contains(id) && hierarchy.nodes.value(id).set==-1){
            // The new set exists only after the structural reload replaces this window.
            if(attachCameraSet(id,tr("Create Animation Set")))revealViewSetAfterReload(id,300);
            return;
        }
        if(auto item=sceneRows.value(id)){
            filter->clear();showSets();sets->setCurrentItem(item);sets->scrollToItem(item);sets->setFocus();
        }
        revealViewSet(id);
    }
    bool revealViewSet(const QString &id){
        if(!inspectRead || id.isEmpty())return false;
        QStringList keys;
        if(auto row=sceneRows.value(id)){
            const auto set=row->data(0,SceneTree::SetElementRole).toString();
            if(!set.isEmpty())keys<<set;
        }
        keys<<id;
        for(const auto &key:keys){
            const auto guid=QByteArray::fromHex(key.toLatin1());
            if(guid.size()!=16)continue;
            QVector<ElementPlace> places;
            QtAnimationSetElements(s.shotId,guid.constData(),collectParent,&places);
            for(const auto &place:places)
                if(place.field=="AnimationSet"){navigateElement(place);return true;}
        }
        return false;
    }
    // Poll the replacement editor until the reloaded session shows the camera's set.
    static void revealViewSetAfterReload(QString id,int tries){
        QTimer::singleShot(100,qApp,[id,tries]{
            Editor *editor=nullptr;
            for(auto top:QApplication::topLevelWidgets()){
                editor=qobject_cast<Editor*>(top);
                if(!editor)editor=top->findChild<Editor*>();
                if(editor)break;
            }
            const bool ready=editor && !editor->openRequested && editor->sceneRows.contains(id) &&
                editor->hierarchy.nodes.value(id).set!=-1;
            // inspectRead or the set's places may lag the rows: keep polling until shown.
            if(ready && editor->revealViewSet(id))return;
            if(tries>0)revealViewSetAfterReload(id,tries-1);
        });
    }
    bool attachCameraSet(QString id,QString label=QString()){
        pause();
        if(movie || openRequested || shown!=s.frame)return false;
        auto shot=s.uid(s.shotId);
        if(!cameraGroups.value(shot).cameras.contains(id))return false;
        QByteArray before,after;
        int count=0;
        QMap<int,int> copies;
        auto error=renderBase(after,nullptr,copies);
        if(error.isEmpty()){
            before=after;
            error=SessionFile::encodeOverrides(before,count,copies);
        }
        if(error.isEmpty())error=createCameraSetData(after,shot,id);
        if(error.isEmpty())error=SessionFile::encodeOverrides(after,count,copies);
        if(error.isEmpty()){
            ClipHistory::Change step;
            step.label=label.isEmpty()?tr("Create Animation Set for Camera"):label;
            step.from.frame=s.frame;step.from.object=step.to.object=id;
            step.from.selection=step.to.selection=shot;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            error=finishStructure(step,before,after,s.frame);
        }
        if(!error.isEmpty()){QMessageBox::warning(this,tr("Camera"),error);return false;}
        return true;
    }
