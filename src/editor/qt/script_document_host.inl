    // sfmApp document glue (script_methods_r17.cpp:55-59): NewDocument
    // (dialogs_qt/pyglue_newdoc.cpp), OpenDocument and SaveDocument
    // (dialogs_qt/pyglue_docio.cpp), CloseDocument and LoadMap
    // (src/dialogs_qt/pyglue.cpp, SfmPy_CloseDocument_15ace0 and
    // SfmPy_NewSession_15ada0). Retail runs them inside the script call.
    // x64: a script cannot replace or save the session it is editing, so each
    // request is checked now and runs in order after the submission has
    // committed its edits. The return value reports an accepted request.
    // Unsaved changes still ask before they are discarded (retail forceSilent
    // drops them); forceSilent only suppresses the error dialogs.
    // A New, Open or Close replaces the session, so nothing may follow it:
    // a later request is refused now rather than accepted and dropped.
    struct ScriptDocumentRequest{std::function<void()> work;int run;bool replaces;};
    QList<ScriptDocumentRequest> scriptDocumentWork;
    // Counts runEditorScript calls; each request remembers the script that queued it.
    int scriptDocumentRun=0;
    bool queueScriptDocument(std::function<void()> work,bool replaces=false){
        if(movie || take || inGame || openRequested || scriptDocumentWork.size()>=16)return false;
        for(const auto &queued:scriptDocumentWork)if(queued.replaces)return false;
        scriptDocumentWork<<ScriptDocumentRequest{std::move(work),scriptDocumentRun,replaces};
        if(scriptDocumentWork.size()==1)QTimer::singleShot(0,this,[this]{runScriptDocumentWork();});
        return true;
    }
    // Drops the requests queued by script run `run`; true when any were dropped.
    bool dropScriptDocumentWork(int run){
        const int before=scriptDocumentWork.size();
        for(int i=scriptDocumentWork.size()-1;i>=0;--i)
            if(scriptDocumentWork.at(i).run==run)scriptDocumentWork.removeAt(i);
        return scriptDocumentWork.size()!=before;
    }
    // forceSilent for the queued work: openFile, saveDmx and save report
    // through editorWarning instead of message boxes and refuse instead of
    // opening a file or map picker. The unsaved-changes prompt still asks.
    bool scriptSilent=false;
    struct ScriptSilence{
        bool &flag;bool old;
        ScriptSilence(bool &f,bool on):flag(f),old(f){flag=on;}
        ~ScriptSilence(){flag=old;}
    };
    // True (after logging) when a script asked for no dialogs.
    bool silentDialog(const QString &title,const QString &text){
        if(!scriptSilent)return false;
        editorWarning("script",QString("%1: %2").arg(title,text));
        return true;
    }
    bool silentCanLeave(){
        ScriptSilence prompt(scriptSilent,false);
        return canLeave();
    }
    void runScriptDocumentWork(){
        // sfmApp.ProcessEvents pumps Qt while the script still runs.
        if(scriptRunning){QTimer::singleShot(50,this,[this]{runScriptDocumentWork();});return;}
        while(!scriptDocumentWork.isEmpty()){
            auto work=scriptDocumentWork.takeFirst().work;
            if(movie || take || inGame || openRequested || scriptRunning){
                scriptDocumentWork.clear();
                editorWarning("script",tr("Script document requests were not run: the editor was busy or reloading the session."));
                return;
            }
            work();
        }
    }
    void scriptDocumentError(const QString &title,const QString &error,bool silent){
        editorWarning("script",QString("%1: %2").arg(title,error));
        if(!silent)QMessageBox::warning(this,title,error);
    }
    int scriptNewDocument(QString file,QString name,double fps,bool silent){
        if(!(fps>0 && fps<=1000))return 0;
        // CQSFMNewWizardDialog::LoadDirectory/LoadName/MakeUniqueName defaults.
        if(file.isEmpty()){
            const QString directory=settings.value("NewSessionWizard/Directory",
                QDir("usermod/elements/sessions").absolutePath()).toString();
            if(name.isEmpty())name=settings.value("NewSessionWizard/Name","session").toString();
            if(name.isEmpty())name="session";
            file=QDir(directory).absoluteFilePath(uniqueSessionName(directory,name)+".dmx");
        }
        file=QFileInfo(QDir::fromNativeSeparators(file)).absoluteFilePath();
        const QString title=QFileInfo(file).completeBaseName();
        if(title.isEmpty() || QFileInfo::exists(file)){
            if(!silent)QMessageBox::warning(this,tr("New Session"),tr("Choose a new name. A file already exists there."));
            return 0;
        }
        const QString blank="black_void";
        QString level=s.map;
        if(level.isEmpty() || !SessionMaps::valid(level))level=SessionMaps::valid(blank)?blank:QString();
        if(level.isEmpty()){
            if(!silent)QMessageBox::warning(this,tr("New Session"),SessionMaps::details(blank));
            return 0;
        }
        float rate=float(fps);
        if(qAbs(fps-23.976)<0.0005)rate=23.976023f;
        else if(qAbs(fps-29.97)<0.0005)rate=29.970028f;
        else if(qAbs(fps-59.94)<0.0005)rate=59.940056f;
        // The same steps as the New Session wizard's Create button.
        return queueScriptDocument([this,file,title,level,rate,blank,silent]{
            if(!canLeave())return;
            CameraPose cam={-140,0,38,0,0,0,65,140};
            if(level==blank || sourceGames().contains(level.section('/',0,0).toLower()))QtMapView(level.toLocal8Bit(),cam);
            if(level=="afd_warehouse")cam={302,348,165,5,-168,0,65,180};
            QDir().mkpath(QFileInfo(file).absolutePath());
            const QString err=SessionFile::writeNew(file,SessionFile::build(title,level,rate,60,cam));
            if(!err.isEmpty()){scriptDocumentError(tr("New Session"),err,silent);return;}
            ScriptSilence quiet(scriptSilent,silent);
            openFile(file);
        },true)?1:0;
    }
    int scriptOpenDocument(QString path,bool silent){
        path=path.isEmpty()?QString():QFileInfo(QDir::fromNativeSeparators(path)).absoluteFilePath();
        // LoadDocument_a0dd0 reports a missing file unless forceSilent is set.
        if(path.isEmpty() || !QFileInfo(path).isFile()){
            if(!silent)QMessageBox::critical(this,tr("Document was not opened"),
                tr("Document was not opened because it does not exist:\n\n%1").arg(QDir::toNativeSeparators(path)));
            return 0;
        }
        return queueScriptDocument([this,path,silent]{ScriptSilence quiet(scriptSilent,silent);openFile(path);},true)?1:0;
    }
    int scriptSaveDocument(QString path,bool silent){
        if(path.isEmpty())return queueScriptDocument([this,silent]{ScriptSilence quiet(scriptSilent,silent);saveCurrent();})?1:0;
        // SetSessionFileName_2bbd20, then the save without a file picker.
        path=QFileInfo(QDir::fromNativeSeparators(path)).absoluteFilePath();
        if(!path.endsWith(".dmx",Qt::CaseInsensitive))path+=".dmx";
        if(isRecovery(path)){
            scriptDocumentError(tr("Save Session"),tr("Choose a different destination outside the autosave folder."),silent);
            return 0;
        }
        return queueScriptDocument([this,path,silent]{
            pause();Floating::finish(history);
            const QFileInfo info(path);
            const bool exists=info.exists();
            if(exists && !info.isWritable()){
                scriptDocumentError(tr("Document was not saved"),
                    tr("Document was not saved because the file exists and was read-only and the file is not writable now."),silent);
                return;
            }
            int editorOnly=0;
            QString err;
            QApplication::setOverrideCursor(Qt::BusyCursor);
            try{err=writeSession(path,exists,editorOnly);}
            catch(...){QApplication::restoreOverrideCursor();throw;}
            QApplication::restoreOverrideCursor();
            if(err.isEmpty()){scriptAppSignal("DocumentSaved");return;}
            scriptDocumentError(tr("Document was not saved"),err,silent);
        })?1:0;
    }
    void scriptCloseDocument(){
        // File > Close.
        queueScriptDocument([this]{
            pause();
            if(!canLeave() || openRequested)return;
            closeRequested=openRequested=true;
        },true);
    }
    int scriptLoadMap(QString name,bool silent){
        // An empty name opens the map picker, as retail does.
        name=QDir::fromNativeSeparators(name.trimmed());
        if(name.isEmpty())return queueScriptDocument([this]{loadMap();})?1:0;
        if(name.startsWith("maps/",Qt::CaseInsensitive))name.remove(0,5);
        if(name.endsWith(".bsp",Qt::CaseInsensitive))name.chop(4);
        if(!SessionMaps::valid(name)){
            scriptDocumentError(tr("Load Map"),SessionMaps::details(name),silent);
            return 0;
        }
        // loadMapDialog() after the picker, then the LevelLoadingStarted signal.
        return queueScriptDocument([this,name]{
            const bool changed=name.compare(s.map,Qt::CaseInsensitive)!=0;
            if(!changed && SessionMaps::levelLoaded && SessionMaps::autoLevel.isEmpty())return;
            pause();
            SessionMaps::explicitLoad();
            const bool queued=SessionMaps::reloadRequested;
            if(changed)SessionMaps::Change::select(name);
            SessionMaps::reloadRequested=true;
            statusBar()->showMessage(tr("Loading map %1...").arg(name),5000);
            if(!queued)scriptAppSignal("LevelLoadingStarted");
        })?1:0;
    }
