    // Match stock OnDelete (0x101347d0). Ignore descendants of selected
    // rows, including cells under a selected paged array header.
    // nothingToDo is set when every row was an empty reference (no
    // protected row): stock stays silent then.
    bool elementDeleteSelection(QTreeWidgetItem *clicked,QVector<SessionFile::DeleteField> &requests,bool *nothingToDo=nullptr){
        if(nothingToDo)*nothingToDo=false;
        auto rows=elements->selectedItems();
        if(clicked && !rows.contains(clicked))rows={clicked};
        QSet<QTreeWidgetItem*> selected(rows.cbegin(),rows.cend());
        for(auto item:rows){
            bool covered=false;
            for(auto p=item->parent();p;p=p->parent())if(selected.contains(p)){covered=true;break;}
            if(covered)continue;
            if(!item->parent() || item->data(0,StartRole).isValid())return false;
            LinkTarget link;
            if(linkTarget(item,link)){
                // Stock SetValue(DMELEMENT_HANDLE_INVALID) is a no-op on an
                // empty reference and does not stop the remaining rows.
                if(!link.array && link.current.isEmpty())continue;
                if(!link.nullable ||
                   (link.header() && !link.count && !removableLink(link)) || !originalOwner(link.key.guid))return false;
                requests.append(SessionFile::DeleteField{link.key.guid,link.key.name,link.array?15:1,
                    link.array?link.count:-1,link.key.index,link.current});
                continue;
            }
            ArrayTarget value;
            if(arrayTarget(item,value)){
                if(!originalOwner(value.key.guid) ||
                   (!value.count && !QtLinkRemovable(s.film,value.owner,value.key.name.constData())))return false;
                requests.append(SessionFile::DeleteField{value.key.guid,value.key.name,value.type,value.count,value.key.index,{}});
            }else{
                if(!valueAttribute(item,value))return false;
                requests.append(SessionFile::DeleteField{value.key.guid,value.key.name,value.type,-1,-1,{}});
            }
        }
        if(nothingToDo)*nothingToDo=requests.isEmpty();
        return !requests.isEmpty();
    }
    void deleteElementRows(QTreeWidgetItem *clicked=nullptr){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)return;
        pause();
        QVector<SessionFile::DeleteField> requests;
        bool nothingToDo=false;
        if(!elementDeleteSelection(clicked,requests,&nothingToDo)){
            if(nothingToDo)return;
            statusBar()->showMessage(tr("The selection includes a protected or unavailable row. Nothing was deleted."),5000);
            return;
        }
        QByteArray before;int count=0;
        auto error=renderSession(before,count);
        if(error.isEmpty())try{
            int focus=-1;
            auto after=SessionFile::deleteFields(before,requests,focus);
            const auto &first=requests.first();
            error=commitArray(FieldKey{first.owner,first.name,first.index},focus,tr("Remove"),before,after);
        }catch(const std::exception &ex){error=QString::fromLocal8Bit(ex.what());}
        if(!error.isEmpty())QMessageBox::warning(this,tr("Remove"),error);
    }
