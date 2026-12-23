    bool editableModel()const{
        return faceModel!=-1 && faceLibrary.model==faceModel && faceLibrary.shot==s.shotId &&
            shotPresets.writable(faceModel);
    }
    void changePresets(const UserPresets::Groups &groups,QString title,QString focus){
        preferredGroup=focus;
        history.push(new UserPresets::Change(shotPresets.ownerId(faceModel),groups,title));
        selectControl();
    }
    void warnPreset(const QString &text){QMessageBox::warning(this,tr("Presets"),text);}
#include "faceposer_import.inl"
    // Use local channel samples, never the world-space manipulator pose.
    // A sparse capture compares to each model's actual reference transform.
    void captureTransforms(const FaceLibrary &lib,UserPresets::Pose &pose,bool sparse,bool updating=false){
        QMap<int,AddedModel> defaults;
        for(int r=0;r<2;++r)for(auto it=lib.boneNames[r].constBegin();it!=lib.boneNames[r].constEnd();++it){
            if(updating?!pose.bones[r].contains(it.value()):!presetPart(it.key(),r))continue;
            auto t=transforms.constFind(it.key());
            if(t==transforms.constEnd() || t->shot!=s.shotId || currentLink(t->id).flags)continue;
            auto m=t->part(r);if(!m || !m->animated)continue;
            auto fallback=motions[staticId(t->id,r)].base.first();
            auto value=Procedural::sample(m->keys,r?4:3,m->tick(),fallback);
            if(m->log.below && (m->keys.isEmpty() || value.tick<m->keys.first().tick || value.tick>m->keys.last().tick))
                if(!m->log.below(m->log,value.tick,value.v))continue;
            if(sparse){
                auto neutral=fallback;controlDefault(*t,r,neutral,defaults);
                if(r){
                    float dot=0;for(int i=0;i<4;++i)dot+=neutral.v[i]*value.v[i];
                    if(qAbs(dot)>.9999999f)continue;
                }else if(qAbs(value.v[0]-neutral.v[0])<.00001f && qAbs(value.v[1]-neutral.v[1])<.00001f &&
                         qAbs(value.v[2]-neutral.v[2])<.00001f)continue;
            }
            QByteArray data(reinterpret_cast<const char*>(value.v),r?16:12);
            if(UserPresets::validBone(r,data))pose.bones[r].insert(it.value(),data);
        }
    }
    QList<int> captureOwners()const{
        QList<int> result;
        for(int owner:faceOwners){
            auto uid=shotPresets.ownerId(owner);
            if(!shotPresets.writable(owner))continue;
            if(Biped::known(uid))continue;
            bool locked=false;
            for(auto &t:transforms)if(t.shot==s.shotId && shotPresets.transformOwners.value(t.id,t.model)==owner && currentLink(t.id).flags){locked=true;break;}
            if(!locked)result<<owner;
        }
        return result;
    }
    // Capture each owner's data once per option change. The table and
    // undo commands use the same pose, including its complete channel mask.
    QString preparePresetPose(int owner,UserPresets::Pose &pose,bool sparse,const UserPresets::Pose *source,bool animated,QString anchor){
        auto lib=shotPresets.owners.value(owner);
        const QString label="Preview";
        if(source)pose=*source;
        else if(animated){
            pose.name=label;
            auto error=captureAnimated(lib,pose);if(!error.isEmpty())return error;
        }else{
            QStringList missing;
            pose=lib.capture(label,sparse,&missing);
            if(timeline->mode!=1 || scalars->isChecked())for(const auto &id:missing)
                if(presetScalars.contains(id))return tr("Cannot store %1 in the normalized preset range. Adjust the value or deselect this control.").arg(curveFor(id)->name);
        }
        if(!source && !animated)for(auto w=pose.weights.begin();w!=pose.weights.end();){
            if((timeline->mode==1 && !scalars->isChecked()) || !presetScalars.contains(lib.channels.value(w.key().toLower())))
                w=pose.weights.erase(w);
            else ++w;
        }
        if(!anchor.isEmpty()){
            pose.anchor=anchor;
            auto error=animated?captureMovingAnchor(lib,pose):captureAnchored(lib,pose);if(!error.isEmpty())return error;
        }else if(!source && !animated)captureTransforms(lib,pose,sparse);
        pose.id.clear();
        return {};
    }
    QString presetDestination(int owner,const QString &category,const QString &label)const{
        if(category.isEmpty())return {};
        auto uid=shotPresets.ownerId(owner);
        auto lib=shotPresets.owners.value(owner);
        auto book=UserPresets::current(uid);
        int i=UserPresets::find(book,category);
        if(UserPresets::find(UserPresets::protectedGroups.value(uid),category)>=0 ||
           (i<0 && (lib.groupIndex(category)>=0 || lib.hasMounted(category))) ||
           (i>=0 && book[i].readOnly))return tr("Read-only group");
        if(i>=0 && !book[i].visible)return tr("Hidden group");
        if(i>=0 && UserPresets::find(book[i].poses,label)>=0)return tr("Preset already exists");
        return {};
    }
    void newPresetDialog(const UserPresets::Pose *source=nullptr){
        Floating::finish(history);
        pause();
        UserPresets::Pose sourceCopy;
        if(source){sourceCopy=*source;source=&sourceCopy;}
        auto owners=source?QList<int>()<<faceModel:captureOwners();
        if(!source && !owners.isEmpty() && owners.size()!=faceOwners.size())
            QMessageBox::warning(this,tr("Create Preset Warning"),
                tr("Skipping animation sets with locked controls or rigs on them."));
        if(owners.isEmpty()){warnPreset(tr("Select editable controls without locked transforms or rigs."));return;}
        // CQCreatePresetDialog (0xe5750). Only the blank first item accepts
        // a new group name. Existing names are destinations, not rename fields.
        QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        dialog.setObjectName("CreatePresetDialog");dialog.setWindowTitle(tr("Create New Preset"));
        dialog.resize(243,93);
        QFormLayout fields(&dialog);fields.setObjectName("formLayout");
        fields.setSizeConstraint(QLayout::SetFixedSize);
        QLineEdit name(source?source->name:QString());name.setMaxLength(256);name.selectAll();
        name.setObjectName("presetLineEdit");fields.addRow(tr("Preset Name"),&name);
        QComboBox group;group.setObjectName("groupComboBox");group.setInsertPolicy(QComboBox::NoInsert);
        group.addItem(QString());
        for(int owner:owners)for(auto &g:UserPresets::current(shotPresets.ownerId(owner)))
            if(g.visible && !g.readOnly && group.findText(g.name,Qt::MatchFixedString)<0)group.addItem(g.name);
        group.setEditable(true);group.lineEdit()->setMaxLength(256);
        fields.addRow(tr("Preset Group"),&group);
        // Retail form (CreatePresetDialog.ui) names both row labels.
        if(auto l=fields.labelForField(&name))l->setObjectName("presetLabel");
        if(auto l=fields.labelForField(&group))l->setObjectName("groupLabel");
        QCheckBox sparse(tr("Only controls away from their default"));
        QCheckBox animated(tr("Capture animation in the time selection"));
        animated.setToolTip(tr("Keep timing relative to the playhead. Requires the Motion Editor."));
        animated.setEnabled(timeline->mode==1);
        connect(&animated,SIGNAL(toggled(bool)),&sparse,SLOT(setDisabled(bool)));
        QComboBox anchor;
        anchor.addItem(tr("Local transforms"));
        if(!source){
            for(auto id:presetBones){
                int mask=selectedParts.value(id);
                if((mask&0x0e && (mask&0x0e)!=0x0e) || (mask&0x70 && (mask&0x70)!=0x70)){
                    fields.addRow(new QLabel(tr("Presets store complete vectors or rotations.\nBlending affects the selected axes.")));
                    break;
                }
            }
            if(owners.size()!=faceOwners.size())fields.addRow(new QLabel(tr("Locked or non-editable sets will be skipped.")));
            fields.addRow(&sparse);
            if(animatedPresets->isChecked()){
                fields.addRow(&animated);
                if(owners.size()==1 && !presetBones.isEmpty() && timeline->mode){
                    const auto &lib=shotPresets.owners.constFind(owners.first()).value();
                    QStringList names=lib.boneNames[0].values();names.sort();
                    for(auto name:names)if(anchorDag(lib.pairId(name)))anchor.addItem(name,name);
                    if(anchor.count()>1){
                        fields.addRow(tr("Anchor"),&anchor);
                        anchor.setToolTip(tr("Store position and rotation in world space. With animation enabled, the pose follows the moving anchor. Blending affects only the selected components."));
                    }
                }
            }
        }
        // Preserve the opening owner identity even if a modal event rebuilds
        // the shot library and reuses a negative camera or light token.
        const auto shot=s.uid(s.shotId);
        const int frame=s.frame;
        auto title=[&](int owner){
            auto text=shotPresets.sceneNames.value(owner);
            if(text.isEmpty() && models.value(owner))text=models.value(owner)->text(0);
            return text.isEmpty()?shotPresets.ownerId(owner):text;
        };
        auto listed=source?owners:faceOwners.values();
        std::sort(listed.begin(),listed.end(),[&](int a,int b){
            int cmp=QString::localeAwareCompare(title(a),title(b));return cmp?cmp<0:a<b;
        });
        QMap<int,QString> ids,errors;
        QMap<int,UserPresets::Pose> poses;
        QTreeWidget targets;
        targets.setObjectName("presetTargets");targets.setRootIsDecorated(false);
        targets.setSelectionMode(QAbstractItemView::NoSelection);
        targets.setHeaderLabels({tr("Animation set"),tr("Values"),tr("Position"),tr("Rotation"),tr("Destination")});
        targets.setAlternatingRowColors(true);
        targets.setFixedSize(510,32+qMin(7,int(listed.size()))*23);
        for(int col=1;col<=3;++col)targets.header()->setSectionResizeMode(col,QHeaderView::ResizeToContents);
        targets.setColumnWidth(0,150);
        QMap<int,QTreeWidgetItem*> rows;
        for(int owner:listed){
            ids[owner]=shotPresets.ownerId(owner);
            auto row=rows[owner]=new QTreeWidgetItem(&targets);
            row->setText(0,title(owner));row->setToolTip(0,title(owner)+"\n"+ids[owner]);
            row->setData(0,Qt::UserRole,owner);
            if(!owners.contains(owner)){
                row->setText(4,tr("Locked or unavailable"));row->setDisabled(true);
            }else row->setCheckState(0,Qt::Checked);
            for(int col=1;col<=3;++col)row->setTextAlignment(col,Qt::AlignCenter);
        }
        fields.addRow(&targets);
        QLabel summary;summary.setWordWrap(true);summary.setTextFormat(Qt::PlainText);
        summary.setFixedWidth(510);fields.addRow(&summary);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        buttons.setObjectName("buttonBox");
        fields.addRow(&buttons);
        auto checked=[&]{
            QList<int> result;
            for(int owner:listed)if(rows[owner]->checkState(0)==Qt::Checked)result<<owner;
            return result;
        };
        auto scopeValid=[&]{
            if(s.shotId==-1 || shot!=s.uid(s.shotId) || s.frame!=frame)return false;
            auto eligible=source?QList<int>{faceModel}:captureOwners();
            for(int owner:owners)
                if(!eligible.contains(owner) || !shotPresets.writable(owner) || ids.value(owner)!=shotPresets.ownerId(owner))return false;
            return true;
        };
        auto validate=[&]{
            QSignalBlocker lock(&targets);
            const auto label=name.text().trimmed(),category=group.currentText().trimmed();
            int ready=0;
            QString conflict;
            for(int owner:listed){
                auto row=rows[owner];if(row->isDisabled())continue;
                bool on=row->checkState(0)==Qt::Checked;
                const auto &pose=poses[owner];
                auto problem=errors.value(owner);
                bool empty=pose.empty() && !source;
                if(problem.isEmpty() && !empty)problem=presetDestination(owner,category,label);
                if(problem.isEmpty() && source && pose.empty() && !label.isEmpty()){
                    auto copy=pose;copy.name=label;
                    if(!UserPresets::validPose(copy))problem=tr("Invalid preset data");
                }
                if(on && !problem.isEmpty() && conflict.isEmpty())conflict=title(owner)+" "+QChar(0x2014)+" "+problem;
                if(on && problem.isEmpty() && !empty)++ready;
                auto text=!on?tr("Excluded"):!problem.isEmpty()?problem:empty?tr("No values to save"):
                    category.isEmpty()?tr("Choose group"):UserPresets::find(UserPresets::current(ids[owner]),category)<0?
                    tr("New group"):tr("Existing group");
                row->setText(4,text);row->setToolTip(4,text);
                row->setForeground(4,on && (!problem.isEmpty() || empty)?QBrush(QColor(255,187,99)):QBrush());
            }
            if(conflict.isEmpty() && !ready)conflict=checked().isEmpty()?tr("Select an animation set."):
                tr("No matching controls. Try including controls at their defaults.");
            summary.setText(conflict.isEmpty()?tr("Will save to %1 of %2 animation sets.").arg(ready).arg(listed.size()):conflict);
            buttons.button(QDialogButtonBox::Ok)->setEnabled(conflict.isEmpty() &&
                UserPresets::validName(label) && UserPresets::validName(category));
        };
        auto prepare=[&]{
            QSignalBlocker lock(&targets);
            if(!scopeValid()){summary.setText(tr("The selection changed. Reopen Create Preset."));buttons.button(QDialogButtonBox::Ok)->setEnabled(false);return;}
            for(int owner:owners){
                auto &pose=poses[owner];pose=UserPresets::Pose();
                errors[owner]=preparePresetPose(owner,pose,sparse.isChecked(),source,animated.isChecked(),
                    anchor.currentData().toString());
                if(errors[owner].isEmpty() && !pose.empty() && !UserPresets::validPose(pose))
                    errors[owner]=tr("Invalid preset data");
                for(int part=0;part<3;++part){
                    int count=pose.animated()?pose.animation[part].size():part?pose.bones[part-1].size():pose.weights.size();
                    rows[owner]->setText(part+1,QString::number(count));
                }
            }
            validate();
        };
        connect(&targets,&QTreeWidget::itemChanged,&dialog,validate);
        connect(&sparse,&QCheckBox::toggled,&dialog,prepare);
        connect(&animated,&QCheckBox::toggled,&dialog,prepare);
        connect(&anchor,&QComboBox::currentIndexChanged,&dialog,prepare);
        connect(&group,&QComboBox::currentIndexChanged,&dialog,[&](int i){
            group.setEditable(i==0);
            if(auto edit=group.lineEdit())edit->setMaxLength(256);
            validate();
        });
        connect(&group,&QComboBox::editTextChanged,&dialog,validate);
        connect(&name,&QLineEdit::textChanged,&dialog,validate);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,[&]{
            if(!scopeValid()){dialog.reject();return;}
            validate();if(buttons.button(QDialogButtonBox::Ok)->isEnabled())dialog.accept();
        });
        prepare();name.setFocus();
        if(dialog.exec()!=QDialog::Accepted || !scopeValid())return;
        const auto label=name.text().trimmed(),category=group.currentText().trimmed();
        UserPresets::Books books;
        for(int owner:checked()){
            auto pose=poses.value(owner);if(!source && pose.empty())continue;
            pose.name=label;
            if(!errors.value(owner).isEmpty() || !presetDestination(owner,category,label).isEmpty() ||
               !UserPresets::validPose(pose))return;
            auto book=UserPresets::current(ids[owner]);
            int i=UserPresets::find(book,category);
            if(i<0){i=book.size();book.append(UserPresets::Group{category,{},{}});}
            book[i].poses.append(pose);books.insert(ids[owner],book);
        }
        if(books.isEmpty())return;
        preferredGroup=category;
        history.beginMacro(tr("Create preset %1").arg(label));
        for(auto it=books.constBegin();it!=books.constEnd();++it)
            history.push(new UserPresets::Change(it.key(),it.value(),tr("Create preset %1").arg(label)));
        history.endMacro();selectControl();
    }
