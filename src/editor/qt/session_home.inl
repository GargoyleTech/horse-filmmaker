// File > Close retains the outer frame and the loaded engine level.
// No document actions, preview clocks or film handles survive on this page.
class SessionHome final : public QMainWindow {
    QSettings settings{"../qt-layout.ini",QSettings::IniFormat};
    Viewport *viewport=nullptr;
    void pause(){}
    bool canLeave()const{return true;}
    // Script forceSilent hooks used by session_entry.inl (Editor only).
    bool silentDialog(const QString &,const QString &){return false;}
    bool silentCanLeave(){return canLeave();}
#include "session_entry.inl"
    QLabel *empty=nullptr;
    QMenu *recentMenu=nullptr;
    // Retail CQSFMNewWizardDialog (ctor.cpp) lists the SessionDocument history,
    // then the installed Meet the Heavy/Engineer/Soldier sessions, dropping
    // history rows that name one of those samples. Missing history rows stay
    // listed (as in the wizard) and offer Locate... like its Open Recent button.
    void populate(){
        recentList->clear();
        QStringList samples;
        for(auto key:{"heavy","engineer","soldier"}){
            auto path=stockContentRoot("tf_movies")+QString("/elements/sessions/mtt_%1/mtt_%1.dmx").arg(key);
            if(QFileInfo(path).isFile())samples<<QDir::cleanPath(QFileInfo(path).absoluteFilePath());
        }
        auto add=[this](const QString &path,const QString &name,bool sample){
            QFileInfo f(path);
            const auto display=QDir::toNativeSeparators(f.absolutePath());
            bool available=f.isFile();
            auto item=new QTreeWidgetItem(recentList,{name,display,
                sample?tr("Sample session"):available?f.lastModified().toString("yyyy-MM-dd  HH:mm"):tr("Missing")});
            item->setData(0,Qt::UserRole,path);
            item->setData(0,Qt::UserRole+1,sample);
            const auto tip=available?QDir::toNativeSeparators(path):
                tr("%1\nMissing. Activate to locate it.").arg(QDir::toNativeSeparators(path));
            for(int i=0;i<3;i++){
                item->setToolTip(i,tip);
                if(!available)item->setForeground(i,recentList->palette().brush(QPalette::Disabled,QPalette::Text));
            }
        };
        for(auto path:recentSessions(settings)){
            if(samples.contains(path,Qt::CaseInsensitive))continue;
            add(path,QFileInfo(path).completeBaseName(),false);
        }
        for(const auto &path:samples){
            auto who=QFileInfo(path).baseName().mid(4);
            who[0]=who[0].toUpper();
            add(path,tr("Meet the %1").arg(who),true);
        }
        empty->setVisible(!recentList->topLevelItemCount());
        recentList->setVisible(recentList->topLevelItemCount());
        if(recentList->topLevelItemCount() && !recentList->currentItem())
            recentList->setCurrentItem(recentList->topLevelItem(0));
    }
    // Rebuild both views of the history after it changes outside them, e.g. the
    // startup wizard's Remove from Recent Sessions or a failed open.
    void reloadRecent(){
        fillRecentMenu(recentMenu,settings,[this](QString path){openFile(path);});
        populate();
    }
    void activateRecent(QTreeWidgetItem *item){
        if(!item)return;
        const auto path=item->data(0,Qt::UserRole).toString();
        if(QFileInfo(path).isFile()){openFile(path);return;}
        const QFileInfo missing(path);
        const auto located=sessionPicker(this,settings,tr("Locate %1").arg(missing.fileName()),
            missing.dir().exists()?missing.absolutePath():settings.value("SessionFolder").toString(),false,"SessionDocument",true);
        if(!located.isEmpty())openFile(located);
        // The item may be the sender of itemActivated: rebuild after it returns.
        if(!openRequested)QTimer::singleShot(0,this,[this]{if(!openRequested)reloadRecent();});
    }
    void removeRecent(const QString &path){
        auto paths=recentSessions(settings);
        for(int i=paths.size()-1;i>=0;--i)
            if(!paths[i].compare(path,Qt::CaseInsensitive))paths.removeAt(i);
        if(paths.isEmpty())settings.remove("recent");
        else settings.setValue("recent",paths);
        reloadRecent();
    }
    void recentContextMenu(const QPoint &pos){
        auto item=recentList->itemAt(pos);
        if(!item)return;
        const auto path=item->data(0,Qt::UserRole).toString();
        const bool sample=item->data(0,Qt::UserRole+1).toBool();
        QMenu menu(recentList);
        menu.addAction(QFileInfo(path).isFile()?tr("Open"):tr("Locate..."),this,[this,item]{activateRecent(item);});
        if(!sample){
            menu.addSeparator();
            menu.addAction(tr("Remove from Recent Sessions"),this,[this,path]{
                QTimer::singleShot(0,this,[this,path]{removeRecent(path);});
            });
        }
        menu.exec(recentList->viewport()->mapToGlobal(pos));
    }
    static QString dropped(const QMimeData *data){
        auto urls=data->urls();
        if(urls.size()!=1)return {};
        auto path=urls.first().toLocalFile();
        return path.endsWith(".dmx",Qt::CaseInsensitive)?path:QString();
    }
    void dragEnterEvent(QDragEnterEvent *e)override{
        if(!dropped(e->mimeData()).isEmpty())e->acceptProposedAction();
    }
    void dropEvent(QDropEvent *e)override{
        auto path=dropped(e->mimeData());
        if(!path.isEmpty()){e->acceptProposedAction();openFile(path);}
    }
    void closeEvent(QCloseEvent *e)override{
        if(optionsWindow && !optionsWindow->confirmClose()){e->ignore();return;}
        if(scripts && !scripts->confirmClose()){e->ignore();return;}
        saveEditorGeometry(editorFrame,settings);closed=true;e->accept();
    }
    // ontoolactivate.cpp:198 activates the main window before the startup
    // wizard, so PopulateMenuBar_ae9e0 (mainwindow.cpp:22-35) menus stay usable
    // without a document. Document commands are disabled, or show the retail
    // "No Document available" box where CQSFMController does (sfm_controller_r1e.cpp).
    void noDocument(const QString &text){
        QMessageBox::critical(this,tr("No Document available"),text);
    }
    static QAction *documentOnly(QMenu *menu,const QString &label,const char *id,const QKeySequence &key=QKeySequence()){
        auto action=menu->addAction(label);
        action->setObjectName(id);action->setShortcut(key);action->setEnabled(false);
        action->setStatusTip(tr("Open or create a session to use this command."));
        return action;
    }
    void showConsole(){
        if(!console){
            console=new ConsolePanel;
            console->setParent(this,Qt::Window);
            console->setWindowTitle(tr("Console"));
            // The menu action is a window shortcut; the Console window needs it
            // too so a backquote there can toggle it closed again.
            if(auto action=findChild<QAction*>(QStringLiteral("ShowConsole")))console->addAction(action);
            if(!console->restoreGeometry(settings.value("SessionHome/consoleGeometry").toByteArray()))console->resize(760,420);
        }else if(takeConsoleBackquote() && console->backquoteActive(nullptr)){console->restoreFromBackquote(nullptr);return;}
        takeConsoleBackquote();console->noteShow(nullptr);
        console->show();console->raise();console->activateWindow();console->input->setFocus();
    }
    // The Script Editor buffers outlive documents (editor.cpp ScriptPage). With
    // no document it opens as its own window; the next session's Scripts tab
    // adopts it again. Running a script still needs an open session
    // (runEditorScript returns early without one), so say so up front.
    void showScriptEditor(){
        auto panel=scriptPanel();
        if(!::window && !panel->isVisible())panel->appendError(tr("Open or create a session to run scripts.\n"));
        if(!panel->isWindow())panel->setParent(nullptr);
        panel->setWindowTitle(tr("Script Editor"));
        if(!panel->isVisible() && !panel->restoreGeometry(settings.value("SessionHome/scriptGeometry").toByteArray()))
            panel->resize(900,620);
        panel->show();panel->raise();panel->activateWindow();
    }
    // Edit > Cut/Copy/Paste/Delete reach the focused text field, as retail
    // OnAboutToShowEditMenu routes them through the focus widget. The items
    // stay enabled (mainwindow_edit_r14.cpp:11-44), so a read-only field or
    // another focus widget ignores them here.
    static void editFocus(int command){
        auto focus=QApplication::focusWidget();
        if(auto spin=qobject_cast<QAbstractSpinBox*>(focus))focus=spin->findChild<QLineEdit*>();
        if(auto combo=qobject_cast<QComboBox*>(focus))focus=combo->lineEdit();
        if(auto line=qobject_cast<QLineEdit*>(focus)){
            if(command==1){if(line->echoMode()==QLineEdit::Normal)line->copy();return;}
            if(line->isReadOnly())return;
            if(command==0){if(line->echoMode()==QLineEdit::Normal)line->cut();}
            else if(command==2)line->paste();else line->del();
        }else if(auto text=qobject_cast<QPlainTextEdit*>(focus)){
            if(command==1){text->copy();return;}
            if(text->isReadOnly())return;
            if(command==0)text->cut();else if(command==2)text->paste();
            else{auto cursor=text->textCursor();cursor.deleteChar();text->setTextCursor(cursor);}
        }else if(auto rich=qobject_cast<QTextEdit*>(focus)){
            if(command==1){rich->copy();return;}
            if(rich->isReadOnly())return;
            if(command==0)rich->cut();else if(command==2)rich->paste();
            else{auto cursor=rich->textCursor();cursor.deleteChar();rich->setTextCursor(cursor);}
        }
    }
    // r2x_b.cpp PlayUndoDenySound: tools/ifm/ifm_denyundo.wav at volume 0.5,
    // as Editor::playUndoDeny (edit_commands.inl). SFM_QT_SILENT mutes it.
    static void playUndoDeny(){
        static QByteArray riff;
        static bool loaded=false;
        if(!qgetenv("SFM_QT_SILENT").isEmpty())return;
        if(!loaded){
            loaded=true;
            char path[1024]={};
            Pcm deny;QString error;
            if(QtLooseSoundPath("tools/ifm/ifm_denyundo.wav",path,sizeof path)){
                QFile file(QString::fromLocal8Bit(path));
                if(file.size()<(16<<20) && file.open(QIODevice::ReadOnly)){
                    const auto bytes=file.readAll();
                    if(!decodeWave(deny,bytes.constData(),int(bytes.size()),error))deny=Pcm();
                }
            }
            if(deny.rate>0 && deny.channels>=1 && deny.channels<=2 && !deny.bytes.isEmpty()){
                QDataStream data(&riff,QIODevice::WriteOnly);data.setByteOrder(QDataStream::LittleEndian);
                data.writeRawData("RIFF",4);data<<quint32(36+deny.bytes.size());
                data.writeRawData("WAVEfmt ",8);data<<quint32(16)<<quint16(1)<<quint16(deny.channels);
                data<<quint32(deny.rate)<<quint32(deny.rate*deny.channels*2)<<quint16(deny.channels*2)<<quint16(16);
                data.writeRawData("data",4);data<<quint32(deny.bytes.size());data.writeRawData(deny.bytes.constData(),deny.bytes.size());
                if(data.status()!=QDataStream::Ok)riff.clear();
                else{
                    auto samples=reinterpret_cast<qint16*>(riff.data()+44);
                    for(qsizetype i=0;i<deny.bytes.size()/2;++i)samples[i]=qint16(samples[i]/2);
                }
            }
        }
        if(riff.isEmpty() || !PlaySoundW(reinterpret_cast<LPCWSTR>(riff.constData()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT))
            QApplication::beep();
    }
    void fillScripts(QMenu *menu){
        // buildscriptmenus_1600c0.cpp: scripts, Show in Explorer, Script Editor.
        // Discovery never executes Python; the commands need an open session.
        menu->clear();
        for(auto child:menu->findChildren<QMenu*>(QString(),Qt::FindDirectChildrenOnly))delete child;
        QStringList roots=scriptRoots;
        if(roots.isEmpty())for(const auto &base:{activeModDirectory(),QString("usermod"),QString("platform")}){
            const auto path=QDir::cleanPath(QDir(base).absoluteFilePath("scripts/sfm/mainmenu"));
            if(!roots.contains(path,Qt::CaseInsensitive))roots<<path;
        }
        QList<MainMenuScript> list;QSet<QString> seen;
        for(const auto &dir:roots)collectMainMenuScripts(dir,QString(),0,list,seen);
        std::stable_sort(list.begin(),list.end(),[](const MainMenuScript &a,const MainMenuScript &b){
            return a.rel.compare(b.rel,Qt::CaseInsensitive)<0;
        });
        // Submenus first, root files after them (buildscriptmenus_1600c0.cpp otherFiles).
        QHash<QString,QMenu*> menus;
        for(int pass=0;pass<2;++pass)for(const auto &script:list){
            const auto parts=script.rel.split('\\');
            if((parts.size()>1)!=(pass==0))continue;
            QMenu *target=menu;
            if(parts.size()>1){
                auto &sub=menus[parts.first().toLower()];
                if(!sub)sub=menu->addMenu(QString(parts.first()).replace("&","&&"));
                target=sub;
            }
            auto label=parts.last().chopped(3).replace('_',' ').replace("&","&&");
            if(!parts.last().compare("create_lights_contstrained.py",Qt::CaseInsensitive))label=tr("create lights constrained");
            auto action=target->addAction(label);
            action->setEnabled(false);
            action->setStatusTip(tr("Open or create a session to run %1.").arg(QDir::toNativeSeparators(script.path)));
        }
        menu->addSeparator();
        QStringList existing;
        for(const auto &dir:roots)if(QDir(dir).exists())existing<<dir;
        auto reveal=[](const QString &dir){revealScriptFolder(dir);};
        if(existing.size()==1){
            auto show=menu->addAction(tr("Show in Explorer"),this,[reveal,dir=existing.first()]{reveal(dir);});
            show->setObjectName("ShowScriptDirectoryInExplorer");
        }else{
            auto folders=menu->addMenu(tr("Show in Explorer"));
            for(const auto &dir:existing)folders->addAction(QDir::toNativeSeparators(dir),this,[reveal,dir]{reveal(dir);});
            folders->setEnabled(!folders->isEmpty());
        }
        menu->addAction(tr("Script Editor"),this,[this]{showScriptEditor();});
    }
    void buildMenus(QWidget *frame,QAction *&create,QAction *&open,QAction *&recovery){
        // File (mainwindow_file_r18.cpp order; x64 entries keep their editor places).
        auto file=menuBar()->addMenu(tr("&File"));
        // File, Edit (undo and clipboard) and Help come from SharedMenus, the same
        // definition the Editor uses. Here a command either reports that it needs a
        // document, runs (New, Open, Quit, clipboard) or stays disabled.
        migrateFileMenuBindings(settings);
        migrateMenuReorgBindings(settings);
        const QString importText=tr("You can not import settings without a document.");
        const QString exportText=tr("You can not export settings without a document.");
        QHash<QByteArray,QString> needsDocument;
        needsDocument["LoadMap"]=tr("You can not load a map without a document.");
        needsDocument["ImportRenderSettings"]=importText;needsDocument["ImportMovieSettings"]=importText;
        needsDocument["ExportRenderSettings"]=exportText;needsDocument["ExportMovieSettings"]=exportText;
        needsDocument["ExportMovie"]=tr("You can not export a movie without a document.");
        needsDocument["ExportPoster"]=tr("You can not export a poster without a document.");
        SharedMenus::Host host;
        host.window=this;
        host.command=[this,frame,needsDocument,&create,&open](QMenu *menu,const QString &caption,const char *id,const QKeySequence &key)->QAction*{
            const QByteArray name(id);
            auto action=menu->addAction(caption);
            action->setObjectName(id);action->setShortcut(key);
            auto run=[&](auto &&fn){connect(action,&QAction::triggered,this,fn);};
            if(name=="NewDocument"){create=action;run([this]{newSessionImpl();});}
            else if(name=="NewBlankStage")run([this]{newSessionImpl(true);});
            else if(name=="OpenDocument"){open=action;run([this]{openSessionImpl();});}
            else if(name=="QuitApplication")run([frame]{frame->close();});
            else if(name=="Cut")run([]{editFocus(0);});
            else if(name=="Copy")run([]{editFocus(1);});
            else if(name=="Paste")run([]{editFocus(2);});
            else if(name=="Delete")run([]{editFocus(3);});
            else if(name=="KeyboardShortcuts")run([this]{openOptions(0);});
            else if(name=="AboutQt")run([]{QApplication::aboutQt();});
            else if(name=="AboutSfm")run([this]{
                QString text="<table>";
                text.append("<tr><td>&nbsp;</td><td></td></tr>");
                text.append(QStringLiteral("<tr><td><b>Version:</b></td><td><b>%1 (%2)</b></td></tr>")
                    .arg(QLatin1String(SfmVersionString()),QLatin1String(SfmVersionChannel())));
                text+="</table>";
                text+="<p>Copyright by Valve Corporation. All rights reserved.";
                QMessageBox::about(this,tr("About Horse Filmmaker [Alpha]"),text);
            });
            else if(needsDocument.contains(name)){
                const QString text=needsDocument.value(name);
                run([this,text]{noDocument(text);});
            }
            else if(name=="ExportImage" || name=="ExportImageToClipboard")run([]{});
            else{
                // Retail greys these out without a document.
                action->setEnabled(false);
                action->setStatusTip(tr("Open or create a session to use this command."));
            }
            return action;
        };
        host.recent=[this](QMenu *menu){
            auto recent=recentMenu=menu->addMenu(tr("Recent"));
            fillRecentMenu(recent,settings,[this](QString path){openFile(path);});
            connect(recent,&QMenu::triggered,this,[this](QAction *a){
                // Clear Recent, or a missing entry openFile just dropped from history.
                if(!a->data().isValid() || !QFileInfo(a->data().toString()).isFile())
                    QTimer::singleShot(0,this,[this]{if(!openRequested && !closed)populate();});
            });
        };
        host.recovery=[this,&recovery](QMenu *menu){
            recovery=menu->addAction(tr("Open Autosave..."),this,[this]{
                openFile(browseAutosaves(this,SessionRecovery::folder()));
            });
        };
        host.fileBuilt=[this](QMenu *menu,QMenu *importMenu,QMenu *exportMenu){
            // createmenus_aa9f0.cpp:137-162: Movie (Ctrl+M), Poster, Image, Image to
            // Clipboard come first. mainwindow_filemenu_r20.cpp:59-62 greys them
            // only while the File menu is shown, so before that Ctrl+M reaches
            // OnExportMovie's "No Document available" box (sfm_controller_r4.cpp:44,70).
            // ExportViewportImage_a1af0 returns silently without a document.
            QList<QAction*> exportDoc;
            for(auto action:exportMenu->actions())
                if(const QByteArray name=action->objectName().toUtf8();name=="ExportMovie" || name=="ExportPoster" ||
                   name=="ExportImage" || name=="ExportImageToClipboard"){
                    action->setShortcutContext(Qt::ApplicationShortcut);
                    action->setStatusTip(tr("Open or create a session to use this command."));
                    exportDoc<<action;
                }
            connect(menu,&QMenu::aboutToShow,this,[exportDoc]{for(auto a:exportDoc)a->setEnabled(false);});
            connect(menu,&QMenu::aboutToHide,this,[this,exportDoc]{
                QTimer::singleShot(0,this,[exportDoc]{for(auto a:exportDoc)a->setEnabled(true);});
            });
            // registerBinding keys: an item with a default key (Movie, Image) keeps the
            // label path; an unassigned grouped item uses MenuBindings/<id>.
            for(auto sub:{importMenu,exportMenu})for(auto item:sub->actions())
                applySavedShortcut(settings,item,item->shortcut().isEmpty());
        };
        host.community=[this](QMenu *menu){WorkshopItems::install(menu,this,settings,[]{});};
        host.dlc=[this](QMenu *menu){WorkshopItems::installDlc(menu,this);};
        host.denyUndo=[](int){playUndoDeny();};
        SharedMenus::buildFile(host,file);
        // Edit (mainwindow_menus_r18.cpp:8-21): nothing to undo without a document.
        auto edit=menuBar()->addMenu(tr("&Edit"));
        SharedMenus::buildEdit(host,edit);
        // Windows (mainwindow_windows_r18.cpp:19-104): panels need a document;
        // Console and Script Editor do not.
        auto windows=menuBar()->addMenu(tr("&Windows"));
        documentOnly(windows,tr("Element Viewer"),"ShowElementViewer",QKeySequence(Qt::Key_F9));
        windows->addSeparator();
        documentOnly(windows,tr("Clip Editor"),"ShowTimeline",QKeySequence(Qt::Key_F2));
        documentOnly(windows,tr("Motion Editor"),"ShowMotionEditor",QKeySequence(Qt::Key_F3));
        documentOnly(windows,tr("Graph Editor"),"ShowGraphEditor",QKeySequence(Qt::Key_F4));
        documentOnly(windows,tr("Animation Set Editor"),"ShowAnimationSetEditor");
        windows->addSeparator();
        documentOnly(windows,tr("Primary Viewport"),"ShowPrimaryViewport");
        documentOnly(windows,tr("Secondary Viewport"),"ShowSecondaryViewport");
        windows->addSeparator();
        consoleBackquoteAction(windows->addAction(tr("Console"),this,[this]{showConsole();},QKeySequence(Qt::Key_QuoteLeft)))->setObjectName("ShowConsole");
        windows->addAction(tr("Script Editor"),this,[this]{showScriptEditor();})->setObjectName("ShowScriptEditor");
        windows->addSeparator();
        windows->addAction(tr("Options..."),this,[this]{openOptions(-1);})->setObjectName("ShowOptions");
        // Scripts (CreateMenu5_a8830): rebuilt on open.
        auto scriptsMenu=menuBar()->addMenu(tr("&Scripts"));
        connect(scriptsMenu,&QMenu::aboutToShow,this,[this,scriptsMenu]{fillScripts(scriptsMenu);});
        // Help (mainwindow_help_r18.cpp, createmenus_aa9f0.cpp). Links open only
        // when chosen.
        auto help=menuBar()->addMenu(tr("&Help"));
        host.helpExtras=nullptr;
        SharedMenus::buildHelp(host,help);
        // Rebound keys from the Keyboard Shortcuts page apply here too.
        for(auto menu:{file,edit,windows,help})for(auto action:menu->actions())applySavedShortcut(settings,action);
    }
public:
    ConsolePanel *console=nullptr;
    QPointer<OptionsPanel> optionsWindow;
    void openOptions(int tabIndex=-1){
        if(!optionsWindow){
            OptionsHostCallbacks cb;
            cb.layoutSettings=&settings;
            cb.hasSession=false;
            cb.showStatus=[this](const QString &msg){statusBar()->showMessage(msg,5000);};
            cb.onResetAllSettings=[this]{
                auto answer=QMessageBox::question(this,tr("Reset Settings"),
                    tr("Reset editor, Options, and Script Editor preferences? Defaults take effect after restarting SFM. Preference changes made before restarting will also be cleared."),
                    QMessageBox::Yes|QMessageBox::No,QMessageBox::No);
                if(answer!=QMessageBox::Yes)return;
                settings.clear();settings.sync();
                QSettings optSettings=OptionsStore::open();optSettings.clear();optSettings.sync();
                QSettings scriptSettings("../qt-scripts.ini",QSettings::IniFormat);scriptSettings.clear();scriptSettings.sync();
                OptionsStore::loadRuntimeFromDisk();
                resetSettingsPending=true;
                if(scripts)scripts->resetPreferences();
                statusBar()->showMessage(tr("Settings reset. Restart SFM to use defaults."),8000);
            };
            cb.beforeRestart=[this]{
                if(scripts && !scripts->confirmClose())return false;
                saveEditorGeometry(editorFrame,settings);
                settings.sync();
                return true;
            };
            cb.sessionInfo=[]{return qMakePair(QString(),0);};
            cb.onRunConsoleCommand=[this]{showConsole();};
            cb.onRefreshAfterApply=[]{setEngineWindowShown(!gOptions.autoHideEngine);};
            optionsWindow=new OptionsPanel(std::move(cb),this);
            optionsWindow->setWindowFlags(Qt::Window);
            optionsWindow->setAttribute(Qt::WA_DeleteOnClose);
            if(!optionsWindow->restoreGeometry(settings.value("SessionHome/optionsGeometry").toByteArray()))
                optionsWindow->resize(740,620);
            connect(optionsWindow,&QObject::destroyed,this,[this]{optionsWindow=nullptr;});
        }
        if(tabIndex>=0)optionsWindow->openTab(tabIndex);
        else optionsWindow->refreshLiveIfClean();
        optionsWindow->show();optionsWindow->raise();optionsWindow->activateWindow();
    }
    ~SessionHome()override{
        if(optionsWindow){
            settings.setValue("SessionHome/optionsGeometry",optionsWindow->saveGeometry());
            optionsWindow->hide();
        }
        if(WorkshopItems::uploadSettings==&settings)WorkshopItems::uploadSettings=nullptr;
        if(console)settings.setValue("SessionHome/consoleGeometry",console->saveGeometry());
        // A floating Script Editor hides with the page, as releaseSessionViews does.
        if(scripts && scripts->isWindow()){
            if(scripts->isVisible())settings.setValue("SessionHome/scriptGeometry",scripts->saveGeometry());
            scripts->hide();
        }
    }
    QTreeWidget *recentList=nullptr;
    QByteArray nextFile,nextMap;
    bool closed=false,openRequested=false;
    void startDocument(){
        SessionRecovery::opening=SessionRecovery::offer(this);
        if(!SessionRecovery::opening.marker.isEmpty()){
            openFile(SessionRecovery::opening.path);
            if(openRequested)return;
            SessionRecovery::opening={};
        }
        // ontoolactivate.cpp: CommandLine()->FindParm("-nostartwizard").
        bool noWizard=false;int count=0;
        if(auto argv=CommandLineToArgvW(GetCommandLineW(),&count)){
            for(int i=1;i<count && !noWizard;++i)
                noWizard=!QString::fromWCharArray(argv[i]).compare(QLatin1String("-nostartwizard"),Qt::CaseInsensitive);
            LocalFree(argv);
        }
        if(noWizard || gOptions.skipStartupWizard)return;
        newSessionImpl(false,true);
        // The wizard can remove history entries; this page was filled before it.
        if(!openRequested && !closed)reloadRecent();
    }
    explicit SessionHome(QWidget *frame):QMainWindow(frame){
        setWindowFlags(Qt::Widget);setObjectName("SessionHome");setAcceptDrops(true);
        setStatusBar(new EditorStatusBar(this));
        if(s.modPath.isEmpty())s.modPath=activeModDirectory();
        QAction *create=nullptr,*open=nullptr,*recovery=nullptr;
        buildMenus(frame,create,open,recovery);
        auto body=new QWidget;setCentralWidget(body);
        auto page=new QGridLayout(body);
        auto panel=new QWidget;
        panel->setMaximumSize(800,480);
        page->addWidget(panel,1,1);
        page->setRowStretch(0,1);page->setRowStretch(1,4);page->setRowStretch(2,2);
        page->setColumnStretch(0,1);page->setColumnStretch(1,8);page->setColumnStretch(2,1);
        auto layout=new QVBoxLayout(panel);layout->setContentsMargins(0,0,0,0);layout->setSpacing(12);
        auto banner=new QLabel;banner->setPixmap(QPixmap("tools:images/sfm/sfm_wizardheader.png"));
        banner->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);banner->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);
        layout->addWidget(banner);
        auto buttons=new QHBoxLayout;
        for(auto a:{create,open,recovery}){
            auto b=new QPushButton(a->text());b->setMinimumHeight(30);buttons->addWidget(b);
            connect(b,&QPushButton::clicked,a,&QAction::trigger);
        }
        layout->addLayout(buttons);
        auto title=new QLabel(tr("Recent Sessions"));auto f=title->font();f.setBold(true);f.setPixelSize(14);title->setFont(f);
        layout->addWidget(title);
        recentList=new QTreeWidget;recentList->setRootIsDecorated(false);
        recentList->setHeaderLabels({tr("Session"),tr("Folder"),tr("Last modified")});
        recentList->setAlternatingRowColors(true);recentList->setTextElideMode(Qt::ElideMiddle);
        recentList->header()->setStretchLastSection(false);
        recentList->header()->setSectionResizeMode(1,QHeaderView::Stretch);
        recentList->setColumnWidth(0,210);recentList->setColumnWidth(2,135);
        connect(recentList,&QTreeWidget::itemActivated,this,[this](QTreeWidgetItem *item,int){activateRecent(item);});
        recentList->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(recentList,&QTreeWidget::customContextMenuRequested,this,[this](const QPoint &pos){recentContextMenu(pos);});
        layout->addWidget(recentList,1);
        empty=new QLabel(tr("No recent documents"));empty->setAlignment(Qt::AlignCenter);layout->addWidget(empty,1);
        layout->addWidget(new QLabel(tr("Drop a DMX session here to open it.")));
        populate();
    }
};
static SessionHome *sessionHome=nullptr;
