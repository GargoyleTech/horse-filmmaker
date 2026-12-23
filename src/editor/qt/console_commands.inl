// Qt side of the console commands registered in console_host.inl.

// sfm_printDependencies reads the film the editor has open.
void *QtSessionFilm(){return window && !sessionHome?s.film:nullptr;}

// sfm_export_image / sfm_export_image_to_clipboard. Retail ExportViewportImage_a1af0
// returns without a document; otherwise it uses the same path as File > Export >
// Image... / Image to Clipboard. Queued so the file picker never opens inside the
// engine's command buffer and the work always runs on the GUI thread.
// Unattended runs (SFM_QT_MOVIE, SFM_QT_SILENT, HDR workers) never open the
// picker or its message boxes; requests during a modal dialog or while one is
// already queued are dropped.
void QtConsoleExportImage(bool clipboard){
    if(!qApp)return;
    const char *command=clipboard?"sfm_export_image_to_clipboard":"sfm_export_image";
    if(EngineNotices::quiet()){
        editorWarning("console",QString("%1 is ignored in unattended runs.").arg(command));return;
    }
    static bool queued=false;
    if(queued)return;
    queued=true;
    QMetaObject::invokeMethod(qApp,[clipboard,command]{
        queued=false;
        if(!window || sessionHome || !s.film)return;
        if(QApplication::activeModalWidget()){
            editorWarning("console",QString("%1 is ignored while a dialog is open.").arg(command));return;
        }
        if(clipboard)window->copyViewportImage();else window->still();
    },Qt::QueuedConnection);
}

// sfm_watchfile_add <file> <shell command> <engine command>
// (controller_qt/sfm_controller_r7.cpp, CQSFMController::OnWatchedFileChanged in
// sfm_controller_r8b.cpp). When the file changes, the shell command runs with <FILE>
// replaced by the native path. After it exits, or after 30 seconds, the engine command
// runs and the views refresh. Retail blocks the UI for that wait; x64 waits
// asynchronously. Watches are only added from the Console window input line. The
// engine command refuses configs, scripts, shot commands and triggers, so a session
// file cannot start a shell command.
namespace WatchedFiles {
struct Entry {QString file,shell,engine;};
static QList<Entry> entries;
static QPointer<QFileSystemWatcher> watcher;
// Files whose shell command is still running. Retail's handler blocked until the
// command ended, so a save burst or a command that writes <FILE> never overlapped.
static QSet<QString> busy;
static void print(const QString &text,int r=212,int g=212,int b=212){
    if(consoleFlush)consoleFlush();
    if(window && window->console)window->console->append(text,r,g,b);
    else if(sessionHome && sessionHome->console)sessionHome->console->append(text,r,g,b);   // Session Home's Windows > Console
}
static bool watched(const QString &file){
    for(const auto &entry:entries)if(!entry.file.compare(file,Qt::CaseInsensitive))return true;
    return false;
}
static void rewatch(const QString &file,bool retry){
    if(!watcher)return;
    watcher->removePath(file);
    // sfm_watchfile_remove may have dropped the entry while its command ran.
    if(!watched(file))return;
    if(watcher->addPath(file) || !retry)return;
    // Editors that save by replacing the file can leave a brief gap.
    QTimer::singleShot(500,watcher.data(),[file]{rewatch(file,false);});
}
static void changed(const QString &path){
    if(busy.contains(path.toLower()))return;
    print(QString("File Changed %1\n").arg(path));
    for(const auto &entry:entries){
        if(entry.file.compare(path,Qt::CaseInsensitive))continue;
        const QString file=entry.file,engineCommand=entry.engine,key=path.toLower();
        busy.insert(key);
        if(watcher)watcher->removePath(file);
        auto finish=[file,engineCommand,key]{
            busy.remove(key);
            if(!engineCommand.isEmpty() && consoleService.submit){
                const auto raw=engineCommand.toLocal8Bit();
                if(!raw.contains('\n') && !raw.contains('\r') && raw.size()<=510)consoleService.submit(raw.constData());
            }
            if(window)++s.revision;
            rewatch(file,true);
        };
        QString command=entry.shell;
        command.replace("<FILE>",QDir::toNativeSeparators(file));
        QStringList args=QProcess::splitCommand(command);
        if(args.isEmpty()){finish();return;}
        auto process=new QProcess(qApp);
        auto done=std::make_shared<bool>(false);
        auto complete=[done,finish]{if(*done)return;*done=true;finish();};
        QObject::connect(process,&QProcess::finished,process,[process,complete]{complete();process->deleteLater();});
        QObject::connect(process,&QProcess::errorOccurred,process,[process,complete,command](QProcess::ProcessError error){
            if(error!=QProcess::FailedToStart)return;
            print(QString("sfm_watchfile_add: could not start '%1'\n").arg(command),248,182,96);
            complete();process->deleteLater();
        });
        QTimer::singleShot(30000,process,complete);
        const QString program=args.takeFirst();
        process->start(program,args);
        return;
    }
}
}
bool QtConsoleWatchFile(const QString &line){
    QStringList args=QProcess::splitCommand(line);
    if(args.isEmpty() || args[0].compare("sfm_watchfile_add",Qt::CaseInsensitive))return false;
    WatchedFiles::print("> "+line+"\n");
    if(args.size()!=4){
        WatchedFiles::print("Usage: sfm_watchfile_add <file> \"<shell command>\" \"<engine command>\"\n",248,182,96);
        return true;
    }
    if(!WatchedFiles::watcher){
        WatchedFiles::entries.clear();
        WatchedFiles::watcher=new QFileSystemWatcher(qApp);
        QObject::connect(WatchedFiles::watcher.data(),&QFileSystemWatcher::fileChanged,qApp,WatchedFiles::changed);
    }
    for(auto &entry:WatchedFiles::entries)if(!entry.file.compare(args[1],Qt::CaseInsensitive)){
        entry.shell=args[2];entry.engine=args[3];
        return true;
    }
    if(!WatchedFiles::watcher->addPath(args[1])){
        WatchedFiles::print(QString("sfm_watchfile_add: cannot watch '%1'\n").arg(args[1]),248,182,96);
        return true;
    }
    WatchedFiles::entries.append({args[1],args[2],args[3]});
    return true;
}

