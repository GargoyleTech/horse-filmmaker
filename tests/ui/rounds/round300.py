import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage300=0;
    static QString id300;
    static int depth300=0;
    auto path300=qEnvironmentVariable("SFM_TEST300");
    if(!path300.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path300+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe300(stage300,report))return false;
        ++stage300;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host300.lib")
 assert src.count('    window->tick();')==1
 assert src.count('    friend bool QtPump(EditorRequest &);')==1
 Path('round300.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe300(int stage,std::function<void(QString)> report){
        // Round 300: live check of the round 299 head snap (CMovieDoc::Pause
        // 0x2b4790 +0x143, moviedoc.cpp:5500-5522; Timeline::pausedHead called
        // from Editor::pause). Each trial starts playback, pans the shared time
        // view so the head is off the strip and pauses in the same call, so no
        // playback tick moves the head in between. Every toggled setting (Snap
        // To Frame, Engine Synced to Fixed FPS, head lock, editor mode) and the
        // view and head are restored at the end. Nothing is edited or saved.
        static int phase=0;
        static QElapsedTimer clock;
        static int origMode=0,origLeft=0,origSpan=1,origFrame=0;
        static bool origFitted=false,origSnap=true,origFixed=false,origLocked=false,finished=false;
        static int h=-1,dd=0,S=0,shotBegin=-1,shotEnd=-1;
        static QString shotName;
        auto t=timeline;
        const char *modeNames[]={"Clip","Motion","Graph"};
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto view=[&]{
            return QString("[%1 left=%2 span=%3 head=%4 running=%5 snap=%6 fixedFps=%7 locked=%8 headLocked=%9]")
                .arg(QString::fromLatin1(modeNames[qBound(0,t->mode,2)])).arg(t->left).arg(t->span).arg(s.frame).arg(int(running))
                .arg(int(t->snapToFrame)).arg(int(fixedFps && fixedFps->isChecked())).arg(int(t->locked)).arg(int(t->headLocked()));
        };
        // Dismiss any modal or popup left open so --silent never blocks.
        auto dismiss=[&](const QString &where){
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup "+m->title());m->close();}
            if(auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                QString text;if(auto box=qobject_cast<QMessageBox*>(dlg))text=box->text();
                report("MODAL "+where+": dialog "+dlg->windowTitle()+" "+text);dlg->reject();
            }
            if(auto w=QApplication::activeModalWidget())if(!qobject_cast<QDialog*>(w)){report("MODAL "+where+": widget "+w->windowTitle());w->close();}
        };
        // Returns true once at least minMs passed and either done or maxMs passed.
        auto waited=[&](int minMs,int maxMs,bool done)->bool{
            if(!clock.isValid())clock.start();
            const qint64 e=clock.elapsed();
            if(e<minMs || (!done && e<maxMs))return false;
            clock.invalidate();return true;
        };
        // Frame range a..b exactly across the strip (no margin), head left alone.
        auto setView=[&](int a,int b){t->setTimeRange(a,b,0);t->lastHeadFrame=s.frame;t->update();};
        // The settings go through their real UI paths so the stored preferences
        // follow, and are written back to the original values in finish().
        auto snapAction=[&]()->QAction*{return findChild<QAction*>("ToggleSnapToFrame");};
        auto setSnap=[&](bool on){
            if(auto a=snapAction()){if(a->isChecked()!=on)a->setChecked(on);}
            else t->snapToFrame=on;
        };
        auto setLock=[&](bool on){if(headLock->isChecked()!=on)headLock->setChecked(on);};
        auto setFixed=[&](bool on){if(fixedFps && fixedFps->isChecked()!=on)fixedFps->setChecked(on);};
        // One trial: playback from h, pan so the head is off the strip (side>0:
        // the view starts dd frames after the head; side<0: it ends dd frames
        // before it), then pause in the same call.
        auto trial=[&](const char *name,int side,bool expectClamp,bool needFixed){
            if(running)pause();
            seek(h);
            setView(h-S/2,h+S/2+1);
            startShuttle(8);
            if(!running){report(QString("CHECK %1: FAIL playback did not start %2").arg(QString::fromLatin1(name),view()));return;}
            const int f0=s.frame;
            const bool fixedOn=fixedFps && fixedFps->isChecked();
            if(needFixed && !fixedOn){
                pause();
                report(QString("CHECK %1: SKIP the engine refused fixed frame playback (syncPlaybackClock unchecked it) %2").arg(QString::fromLatin1(name),view()));
                return;
            }
            if(side>0)setView(f0+dd,f0+dd+S);else setView(f0-dd-S,f0-dd);
            const int lo=t->left,hi=t->left+t->span-1;
            const bool outside=f0<lo || f0>hi;
            const int clamped=qBound(0,f0>hi?hi:(f0<lo?lo:f0),qMax(0,s.count-1));
            const QString before=view();
            pause();
            const int expect=expectClamp?clamped:f0;
            const bool ok=outside && !running && s.frame==expect && (!expectClamp || clamped!=f0);
            report(QString("CHECK %1: %2 head %3->%4 expect %5 (%6) visible [%7,%8] outside=%9 before %10 after %11")
                   .arg(QString::fromLatin1(name),verdict(ok)).arg(f0).arg(s.frame).arg(expect)
                   .arg(expectClamp?QString("clamped to the nearest visible edge"):QString("unchanged"))
                   .arg(lo).arg(hi).arg(int(outside)).arg(before,view()));
        };
        auto finish=[&]{
            if(finished)return false;
            finished=true;
            if(running)pause();
            if(t->review.second>t->review.first){t->review={0,0};reviewReturn=-1;}
            setFixed(origFixed);
            setSnap(origSnap);
            if(t->mode!=origMode)restoreMode(origMode);
            setLock(origLocked);
            seek(origFrame);
            if(origFitted)t->fitMovie();
            else{t->span=t->boundSpan(origSpan);t->left=t->boundLeft(origLeft,t->span);t->lastHeadFrame=s.frame;t->update();}
            const bool snapOk=t->snapToFrame==origSnap && settings.value("Timeline/SnapToFrame",true).toBool()==origSnap;
            const bool lockOk=t->locked==origLocked && headLock->isChecked()==origLocked && settings.value("headIsLocked",true).toBool()==origLocked;
            const bool fixedOk=!fixedFps || fixedFps->isChecked()==origFixed;
            report(QString("CHECK settings_restored: %1 snap=%2/%3 locked=%4/%5 fixedFps=%6/%7 mode=%8/%9 head=%10/%11 %12")
                   .arg(verdict(snapOk && lockOk && fixedOk && t->mode==origMode && s.frame==origFrame))
                   .arg(int(t->snapToFrame)).arg(int(origSnap)).arg(int(t->locked)).arg(int(origLocked))
                   .arg(int(fixedFps && fixedFps->isChecked())).arg(int(origFixed)).arg(t->mode).arg(origMode)
                   .arg(s.frame).arg(origFrame).arg(view()));
            dismiss("end");
            report(QString("CHECK no_modal_left: %1").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget())));
            report("DONE");
            return false;
        };
        if(finished)return false;
        dismiss(QString("phase%1").arg(phase));

        // Phase 0: baseline; pick the longest shot and its middle frame; Clip
        // Editor, head unlocked, Fixed FPS off, Snap To Frame on.
        if(phase==0){
            pause();
            origMode=t->mode;origLeft=t->left;origSpan=t->span;origFitted=t->movieFitted();origFrame=s.frame;
            origSnap=t->snapToFrame;origFixed=fixedFps && fixedFps->isChecked();origLocked=t->locked;
            report(QString("INFO start %1 count=%2 fps=%3 snapAction=%4 fitted=%5").arg(view()).arg(s.count).arg(s.fps)
                   .arg(snapAction()?snapAction()->objectName():QString("<none>")).arg(int(origFitted)));
            for(const auto &c:s.clips)if(!c.lane && c.end>c.begin && c.end-c.begin>shotEnd-shotBegin){shotBegin=c.begin;shotEnd=c.end;shotName=c.name;}
            const int len=shotEnd-shotBegin;
            if(len<20 || s.count<20){report(QString("CHECK fixture_shot: FAIL longest shot has %1 frames (need 20)").arg(len));return finish();}
            h=qBound(0,shotBegin+len/2,s.count-1);
            dd=qBound(2,len/8,100);
            S=qBound(10,len/4,400);
            report(QString("INFO shot '%1' [%2,%3) head=%4 offset=%5 viewSpan=%6").arg(shotName).arg(shotBegin).arg(shotEnd).arg(h).arg(dd).arg(S));
            if(t->mode)restoreMode(0);
            setLock(false);setFixed(false);setSnap(true);
            phase=1;return true;
        }

        // Phase 1: (1) head before the view clamps to its left edge.
        if(phase==1){
            if(!waited(600,600,true))return true;
            trial("clip_unlocked_clamps_to_left_edge",1,true,false);
            phase=2;return true;
        }

        // Phase 2: (1) head after the view clamps to its last visible frame; lock the head.
        if(phase==2){
            if(!waited(400,400,true))return true;
            trial("clip_unlocked_clamps_to_right_edge",-1,true,false);
            setLock(true);
            phase=3;return true;
        }

        // Phase 3: (2) Lock Head in the Clip Editor: unchanged; to Motion (lock still on).
        if(phase==3){
            if(!waited(400,400,true))return true;
            report(QString("INFO lock on %1").arg(view()));
            trial("clip_locked_unchanged",1,false,false);
            restoreMode(1);
            phase=4;return true;
        }

        // Phase 4: (3) Motion Editor overrides the lock: clamps (both sides).
        if(phase==4){
            if(!waited(600,600,true))return true;
            report(QString("INFO motion with lock %1 (expect locked=1 headLocked=0)").arg(view()));
            trial("motion_lock_overridden_clamps_left",1,true,false);
            phase=5;return true;
        }
        if(phase==5){
            if(!waited(400,400,true))return true;
            trial("motion_lock_overridden_clamps_right",-1,true,false);
            restoreMode(0);
            setLock(false);setSnap(false);
            phase=6;return true;
        }

        // Phase 6: (4) Snap To Frame off: unchanged.
        if(phase==6){
            if(!waited(600,600,true))return true;
            trial("snap_off_unchanged",1,false,false);
            setSnap(true);setFixed(true);
            phase=7;return true;
        }

        // Phase 7: (5) Engine Synced to Fixed FPS on: unchanged.
        if(phase==7){
            if(!waited(400,400,true))return true;
            trial("fixed_fps_unchanged",1,false,true);
            setFixed(false);
            phase=8;return true;
        }

        // Phase 8: (6) a review return goes back to where review began, no clamp.
        if(phase==8){
            if(!waited(400,400,true))return true;
            if(running)pause();
            seek(h);
            setView(h-S/2,h+S/2+1);
            const int back=s.frame;
            toggleReview();
            if(!running || t->review.second<=t->review.first){
                if(running)pause();
                report(QString("CHECK review_return_no_clamp: SKIP review did not start %1").arg(view()));
            }else{
                const int rf=s.frame;
                const int rb=t->review.first,re=t->review.second;
                setView(shotEnd+dd,shotEnd+dd+S);
                const int lo=t->left,hi=t->left+t->span-1;
                const bool outside=(back<lo || back>hi) && (rf<lo || rf>hi);
                const QString before=view();
                pause();
                const bool ok=outside && !running && s.frame==back && t->review.second<=t->review.first && reviewReturn==-1;
                report(QString("CHECK review_return_no_clamp: %1 review [%2,%3) started at %4 returned to %5 expect %6 visible [%7,%8] outside=%9 reviewReturn=%10 before %11 after %12")
                       .arg(verdict(ok)).arg(rb).arg(re).arg(rf).arg(s.frame).arg(back).arg(lo).arg(hi).arg(int(outside)).arg(reviewReturn)
                       .arg(before,view()));
            }
            phase=9;return true;
        }

        // Phase 9: (7) pause while already stopped: unchanged.
        if(phase==9){
            if(!waited(400,400,true))return true;
            if(running)pause();
            seek(h);
            const int f0=s.frame;
            setView(f0+dd,f0+dd+S);
            const int lo=t->left,hi=t->left+t->span-1;
            const bool outside=f0<lo || f0>hi;
            const QString before=view();
            pause();
            report(QString("CHECK stopped_pause_unchanged: %1 head %2->%3 visible [%4,%5] outside=%6 before %7 after %8")
                   .arg(verdict(outside && !running && s.frame==f0)).arg(f0).arg(s.frame).arg(lo).arg(hi).arg(int(outside)).arg(before,view()));
            return finish();
        }
        return finish();
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round300.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host300.lib').replace('qt_shell.obj','round300.obj').replace('sfm_widgets.dll','round300.dll').replace('sfm_widgets.map','round300.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round300.cpp > round300-build.log 2>&1 && link @round300.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round300.dll',dest)
  return True
 stage.modules=probe
 out=d/('round300-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST300']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH300']=width
 os.environ['PY300']=sys.executable
 fixture=Path(os.getenv('FRAME300',str(d/'round222-1797390542653996500/history.dmx')))
 os.environ['FRAME300']=str(fixture)
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','90']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round300.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
