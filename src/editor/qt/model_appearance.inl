    // The retail tree offers direct skin and per-part actions. They share
    // the same field permissions and undo path with the preview dialog.
    struct AppearanceMenu {
        QString key;
        AddedModel model;
        QVector<StudioMenuPart> parts;
        FieldKey skinKey={{},"skin"},bodyKey={{},"body"};
        bool added=false,editSkin=false,editBody=false;
        QAction *explore=nullptr;
        QMap<QAction*,QPair<int,int>> choices;
    };
    QString appearanceModelPath(int handle)const{
        auto added=addedModels.constFind(s.uid(handle));
        if(added!=addedModels.constEnd())return added->path;
        for(const auto &it:s.items)if(it.id==handle && !it.info.isEmpty())return QDir::fromNativeSeparators(it.info);
        return {};
    }
    bool readAppearance(int handle,AppearanceMenu &a,bool treeMenu=false){
        auto item=models.value(handle);
        if(!item)return false;
        auto &m=a.model;
        m.name=item->text(0);m.shot=s.uid(s.shotId);
        a.key=s.uid(handle);a.added=addedModels.contains(a.key);
        if(a.added){
            const auto &current=addedModels[a.key];m.pose=current.pose;m.path=current.path;
        }else m.path=appearanceModelPath(handle);
        auto read=[&](FieldKey &field,int &value){
            if(a.added)return true;
            FieldData data={};
            if(!fieldAccess || !fieldAccess(s.film,handle,nullptr,field.name.constData(),-1,data,2,nullptr))return false;
            memcpy(&value,data.value,sizeof(int));
            field.guid=QByteArray((const char*)data.id,16);
            return fieldAllowed(field,data.owner) && originalOwner(field.guid);
        };
        a.editSkin=read(a.skinKey,m.pose.skin);a.editBody=read(a.bodyKey,m.pose.body);
        return validModel(m,true,nullptr,treeMenu?&a.parts:nullptr);
    }
    void commitAppearance(const AppearanceMenu &a,int newSkin,int newBody){
        auto &m=a.model;
        bool skinChanged=a.editSkin && newSkin!=m.pose.skin;
        bool bodyChanged=a.editBody && newBody!=m.pose.body;
        if((!skinChanged && !bodyChanged) || m.shot!=s.uid(s.shotId))return;
        // animset_r6_free.cpp:102/284: StartUndo("Set Model Skin") and
        // ("Set Model Body"). Only the x64 dialog can change both at once.
        const auto label=skinChanged && bodyChanged?tr("Set Skin and Body Groups"):skinChanged?tr("Set Model Skin"):tr("Set Model Body");
        if(a.added){
            if(!addedModels.contains(a.key))return;
            auto current=addedModels.value(a.key);
            if(skinChanged)current.pose.skin=newSkin;
            if(bodyChanged)current.pose.body=newBody;
            auto command=new ModelChange(current);command->setText(label);history.push(command);
            return;
        }
        history.beginMacro(label);
        if(skinChanged)submitField(a.skinKey,QString::number(newSkin));
        if(bodyChanged)submitField(a.bodyKey,QString::number(newBody));
        history.endMacro();
    }
    // contextmenuevent.cpp:164 places this right after the Element Viewer
    // menu, well before the Rig and skin/body items of addAppearanceMenu.
    void addGameModelExplorer(QMenu &menu,int handle,AppearanceMenu &a){
        if(!models.value(handle))return;
        const auto path=appearanceModelPath(handle);
        if(path.isEmpty())return;
        a.explore=menu.addAction(tr("Show Game Model in Explorer"));
        a.explore->setStatusTip(path);
    }
    void addAppearanceMenu(QMenu &menu,int handle,AppearanceMenu &a){
        auto &m=a.model;
        bool loaded=readAppearance(handle,a,true);
        if(!loaded)return;
        // Retail 0x87a60 separates the game model block from the rig items.
        const bool bodyMenu=a.parts.size()>1 || (!a.parts.isEmpty() && a.parts.first().count>1);
        if(m.skins>1 || bodyMenu)menu.addSeparator();
        auto option=[&a](QMenu *group,QString text,int sk,int body,bool checked){
            auto action=group->addAction(text.replace("&","&&"));
            action->setCheckable(true);action->setChecked(checked);
            a.choices.insert(action,qMakePair(sk,body));return action;
        };
        if(m.skins>1){
            auto sub=menu.addMenu(tr("Set Skin"));sub->setEnabled(a.editSkin);
            connect(sub,&QMenu::aboutToShow,sub,[sub,&m,option]{
                if(!sub->actions().isEmpty())return;
                for(int i=0;i<m.skins;++i){
                    auto action=option(sub,QString::number(i),i,m.pose.body,i==m.pose.skin);
                    if(!m.skinLabels.value(i).isEmpty())action->setStatusTip(m.skinLabels[i]);
                }
            });
        }
        // CQAnimationSetControlTree::contextMenuEvent (0x87a60) includes
        // single-choice parts when there is more than one studio part.
        if(bodyMenu){
            auto sub=menu.addMenu(tr("Set Body Groups"));sub->setEnabled(a.editBody);
            for(int i=0;i<a.parts.size();++i){
                const auto &part=a.parts.at(i);
                QString title=part.name.isEmpty()?tr("Group %1").arg(i):part.name;
                auto group=sub->addMenu(title.replace("&","&&"));
                connect(group,&QMenu::aboutToShow,group,[group,&a,i,option]{
                    if(!group->actions().isEmpty())return;
                    const auto &part=a.parts.at(i);
                    const auto &pose=a.model.pose;
                    int current=(pose.body/part.base)%part.count;
                    for(int j=0;j<part.count;++j){
                        QString name=part.names.value(j,QString::number(j));
                        if(name.isEmpty())name=tr("<none>");
                        int body=pose.body+(j-current)*part.base;
                        option(group,name,pose.skin,body,j==current);
                    }
                });
            }
        }
    }
    void selectAssetInExplorer(const char *path){
        auto file=QDir::toNativeSeparators(QString::fromLocal8Bit(path));
        PIDLIST_ABSOLUTE item=nullptr;
        HRESULT result=SHParseDisplayName((LPCWSTR)file.utf16(),nullptr,&item,0,nullptr);
        if(SUCCEEDED(result)){
            result=SHOpenFolderAndSelectItems(item,0,nullptr,0);
            CoTaskMemFree(item);
        }
        if(FAILED(result))statusBar()->showMessage(tr("Explorer could not select %1.").arg(file),6000);
    }
    bool dispatchAppearance(QAction *action,const AppearanceMenu &a){
        if(!action)return false;
        if(action==a.explore){
            showGameModelInExplorer(a.model.path.isEmpty()?a.explore->statusTip():a.model.path);
            return true;
        }
        auto it=a.choices.constFind(action);
        if(it==a.choices.constEnd())return false;
        commitAppearance(a,it.value().first,it.value().second);return true;
    }
    void appearanceDialog(){
        pause();
        auto item=sets->currentItem();
        while(item && !item->data(0,Qt::UserRole).isValid())item=item->parent();
        int handle=item?item->data(0,Qt::UserRole).toInt():-1;
        if(!models.contains(handle)){statusBar()->showMessage(tr("Select a model in the Animation Set Editor."),5000);return;}
        AppearanceMenu a;
        if(!readAppearance(handle,a)){
            statusBar()->showMessage(tr("No matching studio model or the current appearance is outside its range."),6000);return;
        }
        QDialog dialog(this);dialog.setWindowTitle(tr("Set Skin and Body Groups - %1").arg(a.model.name));dialog.resize(520,710);
        QVBoxLayout layout(&dialog);ModelOptions options;options.load(a.model,a.editSkin,a.editBody);layout.addWidget(&options,1);
        QLabel note(tr("Changes apply to this model for the whole shot. Animated fields are locked."));
        note.setWordWrap(true);layout.addWidget(&note);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        layout.addWidget(&buttons);
        if(dialog.exec())commitAppearance(a,options.skinValue(),options.bodyValue());
    }
