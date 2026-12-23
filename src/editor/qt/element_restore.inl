    // Reconstruct from stable IDs and tree paths. All native handles and tree
    // items from the previous Editor instance expired when its host closed.
    static QString viewerPath(QTreeWidgetItem *item){
        QStringList parts;
        for(;item && item->parent();item=item->parent())parts.prepend(rowLabel(item));
        return parts.join(QChar(31));
    }
    ClipHistory::Viewer captureViewer(const FieldKey &goal){
        ClipHistory::Viewer saved;
        saved.root=elementDisplayed;
        saved.source=inspectSource->currentIndex();
        saved.columns=elementData->header()->saveState();
        saved.dataX=elementData->horizontalScrollBar()->value();
        saved.cursor=elementCursor;
        for(const auto &place:elementVisits)saved.visits.append(place.id);
        saved.filter=fieldFilter->text();
        saved.x=elements->horizontalScrollBar()->value();
        saved.y=elements->verticalScrollBar()->value();
        for(QTreeWidgetItemIterator it(elements);*it;++it)
            if((*it)->isExpanded())saved.expanded.insert(viewerPath(*it));
        for(auto p=elements->currentItem();p;p=p->parent())
            if(p->data(0,GuidRole).toString().toLatin1()==goal.guid.toHex()){
                saved.ownerPath=viewerPath(p);break;
            }
        return saved;
    }
    QTreeWidgetItem *restoreViewerRoot(const ClipHistory::Viewer &saved,const FieldKey &request){
        if(!saved.columns.isEmpty()){elementData->header()->restoreState(saved.columns);sizeElementColumns();}
        ElementPlace place;place.id=saved.root;
        int handle=-1;
        if(saved.root.isEmpty() || !lookupElement(place,handle))return nullptr;
        elementVisits.clear();elementCursor=-1;
        for(int i=0;i<saved.visits.size();++i){
            ElementPlace entry;entry.id=saved.visits[i];
            int id=-1;
            if(!lookupElement(entry,id))continue;
            if(i==saved.cursor)elementCursor=int(elementVisits.size());
            elementVisits.append(entry);
        }
        int source=saved.source;
        int native=source==0?s.shotId:source==1?inspectCamera:source==2?inspectFilm:source==3?inspectRoot:-1;
        if(native!=handle)pinElement(handle,place.name);
        else{
            QSignalBlocker block(inspectSource);
            inspectSource->setCurrentIndex(source);
            showElements();refreshElements();
        }
        if(elementDisplayed!=saved.root)return nullptr;
        QTreeWidgetItem *owner=nullptr;
        const auto guid=request.guid.toHex();
        QSignalBlocker block(elements);
        for(QTreeWidgetItemIterator it(elements);*it;++it){
            auto row=*it;
            auto path=viewerPath(row);
            if(saved.expanded.contains(path)){
                inspectBranch(row);row->setExpanded(true);syncElementRow(row);
            }
            if(row->data(0,GuidRole).toString().toLatin1()==guid &&
               row->childCount() && (!owner || path==saved.ownerPath))owner=row;
        }
        return owner;
    }
    void restoreArray(const FieldKey &request){
        auto saved=std::exchange(ClipHistory::journal.viewer,ClipHistory::Viewer{});
        auto owner=restoreViewerRoot(saved,request);
        if(!owner){
            ElementPlace place;place.id=request.guid;
            navigateElement(place);
            if(elementDisplayed!=request.guid)return;
            owner=elements->topLevelItem(0);
            if(!owner)return;
        }
        auto target=owner;
        for(int i=0;i<owner->childCount();++i){
            auto item=owner->child(i);
            if(rowLabel(item).toUtf8()!=request.name)continue;
            target=item;
            int n=request.index;
            if(item->data(0,ArrayRole).isValid() && n>=0 && n<item->data(0,SizeRole).toInt()){
                item->setExpanded(true);
                if(item->data(0,SizeRole).toInt()>128){
                    auto page=item->child(n/128);
                    if(page){page->setExpanded(true);item=page;}
                }
                if(auto child=item->child(n%128))target=child;
            }
            break;
        }
        for(auto p=target->parent();p;p=p->parent())p->setExpanded(true);
        if(saved.root==elementDisplayed){
            fieldFilter->setText(saved.filter);
            if(target->isHidden())fieldFilter->clear();
        }
        elements->setCurrentItem(target);
        elements->doItemsLayout();elementData->doItemsLayout();
        if(saved.root==elementDisplayed)elements->verticalScrollBar()->setValue(saved.y);
        elements->scrollToItem(target);
        elements->horizontalScrollBar()->setValue(saved.x);
        elementData->horizontalScrollBar()->setValue(saved.dataX);
        elements->setFocus(Qt::OtherFocusReason);
    }
