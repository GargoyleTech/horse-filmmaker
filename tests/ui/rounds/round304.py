import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage304=0;
    static QString id304;
    static int depth304=0;
    auto path304=qEnvironmentVariable("SFM_TEST304");
    if(!path304.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path304+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe304(stage304,report))return false;
        ++stage304;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host304.lib")
 assert src.count('    window->tick();')==1
 assert src.count('    friend bool QtPump(EditorRequest &);')==1
 Path('round304.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe304(int stage,std::function<void(QString)> report){
        // Round 304: live checks of the rounds 301-302 UI chrome. File has no
        // Perforce menu (removed in 64-final). File > Export and
        // Ctrl+M, the Graph Editor outliner column (graph_outliner.inl
        // placeGraphOutliner), the viewport right press (viewport.h mousePressEvent),
        // Windows-menu panel opening, the Layout 1..10 binding names, Reset Layouts
        // without a prompt, the empty Script Editor Submit and the console line
        // length. qt-layout.ini, qt-scripts.ini and qt-script-workspace.ini are
        // backed up first and restored byte-identical at the end, together with the
        // active slot, editor mode, outliner visibility and window geometry/state.
        static int phase=0;static bool busy=false,finished=false;
        static QElapsedTimer clock;
        static QByteArray iniBytes0,scriptsBytes0,workspaceBytes0,geom0;
        static bool iniOk=false,scriptsHad=false,workspaceHad=false,max0=false,full0=false,wasMax0=false,outliner0=false;
        static int active0=1,mode0=0;
        static QRect rect0;
        if(busy)return true;
        if(finished)return false;
        const QString logPath=qEnvironmentVariable("SFM_TEST304");
        const QString iniPath=HdrExport::settingsPath();
        const QString scriptsPath=QFileInfo("../qt-scripts.ini").absoluteFilePath();
        const QString workspacePath=QFileInfo("../qt-script-workspace.ini").absoluteFilePath();
        auto late=[logPath](QString text){QFile log(logPath+"/report.log");if(log.open(QIODevice::Append))log.write((text+QChar(10)).toUtf8());};
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto oneLine=[](QString text){return text.replace(QChar(10),"|").replace(QChar(13),"");};
        auto dismiss=[&](const QString &where){
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup "+m->title());m->hide();}
            if(auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                QString text;if(auto box=qobject_cast<QMessageBox*>(dlg))text=box->text();
                report("MODAL "+where+": dialog "+dlg->windowTitle()+" "+text);dlg->reject();
            }
            if(auto w=QApplication::activeModalWidget())if(!qobject_cast<QDialog*>(w)){report("MODAL "+where+": widget "+w->windowTitle());w->close();}
        };
        // Arm before a synchronous call: records the first modal dialog or popup
        // menu shown inside it, then rejects/hides it.
        struct Seen{bool found=false,stop=false,isBox=false,popup=false;int count=0;QString cls,title,text,first;};
        auto arm=[this,late](QString name)->std::shared_ptr<Seen>{
            auto seen=std::make_shared<Seen>();
            auto tries=std::make_shared<int>(0);
            auto tick=std::make_shared<std::function<void()>>();
            // Every terminal path clears *tick to break the tick->closure->tick
            // cycle (the running closure is the timer's own copy).
            *tick=[=]{
                if(seen->stop){*tick=nullptr;return;}
                if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){
                    seen->found=seen->popup=true;seen->cls=QString::fromLatin1(m->metaObject()->className());seen->title=m->title();
                    seen->count=m->actions().size();
                    for(auto a:m->actions())if(!a->isSeparator() && a->isVisible()){seen->first=a->text();break;}
                    seen->stop=true;*tick=nullptr;m->hide();return;
                }
                if(auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                    seen->found=true;seen->cls=QString::fromLatin1(dlg->metaObject()->className());seen->title=dlg->windowTitle();
                    if(auto box=qobject_cast<QMessageBox*>(dlg)){seen->isBox=true;seen->text=box->text();}
                    seen->stop=true;*tick=nullptr;dlg->reject();return;
                }
                if(++*tries<100)QTimer::singleShot(50,this,*tick);
                else{*tick=nullptr;late("INFO "+name+": guard expired with nothing shown");}
            };
            QTimer::singleShot(50,this,*tick);
            return seen;
        };
        auto waited=[&](int ms)->bool{
            if(!clock.isValid())clock.start();
            if(clock.elapsed()<ms)return false;
            clock.invalidate();return true;
        };
        auto readFile=[](const QString &path){QFile f(path);return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray();};
        auto writeFile=[](const QString &path,const QByteArray &bytes)->bool{
            QFile f(path);
            if(!f.open(QIODevice::WriteOnly|QIODevice::Truncate))return false;
            const bool ok=f.write(bytes)==bytes.size();f.close();return ok;
        };
        auto backupTo=[&](const QString &path,const QString &name,const QByteArray &bytes)->bool{
            const QString backup=logPath+"/"+name;
            QFile::remove(backup);
            if(!QFile::copy(path,backup))return false;
            return readFile(backup)==bytes;
        };
        // QProcess objects anywhere under the application or a top-level widget.
        auto runningProcesses=[]{
            int n=0;
            QList<QObject*> roots{qApp};
            for(auto w:QApplication::topLevelWidgets())roots<<w;
            for(auto r:roots)for(auto p:r->findChildren<QProcess*>())if(p->state()!=QProcess::NotRunning)++n;
            return n;
        };
        auto topMenu=[&](const QString &name)->QMenu*{
            for(auto a:menuBar()->actions())if(a->menu() && QString(a->text()).remove('&')==name)return a->menu();
            return nullptr;
        };
        auto subMenu=[](QMenu *m,const QString &name)->QMenu*{
            if(m)for(auto a:m->actions())if(a->menu() && QString(a->text()).remove('&')==name)return a->menu();
            return nullptr;
        };
        auto idsOf=[](QMenu *m){QStringList out;if(m)for(auto a:m->actions())out<<(a->isSeparator()?QString("|"):a->objectName());return out.join(",");};
        auto bindingOf=[&](QAction *a)->const ShortcutBinding*{
            for(const auto &b:bindings)if(b.action==a)return &b;
            return nullptr;
        };
        auto samePose=[](const CameraPose &a,const CameraPose &b){
            return a.x==b.x && a.y==b.y && a.z==b.z && a.pitch==b.pitch && a.yaw==b.yaw && a.roll==b.roll && a.fov==b.fov && a.focus==b.focus;
        };
        auto poseText=[](const CameraPose &p){
            return QString("(%1,%2,%3 p%4 y%5 r%6 fov%7 focus%8)").arg(p.x).arg(p.y).arg(p.z).arg(p.pitch).arg(p.yaw).arg(p.roll).arg(p.fov).arg(p.focus);
        };
        auto finish=[&]{
            finished=true;
            dismiss("end");
            report(QString("CHECK no_process_running_end: %1 running=%2").arg(verdict(runningProcesses()==0)).arg(runningProcesses()));
            report(QString("CHECK no_modal_left: %1").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget())));
            report("DONE");
            return false;
        };
        dismiss(QString("phase%1").arg(phase));

        // Phase 0: back up the three preference files and the window state.
        if(phase==0){
            pause();
            settings.sync();
            iniBytes0=readFile(iniPath);
            iniOk=!iniBytes0.isEmpty() && backupTo(iniPath,"qt-layout.ini.backup304",iniBytes0);
            scriptsHad=QFileInfo::exists(scriptsPath);scriptsBytes0=readFile(scriptsPath);
            workspaceHad=QFileInfo::exists(workspacePath);workspaceBytes0=readFile(workspacePath);
            bool scriptsOk=!scriptsHad || backupTo(scriptsPath,"qt-scripts.ini.backup304",scriptsBytes0);
            bool workspaceOk=!workspaceHad || backupTo(workspacePath,"qt-script-workspace.ini.backup304",workspaceBytes0);
            iniOk=iniOk && scriptsOk && workspaceOk;
            const QString py=QDir::cleanPath(QDir::fromNativeSeparators(qEnvironmentVariable("SFM_INI304")));
            const QString abs=QDir::cleanPath(QFileInfo(iniPath).absoluteFilePath());
            report(QString("CHECK ini_backup: %1 ini=%2 bytes=%3 samePathAsPython=%4 scripts=%5 (had %6, %7 bytes) workspace=%8 (had %9, %10 bytes)")
                .arg(verdict(iniOk)).arg(abs).arg(iniBytes0.size()).arg(int(!abs.compare(py,Qt::CaseInsensitive)))
                .arg(scriptsPath).arg(int(scriptsHad)).arg(scriptsBytes0.size()).arg(workspacePath).arg(int(workspaceHad)).arg(workspaceBytes0.size()));
            if(!iniOk)report("INFO no safe backup: the outliner toggle, Windows panel opening, Script Editor submit and Reset Layouts are skipped");
            active0=activeLayout;mode0=timeline->mode;outliner0=graphOutlinerVisible;
            geom0=editorFrame->saveGeometry();rect0=editorFrame->geometry();
            max0=editorFrame->isMaximized();full0=editorFrame->isFullScreen();wasMax0=editorFrame->wasMaximized;
            report(QString("INFO start activeLayout=%1 mode=%2 outliner=%3 frame=%4,%5 %6x%7 maximized=%8 fullscreen=%9 file='%10'")
                .arg(active0).arg(mode0).arg(int(outliner0)).arg(rect0.x()).arg(rect0.y()).arg(rect0.width()).arg(rect0.height())
                .arg(int(max0)).arg(int(full0)).arg(s.file));
            phase=1;return true;
        }

        // Phase 1: Perforce was removed from 64-final (practically unused outside
        // Valve); File must have no Perforce submenu or Perforce actions.
        if(phase==1){
            if(!waited(300))return true;
            auto file=topMenu("File");
            QStringList p4;
            if(file)for(auto a:file->actions()){
                if(a->text().contains("Perforce",Qt::CaseInsensitive) || a->objectName().startsWith("Perforce") || a->objectName()=="ToggleCheckForPerforce")p4<<a->text();
                if(auto m=a->menu())for(auto b:m->actions())if(b->objectName().startsWith("Perforce") || b->objectName()=="ToggleCheckForPerforce")p4<<b->objectName();
            }
            report(QString("CHECK p4_menu_absent: %1 file=%2 found=[%3]").arg(verdict(file && p4.isEmpty())).arg(int(file!=nullptr)).arg(p4.join(",")));
            phase=2;return true;
        }

        // Phase 2: File > Export and Ctrl+M with a document open.
        if(phase==2){
            if(!waited(300))return true;
            // File > Export and Ctrl+M with a document open.
            auto ex=subMenu(topMenu("File"),"Export");
            const QString wantExport="ExportMovie,ExportPoster,ExportImage,|,ExportImageToClipboard,|,ExportRenderSettings,ExportMovieSettings";
            const QString gotExport=idsOf(ex);
            QAction *movieAction=nullptr;
            if(ex)for(auto a:ex->actions())if(a->objectName()=="ExportMovie")movieAction=a;
            QStringList ctrlM;
            for(auto w:QApplication::topLevelWidgets())for(auto a:w->findChildren<QAction*>())
                if(a->shortcut()==QKeySequence("Ctrl+M") && a->isEnabled())ctrlM<<(a->objectName().isEmpty()?a->text():a->objectName());
            ctrlM.removeDuplicates();
            report(QString("CHECK export_menu_ctrl_m: %1 ids=[%2] movie enabled=%3 shortcut='%4' context=%5 enabledCtrlM=[%6] (expect retail order first, Movie enabled with Ctrl+M application-wide, unique)")
                .arg(verdict(ex && gotExport.startsWith(wantExport) && movieAction && movieAction->isEnabled() && movieAction->shortcut()==QKeySequence("Ctrl+M")
                    && movieAction->shortcutContext()==Qt::ApplicationShortcut && ctrlM==QStringList{"ExportMovie"}))
                .arg(gotExport).arg(int(movieAction && movieAction->isEnabled())).arg(movieAction?movieAction->shortcut().toString():QString())
                .arg(movieAction?int(movieAction->shortcutContext()):-1).arg(ctrlM.join(",")));

            // Console line edit: the QLineEdit default maximum, no 510-byte cap.
            if(console && console->input){
                const QString text0=console->input->text();
                const int cursor0=console->input->cursorPosition();
                const bool matches0=console->matches && console->matches->isVisible();
                console->input->setText(QString(600,QChar('x')));
                const int took=console->input->text().size();
                console->input->setText(text0);console->input->setCursorPosition(cursor0);
                if(console->matches && console->matches->isVisible()!=matches0)console->matches->setVisible(matches0);
                report(QString("CHECK console_line_length: %1 maxLength=%2 (expect 32767) accepted600=%3 historyMaxCount=%4 restored=%5")
                    .arg(verdict(console->input->maxLength()==32767 && took==600 && console->input->text()==text0))
                    .arg(console->input->maxLength()).arg(took).arg(console->history?console->history->maxCount():-1).arg(int(console->input->text()==text0)));
            }else report("CHECK console_line_length: FAIL no console input");

            // Windows > Layouts: "Layout N" binding paths and retail ids; slot names once
            // the Windows menu has been shown (OnAboutToShowWindowsMenu).
            QStringList bad,names;
            for(int i=1;i<=10;++i){
                auto a=layoutKeys[i-1];auto b=bindingOf(a);
                if(!a || !b){bad<<QString("%1:missing").arg(i);continue;}
                if(a->objectName()!=QString("ActivateLayout%1").arg(i) || b->path!="ActionBindings/"+tr("Desktop")+"/"+QString("Layout %1").arg(i)
                    || b->context!=tr("Desktop") || b->original!=QKeySequence(Qt::CTRL | (Qt::Key_F1+i-1)))
                    bad<<QString("%1:%2:%3:%4").arg(i).arg(a->objectName(),b->path,b->original.toString());
                names<<b->name;
            }
            report(QString("CHECK layout_bindings_registry: %1 names before Windows menu=[%2] mismatches=[%3] (expect paths ActionBindings/Desktop/Layout N, ids ActivateLayoutN, Ctrl+F1..F10)")
                .arg(verdict(bad.isEmpty())).arg(names.join("|")).arg(bad.join("; ")));
            if(auto windows=topMenu("Windows")){
                emit windows->aboutToShow();
                QStringList wrong,now;
                for(int i=1;i<=10;++i){
                    auto a=layoutKeys[i-1];auto b=bindingOf(a);
                    if(!a || !b)continue;
                    now<<b->name;
                    if(b->name!=numberedLayoutName(i) || a->text()!=b->name || b->path!="ActionBindings/"+tr("Desktop")+"/"+QString("Layout %1").arg(i))wrong<<QString::number(i);
                }
                emit windows->aboutToHide();
                report(QString("CHECK layout_names_after_windows_menu: %1 names=[%2] wrong=[%3] (expect slot names, paths unchanged)")
                    .arg(verdict(wrong.isEmpty() && now.size()==10)).arg(now.join("|")).arg(wrong.join(",")));
            }else report("CHECK layout_names_after_windows_menu: FAIL no Windows menu");
            phase=3;return true;
        }

        // Phase 3: a Windows-menu panel command makes its page current and visible.
        if(phase==3){
            if(!waited(300))return true;
            if(!iniOk){report("CHECK windows_panel_open: SKIP no ini backup");phase=4;return true;}
            const std::pair<const char*,int> panels[]={{"ShowElementViewer",PanelWorkspace::Elements},{"ShowAnimationSetEditor",PanelWorkspace::Sets},
                {"ShowHistory",PanelWorkspace::History},{"ShowPrimaryViewport",PanelWorkspace::Primary}};
            for(const auto &p:panels){
                auto a=findChild<QAction*>(p.first);
                auto g=workspace->groupOf(p.second);
                if(!a){report(QString("CHECK windows_open_%1: FAIL no action").arg(QString::fromLatin1(p.first)));continue;}
                if(!g || workspace->hiddenShell(g)){report(QString("CHECK windows_open_%1: SKIP the page is not docked in a shown window (opening would float a new window)").arg(QString::fromLatin1(p.first)));continue;}
                const int prev=g->current();
                a->trigger();
                auto page=workspace->pages.value(p.second);
                const bool ok=workspace->active(p.second) && g->current()==p.second && page && page->isVisible();
                report(QString("CHECK windows_open_%1: %2 active=%3 current=%4 (was %5) visible=%6")
                    .arg(QString::fromLatin1(p.first)).arg(verdict(ok)).arg(int(workspace->active(p.second))).arg(g->current()).arg(prev).arg(int(page && page->isVisible())));
                if(prev!=p.second && g->pages.contains(prev))g->focusTab(prev);
            }
            phase=4;return true;
        }

        // Phase 4: Graph Editor with the outliner shown.
        if(phase==4){
            if(!waited(300))return true;
            if(!iniOk){report("CHECK graph_outliner_geometry: SKIP no ini backup");phase=7;return true;}
            if(timeline->mode!=2)restoreMode(2);
            if(!timeline->graphOutlinerShown())timeline->setGraphOutlinerShown(true);
            phase=5;return true;
        }
        if(phase==5){
            if(!waited(700))return true;
            auto t=timeline;
            const QRect g=t->geometry(),o=graphOutliner?graphOutliner->geometry():QRect();
            const int top=t->graphTop(),bottom=t->graphBottom();
            const int vg=int(Timestrip::valueGutter);
            if(!t->isVisible() || g.width()<300){
                report(QString("CHECK graph_outliner_geometry: SKIP timeline hidden or narrow (visible=%1 width=%2)").arg(int(t->isVisible())).arg(g.width()));
            }else{
                const bool geomOk=graphOutliner && graphOutliner->parentWidget()==t->parentWidget() && !graphOutliner->isHidden()
                    && o.width()==200 && o.x()==g.x() && o.y()==g.y()+top && o.height()==qMax(0,bottom-top);
                const bool insetOk=t->mode==2 && t->outlinerInset==200 && t->gutter==vg+200 && t->gut()==t->gutter;
                const bool rulerOk=t->rulerLeft(top-1)==vg && t->rulerLeft(bottom+1)==vg && t->rulerLeft((top+bottom)/2)==t->gutter
                    && t->timeRight()==t->width() && t->timeOrigin()>=o.right()-g.x()+1;
                report(QString("CHECK graph_outliner_geometry: %1 outliner=%2,%3 %4x%5 timeline=%6,%7 %8x%9 band=[%10,%11) sibling=%12 (expect x=timeline x, 200 wide, between the rulers)")
                    .arg(verdict(geomOk)).arg(o.x()).arg(o.y()).arg(o.width()).arg(o.height()).arg(g.x()).arg(g.y()).arg(g.width()).arg(g.height())
                    .arg(top).arg(bottom).arg(int(graphOutliner && graphOutliner->parentWidget()==t->parentWidget())));
                report(QString("CHECK graph_outliner_inset: %1 mode=%2 inset=%3 gutter=%4 gut=%5 (expect 200, %6)").arg(verdict(insetOk)).arg(t->mode)
                    .arg(t->outlinerInset).arg(t->gutter).arg(t->gut()).arg(vg+200));
                report(QString("CHECK graph_rulers_full_width: %1 upperLeft=%2 lowerLeft=%3 (expect %4) canvasLeft=%5 timeRight=%6 width=%7 timeOrigin=%8 outlinerRight=%9")
                    .arg(verdict(rulerOk)).arg(t->rulerLeft(top-1)).arg(t->rulerLeft(bottom+1)).arg(vg).arg(t->rulerLeft((top+bottom)/2))
                    .arg(t->timeRight()).arg(t->width()).arg(t->timeOrigin()).arg(o.right()-g.x()+1));
            }
            t->setGraphOutlinerShown(false);
            phase=6;return true;
        }
        if(phase==6){
            if(!waited(400))return true;
            auto t=timeline;
            const int vg=int(Timestrip::valueGutter);
            report(QString("CHECK graph_outliner_hidden_resets_inset: %1 shown=%2 inset=%3 gutter=%4 (expect 0, %5) outlinerHidden=%6 timeOrigin=%7 stored=%8")
                .arg(verdict(!graphOutlinerVisible && t->outlinerInset==0 && t->gutter==vg && (!graphOutliner || graphOutliner->isHidden()) && t->timeOrigin()<vg+200))
                .arg(int(t->graphOutlinerShown())).arg(t->outlinerInset).arg(t->gutter).arg(vg).arg(int(!graphOutliner || graphOutliner->isHidden()))
                .arg(t->timeOrigin()).arg(settings.value("GraphEditor/ShowOutliner").toString()));
            t->setGraphOutlinerShown(outliner0);
            if(graphOutlinerVisible!=outliner0)setGraphOutlinerShown(outliner0);
            restoreMode(mode0);
            report(QString("CHECK graph_outliner_restored: %1 shown=%2 (expect %3) mode=%4 (expect %5) inset=%6 (expect %7)")
                .arg(verdict(graphOutlinerVisible==outliner0 && t->graphOutlinerShown()==outliner0 && t->mode==mode0 && t->outlinerInset==(mode0==2 && outliner0?200:0)))
                .arg(int(graphOutlinerVisible)).arg(int(outliner0)).arg(t->mode).arg(mode0).arg(t->outlinerInset).arg(mode0==2 && outliner0?200:0));
            phase=7;return true;
        }

        // Phase 7: a right press opens the viewport menu on the press; a plain
        // right drag leaves the camera (and its focus distance) alone.
        if(phase==7){
            if(!waited(400))return true;
            // The Windows phase put the previous tab back; bring the Primary
            // Viewport forward once (and put that tab back after the check).
            static int vpTries=0,vpGroupPrev=-1;
            if(viewport && !viewport->isVisible() && vpTries==0){
                if(auto g=workspace->groupOf(PanelWorkspace::Primary))vpGroupPrev=g->current();
                if(auto a=findChild<QAction*>("ShowPrimaryViewport"))a->trigger();
                vpTries=1;return true;
            }
            if(!viewport || !viewport->isVisible() || !viewport->available()){
                report(QString("CHECK viewport_right_press_menu: SKIP viewport not shown or no camera (visible=%1)").arg(int(viewport && viewport->isVisible())));
                phase=8;return true;
            }
            pause();
            const CameraPose work0=workPose,scene0=scenePose;
            const QPoint at=viewport->rect().center();
            auto seen=arm("VIEWPORT");
            busy=true;
            QMouseEvent press(QEvent::MouseButtonPress,QPointF(at),QPointF(viewport->mapToGlobal(at)),Qt::RightButton,Qt::RightButton,Qt::NoModifier);
            QApplication::sendEvent(viewport,&press);
            const bool duringPress=seen->found && seen->popup;
            busy=false;seen->stop=true;
            bool asyncPopup=false;QString asyncFirst;
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){
                asyncPopup=true;for(auto a:m->actions())if(!a->isSeparator() && a->isVisible()){asyncFirst=a->text();break;}
                m->hide();
            }
            report(QString("CHECK viewport_right_press_menu: %1 menuDuringPress=%2 (actions=%3 first='%4') popupAfterPress=%5 '%6' modal=%7")
                .arg(verdict((duringPress || asyncPopup) && !(seen->found && !seen->popup)))
                .arg(int(duringPress)).arg(seen->count).arg(seen->first).arg(int(asyncPopup)).arg(asyncFirst).arg(int(seen->found && !seen->popup)));
            // A right drag with no modifier after the menu closed.
            QPoint p=at;
            for(int i=1;i<=4;++i){
                p=at+QPoint(15*i,10*i);
                QMouseEvent move(QEvent::MouseMove,QPointF(p),QPointF(viewport->mapToGlobal(p)),Qt::NoButton,Qt::RightButton,Qt::NoModifier);
                QApplication::sendEvent(viewport,&move);
            }
            QMouseEvent release(QEvent::MouseButtonRelease,QPointF(p),QPointF(viewport->mapToGlobal(p)),Qt::RightButton,Qt::NoButton,Qt::NoModifier);
            QApplication::sendEvent(viewport,&release);
            bool strayPopup=false;
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){strayPopup=true;m->hide();}
            report(QString("CHECK viewport_right_drag_no_dolly: %1 work %2 -> %3 scene %4 -> %5 popupOnRelease=%6")
                .arg(verdict(samePose(work0,workPose) && samePose(scene0,scenePose) && !strayPopup))
                .arg(poseText(work0),poseText(workPose),poseText(scene0),poseText(scenePose)).arg(int(strayPopup)));
            if(vpGroupPrev>=0)if(auto g=workspace->groupOf(PanelWorkspace::Primary))if(g->pages.contains(vpGroupPrev))g->focusTab(vpGroupPrev);
            phase=8;return true;
        }

        // Phase 8: an empty Script Editor buffer still echoes and advances the run
        // counter (script_editor_r11.cpp OnExecuteCommand). Only a new empty tab
        // created here is ever submitted; the user's tabs are never run.
        if(phase==8){
            if(!waited(400))return true;
            if(!iniOk){report("CHECK script_empty_submit_echo: SKIP no preference backup");phase=9;return true;}
            if(!scripts || scriptRunning || movie || take || inGame || openRequested){
                report(QString("CHECK script_empty_submit_echo: SKIP script panel=%1 running=%2").arg(int(scripts!=nullptr)).arg(int(scriptRunning)));
                phase=9;return true;
            }
            QTabWidget *tabs=nullptr;
            for(auto t:scripts->findChildren<QTabWidget*>())if(t->count() && qobject_cast<CQPythonTextEdit*>(t->widget(0))){tabs=t;break;}
            auto out=scripts->findChild<CQPythonConsoleTextEdit*>();
            QAction *newTab=nullptr,*submitAction=nullptr,*closeAction=nullptr;
            for(auto a:scripts->actions()){
                if(a->text()=="New")newTab=a;
                else if(a->text()=="Submit selection or script")submitAction=a;
                else if(a->text()=="Close")closeAction=a;
            }
            if(!tabs || !out || !newTab || !submitAction || !closeAction){
                report(QString("CHECK script_empty_submit_echo: FAIL tabs=%1 output=%2 new=%3 submit=%4 close=%5")
                    .arg(int(tabs!=nullptr)).arg(int(out!=nullptr)).arg(int(newTab!=nullptr)).arg(int(submitAction!=nullptr)).arg(int(closeAction!=nullptr)));
                phase=9;return true;
            }
            const int index0=tabs->currentIndex(),count0=tabs->count();
            const bool echo0=scripts->echoEnabled();
            newTab->trigger();
            auto page=qobject_cast<CQPythonTextEdit*>(tabs->currentWidget());
            const bool fresh=tabs->count()==count0+1 && page && page->toPlainText().isEmpty() && !page->document()->isModified() && page->fileName.isEmpty();
            if(!fresh){
                report(QString("CHECK script_empty_submit_echo: FAIL New did not give an empty tab (count %1->%2); nothing submitted").arg(count0).arg(tabs->count()));
            }else{
                scripts->setEcho(true);
                auto runsIn=[](const QString &text){
                    QList<int> runs;
                    QRegularExpression rx("([0-9]+)> Running Script[.][.][.]");
                    auto it=rx.globalMatch(text);
                    while(it.hasNext())runs<<it.next().captured(1).toInt();
                    return runs;
                };
                const QString before=out->toPlainText();
                auto seen=arm("SCRIPT");
                busy=true;
                submitAction->trigger();
                submitAction->trigger();
                busy=false;seen->stop=true;
                const QString after=out->toPlainText();
                QList<int> runs=after.startsWith(before)?runsIn(after.mid(before.size())):runsIn(after).mid(qMax(0,runsIn(after).size()-2));
                const QString added=after.startsWith(before)?after.mid(before.size()):after.right(200);
                report(QString("CHECK script_empty_submit_echo: %1 runs=[%2] (expect two consecutive) modal=%3 '%4' still on new tab=%5 added='%6'")
                    .arg(verdict(runs.size()==2 && runs[1]==runs[0]+1 && !seen->found && tabs->currentWidget()==page))
                    .arg([&]{QStringList l;for(int r:runs)l<<QString::number(r);return l.join(",");}())
                    .arg(int(seen->found)).arg(seen->title).arg(int(tabs->currentWidget()==page)).arg(oneLine(added.left(300))));
                if(tabs->currentWidget()==page && !page->document()->isModified())closeAction->trigger();
            }
            if(tabs->count()>0)tabs->setCurrentIndex(qMin(index0,tabs->count()-1));
            scripts->setEcho(echo0);
            report(QString("CHECK script_tabs_restored: %1 count=%2 (expect %3) index=%4 (expect %5) echo=%6 (expect %7)")
                .arg(verdict(tabs->count()==count0 && tabs->currentIndex()==index0 && scripts->echoEnabled()==echo0))
                .arg(tabs->count()).arg(count0).arg(tabs->currentIndex()).arg(index0).arg(int(scripts->echoEnabled())).arg(int(echo0)));
            phase=9;return true;
        }

        // Phase 9: Reset Layouts runs with no confirmation (controller.cpp:113-121).
        if(phase==9){
            if(!waited(400))return true;
            if(!iniOk){report("CHECK reset_layouts_no_prompt: SKIP no ini backup");return finish();}
            auto reset=findChild<QAction*>("ResetLayouts",Qt::FindDirectChildrenOnly);
            auto seen=arm("RESET");
            busy=true;
            if(reset)reset->trigger();
            busy=false;seen->stop=true;
            settings.sync();
            QSettings ini(iniPath,QSettings::IniFormat);
            QStringList extra;
            for(const auto &k:ini.allKeys())
                if((k.startsWith("LayoutSlots/") && !k.startsWith("LayoutSlots/1/")) || (k.startsWith("LayoutSlotNames/") && k!="LayoutSlotNames/1"))extra<<k;
            report(QString("CHECK reset_layouts_no_prompt: %1 action=%2 modal=%3 class=%4 title='%5' text='%6' activeLayout=%7 ini ActiveLayout=%8 other slot keys=%9 (expect no prompt, slot 1, none)")
                .arg(verdict(reset && !seen->found && !QApplication::activeModalWidget() && activeLayout==1 && ini.value("ActiveLayout").toInt()==1 && extra.isEmpty()))
                .arg(reset?reset->objectName():QString("<none>")).arg(int(seen->found)).arg(seen->cls).arg(seen->title).arg(oneLine(seen->text))
                .arg(activeLayout).arg(ini.value("ActiveLayout").toString()).arg(extra.size()));
            phase=10;return true;
        }

        // Phase 10: restore the ini bytes, the active slot, mode and window state.
        if(phase==10){
            settings.sync();
            const bool w1=writeFile(iniPath,iniBytes0);settings.sync();
            activateNumberedLayout(active0);
            if(timeline->mode!=mode0)restoreMode(mode0);
            if(editorFrame->isFullScreen() && !full0)editorFrame->showNormal();
            if(editorFrame->isMaximized() && !max0 && !full0)editorFrame->showNormal();
            editorFrame->restoreGeometry(geom0);
            if(full0 && !editorFrame->isFullScreen())editorFrame->showFullScreen();
            else if(max0 && !editorFrame->isMaximized())editorFrame->showMaximized();
            editorFrame->wasMaximized=wasMax0;
            settings.sync();
            const bool w2=writeFile(iniPath,iniBytes0);settings.sync();
            report(QString("INFO restore: write1=%1 write2=%2 activeLayout=%3 mode=%4 ini ActiveLayout=%5").arg(int(w1)).arg(int(w2))
                .arg(activeLayout).arg(timeline->mode).arg(settings.value("ActiveLayout").toString()));
            phase=11;return true;
        }
        if(phase==11){
            if(!waited(1200))return true;
            if(iniOk){
                const QRect r=editorFrame->geometry();
                report(QString("CHECK window_restored: %1 activeLayout=%2 (expect %3) mode=%4 (expect %5) outliner=%6 (expect %7) frame=%8,%9 %10x%11 (expect %12,%13 %14x%15) maximized=%16 (expect %17) fullscreen=%18 (expect %19)")
                    .arg(verdict(activeLayout==active0 && timeline->mode==mode0 && graphOutlinerVisible==outliner0 && r==rect0 && editorFrame->isMaximized()==max0 && editorFrame->isFullScreen()==full0))
                    .arg(activeLayout).arg(active0).arg(timeline->mode).arg(mode0).arg(int(graphOutlinerVisible)).arg(int(outliner0))
                    .arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height()).arg(rect0.x()).arg(rect0.y()).arg(rect0.width()).arg(rect0.height())
                    .arg(int(editorFrame->isMaximized())).arg(int(max0)).arg(int(editorFrame->isFullScreen())).arg(int(full0)));
                settings.sync();
                QByteArray now=readFile(iniPath);
                const bool identical=now==iniBytes0;
                if(!identical){writeFile(iniPath,iniBytes0);settings.sync();now=readFile(iniPath);}
                report(QString("CHECK ini_restored_byte_identical: %1 bytes=%2 (expect %3) rewrittenAgain=%4")
                    .arg(verdict(now==iniBytes0)).arg(now.size()).arg(iniBytes0.size()).arg(int(!identical)));
                auto restoreFile=[&](const QString &path,bool had,const QByteArray &bytes,const char *name){
                    const bool same0=had?QFileInfo::exists(path) && readFile(path)==bytes:!QFileInfo::exists(path);
                    if(!same0){if(had)writeFile(path,bytes);else QFile::remove(path);}
                    const bool same=had?QFileInfo::exists(path) && readFile(path)==bytes:!QFileInfo::exists(path);
                    report(QString("CHECK %1_restored_byte_identical: %2 had=%3 bytes=%4 rewritten=%5").arg(QString::fromLatin1(name)).arg(verdict(same))
                        .arg(int(had)).arg(bytes.size()).arg(int(!same0)));
                };
                restoreFile(scriptsPath,scriptsHad,scriptsBytes0,"scripts_ini");
                restoreFile(workspacePath,workspaceHad,workspaceBytes0,"script_workspace_ini");
            }
            return finish();
        }
        return finish();
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round304.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host304.lib').replace('qt_shell.obj','round304.obj').replace('sfm_widgets.dll','round304.dll').replace('sfm_widgets.map','round304.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round304.cpp > round304-build.log 2>&1 && link @round304.rsp',shell=True,check=True)
# Session Home only exists while no document is open, so its File > Export block
# is checked against the source (session_home.inl) rather than live.
def static_session_home():
 # fe8aa61f: Session Home builds File > Export from the shared table
 # (shared_menus.inl exportItems) and gates the document-only items in host.fileBuilt.
 table=(editor/'shared_menus.inl').read_text(encoding='utf8')
 src=(editor/'session_home.inl').read_text(encoding='utf8')
 marks=['{"ExportMovie","Movie...","Ctrl+M"}','{"ExportPoster","Poster...",nullptr}','{"ExportImage","Image...","Ctrl+E"}',
  '{"ExportImageToClipboard","Image to Clipboard",nullptr}','{"ExportRenderSettings","Render Settings...",nullptr}',
  '{"ExportMovieSettings","Movie Settings...",nullptr}']
 at=[table.find(m) for m in marks]
 ordered=all(a>=0 for a in at) and at==sorted(at)
 gates=['host.fileBuilt=[this](QMenu *menu,QMenu *importMenu,QMenu *exportMenu){',
  'name=="ExportMovie" || name=="ExportPoster" ||','name=="ExportImage" || name=="ExportImageToClipboard"',
  'action->setShortcutContext(Qt::ApplicationShortcut);',
  'connect(menu,&QMenu::aboutToShow,this,[exportDoc]{for(auto a:exportDoc)a->setEnabled(false);});',
  'QTimer::singleShot(0,this,[exportDoc]{for(auto a:exportDoc)a->setEnabled(true);});',
  'needsDocument["ExportMovie"]=tr("You can not export a movie without a document.");']
 found=[g in src for g in gates]
 return 'CHECK static_session_home_export: %s order=%s gates=%s (source check: Session Home is not live while a document is open)'%(
  'PASS' if ordered and all(found) else 'FAIL',at,[int(f) for f in found])
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round304.dll',dest)
  return True
 stage.modules=probe
 out=d/('round304-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST304']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH304']=width
 os.environ['PY304']=sys.executable
 # The user's preferences: byte copies before launch, restored after the editor exits.
 prefs=[d.parent/'native'/n for n in ('qt-layout.ini','qt-scripts.ini','qt-script-workspace.ini')]
 kept={}
 for p in prefs:
  if p.is_file():
   shutil.copyfile(p,out/(p.name+'.prelaunch304'))
   kept[p]=(out/(p.name+'.prelaunch304')).read_bytes()
 os.environ['SFM_INI304']=str(prefs[0])
 fixture=Path(os.getenv('FRAME304',str(d/'round222-1797390542653996500/history.dmx')))
 os.environ['FRAME304']=str(fixture)
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','90']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round304.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  lines=[]
  for p in prefs:
   name=p.name.replace('-','_').replace('.','_')
   if p in kept:
    keep=kept[p]
    now=p.read_bytes() if p.is_file() else None
    if now!=keep:
     p.write_bytes(keep)
     lines.append('INFO python: %s changed after exit (%s -> %s bytes); prelaunch copy restored'%(p.name,len(keep),'missing' if now is None else len(now)))
    lines.append('CHECK %s: %s %s'%('ini_final_identical' if p==prefs[0] else name+'_final_identical','PASS' if p.read_bytes()==keep else 'FAIL',p))
   elif p==prefs[0]:lines.append('CHECK ini_final_identical: SKIP no qt-layout.ini before launch at %s'%p)
   elif p.is_file():
    p.unlink()
    lines.append('INFO python: %s was created by the run and removed'%p.name)
  try:lines.append(static_session_home())
  except Exception as e:lines.append('CHECK static_session_home_export: FAIL %r'%e)
  with (out/'report.log').open('a',encoding='utf8') as log:log.write(''.join(l+'\n' for l in lines))
  if (out/'report.log').exists():print((out/'report.log').read_text())
