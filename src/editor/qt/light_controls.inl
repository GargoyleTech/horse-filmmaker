    QPushButton *properties,*deleteLight;
    QString selectedLight;
    int lastLightRevision=-1;
    // writeLights runs before SceneTree::write. A new light that Group
    // Selected Dags moved into a group stays a scene child in the file so
    // the group op finds it where the tree showed it.
    bool lightTreeHookInstalled=(lightsGroupedInTree=[](const QString &id){
        for(const auto &op:SceneTree::edits.ops)if(!op.anchor.isEmpty() && op.members.contains(id))return true;
        return false;
    },true);
    void populateLights(const QMap<QString,QTreeWidgetItem*> &groups){
        for(auto &l:lights){
            if(l.shot!=s.uid(s.shotId))continue;
            auto item=sceneRows.value(l.id,groups.value(l.name));
            if(!item || item->data(0,Qt::UserRole).isValid() || item->data(0,Qt::UserRole+9).isValid())
                item=new QTreeWidgetItem(sets,QStringList()<<l.name);
            putObject(item,l.id);
            item->setIcon(0,icon("light_item"));item->setData(0,Qt::UserRole+9,l.id);
            if(!(l.driven&DriveVisibility))item->setCheckState(0,l.state.visible?Qt::Checked:Qt::Unchecked);
            for(auto &t:transforms)if(t.model==l.handle && t.shot==s.shotId){
                auto child=new QTreeWidgetItem(item,QStringList()<<tr("Light transform"));
                child->setData(0,Qt::UserRole+8,t.id);
            }
            if(pickModel==l.id){restoreSelection=item;pickModel.clear();}
        }
    }
    void showLight(QTreeWidgetItem *it){
        auto row=sets->currentItem();
        selectedLight=row && row->isSelected()?row->data(0,Qt::UserRole+9).toString():QString();
        properties->setVisible(!selectedLight.isEmpty());deleteLight->hide();
        if(selectedLight.isEmpty())return;
        auto l=lights.value(selectedLight);
        properties->setEnabled(true);deleteLight->show();
        selected->setText(row->text(0)+tr("  /  Projected light"));
        weight->hide();reset->hide();value->hide();lens->hide();
    }
    bool lightOption(const SceneLight &light,const QByteArray &attr,FieldKey &key,FieldChange &field){
        key.name=attr;field.type=attr=="texture"?5:4;
        if(!light.added)return fieldRead(light.handle,key,field);
        field.value=field.type==5?light.texture.toUtf8():SessionFile::flag(attr=="volumetric"?light.volumetric:attr=="drawShadowFrustum"?light.frustum:light.uber);
        return true;
    }
    bool changeLightOption(SceneLight l,const QByteArray &attr,const QByteArray &value){
        FieldKey key;FieldChange before;
        if(!lightOption(l,attr,key,before))return false;
        if(before.value==value)return true;
        if(l.added){
            if(attr=="texture")l.texture=QString::fromUtf8(value);
            else if(attr=="volumetric")l.volumetric=value.at(0)!=0;
            else if(attr=="drawShadowFrustum")l.frustum=value.at(0)!=0;
            else if(attr=="uberlight")l.uber=value.at(0)!=0;
            else return false;
            if(!validLight(l))return false;
            auto change=new LightChange(l);change->setText(lightOptionLabel(attr,value));
            history.push(change);return true;
        }
        auto next=before;next.value=value;
        if(!validField(key,next) || !applyField(key,next))return false;
        auto change=new FieldCommand(key,before,next);change->setText(lightOptionLabel(attr,value));
        history.push(change);return true;
    }
    // Undo names from OnSetLightTexture (0x84a30) and 0x1d5fc0/0x1d6080.
    static QString lightOptionLabel(const QByteArray &attr,const QByteArray &value){
        const bool on=!value.isEmpty() && value.at(0)!=0;
        if(attr=="texture")return tr("Set Light Texture");
        if(attr=="drawShadowFrustum")return tr("Toggle Drawing Light Frustum");
        if(attr=="volumetric")return on?tr("Enable Volumetrics"):tr("Disable Volumetrics");
        if(attr=="uberlight")return on?tr("Enable Uberlight"):tr("Disable Uberlight");
        return tr("Edit %1").arg(QString::fromUtf8(attr));
    }
    // CreateAnimationSetAndLight (0x223710) numbers lightN past both the
    // Lights group children and the clip's animation set names, using
    // GenerateUniqueNameIndex (0x35fc10): one more than the highest match,
    // not the first gap. New lights are written into the Lights group.
    QString nextLightName(const QString &shot)const{
        QStringList names;
        for(const auto &node:hierarchy.nodes)if(node.set!=-1)names<<node.label;
        for(const auto &light:lights)if(light.shot==shot){
            const auto parent=hierarchy.nodes.value(light.id).parent;
            const auto group=hierarchy.nodes.value(parent);
            if(light.added || (!parent.isEmpty() && group.folder && group.label=="Lights" && group.parent==hierarchy.root))
                names<<light.name;
        }
        return "light"+QString::number(SceneTree::uniqueNameIndex("light",names,1));
    }
    // SetFOV(camera FOVx, camera FOVx); the element default is 45 degrees.
    static float retailLightFov(float fov){return qIsFinite(fov) && fov>0 && fov<180?fov:45.f;}
    // Retail Create Animation Set for New Light has no dialog: the light copies
    // the shot camera's absolute transform and horizontal FOV and otherwise
    // keeps CDmeProjectedLight's constructed values (0x722fd0), including the
    // shipped CDmeLight intensity of 500 (lightConstructed).
    void createLightAtSceneCamera(){
        pause();
        const auto shot=s.uid(s.shotId);
        if(!modelHosts.contains(shot) || !viewport->available() || s.frame!=shown){
            statusBar()->showMessage(tr("Select a shot with a camera to edit lights."),6000);return;
        }
        SceneLight l;
        l.added=true;l.id=QUuid::createUuid().toRfc4122().toHex();l.shot=shot;
        l.name=nextLightName(shot);
        const auto cam=sceneCameraPose();
        const float fov=retailLightFov(cam.fov);
        l.state={{cam.x,cam.y,cam.z,cam.pitch,cam.yaw,cam.roll,0,0},lightConstructed(0),fov,fov,600,10,255,255,255,true,true};
        const auto host=cameraGroups.value(shot).host;
        CameraPose pose={cam.x,cam.y,cam.z,cam.pitch,cam.yaw,cam.roll,0,0};
        const bool placed=host.shot && host.local(host.shot,pose);
        if(placed)l.state.pose={pose.x,pose.y,pose.z,pose.pitch,pose.yaw,pose.roll,0,0};
        if(!placed || !validLight(l)){
            QMessageBox::warning(this,tr("Light"),tr("Could not add this light to the scene."));return;
        }
        pickModel=l.id;filter->clear();showSets();
        history.push(new LightChange(l));
        if(!lights.contains(l.id))QMessageBox::warning(this,tr("Light"),tr("Could not add this light to the scene."));
    }
    void lightDialog(bool create){
        pause();
        if(!modelHosts.contains(s.uid(s.shotId)) || !viewport->available() || s.frame!=shown){
            statusBar()->showMessage(tr("Select a shot with a camera to edit lights."),6000);return;
        }
        SceneLight l;
        if(create){
            l.added=true;l.id=QUuid::createUuid().toRfc4122().toHex();l.shot=s.uid(s.shotId);
            l.name=nextLightName(l.shot);
            auto cam=viewport->currentPose();
            const float fov=retailLightFov(sceneCameraPose().fov);
            l.state={{cam.x,cam.y,cam.z,cam.pitch,cam.yaw,cam.roll,0,0},lightConstructed(0),fov,fov,600,10,255,255,255,true,true};
        }else{
            if(!lights.contains(selectedLight))return;
            l=lights.value(selectedLight);
        }
        QDialog dialog(this);dialog.setWindowTitle(create?tr("New Light"):l.name);
        auto &p=l.state;auto &v=p.pose;
        QFormLayout form(&dialog);
        auto field=[&](QString text,float value,double min,double max){
            auto box=new PropertyNumbers::Decimal;box->setRange(min,max);box->setDecimals(4);
            box->setValue(value);form.addRow(text,box);return box;
        };
        auto power=field(tr("Intensity"),p.intensity,0,10000);power->setSingleStep(.1);
        power->setEnabled(!(l.driven&DriveIntensity));
        auto r=field(tr("Red"),p.red,0,255),g=field(tr("Green"),p.green,0,255),b=field(tr("Blue"),p.blue,0,255);
        for(auto c:{r,g,b}){c->setDecimals(0);c->setEnabled(!(l.driven&DriveColor));}
        auto chip=new QPushButton;
        form.addRow(tr("Light Color"),chip);
        chip->setEnabled(r->isEnabled());
        if(l.driven&DriveColor){
            auto sampled=lightSample(lightChannels(l.id));
            if(sampled.isValid()){
                r->setValue(sampled.red());g->setValue(sampled.green());b->setValue(sampled.blue());
            }else chip->hide();
        }
        auto rgb=[=]{return QColor(int(r->value()),int(g->value()),int(b->value()));};
        auto refresh=[=]{showLightChip(chip,rgb());};
        refresh();
        for(auto box:{r,g,b})connect(box,&QDoubleSpinBox::valueChanged,&dialog,refresh);
        connect(chip,&QPushButton::clicked,&dialog,[&]{
            ElementColors::ColorEditor picker(&dialog,rgb(),tr("Light Color"),false,
                power->isEnabled()?power->value():-1,power->maximum());
            if(picker.exec()!=QDialog::Accepted)return;
            auto color=picker.resultColor();
            if(power->isEnabled())power->setValue(picker.resultPower());
            r->setValue(color.red());g->setValue(color.green());b->setValue(color.blue());
        });
        CameraPose evaluated={};float currentY=0;
        const bool sampled=!create && QtLightPose(l.handle,evaluated,&currentY);
        auto horizontal=field(tr("Horizontal FOV"),sampled?evaluated.fov:p.fov,.0001,179.9999);
        auto vertical=field(tr("Vertical FOV"),sampled?currentY:p.vertical,.0001,179.9999);
        for(auto box:{horizontal,vertical})box->setSuffix(tr("\u00b0"));
        horizontal->setEnabled(!(l.driven&DriveHorizontal));vertical->setEnabled(!(l.driven&DriveVertical));
        const double initialHorizontal=horizontal->value(),initialVertical=vertical->value();
        QCheckBox linkFov(tr("Link FOV values"));
        linkFov.setEnabled(horizontal->isEnabled() && vertical->isEnabled());
        linkFov.setChecked(create && initialHorizontal==initialVertical && linkFov.isEnabled());
        form.addRow(&linkFov);
        connect(horizontal,&QDoubleSpinBox::valueChanged,&dialog,[&](double value){if(linkFov.isChecked())vertical->setValue(value);});
        connect(vertical,&QDoubleSpinBox::valueChanged,&dialog,[&](double value){if(linkFov.isChecked())horizontal->setValue(value);});
        QCheckBox preserveAspect(tr("Preserve beam aspect ratio"));
        preserveAspect.setEnabled(horizontal->isEnabled() && vertical->isEnabled());
        preserveAspect.setToolTip(tr("Keep the projected beam's width-to-height ratio when changing either FOV."));
        form.addRow(&preserveAspect);
        // The projected beam's dimensions are proportional to tan(half FOV),
        // not to the angles themselves.
        constexpr double radians=3.14159265358979323846/180.0;
        double beamAspect=1;
        bool adjustingAspect=false;
        connect(&preserveAspect,&QCheckBox::toggled,&dialog,[&](bool on){
            if(!on)return;
            linkFov.setChecked(false);
            beamAspect=std::tan(horizontal->value()*radians/2)/std::tan(vertical->value()*radians/2);
        });
        connect(&linkFov,&QCheckBox::toggled,&dialog,[&](bool on){if(on)preserveAspect.setChecked(false);});
        connect(&linkFov,&QCheckBox::toggled,&dialog,[&](bool on){if(on)vertical->setValue(horizontal->value());});
        auto adjustAspect=[&](QDoubleSpinBox *source,QDoubleSpinBox *target,bool sourceHorizontal){
            if(!preserveAspect.isChecked() || adjustingAspect)return;
            adjustingAspect=true;
            const double ratio=sourceHorizontal?beamAspect:1/beamAspect;
            double desired=2*std::atan(std::tan(source->value()*radians/2)/ratio)/radians;
            target->setValue(desired);
            // If the other angle reached its limit, constrain the edited angle too.
            if(desired<target->minimum() || desired>target->maximum())
                source->setValue(2*std::atan(std::tan(target->value()*radians/2)*ratio)/radians);
            adjustingAspect=false;
        };
        connect(horizontal,&QDoubleSpinBox::valueChanged,&dialog,[&](double){adjustAspect(horizontal,vertical,true);});
        connect(vertical,&QDoubleSpinBox::valueChanged,&dialog,[&](double){adjustAspect(vertical,horizontal,false);});
        bool openSet=false;
        if(l.driven){
            auto jump=new QPushButton(tr("Apply and Show Animation Set"));
            jump->setToolTip(tr("Apply changes and select this light to edit its animated controls."));
            jump->setObjectName("ShowLightAnimationSet");jump->setAutoDefault(false);
            form.addRow(jump);
            connect(jump,&QPushButton::clicked,&dialog,[&]{openSet=true;dialog.accept();});
        }
        auto nearZ=field(tr("Near distance"),p.nearZ,.01,100000),farZ=field(tr("Far distance"),p.distance,1,100000);
        nearZ->setEnabled(!(l.driven&DriveNear));farZ->setEnabled(!(l.driven&DriveFar));
        QCheckBox shadows(tr("Cast shadows"));shadows.setEnabled(!(l.driven&DriveShadow));shadows.setChecked(p.shadows);form.addRow(&shadows);
        QDoubleSpinBox *xyz[6]={};
        float *values[]={&v.x,&v.y,&v.z,&v.pitch,&v.yaw,&v.roll};
        const char *labels[]={"X","Y","Z","Pitch","Yaw","Roll"};
        QCheckBox match(tr("Use current primary viewport pose"));
        if(create){
            for(int i=0;i<6;++i)xyz[i]=field(tr(labels[i]),*values[i],-100000,100000);
            form.addRow(&match);
        }
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);form.addRow(&buttons);
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        const double oldPower=power->value(),oldNear=nearZ->value(),oldFar=farZ->value();
        if(dialog.exec()!=QDialog::Accepted)return;
        if(r->isEnabled()){p.red=r->value();p.green=g->value();p.blue=b->value();}
        if(power->isEnabled() && power->value()!=oldPower)p.intensity=power->value();
        if(horizontal->isEnabled() && horizontal->value()!=initialHorizontal)p.fov=horizontal->value();
        if(vertical->isEnabled() && vertical->value()!=initialVertical)p.vertical=vertical->value();
        if(farZ->isEnabled() && farZ->value()!=oldFar)p.distance=farZ->value();
        if(nearZ->isEnabled() && nearZ->value()!=oldNear)p.nearZ=nearZ->value();
        if(shadows.isEnabled())p.shadows=shadows.isChecked();
        if(create){
            for(int i=0;i<6;++i)*values[i]=xyz[i]->value();
            if(match.isChecked()){
                auto cam=viewport->currentPose();
                v={cam.x,cam.y,cam.z,cam.pitch,cam.yaw,cam.roll,0,0};
            }
            const auto host=cameraGroups.value(l.shot).host;
            CameraPose pose={v.x,v.y,v.z,v.pitch,v.yaw,v.roll,0,0};
            if(!host.shot || !host.local(host.shot,pose))return;
            v={pose.x,pose.y,pose.z,pose.pitch,pose.yaw,pose.roll,0,0};
        }
        if(!validLight(l)){QMessageBox::warning(this,tr("Light"),tr("Check the near and far distances."));return;}
        if(create){pickModel=l.id;filter->clear();showSets();}
        auto existing=lights.constFind(l.id);
        if(create || (existing!=lights.cend() && memcmp(&existing->state,&l.state,sizeof l.state)))
            history.push(new LightChange(l));
        if(openSet && lights.contains(l.id)){
            filter->clear();showSets();
            auto row=sceneRows.value(l.id);
            if(!row)for(QTreeWidgetItemIterator it(sets);*it;++it)
                if((*it)->data(0,Qt::UserRole+9).toString()==l.id){row=*it;break;}
            if(row){
                for(auto parent=row->parent();parent;parent=parent->parent())parent->setExpanded(true);
                row->setExpanded(true);sets->setCurrentItem(row,0,QItemSelectionModel::ClearAndSelect);
                sets->scrollToItem(row);sets->setFocus();
            }
        }
        if(!lights.contains(l.id))QMessageBox::warning(this,tr("Light"),tr("Could not add this light to the scene."));
    }
