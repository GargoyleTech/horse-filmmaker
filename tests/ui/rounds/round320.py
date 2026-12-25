import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
# Round 320: verify slow (>30 s) map loads, console map commands, and hung loads recover editor rendering.
hook=r"""
    static int stage320=0;
    auto path320=qEnvironmentVariable("SFM_TEST320");
    if(!path320.isEmpty() && !window->openRequested && s.film){
        auto report=[&](QString text){QFile log(path320+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        if(!window->probe320(stage320,report))return false;
        ++stage320;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host320.lib")
 assert src.count('    window->tick();')==1
 src=src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe320(int stage,std::function<void(QString)> report){
        static int phase=0,first=0,way=0;static const QString ways[]={"slow_load","console_load","lost_load"};static QImage before;static QElapsedTimer still,limit;static qint64 key=0;
        const QString dir=qEnvironmentVariable("SFM_TEST320");
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto ready=[&]{return SessionMaps::levelLoaded && shown==s.frame && s.shotId!=-1 && !viewport->frame.isNull();};
        auto settled=[&]{
            const auto a=viewport->frame.cacheKey();
            if(a!=key || !still.isValid()){key=a;still.start();}
            if(still.elapsed()<1500)return false;
            still.invalidate();return true;
        };
        if(!limit.isValid())limit.start();
        if(phase==0){ // The session as it opened.
            if(!ready() || !settled()){
                if(limit.elapsed()<60000)return true;
                report("CHECK session_opened: FAIL");report("DONE");return false;
            }
            pause();before=viewport->frame.copy();before.save(dir+"/before.png");first=int(s.items.size());
            report(QString("CHECK session_opened: %1 map=%2 frame=%3 items=%4").arg(verdict(first>0)).arg(s.map).arg(s.frame).arg(first));
            unloadMap();phase=1;limit.restart();return true;
        }
        if(phase==1){ // Wait for the unload, then load the same map: slowly, or behind the editor's back.
            if(limit.elapsed()<1500 || (QtMapLoadState(nullptr)==0 && limit.elapsed()<20000))return true;
            report(QString("CHECK %1_map_unloaded: %2").arg(ways[way]).arg(verdict(QtMapLoadState(nullptr)!=0 && !SessionMaps::levelLoaded)));
            if(way==0){stall320=true;SessionMaps::explicitLoad();SessionMaps::reloadRequested=true;}
            else if(way==2){ // The engine ignores the load.
                if(consoleService.submit)consoleService.submit("alias map \\"echo load ignored\\"");
                SessionMaps::explicitLoad();SessionMaps::reloadRequested=true;phase=3;limit.restart();return true;
            }else if(consoleService.submit)consoleService.submit(("map \\""+s.map+"\\"").toUtf8().constData());
            phase=2;limit.restart();return true;
        }
        if(phase==2){ // The level is in the game again. The editor has to draw it.
            if(limit.elapsed()<60000+stalled320 && (QtMapLoadState(nullptr)!=0 || !ready() || !settled()))return true;
            const QImage after=viewport->frame.copy();after.save(dir+"/"+ways[way]+".png");
            if(way==0)report(QString("CHECK slow_load_stalled: %1 stalled=%2 ms total=%3 ms").arg(verdict(stalled320>30000)).arg(stalled320).arg(limit.elapsed()));
            report(QString("CHECK %1_level_in_game: %2").arg(ways[way]).arg(verdict(QtMapLoadState(nullptr)==0)));
            report(QString("CHECK %1_frame_drawn: %2 shown=%3 frame=%4 shot=%5 items=%6").arg(ways[way])
                .arg(verdict(ready() && int(s.items.size())==first && after.size()==before.size())).arg(shown).arg(s.frame).arg(s.shotId).arg(s.items.size()));
            if(++way<3){unloadMap();phase=1;limit.restart();return true;}
            report("DONE");return false;
        }
        if(phase==3){ // Nothing is loading. The editor has to come back without a map.
            if(limit.elapsed()<1500)return true;
            report(QString("CHECK lost_load_editor_back: %1 after %2 ms").arg(verdict(limit.elapsed()<50000 && QtMapLoadState(nullptr)!=0 && !SessionMaps::levelLoaded)).arg(limit.elapsed()));
            report("DONE");return false;
        }
        return false;
    }''')
 owner='class Editor : public QMainWindow {\n'
 assert src.count(owner)==1
 src=src.replace(owner,'static bool stall320=false;static int stalled320=0;\n'+owner)
 beat='void QtLoadHeartbeat(int){\n'
 assert src.count(beat)==1
 src=src.replace(beat,beat+'''    if(stall320){ // One long block inside the load, like a cold disk.
        stall320=false;QElapsedTimer clock;clock.start();Sleep(31000);stalled320=int(clock.elapsed());
    }
''')
 Path('round320.cpp').write_text(src.replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round320.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host320.lib').replace('qt_shell.obj','round320.obj').replace('sfm_widgets.dll','round320.dll').replace('sfm_widgets.map','round320.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round320.cpp > round320-build.log 2>&1 && link @round320.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round320.dll',dest)
  return True
 stage.modules=probe
 out=d/('round320-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST320']=str(out)
 fixture=Path(os.environ['FRAME320'])
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start',os.environ.get('SFM_TEST320_START','20'),'--silent','--timeout','300']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round320.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
