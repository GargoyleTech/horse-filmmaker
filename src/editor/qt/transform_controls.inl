    QString currentTransform;
    QPushButton *keyPose,*unkeyPose,*cameraMatch;
    QLabel *driverInfo;
    QPushButton *lookThrough,*straightAhead;
    QString pendingTarget;
    QString eyeTransform(int model)const{
        for(const auto &t:transforms)if(t.shot==s.shotId && t.model==model && t.bone==-2)return t.id;
        return {};
    }
    int selectedCharacter()const{
        auto it=sets->currentItem();
        while(it && !it->data(0,Qt::UserRole).isValid())it=it->parent();
        return it?it->data(0,Qt::UserRole).toInt():-1;
    }
    void selectEyes(){
        pause();int handle=selectedCharacter();
        QString t=eyeTransform(handle);
        if(!t.isEmpty()){pickControl(t);return;}
        auto id=s.uid(handle);
        if(!models.contains(handle) || !eyeCandidate(id) || attachedEyes.contains(id)){
            statusBar()->showMessage(tr("Select a recorded character with eye controllers and no existing eye rig."),6000);return;
        }
        history.beginMacro(tr("Create View Target"));
        history.push(new AddViewTarget(id));
        pendingTarget=eyeTransform(handle);
        if(!pendingTarget.isEmpty() && s.frame==shown){
            auto &t=transforms[pendingTarget];auto motion=t.part(0);ModelPose pos={};
            if(motion && motion->keys.size()==1 && ahead(t,pos)){
                auto keys=motion->keys;
                keys[0].v[0]=pos.x;keys[0].v[1]=pos.y;keys[0].v[2]=pos.z;
                history.push(new TransformCommand(motion,keys));
            }
        }
        history.endMacro();
        if(pendingTarget.isEmpty())statusBar()->showMessage(tr("Could not create a view target for this model."),5000);
        else{filter->clear();showSets();}
    }
    bool ahead(const TransformData &t,ModelPose &out)const{
        auto point=eyePoints.constFind(t.model);if(point==eyePoints.constEnd())return false;
        auto v=point->straight;
        CameraPose world={float(v.x()),float(v.y()),float(v.z()),0,0,0,0,0};
        return t.ref.local(t.ref.dag,world,out);
    }
    void placeEyeTarget(bool straight){
        pause();auto i=transforms.constFind(currentTransform);
        if(i==transforms.constEnd() || i->bone!=-2 || s.frame!=shown || !i->part(0))return;
        auto camera=viewport->currentPose();
        ModelPose p={};
        if(straight && !ahead(i.value(),p)){
            statusBar()->showMessage(tr("No editable eyes attachment is visible at this frame."),5000);return;
        }
        if(!straight && !i->ref.local(i->ref.dag,camera,p)){
            statusBar()->showMessage(tr("Cannot move a constrained view target."),5000);return;
        }
        putSample(history,i->part(0),p);
    }
    void initTransformControls(QGridLayout *grid){
        driverInfo=new QLabel;grid->addWidget(driverInfo,6,0,1,2);
        keyPose=new QPushButton(tr("Set key"));grid->addWidget(keyPose,7,0);
        unkeyPose=new QPushButton(tr("Remove key"));grid->addWidget(unkeyPose,7,1);
        cameraMatch=new QPushButton(tr("Copy Work Camera transform"));grid->addWidget(cameraMatch,8,0,1,2);
        lookThrough=new QPushButton(tr("Move View Target to Camera"));grid->addWidget(lookThrough,9,0,1,2);
        connect(lookThrough,SIGNAL(clicked()),this,SLOT(lookAtCamera()));
        straightAhead=new QPushButton(tr("Look Straight Ahead"));grid->addWidget(straightAhead,10,0,1,2);
        connect(straightAhead,SIGNAL(clicked()),this,SLOT(lookAhead()));
        grid->setRowStretch(11,1);
        connect(keyPose,SIGNAL(clicked()),this,SLOT(setTransformKey()));
        connect(unkeyPose,SIGNAL(clicked()),this,SLOT(removeTransformKey()));
        connect(cameraMatch,SIGNAL(clicked()),this,SLOT(matchWork()));
    }
    void populateTransforms(){
        const auto &group=cameraGroups.value(s.uid(s.shotId));
        for(const auto &c:group.cameras){
            if(c.transform.isEmpty())continue;
            auto camera=sceneRows.value(c.id);
            if(!camera)for(int i=0;i<sets->topLevelItemCount();++i){
                auto row=sets->topLevelItem(i);
                if(row->text(0)==c.name && objectId(row).isEmpty()){camera=row;break;}
            }
            if(!camera){camera=new QTreeWidgetItem(QStringList()<<c.name);sets->insertTopLevelItem(0,camera);}
            putObject(camera,c.id);
            camera->setIcon(0,icon("camera_item"));
            auto item=new QTreeWidgetItem(camera,QStringList()<<tr("Transform"));
            item->setData(0,Qt::UserRole+8,c.transform);
        }
        for(const auto &t:transforms)if(t.shot==s.shotId && (t.bone==-1 || t.bone==QtDagBone)){
            const auto id=s.uid(t.model);
            auto owner=sceneRows.value(id);
            if(!owner || !hierarchy.nodes.value(id).dagSet)continue;
            auto parent=controlGroup(owner,boneFolders.value(t.id));
            auto item=new QTreeWidgetItem(QStringList()<<t.name);
            if(t.bone==-1)parent->insertChild(0,item);else parent->addChild(item);
            item->setData(0,Qt::UserRole+8,t.id);
        }
        QTreeWidgetItem *otherRig=nullptr;
        QMultiMap<QString,const TransformData*> rig;
        for(auto &t:transforms)if(t.shot==s.shotId && t.bone==-3)rig.insert(t.name.toLower(),&t);
        for(auto t:rig){
            auto model=models.value(t->model);
            QTreeWidgetItem *parent=nullptr;
            if(model)parent=controlGroup(model,boneFolders.value(t->id,ControlFolder{tr("Rig")}));
            else{
                if(!otherRig)otherRig=new QTreeWidgetItem(sets,QStringList()<<tr("Rig Controls"));
                parent=otherRig;
            }
            auto child=new QTreeWidgetItem(parent,QStringList()<<t->name);
            child->setData(0,Qt::UserRole+8,t->id);
            child->setToolTip(0,tr("Rig handle %1").arg(t->name));
        }
        QMultiMap<int,const TransformData*> order;
        for(const auto &t:transforms)if(t.shot==s.shotId && t.model!=-1 && t.bone!=-3 && (t.bone==-2 || !addedModels.contains(s.uid(t.model))) && models.contains(t.model))order.insert(t.bone,&t);
        for(auto t:order){
            auto model=models[t->model];
            if(t->bone==-2){
                auto group=controlGroup(model,boneFolders.value(t->id,resolveFolder("viewTarget")));
                auto item=new QTreeWidgetItem(QStringList()<<tr("View Target"));
                group->insertChild(0,item);item->setData(0,Qt::UserRole+8,t->id);
                if(pendingTarget==t->id){restoreSelection=item;pendingTarget.clear();}
                continue;
            }
            if(t->bone<0){
                auto item=new QTreeWidgetItem(QStringList()<<tr("Root transform"));
                model->insertChild(0,item);item->setData(0,Qt::UserRole+8,t->id);continue;
            }
            QString name=t->name;
            if(name.contains('(') && name.endsWith(')')){name=name.section('(',1);name.chop(1);}
            auto item=new QTreeWidgetItem(controlGroup(model,boneFolders.value(t->id,resolveFolder(name,true))),QStringList()<<name);
            item->setData(0,Qt::UserRole+8,t->id);
        }
        // rig_biped_simple.py hides Body, Arms, Legs, Unknown, Other and Root
        // while attached (hiddenGroups). The rows return when the rig is
        // detached and the tree is rebuilt; Show Hidden still lists them.
        for(auto it=models.constBegin();it!=models.constEnd();++it){
            auto model=it.value();
            if(!model || !Biped::hidesGroups(s.uid(it.key())))continue;
            for(int i=0;i<model->childCount();++i){
                auto row=model->child(i);
                if(!Biped::hiddenGroup(row->data(0,Qt::UserRole+3).toString()))continue;
                row->setData(0,TreeGroups::HiddenRole,true);
                if(!hiddenControls->isChecked()){
                    row->setData(0,TreeGroups::SuppressedRole,true);
                    row->setHidden(true);
                }
            }
        }
    }
    bool showTransform(QTreeWidgetItem *it){
        QString key=it?it->data(0,Qt::UserRole+8).toString():QString();
        bool change=currentTransform!=key;
        currentTransform=key;
        bool show=transforms.contains(key);
        driverInfo->setVisible(show);keyPose->setVisible(show);unkeyPose->setVisible(show);
        cameraMatch->hide();lookThrough->hide();straightAhead->hide();
        if(!show){for(auto box:coords)box->setEnabled(true);return false;}
        settingPose=true;
        weight->hide();value->hide();lens->hide();reset->hide();poseBox->setVisible(transformDetails->isChecked());
        skin->hide();part->hide();groups->hide();removeModel->hide();resetBone->hide();
        auto &t=transforms[key];
        ModelPose p={};t.ref.sample(t.ref.transform,p);
        float v[]={p.x,p.y,p.z,p.pitch,p.yaw,p.roll};
        bool canMatch=true;
        const int mask=selectedParts.value(key,0x7e);
        for(int i=0;i<2;++i){
            auto m=t.part(i);
            bool available=m && s.frame==shown;
            for(int k=i*3;k<i*3+3;++k){
                if(change || !coords[k]->hasFocus() || lastRevision!=s.revision)coords[k]->setValue(v[k]);
                bool selected=false;
                for(int bit=0;bit<6;++bit)if(componentAxis(bit)==k && (mask&(2<<bit)))selected=true;
                coords[k]->setEnabled(available && selected);
            }
            canMatch&=available;
        }
        updateAxisKeys();
        bool light=false;
        for(const auto &l:lights)if(l.handle==t.model){light=true;break;}
        straightAhead->setVisible(t.bone==-2);straightAhead->setEnabled(s.frame==shown && t.part(0));
        lookThrough->setVisible(t.bone==-2);lookThrough->setEnabled(s.frame==shown && t.part(0) && viewport->available());
        cameraMatch->setVisible(t.model==-1 || light);cameraMatch->setEnabled(hasWork && canMatch);
        selected->setText(it->text(0)+tr("  /  Local transform"));settingPose=false;
        return true;
    }
    void transformEdit(int action){
        if(settingPose || syncing || !transforms.contains(currentTransform) || s.frame!=shown)return;
        pause();
        auto &t=transforms[currentTransform];ModelPose p={};
        t.ref.sample(t.ref.transform,p);
        if(action==3 && (!hasWork || !t.ref.local(t.ref.dag,workPose,p))){
            statusBar()->showMessage(tr("The Work Camera cannot be applied to this parent."),5000);return;
        }
        if(action==0){
            int axis=-1;
            for(int i=0;i<6;++i)if(sender()==coords[i])axis=i;
            if(axis<0)return;
            auto m=t.part(axis/3);if(!m)return;
            if(!(tools3d.channelParts(currentTransform)&(2<<axis)))return;
            const float number=float(coords[axis]->value());
            if(m->animated && timeline->mode)axisMenu->setCurrentIndex(axis);
            transformEntry(axis/3,nullptr,axis<3?axis:(axis+1)%3,number);
            return;
        }
        if(action==3 && (!t.part(0) || !t.part(1)))return;
        const int parts=tools3d.channelParts(t.id);
        if(action==1 || action==2){
            if(!timeline->poseBookmarks(t,parts,action==2))
                statusBar()->showMessage(tr("Could not edit the selected transform keys together."),5000);
            return;
        }
        history.beginMacro(tr("Copy Work Camera"));
        for(int i=0;i<2;++i)putSample(history,t.part(i),p);
        history.endMacro();
    }