// sfm_watchfile_remove <file> (shared/sfm_watchfile_remove.cpp:22-39): removes
// the first entry whose file matches without case and stops watching it. A
// command already running for it finishes but no longer rewatches the file.
// It only removes, so the engine command may come from any source.
void QtConsoleWatchFileRemove(const char *file){
    if(!qApp || !file || !*file)return;
    const QString name=QString::fromLocal8Bit(file);
    QMetaObject::invokeMethod(qApp,[name]{
        auto &entries=WatchedFiles::entries;
        for(int i=0;i<entries.size();++i){
            if(entries[i].file.compare(name,Qt::CaseInsensitive))continue;
            const QString watchedFile=entries[i].file;
            entries.removeAt(i);
            if(WatchedFiles::watcher && !WatchedFiles::watched(watchedFile))WatchedFiles::watcher->removePath(watchedFile);
            return;
        }
    },Qt::QueuedConnection);
}

// sfm_reloadstylesheet / sfm_smallstylesheet / sfm_removestylesheet
// (cvars_a69.cpp:18-20). Reload and remove are the CQSFMApplication slots that
// Python also reaches (script_widgets.inl). Small reads tools:stylesheets/small.qss
// alone (ifmtool_cls/r4_stylesheet.cpp) and, like retail, still applies the
// empty result when the file is missing. Queued to the GUI thread.
void QtConsoleStyleSheet(int mode){
    if(!qApp)return;
    QMetaObject::invokeMethod(qApp,[mode]{
        if(mode==0){ScriptForms::loadAppStyleSheets();return;}
        if(mode==2){qApp->setStyleSheet(QString());return;}
        QString css;
        const QString name=QStringLiteral("tools:stylesheets/small.qss");
        QFile file(name);
        if(file.exists() && file.open(QIODevice::ReadOnly))css=QString::fromUtf8(file.readAll());
        else QtConsoleLine(QString("Could not load %1\n").arg(name).toUtf8().constData(),212,212,212,true);
        qApp->setStyleSheet(css);
    },Qt::QueuedConnection);
}

// ifm_releasemousecapture (moviemaker.cpp:136): retail cleared the VGUI mouse
// capture. The Qt equivalent releases whichever widget grabbed the mouse.
void QtConsoleReleaseMouseCapture(){
    if(!qApp)return;
    QMetaObject::invokeMethod(qApp,[]{
        if(auto grabber=QWidget::mouseGrabber())grabber->releaseMouse();
    },Qt::QueuedConnection);
}
