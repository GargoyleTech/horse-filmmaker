// CQWorkshopFilesEditor (0x1bc2d0). The browser and publisher share
// the isolated Workshop client. Opening a saved layout does no Steam I/O.
class CommunityPanel final:public QWidget {
    QSplitter *split;
    QTableWidget *table;
    QWidget *details;
    QLabel *status,*notice,*tags,*owner,*requests;
    QLineEdit *filter,*title;
    QPlainTextEdit *description;
    QComboBox *visibility;
    QPushButton *refresh,*toggle,*updateItem;
    QToolButton *inspector;
    QProgressBar *progress;
    QProcess client;
    QTimer timeout;
    QJsonObject snapshot;
    QString selected[2],operation,pendingId;
    bool subscribed=false,busy=false,stale=false;
    std::function<void()> pause;
    QString account()const{return snapshot.value("account").toString();}
    QJsonObject files()const{return snapshot.value(subscribed?"subscribed":"published").toObject();}
    QString current()const{
        int row=table->currentRow();
        if(row<0 || table->isRowHidden(row))return {};
        auto item=table->item(row,4);return item?item->text():QString();
    }
    static QString visibilityName(int n){
        return QStringList{"Public","Friends Only","Private","Unlisted"}.value(n,"Unknown");
    }
    static QString typeName(int n){
        return QStringList{"Community","Microtransaction","Collection","Image","Video","Screenshot"}.value(n,"Unknown");
    }
    void inspect(){
        auto id=current();
        if(!id.isEmpty())selected[subscribed]=id;
        auto data=files().value(id).toObject();
        const bool valid=!id.isEmpty() && !data.isEmpty() && !data.contains("error");
        int category=categoryOf(data);
        bool edit=valid && !busy && !stale && !subscribed && data.value("eligible").toBool() &&
            category>=0 && !data.value("truncated").toBool() && data.value("visibility").toInt(-1)>=0 &&
            data.value("visibility").toInt()<3;
        title->setText(data.value("title").toString());title->setCursorPosition(0);
        description->setPlainText(data.value("description").toString());
        visibility->setCurrentIndex(data.value("visibility").toInt(-1));
        title->setReadOnly(!edit);description->setReadOnly(!edit);visibility->setEnabled(edit);
        auto author=data.value("owner").toString();
        owner->setText(valid?snapshot.value("names").toObject().value(author).toString(author):QString());
        auto labels=data.value("tags").toString().split(',',Qt::SkipEmptyParts);
        QStringList games,characters,types;
        const QStringList gameTags={"Team Fortress","Half-Life","Portal","Left 4 Dead","Dota","Counter-Strike","Day Of Defeat","Alien Swarm","Other"};
        const QStringList people={"Scout","Soldier","Pyro","Demoman","Heavy","Engineer","Medic","Sniper","Spy","All Class"};
        for(auto tag:labels){
            tag=tag.trimmed();
            if(gameTags.contains(tag,Qt::CaseInsensitive))games<<tag;
            else if(people.contains(tag,Qt::CaseInsensitive))characters<<tag;
            else if(tag.compare("SFM",Qt::CaseInsensitive))types<<tag;
        }
        tags->setText(valid?tr("Game    %1\nType    %2\nCharacter    %3").arg(games.join(", "),types.join(", "),characters.join(", ")):QString());
        updateItem->setText(subscribed?tr("Install / Update..."):tr("Update"));
        updateItem->setEnabled(edit || (subscribed && valid && !busy && !stale && data.value("eligible").toBool()));
        updateItem->setToolTip(subscribed?tr("Review the downloaded files before installing."):tr("Choose files and review changes before publishing."));
    }
    void applyFilter(){
        const auto text=filter->text().trimmed();
        int match=-1,first=-1;
        for(int i=0;i<table->rowCount();++i){
            bool show=text.isEmpty();
            for(int c=0;!show && c<table->columnCount();++c)show=table->item(i,c)->text().contains(text,Qt::CaseInsensitive);
            table->setRowHidden(i,!show);
            if(!show)continue;
            if(first<0)first=i;
            if(table->item(i,4)->text()==selected[subscribed])match=i;
        }
        QSignalBlocker block(table);
        int row=match>=0?match:first;
        if(row!=table->currentRow() || row<0){
            table->setCurrentCell(row,0);inspect();
        }
    }
    void redraw(){
        QSignalBlocker block(table);
        const auto list=files();
        table->setSortingEnabled(false);
        table->clearContents();table->setRowCount(list.size());
        int row=0;
        for(auto it=list.begin();it!=list.end();++it){
            const auto id=it.key();auto data=it.value().toObject();
            bool error=data.contains("error");
            const QStringList values={
                error?tr("Steam error %1").arg(data.value("error").toInt()):data.value("title").toString(),
                data.value("tags").toString(),error?QString():typeName(data.value("kind").toInt(-1)),
                data.value("filename").toString(),id,QString(),
                error?QString():visibilityName(data.value("visibility").toInt(-1)),data.value("url").toString()};
            for(int col=0;col<values.size();++col){
                auto cell=new QTableWidgetItem(values[col]);
                if(col==5 && !error && data.contains("size"))cell->setData(Qt::DisplayRole,data.value("size").toInteger());
                cell->setToolTip(cell->text());table->setItem(row,col,cell);
            }
            ++row;
        }
        table->setSortingEnabled(true);
        applyFilter();inspect();
        QString summary=tr("Press 'Refresh' to get updated data.");
        if(!account().isEmpty()){
            summary=tr("%1 %2 %3").arg(list.size()).arg(subscribed?tr("subscribed"):tr("published"),list.size()==1?tr("file"):tr("files"));
            if(snapshot.contains("quotaTotal") && snapshot.contains("quotaAvailable"))
                summary+=tr(" - Quota (MB): %1 available %2 total").arg(snapshot.value("quotaAvailable").toDouble()/1048576.,0,'f',3).arg(snapshot.value("quotaTotal").toDouble()/1048576.,0,'f',3);
            // Retail workshopfiles_status.cpp (0x1bb180) link wording and colour.
            summary+=tr(" - Goto <a href='https://steamcommunity.com/my/' style='color: #9c8f62;'>Profile</a> | "
                        "<a href='https://steamcommunity.com/my/videos/?appid=1840' style='color: #9c8f62;'>Videos</a> | "
                        "<a href='https://steamcommunity.com/my/images/?appid=1840' style='color: #9c8f62;'>Images</a>");
        }
        status->setText(summary);
    }
    void finish(QString error={}){
        timeout.stop();busy=false;
        operation.clear();pendingId.clear();
        refresh->setEnabled(true);toggle->setEnabled(true);progress->hide();requests->hide();
        if(!error.isEmpty()){
            stale=true;
            if(!account().isEmpty())error+=tr(" Showing the last successful list. Refresh before making changes.");
        }
        notice->setText(error);notice->setVisible(!error.isEmpty());redraw();
    }
    void completed(int code,QProcess::ExitStatus exit){
        QByteArray payload;QString error;
        for(auto line:client.readAllStandardOutput().split('\n')){
            if(line.startsWith("SFM_WORKSHOP "))payload=line.mid(13);
            if(line.startsWith("SFM_ERROR "))error=QString::fromUtf8(line.mid(10)).trimmed();
        }
        auto root=QJsonDocument::fromJson(payload).object();
        if(code || exit!=QProcess::NormalExit || !root.value("account").toString().toUInt()){
            finish(!timeout.isActive()?tr("Steam request timed out."):error.isEmpty()?tr("No Connection to Steam."):error);return;
        }
        if(!operation.isEmpty()){
            if(root.value("account").toString()!=account() || root.value("id").toString()!=pendingId ||
               root.value("action").toString()!=operation){finish(tr("Steam did not confirm the requested change."));return;}
            auto list=files();
            if(operation=="details"){
                // Retail RequestFileDetails_1b7e10: merge one refreshed row.
                auto row=root.value("item").toObject();
                if(row.isEmpty()){finish(tr("Incomplete Workshop item details."));return;}
                list[pendingId]=row;
            }else list.remove(pendingId);
            snapshot[subscribed?"subscribed":"published"]=list;
            if(!subscribed && publishedAccount==account())publishedCache=list;
            finish();return;
        }
        for(auto key:{"published","subscribed","names"})if(!root.value(key).isObject()){
            finish(tr("Incomplete account response."));return;
        }
        for(auto key:{"published","subscribed"}){
            auto list=root.value(key).toObject();
            for(auto it=list.begin();it!=list.end();++it)if(!it.key().toULongLong() || !it.value().isObject()){
                finish(tr("Invalid Workshop item."));return;
            }
        }
        snapshot=root;stale=false;
        // Retail keeps one m_Published list; File > Community > Update
        // Published Item lists what this panel read.
        publishedCache=root.value("published").toObject();publishedAccount=account();
        finish();
    }
    void request(QString change={},QString id={}){
        if(busy)return;
        const auto python=QString::fromLocal8Bit(qgetenv("SFM_QT_PYTHON"));
        const auto script=QDir::cleanPath(QCoreApplication::applicationDirPath()+"/bin/scripts/workshop_account.py");
        if(python.isEmpty() || !QFileInfo(script).isFile()){finish(tr("Workshop reader is unavailable."));return;}
        QStringList args{"-I","-B","-S",script};
        if(!change.isEmpty())args<<"--"+change<<id<<"--account"<<account();
        operation=change;pendingId=id;busy=true;
        refresh->setEnabled(false);toggle->setEnabled(false);updateItem->setEnabled(false);
        progress->show();notice->hide();
        requests->setText(tr("%1 Requests").arg(1));requests->show();
        client.setWorkingDirectory(QCoreApplication::applicationDirPath());
        timeout.start(90000);client.start(python,args);
    }
    void contextMenuAt(QPoint pos){
        auto cell=table->itemAt(pos);if(!cell)return;
        table->setCurrentItem(cell);
        const auto id=current();if(id.isEmpty())return;
        const auto data=files().value(id).toObject();
        QMenu menu(this);
        auto steam=menu.addAction(tr("Show File on Steam"));
        auto url=menu.addAction(tr("Show URL"));
        const QUrl address(data.value("url").toString(),QUrl::StrictMode);
        // Retail OpenUrl_9a0e0 opens the file's own URL; only web URLs are opened here.
        url->setEnabled(address.isValid() && (address.scheme()=="https" || address.scheme()=="http") && !address.host().isEmpty());
        auto copy=menu.addAction(tr("Copy Workshop Link"));
        menu.addSeparator();
        auto reload=menu.addAction(tr("Refresh"));reload->setEnabled(!busy);
        menu.addSeparator();
        auto remove=menu.addAction(subscribed?tr("Unsubscribe..."):tr("Delete..."));
        remove->setEnabled(!busy && !stale && !data.contains("error") && (subscribed ||
            (data.value("owner").toString().toULongLong() & 0xffffffffULL)==account().toUInt()));
        auto action=menu.exec(table->viewport()->mapToGlobal(pos));
        if(!action)return;
        if(action==steam)visit(this,link(id));
        if(action==copy)QApplication::clipboard()->setText(link(id));
        if(action==url && url->isEnabled())visit(this,address.toString());
        // A stale snapshot needs the full list again; otherwise refresh one item.
        if(action==reload && !busy && !account().isEmpty()){if(stale)request();else request("details",id);}
        if(action!=remove || !remove->isEnabled() || current()!=id || busy || stale)return;
        pause();
        auto name=data.value("title").toString();
        auto prompt=subscribed?tr("Unsubscribe from %1 (Workshop ID %2)? Local files will remain installed."):
            tr("Permanently delete %1 (Workshop ID %2) from the Steam Workshop? Subscribers will lose access. This cannot be undone.");
        QMessageBox confirm(QMessageBox::Warning,remove->text(),prompt.arg(name,id),QMessageBox::Cancel,this);
        confirm.setTextFormat(Qt::PlainText);
        auto yes=confirm.addButton(subscribed?tr("Unsubscribe"):tr("Delete Permanently"),QMessageBox::DestructiveRole);
        confirm.setDefaultButton(QMessageBox::Cancel);confirm.exec();
        if(confirm.clickedButton()==yes)request(subscribed?"unsubscribe":"delete",id);
    }
    void updateSelected(){
        const auto id=current();
        if(!updateItem->isEnabled() || id.isEmpty() || stale || busy)return;
        pause();
        auto row=files().value(id).toObject();
        if(subscribed){
            if(reviewDownload(this,id,account(),row.value("title").toString())){
                notice->setText(tr("Installed. Restart the editor to refresh mounted files."));notice->show();
            }
        }else{
            row["title"]=title->text();row["description"]=description->toPlainText();
            row["visibility"]=visibility->currentIndex();
            if(compose(this,categoryOf(row),id,row,account()))request();
        }
    }
    bool eventFilter(QObject *object,QEvent *event)override{
        if((event->type()==QEvent::ShortcutOverride || event->type()==QEvent::KeyPress) &&
           isVisible() && object==QApplication::focusWidget() && isAncestorOf(QApplication::focusWidget()) &&
           !QApplication::activeModalWidget() && !QApplication::activePopupWidget()){
            auto key=static_cast<QKeyEvent*>(event);
            if(key->key()==Qt::Key_I && key->modifiers()==Qt::ControlModifier){
                if(event->type()==QEvent::KeyPress && !key->isAutoRepeat())inspector->click();
                event->accept();return true;
            }
        }
        return false;
    }
public:
    explicit CommunityPanel(QSettings &prefs,std::function<void()> stop):pause(std::move(stop)){
        setObjectName("SteamCommunity");setWindowTitle(tr("Steam Community"));
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);
        split=new QSplitter(Qt::Horizontal);layout->addWidget(split);
        auto left=new QWidget;left->setMinimumWidth(250);
        auto list=new QVBoxLayout(left);list->setSpacing(2);list->setContentsMargins(3,3,3,0);
        status=new QLabel;status->setObjectName("StatusLabel");status->setWordWrap(true);
        status->setOpenExternalLinks(true);status->setTextFormat(Qt::RichText);
        auto font=status->font();font.setPixelSize(12);font.setBold(true);status->setFont(font);list->addWidget(status);
        notice=new QLabel;notice->setWordWrap(true);notice->setTextFormat(Qt::PlainText);notice->hide();list->addWidget(notice);
        filter=new QLineEdit;filter->setPlaceholderText(tr("Filter by title, tag, ID or file name"));filter->setClearButtonEnabled(true);
        list->addWidget(filter);
        table=new QTableWidget(0,8);table->setObjectName("WorkshopFiles");
        table->setHorizontalHeaderLabels({"Title","Tags","Type","File Name","ID","File Size","Visibility","URL"});
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->verticalHeader()->setMinimumSectionSize(16);table->verticalHeader()->setDefaultSectionSize(20);
        table->setContextMenuPolicy(Qt::CustomContextMenu);table->setSortingEnabled(true);
        table->sortByColumn(0,Qt::AscendingOrder);
        table->horizontalHeader()->setSectionsMovable(true);
        table->setColumnWidth(0,235);table->setColumnWidth(1,155);table->setColumnWidth(4,115);
        table->horizontalHeader()->restoreState(prefs.value("SteamCommunity/PublishedFilesTableHeader_5").toByteArray());
        list->addWidget(table,1);
        progress=new QProgressBar;progress->setRange(0,0);progress->setFixedHeight(20);progress->hide();list->addWidget(progress);
        auto buttons=new QHBoxLayout;buttons->setContentsMargins(1,6,1,6);buttons->setSpacing(2);
        refresh=new QPushButton(tr("Refresh"));refresh->setFixedSize(80,26);
        toggle=new QPushButton(tr("Show Subscribed Files"));toggle->setFixedHeight(26);toggle->setMaximumWidth(160);
        inspector=new QToolButton;inspector->setObjectName("ToggleInspector");inspector->setCheckable(true);
        inspector->setToolTip(tr("Toggle Inspector (Ctrl+I)"));inspector->setFixedSize(30,30);
        auto icons=icon("inspector_right");
        if(icons.isNull())inspector->setText("I");
        else{icons.addFile("tools:images/sfm/icon_inspector_right_activated.png",{},QIcon::Normal,QIcon::On);inspector->setIcon(icons);}
        // Retail m_pRequestCountLabel (workshopfiles_ctor.cpp:139): right-aligned, hidden when idle.
        requests=new QLabel(tr("0 Requests"));requests->setObjectName("RequestCountLabel");
        requests->setAlignment(Qt::AlignRight|Qt::AlignVCenter);requests->hide();
        buttons->addWidget(refresh);buttons->addWidget(toggle,1);buttons->addStretch();buttons->addWidget(requests);buttons->addWidget(inspector);
        list->addLayout(buttons);
        details=new QWidget;
        auto side=new QVBoxLayout(details);side->setContentsMargins(2,3,2,0);
        side->addWidget(new QLabel(tr("Inspector")));
        auto scroll=new QScrollArea;scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);scroll->setMinimumWidth(255);side->addWidget(scroll,1);
        auto body=new QWidget;scroll->setWidget(body);
        auto form=new QVBoxLayout(body);form->setContentsMargins(4,4,4,4);
        title=new QLineEdit;description=new QPlainTextEdit;description->setMinimumHeight(90);
        visibility=new QComboBox;for(int i=0;i<4;++i)visibility->addItem(visibilityName(i));
        owner=new QLabel;tags=new QLabel;
        for(auto label:{tags,owner}){
            label->setWordWrap(true);label->setTextFormat(Qt::PlainText);label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        }
        form->addWidget(new QLabel(tr("Title")));form->addWidget(title);
        form->addWidget(new QLabel(tr("Description")));form->addWidget(description,1);
        form->addWidget(new QLabel(tr("Visibility")));form->addWidget(visibility);
        form->addWidget(tags);form->addWidget(new QLabel(tr("Author")));form->addWidget(owner);
        updateItem=new QPushButton;updateItem->setMinimumSize(80,26);
        auto bottom=new QHBoxLayout;bottom->setContentsMargins(0,4,4,8);bottom->addStretch();bottom->addWidget(updateItem);
        side->addLayout(bottom);
        split->addWidget(left);split->addWidget(details);split->setChildrenCollapsible(false);
        split->setStretchFactor(0,10);split->setSizes({10000,255});
        split->restoreState(prefs.value("SteamCommunity/splitter").toByteArray());
        inspector->setChecked(prefs.value("SteamCommunity/inspector",true).toBool());
        details->setVisible(inspector->isChecked());
        connect(inspector,&QToolButton::toggled,details,&QWidget::setVisible);
        connect(filter,&QLineEdit::textChanged,this,[this]{applyFilter();});
        connect(table,&QTableWidget::currentCellChanged,this,[this]{inspect();});
        connect(table,&QWidget::customContextMenuRequested,this,[this](QPoint p){contextMenuAt(p);});
        connect(table,&QTableWidget::cellDoubleClicked,this,[this]{if(!current().isEmpty())visit(this,link(current()));});
        connect(updateItem,&QPushButton::clicked,this,[this]{updateSelected();});
        connect(toggle,&QPushButton::clicked,this,[this]{
            subscribed=!subscribed;
            toggle->setText(subscribed?tr("Show Published Files"):tr("Show Subscribed Files"));
            redraw();request();
        });
        connect(refresh,&QPushButton::clicked,this,[this]{request();});
        timeout.setSingleShot(true);
        connect(&timeout,&QTimer::timeout,this,[this]{client.kill();});
        connect(&client,&QProcess::finished,this,[this](int code,QProcess::ExitStatus exit){completed(code,exit);});
        connect(&client,&QProcess::errorOccurred,this,[this](QProcess::ProcessError error){
            if(error==QProcess::FailedToStart)finish(tr("Unable to start the Steam reader."));
        });
        redraw();qApp->installEventFilter(this);
    }
    QSize sizeHint()const override{return QSize(640,600);}
    void save(QSettings &prefs){
        prefs.setValue("SteamCommunity/PublishedFilesTableHeader_5",table->horizontalHeader()->saveState());
        prefs.setValue("SteamCommunity/splitter",split->saveState());
        prefs.setValue("SteamCommunity/inspector",inspector->isChecked());
    }
    ~CommunityPanel()override{
        qApp->removeEventFilter(this);client.disconnect(this);
        if(client.state()!=QProcess::NotRunning){client.kill();client.waitForFinished(2000);}
    }
};
