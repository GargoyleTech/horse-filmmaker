    // CQUndoEditor, 0x116250..0x116b80. Each row represents the state
    // AFTER an undo group. A double-click preserves the clicked group.
    QTableWidget *historyRows=nullptr;
    QPushButton *historyClear=nullptr;
    static int operationCount(const QUndoCommand *command){
        if(!command || !command->childCount())return 1;
        int count=0;
        for(int i=0;i<command->childCount();++i)count+=operationCount(command->child(i));
        return count;
    }
    int appliedOperations()const{
        int count=0;
        for(int i=0;i<history.index();++i)count+=operationCount(history.command(i));
        return count;
    }
    void refreshHistory(){
        if(!historyRows)return;
        auto &journal=ClipHistory::journal;
        auto table=historyRows;
        QSignalBlocker block(table);
        table->setUpdatesEnabled(false);
        table->clearContents();
        table->setRowCount(int(journal.back.size())+history.index());
        int row=0;
        auto add=[&](QString label,int operations,bool checkpoint){
            if(label.isEmpty())label=tr("Edit");
            auto text=new QTableWidgetItem(label);
            auto count=new QTableWidgetItem(QString::number(operations));
            for(auto item:{text,count}){
                item->setFlags(Qt::ItemIsEnabled);
                item->setToolTip(checkpoint?tr("%1\nSession checkpoint. Double-click to return to this state.").arg(label):
                    tr("%1\nDouble-click to undo later edits.").arg(label));
            }
            table->setItem(row,0,text);table->setItem(row++,1,count);
        };
        for(const auto &step:std::as_const(journal.back))add(step.label,step.operations,true);
        for(int i=0;i<history.index();++i){
            auto cmd=history.command(i);
            add(cmd->text(),operationCount(cmd),false);
        }
        table->scrollToBottom();
        table->setUpdatesEnabled(true);
        historyClear->setEnabled(row || history.canRedo() || !journal.forward.isEmpty());
    }
    bool historySnapshot(ClipHistory::State &state){
        QByteArray bytes;int overrides=0;
        QString error;
        try{
            error=renderSession(bytes,overrides);
            if(error.isEmpty() && !state.put(bytes))error=tr("Could not store a session checkpoint.");
        }catch(const std::exception &e){error=utf(e.what());}
        if(!error.isEmpty()){QMessageBox::warning(this,tr("History"),error);return false;}
        state.frame=s.frame;state.selectedClips=timeline->clipIds;
        if(cleanProject())state.generation=ClipHistory::journal.generation;
        return true;
    }
    void historyJump(int row,bool beforeFirst=false){
        auto &j=ClipHistory::journal;
        if(openRequested || movie || take || inGame || scriptRunning || j.pending.action || (row<0 && !beforeFirst) || graphGestureActive())return;
        int target=row+1-int(j.back.size());
        if(target>=history.index())return;
        pause();timeline->cancelFloatingPreview();
        if(target>=0){
            history.setIndex(target);
            ++s.revision;
            return;
        }
        // Jump in one host reload. Do not move either list until the host
        // confirms it loaded the requested DMX. Keep the actual rollback
        // state, which can be newer than the last structural checkpoint.
        auto rollback=j.basis;
        ClipHistory::Change tail;
        if(history.index() || loadedAdjustments){
            if(!historySnapshot(rollback))return;
            tail={j.basis,rollback,tr("Edits before history jump"),qMax(1,appliedOperations())};
        }
        // An earlier local Undo may have left a second group ahead of
        // the cursor. Its native command objects cannot survive a reload.
        // Capture the far end and restore the cursor before scheduling.
        ClipHistory::Change undone;
        if(history.canRedo()){
            const int cursor=history.index();
            int operations=0;
            for(int i=cursor;i<history.count();++i)operations+=operationCount(history.command(i));
            undone.from=rollback;
            undone.label=cursor+1==history.count()?history.command(cursor)->text():tr("Remaining edits");
            undone.operations=operations;
            QSignalBlocker block(&history);
            history.setIndex(history.count());
            bool captured=historySnapshot(undone.to);
            history.setIndex(cursor);
            if(!captured)return;
        }
        scheduleStructure(-1,j.back.at(row+1));
        j.pending.undone=undone;
        j.pending.reverseCount=-target;
        j.pending.rollback=rollback;
        j.pending.trailing=tail;
    }
    void clearHistory(){
        auto &j=ClipHistory::journal;
        if(openRequested || movie || take || inGame || scriptRunning || j.pending.action)return;
        if(QMessageBox::question(this,tr("Clear History"),tr("Discard all undo and redo steps? Your current edits will remain in the session."),
           QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes)return;
        pause();timeline->cancelFloatingPreview();
        if(history.index() || loadedAdjustments){
            ClipHistory::State current;
            if(!historySnapshot(current))return;
            j.floor=current;
        }
        restoredUnsaved=!cleanProject();
        j.back.clear();j.forward.clear();history.clear();
        dirty(history.isClean());markRecovery();refreshEditMenu();refreshHistory();
    }
    void installHistory(){
        class Delegate final:public QStyledItemDelegate {
        public:
            using QStyledItemDelegate::QStyledItemDelegate;
            void paint(QPainter *p,const QStyleOptionViewItem &item,const QModelIndex &index)const override{
                auto opt=item;opt.state&=~QStyle::State_HasFocus;
                QStyledItemDelegate::paint(p,opt,index);
            }
        };
        auto page=new QWidget;
        page->setObjectName("QUndoEditor");
        workspace->registerPage(PanelWorkspace::History,page);
        auto layout=new QVBoxLayout(page);layout->setContentsMargins(2,2,2,0);layout->setSpacing(0);
        auto table=historyRows=new QTableWidget(0,2,page);
        table->setHorizontalHeaderLabels({tr("Undo"),tr("Operations")});
        table->setItemDelegate(new Delegate(table));
        table->verticalHeader()->setMinimumSectionSize(16);
        table->verticalHeader()->setDefaultSectionSize(20);
        table->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);
        table->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Fixed);
        table->setColumnWidth(1,80);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        layout->addWidget(table,1);
        auto bar=new QWidget(page);bar->setFixedHeight(42);layout->addWidget(bar);
        // Retail 0x116770: Clear at (2,8,80,26), Refresh at Clear.right()+6.
        historyClear=new QPushButton(tr("Clear"),bar);historyClear->setGeometry(2,8,80,26);
        historyClear->setAutoDefault(false);
        auto refresh=new QPushButton(tr("Refresh"),bar);refresh->setGeometry(historyClear->geometry().right()+6,8,80,26);
        refresh->setAutoDefault(false);
        connect(refresh,&QPushButton::clicked,this,[this]{refreshHistory();});
        connect(historyClear,&QPushButton::clicked,this,[this]{clearHistory();});
        connect(table,&QTableWidget::cellDoubleClicked,this,[this](int row,int){historyJump(row);});
        connect(&history,&QUndoStack::indexChanged,this,[this]{
            if(workspace->active(PanelWorkspace::History))refreshHistory();
        });
        refreshHistory();
    }
