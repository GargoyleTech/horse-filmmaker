    QList<HandleButton*> handles;
    QList<ViewHeader*> viewHeaders;
    void setTimeDisplay(int mode){
        TimeDisplay::globalMode=mode;
        settings.setValue("TimeDisplayMode/Global",mode);
        for(auto header:viewHeaders)header->resetMode(mode);
        timeline->resetRulers(mode);viewport->update();secondary->update();
        if(browser)browser->refreshTimes();
        if(shotExportTable){
            QSignalBlocker block(shotExportTable.data());
            for(int i=0;i<shotExportTable->rowCount();++i)
                for(int j=5;j<=9;++j){
                    auto cell=shotExportTable->item(i,j);
                    if(cell)cell->setText(formatShotTime(cell->data(Qt::UserRole).toLongLong(),s.fps));
                }
        }
    }
    // CreateTabbedToolButton 0x69cca0 (toolbutton.cpp): the _activated art is the On
    // state, which CQTabbedStyle requests while a button is sunken or checked.
    // hover=false for checkable toggles, so hovering an off toggle keeps its off art.
    static QIcon pressedIcon(const QString &key,bool hover=true){
        // pause() swaps the play art often: build each icon once per application.
        // QtStop deletes the QApplication and QtStart may make another: drop icons
        // built under the old one rather than reuse its pixmaps.
        static auto *cache=new QHash<QString,QIcon>;
        static QPointer<QCoreApplication> owner;
        if(owner!=QCoreApplication::instance()){cache->clear();owner=QCoreApplication::instance();}
        const QString id=hover?key:key+"\n";
        auto hit=cache->constFind(id);
        if(hit!=cache->constEnd())return hit.value();
        const QString base="tools:images/sfm/icon_"+key;
        QIcon &img=(*cache)[id];
        img.addFile(base+".png",QSize(),QIcon::Normal,QIcon::Off);
        img.addFile(base+"_activated.png",QSize(),QIcon::Normal,QIcon::On);
        img.addFile(base+".png",QSize(),QIcon::Selected,QIcon::Off);
        img.addFile(base+"_activated.png",QSize(),QIcon::Selected,QIcon::On);
        if(hover)img.addFile(base+"_activated.png",QSize(),QIcon::Active,QIcon::Off);
        return img;
    }
    QList<ViewFooter*> viewFooters;
    QAction *allControls,*autoAim,*stereoFlip,*progressiveAction,*shotIdAction,*frustumAction,*focalPlaneAction;
    QAction *lightingAction=nullptr;
    void addViewportDisplayMenu(QMenu *menu,Viewport *panel){
        menu->addAction(lightingAction);
        auto display=menu->addMenu(tr("Display"));
        display->addAction(focalPlaneAction);
        display->addAction(frustumAction);
        display->addAction(viewTargetsAction);
        display->addAction(shotIdAction);
        display->addAction(panel->labelsAction);
        display->addAction(panel->thirdsAction);
        display->addAction(panel->safeAction);
        // x64: replaces Allow Pixel Zoom (retail 0x1a1995). Images now have
        // the viewport's own resolution, so there is nothing to enlarge.
        display->addAction(panel->cropAction);
        display->addSeparator();
        display->addAction(reverseEffectsAction);
        display->addAction(stereoFlip);
    }
    // ShowViewportMenu 0x1ac960 separates the Game submenu from the draw menus.
    void addGameMenu(QMenu *menu,Viewport *panel,bool separateGame=false){
        auto group=[&](QString title,const char *attribute,int fallback){
            auto choices=menu->addMenu(title);
            choices->setProperty("maskAttribute",QByteArray(attribute));choices->setProperty("defaultMask",fallback);
            connect(choices,SIGNAL(aboutToShow()),this,SLOT(refreshDrawMask()));
            return choices;
        };
        auto option=[&](QMenu *choices,QString label,int bit){
            auto action=choices->addAction(label);
            action->setCheckable(true);action->setData(bit);
            connect(action,SIGNAL(triggered(bool)),this,SLOT(toggleDrawMask(bool)));
        };
        auto entities=group(tr("Draw Game Entities"),"drawGameRenderablesMask",0xd8);
        option(entities,tr("Players"),1);option(entities,tr("NPCs"),2);
        option(entities,tr("World Static Props"),128);option(entities,tr("World Brush Models"),64);
        option(entities,tr("Ropes"),8);option(entities,tr("Beams"),16);
        option(entities,tr("Particles"),32);option(entities,tr("Other Entities"),4);
        auto objects=group(tr("Draw Tool Objects"),"drawToolRenderablesMask",15);
        option(objects,tr("Models"),1);option(objects,tr("Effects"),2);
        option(objects,tr("Particles"),4);option(objects,tr("Lights"),8);
        if(separateGame)menu->addSeparator();
        auto game=menu->addMenu(tr("Game"));
        game->addAction(gameMode);
        game->addAction(drawInGame);
        auto teleport=game->addAction(tr("Teleport Player To Camera"),this,SLOT(teleportPlayer()));
        teleport->setProperty("secondary",panel==secondary);
        game->addAction(teleportFov);
        game->addAction(tr("Reset Player Roll And FOV"),this,SLOT(resetPlayer()));
    }
    int drawMask(QMenu *menu,FieldKey &key,bool &exists){
        key.name=menu->property("maskAttribute").toByteArray();
        FieldChange f;
        exists=renderHandle!=-1 && fieldRead(renderHandle,key,f);
        return exists?fieldText(f).toInt():menu->property("defaultMask").toInt();
    }
    // CQViewportEditor::CreateControls (0x1b0740). The panels share preferences,
    // but each keeps its own in-progress shortcut sequence.
    enum ViewCommand { FrameView, AimView, CenterView, ToggleView, CopyView, NewViewCamera,
                       MakeViewSet, InspectView, SelectTimeline, RenderView, RefineView };
    void installViewKeys(){
        auto &keys=viewport->viewKeys;
        auto add=[&](const char *id,const char *label,const char *key=""){
            keys.append(viewport,"Viewport",id,label,key);
            auto action=keys.actions.last();
            action->setProperty("viewCommand",true);
            registerBinding(action,tr("Viewport"),true);
            int index=keys.actions.size()-1;
            connect(action,&QAction::triggered,this,[this,index]{
                auto panel=secondary->hasFocus()?secondary:viewport;
                if(movie || take || inGame || openRequested || scriptRunning || panel->dragging())return;
                switch(index){
                case FrameView:case AimView:case CenterView:navigateToControl(panel,index);break;
                case ToggleView:panel->toggleCamera();break;
                case CopyView:if(!panel->useWork)panel->copyAndUseWork();break;
                case NewViewCamera:createCamera(panel);break;
                // CreateAnimationSetForCamera runs OnCameraAnimationSet like the camera menu.
                case MakeViewSet:if(panel->available() && !panel->useWork)activateViewSet(panel);break;
                case InspectView:inspectViewportTarget(panel);break;
                case SelectTimeline:timeline->selectAllFromViewport();break;
                case RenderView:refinementDialog();break;
                case RefineView:toggleProgressiveRefinement(!progressiveRefinementOn());break;
                }
            });
        };
        add("FrameSelectedControls","Frame Selected Controls","F");
        add("AimWorkCameraAtManipulator","Aim Work Camera At Manipulator","V");
        add("CenterPivotInView","Center Pivot in View","Alt+V");
        add("ToggleWorkCamera","Toggle Camera");
        add("CopyToWorkCamera","Copy to Work Camera");
        add("CreateCamera","New Camera");
        add("CreateAnimationSetForCamera","Create Animation Set for Camera");
        add("ShowCameraInElementViewer","Show Camera in Element Viewer");
        add("SelectAllInTimeline","Select All in Timeline","Ctrl+A");
        add("ProgressiveRefinementDialog","Render Settings...");
        add("ToggleProgressiveRefinement","Progressive Refinement");
        secondary->viewKeys.actions=keys.actions;
        for(auto panel:{viewport,secondary}){
            auto hints=[panel]{panel->cameraHints(ToggleView,CopyView);};
            for(int i:{ToggleView,CopyView})connect(keys.actions.at(i),&QAction::changed,panel,hints);
            connect(panel->camera->menu(),&QMenu::aboutToShow,panel,hints);
            hints();
        }
    }
    void viewHint(QAction *item,ViewCommand cmd){
        auto action=viewport->viewKeys.actions.at(cmd);
        auto label=item->text();
        auto update=[this,item,cmd,label]{item->setText(viewport->viewKeys.caption(cmd,label));};
        connect(action,&QAction::changed,item,update);update();
    }
    void buildHandles(QVBoxLayout *primary,QVBoxLayout *other){
        installViewKeys();
        gameMode=new QAction(tr("Enter Game Mode"),this);
        gameMode->setShortcut(QKeySequence(Qt::Key_F11));gameMode->setShortcutContext(Qt::ApplicationShortcut);
        gameMode->setAutoRepeat(false);
        connect(gameMode,SIGNAL(triggered()),this,SLOT(enterGameMode()));
        drawInGame=new QAction(tr("Draw Tool Objects In Game"),this);
        teleportFov=new QAction(tr("Teleport Sets FOV"),this);
        for(auto option:{drawInGame,teleportFov}){option->setCheckable(true);option->setChecked(true);}
        tools3d=ViewTools();worldHandles.clear();tools3d.history=&history;
        tools3d.mode=qBound(0,settings.value("Viewport/Tool",0).toInt(),5);
        tools3d.all=settings.value("Viewport/Handles",false).toBool();
        viewTargetsAction=new QAction(tr("Show View Targets"),this);
        viewTargetsAction->setCheckable(true);
        connect(viewTargetsAction,&QAction::toggled,this,[](bool){++s.revision;});
        reverseEffectsAction=new QAction(tr("Trigger Game Effects In Reverse"),this);
        reverseEffectsAction->setCheckable(true);
        reverseEffectsAction->setStatusTip(tr("Also trigger recorded temporary effects when their active state switches off during preview."));
        for(auto panel:{viewport,secondary}){
            const QString prefix=panel==viewport?"PrimaryViewport/":"SecondaryViewport/";
            auto rememberGuide=[this,prefix](QAction *action,QString name,bool fallback=false){
                const QString key=prefix+name;
                action->setChecked(settings.value(key,fallback).toBool());
                connect(action,&QAction::toggled,this,[this,key](bool enabled){settings.setValue(key,enabled);});
            };
            rememberGuide(panel->thirdsAction,"showThirds");
            rememberGuide(panel->safeAction,"showSafeAreas");
            panel->labelsAction=new QAction(tr("Show Transform Labels"),panel);
            panel->labelsAction->setCheckable(true);
            connect(panel->labelsAction,&QAction::toggled,panel,[panel](bool on){
                panel->showTransformLabels=on;panel->update();
            });
            panel->cropAction=new QAction(tr("Crop to Camera Frame"),panel);
            panel->cropAction->setCheckable(true);panel->cropAction->setChecked(panel->cropToCamera);
            panel->cropAction->setStatusTip(tr("Show only what the camera frames. Turn off to fill the viewport with the scene and outline the camera's frame."));
            // QtPump reports the new framing and the host redraws the image.
            connect(panel->cropAction,&QAction::toggled,panel,[panel](bool on){
                panel->cropToCamera=on;panel->update();
            });
            rememberGuide(panel->cropAction,"cropToCamera",true);
        }
        lightingAction=new QAction(tr("Enable Lighting"),this);
        lightingAction->setCheckable(true);lightingAction->setChecked(true);
        lightingAction->setStatusTip(tr("Switch both viewports between normal lighting and full brightness."));
        connect(lightingAction,&QAction::toggled,this,[](bool){++s.revision;});
        stereoFlip=new QAction(tr("Stereo Flip"),this);
        stereoFlip->setCheckable(true);
        stereoFlip->setStatusTip(tr("Alternate left and right scene camera views when progressive refinement is off."));
        connect(stereoFlip,SIGNAL(toggled(bool)),this,SLOT(toggleStereoFlip(bool)));
        allControls=new QAction(tr("Show All Controls"),this);
        allControls->setCheckable(true);allControls->setChecked(tools3d.all);
        connect(allControls,SIGNAL(toggled(bool)),this,SLOT(showHandles(bool)));
        releaseWork=new QAction(tr("Clear Work Camera Lock"),this);releaseWork->setEnabled(false);
        connect(releaseWork,SIGNAL(triggered()),this,SLOT(clearWorkLock()));
        QIcon aimIcon=pressedIcon("viewport_autoaim",false);
        // Each view owns m_pAutoAimAction (CreateControls 0x1b0740, 144-149). The
        // shared Work Camera aims while either is on; autoAim is that hidden summary.
        autoAim=new QAction(tr("Auto Aim Work Camera"),this);autoAim->setCheckable(true);
        connect(autoAim,&QAction::toggled,this,[this](bool on){
            if(!on)for(auto panel:{viewport,secondary})panel->aimAction->setChecked(false);
        });
        for(auto panel:{viewport,secondary}){
            panel->aimAction=new QAction(aimIcon,tr("Auto Aim Work Camera"),panel);
            panel->aimAction->setCheckable(true);panel->aimAction->setProperty("secondary",panel==secondary);
            connect(panel->aimAction,SIGNAL(toggled(bool)),this,SLOT(toggleAim(bool)));
        }
        progressiveAction=new QAction(tr("Progressive Refinement"),this);
        viewHint(progressiveAction,RefineView);
        progressiveAction->setObjectName("progressivePr");progressiveAction->setCheckable(true);
        progressiveAction->setStatusTip(tr("Refine the paused scene camera frame with multiple samples."));
        connect(progressiveAction,SIGNAL(toggled(bool)),this,SLOT(toggleProgressiveRefinement(bool)));
        shotIdAction=new QAction(tr("Show Shot ID Overlay"),this);shotIdAction->setCheckable(true);
        shotIdAction->setChecked(showShotIdOverlay);
        shotIdAction->setStatusTip(tr("Draw the global time, shot time and shot name over the view."));
        connect(shotIdAction,SIGNAL(toggled(bool)),this,SLOT(toggleShotIdOverlay(bool)));
        frustumAction=new QAction(tr("Show Camera Frustum"),this);frustumAction->setCheckable(true);
        frustumAction->setChecked(showCameraFrustum);
        frustumAction->setStatusTip(tr("Outline the scene camera frustum in the Work Camera view."));
        connect(frustumAction,SIGNAL(toggled(bool)),this,SLOT(toggleCameraFrustum(bool)));
        focalPlaneAction=new QAction(tr("Show Focal Plane"),this);focalPlaneAction->setCheckable(true);
        focalPlaneAction->setChecked(showFocalPlane);
        focalPlaneAction->setStatusTip(tr("Mark the active camera's focal plane in the viewport."));
        connect(focalPlaneAction,&QAction::toggled,this,[this](bool on){showFocalPlane=on;refreshHandles();});
        const char *keys[]={"firstframe","prevclip","prevframe","record","play","nextframe","nextclip","lastframe"};
        // CreateControls 0x1b0740 button tooltips; the x64 key hints follow them.
        const char *tips[]={"First Frame","Previous Clip","Previous Frame (Left)","Record",
                            "Play / Pause (Space)","Next Frame (Right)","Next Clip","Last Frame"};
        QList<QAction*> transport;
        for(int i=0;i<8;++i){
            QIcon img=pressedIcon("cp_"+QString(keys[i]));
            auto action=new QAction(img,tr(tips[i]),this);transport<<action;
            action->setProperty("step",i>3?i-1:i);
            if(i==4)play=action;
            if(i==3)connect(action,SIGNAL(triggered()),this,SLOT(recordGame()));
            else connect(action,SIGNAL(triggered()),this,SLOT(transport()));
        }
        // TimestripEditor CyclePlayRepeatType. Register under a fixed caption
        // before updateRepeat relabels it, and keep it reachable from the window.
        loop=new QAction(tr("Cycle Play Repeat Type"),this);loop->setObjectName("CyclePlayRepeatType");
        registerBinding(loop,tr("Desktop"),true);updateRepeat();addAction(loop);
        connect(loop,&QAction::triggered,this,[this]{
            repeatMode=(repeatMode+1)%3;updateRepeat();
            if(running){shuttle.reset(reversePreview?-qAbs(shuttle.rate):qAbs(shuttle.rate));playbackFrame=start=s.frame;timer.restart();sound();}
        });
        mute=new QAction(icon("mute"),tr("Toggle Mute"),this);mute->setCheckable(true);mute->setObjectName("ToggleMute");mute->setShortcut(QKeySequence("Ctrl+Alt+M"));
        connect(mute,SIGNAL(triggered()),this,SLOT(muteToggle()));
        for(auto panel:{viewport,secondary}){
            auto layout=panel==viewport?primary:other;
            auto header=new ViewHeader;viewHeaders<<header;
            header->configure(settings,panel==viewport?"PrimaryViewport":"SecondaryViewport",
                [this](int mode){setTimeDisplay(mode);});
            connect(header->number,SIGNAL(valueChanged(int)),this,SLOT(seek(int)));
            layout->insertWidget(0,header);
            auto bar=new ViewFooter(panel);viewFooters<<bar;layout->addWidget(bar);
            bar->tools<<new HandleButton(ViewTools::Select,tr("Select (1). Ctrl-drag to lasso controls. Shift toggles, Alt removes, and Alt+Shift adds."))
                      <<new HandleButton(ViewTools::Move,tr("Move (2). Drag an arrow for one axis, a ring for a plane, or the cyan square for screen movement. Shift-click or double-click for world axes."))
                      <<new HandleButton(ViewTools::Rotate,tr("Rotate (3). Drag the sphere to rotate freely, a colored arc for one axis, or the cyan ring to roll. Shift-click or double-click for world axes."))
                      <<new HandleButton(ViewTools::Screen,tr("Screen (4). Drag the center to move, the disk to rotate freely, or the ring to roll. Drag the left tab to move the pivot. Double-click it to reset. Hold Shift during a move or pivot drag to place it on a surface."));
            // CreateControls 0x1b0740 (SetToolTip 0x69cb20) shows these in the status bar on hover.
            bar->tools[1]->setStatusTip(tr("[Shift] Global Move"));
            bar->tools[2]->setStatusTip(tr("[Shift] Global Rotate"));
            for(auto button:bar->tools){
                handles<<button;button->setParent(bar);
                connect(button,SIGNAL(clicked()),this,SLOT(handleButton()));button->refresh();
            }
            for(int i=0;i<transport.size();++i)
                bar->transport<<bar->button(transport[i],i==3?36:i==4?34:32,i==3 || i==4?38:32);
            bar->aim=bar->button(panel->aimAction);bar->loop=bar->button(loop);bar->mute=bar->button(mute);
            bar->gear->setIcon(pressedIcon("gear"));
            auto menu=bar->gear->menu();
            // OnAboutToShowToolsMenu 0x1af3f0: Mode | Play, Record Game, Transport | Camera.
            // x64 Manipulators stands where retail has Mode. The editor transport
            // actions are shared so both views keep the same playback state.
            auto manipulators=menu->addMenu(tr("Manipulators"));
            manipulators->setObjectName("ViewportManipulators");
            const QStringList names={tr("Select"),tr("Move"),tr("Global Move"),tr("Rotate"),tr("Global Rotate"),tr("Screen")};
            for(int i=0;i<names.size();++i){
                auto action=manipulators->addAction(names[i]);
                action->setCheckable(true);
                connect(action,&QAction::triggered,this,[this,i]{switchHandle(i);});
                connect(manipulators,&QMenu::aboutToShow,action,[action,i]{action->setChecked(tools3d.mode==i);});
            }
            auto axes=manipulators->addAction(tr("Global Axes"));
            axes->setCheckable(true);
            connect(manipulators,&QMenu::aboutToShow,axes,[axes]{
                axes->setVisible(tools3d.mode>=ViewTools::Move && tools3d.mode<=ViewTools::RotateWorld);
                axes->setChecked(tools3d.global());
            });
            connect(axes,&QAction::triggered,this,[this](bool global){
                int mode=tools3d.mode;
                if(mode>=ViewTools::Move && mode<=ViewTools::RotateWorld)
                    applyHandleMode((tools3d.rotate()?ViewTools::Rotate:ViewTools::Move)+int(global));
            });
            auto transformMode=manipulators->addMenu(tr("Transform Mode"));
            using M=MotionBindings;
            for(auto cmd:{M::SetOffsetMode,M::SetTransformMode,M::SetOverwriteMode}){
                int mode=3-int(cmd-M::SetTransformMode);
                auto item=transformMode->addAction(QString());
                item->setCheckable(true);
                connect(transformMode,&QMenu::aboutToShow,item,[this,item,mode,cmd]{
                    item->setText(timeline->motionBindings.caption(cmd));item->setChecked(timeline->writeMode==mode);
                });
                connect(item,&QAction::triggered,this,[this,mode]{
                    timeline->writeMode=mode;emit timeline->writeModeChanged(mode);
                });
            }
            auto modeMenu=[this,manipulators](QString title,QStringList names,bool *value){
                auto sub=manipulators->addMenu(title);
                auto group=new QActionGroup(sub);
                for(int i=0;i<2;++i){
                    auto action=sub->addAction(names[i]);action->setCheckable(true);group->addAction(action);
                    connect(sub,&QMenu::aboutToShow,action,[action,value,i]{action->setChecked(*value==bool(i));});
                    connect(action,&QAction::triggered,this,[this,value,i]{*value=bool(i);refreshHandles();});
                }
            };
            modeMenu(tr("Rotation Mode"),{tr("World"),tr("Local")},&tools3d.localRotation);
            modeMenu(tr("Falloff Mode"),{tr("Manipulation"),tr("Interpolation")},&tools3d.interpolateFalloff);
            panel->installTransformPathMenu(manipulators,settings,panel==viewport?"PrimaryViewport":"SecondaryViewport");
            connect(&history,&QUndoStack::indexChanged,panel,[panel]{panel->invalidateTransformPath();});
            for(auto button:bar->tools){
                button->setContextMenuPolicy(Qt::CustomContextMenu);
                connect(button,&QWidget::customContextMenuRequested,manipulators,[button,manipulators](QPoint pos){
                    manipulators->popup(button->mapToGlobal(pos));
                });
            }
            menu->addSeparator();
            auto playItem=menu->addAction(tr("Play"),play,&QAction::trigger);
            connect(menu,&QMenu::aboutToShow,playItem,[this,playItem]{playItem->setText(running?tr("Stop"):tr("Play"));});
            menu->addAction(tr("Record Game"),transport[3],&QAction::trigger);
            auto steps=menu->addMenu(tr("Transport"));
            steps->setObjectName("ViewportTransport");
            for(int i:{0,1,2,-1,5,6,7}){if(i<0)steps->addSeparator();else steps->addAction(transport[i]);}
            menu->addSeparator();
            menu->addMenu(panel->camera->menu());
            menu->addSeparator();
            // ShowContextMenu 0x1adf60 opens the Manipulator Menu over the gizmo.
            connect(panel,&Viewport::manipulatorMenu,manipulators,[panel,manipulators](QPoint pos){
                manipulators->popup(panel->mapToGlobal(pos));
            });
            addGameMenu(menu,panel);
            auto add=[&](QString label,const char *slot,ViewCommand cmd){
                auto action=menu->addAction(label,this,slot);viewHint(action,cmd);
                action->setProperty("secondary",panel==secondary);
            };
            add(tr("Frame Selected Controls"),SLOT(frameHandle()),FrameView);
            add(tr("Aim Work Camera at Manipulator"),SLOT(aimHandle()),AimView);
            auto reset=menu->addAction(tr("Reset Pivot"),this,[this,panel]{navigateToControl(panel,3);});
            auto center=menu->addAction(tr("Center Pivot In View"),this,[this,panel]{navigateToControl(panel,2);});
            viewHint(center,CenterView);
            connect(menu,&QMenu::aboutToShow,this,[this,center,reset]{
                center->setVisible(hasPivotControl());reset->setVisible(center->isVisible());
            });
            menu->addAction(allControls);menu->addSeparator();
            menu->addAction(loop);menu->addAction(mute);
            menu->addSeparator();
            viewHint(menu->addAction(tr("Render Settings..."),this,SLOT(refinementDialog())),RenderView);
            menu->addAction(progressiveAction);
            menu->addSeparator();
            addViewportDisplayMenu(menu,panel);
            menu->addAction(tr("Scene Camera Clipping..."),this,SLOT(cameraClippingDialog()));
            menu->setProperty("secondary",panel==secondary);
            connect(menu,SIGNAL(aboutToShow()),this,SLOT(viewCameraMenu()));
            panel->controlLabel=[this](const QString &id){
                auto t=transforms.constFind(id);
                auto model=t==transforms.cend()?nullptr:models.value(t->model);
                auto name=worldHandles.value(id).name;
                return model?model->text(0)+" / "+name:name;
            };
            panel->readControlRows=[this](QSet<QString> &rows,QSet<QString> &selected){
                QSet<QString> partial;
                for(QTreeWidgetItemIterator it(sets);*it;++it){
                    auto id=selectableControlId(*it);
                    if(id.isEmpty() || rows.contains(id))continue;
                    rows.insert(id);
                    int mask=selectedParts.value(id);
                    // Commit clears the ASE search. Count any selection it
                    // will reveal, without changing the search during preview.
                    if(filteringSets && mask!=0x7e){
                        auto row=*it;
                        for(auto parent=row;parent;parent=parent->parent())
                            if(parent->isSelected()){mask=0x7e;break;}
                        for(int i=0;i<row->childCount() && mask!=0x7e;++i){
                            auto part=row->child(i);
                            if(!part->data(0,ComponentRole).isValid())continue;
                            if(part->isSelected())mask|=part->data(0,ComponentRole).toInt();
                            else for(int j=0;j<part->childCount();++j){
                                auto axis=part->child(j);
                                if(axis->isSelected())mask|=axis->data(0,ComponentRole).toInt();
                            }
                        }
                    }
                    if(mask)selected.insert(id);
                    if(mask && mask!=0x7e)partial.insert(id);
                }
                return partial;
            };
            panel->directEdit=new QAction(tr("Edit Scene Camera or Light in Viewport"),panel);
            panel->directEdit->setCheckable(true);
            panel->directEdit->setToolTip(tr("Drag to change the scene camera or the light you are looking through. Release to commit or press Escape to cancel."));
            panel->sceneEdit=[this,panel](CameraPose before,CameraPose after,bool commit){
                bool ok=editViewportCamera(before,after,commit,panel->lightId);
                if(!ok && !commit)panel->rejectManipulation(statusBar()->currentMessage());
                return ok;
            };
            // SetAutoFocusDepth 0x317100: CAppUndoScopeGuard "Set Camera Focal Distance".
            panel->setFocalDistance=[this](float distance){
                if(movie || take || inGame || openRequested || syncing || s.shotId==-1){
                    statusBar()->showMessage(tr("Finish the current operation before editing the camera or light."),5000);
                    return false;
                }
                const auto lens=lensControl("focalDistance",true);
                if(!lens.valid){
                    statusBar()->showMessage(tr("No editable focal distance for the current scene camera."),4000);
                    return false;
                }
                pause();
                if(lens.value!=distance){
                    // beginMacro drops the redo stack at once: refuse the
                    // edits setLens and submitField would refuse before it.
                    bool writable;
                    if(lens.layer.isEmpty())writable=materialOwners.contains(lens.key.guid) || originalOwner(lens.key.guid);
                    else{auto c=curveFor(lens.layer);writable=c && QtLensActive(c->b,s.frame);}
                    if(!writable || !qIsFinite(distance)){
                        statusBar()->showMessage(tr("No editable focal distance for the current scene camera."),4000);
                        return false;
                    }
                    const int before=history.index();
                    history.beginMacro(tr("Set Camera Focal Distance"));
                    const bool ok=setLens(lens,distance);
                    history.endMacro();
                    if(!ok){
                        // Drop the empty step: an obsolete command is deleted when undone.
                        if(history.index()==before+1){
                            const_cast<QUndoCommand*>(history.command(before))->setObsolete(true);
                            history.undo();
                        }
                        statusBar()->showMessage(tr("No editable focal distance for the current scene camera."),4000);
                        return false;
                    }
                }
                statusBar()->showMessage(tr("Focal distance %1").arg(distance,0,'f',2),3000);
                return true;
            };
            // The camera menu (auto aim, lock, inspect, direct edit) is ordered in buildCameraMenu.
            connect(panel,SIGNAL(contextControls(QPoint)),this,SLOT(viewportMenu(QPoint)));
            connect(panel,SIGNAL(editedAxis(int)),this,SLOT(followAxis(int)));
            connect(panel,SIGNAL(editScene()),this,SLOT(stopPlayback()));
            connect(panel,&Viewport::pickedGroup,this,[this](const QStringList &ids,int mode){pickControlGroup(ids,mode);});
            connect(panel,SIGNAL(picked(QString,bool)),this,SLOT(pickHandle(QString,bool)));
            connect(panel,SIGNAL(switchTool(int)),this,SLOT(switchHandle(int)));
            connect(panel,&Viewport::unavailableHandle,this,&Editor::lockedHandle);
            // SelectInElementViewer 0x9a8f0 for the game model picked by Ctrl-click.
            connect(panel,&Viewport::inspectModel,this,[this](int model){
                if(auto row=models.value(model,nullptr))pinElement(model,row->text(0));
            });
            const char *key=panel==viewport?"PrimaryViewport/showControls":"SecondaryViewport/showControls";
            bar->setControlsVisible(settings.value(key,true).toBool());
        }
        qApp->installEventFilter(this);
    }
    void refreshHandles(){viewport->update();secondary->update();}
    bool playbackSelectionEvent(QObject *watched,QEvent *event){
        if(!running || timeline->mode!=1 || particleTool || movie || take)return false;
        const auto type=event->type();
        if(type==QEvent::ApplicationDeactivate){
            timeline->cancelRunningSelection();return false;
        }
        if(type!=QEvent::ShortcutOverride && type!=QEvent::KeyPress && type!=QEvent::KeyRelease)return false;
        auto k=static_cast<QKeyEvent*>(event);
        const bool active=timeline->selectingDuringPlayback();
        const bool cancel=active && k->key()==Qt::Key_Escape;
        if(!cancel && k->key()!=Qt::Key_T)return false;
        if(type==QEvent::KeyRelease && (!active || cancel))return false;
        if(type!=QEvent::KeyRelease && k->modifiers()!=Qt::NoModifier)return false;
        auto target=qobject_cast<QWidget*>(watched);
        if(!target || target!=QApplication::focusWidget() ||
           (target!=this && !isAncestorOf(target) && !workspace->floating.contains(target->window())) ||
           QApplication::activeModalWidget() || QApplication::activePopupWidget() ||
           qobject_cast<QLineEdit*>(target) || qobject_cast<QAbstractSpinBox*>(target) ||
           qobject_cast<QTextEdit*>(target) || qobject_cast<QPlainTextEdit*>(target) ||
           qobject_cast<QComboBox*>(target) || viewport->dragging() || secondary->dragging() ||
           QApplication::mouseButtons()){
            if(type==QEvent::KeyRelease)timeline->cancelRunningSelection();
            return false;
        }
        if(type!=QEvent::ShortcutOverride && !k->isAutoRepeat()){
            if(cancel)timeline->cancelRunningSelection();
            else timeline->runningSelectionKey(type==QEvent::KeyPress);
        }
        k->accept();return true;
    }
    // Retail matches controller keys only outside text entry (0x98d54). Keep
    // Tab and Ctrl+Space for fields and the Script Editor's own completion.
    bool yieldTextKeys(QEvent *event){
        if(event->type()!=QEvent::ShortcutOverride)return false;
        auto focus=QApplication::focusWidget();
        // Item views keep plain navigation keys (x64 choice; the timeline and
        // graph are custom widgets and still receive the transport keys).
        if(auto view=qobject_cast<QAbstractItemView*>(focus)){
            auto k=static_cast<QKeyEvent*>(event);
            const int key=k->key();
            const bool nav=key==Qt::Key_Up || key==Qt::Key_Down || key==Qt::Key_Left || key==Qt::Key_Right ||
                key==Qt::Key_Home || key==Qt::Key_End || key==Qt::Key_PageUp || key==Qt::Key_PageDown;
            if(nav && (k->modifiers()&~(Qt::ShiftModifier|Qt::KeypadModifier))==Qt::NoModifier &&
               view->model() && view->model()->rowCount(view->rootIndex())>0){
                event->accept();return true;
            }
        }
        if(!focus || !(qobject_cast<QLineEdit*>(focus) || qobject_cast<QAbstractSpinBox*>(focus) ||
           qobject_cast<QTextEdit*>(focus) || qobject_cast<QPlainTextEdit*>(focus) ||
           qobject_cast<QComboBox*>(focus) || qobject_cast<QKeySequenceEdit*>(focus)))return false;
        const QKeySequence key(static_cast<QKeyEvent*>(event)->keyCombination());
        for(auto action:{recordStateAction,reviewAction})
            if(action && action->isEnabled() && action->shortcut()==key){
                action->setEnabled(false);
                QTimer::singleShot(0,action,[action]{action->setEnabled(true);});
            }
        return false;
    }
    bool eventFilter(QObject *watched,QEvent *event)override{
        if(yieldTextKeys(event))return true;
        if(playbackSelectionEvent(watched,event))return true;
        if(cellWidget && valueCellEvent(watched,event))return true;
        if(event->type()==QEvent::Resize && elementData &&
           (watched==elements->viewport() || watched==elementData->viewport()))sizeElementColumns();
        if(watched==filter && (event->type()==QEvent::ShortcutOverride || event->type()==QEvent::KeyPress)
           && filterKey(static_cast<QKeyEvent*>(event)))return true;
        if(scripts && scripts->commandEvent(watched,event))return true;
        if((event->type()==QEvent::MouseButtonDblClick || event->type()==QEvent::ContextMenu) &&
           filterControlEntry(watched,event))return true;
        if(event->type()==QEvent::ShortcutOverride && (viewport->dragging() || secondary->dragging())){
            event->accept();return true;
        }
        if((event->type()==QEvent::ShortcutOverride || event->type()==QEvent::KeyPress) &&
            Floating::active() && !QApplication::activeModalWidget() && !QApplication::activePopupWidget() &&
            !viewport->dragging() && !secondary->dragging() && !QApplication::mouseButtons()){
            auto target=qobject_cast<QWidget*>(watched);
            auto focus=QApplication::focusWidget();
            if(target && target==focus && (isAncestorOf(target) || workspace->floating.contains(target->window())) && !qobject_cast<QLineEdit*>(focus) &&
               !qobject_cast<QAbstractSpinBox*>(focus) && !qobject_cast<QTextEdit*>(focus) &&
               !qobject_cast<QPlainTextEdit*>(focus) && !qobject_cast<QComboBox*>(focus) &&
               timeline->floatingKey(static_cast<QKeyEvent*>(event),event->type()==QEvent::ShortcutOverride)){
                event->accept();return true;
            }
        }
        if(event->type()==QEvent::KeyPress || event->type()==QEvent::KeyRelease){
            auto k=static_cast<QKeyEvent*>(event);
            if(k->key()==Qt::Key_Control && !k->isAutoRepeat()){
                tools3d.ctrl=event->type()==QEvent::KeyPress;refreshHandles();
            }
        }else if(event->type()==QEvent::ApplicationDeactivate){
            tools3d.ctrl=false;viewport->stopDrag();secondary->stopDrag();refreshHandles();
        }
        return QMainWindow::eventFilter(watched,event);
    }
    static QString selectableControlId(QTreeWidgetItem *row){
        if(row->data(0,ComponentRole).isValid() || row->data(0,SceneTree::TargetRole).isValid() ||
           !(row->flags()&Qt::ItemIsSelectable) || row->isDisabled())return {};
        auto id=row->data(0,Qt::UserRole+8).toString();
        // Added model headers also carry the root ID for pose inspection.
        // Only the child represents a single transform in the control bank.
        if(!id.isEmpty() && row->childCount() && row->child(0)->data(0,Qt::UserRole+8).toString()==id)return {};
        return id;
    }
    static void clearControlParts(QTreeWidgetItem *row){
        for(int i=0;i<row->childCount();++i){
            auto child=row->child(i);
            if(!child->data(0,ComponentRole).isValid())continue;
            child->setSelected(false);clearControlParts(child);
        }
    }
    static void subtractControl(QTreeWidgetItem *row){
        // Replace selected ancestors with the branches outside the path.
        // A later target in this same lasso may split one of those branches.
        auto root=row;
        for(auto p=row->parent();p;p=p->parent())if(p->isSelected())root=p;
        for(auto part=row;part!=root;part=part->parent()){
            auto parent=part->parent();
            parent->setSelected(false);
            for(int i=0;i<parent->childCount();++i){
                auto sibling=parent->child(i);
                if(sibling!=part && !sibling->isHidden() && !controlSuppressed(sibling))sibling->setSelected(true);
            }
        }
        row->setSelected(false);
        clearControlParts(row);
    }
    void pickControlGroup(const QStringList &ids,int mode){
        if(mode && ids.isEmpty())return;
        pause();
        QSet<QString> wanted(ids.begin(),ids.end());
        if(!wanted.isEmpty())filter->clear();
        QTreeWidgetItem *current=sets->currentItem(),*last=nullptr;
        {
            QSignalBlocker block(sets);
            if(!mode)sets->clearSelection();
            for(QTreeWidgetItemIterator it(sets);*it && !wanted.isEmpty();++it){
                auto row=*it;
                auto id=selectableControlId(row);
                if(id.isEmpty())continue;
                if(!wanted.remove(id))continue;
                // selectedParts is the unchanged pre-gesture snapshot until
                // the signal blocker is released and the bank rebuilt.
                const int mask=selectedParts.value(id);
                if(mode==2 || (mode==3 && mask)){
                    if(mask)subtractControl(row);
                    continue;
                }
                if(mode==1 && mask==0x7e)continue;
                clearControlParts(row);
                row->setSelected(true);
                for(auto parent=row->parent();parent;parent=parent->parent())parent->setExpanded(true);
                last=row;
            }
            if(last)current=last;
            else if(!current || !current->isSelected())current=sets->selectedItems().value(0,nullptr);
            sets->setCurrentItem(current,0,QItemSelectionModel::NoUpdate);
        }
        motionRowsChanged();treeChanged();refreshHandles();
        if(current)sets->scrollToItem(current,QAbstractItemView::EnsureVisible);
    }
    void pickControl(QString id,bool extend=false){
        if(id.isEmpty())return;
        if(extend){pickControlGroup({id},3);return;}
        pause();
        for(QTreeWidgetItemIterator it(sets);*it;++it){
            auto item=*it;if(selectableControlId(item)!=id)continue;
            filter->clear();
            for(auto ancestor=item->parent();ancestor;ancestor=ancestor->parent())ancestor->setExpanded(true);
            sets->setCurrentItem(item,0,QItemSelectionModel::ClearAndSelect|QItemSelectionModel::Rows);
            sets->scrollToItem(item,QAbstractItemView::EnsureVisible);
            selectControl();refreshHandles();return;
        }
    }
    // CQViewportArea::FrameSelection (0x1a79a0) visits the selected
    // transform controls, including the forward extent of lights and cameras.
    struct FrameBounds {
        QVector3D lo,hi;
        int count=0;
        void include(QVector3D p){
            if(!count++)lo=hi=p;
            else for(int i=0;i<3;++i){lo[i]=qMin(lo[i],p[i]);hi[i]=qMax(hi[i],p[i]);}
        }
        QVector3D center()const{return lo*.5f+hi*.5f;}
    };
    QMap<QString,int> framedParts;
    FrameBounds selectionBounds()const{
        // Retail collects non-bone dags under a game model (rig handles, eye
        // targets) separately and frames them only when nothing else is
        // selected. A lone model root frames just its origin (no bone fill).
        FrameBounds box,helpers;
        auto include=[&](const QString &id){
            auto it=worldHandles.constFind(id);
            if(it==worldHandles.cend())return;
            auto t=transforms.constFind(id);
            if(t==transforms.cend() || t->shot!=s.shotId)return;
            if(it->kind==5 || (it->kind==6 && t->model>=0)){
                helpers.include(it->pivot);return;
            }
            box.include(it->pivot);
            if(it->kind==2 || it->kind==3)box.include(it->pivot+it->axis[0]*24.f);
        };
        if(selectedParts.isEmpty())include(tools3d.selected);
        else for(auto it=selectedParts.cbegin();it!=selectedParts.cend();++it)include(it.key());
        if(!box.count)return helpers;
        return box;
    }
    bool canFrameControls()const{return tools3d.frame==s.frame && selectionBounds().count;}
    bool aimAtHandle(){
        if(!hasWork)return false;
        QVector3D target;
        if(!framedParts.isEmpty() && framedParts==selectedParts){
            const auto box=selectionBounds();
            if(!box.count)return false;
            target=box.center();
        }else{
            auto h=worldHandles.constFind(tools3d.selected);
            if(h==worldHandles.constEnd())return false;
            // Redraw 0x1a2970 uses the world-space manipulator pivot.
            target=tools3d.gizmoCenter(*h);
            if(!viewport->previewPivot(h->id,target))secondary->previewPivot(h->id,target);
        }
        auto d=target-QVector3D(workPose.x,workPose.y,workPose.z);
        float dist=d.length();if(dist<.01f)return false;
        workPose.yaw=atan2(d.y(),d.x())*57.2957795;
        workPose.pitch=atan2(-d.z(),hypot(d.x(),d.y()))*57.2957795;
        workPose.focus=dist;return true;
    }
    bool hasPivotControl()const{
        auto t=transforms.constFind(tools3d.selected);
        return t!=transforms.constEnd() && t->ref.setPivot && worldHandles.contains(t->id) && tools3d.frame==s.frame;
    }
    void changeViewPivot(Viewport *panel,bool center){
        if(!hasPivotControl() || panel->dragging())return;
        auto &h=worldHandles[tools3d.selected];
        auto &ref=transforms[tools3d.selected].ref;
        QVector3D offset;
        if(center){
            // ResetPivot_1aa500 uses the invoking camera without moving it.
            auto pose=panel->currentPose();
            QVector3D f,r,u;cameraBasis(pose,f,r,u);
            QVector3D eye(pose.x,pose.y,pose.z);
            float depth=HandleView::dot(h.pivot-eye,f);
            bool ok=false;
            offset=h.worldBasis.inverted(&ok).mapVector(eye+f*(depth>0?qMax(1.f,depth):10.f)-h.pivot);
            if(!ok){statusBar()->showMessage(tr("Cannot center a pivot on a singular transform."),4000);return;}
        }
        const float value[]={offset.x(),offset.y(),offset.z()};
        if(!ref.setPivot(ref.pivotHandle,value))return;
        memcpy(ref.pivot,value,sizeof value);h.offset=offset;
        if(autoAim->isChecked())++s.revision;
        refreshHandles();
    }
    void navigateToControl(Viewport *panel,int command){
        auto h=worldHandles.constFind(tools3d.selected);
        const auto bounds=command==0?selectionBounds():FrameBounds{};
        if(!panel->available() || (command==0?!bounds.count:h==worldHandles.constEnd()) || tools3d.frame!=s.frame){
            statusBar()->showMessage(tr("Select a visible transform or bone first."),3500);return;
        }
        pause();
        if(command==2 || command==3){changeViewPivot(panel,command==2);return;}
        if(command==1 && !panel->useWork)panel->copyAndUseWork();
        else if(!panel->useWork)panel->toggleCamera();
        if(!hasWork)panel->copyCamera();
        QVector3D f,r,u;cameraBasis(workPose,f,r,u);
        framedParts.clear();
        if(command==0){
            const auto target=bounds.center();
            auto direction=target-QVector3D(workPose.x,workPose.y,workPose.z);
            if(direction.lengthSquared()>.0001f){
                f=direction.normalized();
                if(hypot(f.x(),f.y())>.00001)workPose.yaw=atan2(f.y(),f.x())*57.2957795;
                workPose.pitch=atan2(-f.z(),hypot(f.x(),f.y()))*57.2957795;
            }
            workPose.roll=0;
            framedParts=selectedParts;
            // FrameBounds_1a12f0: radius=max(|maxs-mins|,10) (full diagonal),
            // dist=radius*1.7777778/tan(fovx degrees), FOV at least 1.
            // x64 caps the FOV below 90 so a wide work camera cannot get a
            // negative distance and face away. The focus is the orbit distance.
            float radius=qMax(10.f,(bounds.hi-bounds.lo).length());
            float fov=qBound(1.f,workPose.fov,89.f);
            workPose.focus=radius*1.7777778f/tanf(fov*.0174532925f);
            auto origin=target-f*workPose.focus;
            workPose.x=origin.x();workPose.y=origin.y();workPose.z=origin.z();
        }else if(!aimAtHandle())return;
        panel->setFocus();++s.revision;
    }
