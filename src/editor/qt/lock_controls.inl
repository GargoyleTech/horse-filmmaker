    bool allowRemoval(const GeneratedSet &live){
        if(canDetach(live.poses))return true;
        QMessageBox::information(this,tr("Control locks"),tr("Unlock the controls attached to this set before deleting it."));
        return false;
    }
    QMap<QString,QString> controlLabels;
    void labelLocks(){
        controlLabels.clear();
        for(QTreeWidgetItemIterator it(sets);*it;++it){
            auto item=*it;
            auto id=item->data(0,Qt::UserRole+8).toString();
            auto t=transforms.constFind(id);
            if(item->data(0,Qt::UserRole+18).toBool() || t==transforms.constEnd() || !t->ref.dag || t->shot!=s.shotId)continue;
            auto root=item;while(root->parent() && objectId(root).isEmpty())root=root->parent();
            QString name=item->text(0);
            if(item->parent() && item->parent()->data(0,Qt::UserRole+12).isValid())root=item->parent();
            if(root!=item)name=root->text(0)+" / "+name;
            controlLabels[id]=name;
        }
        for(QTreeWidgetItemIterator it(sets);*it;++it){
            int parts=AnimationTree::lockParts(*it);
            if(!parts)continue;
            auto id=dagForItem(*it);
            if(id.isEmpty())continue;
            (*it)->setData(0,Qt::UserRole+19,id);
            auto link=currentLink(id);
            link.flags&=parts;
            if(!link.flags){
                if(parts!=3)(*it)->setToolTip(0,tr("Drag a transform here to lock this component."));
                else if((*it)->toolTip(0).isEmpty())(*it)->setToolTip(0,tr("Drag this control onto another to make it the parent."));
                continue;
            }
            auto label=controlLabels.value(link.parent,link.parent==sceneLockRoots.value(s.shotId)?tr("Scene root"):tr("Scene node"));
            (*it)->setToolTip(0,tr("%1 locked to %2").arg(link.flags==1?tr("Position"):link.flags==2?tr("Rotation"):tr("Transform"),label));
        }
    }
    QString selectedDag()const{
        auto row=sets->currentItem();
        return AnimationTree::lockParts(row)?dagForItem(row):QString();
    }
    QString dagForItem(QTreeWidgetItem *item)const{
        item=transformRow(item);
        if(!item || item->data(0,SceneTree::GroupRole).toBool())return QString();
        auto id=item->data(0,Qt::UserRole+8).toString();
        if(controlLabels.contains(id))return id;
        if(!id.isEmpty() || item->data(0,Qt::UserRole+3).isValid())return QString();
        for(int i=0;i<item->childCount();++i){
            auto key=item->child(i)->data(0,Qt::UserRole+8).toString();
            if(controlLabels.contains(key) && transforms[key].bone==-1)return key;
        }
        return QString();
    }
    struct LockEdit{
        QString child,layer[2];
        ParentLink before,after;
        Samples keys[2];
        SampleMask mask[2];
        void push(QUndoStack &history)const{
            history.push(new ParentCommand(child,before,after));
            for(int k=0;k<2;++k)if(!layer[k].isEmpty())
                history.push(new TransformCommand(&motions[layer[k]],keys[k],0,&mask[k]));
        }
    };
    QString changeLock(QString child,QString parent,int flags,int mode,QVector<LockEdit> *batch=nullptr){
        auto it=transforms.find(child),to=transforms.find(parent);
        if(it==transforms.end() || !it->ref.dag || it->shot!=s.shotId || child==parent ||
           (flags && (to==transforms.end() || to->shot!=it->shot || !to->ref.dag)))
            return tr("Select two different controls in the current shot.");
        auto old=currentLink(child);
        if(old.flags && old.parent.isEmpty())return tr("The original parent is outside the editable controls.");
        ParentLink link={parent,flags};
        if(link==old && !mode)return QString();
        if(!flags && !old.flags)return QString();
        Motion *m[]={it->part(0),it->part(1)};
        // A translation change on the same rotation parent leaves the
        // local rotation track intact, including its curve metadata.
        bool keepRotation=!mode && (old.flags&flags&2) && old.parent==parent;
        bool use[]={true,!keepRotation && ((flags|old.flags)&2)!=0};
        for(int i=0;i<2;++i)if(use[i] && (!m[i] || it->drivers[i].size()>1))
            return tr("This control has an inactive, layered or driven channel.");
        auto log=[&](int k)->const QtLog*{return m[k] && m[k]->animated?&m[k]->log:nullptr;};
        Samples baked[2];
        auto host=cameraGroups.value(s.uid(it->shot)).host;
        if(!QtLockBake(s.film,host.shot,s.frame,s.fps,it->ref.dag,flags?to->ref.dag:nullptr,flags,mode,log(0),log(1),baked,
                [](void *data,int k,const PoseKey &key){static_cast<Samples*>(data)[k].append(key);}))
            return tr("This link would create a cycle, or the parent chain contains unsupported animation channels.");
        SampleMask generated[2];
        for(int k=0;k<2;++k){
            if(!use[k])continue;
            auto &keys=baked[k];
            for(int j=0;j<keys.size();++j){
                auto &key=keys[j];
                for(float f:key.v)if(!qIsFinite(f) || fabs(f)>1.e7)return tr("Invalid transform in the parent chain.");
                if(!j)continue;
                auto &prev=keys[j-1];
                if(k){
                    float dot=0;for(int n=0;n<4;++n)dot+=key.v[n]*prev.v[n];
                    if(dot<0)for(auto &v:key.v)v=-v;
                }
                if(key.tick<=prev.tick){
                    for(int n=0;n<4;++n)if(fabs(key.v[n]-prev.v[n])>(k?.00001:.0001))
                        return tr("Preserving this motion needs more animation samples than the destination supports.");
                    keys.remove(j--);
                }
            }
            if(keys.size()>1)for(auto &key:keys){
                auto index=m[k]->index(key.tick);
                if(key.tick!=keys.first().tick && key.tick!=keys.last().tick &&
                    (index==m[k]->keys.size() || m[k]->keys[index].tick!=key.tick || generatedTicks.value(m[k]->id).contains(key.tick)))
                    generated[k].insert(key.tick);
            }
        }
        LockEdit edit;edit.child=child;edit.before=old;edit.after=link;
        for(int k=0;k<2;++k)if(use[k] && baked[k]!=m[k]->keys){
            edit.layer[k]=m[k]->id;edit.keys[k]=baked[k];edit.mask[k]=generated[k];
        }
        if(batch)batch->append(edit);
        else{
            // Retail undo names: CQAnimationSetControlModel::setData uses
            // "Lock Dag To Scene Root" / "Unlock Dag"; a control drop
            // (0x84110) uses "Lock '%s' to '%s'" with the control names.
            QString title;
            if(!flags || (old.flags && parent==old.parent && flags!=old.flags && !(flags&~old.flags)))title=tr("Unlock Dag");
            else if(parent==sceneLockRoots.value(s.shotId))title=tr("Lock Dag To Scene Root");
            else title=tr("Lock '%1' to '%2'").arg(it->name,to->name);
            history.beginMacro(title);
            edit.push(history);history.endMacro();
        }
        return QString();
    }
    void collectTransforms(QTreeWidgetItem *row,QSet<QString> &ids)const{
        if(!row || row->isHidden())return;
        auto id=row->data(0,Qt::UserRole+8).toString();
        if(controlLabels.contains(id))ids<<id;
        for(int j=0;j<row->childCount();++j)collectTransforms(row->child(j),ids);
    }
    // Retail's named lock command (0x86f00) gives all eligible controls
    // the same override parent and skips any ancestors of that parent.
    void lockTransformsTo(const QSet<QString> &ids,const QString &parent,const QString &name){
        pause();
        auto target=transforms.constFind(parent);
        if(shown!=s.frame || target==transforms.constEnd() || target->shot!=s.shotId || !target->ref.dag)return;
        auto targetDag=target->ref.dag;
        QStringList ordered=ids.values();
        ordered.sort();
        QVector<LockEdit> edits;
        // Evaluate each child in the original hierarchy before publishing
        // the batch, since one selected control can drive another.
        for(const auto &id:ordered){
            auto child=transforms.constFind(id);
            if(child==transforms.constEnd() || child->shot!=s.shotId || !child->ref.dag ||
               QtLockWouldCycle(child->ref.dag,targetDag))continue;
            auto error=changeLock(id,parent,3,0,&edits);
            if(!error.isEmpty()){statusBar()->showMessage(controlLabels.value(id)+" - "+error,8000);return;}
        }
        if(edits.isEmpty()){statusBar()->showMessage(tr("No selected transforms need to change."),5000);return;}
        const auto title=edits.size()==1?tr("Lock '%1' to '%2'").arg(transforms.value(edits.first().child).name,name)
                                       :tr("Lock %1 controls to '%2'").arg(edits.size()).arg(name);
        history.beginMacro(title);
        for(const auto &edit:edits)edit.push(history);
        history.endMacro();
    }
    void unlockSelection(const QStringList &ids){
        pause();
        if(shown!=s.frame)return;
        QVector<LockEdit> edits;
        for(auto id:ids){
            auto error=changeLock(id,QString(),0,0,&edits);
            if(!error.isEmpty()){statusBar()->showMessage(controlLabels.value(id)+" - "+error,8000);return;}
        }
        if(edits.isEmpty())return;
        // CQAnimationSetEditorController::UnlockDags_92650 undo name.
        history.beginMacro(tr("Unlock Dags"));
        for(const auto &edit:edits)edit.push(history);
        history.endMacro();
        statusBar()->showMessage(tr("Unlocked %1 transforms").arg(edits.size()),5000);
    }
    void addScales(const QStringList &ids,const QString &title=QString()){
        QStringList installed;
        for(auto id:ids){
            if(ScaleControls::install(id,true))installed<<id;
            else{
                for(auto key:installed)ScaleControls::install(key,false);
                statusBar()->showMessage(tr("Could not add scale to %1").arg(controlLabels.value(id)),6000);return;
            }
        }
        if(installed.isEmpty())return;
        // AddScaleControlToModels_92500 and the transform action at 0x8e970
        // name their undo after the menu item. Callers pass the clicked
        // item's text; the transform item can appear on model rows too.
        const bool modelRows=sets && sets->currentItem() && sets->currentItem()->data(0,Qt::UserRole).isValid();
        history.beginMacro(!title.isEmpty()?title:modelRows?tr("Add Scale Control To Models"):tr("Add Scale Control To Transforms"));
        for(auto id:installed)history.push(new ScaleControls::Add(id));
        history.endMacro();
        selectedId=ScaleControls::key(installed.first());filter->clear();populate();showSets();
    }
    void lockSets(int child,int parent){
        pause();
        bool unlock=parent==-1;
        if(shown!=s.frame || !models.contains(child) || (!unlock && !models.contains(parent)) || child==parent)return;
        // Studio indices differ between the two models. Never guess which
        // control to use if a set has more than one with the same name.
        auto key=[](const TransformData &t)->QString{
            if(t.bone==-1)return "root";
            if(t.bone==-2)return "viewTarget";
            auto name=TFItems::boneName(t.name);
            if(name.isEmpty())return {};
            return (t.bone==-3?"rig/":"bone/")+name;
        };
        QMap<QString,QString> dest,src;
        for(const auto &t:transforms)if(t.shot==s.shotId && t.ref.dag && (t.model==child || (!unlock && t.model==parent))){
            auto name=key(t);
            auto &table=t.model==child?dest:src;
            if(!name.isEmpty())table[name]=table.contains(name)?QString():t.id;
        }
        // LockTransformControls_8ec70 shows a busy cursor while it walks
        // the set. Restore it on every return path.
        struct BusyCursor {
            BusyCursor(){QApplication::setOverrideCursor(Qt::BusyCursor);}
            ~BusyCursor(){QApplication::restoreOverrideCursor();}
        } busy;
        // Compute every conversion against the original hierarchy before
        // changing any of the links or logs, especially on a full unlock.
        QVector<LockEdit> edits;
        for(const auto &t:transforms)if(t.model==child && t.shot==s.shotId && t.ref.dag){
            QString target;
            if(unlock){
                if(!currentLink(t.id).flags)continue;
            }else{
                auto name=key(t);
                if(dest.value(name)!=t.id || (target=src.value(name)).isEmpty())continue;
            }
            auto error=changeLock(t.id,target,unlock?0:3,0,&edits);
            if(!error.isEmpty()){statusBar()->showMessage(t.name+" - "+error,8000);return;}
        }
        if(edits.isEmpty()){statusBar()->showMessage(tr("No matching transforms need to change."),5000);return;}
        history.beginMacro(unlock?tr("Unlock Dags"):tr("Lock Transform Controls In Animationset"));
        for(const auto &edit:edits)edit.push(history);
        history.endMacro();
        statusBar()->showMessage((unlock?tr("Unlocked %1 transforms"):tr("Locked %1 matching transforms")).arg(edits.size()),5000);
    }
    void lockDialog(bool unlock,bool freeze=false){
        pause();
        auto id=selectedDag();
        if(id.isEmpty() || s.frame!=shown){statusBar()->showMessage(tr("Select a transform in the current shot."),5000);return;}
        auto old=currentLink(id);
        int scope=AnimationTree::lockParts(sets->currentItem());
        if(unlock && !(old.flags&scope)){statusBar()->showMessage(tr("This component is already unlocked."),5000);return;}
        QString parent;int flags=0,mode=freeze?1:0;
        if(unlock){
            flags=old.flags&~scope;
            if(flags){
                if(freeze)return;
                parent=old.parent;
            }
        }else{
            QDialog dlg(this);dlg.setWindowTitle(tr("Lock %1 to...").arg(controlLabels.value(id)));dlg.resize(470,515);
            QVBoxLayout layout(&dlg);
            QLineEdit filter;filter.setPlaceholderText(tr("Find an animation set or control"));layout.addWidget(&filter);
            QStandardItemModel source;
            for(auto i=controlLabels.constBegin();i!=controlLabels.constEnd();++i)if(i.key()!=id){
                auto item=new QStandardItem(i.value());item->setData(i.key(),Qt::UserRole);item->setEditable(false);source.appendRow(item);
            }
            QSortFilterProxyModel proxy;proxy.setSourceModel(&source);proxy.setFilterCaseSensitivity(Qt::CaseInsensitive);proxy.sort(0);
            connect(&filter,SIGNAL(textChanged(QString)),&proxy,SLOT(setFilterFixedString(QString)));
            QListView view;view.setModel(&proxy);layout.addWidget(&view);
            QComboBox parts,behavior;parts.addItem(tr("Position and rotation"),3);parts.addItem(tr("Position only"),1);parts.addItem(tr("Rotation only"),2);
            if(scope!=3){
                parts.setCurrentIndex(parts.findData(scope));
                parts.setEnabled(false);
            }else if(old.flags)parts.setCurrentIndex(parts.findData(old.flags));
            behavior.addItem(tr("Preserve world animation"));
            behavior.addItem(tr("Follow at current offset (replace motion)"));
            behavior.addItem(tr("Snap to parent (replace motion)"));
            layout.addWidget(&parts);layout.addWidget(&behavior);
            QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
            connect(&buttons,SIGNAL(accepted()),&dlg,SLOT(accept()));connect(&buttons,SIGNAL(rejected()),&dlg,SLOT(reject()));
            connect(&view,SIGNAL(doubleClicked(QModelIndex)),&dlg,SLOT(accept()));layout.addWidget(&buttons);
            if(!dlg.exec())return;
            parent=view.currentIndex().data(Qt::UserRole).toString();
            if(parent.isEmpty() && proxy.rowCount()==1)parent=proxy.index(0,0).data(Qt::UserRole).toString();
            if(parent.isEmpty()){statusBar()->showMessage(tr("No parent was selected."),5000);return;}
            flags=parts.itemData(parts.currentIndex()).toInt();mode=behavior.currentIndex();
        }
        auto error=changeLock(id,parent,flags,mode);
        if(!error.isEmpty())QMessageBox::warning(this,tr("Control locks"),error);
    }
