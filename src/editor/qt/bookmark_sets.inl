// CQEditBookmarkSetsDialog, retail 0xe88e0 through 0xe8d30.
// Keep a modeless window bound to the clip it was opened for. The editor
// owns these windows and the undo stack for the lifetime of markTracks.
void editBookmarkSets(){
    pause();
    auto track=timeline->currentMarks();
    if(!track)return;
    for(auto w:findChildren<QDialog*>("EditActiveBookmarkSetsWindow",Qt::FindDirectChildrenOnly)){
        if(w->isVisible() && w->property("clip").value<void*>()==track->host.clip){
            w->showNormal();w->raise();w->activateWindow();return;
        }
    }
    auto dlg=new QDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setObjectName("EditActiveBookmarkSetsWindow");
    dlg->setProperty("clip",QVariant::fromValue(track->host.clip));
    dlg->setWindowTitle(tr("Edit Bookmark Sets"));
    auto layout=new QVBoxLayout(dlg);
    auto status=new QLabel;
    status->setObjectName("StatusLabel");
    auto font=status->font();font.setBold(true);status->setFont(font);
    int owner=timeline->insideClip()?timeline->clipIndexOf(timeline->clipParent()):-1;
    const QString title=timeline->mode?s.shot:(owner>=0?s.clips.at(owner).name:tr("Movie"));
    status->setTextFormat(Qt::PlainText);
    layout->addWidget(status);
    auto table=new QTableWidget(0,3);
    table->setHorizontalHeaderLabels({QString(),QString(),tr("Name")});
    table->horizontalHeader()->setMinimumSectionSize(22);
    table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);
    table->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Fixed);
    table->setColumnWidth(0,26);table->setColumnWidth(1,70);
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->setDefaultSectionSize(22);
    table->verticalHeader()->setSectionsClickable(true);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setMinimumSize(360,170);
    layout->addWidget(table);
    auto buttons=new QDialogButtonBox;
    auto all=buttons->addButton(tr("Select All"),QDialogButtonBox::ResetRole);
    auto del=buttons->addButton(tr("Delete"),QDialogButtonBox::DestructiveRole);
    auto add=buttons->addButton(tr("New"),QDialogButtonBox::ActionRole);
    for(auto b:{all,del,add})b->setAutoDefault(false);
    buttons->addButton(QDialogButtonBox::Ok)->setDefault(true);
    connect(buttons,&QDialogButtonBox::accepted,dlg,&QDialog::accept);
    layout->addWidget(buttons);
    auto checked=[table]{
        QSet<QByteArray> ids;
        for(int r=1;r<table->rowCount();++r)
            if(auto box=table->item(r,0);box && box->checkState()==Qt::Checked)
                ids.insert(box->data(Qt::UserRole).toByteArray());
        return ids;
    };
    auto refresh=[=]{
        const auto &list=track->list;
        const auto keep=checked();
        const QSignalBlocker guard(table);
        table->setRowCount(list.sets.size());
        for(int i=0;i<list.sets.size();++i){
            const auto &set=list.sets.at(i);
            auto cell=[&](int col,const QString &text,Qt::ItemFlags flags){
                auto item=table->item(i,col);
                if(!item){item=new QTableWidgetItem;table->setItem(i,col,item);}
                item->setData(Qt::UserRole,set.id);item->setFlags(flags|Qt::ItemIsEnabled);
                if(item->text()!=text)item->setText(text);
                return item;
            };
            if(i)cell(0,{},Qt::ItemIsUserCheckable|Qt::ItemIsSelectable)->setCheckState(keep.contains(set.id)?Qt::Checked:Qt::Unchecked);
            auto active=cell(1,i==list.active?tr("Active"):QString(),Qt::ItemIsSelectable);
            active->setToolTip(tr("Click here or on the row number to activate this set"));
            cell(2,set.name,Qt::ItemIsEditable|Qt::ItemIsSelectable)->setToolTip(tr("%1 bookmarks").arg(set.marks.size()));
        }
        status->setText(tr("Total %1 bookmark sets.    %2").arg(list.sets.size()).arg(title));
        all->setEnabled(list.sets.size()>1);del->setEnabled(!checked().isEmpty());
        add->setEnabled(list.sets.size()<4096);
    };
    auto commit=[=](const MarkList &next,QString action){
        if(track==timeline->currentMarks() && track->list.active!=next.active){
            timeline->selectedMark.clear();timeline->markAnchor.clear();timeline->markFocus.clear();
        }
        timeline->editMarks(track,next,action);
    };
    auto activate=[=](int row){
        auto next=track->list;
        if(row<0 || row>=next.sets.size())return;
        next.active=row;commit(next,tr("Switch Active BookmarkSet"));
    };
    connect(table->verticalHeader(),&QHeaderView::sectionClicked,dlg,activate);
    connect(table,&QTableWidget::cellClicked,dlg,[=](int r,int c){if(c==1)activate(r);});
    connect(table,&QTableWidget::cellChanged,dlg,[=](int r,int c){
        if(!c){del->setEnabled(!checked().isEmpty());return;}
        if(c!=2)return;
        auto next=track->list;
        auto item=table->item(r,c);
        if(!item || r>=next.sets.size() || next.sets[r].id!=item->data(Qt::UserRole).toByteArray())return;
        const auto name=item->text().trimmed();
        if(!name.isEmpty()){next.sets[r].name=name;commit(next,tr("Change Attribute of Bookmark Set"));}
        refresh();
    });
    connect(all,&QPushButton::clicked,dlg,[=]{
        const QSignalBlocker guard(table);
        for(int i=1;i<table->rowCount();++i)table->item(i,0)->setCheckState(Qt::Checked);
        del->setEnabled(table->rowCount()>1);
    });
    connect(del,&QPushButton::clicked,dlg,[=]{
        auto next=track->list;
        auto remove=checked();
        for(int i=next.sets.size()-1;i>0;--i)if(remove.contains(next.sets.at(i).id)){
            next.sets.remove(i);
            if(next.active==i)next.active=0;
            else if(next.active>i)--next.active;
        }
        commit(next,tr("Remove Bookmark Set"));
    });
    // CQEditBookmarkSetsDialog::OnNew calls AddBookmarkSet_b1e90("Bookmark Set")
    // directly: no prompt. The new set becomes active and is renamed inline.
    connect(add,&QPushButton::clicked,dlg,[=]{
        auto next=track->list;
        if(next.sets.size()>=4096)return;
        next.active=next.sets.size();next.sets.append({QUuid::createUuid().toRfc4122(),QStringLiteral("Bookmark Set"),{}});
        commit(next,tr("Add Bookmark Set"));
        table->scrollToBottom();
    });
    connect(&history,&QUndoStack::indexChanged,dlg,refresh);
    refresh();
    dlg->resize(724,490);
    // Retail Slot53/Slot54 restore and save "geometry" plus "tableheader_3"
    // (the header saveState) under the dialog's objectName group.
    restoreShotSettings("EditActiveBookmarkSetsWindow",table,dlg,3);
    connect(dlg,&QDialog::finished,this,[=]{saveShotSettings("EditActiveBookmarkSetsWindow",table,dlg,3);});
    dlg->show();
}
