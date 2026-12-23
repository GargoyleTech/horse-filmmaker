    // The two Element Viewer columns share the same selected rows. Restrict
    // commands to the views themselves so an inline name editor keeps Delete.
    bool treeMenuCommand(QWidget *focus,int command,bool execute){
        if(!focus || command<0 || command>3 || movie || openRequested || take ||
           inGame || scriptRunning || shown!=s.frame)return false;
        auto owns=[focus](QAbstractItemView *view){
            return view && (focus==view || focus==view->viewport());
        };
        // The NoFocus tree hands focus to its panel (its focus proxy).
        if(owns(sets) || focus==sets->focusProxy()){
            if(s.shotId==-1)return false;
            if(command==2){
                if(!Transfer::buffer.sets() || Transfer::buffer.data.isEmpty())return false;
                if(execute)pasteSets();
                return true;
            }
            const auto rows=sets->selectedItems();
            if(rows.isEmpty())return false;
            // Same whole-set test as transferSets. A mixed selection must
            // never silently delete only a subset of the highlighted rows.
            for(auto item:rows)if(!transferableSetRow(item))return false;
            if(execute){
                if(command==0)cutSets();
                else if(command==1)copySets();
                else deleteSets();
            }
            return true;
        }
        if(!owns(elements) && !owns(elementData))return false;
        const auto rows=elements->selectedItems();
        if(rows.isEmpty())return false;
        if(command==0 || command==3){
            QVector<SessionFile::DeleteField> requests;
            if(!elementDeleteSelection(nullptr,requests))return false;
            if(command==3){
                if(execute)deleteElementRows();
                return true;
            }
        }
        if(command==2){
            if(rows.size()!=1)return pasteSelectedColors(rows.first(),execute);
            auto row=rows.first();
            if(!treeMenuPasteTarget(row))return false;
            if(execute)pasteElementRows(row);
            return true;
        }

        // Mirror copyElementRows without rendering or changing the clipboard
        // while the menu is opening. Kind 1 represents linked elements.
        QSet<QTreeWidgetItem*> selected(rows.cbegin(),rows.cend());
        int kind=0;
        for(auto row:rows){
            bool covered=false;
            for(auto p=row->parent();p;p=p->parent())if(selected.contains(p)){covered=true;break;}
            if(covered)continue;
            int type=0;
            if(row->data(0,SizeRole).isValid()){
                ArrayTarget target;
                if(!clipboardArray(row,target))return false;
                type=target.type-14;
            }else{
                const auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
                if(id.size()==16){
                    if(!originalOwner(id))return false;
                    type=1;
                }else{
                    FieldKey key;FieldChange value;
                    if(fieldFor(row,key,value))type=value.kind();
                    else if(command!=1 || rows.size()!=1 || rowName(row).isEmpty())return false;
                }
            }
            if(kind && type!=kind)return false;
            kind=type;
        }
        if(execute)copyElementRows(command==0);
        return true;
    }
    bool treeMenuPasteTarget(QTreeWidgetItem *row){
        if(pasteSelectedColors(row,false))return true;
        if(elementClipboard.active()){
            if(!elementClipboard.valueKind){
                LinkTarget target;
                return linkTarget(row,target) && clipboardFitsLink(target,elementClipboard);
            }
            const auto count=elementClipboard.values.size();
            ArrayTarget target;
            if(arrayTarget(row,target) && (target.key.index<0 || count>1))
                return count>0 && count<=INT_MAX-target.count && target.type-14==elementClipboard.valueKind;
            if(count!=1)return false;
        }
        FieldKey key;FieldChange cell;
        const auto data=QApplication::clipboard()->mimeData();
        if(!data || !fieldFor(row,key,cell) ||
           (!materialOwners.contains(key.guid) && !originalOwner(key.guid)))return false;
        if(cell.kind()==8)return ElementColors::read(data).isValid();
        return data->hasText() && parseField(data->text(),cell) && validField(key,cell);
    }
