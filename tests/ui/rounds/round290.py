import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage290=0;
    static QString id290;
    static int depth290=0;
    auto path290=qEnvironmentVariable("SFM_TEST290");
    if(!path290.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path290+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe290(stage290,report))return false;
        ++stage290;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host290.lib")
 assert src.count('    window->tick();')==1
 Path('round290.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe290(int stage,std::function<void(QString)> report){
        // Round 290: numbered layouts (editor.cpp activateNumberedLayout / loadStockLayout /
        // saveNumberedLayout / renameNumberedLayout) and Open Recent pruning (session_entry.inl openFile).
        // The user's qt-layout.ini is backed up first and restored byte-identical at the end,
        // together with the active slot, timeline mode and editor window geometry/state.
        static int phase=0;static bool busy=false;
        static QElapsedTimer clock;
        static QByteArray iniBytes0,geom0;
        static bool iniOk=false,max0=false,full0=false,wasMax0=false,hadRecent=false;
        static int active0=1,mode0=0,m0=0,m1=1,stockMode3=1;
        static QRect rect0;
        static QVariant recentRaw0;
        static QStringList recentNorm0;
        static QMap<QString,QVariant> snapMem,snapFile;
        static QString missing,name0;
        if(busy)return true;
        const QString logPath=qEnvironmentVariable("SFM_TEST290");
        const QString iniPath=HdrExport::settingsPath();
        auto late=[logPath](QString text){QFile log(logPath+"/report.log");if(log.open(QIODevice::Append))log.write((text+QChar(10)).toUtf8());};
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto dismiss=[&](const QString &where){
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup "+m->title());m->close();}
            if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                QString text;if(auto box=qobject_cast<QMessageBox*>(d))text=box->text();
                report("MODAL "+where+": dialog "+d->windowTitle()+" "+text);d->reject();
            }
            if(auto w=QApplication::activeModalWidget())if(!qobject_cast<QDialog*>(w)){report("MODAL "+where+": widget "+w->windowTitle());w->close();}
        };
        // Arm before a synchronous exec(): records the first modal, then rejects it.
        struct Seen{bool found=false,stop=false,isInput=false,isBox=false,helpHint=false;int icon=-1,inputMode=-1;QString cls,title,label,text,value;};
        auto arm=[this,late](QString name)->std::shared_ptr<Seen>{
            auto seen=std::make_shared<Seen>();
            auto tries=std::make_shared<int>(0);
            auto tick=std::make_shared<std::function<void()>>();
            *tick=[=]{
                if(seen->stop)return;
                if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){late("UNEXPECTED POPUP "+name+": "+m->title());m->close();}
                if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                    seen->found=true;seen->cls=QString::fromLatin1(d->metaObject()->className());seen->title=d->windowTitle();
                    seen->helpHint=d->windowFlags().testFlag(Qt::WindowContextHelpButtonHint);
                    if(auto in=qobject_cast<QInputDialog*>(d)){seen->isInput=true;seen->label=in->labelText();seen->value=in->textValue();seen->inputMode=int(in->inputMode());}
                    if(auto box=qobject_cast<QMessageBox*>(d)){seen->isBox=true;seen->text=box->text();seen->icon=int(box->icon());}
                    seen->stop=true;d->reject();return;
                }
                if(++*tries<100)QTimer::singleShot(50,this,*tick);
                else late("INFO "+name+": no modal seen by the guard");
            };
            QTimer::singleShot(50,this,*tick);
            return seen;
        };
        auto waited=[&](int ms)->bool{
            if(!clock.isValid())clock.start();
            if(clock.elapsed()<ms)return false;
            clock.invalidate();return true;
        };
        auto readIni=[&]{QFile f(iniPath);return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray();};
        auto writeIni=[&](const QByteArray &bytes)->bool{
            QFile f(iniPath);
            if(!f.open(QIODevice::WriteOnly|QIODevice::Truncate))return false;
            const bool ok=f.write(bytes)==bytes.size();f.close();return ok;
        };
        auto slotSnap=[&](QSettings &ini,int i){
            QMap<QString,QVariant> m;const QString p=numberedLayoutKey(i);
            for(const auto &k:ini.allKeys())if(k.startsWith(p))m.insert(k,ini.value(k));
            return m;
        };
        auto fileValue=[&](const QString &key)->QString{
            QSettings ini(iniPath,QSettings::IniFormat);
            return ini.contains(key)?ini.value(key).toString():QString("<absent>");
        };
        auto act=[&](const char *id){return findChild<QAction*>(id,Qt::FindDirectChildrenOnly);};
        auto switchTo=[&](int i){
            if(i>=1 && i<=9 && layoutKeys[i-1])layoutKeys[i-1]->trigger();
            else activateNumberedLayout(i);
        };
        auto stockFile=[&](int i){return stockContentRoot("platform")+QString("/tools/layouts/sfm/layout%1.ini").arg(i);};
        auto stockName=[&](int i)->QString{
            QSettings file(stockFile(i),QSettings::IniFormat);
            const QString name=file.value("Name").toString(),path=QString("Layouts_9/%1/").arg(i);
            const bool stock=file.value("Version").toInt()==1 && !name.isEmpty() && file.contains(path+"MainWindow/Splitters/size");
            return stock?name:QString();
        };
        auto finish=[&]{
            dismiss("end");
            report(QString("CHECK no_modal_left: %1").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget())));
            report("DONE");
            return false;
        };
        dismiss(QString("phase%1").arg(phase));

        // Phase 0: back up qt-layout.ini and the window state before touching anything.
        if(phase==0){
            pause();
            settings.sync();
            iniBytes0=readIni();
            const QString backup=logPath+"/qt-layout.ini.backup290";
            QFile::remove(backup);
            iniOk=!iniBytes0.isEmpty() && QFile::copy(iniPath,backup);
            {QFile b(backup);iniOk=iniOk && b.open(QIODevice::ReadOnly) && b.readAll()==iniBytes0;}
            const QString py=QDir::cleanPath(QDir::fromNativeSeparators(qEnvironmentVariable("SFM_INI290")));
            const QString abs=QDir::cleanPath(QFileInfo(iniPath).absoluteFilePath());
            report(QString("CHECK ini_backup: %1 ini=%2 bytes=%3 backup=%4 samePathAsPython=%5")
                .arg(verdict(iniOk)).arg(abs).arg(iniBytes0.size()).arg(backup).arg(int(!abs.compare(py,Qt::CaseInsensitive))));
            if(!iniOk){report("SKIP all layout checks: no safe backup of qt-layout.ini");return finish();}
            active0=activeLayout;mode0=timeline->mode;
            geom0=editorFrame->saveGeometry();rect0=editorFrame->geometry();
            max0=editorFrame->isMaximized();full0=editorFrame->isFullScreen();wasMax0=editorFrame->wasMaximized;
            hadRecent=settings.contains("recent");recentRaw0=settings.value("recent");recentNorm0=recentSessions(settings);
            report(QString("INFO start activeLayout=%1 (ini %2) mode=%3 frame=%4,%5 %6x%7 maximized=%8 fullscreen=%9 recent=%10 file='%11'")
                .arg(active0).arg(fileValue("ActiveLayout")).arg(mode0).arg(rect0.x()).arg(rect0.y()).arg(rect0.width()).arg(rect0.height())
                .arg(int(max0)).arg(int(full0)).arg(recentNorm0.size()).arg(s.file));
            for(int i=1;i<=3;++i)report(QString("INFO slot %1 name='%2' stock='%3' saved=%4").arg(i).arg(numberedLayoutName(i)).arg(stockName(i))
                .arg(int(settings.contains(numberedLayoutKey(i)+"MainWindow/Splitters/size"))));
            switchTo(1);
            phase=1;return true;
        }

        // Phase 1: Save Layout writes the per-slot window geometry keys.
        if(phase==1){
            if(!waited(800))return true;
            const QString p=numberedLayoutKey(1);
            for(auto k:{"WindowPercentageGeometry","MainWindow/isFullscreen","MainWindow/isMaximized"})settings.remove(p+k);
            settings.sync();
            const bool removed=fileValue(p+"WindowPercentageGeometry")=="<absent>";
            auto save=act("SaveCurrentLayout");
            if(save)save->trigger();else{saveNumberedLayout(activeLayout);settings.sync();}
            const bool full=editorFrame->isFullScreen(),maximized=full?editorFrame->wasMaximized:editorFrame->isMaximized();
            const QRect normal=full || maximized?editorFrame->normalGeometry():editorFrame->geometry();
            const QRect want=PanelWorkspace::percentageGeometry(normal);
            QSettings ini(iniPath,QSettings::IniFormat);
            const QRect got=ini.value(p+"WindowPercentageGeometry").toRect();
            const bool ok=removed && save && ini.contains(p+"WindowPercentageGeometry") && got==want
                && ini.contains(p+"MainWindow/isFullscreen") && ini.value(p+"MainWindow/isFullscreen").toBool()==full
                && ini.contains(p+"MainWindow/isMaximized") && ini.value(p+"MainWindow/isMaximized").toBool()==maximized
                && ini.contains(p+"MainWindow/Splitters/size") && ini.value(p+"mode").toInt()==timeline->mode && ini.value("ActiveLayout").toInt()==1;
            report(QString("CHECK C1_save_layout_geometry_keys: %1 action=%2 keysRemovedFirst=%3 WindowPercentageGeometry=%4,%5 %6x%7 (expect %8,%9 %10x%11) isFullscreen=%12 (expect %13) isMaximized=%14 (expect %15) splitters=%16 mode=%17 (expect %18) ActiveLayout=%19")
                .arg(verdict(ok)).arg(save?save->objectName():QString("<none>")).arg(int(removed))
                .arg(got.x()).arg(got.y()).arg(got.width()).arg(got.height()).arg(want.x()).arg(want.y()).arg(want.width()).arg(want.height())
                .arg(ini.value(p+"MainWindow/isFullscreen").toString()).arg(int(full)).arg(ini.value(p+"MainWindow/isMaximized").toString()).arg(int(maximized))
                .arg(int(ini.contains(p+"MainWindow/Splitters/size"))).arg(ini.value(p+"mode").toString()).arg(timeline->mode).arg(ini.value("ActiveLayout").toString()));
            snapMem=slotSnap(settings,1);snapFile=slotSnap(ini,1);
            m0=timeline->mode;m1=m0==1?0:1;
            restoreMode(m1);
            report(QString("INFO slot 1 saved mode=%1 keys=%2; unsaved change: mode -> %3; switching to slot 2").arg(m0).arg(snapMem.size()).arg(timeline->mode));
            switchTo(2);
            phase=2;return true;
        }

        // Phase 2: switching to slot 2 must not save the outgoing slot 1.
        if(phase==2){
            if(!waited(800))return true;
            QSettings ini(iniPath,QSettings::IniFormat);
            const bool same=slotSnap(settings,1)==snapMem && slotSnap(ini,1)==snapFile;
            report(QString("CHECK C2_no_autosave_on_switch: %1 activeLayout=%2 ini ActiveLayout=%3 slot1 mode in ini=%4 (expect 2,2,%5, slot 1 keys unchanged=%6)")
                .arg(verdict(same && activeLayout==2 && ini.value("ActiveLayout").toInt()==2 && ini.value(numberedLayoutKey(1)+"mode").toInt()==m0))
                .arg(activeLayout).arg(ini.value("ActiveLayout").toString()).arg(ini.value(numberedLayoutKey(1)+"mode").toString()).arg(m0).arg(int(same)));
            switchTo(1);
            phase=3;return true;
        }

        // Phase 3: back on slot 1 the unsaved mode change is reverted; then re-activating slot 1 reverts again.
        if(phase==3){
            if(!waited(800))return true;
            QSettings ini(iniPath,QSettings::IniFormat);
            const bool same=slotSnap(settings,1)==snapMem && slotSnap(ini,1)==snapFile;
            report(QString("CHECK C3_slot1_change_reverted: %1 activeLayout=%2 mode=%3 (expect 1, saved %4 not changed %5) slot1 keys unchanged=%6")
                .arg(verdict(activeLayout==1 && timeline->mode==m0 && same)).arg(activeLayout).arg(timeline->mode).arg(m0).arg(m1).arg(int(same)));
            restoreMode(m1);
            switchTo(1);
            phase=4;return true;
        }
        if(phase==4){
            if(!waited(800))return true;
            QSettings ini(iniPath,QSettings::IniFormat);
            const bool same=slotSnap(settings,1)==snapMem && slotSnap(ini,1)==snapFile;
            report(QString("CHECK C4_reactivate_active_slot_reverts: %1 mode=%2 (expect %3) slot1 keys unchanged=%4")
                .arg(verdict(activeLayout==1 && timeline->mode==m0 && same)).arg(timeline->mode).arg(m0).arg(int(same)));
            switchTo(3);
            phase=5;return true;
        }

        // Phase 5: Return to Default Layout on slot 3 reloads the slot 3 preset (Motion Editor mode).
        if(phase==5){
            if(!waited(800))return true;
            report(QString("INFO slot 3 active=%1 mode=%2 name='%3'").arg(activeLayout).arg(timeline->mode).arg(numberedLayoutName(3)));
            restoreMode(stockMode3==0?1:0);
            settings.remove("LayoutSlotNames/3");settings.sync();
            auto def=act("ShowDefaultLayout");
            const QString changedMode=QString::number(timeline->mode);
            if(def)def->trigger();else{loadStockLayout(activeLayout);}
            const QString stock=stockName(3);
            QSettings ini(iniPath,QSettings::IniFormat);
            const bool saved=stock.isEmpty() || (ini.value("LayoutSlotNames/3").toString()==stock && ini.value(numberedLayoutKey(3)+"mode").toInt()==stockMode3
                && ini.contains(numberedLayoutKey(3)+"MainWindow/Splitters/size") && ini.value("ActiveLayout").toInt()==3);
            report(QString("CHECK C5_return_to_default_slot3: %1 action=%2 activeLayout=%3 mode %4->%5 (expect %6) stockPreset='%7' ini name='%8' ini mode=%9 (stock present: expect name=preset, saved to slot 3)")
                .arg(verdict(def && activeLayout==3 && timeline->mode==stockMode3 && saved)).arg(def?def->objectName():QString("<none>"))
                .arg(activeLayout).arg(changedMode).arg(timeline->mode).arg(stockMode3).arg(stock)
                .arg(ini.value("LayoutSlotNames/3").toString()).arg(ini.value(numberedLayoutKey(3)+"mode").toString()));
            switchTo(1);
            phase=6;return true;
        }
        if(phase==6){
            if(!waited(800))return true;
            restoreMode(1);
            settings.remove("LayoutSlotNames/1");settings.sync();
            auto def=act("ShowDefaultLayout");
            if(def)def->trigger();
            const QString stock=stockName(1);
            QSettings ini(iniPath,QSettings::IniFormat);
            const bool saved=stock.isEmpty() || (ini.value("LayoutSlotNames/1").toString()==stock && ini.value(numberedLayoutKey(1)+"mode").toInt()==0);
            report(QString("CHECK C6_return_to_default_slot1: %1 activeLayout=%2 mode=%3 (expect 1,0) stockPreset='%4' ini name='%5' ini mode=%6")
                .arg(verdict(def && activeLayout==1 && timeline->mode==0 && saved)).arg(activeLayout).arg(timeline->mode).arg(stock)
                .arg(ini.value("LayoutSlotNames/1").toString()).arg(ini.value(numberedLayoutKey(1)+"mode").toString()));
            phase=7;return true;
        }

        // Phase 7: Rename Layout... prompt (inspect, then reject); the layout is still saved.
        if(phase==7){
            if(!waited(500))return true;
            name0=numberedLayoutName(1);
            const QString storedName=settings.contains("LayoutSlotNames/1")?settings.value("LayoutSlotNames/1").toString():QString("<absent>");
            restoreMode(1);
            auto rename=act("RenameLayout");
            auto seen=arm("RENAME");
            busy=true;
            if(rename)rename->trigger();else renameNumberedLayout();
            busy=false;seen->stop=true;
            QSettings ini(iniPath,QSettings::IniFormat);
            const QString after=ini.contains("LayoutSlotNames/1")?ini.value("LayoutSlotNames/1").toString():QString("<absent>");
            report(QString("CHECK C7_rename_dialog: %1 seen=%2 class=%3 title='%4' label='%5' value='%6' inputMode=%7 helpHint=%8 (expect QInputDialog, title '', label 'Set Name for Layout', value '%9', TextInput 0, no help)")
                .arg(verdict(rename && seen->found && seen->isInput && seen->title.isEmpty() && seen->label=="Set Name for Layout" && seen->value==name0 && seen->inputMode==0 && !seen->helpHint))
                .arg(int(seen->found)).arg(seen->cls).arg(seen->title).arg(seen->label).arg(seen->value).arg(seen->inputMode).arg(int(seen->helpHint)).arg(name0));
            report(QString("CHECK C8_rename_reject_keeps_name_saves_layout: %1 name '%2' -> '%3' slot1 ini mode=%4 (expect name unchanged, mode saved as 1) ActiveLayout=%5")
                .arg(verdict(after==storedName && ini.value(numberedLayoutKey(1)+"mode").toInt()==1 && ini.value("ActiveLayout").toInt()==1))
                .arg(storedName).arg(after).arg(ini.value(numberedLayoutKey(1)+"mode").toString()).arg(ini.value("ActiveLayout").toString()));
            phase=8;return true;
        }

        // Phase 8: a missing Open Recent entry raises the critical box and is pruned.
        if(phase==8){
            if(!waited(300))return true;
            missing=QDir::cleanPath(QFileInfo(logPath+"/probe290-missing/never_created_290.dmx").absoluteFilePath());
            if(QFileInfo::exists(missing)){report("SKIP C9-C12 missing path unexpectedly exists: "+missing);phase=11;return true;}
            settings.setValue("recent",QStringList{missing}+recentNorm0);
            const QStringList inserted=recentSessions(settings);
            QStringList expect=inserted;expect.removeAll(missing);
            fillRecentMenu(recent,settings,[this](QString p){openFile(p);});
            QAction *entry=nullptr;
            if(recent)for(auto a:recent->actions())if(!a->data().toString().compare(missing,Qt::CaseInsensitive))entry=a;
            report(QString("INFO inserted missing recent entry first: listed=%1 menuEntry=%2 menuText='%3'")
                .arg(inserted.size()).arg(int(entry!=nullptr)).arg(entry?entry->text():QString()));
            if(!entry){report("CHECK C9_recent_missing_critical: FAIL no Open Recent entry for the missing path");phase=10;return true;}
            auto seen=arm("RECENT");
            busy=true;entry->trigger();busy=false;seen->stop=true;
            const QString wantText=QString("Document was not opened because it does not exist:")+QChar(10)+QChar(10)+QDir::toNativeSeparators(missing);
            report(QString("CHECK C9_recent_missing_critical: %1 seen=%2 class=%3 icon=%4 (expect %5 Critical) title='%6' text='%7' openRequested=%8")
                .arg(verdict(seen->found && seen->isBox && seen->icon==int(QMessageBox::Critical) && seen->title=="Document was not opened" && seen->text==wantText && !openRequested))
                .arg(int(seen->found)).arg(seen->cls).arg(seen->icon).arg(int(QMessageBox::Critical)).arg(seen->title).arg(QString(seen->text).replace(QChar(10),"|")).arg(int(openRequested)));
            const QStringList now=recentSessions(settings);
            report(QString("CHECK C10_recent_missing_pruned: %1 entries %2 -> %3 containsMissing=%4 othersKeptInOrder=%5")
                .arg(verdict(!now.contains(missing,Qt::CaseInsensitive) && now==expect)).arg(inserted.size()).arg(now.size())
                .arg(int(now.contains(missing,Qt::CaseInsensitive))).arg(int(now==expect)));
            phase=9;return true;
        }
        if(phase==9){
            if(!waited(300))return true;
            bool listed=false;int count=0;
            if(recent)for(auto a:recent->actions()){if(!a->data().toString().isEmpty())++count;if(!a->data().toString().compare(missing,Qt::CaseInsensitive))listed=true;}
            report(QString("CHECK C11_recent_menu_rebuilt: %1 menu entries=%2 missingListed=%3 (expect 0)").arg(verdict(recent && !listed)).arg(count).arg(int(listed)));
            // Open Most Recent Document takes the first entry that is not the current file.
            settings.setValue("recent",QStringList{missing}+recentNorm0);
            auto latest=act("MostRecentDocument");
            auto seen=arm("MOST_RECENT");
            busy=true;if(latest)latest->trigger();busy=false;seen->stop=true;
            const QStringList now=recentSessions(settings);
            report(QString("CHECK C12_most_recent_missing: %1 action=%2 seen=%3 title='%4' icon=%5 pruned=%6 openRequested=%7")
                .arg(verdict(latest && seen->found && seen->isBox && seen->title=="Document was not opened" && seen->icon==int(QMessageBox::Critical) && !now.contains(missing,Qt::CaseInsensitive) && !openRequested))
                .arg(latest?latest->objectName():QString("<none>")).arg(int(seen->found)).arg(seen->title).arg(seen->icon)
                .arg(int(!now.contains(missing,Qt::CaseInsensitive))).arg(int(openRequested)));
            phase=10;return true;
        }
        if(phase==10){
            if(!waited(300))return true;
            if(hadRecent)settings.setValue("recent",recentRaw0);else settings.remove("recent");
            fillRecentMenu(recent,settings,[this](QString p){openFile(p);});
            const QStringList now=recentSessions(settings);
            report(QString("CHECK C13_recent_list_restored: %1 entries=%2 (expect %3)").arg(verdict(now==recentNorm0)).arg(now.size()).arg(recentNorm0.size()));
            phase=11;return true;
        }

        // Phase 11: restore the ini bytes, the active slot, mode and window state.
        if(phase==11){
            settings.sync();
            const bool w1=writeIni(iniBytes0);settings.sync();
            activateNumberedLayout(active0);
            if(timeline->mode!=mode0)restoreMode(mode0);
            if(editorFrame->isFullScreen() && !full0)editorFrame->showNormal();
            if(editorFrame->isMaximized() && !max0 && !full0)editorFrame->showNormal();
            editorFrame->restoreGeometry(geom0);
            if(full0 && !editorFrame->isFullScreen())editorFrame->showFullScreen();
            else if(max0 && !editorFrame->isMaximized())editorFrame->showMaximized();
            editorFrame->wasMaximized=wasMax0;
            settings.sync();
            const bool w2=writeIni(iniBytes0);settings.sync();
            report(QString("INFO restore: write1=%1 write2=%2 activeLayout=%3 mode=%4 ini ActiveLayout=%5").arg(int(w1)).arg(int(w2))
                .arg(activeLayout).arg(timeline->mode).arg(settings.value("ActiveLayout").toString()));
            phase=12;return true;
        }
        if(phase==12){
            if(!waited(1200))return true;
            const QRect r=editorFrame->geometry();
            report(QString("CHECK C14_window_restored: %1 activeLayout=%2 (expect %3) mode=%4 (expect %5) frame=%6,%7 %8x%9 (expect %10,%11 %12x%13) maximized=%14 (expect %15) fullscreen=%16 (expect %17)")
                .arg(verdict(activeLayout==active0 && timeline->mode==mode0 && r==rect0 && editorFrame->isMaximized()==max0 && editorFrame->isFullScreen()==full0))
                .arg(activeLayout).arg(active0).arg(timeline->mode).arg(mode0).arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height())
                .arg(rect0.x()).arg(rect0.y()).arg(rect0.width()).arg(rect0.height()).arg(int(editorFrame->isMaximized())).arg(int(max0))
                .arg(int(editorFrame->isFullScreen())).arg(int(full0)));
            settings.sync();
            QByteArray now=readIni();
            const bool identical=now==iniBytes0;
            if(!identical){writeIni(iniBytes0);settings.sync();now=readIni();}
            report(QString("CHECK C15_ini_restored_byte_identical: %1 bytes=%2 (expect %3) rewrittenAgain=%4")
                .arg(verdict(now==iniBytes0)).arg(now.size()).arg(iniBytes0.size()).arg(int(!identical)));
            return finish();
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round290.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host290.lib').replace('qt_shell.obj','round290.obj').replace('sfm_widgets.dll','round290.dll').replace('sfm_widgets.map','round290.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round290.cpp > round290-build.log 2>&1 && link @round290.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round290.dll',dest)
  return True
 stage.modules=probe
 out=d/('round290-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST290']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH290']=width
 os.environ['PY290']=sys.executable
 # The user's preferences: byte copy before launch, restored after the editor exits.
 ini=d.parent/'native'/'qt-layout.ini'
 pre=out/'qt-layout.ini.prelaunch290'
 had=ini.is_file()
 if had:shutil.copyfile(ini,pre)
 os.environ['SFM_INI290']=str(ini)
 fixture=Path(os.getenv('FRAME290',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','65']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round290.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  lines=[]
  if had:
   keep=pre.read_bytes()
   now=ini.read_bytes() if ini.is_file() else None
   if now!=keep:
    ini.write_bytes(keep)
    lines.append('INFO python: qt-layout.ini changed after exit (%s -> %s bytes); prelaunch copy restored'%(len(keep),'missing' if now is None else len(now)))
   lines.append('CHECK ini_final_identical: %s %s'%('PASS' if ini.read_bytes()==keep else 'FAIL',ini))
  else:lines.append('CHECK ini_final_identical: SKIP no qt-layout.ini before launch at %s'%ini)
  with (out/'report.log').open('a',encoding='utf8') as log:log.write(''.join(l+'\n' for l in lines))
  if (out/'report.log').exists():print((out/'report.log').read_text())
