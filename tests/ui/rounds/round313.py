import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
# Round 313: render every shot of mtt_heavy.dmx and fire a portal gun.
# Regression for HL2 detail-sprite x64 pointer truncation and missing Portal 2 particle manifests.
hook=r"""
    static int stage313=0;
    auto path313=qEnvironmentVariable("SFM_TEST313");
    if(!path313.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path313+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        if(!window->probe313(stage313,report))return false;
        ++stage313;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host313.lib")
 assert src.count('    window->tick();')==1
 Path('round313.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe313(int stage,std::function<void(QString)> report){
        static int phase=0,next=0,target=-1;
        static QElapsedTimer clock;
        static QList<QPair<QString,QPair<int,int>>> shots;
        static QStringList visited;
        auto dismiss=[&](const QString &where){
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup "+m->title());m->close();}
            if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){report("MODAL "+where+": dialog "+d->windowTitle());d->reject();}
            if(auto w=QApplication::activeModalWidget())if(!qobject_cast<QDialog*>(w)){report("MODAL "+where+": widget "+w->windowTitle());w->close();}
        };
        // True once at least minMs passed and either done or maxMs passed.
        auto waited=[&](int minMs,int maxMs,bool done)->bool{
            if(!clock.isValid())clock.start();
            const qint64 e=clock.elapsed();
            if(e<minMs || (!done && e<maxMs))return false;
            clock.invalidate();return true;
        };
        auto submit=[&](const char *command){
            report(QString("INFO console: %1").arg(command));
            if(consoleService.submit)consoleService.submit(command);
        };
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        dismiss(QString("phase%1").arg(phase));
        // Phase 0: list the shots (top-level film clips) in timeline order.
        if(phase==0){
            pause();
            for(const auto &c:s.clips)if(!c.lane && c.end>c.begin)shots.append({c.name,{c.begin,c.end}});
            std::sort(shots.begin(),shots.end(),[](const auto &a,const auto &b){return a.second.first<b.second.first;});
            QStringList names;for(const auto &sh:shots)names<<QString("%1[%2,%3)").arg(sh.first).arg(sh.second.first).arg(sh.second.second);
            report(QString("INFO %1 shots: %2").arg(shots.size()).arg(names.join(", ")));
            report(QString("CHECK shots_found: %1 count=%2").arg(verdict(!shots.isEmpty())).arg(shots.size()));
            if(shots.isEmpty()){report("DONE");return false;}
            phase=1;return true;
        }
        // Phase 1: seek into each shot in turn and let it render for a while.
        if(phase==1){
            if(target<0){
                const auto &sh=shots[next];
                target=sh.second.first+qMax(0,(sh.second.second-sh.second.first)/2);
                seek(target);return true;
            }
            static int undrawn=0;
            const bool there=s.frame==target && shown==target;
            if(!waited(1000,30000,there))return true;
            // A missing or crashed view is one flat colour, as the title cards between the afd_ shots are.
            const QImage image=viewport->frame.convertToFormat(QImage::Format_Grayscale8);
            int low=255,high=0;
            for(int y=0;y<image.height();y+=4)for(int x=0;x<image.width();x+=4){const int v=image.constScanLine(y)[x];low=qMin(low,v);high=qMax(high,v);}
            if(!there || (high-low<16 && shots[next].first.startsWith("afd_"))){++undrawn;report(QString("INFO not drawn: %1 there=%2 values=%3..%4").arg(shots[next].first).arg(int(there)).arg(low).arg(high));}
            visited<<QString("%1@%2(shot='%3')").arg(shots[next].first).arg(s.frame).arg(s.shot);
            report(QString("INFO rendered %1 frame=%2 shot='%3'").arg(shots[next].first).arg(s.frame).arg(s.shot));
            target=-1;
            if(++next<shots.size())return true;
            report(QString("CHECK every_shot_rendered: %1 %2 of %3 shots: %4").arg(verdict(!undrawn)).arg(shots.size()-undrawn).arg(shots.size()).arg(visited.join(", ")));
            if(qEnvironmentVariable("SFM_TEST_GAME")!="portal2"){report("DONE");return false;} // only Portal 2 has the gun
            phase=2;return true;
        }
        // Phase 2: arm the local player with a dual portal gun (fails harmlessly
        // outside Portal 2) and fire both portals.
        if(phase==2){
            submit("sv_cheats 1");
            submit("give weapon_portalgun");
            submit("upgrade_portalgun");
            phase=3;return true;
        }
        if(phase==3){
            if(!waited(1500,1500,true))return true;
            submit("+attack");phase=4;return true;
        }
        if(phase==4){
            if(!waited(800,800,true))return true;
            submit("-attack");submit("+attack2");phase=5;return true;
        }
        if(phase==5){
            if(!waited(800,800,true))return true;
            submit("-attack2");phase=6;return true;
        }
        // Phase 6: let the projectiles fly and the portals open, then finish.
        if(phase==6){
            if(!waited(4000,4000,true))return true;
            report("CHECK portalgun_fired_without_crash: PASS");
            dismiss("end");
            report(QString("CHECK no_modal_left: %1").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget())));
            report("DONE");
            return false;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round313.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host313.lib').replace('qt_shell.obj','round313.obj').replace('sfm_widgets.dll','round313.dll').replace('sfm_widgets.map','round313.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round313.cpp > round313-build.log 2>&1 && link @round313.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round313.dll',dest)
  return True
 stage.modules=probe
 out=d/('round313-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST313']=str(out)
 fixture=Path(os.environ['FRAME313'])
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','240']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round313.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
