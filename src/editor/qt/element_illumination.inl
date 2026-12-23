    // Retail CQSFMPropertyEditorDelegate::OnAddIllumPositionDag.
    void addIlluminationCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!item || !s.film)return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QList<QByteArray> models;
        for(auto row:rows){
            auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            FieldData info={};
            if(id.size()!=16 || models.contains(id) ||
               !QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) ||
               !info.owner || strcmp(info.owner,"DmeGameModel"))continue;
            models<<id;
        }
        if(models.isEmpty())return;
        menu.addAction(tr("Add illumPositionDag attribute"),this,[this,models]{
            pause();
            if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || !s.film){
                QMessageBox::information(this,tr("Add illumPositionDag attribute"),tr("Wait for the current frame to finish loading."));return;
            }
            QByteArray before,after;int privateCount=0;
            auto error=renderSession(before,privateCount);
            if(error.isEmpty())try{
                dmx::Document src(dmx::Bytes(before.begin(),before.end()));
                SessionFile::DmxWriter out;out.import(src,before);
                int added=0;
                for(const auto &guid:models){
                    int index=Transfer::find(src,clipGuid(guid.constData()));
                    if(index<0 || index>=int(src.nodes.size()) || src[index].type!="DmeGameModel")
                        throw std::runtime_error("A selected model is no longer available.");
                    if(src[index].find("illumPositionDag"))continue;
                    out.set(index,"illumPositionDag",1,SessionFile::word(-1));
                    ++added;
                }
                if(!added){
                    statusBar()->showMessage(tr("The selected models already have an illumPositionDag attribute."),6000);return;
                }
                after=out.encode();
                ClipHistory::Change step;step.label=tr("Add illumPositionDag attribute");
                restoreLayerSelection(step,{});
                error=finishStructure(step,before,after,s.frame);
            }catch(const std::exception &e){error=utf(e.what());}
            if(!error.isEmpty())QMessageBox::warning(this,tr("Add illumPositionDag attribute"),error);
        });
    }
    // Retail CQSFMPropertyEditorDelegate fire weapon actions
    // (extendmenu_145c40.cpp:86-103): one entry for muzzle_flash, or a
    // Left/Right pair for muzzle_flash_l. Shares the ASE addAseFx path.
    void addFireWeaponCommands(QMenu &menu,QTreeWidgetItem *item){
        if(!item || !s.film)return;
        auto id=QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1());
        if(id.size()!=16 || !item->data(0,HandleRole).isValid())return;
        FieldData info={};
        if(!QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) || !info.owner || strcmp(info.owner,"DmeGameModel"))return;
        const int handle=item->data(0,HandleRole).toInt();
        if(!models.contains(handle))return;
        QString path;
        const auto key=s.uid(handle);
        if(addedModels.contains(key))path=addedModels.value(key).path;
        else for(const auto &it:s.items)if(it.id==handle && !it.info.isEmpty()){path=QDir::fromNativeSeparators(it.info);break;}
        auto add=[&](QString title,int side){
            menu.addAction(title,this,[this,handle,path,side]{addAseFx(handle,path,side);});
        };
        if(QtModelAttachmentPose(handle,"muzzle_flash",nullptr) || QtModelAttachmentPose(handle,"muzzle",nullptr))
            add(tr("Add Fire Weapon Effects"),0);
        else if(QtModelAttachmentPose(handle,"muzzle_flash_l",nullptr)){
            add(tr("Add Left Fire Weapon Effects"),-1);
            add(tr("Add Right Fire Weapon Effects"),1);
        }
    }
