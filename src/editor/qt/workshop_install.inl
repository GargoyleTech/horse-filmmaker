// Included inside WorkshopItems. Keep downloaded content outside GAME until
// the user has reviewed the exact archive and its local ownership checks.
class InstallReview : public QDialog {
public:
    using QDialog::QDialog;
    bool applying=false;
    void reject() override {if(!applying)QDialog::reject();}
};
static bool reviewDownload(QWidget *parent,const QString &id,const QString &account,const QString &title){
    auto tr=[](const char *s){return QCoreApplication::translate("WorkshopInstall",s);};
    InstallReview dlg(parent);dlg.setWindowTitle(tr("Install Workshop Item"));
    QVBoxLayout layout(&dlg);
    QLabel label(title+"  ("+id+")");label.setTextFormat(Qt::PlainText);label.setWordWrap(true);layout.addWidget(&label);
    auto root=QCoreApplication::applicationDirPath();
    QLineEdit dest(QDir::toNativeSeparators(root+"/workshop"));dest.setReadOnly(true);
    layout.addWidget(&dest);
    QProgressBar progress;progress.setRange(0,0);layout.addWidget(&progress);
    QTreeWidget files;files.setRootIsDecorated(false);files.setUniformRowHeights(true);
    files.setAlternatingRowColors(true);files.setHeaderLabels({tr("Action"),tr("Size"),tr("File")});
    files.setColumnWidth(0,125);files.setColumnWidth(1,100);
    files.setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    files.header()->setStretchLastSection(false);files.header()->setSectionResizeMode(2,QHeaderView::ResizeToContents);
    layout.addWidget(&files,1);
    QLabel note(tr("Checking your subscription and downloading the archive for review..."));
    note.setTextFormat(Qt::PlainText);note.setWordWrap(true);note.setTextInteractionFlags(Qt::TextSelectableByMouse);layout.addWidget(&note);
    QDialogButtonBox buttons(QDialogButtonBox::Cancel);
    auto cancel=buttons.button(QDialogButtonBox::Cancel);
    auto apply=buttons.addButton(tr("Install"),QDialogButtonBox::ActionRole);
    apply->setAutoDefault(false);apply->setEnabled(false);cancel->setDefault(true);
    layout.addWidget(&buttons);dlg.resize(745,455);
    QProcess task;bool installed=false,failed=false;
    auto fail=[&](QString text){
        failed=true;dlg.applying=false;apply->setEnabled(false);progress.hide();
        cancel->setEnabled(true);cancel->setText(tr("Close"));note.setText(text);
    };
    auto read=[&]{
        while(task.canReadLine()){
            auto line=task.readLine();
            if(!line.startsWith("SFM_INSTALL "))continue;
            auto packet=QJsonDocument::fromJson(line.mid(12)).object();
            auto event=packet.value("event").toString();
            if(event=="error"){fail(packet.value("message").toString());continue;}
            if(event=="download"){
                int total=packet.value("total").toInt(),done=packet.value("done").toInt();
                if(total>0){progress.setRange(0,total);progress.setValue(done);}
            }else if(event=="checking"){
                progress.setRange(0,0);note.setText(tr("Checking file names, contents and local changes..."));
            }else if(packet.value("id").toString()==id && event=="review" && !dlg.applying && !failed){
                progress.hide();files.clear();qint64 bytes=0;int conflicts=0,replace=0,retire=0;
                label.setText(packet.value("title").toString()+"  ("+id+")");
                const QMap<QString,QString> actions{{"new",tr("Add")},{"replace",tr("Update")},
                    {"retire",tr("Remove old")},{"unchanged",tr("Keep")},{"conflict",tr("Conflict")}};
                for(auto value:packet.value("files").toArray()){
                    auto entry=value.toObject();auto state=entry.value("state").toString();
                    auto size=entry.value("size").toInteger();auto path=entry.value("path").toString();
                    if(!actions.contains(state) || path.isEmpty()){fail(tr("Invalid file list."));break;}
                    auto item=new QTreeWidgetItem(&files,QStringList{actions.value(state),QLocale().formattedDataSize(size),path});
                    if(state=="conflict"){++conflicts;item->setForeground(0,QColor(247,144,95));}
                    if(state=="replace")++replace;
                    if(state=="retire")++retire;
                    if(state=="new" || state=="replace")bytes+=size;
                }
                if(failed)continue;
                if(!files.topLevelItemCount()){fail(tr("No supported files in this item."));continue;}
                if(conflicts){
                    fail(tr("%1 conflicts. No files will be changed. Back up and move conflicting files before retrying.").arg(conflicts));
                    task.closeWriteChannel();continue;
                }
                note.setText(tr("%1 to write. %2 replacements and %3 removals of previously installed files. Review these changes before applying them.")
                             .arg(QLocale().formattedDataSize(bytes)).arg(replace).arg(retire));
                if(replace || retire)apply->setText(tr("Apply Update"));
                apply->setEnabled(true);
            }else if(event=="installed" && dlg.applying && packet.value("id").toString()==id){
                installed=true;
            }
        }
    };
    QObject::connect(&task,&QProcess::readyReadStandardOutput,&dlg,read);
    QObject::connect(&task,&QProcess::finished,&dlg,[&](int code,QProcess::ExitStatus how){
        read();
        if(installed && !code && how==QProcess::NormalExit)dlg.accept();
        else if(!failed)fail(tr("Workshop helper stopped without confirming installation. Check the local files."));
    });
    QObject::connect(&task,&QProcess::errorOccurred,&dlg,[&](QProcess::ProcessError e){
        if(e==QProcess::FailedToStart)fail(tr("Could not start the Workshop installer."));
    });
    QObject::connect(cancel,&QPushButton::clicked,&dlg,&InstallReview::reject);
    QObject::connect(apply,&QPushButton::clicked,&dlg,[&]{
        if(!apply->isEnabled() || dlg.applying || failed)return;
        dlg.applying=true;apply->setEnabled(false);cancel->setEnabled(false);
        note.setText(tr("Applying reviewed changes..."));progress.setRange(0,0);progress.show();
        task.write("install "+id.toLatin1()+"\n");task.closeWriteChannel();
    });
    auto helper=QDir::cleanPath(root+"/bin/scripts/workshop_install.py");
    auto python=QString::fromLocal8Bit(qgetenv("SFM_QT_PYTHON"));
    if(!QFileInfo(helper).isFile() || python.isEmpty())fail(tr("Workshop installer not found in this build."));
    else{
        task.setWorkingDirectory(root);
        task.start(python,{"-I","-B","-S",helper,id,account});
    }
    int result=dlg.exec();
    QObject::disconnect(&task,nullptr,&dlg,nullptr);
    if(task.state()!=QProcess::NotRunning){
        task.closeWriteChannel();
        if(!task.waitForFinished(dlg.applying?-1:5000)){task.kill();task.waitForFinished();}
    }
    return result==QDialog::Accepted && installed;
}
// Retail CQWorkshopController runs OnNoRequestsLeft_1b97e0 and then _1b6450
// once its Steam requests drain. The x64 editor only contacts Steam when the
// user asks, so both offers follow a successful Read Steam Lists. Retail drops
// queued ids once shown. Here each id is offered once until the next explicit
// Read/Refresh Steam Lists.
static QSet<QString> offeredDownloads,offeredRemovals;
static QString nativeMetadata(){
    return QDir::cleanPath(QCoreApplication::applicationDirPath()+"/workshop/metadata");
}
// GetSubscribedFileState_1b5880: 1 new, 2 newer on Steam, 3 installed files
// missing, 0 current, 4 not a downloadable community file.
static int subscribedState(const QString &id,const QJsonObject &remote){
    if(remote.contains("error") || !remote.value("eligible").toBool())return 4;
    // The reviewed installer only reads legacy UGC file handles.
    auto handle=remote.value("file").toString();
    if(handle.isEmpty() || handle=="0" || handle=="18446744073709551615")return 4;
    QFileInfo info(nativeMetadata()+"/"+id+".dat");
    if(!info.exists())return 1;
    Item local;if(!read(info,local))return 4;
    if(remote.value("updated").toInteger()>qint64(local.updated))return 2;
    for(const auto &file:local.files)if(!QFileInfo(file).isFile())return 3;
    return 0;
}
// OnNoRequestsLeft_1b97e0. Retail downloads the checked items directly. Each
// x64 download still goes through the reviewed install dialog.
static int downloadQueue(QWidget *parent,const QJsonObject &subscribed,const QString &account){
    static bool inside=false;
    if(inside || account.isEmpty())return 0;
    QScopedValueRollback<bool> guard(inside,true);
    auto title=QCoreApplication::translate("WorkshopQueue","SFM Workshop Download Queue");
    QDialog dialog(parent,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
    dialog.setWindowTitle(title);
    auto layout=new QVBoxLayout(&dialog);
    QGroupBox *groups[2];QListWidget *lists[2];
    const QString names[2]={QCoreApplication::translate("WorkshopQueue","Download New Workshop Files"),
                            QCoreApplication::translate("WorkshopQueue","Download Updated Workshop Files")};
    for(int i=0;i<2;++i){
        groups[i]=new QGroupBox(names[i],&dialog);
        lists[i]=new QListWidget;lists[i]->setSelectionMode(QAbstractItemView::NoSelection);
        groups[i]->setCheckable(true);groups[i]->setChecked(true);
        (new QVBoxLayout(groups[i]))->addWidget(lists[i]);
        layout->addWidget(groups[i]);
    }
    auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,Qt::Horizontal,&dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    for(auto it=subscribed.constBegin();it!=subscribed.constEnd();++it){
        auto remote=it.value().toObject();
        auto key=it.key()+":"+QString::number(remote.value("updated").toInteger());
        if(offeredDownloads.contains(key))continue;
        int state=subscribedState(it.key(),remote);
        if(state<1 || state>3)continue;
        offeredDownloads.insert(key);
        auto name=remote.value("title").toString().simplified();
        auto item=new QListWidgetItem(name.isEmpty()?it.key():name,lists[state==1?0:1]);
        item->setCheckState(Qt::Checked);item->setData(Qt::UserRole,it.key());
        item->setToolTip(state==3?QCoreApplication::translate("WorkshopQueue","Workshop ID %1. Some installed files are missing.").arg(it.key()):
                                  QCoreApplication::translate("WorkshopQueue","Workshop ID %1").arg(it.key()));
    }
    if(!lists[0]->count() && !lists[1]->count())return 0;
    for(int i=0;i<2;++i){lists[i]->sortItems();if(!lists[i]->count())groups[i]->setVisible(false);}
    if(dialog.exec()!=QDialog::Accepted)return 0;
    QVector<QPair<QString,QString>> queue;
    for(int i=0;i<2;++i){
        if(!groups[i]->isChecked())continue;
        for(int r=0;r<lists[i]->count();++r){
            auto item=lists[i]->item(r);
            if(item && item->checkState()==Qt::Checked)queue.append({item->data(Qt::UserRole).toString(),item->text()});
        }
    }
    int installed=0;
    for(int i=0;i<queue.size();++i){
        if(reviewDownload(parent,queue[i].first,account,queue[i].second)){++installed;continue;}
        int left=queue.size()-i-1;
        if(left && QMessageBox::question(parent,title,QCoreApplication::translate("WorkshopQueue","Continue with the remaining %n queued items?",nullptr,left))!=QMessageBox::Yes)break;
    }
    return installed;
}
// Checks one local record before RemoveSubscribedFileData_1b5a60. Files must
// lie inside the workshop folder. x64 installs must still match their SHA-256
// manifest, so locally edited files are never removed.
struct Retirement {QStringList files;bool verified=false;QString problem;};
static Retirement planRetire(const QString &id){
    auto tr=[](const char *s){return QCoreApplication::translate("WorkshopQueue",s);};
    Retirement plan;
    auto metadata=nativeMetadata();
    QDir root(QDir::cleanPath(metadata+"/.."));
    auto base=QFileInfo(root.absolutePath()).canonicalFilePath();
    QFileInfo dat(metadata+"/"+id+".dat"),manifest(metadata+"/"+id+".sha256.json");
    Item item;
    if(base.isEmpty() || !read(dat,item)){plan.problem=tr("unreadable record");return plan;}
    QHash<QString,QString> digests;
    if(manifest.exists() || manifest.isSymLink()){
        QFile f(manifest.filePath());
        if(manifest.isSymLink() || !manifest.isFile() || manifest.size()>32<<20 || !f.open(QIODevice::ReadOnly)){plan.problem=tr("unreadable checksum manifest");return plan;}
        auto files=QJsonDocument::fromJson(f.readAll()).object().value("files").toObject();
        if(files.isEmpty()){plan.problem=tr("damaged checksum manifest");return plan;}
        for(auto it=files.constBegin();it!=files.constEnd();++it)
            digests.insert(QDir::cleanPath(root.absoluteFilePath(it.key())).toLower(),it.value().toString());
        plan.verified=true;
    }
    for(const auto &file:item.files){
        QFileInfo info(file);
        if(!info.exists() && !info.isSymLink())continue;
        auto real=info.canonicalFilePath();
        if(info.isSymLink() || info.isJunction() || !info.isFile() || real.isEmpty() ||
           !real.startsWith(base+"/",Qt::CaseInsensitive)){
            plan.problem=tr("lists files outside the workshop folder");return plan;
        }
        if(plan.verified){
            auto want=digests.value(QDir::cleanPath(file).toLower());
            QFile in(real);QCryptographicHash hash(QCryptographicHash::Sha256);
            if(want.isEmpty() || !in.open(QIODevice::ReadOnly) || !hash.addData(&in) ||
               QString::fromLatin1(hash.result().toHex())!=want){
                plan.problem=tr("modified files");return plan;
            }
        }
        plan.files<<real;
    }
    // Assets first, the record last, as 0x1b5a60 does: a failed move leaves
    // the record in place for another attempt.
    if(plan.verified)plan.files<<manifest.absoluteFilePath();
    plan.files<<dat.absoluteFilePath();
    return plan;
}
// OnNoRequestsLeft_1b6450 over the ids gathered by OnSubscribedFilesEnumerated
// (0x1b6fc0) and OnFileNotFound (0x1b6cd0). Retail deletes the files. The x64
// editor moves them to the Recycle Bin and never falls back to deletion.
static int removalQueue(QWidget *parent,const QJsonObject &subscribed){
    static bool inside=false;
    if(inside)return 0;
    QScopedValueRollback<bool> guard(inside,true);
    auto tr=[](const char *s){return QCoreApplication::translate("WorkshopQueue",s);};
    auto metadata=nativeMetadata();
    QStringList ids;
    for(const auto &info:QDir(metadata).entryInfoList({"*.dat"},QDir::Files|QDir::NoSymLinks,QDir::Name))
        if(!subscribed.contains(info.completeBaseName()))ids<<info.completeBaseName();
    for(auto it=subscribed.constBegin();it!=subscribed.constEnd();++it)   // k_EResultFileNotFound
        if(it.value().toObject().value("error").toInt()==9 && QFileInfo::exists(metadata+"/"+it.key()+".dat"))ids<<it.key();
    ids.removeDuplicates();
    QDialog dialog(parent);dialog.setWindowTitle(tr("Remove Unsubscribed And Deleted Workshop Files"));
    auto layout=new QVBoxLayout(&dialog);
    auto list=new QListWidget;list->setSelectionMode(QAbstractItemView::NoSelection);layout->addWidget(list);
    // x64 note: the retail dialog has only the list and the buttons.
    auto note=new QLabel(tr("Checked items are moved to the Recycle Bin."),&dialog);note->setWordWrap(true);layout->addWidget(note);
    auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,Qt::Horizontal,&dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    for(const auto &id:ids){
        if(offeredRemovals.contains(id))continue;
        Item record;if(!read(QFileInfo(metadata+"/"+id+".dat"),record))continue;
        offeredRemovals.insert(id);
        auto plan=planRetire(id);
        auto item=new QListWidgetItem(record.title,list);
        item->setData(Qt::UserRole,id);
        if(!plan.problem.isEmpty()){
            item->setText(record.title+" "+QCoreApplication::translate("WorkshopQueue","(kept: %1)").arg(plan.problem));
            item->setFlags(item->flags()&~(Qt::ItemIsEnabled|Qt::ItemIsUserCheckable));
            item->setCheckState(Qt::Unchecked);
        }else if(!plan.verified){
            item->setCheckState(Qt::Unchecked);
            item->setToolTip(QCoreApplication::translate("WorkshopQueue","Workshop ID %1. Installed without a checksum manifest, so local edits cannot be detected.").arg(id));
        }else{
            item->setCheckState(Qt::Checked);
            item->setToolTip(QCoreApplication::translate("WorkshopQueue","Workshop ID %1").arg(id));
        }
    }
    if(!list->count() || dialog.exec()!=QDialog::Accepted)return 0;
    int removed=0;QStringList errors;
    for(int i=0;i<list->count();++i){
        auto item=list->item(i);
        if(!item || item->checkState()!=Qt::Checked)continue;
        auto plan=planRetire(item->data(Qt::UserRole).toString());   // recheck just before moving
        QString error=plan.problem;
        for(const auto &file:plan.files){
            if(!error.isEmpty())break;
            if(QFileInfo::exists(file) && !QFile::moveToTrash(file))
                error=QCoreApplication::translate("WorkshopQueue","could not move %1 to the Recycle Bin").arg(QDir::toNativeSeparators(file));
        }
        if(error.isEmpty())++removed;else errors<<item->text()+": "+error;
    }
    if(!errors.isEmpty())
        QMessageBox::warning(parent,dialog.windowTitle(),errors.join('\n'));
    return removed;
}
