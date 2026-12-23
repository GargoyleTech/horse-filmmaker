    // Retail property delegate's Open in Explorer actions for loose assets.
    void addExplorerCommands(QMenu &menu,QTreeWidgetItem *item){
        // Retail (extendmenu_145c40.cpp:~186-260) keys this on the selected
        // attribute row itself, not on every row under the owner.
        if(!item || !s.film || !item->parent() || !item->data(0,FieldRole).isValid() ||
           item->data(0,IndexRole).toInt()>=0 || !item->parent()->data(0,HandleRole).isValid())return;
        int handle=item->parent()->data(0,HandleRole).toInt();
        FieldData info={};
        if(!QtScriptValue(s.film,handle,nullptr,nullptr,-1,info) || !info.owner || !info.id)return;
        const QByteArray owner(info.owner),id((const char*)info.id,16);
        const QByteArray row=item->data(0,FieldRole).toByteArray();
        const char *field=nullptr;int kind=0;
        if(owner=="DmeSound" && row=="soundname"){field="soundname";kind=1;}
        else if(owner=="DmeFilmClip" && row=="mapname"){field="mapname";kind=2;}
        else if(owner=="DmeFilmClip" && row=="aviFile"){field="aviFile";kind=6;}
        else if(owner=="DmeMaterialOverlayFXClip" && row=="material"){field="material";kind=3;}
        else if(owner=="DmeColorCorrectionFXClip" && row=="filename"){field="filename";kind=7;}
        else if(owner=="DmeProjectedLight" && row=="texture"){field="texture";kind=4;}
        else if(owner=="DmeGameModel" && row=="modelName"){field="modelName";kind=5;} // x64 extra
        else return;
        FieldData value={};
        if(!QtScriptValue(s.film,handle,nullptr,field,-1,value) || value.type!=5 || !value.value)return;
        QString name=QString::fromUtf8((const char*)value.value);
        FieldKey key{id,QByteArray(field),-1};
        auto pending=fieldEdits.constFind(key);
        if(pending!=fieldEdits.cend() && pending->kind()==5)name=QString::fromUtf8(pending->value);
        auto action=menu.addAction(tr("Open in Explorer"));
        action->setEnabled(!name.trimmed().isEmpty());
        connect(action,&QAction::triggered,this,[this,name,kind]{
            QString path=QDir::fromNativeSeparators(name.trimmed());
            if((kind==6 || kind==7) && QFileInfo(path).isAbsolute()){
                // Local drive paths only: a UNC path would reach out over SMB.
                if(path.startsWith("//") || !(path.size()>2 && path[0].isLetter() && path[1]==QChar(58) && path[2]==QChar(47))){
                    statusBar()->showMessage(tr("Only local files can be shown in Explorer."),6000);return;
                }
                // Movie and lookup files may be stored as absolute paths.
                QFileInfo file(path);
                if(!file.isFile()){statusBar()->showMessage(tr("File not found: %1").arg(name),6000);return;}
                selectAssetInExplorer(QDir::toNativeSeparators(file.absoluteFilePath()).toLocal8Bit().constData());return;
            }
            if(path.isEmpty() || path.contains(QChar(0)) || path.contains(":") ||
               path.startsWith('/') || path.split('/').contains("..")){
                statusBar()->showMessage(tr("Invalid asset path."),6000);return;
            }
            if(kind==2){
                if(!path.startsWith("maps/",Qt::CaseInsensitive))path.prepend("maps/");
                if(!path.endsWith(".bsp",Qt::CaseInsensitive))path+=".bsp";
            }else if(kind==3){
                if(!path.startsWith("materials/",Qt::CaseInsensitive))path.prepend("materials/");
                if(!path.endsWith(".vmt",Qt::CaseInsensitive))path+=".vmt";
            }else if(kind==4){
                if(path.startsWith("materials/",Qt::CaseInsensitive))path.remove(0,10);
                if(path.endsWith(".vtf",Qt::CaseInsensitive))path.chop(4);
            }
            auto encoded=path.toUtf8();char out[4096]={};
            bool ok=kind==1?QtLooseSoundPath(encoded.constData(),out,sizeof out):
                    kind==4?QtLooseTexturePath(encoded.constData(),out,sizeof out):
                    kind==5?QtLooseModelPath(encoded.constData(),out,sizeof out):
                            QtWorkshopPath(encoded.constData(),out,sizeof out);
            QFileInfo file(QString::fromLocal8Bit(out));
            if(!ok || !file.isAbsolute() || !file.isFile()){
                statusBar()->showMessage(tr("No loose file for %1. It may be in a mounted archive.").arg(name),6000);return;
            }
            selectAssetInExplorer(out);
        });
    }
