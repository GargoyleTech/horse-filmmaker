    // 0x95140 collects channels from selected records, including records
    // below a group. Use IDs, never labels (multiple actors share names).
    struct AnimationSelection {
        QStringList owners;
        QSet<QString> whole,scalars;
        QMap<QString,int> parts;
        void restrictRig(AnimationFile::Rig &rig,const QString &owner)const{
            if(whole.contains(owner))return;
            rig.bindings.erase(std::remove_if(rig.bindings.begin(),rig.bindings.end(),[&](const AnimationFile::Binding &b){
                if(b.width==1)return !scalars.contains(b.id);
                auto m=motions.constFind(b.id);
                return m==motions.cend() || !(parts.value(m->target)&(b.width==4?0x70:0x0e));
            }),rig.bindings.end());
        }
    };
    QString animationOwner(QTreeWidgetItem *row)const{
        for(;row;row=row->parent()){
            auto key=objectId(row);
            if(!key.isEmpty())return hierarchy.nodes.value(key).groupOnly()?QString():key;
            if(row->data(0,Qt::UserRole).isValid())return s.uid(row->data(0,Qt::UserRole).toInt());
        }
        return {};
    }
    AnimationSelection selectedAnimationChannels()const{
        AnimationSelection selection;
        QSet<QTreeWidgetItem*> visited;
        std::function<void(QTreeWidgetItem*)> visit=[&](QTreeWidgetItem *row){
            if(!row || visited.contains(row) || row->isHidden() || controlSuppressed(row))return;
            visited.insert(row);
            for(int role:{int(Qt::UserRole)+2,int(StereoPeerRole)}){
                auto id=row->data(0,role).toString();
                if(!id.isEmpty())selection.scalars.insert(id);
            }
            int mask=row->data(0,ComponentRole).toInt();
            auto parent=transformRow(row);
            if(parent){
                auto id=parent->data(0,Qt::UserRole+8).toString();
                if(!id.isEmpty())selection.parts[id]|=mask?mask:0x7e;
            }
            if(!mask)for(int i=0;i<row->childCount();++i)visit(row->child(i));
        };
        for(auto row:sets->selectedItems()){
            auto owner=animationOwner(row);if(owner.isEmpty())continue;
            if(!selection.owners.contains(owner))selection.owners<<owner;
            if(!objectId(row).isEmpty() || row->data(0,Qt::UserRole).isValid())selection.whole.insert(owner);
            else visit(row);
        }
        return selection;
    }
    bool animationRig(AnimationFile::Rig &rig,int handle,bool camera,int shotHandle=-1,QString setName={}){
        rig.camera=camera;
        const bool batch=shotHandle!=-1;
        if(!batch)shotHandle=s.shotId;
        auto shot=s.uid(shotHandle);
        if(camera){
            auto &group=cameraGroups[shot];
            if(!group.cameras.contains(group.selected))return false;
            auto &cam=group.cameras[group.selected];rig.name=cam.name;
            auto t=transforms.constFind(cam.transform);
            if(t!=transforms.constEnd())rig.transform(t.value());
            for(auto field:lensFields){
                auto lens=lensControl(field);
                if(!lens.valid || lens.layer.isEmpty())continue;
                QString key;
                if(!strcmp(field,"fieldOfView"))key=lensKey("fov");
                if(!strcmp(field,"toneMapScale"))key=lensKey("tone");
                rig.scalar(*curveFor(lens.layer),rig.name,field,tr("Lens"),key,lens.base,lens.scale);
            }
        }else{
            if(!batch && !models.contains(handle))return false;
            auto id=s.uid(handle);rig.name=batch?setName:models[handle]->text(0);
            auto &model=rig.model;model.name=rig.name;model.shot=shot;
            model.path=addedModels.contains(id)?addedModels.value(id).path:s.recorded.value(id).path;
            if(!validModel(model))return false;
            rig.axes.resize(model.bones.size());
            if(!QtAnimationAxes(model.path.toUtf8(),rig.axes.size(),rig.axes.data()))return false;
            for(auto &t:transforms)if(t.shot==shotHandle && t.model==handle)rig.transform(t,batch);
            for(auto &c:curves)if(c.shot==shotHandle){
                if(c.model==handle)rig.scalar(c,c.name,"flexWeight",tr("Face"),c.flex());
                else if(c.scaleOwner==handle)rig.scalar(c,c.name,c.attribute,tr("Scale"),{});
                else if(c.rigOwner==handle)rig.scalar(c,c.name,"value",tr("Rig"),{});
                else if(c.eyeOwner==handle){
                    QString attr=c.attribute=="localviewtargetfactor"?"localViewTargetFactor":"eyes_convergence";
                    rig.scalar(c,rig.name,attr,tr("Eyes"),{});
                }
            }
        }
        std::sort(rig.bindings.begin(),rig.bindings.end(),[](const AnimationFile::Binding &a,const AnimationFile::Binding &b){
            if(a.group!=b.group)return a.group<b.group;
            if(a.bone!=b.bone)return a.bone<b.bone;
            if(a.name!=b.name)return a.name<b.name;
            return a.width<b.width;
        });
        return !rig.bindings.isEmpty();
    }
    QString lastAnimationPath;
    QMap<QString,QString> lastTake;
    QString takeKey(bool camera)const{
        const auto shot=s.uid(s.shotId);
        return shot+"/"+(camera?cameraGroups.value(shot).selected:s.uid(selectedCharacter()));
    }
