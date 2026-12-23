import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
# Round 314 (64-final, not a 64/build/x64_qt6 port): Enter in the Console's
# command line runs the command. The key goes through Windows (WM_KEYDOWN /
# WM_CHAR / WM_KEYUP posted to the editor window), not straight into Qt, so the
# engine's message pump and every application event filter see it as they would
# a real keystroke. An application filter logs each receiver of the Return
# press, so a failure names whatever swallowed it.
hook=r"""
    static int stage314=0;
    auto path314=qEnvironmentVariable("SFM_TEST314");
    if(!path314.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path314+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        if(!window->probe314(stage314,report))return false;
        ++stage314;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host314.lib")
 assert src.count('    window->tick();')==1
 Path('round314.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe314(int stage,std::function<void(QString)> report){
        static int phase=0,attempt=0;
        static QElapsedTimer clock;
        struct Spy:QObject{QStringList seen;
            bool eventFilter(QObject *o,QEvent *e)override{
                const auto t=e->type();
                if(t==QEvent::KeyPress || t==QEvent::ShortcutOverride){
                    const int k=static_cast<QKeyEvent*>(e)->key();
                    if(k==Qt::Key_Return || k==Qt::Key_Enter)
                        seen<<QString("%1:%2/%3").arg(t==QEvent::KeyPress?"press":"override").arg(o->metaObject()->className()).arg(o->objectName());
                }
                return false;}};
        static Spy *spy=nullptr;
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto waited=[&](int ms)->bool{if(!clock.isValid())clock.start();if(clock.elapsed()<ms)return false;clock.invalidate();return true;};
        auto marker=[&](){return QString("probe314_enter_%1").arg(attempt);};
        auto shown=[&](const QString &text){return consoleDocument && consoleDocument->toPlainText().contains(text);};
        // Phase 0: open the Console; focus its command line.
        if(phase==0){
            pause();
            activateWindow();raise();
            showConsole();
            if(!spy){spy=new Spy;qApp->installEventFilter(spy);}
            report(QString("INFO console visible=%1 service=%2 focus=%3").arg(int(console->isVisible())).arg(int(consoleService.submit!=nullptr))
                   .arg(QApplication::focusWidget()?QString(QApplication::focusWidget()->metaObject()->className())+"/"+QApplication::focusWidget()->objectName():"none"));
            phase=1;return true;
        }
        // Phase 1: type a command and press Return through Windows.
        if(phase==1){
            if(!waited(800))return true;
            console->input->setFocus(Qt::OtherFocusReason);
            console->input->setText("echo "+marker());
            spy->seen.clear();
            HWND hwnd=reinterpret_cast<HWND>(window()->winId());
            const LPARAM down=1|(LPARAM(MapVirtualKeyW(VK_RETURN,MAPVK_VK_TO_VSC))<<16);
            PostMessageW(hwnd,WM_KEYDOWN,VK_RETURN,down);
            PostMessageW(hwnd,WM_CHAR,'\\r',down);
            PostMessageW(hwnd,WM_KEYUP,VK_RETURN,down|(LPARAM(3)<<30));
            report(QString("INFO typed '%1' focus=%2 posted to hwnd=%3").arg(console->input->text())
                   .arg(QApplication::focusWidget()?QString(QApplication::focusWidget()->metaObject()->className())+"/"+QApplication::focusWidget()->objectName():"none")
                   .arg(quintptr(hwnd),0,16));
            phase=2;return true;
        }
        // Phase 2: the command ran (its echo is in the log) and the line cleared.
        if(phase==2){
            if(!waited(1500))return true;
            if(consoleFlush)consoleFlush();
            const bool ran=shown(marker()),cleared=console->input->text().isEmpty();
            report(QString("CHECK enter_runs_console_command: %1 echoed=%2 cleared=%3 input='%4' receivers=[%5]")
                   .arg(verdict(ran && cleared)).arg(int(ran)).arg(int(cleared)).arg(console->input->text()).arg(spy->seen.join(", ")));
            // Phase 3 control: the numpad Enter key.
            ++attempt;
            console->input->setFocus(Qt::OtherFocusReason);
            console->input->setText("echo "+marker());
            spy->seen.clear();
            HWND hwnd=reinterpret_cast<HWND>(window()->winId());
            const LPARAM down=1|(LPARAM(MapVirtualKeyW(VK_RETURN,MAPVK_VK_TO_VSC))<<16)|(LPARAM(1)<<24);
            PostMessageW(hwnd,WM_KEYDOWN,VK_RETURN,down);
            PostMessageW(hwnd,WM_CHAR,'\\r',down);
            PostMessageW(hwnd,WM_KEYUP,VK_RETURN,down|(LPARAM(3)<<30));
            phase=3;return true;
        }
        if(phase==3){
            if(!waited(1500))return true;
            if(consoleFlush)consoleFlush();
            const bool ran=shown(marker()),cleared=console->input->text().isEmpty();
            report(QString("CHECK keypad_enter_runs_console_command: %1 echoed=%2 cleared=%3 input='%4' receivers=[%5]")
                   .arg(verdict(ran && cleared)).arg(int(ran)).arg(int(cleared)).arg(console->input->text()).arg(spy->seen.join(", ")));
            qApp->removeEventFilter(spy);
            report("DONE");
            return false;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round314.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host314.lib').replace('qt_shell.obj','round314.obj').replace('sfm_widgets.dll','round314.dll').replace('sfm_widgets.map','round314.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round314.cpp > round314-build.log 2>&1 && link @round314.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round314.dll',dest)
  return True
 stage.modules=probe
 out=d/('round314-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST314']=str(out)
 fixture=Path(os.getenv('FRAME314',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','90']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round314.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