#include "preset_import.inl"
    void importPresets(){
        if(!editableModel())return;
        pause();
        auto path=editorFilePicker(this,settings,tr("Import Preset File"),QFileInfo(s.file).absolutePath(),false,"PresetGroup",tr("Preset File (*.pre)"),"pre");
        if(path.isEmpty())return;
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly) || file.size()>16*1024*1024){warnPreset(tr("Cannot read this group or the file exceeds 16 MiB."));return;}
        auto data=file.readAll();
        if(data.size()!=file.size()){warnPreset(tr("Could not read the entire preset group."));return;}
        const int owner=faceModel;
        QMap<int,UserPresets::Groups> books;
        books[owner]=UserPresets::current(shotPresets.ownerId(owner));
        QSet<int> dirty;QString name;
        if(stagePresetImport(this,data,{owner},books,dirty,name,true) && owner==faceModel)
            changePresets(books.value(owner),tr("Import %1").arg(name),name);
    }
    void exportGroup(const UserPresets::Group &group){
        if(group.poses.isEmpty())return;
        auto name=group.name;name.replace(QRegularExpression("[^a-zA-Z0-9_-]"),"_");
        auto path=editorFilePicker(this,settings,tr("Export Preset File"),QFileInfo(s.file).absolutePath()+"/"+name+".pre",
            true,"PresetGroup",tr("Preset File (*.pre)"),"pre",true);
        if(path.isEmpty())return;
        if(!path.endsWith(".pre",Qt::CaseInsensitive))path+=".pre";
        auto err=SessionFile::writeBytes(path,UserPresets::encode(group));
        if(!err.isEmpty())warnPreset(err);
        else statusBar()->showMessage(tr("Exported %1 poses to %2").arg(group.poses.size()).arg(QDir::toNativeSeparators(path)),8000);
    }
    void presetActions(int index,const QPoint &where){
        pause();
        int active=faceGroup->currentIndex();
        if(active<0 || active>=shotPresets.groups.size())return;
        const auto &shownGroup=shotPresets.groups[active];
        auto book=faceModel==-1?UserPresets::Groups():UserPresets::current(shotPresets.ownerId(faceModel));
        int local=faceLibrary.groupIndex(shownGroup.name);
        int row=UserPresets::find(book,shownGroup.name);
        bool edit=editableModel() && row>=0;
        auto g=edit?book[row]:local>=0?faceLibrary.copyGroup(faceLibrary.groups[local]):UserPresets::Group();
        // A merged tab can contain poses in different orders for each set.
        index=index>=0 && index<shownGroup.poses.size()?UserPresets::find(g.poses,shownGroup.poses[index].name):-1;
        bool pose=index>=0;
        QMenu menu;
        QMenu *groups=nullptr;
        if(!pose && faceGroup->count()>1){
            groups=menu.addMenu(tr("Switch Preset Group"));
            for(int i=0;i<faceGroup->count();++i){
                auto entry=groups->addAction(QString(faceGroup->tabText(i)).replace("&","&&"));
                entry->setCheckable(true);entry->setChecked(i==active);
                entry->setEnabled(faceGroup->isTabEnabled(i));entry->setData(i);
            }
        }
        auto manage=menu.addAction(tr("Manage..."));
        auto create=menu.addAction(tr("Create Preset..."));create->setEnabled(!faceOwners.isEmpty());
        auto copy=menu.addAction(tr("Copy Preset To..."));copy->setEnabled(editableModel() && pose && index<g.poses.size());
        if(pose)menu.addSeparator();
        bool animated=pose && g.poses[index].animated();
        auto update=menu.addAction(animated?tr("Update from Time Selection"):tr("Update from Current Pose"));
        update->setEnabled((!animated || (animatedPresets->isChecked() && timeline->mode==1)) &&
                           (!pose || !g.poses[index].anchored() || (animatedPresets->isChecked() && timeline->mode)));
        auto rename=menu.addAction(tr("Rename Preset..."));
        auto up=menu.addAction(tr("Move Up"));
        auto down=menu.addAction(tr("Move Down"));
        auto remove=menu.addAction(tr("Delete Preset..."));
        for(auto a:{update,rename,up,down,remove})a->setVisible(edit && pose);
        up->setEnabled(index>0);down->setEnabled(pose && index+1<g.poses.size());
        menu.addSeparator();
        auto in=menu.addAction(tr("Import Preset Group..."));in->setEnabled(editableModel());
        auto out=menu.addAction(tr("Export Preset Group..."));out->setEnabled(!g.poses.isEmpty());
        auto label=menu.addAction(tr("Rename Group..."));label->setEnabled(edit);
        auto erase=menu.addAction(tr("Delete Group..."));erase->setEnabled(edit);
        auto action=menu.exec(where);if(!action)return;
        if(groups && groups->actions().contains(action)){
            faceGroup->setCurrentIndex(action->data().toInt());return;
        }
        if(action==manage){managePresets();return;}
        if(action==create){newPresetDialog();return;}
        if(action==copy){newPresetDialog(&g.poses[index]);return;}
        if(action==in){importPresets();return;}
        if(action==out){exportGroup(g);return;}
        if(!edit)return;
        QString focus=g.name,title=action->text().remove("...");
        if(action==erase || action==remove){
            QString name=action==erase?g.name:g.poses[index].name;
            if(QMessageBox::question(this,title,tr("Delete %1?").arg(name),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            if(action==erase){book.remove(row);focus=tr("Procedural");}
            else book[row].poses.remove(index);
        }else if(action==label || action==rename){
            bool group=action==label;
            QString old=group?g.name:g.poses[index].name;
            auto name=QInputDialog::getText(this,title,tr("Name"),QLineEdit::Normal,old).trimmed();
            if(name.isEmpty() || name==old)return;
            if(!UserPresets::validName(name) || (group && faceLibrary.hasMounted(name)) || (group && UserPresets::find(UserPresets::protectedGroups.value(shotPresets.ownerId(faceModel)),name)>=0) || (old.compare(name,Qt::CaseInsensitive) &&
               (group?qMax(faceLibrary.groupIndex(name),UserPresets::find(book,name)):UserPresets::find(g.poses,name))>=0)){
                warnPreset(tr("Choose a unique name."));return;
            }
            if(!group && g.poses[index].empty() && !name.startsWith("p_",Qt::CaseInsensitive)){
                warnPreset(tr("Assign a pose before removing the phoneme prefix."));return;
            }
            if(group)focus=book[row].name=name;
            else book[row].poses[index].name=name;
        }else if(action==update){
            auto &p=book[row].poses[index];
            if(p.animated()){
                const auto reference=p.anchor;
                auto error=captureAnimated(faceLibrary,p,true);
                if(error.isEmpty() && !reference.isEmpty()){
                    p.anchor=reference;
                    error=captureMovingAnchor(faceLibrary,p);
                }
                if(!error.isEmpty()){warnPreset(error);return;}
                changePresets(book,title,focus);return;
            }
            QStringList missing;
            auto current=faceLibrary.capture(p.name,false,&missing).weights;
            for(const auto &id:missing)if(auto c=curveFor(id)){
                if(!p.empty() && !QStringList(p.weights.keys()).contains(presetChannelName(*c),Qt::CaseInsensitive))continue;
                warnPreset(tr("Cannot update %1 outside the normalized preset range.").arg(c->name));return;
            }
            if(p.empty())p.weights=current;
            if(p.anchored()){
                auto error=captureAnchored(faceLibrary,p,true);
                if(!error.isEmpty()){warnPreset(error);return;}
            }else captureTransforms(faceLibrary,p,false,true);
            // Updating a partial preset retains its original control mask.
            faceLibrary.updateWeights(p,current);
        }else if(action==up || action==down)qSwap(book[row].poses[index],book[row].poses[index+(action==up?-1:1)]);
        else return;
        changePresets(book,title,focus);
    }
