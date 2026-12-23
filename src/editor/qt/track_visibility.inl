    // CQTrackGroupVisibilityDialog::PopulateTable_10c460. Keep the stock
    // Picture alias separate from its internal subClipTrackGroup name.
    void showTrackGroupVisibility(){
        if(movie || openRequested || !s.trackHost.filmId)return;
        pause();
        const bool scoped=!timeline->mode && timeline->insideClip();
        const QString parent=scoped?timeline->clipParent():clipGuid(s.trackHost.filmId);
        const QString label=tr("Track Group Visibility");
        QDialog dialog(this);
        dialog.setWindowTitle(label);dialog.setObjectName("TrackGroupVisibilityDialog");
        QVBoxLayout layout(&dialog);
        int owner=scoped?timeline->clipIndexOf(parent):-1;
        QLabel heading(owner>=0?tr("Shot  /  %1").arg(s.clips.at(owner).name):tr("Movie"));
        heading.setTextFormat(Qt::PlainText);
        layout.addWidget(&heading);
        QTableWidget table(0,2);
        table.setObjectName("TrackGroups");
        // SetupTableHeaders_10bfe0: an untitled fixed 20 px check column and
        // an interactive "Track Group Name" column that stretches.
        table.setHorizontalHeaderLabels({QString(),tr("Track Group Name")});
        table.horizontalHeaderItem(0)->setData(Qt::AccessibleTextRole,tr("Visible"));
        table.horizontalHeaderItem(0)->setToolTip(tr("Visible"));
        table.horizontalHeader()->setSectionResizeMode(0,QHeaderView::Fixed);
        table.horizontalHeader()->setSectionResizeMode(1,QHeaderView::Interactive);
        table.horizontalHeader()->setStretchLastSection(true);
        table.verticalHeader()->hide();
        table.verticalHeader()->setDefaultSectionSize(qMax(20,table.fontMetrics().height()+5));
        table.setColumnWidth(0,qMax(20,table.style()->pixelMetric(QStyle::PM_IndicatorWidth,nullptr,&table)+10));
        table.setMinimumSize(200,300);
        table.setSelectionMode(QAbstractItemView::SingleSelection);
        table.setEditTriggers(QAbstractItemView::DoubleClicked|QAbstractItemView::EditKeyPressed);
        layout.addWidget(&table);
        QSet<QString> seen;
        auto append=[&](QString key,QString name,bool visible){
            if(key.isEmpty() || seen.contains(key))return;
            seen.insert(key);
            int row=table.rowCount();table.insertRow(row);
            auto check=new QTableWidgetItem;
            check->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable|Qt::ItemIsUserCheckable);
            check->setCheckState(visible?Qt::Checked:Qt::Unchecked);
            check->setData(Qt::UserRole,key);check->setData(Qt::UserRole+1,visible);
            check->setData(Qt::AccessibleTextRole,tr("Show %1").arg(name));
            table.setItem(row,0,check);
            auto text=new QTableWidgetItem(name);
            text->setData(Qt::UserRole,name);
            text->setToolTip(tr("Double-click to rename this group."));
            table.setItem(row,1,text);
        };
        if(!scoped)append(s.pictureGroupId,timeline->pictureLabel(),s.pictureVisible);
        for(const auto &key:s.groupOrder){
            auto g=timeline->groupInfo(key);
            if(g.parent==parent)append(key,g.name,g.visible);
        }
        if(!scoped)for(const auto &track:s.tracks)
            if(track.added)append(track.groupKey,track.group,true);
        QLabel note;
        note.setWordWrap(true);layout.addWidget(&note);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        layout.addWidget(&buttons);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        const int scroll=timeline->trackScrollPosition();
        auto preview=[&]{
            bool valid=true;
            auto &flags=timeline->previewVisibility;
            auto &names=timeline->previewGroupNames;
            flags.clear();names.clear();
            for(int i=0;i<table.rowCount();++i){
                auto check=table.item(i,0),text=table.item(i,1);
                auto key=check->data(Qt::UserRole).toString();
                bool visible=check->checkState()==Qt::Checked;
                if(visible!=check->data(Qt::UserRole+1).toBool())flags.insert(key,visible);
                if(text->text()!=text->data(Qt::UserRole).toString()){
                    QString name=text->text().trimmed();
                    if(name.isEmpty())valid=false;
                    else names.insert(key,name);
                }
            }
            buttons.button(QDialogButtonBox::Ok)->setEnabled(valid);
            note.setText(!valid?tr("Enter a name for each renamed group."):
                !table.rowCount()?tr("This clip has no track groups."):
                timeline->showHiddenGroups?tr("Show Hidden Track Groups is on. Unchecked groups will remain visible in this view."):QString());
            note.setVisible(!note.text().isEmpty());
            timeline->updateClipScroll();timeline->update();
        };
        connect(&table,&QTableWidget::cellChanged,&dialog,preview);
        preview();dialog.resize(380,420);
        // Slot53/Slot54: geometry and header state under the dialog's object
        // name, header key suffixed with the column count as retail does.
        const QString headerKey=QStringLiteral("tableheader_%1").arg(table.columnCount());
        settings.beginGroup(dialog.objectName());
        dialog.restoreGeometry(settings.value("geometry").toByteArray());
        table.horizontalHeader()->restoreState(settings.value(headerKey).toByteArray());
        settings.endGroup();
        bool apply=dialog.exec()==QDialog::Accepted;
        settings.beginGroup(dialog.objectName());
        settings.setValue("geometry",dialog.saveGeometry());
        settings.setValue(headerKey,table.horizontalHeader()->saveState());
        settings.endGroup();
        QMap<QString,bool> flags;flags.swap(timeline->previewVisibility);
        QMap<QString,QString> names;names.swap(timeline->previewGroupNames);
        timeline->restoreTrackScroll(scroll);
        if(!apply || (flags.isEmpty() && names.isEmpty()) || movie || openRequested)return;
        QString error;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        try{
            ClipHistory::Change step;
            // OnCellChanged records each edit as "Change Attribute"; the
            // batched x64 step keeps that history label.
            step.label=tr("Change Attribute");step.from.frame=s.frame;
            step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
            step.from.explicitEmptyClips=step.to.explicitEmptyClips=timeline->clipIds.isEmpty();
            if(!timeline->clipIds.isEmpty())step.from.selection=step.to.selection=timeline->clipIds.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                auto after=TrackGroupEdit::setVisibility(before,parent,flags,names);
                error=finishTrackStructure(step,before,after,copies,s.frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
