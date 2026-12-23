    struct RowDrag {
        ElementClipboard clip;
        QVector<LinkTarget> links;
        QVector<SessionFile::DeleteField> fields;
        bool canMove=true,whole=false;
        int size()const{return int(clip.valueKind?fields.size():clip.roots.size());}
    };
    bool dragValue(QTreeWidgetItem *item,SessionFile::DeleteField &field,FieldChange &value,bool destination){
        ArrayTarget array;
        if(arrayTarget(item,array)){
            if(!originalOwner(array.key.guid))return false;
            field={array.key.guid,array.key.name,array.type,array.count,array.key.index,{}};
            if(destination)return true;
            if(array.key.index<0)return false;
            return fieldRead(-1,array.key,value);
        }
        FieldKey key;
        if(!fieldFor(item,key,value) || key.index!=-1 || !originalOwner(key.guid))return false;
        field={key.guid,key.name,value.type,-1,-1,{}};
        return true;
    }
    bool collectRowDrag(RowDrag &data){
        auto rows=elements->selectedItems();
        orderColorRows(rows);
        QSet<QTreeWidgetItem*> selected(rows.cbegin(),rows.cend());
        data.clip.file=s.file;
        QByteArray before;
        std::unique_ptr<dmx::Document> snapshot;
        for(auto item:rows){
            bool covered=false;
            for(auto p=item->parent();p;p=p->parent())if(selected.contains(p)){covered=true;break;}
            if(covered)continue;
            if(item->data(0,SizeRole).isValid()){
                if(!data.whole)pause();
                if(!appendArrayRows(item,data.clip,before,snapshot,nullptr,&data))return false;
                continue;
            }
            auto id=QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1());
            if(id.size()==16){
                if(data.clip.valueKind)return false;
                LinkTarget from;
                if(!linkTarget(item,from) || !from.array || !from.nullable || from.key.index<0)data.canMove=false;
                data.links.append(from);
                data.clip.roots.append(id);data.clip.types.append(rowClass(item).toUtf8());
            }else{
                SessionFile::DeleteField field;FieldChange value;
                if(!data.links.isEmpty() || !dragValue(item,field,value,false) ||
                   (data.clip.valueKind && value.kind()!=data.clip.valueKind))return false;
                data.fields.append(field);data.clip.values.append(value.value);data.clip.valueKind=value.kind();
                if(field.index<0)data.canMove=false;
            }
        }
        if(!data.clip.roots.isEmpty()){
            data.clip.id=data.clip.roots.first();data.clip.type=data.clip.types.first();
        }
        return data.size()>0;
    }
    QString applyRowDrop(RowDrag &data,LinkTarget link,SessionFile::DeleteField target,Qt::DropAction action,int edge){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || data.clip.file!=s.file)
            return tr("Wait for the current document to finish loading.");
        pause();
        const bool move=action==Qt::MoveAction,copy=action==Qt::CopyAction;
        auto &clip=data.clip;
        try{
            if(clip.valueKind){
                if(channelDropBlocked(target))return tr("The destination is no longer available.");
                QByteArray before;int count=0,focus=-1;
                auto error=renderSession(before,count);if(!error.isEmpty())return error;
                FieldKey key{target.owner,target.name,target.index};
                bool replace=target.type<=14 || (target.index>=0 && !edge);
                if(target.type>14)target.index=target.index<0?target.count:target.index+(edge>0);
                auto after=SessionFile::dropValues(before,data.fields,clip.values,target,move,replace,focus);
                if(after==before)return {};
                // Retail DropOnto/DropList (propeditor_r10.cpp:315,355,419)
                // label every value drop "Set Value".
                return commitArray(key,focus,tr("Set Value"),before,after);
            }
            const bool single=!data.whole && clip.roots.size()==1;
            if(single){
                clip.roots.clear();clip.types.clear();
                if(copy){
                    auto error=captureElement(clip.id,clip);if(!error.isEmpty())return error;
                }
            }else if(copy){
                QByteArray before;int count=0;
                auto error=renderSession(before,count);if(!error.isEmpty())return error;
                const auto live=ElementLinkCopy::populated(clip.roots);
                if(!live.isEmpty())clip.bytes=ElementLinkCopy::captureMany(before,live,&clip.borrowed);
            }
            // Retail ClassifyDrop kind 2 (elements into an element array)
            // runs DropList136e80: "Copy Element(s)" for a copy, else "Set
            // Element Value(s)". A single slot (kind 1, DropOnto132ec0)
            // keeps "Set Value".
            const bool intoArray=link.array && (!single || link.header() || edge!=0);
            const QString label=!intoArray?tr("Set Value"):copy?tr("Copy Element(s)"):tr("Set Element Value(s)");
            return changeLink(link,copy?LinkOp::Paste:LinkOp::Reference,label,clip,{},
                move && single?&data.links.first():nullptr,edge,move && !single?data.links:QVector<LinkTarget>{});
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
    }
    // Retail Slot94_12fa50: an element other than the displayed root.
    bool dropRootCandidate(const QByteArray &id){
        if(id.size()!=16 || id==elementDisplayed)return false;
        ElementPlace place;place.id=id;int handle=-1;
        return lookupElement(place,handle);
    }
    // A single element from another in-process view (ASE tree, storyboard,
    // property tree). It is resolved by ID in the current document only.
    bool externalRowDrag(const QMimeData *mime,RowDrag &data){
        const auto id=mime?mime->data("application/x-sfm-element-ref"):QByteArray();
        if(id.size()!=16 || movie || openRequested)return false;
        ElementPlace place;place.id=id;int handle=-1;
        if(!lookupElement(place,handle) || place.id!=id)return false;
        data={};
        data.clip.file=s.file;data.clip.id=id;data.clip.type=place.type.toUtf8();
        data.clip.roots.append(id);data.clip.types.append(data.clip.type);
        data.links.append(LinkTarget{});data.canMove=false;
        return true;
    }
    bool channelDropBlocked(const SessionFile::DeleteField &target){
        FieldKey key{target.owner,target.name,target.index};FieldChange value;
        if(target.type<=14)return !fieldRead(-1,key,value) || value.type!=target.type;
        FieldData owner={},array={};
        return !QtInspectInfo(-1,target.owner.constData(),owner) ||
               !QtResizableArray(s.film,owner.handle,target.name.constData(),array) || array.type!=target.type ||
               !fieldAllowed(key,array.owner);
    }
