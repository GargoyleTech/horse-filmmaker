// Retail ShowUsedWorkshopItems (0x1b8610) follows the movie's models and
// sounds. Offline metadata records the title and paths, but no Steam owner.
namespace WorkshopItems {
struct Item {
    QString id,title;
    QStringList files;
    quint32 updated=0;
};
static bool read(const QFileInfo &info,Item &out){
    QString id=info.completeBaseName();
    bool ok=false;auto n=id.toULongLong(&ok);
    if(!ok || !n || QString::number(n)!=id || info.isSymLink())return false;
    QFile f(info.filePath());
    if(!f.open(QIODevice::ReadOnly) || f.size()<10 || f.size()>16*1024*1024)return false;
    // workshop_downloadugc.cpp writes little-endian CUtlBuffer version 1.
    auto bytes=f.read(f.size());
    if(bytes.size()!=f.size() || !bytes.endsWith('\0'))return false;
    QDataStream header(bytes);header.setByteOrder(QDataStream::LittleEndian);
    quint32 version;Item item;item.id=id;header>>version>>item.updated;
    if(header.status()!=QDataStream::Ok || version!=1)return false;
    auto end=bytes.indexOf('\0',8);
    if(end<8 || end>4096)return false;
    item.title=QString::fromUtf8(bytes.constData()+8,end-8).simplified();
    if(item.title.isEmpty())item.title=id;
    while(++end<bytes.size()){
        auto start=end;end=bytes.indexOf('\0',start);
        if(end<=start || end-start>4096 || item.files.size()>=65535)return false;
        auto path=QString::fromLocal8Bit(bytes.constData()+start,end-start);
        item.files<<QDir::cleanPath(QDir::fromNativeSeparators(path));
    }
    out=std::move(item);return true;
}
static QString relative(const QString &full){
    // Restrict fallback matches to the two download layouts. Never open
    // paths supplied by a .dat file or infer ownership from a basename.
    auto parts=full.toLower().split('/',Qt::SkipEmptyParts);
    for(int i=0;i+2<parts.size();++i){
        if(parts[i]!="workshop" && !parts[i].endsWith("_workshop"))continue;
        if(parts[i+1]=="models" || parts[i+1]=="sound")return parts.mid(i+1).join('/');
    }
    return {};
}
static QMap<QString,QString> references(){
    QMap<QString,QString> result;
    auto add=[&](QString path,bool model){
        path=QDir::fromNativeSeparators(path.trimmed());
        if(model && !path.endsWith(".mdl",Qt::CaseInsensitive))return;
        if(!model)while(!path.isEmpty() && QStringLiteral("*?!#><^@)(}$").contains(path.front()))path.remove(0,1);
        if(path.isEmpty())return;
        QString key=(model?path:"sound/"+path).toLower();
        if(result.contains(key))return;
        char full[4096]={};
        bool resolved=(model?QtLooseModelPath:QtLooseSoundPath)(path.toUtf8(),full,sizeof full);
        QFileInfo fi(QString::fromLocal8Bit(full));
        result[key]=resolved && fi.isAbsolute() && fi.isFile()?QDir::cleanPath(fi.absoluteFilePath()):QString();
    };
    for(const auto &path:s.originalModels)add(path,true);
    for(const auto &c:s.clips)if(c.lane && !c.wave.isEmpty())add(c.wave,false);
    return result;
}
static QString link(const QString &id){return "https://steamcommunity.com/sharedfiles/filedetails?id="+id;}
static void visit(QWidget *owner,const QString &url){
    if(!QDesktopServices::openUrl(QUrl(url)))
        QMessageBox::warning(owner,QObject::tr("Community"),QObject::tr("Could not open the Steam Community page."));
}
// Last published list read in this session, like the controller's m_Published
// used by retail OnAboutToShowFileMenu for Update Published Item.
static QJsonObject publishedCache;
static QString publishedAccount;
// Retail creates no workshop controller without a running Steam client and
// then lists only "Run Steam To Access Steam Workshop". Steam records its
// live pid under HKCU ActiveProcess; read it locally (no process or network).
static bool steamClientRunning(){
    const DWORD pid=QSettings("HKEY_CURRENT_USER\\Software\\Valve\\Steam\\ActiveProcess",QSettings::NativeFormat).value("pid").toUInt();
    if(!pid)return false;
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return GetLastError()==ERROR_ACCESS_DENIED;
    DWORD code=0;
    const bool alive=GetExitCodeProcess(process,&code) && code==STILL_ACTIVE;
    CloseHandle(process);
    return alive;
}
static QSettings *uploadSettings=nullptr;
#include "workshop_install.inl"
#include "workshop_upload.inl"
#include "workshop_image.inl"
#include "workshop_panel.inl"
#include "workshop_dlc.inl"
static void show(QWidget *owner,QSettings &prefs,bool library,bool discover=false,bool updating=false,bool fetchNow=false){
    auto tr=[](const char *text){return QCoreApplication::translate("WorkshopItems",text);};
    QDialog dialog(owner);dialog.setWindowTitle(updating?tr("Update Published Item"):library?tr("Local Workshop Items"):tr("Workshop Items Used In This Session"));
    QVBoxLayout layout(&dialog);
    auto dir=QDir(s.modPath).absoluteFilePath("../workshop/metadata");
    dir=QDir::cleanPath(prefs.value("Workshop/metadata",QDir::cleanPath(dir)).toString());
    QLineEdit folder(dir);folder.setReadOnly(true);
    QPushButton browse(tr("Choose Metadata Folder...")),refresh(tr("Refresh"));
    auto source=new QHBoxLayout;source->addWidget(&folder,1);source->addWidget(&browse);source->addWidget(&refresh);layout.addLayout(source);
    QTabBar tabs;tabs.setExpanding(false);tabs.addTab(tr("Used Items"));tabs.addTab(tr("Local Items"));tabs.addTab(tr("Session Files"));
    tabs.addTab(tr("Subscribed"));tabs.addTab(tr("Published"));
    tabs.addTab(tr("Browse Workshop"));
    tabs.setCurrentIndex(updating?4:discover?5:library?1:0);layout.addWidget(&tabs);
    QWidget explorer;QHBoxLayout queryBar(&explorer);queryBar.setContentsMargins(0,0,0,0);
    QLineEdit keywords;keywords.setObjectName("WorkshopKeywords");keywords.setMaxLength(256);
    keywords.setPlaceholderText(tr("Search Steam by title or item ID, or leave blank for top rated"));
    QPushButton find(tr("Search Steam")),previous(tr("Previous")),next(tr("Next"));QLabel position;
    for(auto b:{&find,&previous,&next})b->setAutoDefault(false);
    queryBar.addWidget(&keywords,1);queryBar.addWidget(&find);queryBar.addWidget(&previous);
    queryBar.addWidget(&position);queryBar.addWidget(&next);layout.addWidget(&explorer);
    QLineEdit search;search.setClearButtonEnabled(true);search.setPlaceholderText(tr("Filter by item title, ID or path"));layout.addWidget(&search);
    QTreeWidget tree;tree.setUniformRowHeights(true);tree.setAlternatingRowColors(true);
    tree.setSelectionMode(QAbstractItemView::ExtendedSelection);tree.setRootIsDecorated(false);
    tree.setSortingEnabled(true);tree.sortByColumn(0,Qt::AscendingOrder);layout.addWidget(&tree,1);
    QLabel status;status.setWordWrap(true);status.setTextFormat(Qt::PlainText);layout.addWidget(&status);
    QDialogButtonBox buttons(QDialogButtonBox::Close);
    auto open=buttons.addButton(tr("View on Workshop"),QDialogButtonBox::ActionRole);
    auto copy=buttons.addButton(tr("Copy Selected"),QDialogButtonBox::ActionRole);
    auto author=buttons.addButton(tr("Author Profile"),QDialogButtonBox::ActionRole);
    auto fetch=buttons.addButton(tr("Read Steam Lists"),QDialogButtonBox::ActionRole);
    fetch->setToolTip(tr("Read SFM subscriptions and published items from the signed-in Steam client. No files are downloaded or changed."));
    auto install=buttons.addButton(tr("Install / Update..."),QDialogButtonBox::ActionRole);
    install->setToolTip(tr("Download a subscribed item for review. No files are installed until you approve the file list."));
    auto update=buttons.addButton(tr("Update Item..."),QDialogButtonBox::ActionRole);
    auto change=buttons.addButton(tr("Subscribe..."),QDialogButtonBox::ActionRole);
    for(auto button:buttons.buttons())if(auto b=qobject_cast<QPushButton*>(button))b->setAutoDefault(false);
    layout.addWidget(&buttons);
    QJsonObject subscriptions,published,names,found;
    QString account,query,pendingQuery,operation,pendingId;
    int page=0,total=0,pendingPage=0;
    bool busy=false,uncertain=false;
    bool online=false;
    QProcess client;
    QTimer timeout;timeout.setSingleShot(true);
    QString message;
    auto record=[&](const QString &id){
        return (found.contains(id)?found.value(id):subscriptions.contains(id)?subscriptions.value(id):published.value(id)).toObject();
    };
    auto ownerId=[&](const QString &id){
        return record(id).value("owner").toString().toULongLong();
    };
    auto authorName=[&](const QString &id){
        auto steam=ownerId(id);
        if(!steam)return QString();
        auto key=QString::number(steam);
        auto name=names.value(key).toString().simplified();
        return name.isEmpty()?key:name;
    };
    auto refs=references();
    struct Row {QString id,title,updated; qint64 stamp=0;QStringList used,possible,files;};
    QVector<Row> rows;int bad=0,used=0;
    auto selection=[&]{
        const auto selected=tree.selectedItems();copy->setEnabled(!selected.isEmpty());
        auto id=selected.size()==1?selected.first()->data(0,Qt::UserRole).toString():QString();
        bool subscribed=subscriptions.contains(id);
        update->setVisible(tabs.currentIndex()==4);
        update->setEnabled(online && !busy && published.value(id).toObject().value("eligible").toBool());
        install->setVisible(online && tabs.currentIndex()!=4 && tabs.currentIndex()!=2);
        install->setEnabled(!busy && !uncertain && subscribed && record(id).value("eligible").toBool());
        change->setVisible(online && tabs.currentIndex()!=4 && tabs.currentIndex()!=2);
        change->setText(subscribed?tr("Unsubscribe..."):tr("Subscribe..."));
        change->setEnabled(!busy && !uncertain && !id.isEmpty() && (subscribed || record(id).value("eligible").toBool()));
        author->setEnabled(selected.size()==1 && ownerId(selected.first()->data(0,Qt::UserRole).toString()));
        open->setEnabled(selected.size()==1 && !selected.first()->data(0,Qt::UserRole).toString().isEmpty());
    };
    auto filter=[&]{
        auto term=search.text().trimmed();
        for(int i=0;i<tree.topLevelItemCount();++i){
            auto item=tree.topLevelItem(i);
            bool match=term.isEmpty() || item->data(0,Qt::UserRole+1).toString().contains(term,Qt::CaseInsensitive);
            if(!match)item->setSelected(false);
            item->setHidden(!match);
        }
        selection();
    };
    auto redraw=[&]{
        tree.setSortingEnabled(false);tree.clear();
        bool assets=tabs.currentIndex()==2,all=tabs.currentIndex()==1;
        const bool account=tabs.currentIndex()>=3;
        const bool searching=tabs.currentIndex()==5;
        explorer.setVisible(searching);
        find.setEnabled(!busy);keywords.setEnabled(!busy);
        previous.setEnabled(!busy && page>1);next.setEnabled(!busy && page>0 && page<1000 && page*50<total);
        position.setText(page?tr("%1 / %2").arg(page).arg(qMax(1,(total+49)/50)):QString());
        QStringList headers{tr("Item"),tr("Workshop ID"),tr("Updated"),tr("Session match")};
        if(online || account)headers<<tr("Author")<<tr("Steam status");
        if(assets)headers=QStringList{tr("Session reference"),tr("Resolved loose file")};
        tree.setColumnCount(headers.size());tree.setHeaderLabels(headers);
        auto append=[&](QStringList fields,QString id,QStringList paths){
            if(!id.isEmpty() && online){
                auto remote=record(id);
                if(!remote.isEmpty())paths<<remote.value("tags").toString();
            }
            auto item=new QTreeWidgetItem(&tree,fields);
            item->setData(0,Qt::UserRole,id);
            item->setData(0,Qt::UserRole+1,fields.join('\n')+"\n"+paths.join('\n'));
            auto tip=paths.mid(0,30).join('\n').toHtmlEscaped().replace("\n","<br>");
            for(int i=0;i<fields.size();++i)item->setToolTip(i,"<qt>"+tip+"</qt>");
        };
        if(assets){
            for(auto it=refs.cbegin();it!=refs.cend();++it)
                append({it.key(),it.value().isEmpty()?tr("Packed or unresolved"):it.value()},{},{it.key(),it.value()});
        }else{
            auto display=[&](const QString &id,const Row *local){
                const auto remote=record(id);
                QString title=local?local->title:QString(),date=local?local->updated:QString();
                QString match=!local?tr("No local record"):!local->used.isEmpty()?tr("%1 resolved").arg(local->used.size()):
                    !local->possible.isEmpty()?tr("Path only"):tr("None");
                QStringList fields;
                if(online){
                    auto stamp=remote.value("updated").toInteger();
                    if(account && stamp>0)date=QDateTime::fromSecsSinceEpoch(stamp).date().toString(Qt::ISODate);
                    if(!remote.value("title").toString().isEmpty())title=remote.value("title").toString().simplified();
                    QStringList flags;
                    if(subscriptions.contains(id))flags<<tr("Subscribed");
                    if(published.contains(id))flags<<tr("Published");
                    if(flags.isEmpty())flags<<tr("Not listed");
                    if(remote.contains("error"))flags<<tr("Details unavailable (%1)").arg(remote.value("error").toInt());
                    else if(local && stamp>local->stamp)flags<<tr("Update available");
                    fields<<authorName(id)<<flags.join(", ");
                }
                if(title.isEmpty())title=tr("Unavailable item");
                append(QStringList{title,id,date,match}+fields,id,local?(all || account?local->files:local->used+local->possible):QStringList{});
            };
            if(account){
                QHash<QString,const Row*> records;
                for(const auto &row:rows)records.insert(row.id,&row);
                const auto &list=searching?found:tabs.currentIndex()==3?subscriptions:published;
                for(auto it=list.constBegin();it!=list.constEnd();++it)display(it.key(),records.value(it.key(),nullptr));
            }else for(const auto &row:rows){
                if(!all && row.used.isEmpty() && row.possible.isEmpty())continue;
                display(row.id,&row);
            }
        }
        tree.setColumnWidth(0,assets?315:265);tree.setColumnWidth(1,125);
        if(!assets)tree.setColumnWidth(2,108);
        if(!assets && online){tree.setColumnWidth(3,130);tree.setColumnWidth(4,165);tree.setColumnWidth(5,230);}
        tree.setSortingEnabled(true);tree.sortByColumn(0,Qt::AscendingOrder);filter();
        QString note=tr("%1 resolved items among %2 local records. Checked %3 distinct model and sound paths.").arg(used).arg(rows.size()).arg(refs.size());
        if(!QDir(dir).exists())note=tr("No local metadata folder. Choose the workshop/metadata folder from an SFM installation.");
        else if(bad)note+=tr(" Skipped %1 invalid records.").arg(bad);
        if(account)note=online?tr("%1 subscriptions and %2 published items. Updated dates come from Steam.").arg(subscriptions.size()).arg(published.size()):
            tr("Choose Read Steam Lists to check your SFM Workshop account. This does not change any subscriptions.");
        else if(!assets)note+=tr(" Path-only matches may be overridden or missing.");
        if(!account && !online && !assets)note+=tr(" Read Steam Lists to check subscriptions and authors.");
        if(searching)note=page?tr("%1 results for %2. The filter applies to this page.").arg(total).arg(query.isEmpty()?tr("top rated"):query):
            tr("Search the SFM Workshop using the signed-in Steam client. No subscription changes are made by searching.");
        if(!message.isEmpty())note+="\n"+message;
        status.setText(note);
    };
    auto scan=[&]{
        QApplication::setOverrideCursor(Qt::WaitCursor);
        rows.clear();bad=used=0;
        for(const auto &info:QDir(dir).entryInfoList({"*.dat"},QDir::Files|QDir::NoSymLinks,QDir::NoSort)){
            Item item;if(!read(info,item)){++bad;continue;}
            Row row;row.stamp=item.updated;row.title=item.title;row.id=item.id;row.files=item.files;
            row.updated=QDateTime::fromSecsSinceEpoch(item.updated).date().toString(Qt::ISODate);
            for(const auto &file:item.files){
                auto key=relative(file);
                auto found=refs.constFind(key);if(found==refs.cend())continue;
                if(!found.value().isEmpty() && found.value().compare(file,Qt::CaseInsensitive)==0)row.used<<key;
                else row.possible<<key;
            }
            row.used.removeDuplicates();row.possible.removeDuplicates();
            if(!row.used.isEmpty())++used;
            rows.append(std::move(row));
        }
        redraw();QApplication::restoreOverrideCursor();
    };
    QObject::connect(author,&QPushButton::clicked,&dialog,[&]{
        if(!author->isEnabled())return;
        auto id=ownerId(tree.selectedItems().first()->data(0,Qt::UserRole).toString());
        if(id)visit(&dialog,"https://steamcommunity.com/profiles/"+QString::number(id));
    });
    auto finish=[&](QString error){
        timeout.stop();fetch->setEnabled(true);busy=false;
        if(!error.isEmpty() && !pendingId.isEmpty()){
            uncertain=true;error+=tr(" Refresh Steam Lists before trying another change.");
        }
        operation.clear();pendingId.clear();
        fetch->setText(online?tr("Refresh Steam Lists"):tr("Read Steam Lists"));
        message=error;
        if(!error.isEmpty() && online)message+=tr(" Showing the last successful snapshot.");
        redraw();
    };
    QObject::connect(&client,&QProcess::errorOccurred,&dialog,[&](QProcess::ProcessError error){
        if(error==QProcess::FailedToStart)finish(tr("Unable to start the Steam reader. Check the x64 Python installation."));
    });
    QObject::connect(&client,&QProcess::finished,&dialog,[&](int code,QProcess::ExitStatus exit){
        QByteArray data;QString error;
        for(auto line:client.readAllStandardOutput().split('\n')){
            if(line.startsWith("SFM_WORKSHOP "))data=line.mid(13);
            if(line.startsWith("SFM_ERROR "))error=QString::fromUtf8(line.mid(10)).trimmed();
        }
        auto root=QJsonDocument::fromJson(data).object();
        if(!pendingId.isEmpty()){
            if(code || exit!=QProcess::NormalExit || root.value("id").toString()!=pendingId ||
               root.value("action").toString()!=operation || root.value("account").toString()!=account){
                finish(!error.isEmpty()?error:tr("The subscription change was not confirmed."));return;
            }
            bool added=operation=="subscribe";
            if(added)subscriptions.insert(pendingId,record(pendingId));else subscriptions.remove(pendingId);
            finish({});message=added?tr("Steam confirmed the subscription. This editor has not installed the item."):
                tr("Steam confirmed removal of the subscription. Local SFM files were left in place.");
            redraw();return;
        }
        if(code || exit!=QProcess::NormalExit || root.value("account").toString().isEmpty() || !root.value("subscribed").isObject() ||
           !root.value("published").isObject() || !root.value("names").isObject()){
            finish(!timeout.isActive()?tr("Steam lookup timed out."):!error.isEmpty()?error:tr("Unable to read Steam lists. Check Steam and the x64 API DLL."));return;
        }
        account=root.value("account").toString();uncertain=false;
        subscriptions=root.value("subscribed").toObject();published=root.value("published").toObject();
        names=root.value("names").toObject();online=true;
        publishedCache=published;publishedAccount=account;
        found=root.value("found").toObject();
        total=root.value("total").toInt();page=pendingPage;query=pendingQuery;
        if(page)search.clear();
        finish({});message=tr("Steam lists read at %1.").arg(QTime::currentTime().toString("hh:mm:ss"));redraw();
        // Retail OnNoRequestsLeft: download queue (0x1b97e0), then removal (0x1b6450).
        QTimer::singleShot(0,&dialog,[&]{
            if(busy || uncertain || !online)return;
            int added=downloadQueue(&dialog,subscriptions,account);
            int removed=removalQueue(&dialog,subscriptions);
            if(!added && !removed)return;
            message=tr("Download queue: %1 installed, %2 moved to the Recycle Bin. Restart SFM to refresh mounted content.").arg(added).arg(removed);
            refs=references();scan();
        });
    });
    QObject::connect(&timeout,&QTimer::timeout,&dialog,[&]{client.kill();});
    auto run=[&](QString action,QString id,QString text,int requested){
        if(busy)return;
        pendingId=id;operation=action;pendingQuery=text;pendingPage=requested;
        auto python=QString::fromLocal8Bit(qgetenv("SFM_QT_PYTHON"));
        auto script=QDir::cleanPath(QCoreApplication::applicationDirPath()+"/bin/scripts/workshop_account.py");
        if(!QFileInfo(script).isFile() || python.isEmpty()){finish(tr("Workshop reader not installed. Launch from the x64 source tree."));return;}
        busy=true;fetch->setEnabled(false);
        QStringList args{"-I","-B","-S",script};
        if(!id.isEmpty()){
            args<<"--"+action<<id<<"--account"<<account;
            message=tr("Waiting for Steam to confirm item %1...").arg(id);
        }else{
            if(requested)args<<"--search="+text<<"--page"<<QString::number(requested);
            message=tr("Reading SFM lists from Steam...");
        }
        redraw();client.setWorkingDirectory(QCoreApplication::applicationDirPath());
        timeout.start(90000);client.start(python,args);
    };
    QObject::connect(fetch,&QPushButton::clicked,&dialog,[&]{
        if(!busy){offeredDownloads.clear();offeredRemovals.clear();}
        run({}, {},query,page);
    });
    QObject::connect(&find,&QPushButton::clicked,&dialog,[&]{run({}, {},keywords.text().trimmed(),1);});
    QObject::connect(&keywords,&QLineEdit::returnPressed,&dialog,[&]{find.click();});
    QObject::connect(&previous,&QPushButton::clicked,&dialog,[&]{keywords.setText(query);run({}, {},query,page-1);});
    QObject::connect(&next,&QPushButton::clicked,&dialog,[&]{keywords.setText(query);run({}, {},query,page+1);});
    QObject::connect(install,&QPushButton::clicked,&dialog,[&]{
        auto selected=tree.selectedItems();
        if(selected.size()!=1 || !install->isEnabled())return;
        auto id=selected.first()->data(0,Qt::UserRole).toString();
        if(reviewDownload(&dialog,id,account,selected.first()->text(0))){
            message=tr("Installed item %1 in the x64 workshop folder. Restart SFM to refresh mounted content.").arg(id);
            auto native=QDir::cleanPath(QCoreApplication::applicationDirPath()+"/workshop/metadata");
            if(dir.compare(native,Qt::CaseInsensitive)!=0)message+=tr(" The catalog is showing a different metadata folder.");
            refs=references();scan();
        }
    });
    QObject::connect(update,&QPushButton::clicked,&dialog,[&]{
        auto chosen=tree.selectedItems();if(!update->isEnabled()||chosen.size()!=1)return;
        auto id=chosen.first()->data(0,Qt::UserRole).toString();auto row=published.value(id).toObject();
        if(compose(&dialog,categoryOf(row),id,row,account))fetch->click();
    });
    QObject::connect(change,&QPushButton::clicked,&dialog,[&]{
        auto chosen=tree.selectedItems();
        if(!change->isEnabled() || chosen.size()!=1)return;
        auto id=chosen.first()->data(0,Qt::UserRole).toString();
        bool remove=subscriptions.contains(id);
        auto prompt=remove?tr("Unsubscribe from %1 (Workshop ID %2)?"):tr("Subscribe to %1 (Workshop ID %2)?");
        auto note=remove?tr("Steam may remove managed content. This editor will leave local SFM files in place."):
            tr("Steam may download content. This editor will not extract or run any files.");
        QMessageBox confirm(QMessageBox::Question,tr("Steam Workshop"),prompt.arg(chosen.first()->text(0),id),
                            QMessageBox::Yes|QMessageBox::Cancel,&dialog);
        confirm.setTextFormat(Qt::PlainText);confirm.setInformativeText(note);confirm.setDefaultButton(QMessageBox::Cancel);
        if(confirm.exec()==QMessageBox::Yes)run(remove?"unsubscribe":"subscribe",id,{},0);
    });
    QObject::connect(&browse,&QPushButton::clicked,&dialog,[&]{
        auto path=QFileDialog::getExistingDirectory(&dialog,tr("Choose workshop/metadata"),dir);
        if(path.isEmpty())return;
        dir=path;folder.setText(dir);prefs.setValue("Workshop/metadata",dir);scan();
    });
    QObject::connect(&refresh,&QPushButton::clicked,&dialog,[&]{refs=references();scan();});
    QObject::connect(&tabs,&QTabBar::currentChanged,&dialog,redraw);
    QObject::connect(&tree,&QTreeWidget::itemSelectionChanged,&dialog,selection);
    QObject::connect(&search,&QLineEdit::textChanged,&dialog,filter);
    QObject::connect(open,&QPushButton::clicked,&dialog,[&]{
        if(open->isEnabled())visit(&dialog,link(tree.selectedItems().first()->data(0,Qt::UserRole).toString()));
    });
    QObject::connect(&tree,&QTreeWidget::itemDoubleClicked,&dialog,[&]{if(open->isEnabled())open->click();});
    QObject::connect(copy,&QPushButton::clicked,&dialog,[&]{
        QStringList lines;
        for(auto item:tree.selectedItems()){
            auto id=item->data(0,Qt::UserRole).toString();
            auto credit=authorName(id);
            lines<<item->text(0)+"\t"+(id.isEmpty()?item->text(1):link(id))+(credit.isEmpty()?QString():"\t"+credit);
        }
        if(!lines.isEmpty())QApplication::clipboard()->setText(lines.join('\n'));
    });
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    dialog.resize(780,490);dialog.restoreGeometry(prefs.value("Workshop/geometry").toByteArray());
    scan();if(discover)keywords.setFocus();else search.setFocus();
    if(fetchNow)QTimer::singleShot(0,fetch,&QPushButton::click);
    dialog.exec();prefs.setValue("Workshop/geometry",dialog.saveGeometry());
    QObject::disconnect(&client,nullptr,&dialog,nullptr);
    if(client.state()!=QProcess::NotRunning){client.kill();client.waitForFinished(2000);}
}
static void install(QMenu *file,QWidget *owner,QSettings &prefs,std::function<void()> pause){
    uploadSettings=&prefs;
    auto menu=file->addMenu(QObject::tr("Community"));
    menu->setToolTipsVisible(true);
    // createmenus_aa9f0.cpp ShareOnYouTube and SharePosterOnWorkshop. Retail's
    // YouTube upload API is retired; images publish as Steam art (composeImage).
    auto video=menu->addAction(QObject::tr("Publish Video to YouTube and Steam"));
    video->setObjectName("ShareOnYouTube");video->setEnabled(false);
    video->setToolTip(QObject::tr("Unavailable: the YouTube upload service used by retail SFM has been retired."));
    auto poster=menu->addAction(QObject::tr("Publish Image to Steam"));
    poster->setObjectName("SharePosterOnWorkshop");
    QObject::connect(poster,&QAction::triggered,owner,[owner,pause]{pause();composeImage(owner);});
    auto publish=menu->addMenu(QObject::tr("Publish to Steam Workshop"));
    for(int i=0;i<categories.size();++i){
        auto a=publish->addAction(categories[i].tag+"s",owner,[owner,i,pause]{pause();compose(owner,i);});
        a->setObjectName("Share"+categories[i].tag+"OnWorkshop");
    }
    menu->addSeparator();
    // mainwindow_filemenu_r20.cpp OnAboutToShowFileMenu rebuilds this list from
    // the last published snapshot. Only eligible community items are listed.
    auto updates=menu->addMenu(QObject::tr("Update Published Item"));
    updates->setToolTipsVisible(true);
    auto settings=&prefs;
    QObject::connect(updates,&QMenu::aboutToShow,owner,[updates,owner,settings,pause]{
        updates->clear();
        // mainwindow_filemenu_r20.cpp:91-95. The retail "Refreshing Published
        // Item List..." row has no x64 state: Refresh runs in a modal dialog.
        if(!steamClientRunning()){
            updates->addAction(QObject::tr("Run Steam To Access Steam Workshop"))->setEnabled(false);
            return;
        }
        QVector<QPair<QString,QString>> rows;
        for(auto it=publishedCache.constBegin();it!=publishedCache.constEnd();++it){
            auto row=it.value().toObject();
            if(row.value("eligible").toBool() && categoryOf(row)>=0)rows.append({row.value("title").toString(it.key()),it.key()});
        }
        std::sort(rows.begin(),rows.end(),[](const QPair<QString,QString> &a,const QPair<QString,QString> &b){return a.first.localeAwareCompare(b.first)<0;});
        for(const auto &row:rows){
            auto id=row.second;
            auto a=updates->addAction(QString(row.first).replace('&',"&&"),owner,[owner,id,pause]{
                pause();auto data=publishedCache.value(id).toObject();
                if(!data.isEmpty())compose(owner,categoryOf(data),id,data,publishedAccount);
            });
            a->setToolTip(id);
        }
        if(!rows.isEmpty())updates->addSeparator();
        updates->addAction(QObject::tr("Refresh Published Item List"),owner,[owner,settings,pause]{pause();show(owner,*settings,true,false,true,true);});
    });
    menu->addSeparator();
    auto browse=[&](bool mine){
        auto sub=menu->addMenu(mine?QObject::tr("Browse To Your Published Items"):QObject::tr("Browse To All Published Items"));
        auto add=[&](QString label,QString path,QString key){
            auto action=sub->addAction(label,owner,[owner,path]{visit(owner,"https://steamcommunity.com"+path);});
            action->setObjectName("Show"+QString(mine?"Your":"All")+key+"OnSteamCommunity");
        };
        add(QObject::tr("Videos"),mine?"/my/videos/?appid=1840":"/app/1840/videos","Videos");
        add(QObject::tr("Images"),mine?"/my/images/?appid=1840":"/app/1840/images","Images");
        add(QObject::tr("Workshop"),mine?"/my/myworkshopfiles/?appid=1840":"/workshop/browse/?appid=1840","Workshop");
    };
    browse(true);browse(false);menu->addSeparator();
    menu->addAction(QObject::tr("Show Used Workshop Items"),owner,[owner,&prefs,pause]{pause();show(owner,prefs,false);});
    // x64 extensions follow the retail Community items.
    menu->addSeparator();
    menu->addAction(QObject::tr("Browse Workshop..."),owner,[owner,&prefs,pause]{pause();show(owner,prefs,true,true);});
    menu->addAction(QObject::tr("Local Workshop Items..."),owner,[owner,&prefs,pause]{pause();show(owner,prefs,true);});
}
}