#include "animation_channel_map.inl"
#include "animation_export_dialog.inl"
    void animationDialog(bool importing,bool camera,bool repeat=false,const AnimationSelection *selection=nullptr){
        pause();
        AnimationFile::Rig rig;
        if(!speechShot() || !animationRig(rig,selectedCharacter(),camera)){
            statusBar()->showMessage(camera?tr("Choose a shot with an animated camera."):tr("Select a model with unlocked animation channels."),6000);return;
        }
        if(selection){
            selection->restrictRig(rig,camera?cameraGroups.value(s.uid(s.shotId)).selected:s.uid(selectedCharacter()));
            if(rig.bindings.isEmpty()){
                QMessageBox::information(this,tr("Selected Controls"),tr("No editable animation channels in the selected controls."));return;
            }
        }
        QString title=importing?tr("Import Animation"):tr("Export Animation");
        QString types=tr("Animation Files (*.dmx);;All Files (*.*)");
        auto initial=lastAnimationPath;
        if(initial.isEmpty()){
            auto content=QDir::fromNativeSeparators(s.modPath).replace("/game/","/content/",Qt::CaseInsensitive);
            auto model=QDir::fromNativeSeparators(rig.model.path);
            if(model.endsWith(".mdl",Qt::CaseInsensitive))model.chop(4);
            if(!model.isEmpty() && !model.startsWith("models/",Qt::CaseInsensitive))model.prepend("models/");
            if(!importing && QDir(content).exists("models"))initial=QDir(content).filePath("models");
            if(importing && !camera && !model.isEmpty())for(const auto &candidate:{model+"/animations/dmx",model,QString("models")}){
                auto dir=QDir(content).filePath(candidate);
                if(QDir(dir).exists()){initial=dir;break;}
            }
            if(initial.isEmpty())initial=QDir(content).exists()?content:QFileInfo(s.file).absolutePath();
        }
        QString path;
        AnimationFile::Take take;
        if(importing){
            if(repeat)path=lastTake.value(takeKey(camera));
            if(path.isEmpty() || !QFileInfo(path).isFile())path=editorFilePicker(this,settings,title,initial,false,"ExportImportAnimation",types,"dmx");
            if(path.isEmpty())return;
            QVector<AnimationFile::Take> takes;
            auto error=AnimationFile::read(path,takes);
            if(!error.isEmpty()){QMessageBox::warning(this,title,error);return;}
            lastAnimationPath=QFileInfo(path).absolutePath();
            int choice=0;
            if(takes.size()>1){
                QStringList names;
                for(int i=0;i<takes.size();++i)names<<tr("%1.  %2  (%3 channels)").arg(i+1).arg(takes[i].name).arg(takes[i].channels.size());
                bool ok=false;
                auto picked=QInputDialog::getItem(this,tr("Select Animation To Import"),tr("Animation"),names,0,false,&ok);
                choice=names.indexOf(picked);if(!ok || choice<0)return;
            }
            take=takes.at(choice);
            QMap<int,int> chosen;
            bool align=false;
            auto film=s.film;
            if(!chooseChannelMap(this,rig,take,chosen,&align,selection!=nullptr) ||
               movie || openRequested || film!=s.film)return;
            error=rig.apply(history,take,chosen,align);
            if(!error.isEmpty())QMessageBox::warning(this,title,error);
            else{
                lastTake[takeKey(camera)]=path;selectControl();timeline->update();
                statusBar()->showMessage(tr("%1   /   %2 channels   /   %3").arg(title).arg(chosen.size()).arg(path),8000);
            }
            return;
        }
        QDialog dialog(this);
        dialog.setWindowTitle(title+"  -  "+rig.name);dialog.resize(780,560);
        QVBoxLayout layout(&dialog);
        QTreeWidget list;list.setAlternatingRowColors(true);
        list.setHeaderLabels(QStringList()<<tr("Target control")<<tr("Attribute")<<tr("Keys"));
        list.setColumnWidth(0,320);list.setColumnWidth(1,285);
        QMap<QString,QTreeWidgetItem*> groups;
        QMap<int,QTreeWidgetItem*> enabled;
        QMap<int,int> matches;

        auto parentFor=[&](const QString &group){
            if(!groups.contains(group)){
                auto item=new QTreeWidgetItem(&list,QStringList()<<group);
                item->setFlags(item->flags()|Qt::ItemIsAutoTristate|Qt::ItemIsUserCheckable);
                groups[group]=item;
            }
            return groups[group];
        };
        for(int i=0;i<rig.bindings.size();++i){
            auto &b=rig.bindings.at(i);
            auto target=b.name,source=b.attr;
            int n=b.width==1?curveFor(b.id)->keys.size():motions[b.id].keys.size();
            if(n==0 || (!b.overrideKey.isEmpty() && s.edits.contains(b.overrideKey)))n=1;
            auto item=new QTreeWidgetItem(parentFor(b.group),QStringList()<<target<<source<<QString::number(n));
            item->setCheckState(0,Qt::Checked);item->setToolTip(0,target);item->setToolTip(1,source);
            enabled[i]=item;matches[i]=i;
        }
        for(auto group:groups)group->setExpanded(true);
        QLabel summary;
        summary.setText(tr("Choose which animation channels to export. Locked and driven transforms are excluded."));
        if(selection)summary.setText(summary.text()+tr("\nSelected controls only. An axis selects its entire position or rotation channel."));
        summary.setWordWrap(true);summary.setTextFormat(Qt::PlainText);
        layout.addWidget(&summary);layout.addWidget(&list,1);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        auto collapse=buttons.addButton(tr("Collapse All"),QDialogButtonBox::ActionRole);
        auto expand=buttons.addButton(tr("Expand All"),QDialogButtonBox::ActionRole);
        connect(collapse,SIGNAL(clicked()),&list,SLOT(collapseAll()));
        connect(expand,SIGNAL(clicked()),&list,SLOT(expandAll()));
        buttons.button(QDialogButtonBox::Ok)->setText(tr("Export..."));
        buttons.button(QDialogButtonBox::Ok)->setEnabled(!matches.isEmpty());
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        layout.addWidget(&buttons);
        if(!dialog.exec())return;
        for(int row:enabled.keys())if(enabled[row]->checkState(0)!=Qt::Checked)matches.remove(row);
        if(matches.isEmpty()){statusBar()->showMessage(tr("No channels selected."),4000);return;}
        const auto shot=speechShot();if(!shot)return;
        const auto film=s.film;
        AnimationExport output;
        if(!chooseAnimationExport(*shot,rig.name,initial,output) || movie || openRequested || s.film!=film)return;
        path=output.path;
        rig.tags.enabled=true;rig.tags.session=s.file;rig.tags.map=s.map;rig.tags.clip=shot->name;rig.tags.clipText=shot->note;
        rig.tags.mdl=camera?QString():rig.model.path;rig.tags.vproject=s.modPath;rig.tags.fps=s.fps;
        auto error=rig.write(path,matches.keys(),output.ascii,output.trim,output.first,output.last,output.replace);
        lastAnimationPath=QFileInfo(path).absolutePath();
        if(!error.isEmpty())QMessageBox::warning(this,title,error);
        else statusBar()->showMessage(tr("%1   /   %2 channels   /   %3").arg(title).arg(matches.size()).arg(path),8000);
    }
