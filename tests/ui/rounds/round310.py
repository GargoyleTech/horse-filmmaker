import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage310=0;
    static QString id310;
    static int depth310=0;
    auto path310=qEnvironmentVariable("SFM_TEST310");
    if(!path310.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path310+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe310(stage310,report))return false;
        ++stage310;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host310.lib")
 assert src.count('    window->tick();')==1
 assert src.count('    friend bool QtPump(EditorRequest &);')==1
 Path('round310.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe310(int stage,std::function<void(QString)> report){
        // Round 310: Render Settings opens with open(), so playback keeps
        // running behind it (retail r2x_qt.cpp:80-85). Starts playback, opens
        // the dialog, checks frames still advance, reopens (must raise the
        // same dialog), then cancels. Nothing is saved.
        static int phase=0,origFrame=0,f0=0;
        static QElapsedTimer clock;
        static bool finished=false;
        static QPointer<QDialog> first;
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto waited=[&](int ms)->bool{if(!clock.isValid())clock.start();if(clock.elapsed()<ms)return false;clock.invalidate();return true;};
        auto finish=[&]{
            if(finished)return false;
            finished=true;
            if(refinementOpen)refinementOpen->reject();
            if(running)pause();
            seek(origFrame);
            if(auto m=QApplication::activeModalWidget())report("CHECK no_modal_left: FAIL "+m->windowTitle());else report("CHECK no_modal_left: PASS");
            report("DONE");
            return false;
        };
        if(finished)return false;
        if(phase==0){
            origFrame=s.frame;
            if(running)pause();
            seek(160);
            toggle();
            report(QString("INFO start frame=%1 running=%2 count=%3").arg(origFrame).arg(int(running)).arg(s.count));
            phase=1;return true;
        }
        if(phase==1){
            if(!waited(600))return true;
            if(!running){report("CHECK playback_started: FAIL not running");return finish();}
            f0=s.frame;
            refinementDialog();
            first=refinementOpen;
            const bool shown=first && first->isVisible();
            report(QString("CHECK dialog_opens_nonblocking: %1 returned=1 visible=%2 running=%3 frame=%4").arg(verdict(shown && running)).arg(int(shown)).arg(int(running)).arg(f0));
            if(!shown)return finish();
            phase=2;return true;
        }
        if(phase==2){
            if(!waited(1500))return true;
            const int f1=s.frame;
            report(QString("CHECK playback_runs_behind_dialog: %1 running=%2 frame %3 -> %4 dialogOpen=%5").arg(verdict(running && f1!=f0 && first && first->isVisible())).arg(int(running)).arg(f0).arg(f1).arg(int(first && first->isVisible())));
            refinementDialog();
            const bool same=refinementOpen==first && first;
            int visible=0;for(auto d:findChildren<QDialog*>())if(d->isVisible() && d->windowTitle()==tr("Progressive Refinement Settings"))++visible;
            report(QString("CHECK reopen_raises_same: %1 same=%2 visibleDialogs=%3").arg(verdict(same && visible==1)).arg(int(same)).arg(visible));
            if(first)first->reject();
            phase=3;return true;
        }
        if(phase==3){
            if(!waited(400))return true;
            report(QString("CHECK cancel_closes: %1 open=%2 running=%3").arg(verdict(!refinementOpen && !first)).arg(int(bool(refinementOpen))).arg(int(running)));
            return finish();
        }
        return finish();
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round310.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host310.lib').replace('qt_shell.obj','round310.obj').replace('sfm_widgets.dll','round310.dll').replace('sfm_widgets.map','round310.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round310.cpp > round310-build.log 2>&1 && link @round310.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round310.dll',dest)
  return True
 stage.modules=probe
 out=d/('round310-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST310']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH310']=width
 os.environ['PY310']=sys.executable
 fixture=Path(os.getenv('FRAME310',str(d/'round222-1797390542653996500/history.dmx')))
 os.environ['FRAME310']=str(fixture)
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','90']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round310.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
