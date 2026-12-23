import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
# Round 315 (64-final): walk the player back and forth through a linked pair of
# portals. Regressions for two Portal 2 crashes when going through portals:
#  - the vphysics bridge exposed IPhysicsCollision slots 0..56 only, so
#    UTIL_Portal_TraceRay's physcollision->TraceBoxAA (slot 57) called NULL from
#    the player movement traces next to a portal;
#  - CStaticCollisionPolyhedronCache moved its cached polyhedrons with an int
#    pointer delta, truncating it on x64, so ClipPolyhedron read garbage when a
#    portal was placed or linked (CPortalSimulator::CreatePolyhedrons).
#  - CPortalSimulator::MoveTo's "not moving" early-out compared the Invalidate()d
#    (NaN) start centre with ==, which /fp:fast evaluates as equal, so a portal
#    placed at yaw 0 never built its geometry and the pair never simulated.
# Portal 2 only (SFM_TEST_GAME=portal2); other profiles report a skip PASS.
# A crash shows up as a missing DONE plus a new sfm_crash_*.mdmp.
hook=r"""
    static int stage315=0;
    auto path315=qEnvironmentVariable("SFM_TEST315");
    if(!path315.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path315+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        if(!window->probe315(stage315,report))return false;
        ++stage315;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host315.lib")
 assert src.count('    window->tick();')==1
 Path('round315.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    QTimer *timer315=nullptr;bool fromTimer315=false;
    bool probe315(int stage,std::function<void(QString)> report){
        static int phase=0,samples=0;
        static QElapsedTimer clock;
        // Game Mode runs QtGamePump, not QtPump: a timer (serviced by its
        // processEvents) drives the phases while the player is in the game.
        if(!timer315){
            timer315=new QTimer(this);timer315->setInterval(50);
            connect(timer315,&QTimer::timeout,this,[this]{
                if(!inGame || fromTimer315)return;
                const auto dir=qEnvironmentVariable("SFM_TEST315");
                fromTimer315=true;
                probe315(-1,[dir](QString text){QFile log(dir+"/report.log");log.open(QIODevice::Append);log.write((text+QChar(10)).toUtf8());});
                fromTimer315=false;
            });
            timer315->start();
        }
        if(inGame!=fromTimer315)return true;
        auto dismiss=[&](const QString &where){
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup "+m->title());m->close();}
            if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){report("MODAL "+where+": dialog "+d->windowTitle());d->reject();}
        };
        auto waited=[&](int ms)->bool{if(!clock.isValid())clock.start();if(clock.elapsed()<ms)return false;clock.invalidate();return true;};
        auto submit=[&](const QString &command){
            report(QString("INFO console: %1").arg(command));
            if(consoleService.submit)consoleService.submit(command.toUtf8().constData());
        };
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        dismiss(QString("phase%1").arg(phase));
        switch(phase){
        // Game Mode (F11): the editor otherwise holds the player still.
        case 0:
            if(qEnvironmentVariable("SFM_TEST_GAME")!="portal2"){
                report("CHECK portal_walk_skipped: PASS profile="+qEnvironmentVariable("SFM_TEST_GAME")+" has no portal gun");
                report("DONE");return false;
            }
            enterGameMode();report("INFO entered game mode");phase=1;return true;
        case 1: if(!waited(6000))return true;submit("sv_cheats 1");submit("give weapon_portalgun");submit("upgrade_portalgun");phase=11;return true;
        case 11: if(!waited(1500))return true;submit("setang 0 0 0");submit("getpos");phase=2;return true;
        case 2: if(!waited(700))return true;submit("+attack");phase=3;return true;
        case 3: if(!waited(500))return true;submit("-attack");phase=4;return true;
        case 4: if(!waited(1500))return true;submit("setang 0 180 0");phase=5;return true;
        case 5: if(!waited(700))return true;submit("+attack2");phase=6;return true;
        case 6: if(!waited(500))return true;submit("-attack2");phase=7;return true;
        // Face the blue portal and walk: the orange exit faces back into the
        // room, so the player keeps looping through the linked pair.
        // The stage map is a box with walls at x=+-320: pin the pair facing each
        // other there (portal_place runs the same NewLocation as the gun).
        case 7: if(!waited(2000))return true;submit("portal_place 0 0 319.5 0 54 0 180 0");submit("portal_place 0 1 -319.5 0 54 0 0 0");phase=13;return true;
        case 13: if(!waited(2000))return true;submit("portal_report");submit("setang 0 0 0");submit("+forward");phase=8;return true;
        case 8:
            if(!waited(500))return true;
            submit("getpos");
            if(++samples<16)return true;
            submit("-forward");submit("+back");phase=9;return true;
        case 9:
            if(!waited(500))return true;
            submit("getpos");
            if(samples==20)submit("+jump");
            if(samples==21)submit("-jump");
            if(++samples<28)return true;
            submit("-back");phase=10;return true;
        case 10:
            if(!waited(1500))return true;
            report("INFO leaving game mode");
            if(auto game=FindWindowW(L"Valve001",nullptr))PostMessageW(game,WM_KEYDOWN,VK_F11,0);
            phase=12;return true;
        case 12: {
            if(!waited(1500))return true;
            if(consoleFlush)consoleFlush();
            QStringList pos;struct P{float x,y,z;};QList<P> points;
            const auto lines=consoleDocument?consoleDocument->toPlainText().split(QChar(10)):QStringList();
            for(auto line:lines){
                const int at=line.indexOf("setpos ");
                if(at<0)continue;
                auto parts=line.mid(at+7).section(QChar(59),0,0).split(QChar(32),Qt::SkipEmptyParts);
                if(parts.size()<3)continue;
                points<<P{parts[0].toFloat(),parts[1].toFloat(),parts[2].toFloat()};
                pos<<parts.mid(0,3).join(",");
            }
            int jumps=0;float travelled=0;
            // points[0] is sampled before the player spawns into the map.
            for(int i=2;i<points.size();i++){
                const float dx=points[i].x-points[i-1].x,dy=points[i].y-points[i-1].y,dz=points[i].z-points[i-1].z;const float step=std::sqrt(dx*dx+dy*dy+dz*dz);
                travelled+=step;
                if(step>160)++jumps; // more than half a second of walking: a teleport
            }
            report(QString("INFO positions (%1): %2").arg(points.size()).arg(pos.join(" | ")));
            report(QString("INFO travelled=%1 teleports=%2").arg(travelled).arg(jumps));
            report(QString("CHECK player_moved: %1 travelled=%2").arg(verdict(travelled>200)).arg(travelled));
            report(QString("CHECK walked_through_portals: %1 teleports=%2").arg(verdict(jumps>=2)).arg(jumps));
            dismiss("end");
            report("DONE");
            return false;
        }
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round315.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host315.lib').replace('qt_shell.obj','round315.obj').replace('sfm_widgets.dll','round315.dll').replace('sfm_widgets.map','round315.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round315.cpp > round315-build.log 2>&1 && link @round315.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round315.dll',dest)
  return True
 stage.modules=probe
 out=d/('round315-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST315']=str(out)
 fixture=Path(os.environ['FRAME315'])
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','0','--silent','--timeout','240']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round315.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
