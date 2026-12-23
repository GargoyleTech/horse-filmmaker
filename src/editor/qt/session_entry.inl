    // The full BSP asset picker (map_picker.inl, OnLoadMap in sfm_controller_r1e.cpp).
    bool chooseMap(QString &result){
        pause();
        return pickSessionMap(this,settings,result,s.map);
    }
    // Queue document switches until after Qt has returned to the engine.
    // The old views must not outlive the model whose pointers they display.
    void openFile(QString path){
        if(openRequested || path.isEmpty())return;
        pause();
        if(!QFileInfo(path).isFile()){
            // loaddocument_a0dd0.cpp:40-43: a missing document is reported and
            // removed from the Recent list. Callers rebuild their own menus.
            const QString missingText=tr("Document was not opened because it does not exist:\n\n%1").arg(QDir::toNativeSeparators(path));
            if(!silentDialog(tr("Document was not opened"),missingText))
                QMessageBox::critical(this,tr("Document was not opened"),missingText);
            const auto missing=QDir::cleanPath(QFileInfo(path).absoluteFilePath());
            auto paths=recentSessions(settings);bool removed=false;
            for(int i=paths.size()-1;i>=0;--i)
                if(!paths[i].compare(missing,Qt::CaseInsensitive)){paths.removeAt(i);removed=true;}
            if(removed){
                if(paths.isEmpty())settings.remove("recent");
                else settings.setValue("recent",paths);
            }
            return;
        }
        SessionFile::Loaded input;
        QString map;auto err=SessionFile::prepareSource(path,input,map);
        if(!err.isEmpty()){
            editorWarning("session",tr("Open '%1': %2").arg(path,err));
            // loaddocument_a0dd0.cpp:97-102: a failed read is a critical box naming
            // the file. The parser detail follows as the informative text.
            const QString readText=tr("Document was not opened because there was an error reading the file \n\n%1").arg(QDir::toNativeSeparators(path));
            if(!silentDialog(tr("Document was not opened"),readText+"\n\n"+err)){
                QMessageBox box(QMessageBox::Critical,tr("Document was not opened"),readText,QMessageBox::Ok,this);
                box.setInformativeText(err);box.exec();
            }
            return;
        }
        if(!SessionRecovery::opening.marker.isEmpty() && input.hash!=SessionRecovery::opening.hash){
            const QString changedText=tr("The recovery copy has changed. Inspect it under File > Open Autosave.");
            if(!silentDialog(tr("Load Autosave"),changedText))QMessageBox::warning(this,tr("Load Autosave"),changedText);
            return;
        }
        if(SessionRecovery::snapshot(path)){
            auto hash=QFileInfo(path).completeBaseName().section("__",-1).toLatin1().toLower();
            if(hash.size()==40 && QByteArray::fromHex(hash).toHex()==hash && input.hash!=hash &&
               (silentDialog(tr("Autosave Changed"),tr("The file differs from the saved copy; it was not opened.")) ||
                QMessageBox::warning(this,tr("Autosave Changed"),
                    tr("The file differs from the saved copy. It may have been edited or damaged.\n\nOpen it anyway?"),
                    QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes))return;
        }
        if(!input.converted)input=SessionFile::Loaded();
        if(!SessionMaps::valid(map) &&
           (silentDialog(tr("Open session"),tr("The map %1 is unavailable.").arg(map.isEmpty()?tr("(none)"):map)) || !chooseMap(map)))return;
        path=QFileInfo(path).absoluteFilePath();
        QByteArray encoded=path.toLocal8Bit();
        if(encoded.size()>=MAX_PATH || QString::fromLocal8Bit(encoded)!=path){
            const QString pathText=tr("This path cannot be represented by the engine. Choose a shorter local path.");
            if(!silentDialog(tr("Open session"),pathText))QMessageBox::warning(this,tr("Open session"),pathText);
            return;
        }
        if(!silentCanLeave()){
            // loaddocument_a0dd0.cpp:59: CloseDocument_9db60 failed or was cancelled.
            const QString closeText=tr("The existing document could not be closed.");
            if(!silentDialog(tr("Document was not opened"),closeText))
                QMessageBox::critical(this,tr("Document was not opened"),closeText);
            return;
        }
        SessionFile::prepared=std::move(input);
        nextFile=encoded;nextMap=map.toLocal8Bit();openRequested=true;
    }
    void openSessionImpl(){
        pause();
        openFile(openDocumentPicker(this,settings,tr("Open Document"),s.file));
    }
    void openRecentImpl(){
        QAction *a=qobject_cast<QAction*>(sender());if(a)openFile(a->data().toString());
    }
    // Retail File > New opens the NewSessionWizard
    // (src/tools/ifm/dialogs/cqsfmnewwizarddialog/ctor.cpp): a header banner, a New
    // Session group with name, directory and framerate, and Create/Cancel on a lower
    // bar. The x64 build keeps the map and camera1 picks as an extra row and holds
    // the new session duration at the 60 second default.
    static QString stripSessionDigits(const QString &text){
        QString base=text;
        while(!base.isEmpty() && base.at(base.size()-1).isDigit())base.chop(1);
        return base;
    }
    static QString uniqueSessionName(const QString &directory,const QString &name){
        QString base=stripSessionDigits(name),result=base;
        int n=1,tries=0;
        while(QFile::exists(QDir(directory).absoluteFilePath(result+".dmx"))){
            result=base+QString::number(n++);
            if(++tries>100)break;
        }
        return result;
    }
    void newSessionImpl(bool blankStage=false,bool startup=false){
        pause();
        const QString blank="black_void";
        if(blankStage && !SessionMaps::valid(blank)){
            QMessageBox::warning(this,tr("New Blank Stage"),SessionMaps::details(blank));return;
        }
        QDialog dialog(this);
        dialog.setObjectName("NewSessionWizard");
        // cqsfmnewwizarddialog/ctor.cpp:44 blanks the title for both forms; the
        // banner names the dialog. The x64 blank-stage variant keeps its title.
        const QString caption=blankStage?tr("New Blank Stage"):tr("New Session");
        dialog.setWindowTitle(blankStage?caption:QStringLiteral(" "));
        dialog.setFixedSize(800,startup?430:276);
        QLabel header(&dialog);
        header.setGeometry(0,0,800,75);
        header.setPixmap(QPixmap("tools:images/sfm/sfm_wizardheader.png"));
        QGroupBox group(tr(" New Session "),&dialog);
        // Retail places the group at header.bottom()+20 = 94.
        group.setGeometry(6,94,788,135);
        QLabel nameLabel("Name:",&group);
        nameLabel.setGeometry(10,20,60,23);
        // LoadDirectory_104e20 defaults to GetElementsDirectory_6996c0 (the active mod).
        const QString elements=sessionsDirectory();
        const QString optDir=OptionsStore::open().value("Editor/DefaultSessionDir").toString().trimmed();
        QString directoryDefault=!optDir.isEmpty()?optDir:settings.value("NewSessionWizard/Directory",elements).toString();
        if(directoryDefault.trimmed().isEmpty())directoryDefault=elements;
        QLineEdit name(&group);
        name.setGeometry(70,20,220,23);
        // LoadName_104f10 falls back to "session" when the saved name is empty
        // (a wizard closed with a blank name persists "").
        QString savedName=settings.value("NewSessionWizard/Name","session").toString();
        if(savedName.isEmpty())savedName="session";
        name.setText(blankStage?"blank_stage":uniqueSessionName(directoryDefault,savedName));
        QLabel directoryLabel("Directory:",&group);
        directoryLabel.setGeometry(10,48,60,23);
        QLineEdit directory(&group);
        directory.setGeometry(70,48,620,23);
        directory.setText(directoryDefault);
        QLabel rateLabel("Framerate:",&group);
        rateLabel.setGeometry(10,76,60,23);
        QComboBox rate(&group);
        rate.setGeometry(70,76,100,23);
        rate.addItems(QStringList()<<"23.976"<<"29.97"<<"59.94");
        rate.insertSeparator(3);
        rate.addItems(QStringList()<<"3"<<"6"<<"12"<<"24"<<"48"<<"72");
        rate.insertSeparator(10);
        rate.addItems(QStringList()<<"15"<<"25"<<"30"<<"60");
        rate.setMaxVisibleItems(15);
        const QString optRate=OptionsStore::open().value("Editor/DefaultFrameRate").toString();
        int savedRate=rate.findText(!optRate.isEmpty()?optRate:settings.value("NewSessionWizard/FrameRate","24").toString());
        rate.setCurrentIndex(savedRate>=0?savedRate:7);
        QLabel mapLabel("Map:",&group);
        mapLabel.setGeometry(10,104,60,23);
        QComboBox map(&group);
        map.setEditable(true);
        map.setGeometry(70,104,220,23);
        if(blankStage || !s.map.isEmpty())map.addItem(blankStage?blank:s.map);
        foreach(QString label,SessionMaps::mounted())
            if(map.findText(label)<0)map.addItem(label);
        if(!blankStage && s.map.isEmpty()){
            for(const auto &level:QStringList{blank,"stage","afd_warehouse"}){
                int index=map.findText(level);
                if(index>=0){map.setCurrentIndex(index);break;}
            }
        }
        QCheckBox camera(tr("Use the current viewport as camera1"),&group);
        camera.setGeometry(300,104,240,23);
        camera.setChecked(!blankStage && (viewport && viewport->available()));
        camera.setEnabled((viewport && viewport->available()));
        QPushButton *browse=new QPushButton("Browse...",&group);
        browse->setGeometry(group.width()-86,48,80,23);
        connect(browse,&QPushButton::clicked,&dialog,[&]{
            // newwizard.cpp OnBrowseDirectory: the tabbed non-native dialog in
            // DirectoryOnly mode, state kept under the wizard's object name.
            const QString start=directory.text().trimmed().isEmpty()?elements:QDir::cleanPath(directory.text().trimmed());
            QString chosen=editorFilePicker(&dialog,settings,tr("Open Directory"),start,false,dialog.objectName(),
                tr("DMX (*.dmx);;All Files (*.*)"),QString(),false,true,true);
            if(!chosen.isEmpty())directory.setText(QDir::cleanPath(chosen));
        });
        QWidget bar(&dialog);
        bar.setGeometry(0,238,800,38);
        QPushButton *create=new QPushButton("Create",&bar);
        create->setGeometry(628,10,80,23);
        create->setAutoDefault(true);
        create->setDefault(true);
        QPushButton *cancel=new QPushButton("Cancel",&bar);
        cancel->setGeometry(714,10,80,23);
        connect(cancel,&QPushButton::clicked,&dialog,&QDialog::reject);
        QString openInstead;
        if(startup){
#include "startup_choices.inl"
        }
        auto check=[&]{
            create->setEnabled(!name.text().trimmed().isEmpty() && !directory.text().trimmed().isEmpty() &&
                !QFile::exists(QDir(directory.text().trimmed()).absoluteFilePath(name.text().trimmed()+".dmx")));
        };
        connect(&name,&QLineEdit::textChanged,&dialog,[&]{check();});
        connect(&directory,&QLineEdit::textChanged,&dialog,[&]{check();});
        check();
        // ctor.cpp:193-201 functor actions load saved overrides by id.
        QShortcut shortcut(savedShortcut(settings,"CreateSessionInWizard",QString(),QKeySequence("Ctrl+1"),true),&dialog);
        shortcut.setObjectName("CreateSessionInWizard");
        connect(&shortcut,&QShortcut::activated,create,&QPushButton::click);
        connect(create,&QPushButton::clicked,&dialog,[&]{
            check();
            if(!create->isEnabled())return;
            QString level=map.currentText().trimmed();
            if(level.isEmpty() || !SessionMaps::valid(level)){
                QMessageBox::warning(&dialog,caption,SessionMaps::details(level));return;
            }
            dialog.accept();
        });
        int result=dialog.exec();
        // The retail wizard persists its fields on close, cancelled or not.
        settings.setValue("NewSessionWizard/Name",name.text().trimmed());
        settings.setValue("NewSessionWizard/Directory",directory.text().trimmed());
        settings.setValue("NewSessionWizard/FrameRate",rate.currentText());
        settings.sync();
        if(!openInstead.isEmpty()){openFile(openInstead);return;}
        if(result!=QDialog::Accepted)return;
        QString title=name.text().trimmed(),level=map.currentText().trimmed(),dir=directory.text().trimmed();
        float fps=rate.currentText().toFloat();
        if(fps==23.976)fps=23.976023f;
        else if(fps==29.97)fps=29.970028f;
        else if(fps==59.94)fps=59.940056f;
        if(!canLeave()){
            // newwizard.cpp OnCreate: CloseDocument_9db60 failed or was cancelled.
            QMessageBox::critical(this,tr("Document was not created"),tr("The existing document could not be closed."));
            return;
        }
        QString dest=QDir(dir).absoluteFilePath(title+".dmx");
        CameraPose cam={-140,0,38,0,0,0,65,140};
        if(level==blank || sourceGames().contains(level.section('/',0,0).toLower()))QtMapView(level.toLocal8Bit(),cam);
        if(level=="afd_warehouse")cam={302,348,165,5,-168,0,65,180};
        if(viewport && level==s.map && camera.isChecked())cam=viewport->currentPose();
        QString err=SessionFile::writeNew(dest,SessionFile::build(title,level,fps,60,cam));
        if(!err.isEmpty()){QMessageBox::warning(this,caption,err);return;}
        openFile(dest);
    }
    static QStringList recentSessions(QSettings &prefs){
        QStringList paths;
        QSet<QString> seen;
        for(const auto &value:prefs.value("recent").toStringList()){
            if(value.trimmed().isEmpty())continue;
            auto path=QDir::cleanPath(QFileInfo(value).absoluteFilePath());
            const auto key=path.toCaseFolded();
            if(seen.contains(key))continue;
            seen.insert(key);paths.append(path);
            if(paths.size()==20)break;
        }
        return paths;
    }
    // persistentClear: the Editor's bindable ClearRecentDocuments action
    // (createmenus_aa9f0.cpp), re-added each rebuild like m_pClearRecentAction.
    static void fillRecentMenu(QMenu *menu,QSettings &prefs,std::function<void(QString)> open,QAction *persistentClear=nullptr){
        if(!menu)return;
        menu->clear();
        const auto paths=recentSessions(prefs);
        if(paths.isEmpty()){
            menu->addAction(QObject::tr("No recent documents"))->setEnabled(false);
            return;
        }
        for(const auto &path:paths){
            const auto display=QDir::toNativeSeparators(path);
            auto action=menu->addAction(QString(display).replace("&","&&"));
            action->setData(path);action->setToolTip(display);
            // onabouttoshowrecentfilesmenu.cpp:40-47 lists every entry enabled; opening
            // a missing one reports it and drops it, so rebuild after the signal returns.
            QObject::connect(action,&QAction::triggered,menu,[menu,&prefs,open,path,persistentClear]{
                const bool missing=!QFileInfo(path).isFile();
                if(open)open(path);
                if(missing)QTimer::singleShot(0,menu,[menu,&prefs,open,persistentClear]{fillRecentMenu(menu,prefs,open,persistentClear);});
            });
        }
        menu->addSeparator();
        if(persistentClear){menu->addAction(persistentClear);return;}
        auto clear=menu->addAction(QObject::tr("Clear Recent"));
        QObject::connect(clear,&QAction::triggered,menu,[menu,&prefs,open]{
            prefs.remove("recent");
            // The triggering QAction belongs to this menu. Rebuild after its
            // signal returns so clearing cannot delete the active sender.
            QTimer::singleShot(0,menu,[menu,&prefs,open]{fillRecentMenu(menu,prefs,open);});
        });
    }
