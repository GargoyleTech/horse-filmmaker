    FaceLibrary faceLibrary;
    PresetBlend faceGesture;
    FaceBlend stereoGesture;
    QAction *linkSides=nullptr,*animatedPresets=nullptr;
    bool hasStereo=false;
    void bindStereo(){
        hasStereo=false;
        QMap<QString,CQSlider*> rows;
        for(auto bar:sliders)rows[bar->id]=bar;
        for(auto bar:sliders){
            auto c=curveFor(bar->id);
            if(!c || !stereoLeft(c->id))continue;
            auto peer=stereoPeer(c->id);
            auto right=curveFor(peer);
            if(!right || !rows.contains(peer) || c->sliderLow!=right->sliderLow || c->sliderHigh!=right->sliderHigh)continue;
            bar->peer=peer;bar->pairedName=stereoName(c->id);hasStereo=true;
        }
    }
    void startStereo(CQSlider *bar){
        FacePose pose;
        auto c=curveFor(bar->id);if(!c)return;
        pose.name=bar->pairedName;pose.targets[bar->id]=0;pose.targets[bar->peer]=0;
        // A direct drag already applies balance to the delta on each side.
        if(bar->balance==0)pose.targets.remove(bar->peer);
        if(bar->balance==20)pose.targets.remove(bar->id);
        stereoGesture.begin(pose,10,timeline);
    }
    QSplitter *presetSplit=nullptr;
    QSlider *balance=nullptr;
    QAction *createPresetAction=nullptr;
    QWidget *presetPanel=nullptr;
    void resetSetLayout(){
        side->restorePanes();
        presetSplit->setSizes(QList<int>()<<500<<500);
    }
    void restoreSetLayout(const QString &path=QString()){
        resetSetLayout();
        side->restorePanes(settings.value(path+"setColumns").toByteArray(),
                           settings.value(path+"setStack").toByteArray());
        presetSplit->restoreState(settings.value(path+"setRows").toByteArray());
    }
    void saveSetLayout(const QString &path=QString()){
        settings.setValue(path+"setColumns",side->columns());
        settings.setValue(path+"setStack",side->stackState());
        settings.setValue(path+"setRows",presetSplit->saveState());
    }
    void revealPresets(){
        if(!side->sizes().value(1))side->setSizes(QList<int>()<<500<<500);
        if(!presetSplit->sizes().value(0))presetSplit->setSizes(QList<int>()<<500<<500);
    }
    QTabWidget *faceGroup=nullptr;
    QString groupName()const{
        int i=faceGroup->currentIndex();
        return i>=0 && i<shotPresets.groups.size()?shotPresets.groups[i].name:QString();
    }
    int faceModel=-1;
    QString preferredGroup="Procedural";
    static void stylePresetPage(QScrollArea *page){
        page->setFrameShape(QFrame::StyledPanel);
        auto pal=page->palette();
        pal.setBrush(QPalette::All,QPalette::Window,pal.brush(QPalette::Base));
        page->setPalette(pal);
        page->setWidgetResizable(true);
        page->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        page->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }
    static void presetSeparator(QVBoxLayout *layout,bool category=false){
        auto line=new QWidget;
        line->setFixedHeight(category?3:1);
        line->setStyleSheet(category?"background:#292929;border-bottom:1px solid #505050;":"background:#414141;");
        layout->addWidget(line);
    }
    void initPresets(QMenu *tools){
        presetPanel=new QWidget;
        auto stack=new QVBoxLayout(presetPanel);
        stack->setSpacing(2);stack->setContentsMargins(0,0,0,0);
        faceGroup=new QTabWidget;faceGroup->setDocumentMode(true);
        faceGroup->setObjectName("CQAnimationSetPresetSliderBox");
        faceGroup->setStyleSheet(
            "QTabBar::tab {background:#363636;border:1px solid #525252;border-bottom:0;color:#b6b6b6;"
            "min-height:10px;min-width:10px;padding:2px 4px 0;}"
            "QTabBar::tab:!selected {margin-top:2px;}"
            "QTabBar::scroller {width:32px;}"
            "QTabBar QToolButton {background:#363636;border:1px solid #525252;padding:0;}"
            "QTabBar::tab:selected {color:#c8c8c8;border-color:#696969;}"
            "QScrollArea {background:#393939;}"
        );
        faceGroup->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
        faceGroup->setUsesScrollButtons(true);stack->addWidget(faceGroup,1);
        faceGroup->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(faceGroup,SIGNAL(customContextMenuRequested(QPoint)),this,SLOT(groupTabOptions(QPoint)));
        auto line=new QHBoxLayout;line->setContentsMargins(4,0,20,0);
        stack->addLayout(line);
        // Retail animsetedit ctor pins both side labels to 19 pixels.
        auto sideLabel=[](const char *text){auto l=new QLabel(text);l->setFixedHeight(19);return l;};
        line->addWidget(sideLabel("L"));
        balance=new QSlider(Qt::Horizontal);balance->setRange(0,20);balance->setValue(10);
        balance->setFixedHeight(19);balance->setTickInterval(10);balance->setTickPosition(QSlider::TicksAbove);
        balance->setStyleSheet("QSlider::handle {background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #8f8f8f,stop:1 #5B5855);border-radius:3px;}");
        balance->setToolTip(tr("Stereo preset balance. Center blends both sides fully."));
        line->addWidget(balance,1);line->addWidget(sideLabel("R"));
        presetSplit->insertWidget(0,presetPanel);
        presetSplit->setCollapsible(0,true);presetSplit->setCollapsible(1,false);
        tools->addSeparator();
        linkSides=tools->addAction(tr("Link L/R"));linkSides->setCheckable(true);linkSides->setChecked(true);
        linkSides->setToolTip(tr("Move both sides of a stereo control together. Turn off to edit them separately."));
        connect(linkSides,SIGNAL(toggled(bool)),this,SLOT(faceTabChanged()));
        animatedPresets=tools->addAction(tr("Enable Animated and Anchored Presets"));
        animatedPresets->setCheckable(true);
        animatedPresets->setChecked(settings.value("AnimationSetEditor/AnimatedPresets",false).toBool());
        animatedPresets->setToolTip(tr("Capture animation in the Motion Editor or pose a character relative to a bone."));
        connect(animatedPresets,SIGNAL(toggled(bool)),this,SLOT(enableAnimatedPresets(bool)));
    }
    ShotPresets shotPresets;
    QSet<int> faceOwners;
    QSet<QString> presetScalars,presetBones;
    QMap<QString,int> presetAxes;
    bool presetPart(const QString &id,int r)const{
        return (selectedParts.value(id)&(r?0x70:0x0e)) &&
               (timeline->mode!=1 || (r?rotations:positions)->isChecked());
    }
    int presetMode=-1,presetParts=-1;
    QMap<int,QVector<CQPresetSlider*> > presetWidgets;
    FacePose selectedPose(const FacePose &pose)const{
        FacePose result;result.name=pose.name;result.parts=selectedParts;
        if(timeline->mode!=1 || scalars->isChecked())
            for(auto i=pose.targets.constBegin();i!=pose.targets.constEnd();++i)
                if(presetScalars.contains(i.key())){
                    auto c=curveFor(i.key());
                    if(c && (timeline->mode || c->model!=-1 || !scenePresetOverride(*c).isEmpty()))
                        result.targets.insert(i.key(),i.value());
                }
        if(timeline->mode)for(int r=0;r<2;++r){
            for(auto i=pose.bones[r].constBegin();i!=pose.bones[r].constEnd();++i)
                if(presetPart(i.key(),r))result.bones[r].insert(i.key(),i.value());
        }
        if(animatedPresets->isChecked() && timeline->mode){
            for(auto a:pose.anchors){
                if(a.moving()){
                    if(timeline->mode!=1)continue;
                    for(auto &tracks:a.motion)
                        for(auto id:tracks.keys())if(!presetPart(id,0) && !presetPart(id,1))tracks.remove(id);
                    if(!a.motion[0].isEmpty())result.anchors.append(a);
                    continue;
                }
                if(timeline->mode!=1 || scalars->isChecked())
                    for(auto i=a.face.constBegin();i!=a.face.constEnd();++i)
                        if(presetScalars.contains(i.key()))result.targets.insert(i.key(),i.value());
                // World-to-local conversion needs a complete pose pair. Apply
                // the position/rotation filter to the resulting local values.
                for(int r=0;r<2;++r)for(auto id:a.world[r].keys())
                    if(!presetPart(id,0) && !presetPart(id,1))a.world[r].remove(id);
                if(!a.world[0].isEmpty())result.anchors.append(a);
            }
        }
        if(timeline->mode==1 && animatedPresets->isChecked()){
            for(int part=0;part<3;++part){
                if(!part && !scalars->isChecked())continue;
                const auto &track=pose.animation[part];
                for(auto it=track.constBegin();it!=track.constEnd();++it)
                    if(part?presetPart(it.key(),part-1):presetScalars.contains(it.key()))
                        result.animation[part].insert(it.key(),it.value());
            }
        }
        return result;
    }
    void syncPresets(bool showBank){
        linkSides->setEnabled(showBank && hasStereo);
        bool rebuild=shotPresets.shot!=s.shotId || shotPresets.version!=UserPresets::revision;
        if(rebuild){
            // Prefer the order of the shot's original animationSets array.
            QList<int> order;
            QMap<QString,int> byId;
            for(auto id:models.keys())byId[s.uid(id)]=id;
            for(auto id:TreeGroups::shotOrder.value(s.uid(s.shotId)))
                if(byId.contains(id) && !order.contains(byId[id]))order<<byId[id];
            for(auto id:models.keys())if(!order.contains(id))order<<id;
            shotPresets.load(order);
            faceGesture=PresetBlend();presetWidgets.clear();
            faceGroup->blockSignals(true);
            while(faceGroup->count()>1){
                auto old=faceGroup->widget(1);faceGroup->removeTab(1);old->deleteLater();
            }
            for(int i=1;i<shotPresets.groups.size();++i){
                const auto &group=shotPresets.groups[i];
                auto page=new QScrollArea;stylePresetPage(page);
                auto label=group.name;int index=faceGroup->addTab(page,label.replace("&","&&"));
                faceGroup->setTabToolTip(index,tr("%1 (%2 presets)").arg(group.name).arg(group.poses.size()));
            }
            faceGroup->setCurrentIndex(qMax(0,UserPresets::find(shotPresets.groups,preferredGroup)));
            faceGroup->blockSignals(false);
        }
        int parts=int(positions->isChecked())+2*int(rotations->isChecked())+4*int(scalars->isChecked());
        if(!rebuild && selectedScalars==presetScalars && selectedParts==presetAxes &&
           presetMode==timeline->mode && presetParts==parts)return;
        presetScalars=selectedScalars;presetAxes=selectedParts;presetMode=timeline->mode;presetParts=parts;
        presetBones.clear();
        for(auto it=presetAxes.constBegin();it!=presetAxes.constEnd();++it)
            if(presetPart(it.key(),0) || presetPart(it.key(),1))presetBones.insert(it.key());
        faceOwners.clear();
        for(const auto &id:presetScalars)if(shotPresets.sceneOwners.contains(id))
            faceOwners.insert(shotPresets.sceneOwners.value(id));
        for(auto id:presetScalars)if(auto log=curveFor(id))if(log->model!=-1 && shotPresets.owners.contains(log->model))
            faceOwners.insert(log->model);
        for(auto id:presetBones){
            auto t=transforms.constFind(id);
            if(t==transforms.constEnd())continue;
            int owner=shotPresets.transformOwners.value(id,t->model);
            if(!shotPresets.owners.contains(owner))continue;
            const auto &book=shotPresets.owners.constFind(owner).value();
            for(int r=0;r<2;++r)
                if(presetPart(id,r) && book.boneNames[r].contains(id))faceOwners.insert(owner);
        }
        // Editing, copying and exporting a group need one unambiguous owner.
        // Capture and playback can span any number of selected characters.
        faceModel=faceOwners.size()==1?*faceOwners.constBegin():-1;
        faceLibrary=shotPresets.owners.value(faceModel);
        createPresetAction->setEnabled(!captureOwners().isEmpty());
        populatePresets();
    }
    void populatePresets(){
        int index=faceGroup->currentIndex();
        if(index<=0 || index>=shotPresets.groups.size())return;
        auto faceScroll=qobject_cast<QScrollArea*>(faceGroup->currentWidget());
        if(!faceScroll)return;
        const auto &poses=shotPresets.groups[index].poses;
        auto &bars=presetWidgets[index];
        if(!faceScroll->widget()){
            auto box=new QWidget;
            auto list=new QVBoxLayout(box);list->setContentsMargins(0,0,0,0);list->setSpacing(2);
            for(int i=0;i<poses.size();++i){
                auto bar=new CQPresetSlider(QString::number(i),poses[i].name);
                bars.append(bar);presetSeparator(list);
                bar->setContextMenuPolicy(Qt::CustomContextMenu);
                connect(bar,SIGNAL(customContextMenuRequested(QPoint)),this,SLOT(facePoseOptions(QPoint)));
                list->addWidget(bar);
                connect(bar,SIGNAL(sliderPressed()),this,SLOT(beginPreset()));
                // CQPresetSlider (paintevent.cpp:79-90) stays enabled. When the
                // press finds nothing to apply it drops the drag: no fill, no edit.
                connect(bar,&QAbstractSlider::sliderPressed,this,[this,bar]{
                    if(!faceGesture.gesture && !timeline->keyBlendActive())bar->finishDrag();
                });
                connect(bar,SIGNAL(valueChanged(int)),this,SLOT(blendPreset(int)));
                connect(bar,SIGNAL(sliderReleased()),this,SLOT(endPreset()));
            }
            presetSeparator(list);list->addStretch();faceScroll->setWidget(box);
        }
        for(int i=0;i<bars.size();++i){
            auto target=selectedPose(poses[i]);
            int count=target.targets.size()+target.bones[0].size()+target.bones[1].size();
            for(auto &track:target.animation)count+=track.size();
            for(auto &a:target.anchors)for(auto id:(a.moving()?a.motion[0].keys():a.world[0].keys()))
                count+=int(presetPart(id,0))+int(presetPart(id,1));
            // rebuildpresetgrouptabs.cpp:191-215 never disables a preset slider.
            bars[i]->setEnabled(true);
            if(!poses[i].anchors.isEmpty() && !poses[i].animated() && !count){
                bars[i]->setToolTip(tr("Enable Animated and Anchored Presets in the gear menu, then select matching transforms in the Motion or Graph Editor."));
                continue;
            }
            if(poses[i].animated() && !count){
                bars[i]->setToolTip(tr("Enable Animated and Anchored Presets in the gear menu, then select matching controls in the Motion Editor."));
                continue;
            }
            bars[i]->setToolTip(count?tr("%1 selected channels. Drag right to blend. Shift for fine adjustments. Right-click for preset options.").arg(count)
                :tr("Select matching controls. Transform presets require the Motion or Graph Editor."));
        }
    }
    void chooseFaceModel(){
        int id=selectedCharacter();
        auto model=models.value(id);
        QTreeWidgetItem *first=nullptr;
        if(model)for(QTreeWidgetItemIterator it(model);*it;++it){
            auto c=curveFor((*it)->data(0,Qt::UserRole+2).toString());
            if(c && c->model==id && c->shot==s.shotId){first=*it;break;}
        }
        if(!first){statusBar()->showMessage(tr("Select a character with editable facial animation channels."),5000);return;}
        pause();showSets();filter->clear();sets->setCurrentItem(model);
        for(auto p=first->parent();p;p=p->parent())p->setExpanded(true);
        selectControl();revealPresets();
        if(!faceGroup->currentIndex() && faceGroup->count()>1)faceGroup->setCurrentIndex(1);
    }
