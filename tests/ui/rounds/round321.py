import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
# Round 321: verify Workshop publish/update/package UI is removed while browse/install stay (Steam helper hidden).
hook=r"""
    static int stage321=0;
    auto path321=qEnvironmentVariable("SFM_TEST321");
    if(!path321.isEmpty() && !window->openRequested && s.film){
        auto report=[&](QString text){QFile log(path321+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        if(!window->probe321(stage321,report))return false;
        ++stage321;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host321.lib")
 assert src.count('    window->tick();')==1
 src=src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe321(int stage,std::function<void(QString)> report){
        static int phase=0;static QElapsedTimer limit;
        const QString dir=qEnvironmentVariable("SFM_TEST321");
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        if(!limit.isValid())limit.start();
        if(phase==0){
            if(limit.elapsed()<60000 && (shown!=s.frame || viewport->frame.isNull()))return true;
            pause();phase=1;
            const QRegularExpression upload("publish|upload|package workshop|update item",QRegularExpression::CaseInsensitiveOption);
            const QRegularExpression browse("^Browse To (Your|All) Published Items$");
            QMenu *community=nullptr;QStringList offered,ids;
            for(auto action:findChildren<QAction*>()){
                if(action->menu() && action->text()=="Community")community=action->menu();
                if(action->text().contains(upload) && !action->text().contains(browse) && !QDir::isAbsolutePath(action->text()))offered<<action->text();
                if(action->objectName().startsWith("Share") || action->objectName()=="PackageWorkshopFiles")ids<<action->objectName();
            }
            report(QString("CHECK no_upload_actions: %1 text=[%2] ids=[%3]").arg(verdict(offered.isEmpty() && ids.isEmpty())).arg(offered.join("|"),ids.join("|")));
            QStringList entries;QAction *local=nullptr;
            if(community)for(auto action:community->actions())if(!action->isSeparator()){
                entries<<action->text();if(action->text()=="Local Workshop Items...")local=action;
            }
            report(QString("CHECK community_menu: %1 [%2]").arg(verdict(entries==QStringList{"Browse To Your Published Items","Browse To All Published Items",
                "Show Used Workshop Items","Browse Workshop...","Local Workshop Items..."})).arg(entries.join("|")));
            const auto python=qgetenv("SFM_QT_PYTHON");qunsetenv("SFM_QT_PYTHON");
            workspace->open(PanelWorkspace::Workshop,true);
            QPushButton *install=nullptr,*toggle=nullptr;
            for(auto b:this->community->findChildren<QPushButton*>()){
                if(b->text()=="Install / Update...")install=b;
                if(b->text()=="Show Subscribed Files")toggle=b;
            }
            bool editable=false;
            for(auto e:this->community->findChildren<QPlainTextEdit*>())editable|=!e->isReadOnly();
            for(auto e:this->community->findChildren<QComboBox*>())editable|=e->isEnabled();
            int writable=0;for(auto e:this->community->findChildren<QLineEdit*>())writable+=!e->isReadOnly();
            report(QString("CHECK panel_read_only: %1 writable=%2").arg(verdict(!editable && writable==1)).arg(writable)); // the filter
            report(QString("CHECK panel_published_no_button: %1").arg(verdict(install && install->isHidden())));
            if(toggle)toggle->click();
            report(QString("CHECK panel_subscribed_install: %1").arg(verdict(toggle && install && !install->isHidden())));
            this->community->grab().save(dir+"/panel.png");
            QTimer::singleShot(1000,this,[report,verdict,upload,dir]{
                auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());
                QStringList labels,bad;
                if(dialog)for(auto b:dialog->findChildren<QPushButton*>()){labels<<b->text();if(b->text().contains(upload))bad<<b->text();}
                report(QString("CHECK items_dialog: %1 [%2]").arg(verdict(dialog && bad.isEmpty() && labels.contains("Subscribe..."))).arg(labels.join("|")));
                if(dialog){dialog->grab().save(dir+"/items.png");dialog->reject();}
            });
            if(local)local->trigger();
            qputenv("SFM_QT_PYTHON",python);
            report("DONE");
        }
        return false;
    }''')
 Path('round321.cpp').write_text(src.replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round321.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host321.lib').replace('qt_shell.obj','round321.obj').replace('sfm_widgets.dll','round321.dll').replace('sfm_widgets.map','round321.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round321.cpp > round321-build.log 2>&1 && link @round321.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round321.dll',dest)
  return True
 stage.modules=probe
 out=d/('round321-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST321']=str(out)
 fixture=Path(os.environ['FRAME321'])
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start',os.environ.get('SFM_TEST321_START','20'),'--silent','--timeout','300']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round321.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
