    QMap<QString,bool> filterExpansion;
    QList<QPersistentModelIndex> filterHits;
    int filterShot=-1;
    ClipHistory::TreePosition beforeFilter;
    ClipHistory::SetView pendingSetView;
    ClipHistory::TreePosition setPosition()const{
        ClipHistory::TreePosition pos;
        pos.vertical=sets->verticalScrollBar()->value();
        pos.horizontal=sets->horizontalScrollBar()->value();
        if(auto row=sets->itemAt(QPoint(1,0))){
            pos.top=filterIdentity(row);
            pos.inset=-sets->visualItemRect(row).top();
        }
        return pos;
    }
    void resumeSetPosition(const ClipHistory::TreePosition &pos){
        sets->doItemsLayout();
        auto bar=sets->verticalScrollBar();
        bar->setValue(pos.vertical);
        if(!pos.top.isEmpty())for(QTreeWidgetItemIterator it(sets);*it;++it){
            auto row=*it;
            if(filterIdentity(row)!=pos.top || sets->visualItemRect(row).isEmpty())continue;
            sets->scrollToItem(row,QAbstractItemView::PositionAtTop);
            if(sets->verticalScrollMode()==QAbstractItemView::ScrollPerPixel)
                bar->setValue(bar->value()+pos.inset);
            break;
        }
        sets->horizontalScrollBar()->setValue(pos.horizontal);
    }
    void captureSetView(const ClipHistory::State &goal){
        auto &view=ClipHistory::journal.sets;
        view={};
        if(s.shotId==-1 || lastShot!=s.shotId)return;
        // A command that deliberately focuses a different object must
        // reveal it, even when the old search would exclude it.
        if(!goal.object.isEmpty() && goal.object!=objectId(sets->currentItem()))return;
        view.shot=s.uid(s.shotId);
        view.visible=setPosition();
        if(filteringSets && filterShot==s.shotId){
            view.query=filter->text();
            view.unfiltered=beforeFilter;
            view.expansion=filterExpansion;
            for(QTreeWidgetItemIterator it(sets);*it;++it)
                if((*it)->childCount() && !(*it)->isHidden())
                    view.filteredExpansion[filterIdentity(*it)]=(*it)->isExpanded();
        }
    }
    void restoreSetView(){
        if(pendingSetView.shot.isEmpty() || s.shotId==-1){search();return;}
        auto view=std::move(pendingSetView);
        pendingSetView={};
        if(view.shot!=s.uid(s.shotId)){search();return;}
        if(!view.query.isEmpty()){
            QSignalBlocker block(filter);
            filter->setText(view.query);
            filterShot=s.shotId;filteringSets=true;
            beforeFilter=view.unfiltered;
            filterExpansion=std::move(view.expansion);
        }
        search();
        QSignalBlocker block(sets);
        if(!view.filteredExpansion.isEmpty())for(QTreeWidgetItemIterator it(sets);*it;++it){
            if(!(*it)->childCount())continue;
            auto value=view.filteredExpansion.constFind(filterIdentity(*it));
            if(value!=view.filteredExpansion.cend())(*it)->setExpanded(value.value());
        }
        resumeSetPosition(view.visible);
    }
    bool filteringSets=false;
    QToolButton *filterCount=nullptr;
    QAction *revealFiltered=nullptr,*dropFiltered=nullptr;
    // selectedItems() excludes hidden rows. Keep them for view restoration
    // only. Editing commands still operate on the visible selection.
    QList<QTreeWidgetItem*> rememberedControls()const{
        auto rows=sets->selectedItems();
        if(filteringSets)for(QTreeWidgetItemIterator it(sets,QTreeWidgetItemIterator::Selected);*it;++it)
            if((*it)->isHidden() && !controlSuppressed(*it) && !rows.contains(*it))rows<<*it;
        return rows;
    }
    QList<QTreeWidgetItem*> filteredSelection()const{
        QList<QTreeWidgetItem*> rows;
        if(filteringSets)for(QTreeWidgetItemIterator it(sets,QTreeWidgetItemIterator::Selected);*it;++it)
            if((*it)->isHidden() && !controlSuppressed(*it))rows<<*it;
        return rows;
    }
    void updateFilterCount(){
        if(!filteringSets){filterCount->hide();return;}
        const int hidden=filteredSelection().size();
        const int matches=filterHits.size();
        const int current=filterHits.indexOf(QPersistentModelIndex(sets->currentIndex()));
        const QString position=current>=0?tr("%1 / %2").arg(current+1).arg(matches):QString::number(matches);
        filterCount->setText(hidden?tr("%1 • %2 hidden").arg(position).arg(hidden):position);
        const QString description=current>=0?tr("Match %1 of %2.").arg(current+1).arg(matches):
            tr("%1 matching branches; no current match.").arg(matches);
        filterCount->setToolTip(hidden?tr("%1 The filter hides %2 selected rows. Click to reveal or deselect them.").arg(description).arg(hidden):
            tr("%1 Choose how to select matches and clear the filter.").arg(description));
        filterCount->setAccessibleName(description);
        filterCount->setEnabled(matches || hidden);
        for(auto action:filterCount->menu()->actions()){
            if(action==revealFiltered || action==dropFiltered || action->isSeparator())action->setVisible(hidden>0);
            else action->setEnabled(matches>0);
        }
        filterCount->show();
    }
    void changeFilteredSelection(bool reveal){
        if(syncing || filterShot!=s.shotId)return;
        auto rows=filteredSelection();
        if(rows.isEmpty())return;
        Floating::finish(history);
        {
            QSignalBlocker block(sets);
            if(reveal){
                syncing=true;filter->clear();syncing=false;
                for(auto row:rows)for(auto p=row->parent();p;p=p->parent())p->setExpanded(true);
                sets->setCurrentItem(rows.first(),0,QItemSelectionModel::NoUpdate);
                sets->scrollToItem(rows.first());
            }else{
                for(auto row:rows)row->setSelected(false);
                if(rows.contains(sets->currentItem()))sets->setCurrentItem(sets->selectedItems().value(0),0,QItemSelectionModel::NoUpdate);
                updateFilterCount();
            }
        }
        forgetBank();treeChanged();sets->setFocus();
    }
    void initFilterActions(QHBoxLayout *toolbar){
        filterCount=new QToolButton;
        filterCount->setObjectName("aseMatchCount");
        filterCount->setPopupMode(QToolButton::InstantPopup);
        filterCount->setToolTip(tr("Matching branches. Choose how to select them and clear the filter."));
        filterCount->setAccessibleName(tr("Select matching branches"));
        auto menu=new QMenu(filterCount);
        filterCount->setMenu(menu);
        auto add=[&](QString text,QItemSelectionModel::SelectionFlag op){
            menu->addAction(text,this,[this,op]{selectMatches(op);});
        };
        add(tr("Select All Matches\tCtrl+Enter"),QItemSelectionModel::ClearAndSelect);
        add(tr("Add Matches to Selection\tCtrl+Shift+Enter"),QItemSelectionModel::Select);
        add(tr("Deselect Matching Rows"),QItemSelectionModel::Deselect);
        menu->addSeparator();
        revealFiltered=menu->addAction(tr("Reveal Hidden Selection"),this,[this]{changeFilteredSelection(true);});
        dropFiltered=menu->addAction(tr("Deselect Hidden Rows"),this,[this]{changeFilteredSelection(false);});
        filterCount->hide();toolbar->addWidget(filterCount);
    }
    void selectMatches(QItemSelectionModel::SelectionFlag op){
        if(syncing || !filteringSets || filterShot!=s.shotId)return;
        // Only include rows that completed the query. Ancestors kept for
        // navigation would expand the bank to unrelated controls.
        QItemSelection hits;
        for(const auto &index:filterHits){
            if(!index.isValid() || index.model()!=sets->model())continue;
            if(!(index.flags()&Qt::ItemIsSelectable) || !(index.flags()&Qt::ItemIsEnabled))continue;
            hits.select(index,index);
        }
        if(hits.isEmpty())return;
        Floating::finish(history);
        auto model=sets->selectionModel();
        {
            // Unhide other selections before changing the selection model.
            // Rebuild sliders and graph rows once for the complete result.
            QSignalBlocker treeBlock(sets);
            syncing=true;filter->clear();syncing=false;
            model->select(hits,op|QItemSelectionModel::Rows);
            auto current=model->currentIndex();
            if(op!=QItemSelectionModel::Deselect)current=hits.first().topLeft();
            else if(!model->isSelected(current))current=model->selectedRows().value(0);
            model->setCurrentIndex(current,QItemSelectionModel::NoUpdate);
        }
        forgetBank();treeChanged();
        if(auto row=sets->currentItem())sets->scrollToItem(row);
        sets->setFocus();
    }
    static QString filterIdentity(QTreeWidgetItem *row){
        auto key=rowIdentity(row);
        if(!key.isEmpty())return key;
        return (row->parent()?filterIdentity(row->parent()):QString())+"/"+row->text(0);
    }
    bool unfilteredOpen(QTreeWidgetItem *row)const{
        return filteringSets?filterExpansion.value(filterIdentity(row),row->isExpanded()):row->isExpanded();
    }
    bool matchBranch(QTreeWidgetItem *row,QStringList terms){
        if(controlSuppressed(row)){row->setHidden(true);return false;}
        bool inherited=terms.isEmpty();
        if(!inherited){
            QString label=row->text(0);
            if(row->data(0,StereoPeerRole).isValid())
                for(int role:{int(Qt::UserRole)+2,int(StereoPeerRole)})
                    if(auto c=curveFor(row->data(0,role).toString()))label+=" "+c->name;
            terms.removeIf([&](const QString &word){return label.contains(word,Qt::CaseInsensitive);});
            if(terms.isEmpty())filterHits.append(QPersistentModelIndex(sets->indexFromItem(row)));
        }
        bool keep=terms.isEmpty();
        for(int i=0;i<row->childCount();++i)keep=matchBranch(row->child(i),terms)||keep;
        row->setHidden(!keep);
        if(row->childCount() && filteringSets){
            const auto key=filterIdentity(row);
            if(!filterExpansion.contains(key))filterExpansion.insert(key,row->isExpanded());
            row->setExpanded((keep && !inherited) || filterExpansion.value(key));
        }
        return keep;
    }
    void search(){
        const auto terms=filter->text().simplified().split(' ',Qt::SkipEmptyParts);
        filterHits.clear();
        if(filteringSets && s.shotId!=filterShot){filterExpansion.clear();filteringSets=false;}
        if(!filteringSets && !terms.isEmpty()){
            filterShot=s.shotId;beforeFilter=setPosition();filteringSets=true;
        }
        {
            QSignalBlocker block(sets);
            for(int n=0;n<sets->topLevelItemCount();n++)matchBranch(sets->topLevelItem(n),terms);
            if(filteringSets && terms.isEmpty()){
                filterExpansion.clear();filteringSets=false;
                resumeSetPosition(beforeFilter);
            }
        }
        updateFilterCount();
        if(!syncing){forgetBank();selectControl();}
    }
    bool filterKey(QKeyEvent *key){
        if(key->key()!=Qt::Key_Escape && key->key()!=Qt::Key_Return && key->key()!=Qt::Key_Enter)return false;
        key->accept();
        if(key->type()==QEvent::ShortcutOverride)return true;
        if(key->key()==Qt::Key_Escape){filter->clear();sets->setFocus();return true;}
        const int count=filterHits.size();
        if(!count)return true;
        if(key->modifiers()&Qt::ControlModifier){
            if(!key->isAutoRepeat())selectMatches((key->modifiers()&Qt::ShiftModifier)?
                QItemSelectionModel::Select:QItemSelectionModel::ClearAndSelect);
            return true;
        }
        int index=filterHits.indexOf(QPersistentModelIndex(sets->currentIndex()));
        index=(key->modifiers()&Qt::ShiftModifier)?(index<=0?count-1:index-1):(index+1)%count;
        if(auto row=sets->itemFromIndex(filterHits.at(index))){
            // A user can collapse a matching branch after filtering. Reveal
            // the destination before scrolling to it, while leaving the
            // saved pre-filter expansion state intact.
            for(auto parent=row->parent();parent;parent=parent->parent())parent->setExpanded(true);
            sets->scrollToItem(row);
            sets->setCurrentItem(row,0,QItemSelectionModel::ClearAndSelect|QItemSelectionModel::Rows);
        }
        return true;
    }
