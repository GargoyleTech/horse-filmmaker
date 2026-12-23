    QElapsedTimer recoveryClock,lastEdit;
    QString lastRecoveryError,lastRotationError,recoveryTarget;
    int autoMinutes=5;
    bool recoveryPending=false;
    QMenu *recoveryMenu=nullptr;
    static QString recoveryDir(){return SessionRecovery::folder().absolutePath();}
    static bool isRecovery(const QString &path){return sameFileName(QFileInfo(path).absolutePath(),recoveryDir());}
    static QString recoveryPrefix(){
        auto source=QFileInfo(SessionRecovery::active.source.isEmpty()?s.file:SessionRecovery::active.source);
        auto id=SessionFile::digest(source.absoluteFilePath().toLower().toUtf8()).toHex().left(16);
        return source.completeBaseName().left(40)+"__"+QString::fromLatin1(id)+"__";
    }
    void installRecovery(QMenu *file){
        recoveryMenu=file->addMenu(tr("Open Autosave"));
        connect(recoveryMenu,SIGNAL(aboutToShow()),this,SLOT(listRecovery()));
        auto saveRecovery=file->addAction(tr("Create Recovery Copy Now"),this,SLOT(makeRecovery()));
        if(SessionRecovery::disabled())saveRecovery->setStatusTip(tr("Timed autosave is disabled by -sfm_noautosave."));
        autoMinutes=gOptions.autosaveMinutes;
        connect(&history,SIGNAL(indexChanged(int)),this,SLOT(markRecovery()));
    }
    static QFileInfoList recoveryFiles(const QDir &dir){
        auto files=dir.entryInfoList(QStringList()<<"*.dmx",QDir::Files|QDir::NoSymLinks,QDir::Unsorted);
        // Qt 4 directory sorting can lose sub-second precision on Windows.
        std::sort(files.begin(),files.end(),[](const QFileInfo &a,const QFileInfo &b){
            auto av=a.lastModified().toSecsSinceEpoch(),bv=b.lastModified().toSecsSinceEpoch();
            if(av!=bv)return av>bv;
            return a.completeBaseName().right(61)>b.completeBaseName().right(61);
        });
        return files;
    }
    void fillRecovery(){
        recoveryMenu->clear();
        QDir dir(recoveryDir());
        auto files=recoveryFiles(dir);
        int shown=0;
        for(auto f:files){
            QString title=f.completeBaseName().section("__",0,-4).replace("&","&&");
            if(title.isEmpty())title=f.fileName().replace("&","&&");
            auto a=recoveryMenu->addAction(f.lastModified().toString("yyyy-MM-dd  HH:mm:ss    ")+title,this,SLOT(openRecent()));
            a->setData(f.absoluteFilePath());a->setStatusTip(f.fileName());
            if(++shown==12)break;
        }
        if(shown)recoveryMenu->addSeparator();
        recoveryMenu->addAction(tr("Browse Autosaves..."),this,SLOT(browseRecovery()))->setEnabled(!files.isEmpty());
    }
    QString writeRecovery(){
        recoveryTarget.clear();
        QByteArray bytes;int count=0;
        QString err=renderSession(bytes,count);
        if(!err.isEmpty())return tr("Session encoding failed. %1").arg(err);
        QDir dir(recoveryDir());
        if(!dir.mkpath("."))return tr("Cannot create the autosave directory.");
        QString prefix=recoveryPrefix();
        QString stamp=QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz");
        QString name=prefix+stamp+"__"+QString::fromLatin1(SessionFile::digest(bytes).toHex())+".dmx";
        recoveryTarget=dir.filePath(name);
        err=SessionFile::writeBytes(recoveryTarget,bytes);
        if(!err.isEmpty())return tr("Writing the recovery copy failed. %1").arg(err);
        if(!cleanProject()){
            err=SessionRecovery::record(s.file,recoveryTarget);
            if(!err.isEmpty())return err;
        }
        // Rotate only unchanged copies for the same source. Keep any files
        // edited independently and never replace the user's open document.
        auto files=recoveryFiles(dir);
        QSet<QString> protectedFiles;
        for(const auto &r:SessionRecovery::available())protectedFiles.insert(r.path.toCaseFolded());
        int kept=1;
        QString rotationError;
        for(auto f:files){
            if(!f.fileName().startsWith(prefix) || f.fileName()==name || sameFileName(f.absoluteFilePath(),s.basePath))continue;
            if(kept<qBound(1,gOptions.autosaveRetention,50)){++kept;continue;}
            if(protectedFiles.contains(f.absoluteFilePath().toCaseFolded()))continue;
            auto hash=f.completeBaseName().section("__",-1).toLatin1();
            SessionFile::Loaded old;
            if(hash.size()==40 && SessionFile::readSource(f.absoluteFilePath(),old) && old.hash==hash){
                QFile copy(f.absoluteFilePath());
                if(!copy.remove() && rotationError.isEmpty())
                    rotationError=tr("Recovery copy saved. Could not remove older copy '%1'. %2").arg(copy.fileName(),copy.errorString());
            }
        }
        if(!rotationError.isEmpty() && rotationError!=lastRotationError)editorWarning("autosave",rotationError);
        lastRotationError=rotationError;
        recoveryPending=false;
        return {};
    }
    void recoverAtIdle(){
        if(scriptRunning || take || inGame || openRequested || movie || ClipHistory::journal.pending.action)return;
        // Recheck after an undo, outside the transient clean state of a reload.
        if(cleanProject()){
            if(!SessionRecovery::active.marker.isEmpty())SessionRecovery::finish();
            return;
        }
        if(!autoMinutes || !recoveryPending || running || SessionRecovery::disabled())return;
        if(QApplication::mouseButtons()!=Qt::NoButton || QApplication::keyboardModifiers()!=Qt::NoModifier ||
           viewport->dragging() || secondary->dragging() || QApplication::activeModalWidget() || QApplication::activePopupWidget()){
            lastEdit.restart();return;
        }
        // Retail controller defaults to 300 s between copies, 5 s idle and
        // 600 s maximum wait. Scale the last limit with the chosen interval.
        const qint64 elapsed=recoveryClock.elapsed(),interval=autoMinutes*60000;
        if(elapsed<interval || (lastEdit.elapsed()<5000 && elapsed<2*interval))return;
        makeRecovery();
    }
