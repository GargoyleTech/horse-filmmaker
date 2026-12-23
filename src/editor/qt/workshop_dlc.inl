// File > Downloadable Content (mainwindow_filemenu_r20.cpp OnAboutToShowFileMenu).
// Retail asks ISteamApps for subscribed, available DLC every time the File menu
// opens and offers "Install %s" or "Uninstall %s"; a DLC already requested this
// session (CQSteamController m_A/m_B) shows a disabled "Restart the SFM to finish
// ..." entry instead. x64 queries Steam through the isolated Workshop helper, so
// the list comes from the last explicit Refresh DLC List (an x64 entry placed
// after the retail items) and is never fetched just by opening the menu.
struct DlcEntry {quint32 id=0;QString name;bool installed=false;};
static QVector<DlcEntry> dlcCache;
static bool dlcRefreshed=false;
static int dlcCount=0;
static QString dlcAccount;
static QSet<quint32> dlcInstalling,dlcUninstalling;
static QJsonObject requestDlc(QWidget *parent,const QStringList &args,const QString &text){
    auto root=QCoreApplication::applicationDirPath();
    auto script=QDir::cleanPath(root+"/bin/scripts/workshop_account.py");
    auto python=QString::fromLocal8Bit(qgetenv("SFM_QT_PYTHON"));
    auto error=[](QString message){return QJsonObject{{"error",message}};};
    if(!QFileInfo(script).isFile() || python.isEmpty())return error(QObject::tr("Steam helper is unavailable."));
    QProcess proc;proc.setWorkingDirectory(root);
    proc.start(python,QStringList{"-I","-B","-S",script}+args);
    if(!proc.waitForStarted(5000))return error(proc.errorString());
    proc.closeWriteChannel();
    QProgressDialog wait(text,QString(),0,0,parent);
    wait.setCancelButton(nullptr);wait.setWindowModality(Qt::ApplicationModal);wait.setMinimumDuration(0);
    wait.setWindowFlag(Qt::WindowCloseButtonHint,false);wait.show();
    QElapsedTimer clock;clock.start();
    while(proc.state()!=QProcess::NotRunning && !proc.waitForFinished(50)){
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        if(clock.elapsed()>30000){proc.kill();proc.waitForFinished();return error(QObject::tr("Steam timed out. Please retry."));}
    }
    for(auto line:proc.readAllStandardOutput().split('\n')){
        if(line.startsWith("SFM_ERROR "))return error(QString::fromUtf8(line.mid(10)).trimmed());
        if(line.startsWith("SFM_WORKSHOP "))return QJsonDocument::fromJson(line.mid(13)).object();
    }
    return error(QObject::tr("Steam did not return the DLC list."));
}
static bool storeDlc(const QJsonObject &reply){
    if(!reply.contains("dlc"))return false;
    auto account=reply.value("account").toString();
    // Requests made under another account do not apply to this one.
    if(account!=dlcAccount){dlcInstalling.clear();dlcUninstalling.clear();}
    dlcAccount=account;
    dlcCache.clear();
    for(auto value:reply.value("dlc").toArray()){
        auto row=value.toObject();DlcEntry entry;
        entry.id=quint32(row.value("id").toDouble());entry.name=row.value("name").toString();entry.installed=row.value("installed").toBool();
        if(entry.id)dlcCache.append(entry);
    }
    dlcCount=reply.value("count").toInt();dlcRefreshed=true;
    return true;
}
static void changeDlc(QWidget *owner,const DlcEntry &entry,bool install){
    // CQSteamController::InstallDLC_163670/UninstallDLC_163760 refuse a second
    // request for a DLC that is already pending.
    if(dlcInstalling.contains(entry.id) || dlcUninstalling.contains(entry.id))return;
    QMessageBox confirm(QMessageBox::Question,QObject::tr("Downloadable Content"),
        (install?QObject::tr("Install %1?"):QObject::tr("Uninstall %1?")).arg(entry.name),QMessageBox::Yes|QMessageBox::Cancel,owner);
    confirm.setTextFormat(Qt::PlainText);confirm.setDefaultButton(QMessageBox::Cancel);
    confirm.setInformativeText(install?QObject::tr("Steam will download this DLC. Restart the SFM to finish installing it."):
                                       QObject::tr("Steam will remove this DLC. Restart the SFM to finish uninstalling it."));
    if(confirm.exec()!=QMessageBox::Yes)return;
    auto reply=requestDlc(owner,{install?"--install-dlc":"--uninstall-dlc",QString::number(entry.id),"--account",dlcAccount},
                          install?QObject::tr("Asking Steam to install DLC..."):QObject::tr("Asking Steam to uninstall DLC..."));
    if(reply.value("id").toDouble()!=entry.id || reply.value("action").toString()!=(install?"install":"uninstall")){
        QMessageBox::warning(owner,QObject::tr("Downloadable Content"),reply.value("error").toString(QObject::tr("Steam did not confirm the request.")));
        return;
    }
    storeDlc(reply);
    (install?dlcInstalling:dlcUninstalling).insert(entry.id);
}
static void installDlc(QMenu *menu,QWidget *owner){
    menu->setToolTipsVisible(true);
    QObject::connect(menu,&QMenu::aboutToShow,owner,[menu,owner]{
        menu->clear();
        for(const auto &entry:dlcCache){
            auto name=QString(entry.name).replace('&',"&&");
            if(dlcInstalling.contains(entry.id)){
                menu->addAction(QObject::tr("Restart the SFM to finish installing %1").arg(name))->setEnabled(false);
            }else if(dlcUninstalling.contains(entry.id)){
                menu->addAction(QObject::tr("Restart the SFM to finish uninstalling %1").arg(name))->setEnabled(false);
            }else{
                auto copy=entry;
                menu->addAction((entry.installed?QObject::tr("Uninstall %1"):QObject::tr("Install %1")).arg(name),owner,
                                [owner,copy]{changeDlc(owner,copy,!copy.installed);});
            }
        }
        if(dlcCount==0){
            auto none=menu->addAction(QObject::tr("<No DLC Available>"));none->setEnabled(false);
            if(!dlcRefreshed)none->setToolTip(QObject::tr("Use Refresh DLC List to ask Steam for your DLC."));
        }
        // x64 extension after the retail entries: query Steam only on request.
        menu->addSeparator();
        auto refresh=menu->addAction(QObject::tr("Refresh DLC List"),owner,[owner]{
            auto reply=requestDlc(owner,{"--dlc"},QObject::tr("Asking Steam for downloadable content..."));
            if(!storeDlc(reply))
                QMessageBox::warning(owner,QObject::tr("Downloadable Content"),reply.value("error").toString(QObject::tr("Steam did not return the DLC list.")));
        });
        refresh->setObjectName("RefreshDownloadableContent");
        refresh->setToolTip(QObject::tr("Ask Steam which DLC this account owns."));
    });
}
