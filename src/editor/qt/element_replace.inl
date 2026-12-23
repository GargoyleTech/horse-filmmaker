    // OnReplaceFilmClipsInTimeline (0x143c60). No drop coordinates or
    // clipboard needed. A name miss must never fall through to insertion.
    QString replaceViewerClips(const QStringList &ids){
        if(!s.film || movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        pause();
        Timestrip::BinDrop dest;
        for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane){dest.index=i;dest.lane=0;break;}
        if(dest.index<0)return tr("The timeline has no film clips to replace.");
        SessionFile::Loaded snapshot;int count=0;
        auto error=renderSession(snapshot.data,count);
        if(!error.isEmpty())return error;
        try{
            QString warning;
            if(!snapshot.restore(warning) && !warning.isEmpty())return warning;
            Transfer::Source payload;payload.data=snapshot.data;payload.settings=snapshot.overrides;
            return placeBinClips(ids,dest,payload,false,true);
        }catch(const std::exception &ex){return utf(ex.what());}
    }
    void addReplaceCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!s.film || !item)return;
        auto filmClip=[this](QTreeWidgetItem *row,QByteArray &id){
            id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            FieldData info={};
            return id.size()==16 && QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) &&
                info.owner && !strcmp(info.owner,"DmeFilmClip");
        };
        // ExtendMenu 0x145c40 offers the command only on a film clip row.
        // The rest of the selection only decides whether it is enabled.
        QByteArray clicked;
        if(!filmClip(item,clicked))return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QStringList ids;bool all=true;
        for(auto row:rows){
            QByteArray id;
            if(!filmClip(row,id)){all=false;continue;}
            auto key=clipGuid(id.constData());
            if(!ids.contains(key))ids<<key;
        }
        if(ids.isEmpty())return;
        auto a=menu.addAction(tr("Replace in Timeline"),this,[this,ids]{
            auto issue=replaceViewerClips(ids);
            if(!issue.isEmpty())QMessageBox::information(this,tr("Replace in Timeline"),issue);
        });
        a->setEnabled(all);
        a->setToolTip(tr("Replace same-named shots or choose individual animation sets to transfer."));
    }
