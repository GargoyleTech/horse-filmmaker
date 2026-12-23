#include "session_entry.inl"
    QMenu *recent=nullptr;
    QString protectedCopy;
    void rememberSession(){
        auto paths=recentSessions(settings);
        if(!s.file.isEmpty() && !SessionRecovery::snapshot(s.file)){
            const auto current=QDir::cleanPath(QFileInfo(s.file).absoluteFilePath());
            for(int i=paths.size()-1;i>=0;--i)
                if(!paths[i].compare(current,Qt::CaseInsensitive))paths.removeAt(i);
            paths.prepend(current);
        }
        while(paths.size()>20)paths.removeLast();
        settings.setValue("recent",paths);
        fillRecentMenu(recent,settings,[this](QString path){openFile(path);},clearRecentCommand());
    }
    // createmenus_aa9f0.cpp: CreateFunctorAction('Clear Recent', ...,
    // 'ClearRecentDocuments') with ApplicationShortcut, so it is listed in
    // Keyboard Shortcuts and can be bound. One persistent action survives
    // every Recent menu rebuild.
    QAction *clearRecentAction=nullptr;
    QAction *clearRecentCommand(){
        if(clearRecentAction)return clearRecentAction;
        clearRecentAction=new QAction(tr("Clear Recent"),this);
        clearRecentAction->setObjectName("ClearRecentDocuments");
        clearRecentAction->setShortcutContext(Qt::ApplicationShortcut);
        addAction(clearRecentAction);
        connect(clearRecentAction,&QAction::triggered,this,[this]{
            settings.remove("recent");
            // The action may be the active sender inside the menu; rebuild later.
            QTimer::singleShot(0,this,[this]{
                if(recent)fillRecentMenu(recent,settings,[this](QString path){openFile(path);},clearRecentAction);
            });
        });
        return clearRecentAction;
    }
    // Show only the session file name (not the full path), followed by the
    // app name and active game mode. Recovery copies keep their readable label.
    void documentTitle(){
        auto label=s.file.isEmpty()?QString():QFileInfo(s.file).fileName();
        if(SessionRecovery::snapshot(s.file)){
            auto stem=QFileInfo(s.file).completeBaseName();
            if(stem.count("__")>=3)stem=stem.section("__",0,-4);
            label=tr("%1 (Recovered)").arg(stem);
        }
        if(!project.isEmpty())label+=(label.isEmpty()?QString():QString("  /  "))+QFileInfo(project).fileName();
        const QString appTitle=editorWindowTitle();
        // Keep the "[*]" placeholder even with no document so setWindowModified
        // never warns; unmodified it renders as the bare app name.
        editorFrame->setWindowTitle(label.isEmpty()?QString("[*]")+appTitle:label+"[*] - "+appTitle);
    }
    // sfm_controller_r7b.cpp Prompt_9ab50: 0 save, 1 cancel, 2 discard.
    // -sfm_autolayoff is not honored: discarding silently is unsafe here.
    int documentPrompt(bool quitting){
        QMessageBox box(this);
        // appctor.cpp sets applicationName "SourceFilmmaker". The x64 process
        // keeps its own name (QSettings scopes depend on it), so use the literal.
        box.setWindowTitle(QStringLiteral("SourceFilmmaker"));
        box.setText(tr("The document has been modified."));
        box.setInformativeText(tr("Do you want to save your changes?"));
        auto saveButton=box.addButton(QMessageBox::Save);
        auto discardButton=box.addButton(quitting?tr("Quit without Saving"):tr("Continue without Saving"),QMessageBox::DestructiveRole);
        box.addButton(QMessageBox::Cancel);
        box.setDefaultButton(saveButton);
        box.exec();
        auto clicked=box.clickedButton();
        if(clicked==saveButton)return 0;
        if(clicked==discardButton)return 2;
        return 1;
    }
    static bool sameFileName(const QString &a,const QString &b){
        return !QFileInfo(a).absoluteFilePath().compare(QFileInfo(b).absoluteFilePath(),Qt::CaseInsensitive);
    }
    QString renderBase(QByteArray &output,const Clip *cut,QMap<int,int> &duplicates,const QString &omitBiped={}){
        QString error=exportWithSliderRanges(output,omitBiped);
        if(error.isEmpty())error=UserPresets::write(output,newPresetOwners());
        if(error.isEmpty())error=SceneTree::write(output);
        if(error.isEmpty())error=saveFilmAnimationPaths(output);
        if(error.isEmpty() && cut)error=splitSession(output,*cut,duplicates);
        if(error.isEmpty())error=SessionMaps::write(output);
        const auto &range=motionDefaults.selection;
        const auto &saved=originalMotion.selection;
        if(error.isEmpty() && (range!=saved || originalMotion.falloff[0]!=motionDefaults.falloff[0] ||
                               originalMotion.falloff[1]!=motionDefaults.falloff[1])){
            using namespace SessionFile;
            if(!range.valid())return tr("Invalid time selection boundaries.");
            try{
                dmx::Document src(dmx::Bytes(output.begin(),output.end()));
                DmxWriter out;out.import(src,output);
                int count=int(src.nodes.size());
                auto put=[&](int id,const char *field,int kind,int value){
                    auto data=kind==4?flag(value!=0):word(value);
                    if(id<count)out.replaceField(src,id,field,kind,data);
                    else out.set(id,field,kind,data);
                };
                auto child=[&](int id,const char *key,const char *type,const char *name){
                    int ref=id<count?src[id].ref(key):-1;
                    if(ref==-1){
                        ref=out.add(type,name);
                        put(id,key,1,ref);
                    }else if(ref<=0 || ref>=count || ref==id)throw std::runtime_error("Invalid time selection reference.");
                    return ref;
                };
                int owner=child(0,"settings","DmElement","sessionSettings");
                int sel=child(owner,"timeSelection","DmeTimeSelection","timeSelection");
                bool created=sel>=count;
                if(!created && src[sel].type!="DmeTimeSelection")throw std::runtime_error("Unexpected time selection element.");
                if(created || range.enabled!=saved.enabled)put(sel,"enabled",4,range.enabled);
                if(created || range.relative!=saved.relative)put(sel,"relative",4,range.relative);
                // Compare edited bounds against the original DMX too. A malformed
                // selection may have been replaced by the infinite default on load.
                if(created || range!=saved)for(int i=0;i<4;++i){
                    auto key=MotionRange::field(i);
                    auto field=created?nullptr:src[sel].find(key);
                    if(field && field->kind!=7)throw std::runtime_error("Unexpected time selection boundary type.");
                    if(created || range.ticks[i]!=(field?int(src.number(*field)):saved.ticks[i]))put(sel,key,7,range.ticks[i]);
                }
                for(int side=0;side<2;++side)
                    if(created || originalMotion.falloff[side]!=motionDefaults.falloff[side])
                        put(sel,side?"interpolator_right":"interpolator_left",2,motionDefaults.falloff[side]);
                if(created){
                    out.set(sel,"threshold",3,real(.0005f));
                    put(sel,"resampleinterval",7,motionDefaults.interval);
                    put(sel,"recordingstate",2,3);
                }
                output=out.encode();
            }catch(const std::exception &e){
                return tr("Cannot save time selection. %1").arg(QString::fromLocal8Bit(e.what()));
            }
        }
        return error;
    }
    QString renderSession(QByteArray &output,int &editorOnly,const Clip *cut=nullptr,const QString &omitBiped={}){
        QMap<int,int> duplicates;
        QString error=renderBase(output,cut,duplicates,omitBiped);
        if(error.isEmpty())error=writeExportSizes(output);
        if(error.isEmpty())error=SessionFile::encodeOverrides(output,editorOnly,duplicates);
        QString map;
        if(error.isEmpty())error=SessionFile::validate(output,map);
        return error;
    }
    QString exportCopy(const QString &path,const Clip *cut=nullptr){
        int privateCount=0;QByteArray bytes;
        QString err=renderSession(bytes,privateCount,cut);
        if(!err.isEmpty())return err;
        err=SessionFile::writeBytes(path,bytes);
        if(err.isEmpty() && privateCount)QMessageBox::information(this,tr("Session copy"),
            tr("%1 shot overrides in the copy require the x64 editor.").arg(privateCount));
        return err;
    }
    // Only a fully encoded, validated session may replace a DMX. Keep the
    // first on-disk basis for adjustments and recovery across the open session.
    QString writeSession(QString path,bool replace,int &editorOnly){
        using namespace SessionFile;
        path=QFileInfo(path).absoluteFilePath();
        if(path.toLocal8Bit().size()>=MAX_PATH || QString::fromLocal8Bit(path.toLocal8Bit())!=path)
            return tr("Choose a shorter path that the engine can open.");
        bool current=sameFileName(path,s.file);
        if(!current && sameFileName(path,s.basePath))return tr("That file is the basis for this open session. Choose another name.");
        QByteArray output;QString failure=renderSession(output,editorOnly);
        if(!failure.isEmpty())return tr("Session encoding failed. %1").arg(failure);
        auto hash=digest(output).toHex();
        QString backup;bool staleBackup=false;
        if(replace){
            QFileInfo info(path);
            if(!info.isFile() || !info.isWritable() || info.isSymLink())
                return tr("Cannot replace this file. Use Save As to choose a writable DMX.");
            Loaded disk;
            if(!readSource(path,disk))return tr("Unable to read the existing session.");
            if(current && s.diskHash!=disk.hash)return tr("This session was changed outside the editor. Use Save As to preserve both versions.");
            if(hash!=disk.hash){
                if(!current || protectedCopy.isEmpty()){
                    // Retail CMovieDoc::SaveChanges (savechanges.cpp:191-199) keeps one
                    // '<name>.bak' (V_SetExtension) and removes the previous one first.
                    // x64 makes it once per open session, since it is the session's
                    // edit basis until close; later saves replace the DMX only.
                    // TimestampedSessionBackups=true keeps the older permanent
                    // '<name>_backup_<time>.dmx' copies instead.
                    const auto stamp=QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz");
                    if(settings.value("TimestampedSessionBackups",false).toBool())
                        backup=info.absolutePath()+"/"+info.completeBaseName()+"_backup_"+stamp+".dmx";
                    else{
                        backup=info.absolutePath()+"/"+info.completeBaseName()+".bak";
                        // Never remove a .bak this open session still reads from.
                        if((!s.basePath.isEmpty() && sameFileName(backup,s.basePath)) ||
                           (!protectedCopy.isEmpty() && sameFileName(backup,protectedCopy)))
                            backup=info.absolutePath()+"/"+info.completeBaseName()+"_"+stamp+".bak";
                        else if(QFileInfo(backup).isFile() && !QFileInfo(backup).isSymLink())
                            staleBackup=true; // removed only once the replacement is written
                        else if(QFileInfo::exists(backup) || QFileInfo(backup).isSymLink())
                            backup=info.absolutePath()+"/"+info.completeBaseName()+"_"+stamp+".bak";
                    }
                    if(!staleBackup && QFile::exists(backup))return tr("Backup name already in use. Please retry.");
                }
                QString replacement;
                {
                    // Qt 4 retains the native temporary file handle until destruction.
                    QTemporaryFile temp(path+".XXXXXX");
                    if(!temp.open())return tr("Could not open a temporary replacement. %1").arg(temp.errorString());
                    if(temp.write(output)!=output.size() || !temp.flush())
                        return tr("Could not write the temporary replacement '%1'. %2").arg(temp.fileName(),temp.errorString());
                    replacement=temp.fileName();temp.setAutoRemove(false);
                }
                // Retail removes the old .bak after the temp is written and ignores a
                // failure; x64 then keeps the locked .bak and uses a stamped name.
                if(staleBackup && !QFile::remove(backup)){
                    backup=QFileInfo(path).absolutePath()+"/"+QFileInfo(path).completeBaseName()+"_"
                        +QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz")+".bak";
                    if(QFile::exists(backup)){QFile::remove(replacement);return tr("Backup name already in use. Please retry.");}
                }
                if(!ReplaceFileW((LPCWSTR)path.utf16(),(LPCWSTR)replacement.utf16(),
                    backup.isEmpty()?nullptr:(LPCWSTR)backup.utf16(),0,nullptr,nullptr)){
                    DWORD error=GetLastError();
                    // ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 (1177), or 1176 without a backup
                    // name: Windows already moved/removed the original, so 'path' is
                    // gone and the temp holds the only copy of the new data. Finish the
                    // move; failing that, put the original back and keep the temp.
                    if(!QFileInfo::exists(path)){
                        if(MoveFileExW((LPCWSTR)replacement.utf16(),(LPCWSTR)path.utf16(),MOVEFILE_WRITE_THROUGH)){
                            if(!backup.isEmpty() && sameFileName(path,s.basePath))s.basePath=backup;
                        }else{
                            DWORD moveError=GetLastError();
                            bool restored=!backup.isEmpty() && QFileInfo::exists(backup) &&
                                MoveFileExW((LPCWSTR)backup.utf16(),(LPCWSTR)path.utf16(),MOVEFILE_WRITE_THROUGH);
                            if(!restored && !backup.isEmpty() && sameFileName(path,s.basePath))s.basePath=backup;
                            return tr("Could not replace the DMX (Windows error %1, %2). The new data is kept in '%3'. %4 Use Save As.")
                                .arg(error).arg(moveError).arg(QDir::toNativeSeparators(replacement),
                                    restored?tr("The original was restored."):
                                    backup.isEmpty()?tr("The original could not be kept."):
                                    tr("The original is now '%1'.").arg(QDir::toNativeSeparators(backup)));
                        }
                    }else{
                        QFile::remove(replacement);
                        return tr("Could not replace the DMX (Windows error %1). Backup target '%2'. Use Save As.")
                            .arg(error).arg(backup.isEmpty()?protectedCopy:backup);
                    }
                }else if(!backup.isEmpty() && sameFileName(path,s.basePath))s.basePath=backup;
            }
        }else{
            failure=writeBytes(path,output);
            if(!failure.isEmpty())return failure;
        }
        if(!current || !backup.isEmpty())protectedCopy=backup;
        s.file=path;s.diskHash=hash;ClipHistory::journal.converted=false;project.clear();savedProject();
        documentTitle();rememberSession();
        QString message=tr("Saved %1").arg(QDir::toNativeSeparators(path));
        if(!backup.isEmpty())message+=tr("    Backup %1").arg(QFileInfo(backup).fileName());
        if(editorOnly)message+=tr("    %1 overrides require the x64 editor.").arg(editorOnly);
        statusBar()->showMessage(message,12000);
        return {};
    }
    // writeSession points s.basePath at the retail single '<name>.bak' after
    // the first save, but the first save of a later session removes or
    // replaces that .bak. An adjustment file (.sfmedit, formerly .sfmqt) records its basis path
    // and fingerprint permanently, so it must never name a .bak. The .bak is
    // copied once to '<name>_basis_<sha12>.dmx' beside it: content-addressed
    // (repeated saves reuse it), verified by hash, and never removed by
    // writeSession, which only ever deletes '<name>.bak' itself. The user-
    // visible backup stays the retail single .bak. Empty when the copy fails.
    QString durableAdjustmentBasis(const QString &basis){
        if(basis.isEmpty() || !basis.endsWith(".bak",Qt::CaseInsensitive))return basis;
        SessionFile::Loaded source,copy;
        if(!SessionFile::readSource(basis,source))return {};
        const QFileInfo info(basis);
        const QString dest=info.absolutePath()+"/"+info.completeBaseName()+"_basis_"
            +QString::fromLatin1(source.hash.left(12))+".dmx";
        if(!QFileInfo::exists(dest) && !QFile::copy(basis,dest))return {};
        return SessionFile::readSource(dest,copy) && copy.hash==source.hash?dest:QString();
    }
    // sfm_controller_r4.cpp MakeFileWritable_9d270: an existing read-only
    // file is made writable only after the user agrees. False when refused
    // or when the flag could not be cleared.
    bool forceWritable(const QString &path){
        const QFileInfo info(path);
        if(!info.exists() || info.isWritable())return true;
        if(QMessageBox::question(this,tr("File is read-only. Force writable?"),
               tr("The file \n%1\nexists but is read-only.\n\n Force writable?").arg(QDir::toNativeSeparators(info.absoluteFilePath())),
               QMessageBox::Yes|QMessageBox::No,QMessageBox::Yes)!=QMessageBox::Yes)return false;
        return QFile::setPermissions(path,info.permissions()|QFileDevice::WriteOwner|QFileDevice::WriteUser) && QFileInfo(path).isWritable();
    }
    bool saveDmx(bool choose){
        pause();Floating::finish(history);
        QString path=s.file;
        // The shortcut opens a supplied example when no project is given.
        // Keep that template untouched when the first edit is saved.
        bool example=isRecovery(path) || QDir::fromNativeSeparators(path).startsWith(
                stockContentRoot("tf_movies")+"/elements/sessions/",Qt::CaseInsensitive)
            || path.endsWith("/tf_movies/elements/sessions/mtt_heavy/mtt_heavy.dmx",Qt::CaseInsensitive)
            || path.endsWith("/usermod/elements/sessions/scout-gaze.dmx",Qt::CaseInsensitive);
        // Retail SaveDocument_9d3c0 starts Save As at the current file. Forced
        // choices (examples, recovery, converted or unnamed) suggest a copy.
        // An existing read-only file gets the retail Force writable? question.
        const QFileInfo currentInfo(path);
        const bool readOnly=currentInfo.isFile() && !currentInfo.isWritable();
        bool forced=example || ClipHistory::journal.converted || (!currentInfo.isWritable() && !readOnly);
        bool suggestCurrent=choose && !forced && QFileInfo(path).isAbsolute();
        choose=choose || forced;
        // A forceSilent script save cannot pick a destination.
        if(choose && silentDialog(tr("Document was not saved"),
               tr("This session needs a new file name. Pass a path to SaveDocument.")))return false;
        if(choose){
            auto info=QFileInfo(path);
            QString folder=example?QDir("usermod/elements/sessions").absolutePath():info.absolutePath();
            QString stem=info.completeBaseName();
            if(isRecovery(path) && stem.count("__")>=3)stem=stem.section("__",0,-4);
            path=sessionPicker(this,settings,tr("Save Document"),suggestCurrent?info.absoluteFilePath():folder+"/"+stem+"_copy.dmx",true);
            if(path.isEmpty())return false;
            if(!path.endsWith(".dmx",Qt::CaseInsensitive))path+=".dmx";
            if(isRecovery(path) || (example && sameFileName(path,s.file))){
                QMessageBox::warning(this,tr("Save Session"),tr("Choose a different destination outside the autosave folder."));return false;
            }
        }
        bool exists=QFileInfo(path).exists();
        // Retail relies on the stock QFileDialog overwrite prompt (SaveDocument_9d3c0
        // asks nothing more); sessionPicker defers it here, after the .dmx suffix.
        if(choose && exists && QMessageBox::warning(this,tr("Save Document"),
            QCoreApplication::translate("QFileDialog","%1 already exists.\nDo you want to replace it?").arg(QFileInfo(path).fileName()),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return false;
        if(exists && (scriptSilent?!QFileInfo(path).isWritable():!forceWritable(path))){
            const QString readOnlyText=tr("Document was not saved because the file exists and was read-only and the file is not writable now.");
            if(!silentDialog(tr("Document was not saved"),readOnlyText))
                QMessageBox::critical(this,tr("Document was not saved"),readOnlyText);
            return false;
        }
        int privateCount=0;
        // Retail shows a busy cursor while writing and reports failures as
        // "Document was not saved" critical messages.
        QApplication::setOverrideCursor(Qt::BusyCursor);
        QString err;
        try{err=writeSession(path,exists,privateCount);}
        catch(...){QApplication::restoreOverrideCursor();throw;}
        QApplication::restoreOverrideCursor();
        if(err.isEmpty()){
            scriptAppSignal("DocumentSaved");return true;
        }
        editorWarning("save",tr("Session '%1', destination '%2': %3").arg(s.file,path,err));
        // savedocument_9d3c0.cpp:67-75 shows one fixed sentence for every write
        // failure; the x64 cause goes in the details (and the log above).
        if(!scriptSilent){
            QMessageBox box(QMessageBox::Critical,tr("Document was not saved"),
                tr("Document was not saved because there was an error writing the file."),QMessageBox::Ok,this);
            box.setInformativeText(err);
            box.exec();
        }
        return false;
    }
