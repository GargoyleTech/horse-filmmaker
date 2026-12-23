import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage312=0;
    static QString id312;
    static int depth312=0;
    auto path312=qEnvironmentVariable("SFM_TEST312");
    if(!path312.isEmpty() && !window->openRequested && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path312+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe312(stage312,report))return false;
        ++stage312;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host312.lib")
 assert src.count('    window->tick();')==1
 assert src.count('    friend bool QtPump(EditorRequest &);')==1
 Path('round312.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe312(int stage,std::function<void(QString)> report){
        // Round 312: Shift over the viewport while another widget has focus
        // focuses the viewport and starts the preview scrub (retail
        // viewport_area_r4.cpp OnKeyboardModifiersChanged). The hover scrub
        // warps the pointer and runs past the current shot. Real SendInput.
        static int phase=0,origFrame=0,anchor=-1,shotEnd=-1,moves=0;
        static QPoint start;
        static int shot0=-1;
        static QElapsedTimer clock;
        static bool finished=false,shiftDown=false;
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto waited=[&](int ms)->bool{if(!clock.isValid())clock.start();if(clock.elapsed()<ms)return false;clock.invalidate();return true;};
        // The probe process cannot take the Windows foreground, so Shift is delivered
        // through Qt to the focused widget (through the application filters), and
        // the pointer moves with SetCursorPos, which Windows reports as real moves.
        auto key=[&](bool down){
            auto to=QApplication::focusWidget();if(!to)to=this;
            QKeyEvent ev(down?QEvent::KeyPress:QEvent::KeyRelease,Qt::Key_Shift,down?Qt::ShiftModifier:Qt::NoModifier);
            QApplication::sendEvent(to,&ev);shiftDown=down;
        };
        auto move=[](int dx){QCursor::setPos(QCursor::pos()+QPoint(dx,0));};
        static QVector<Clip> clips0;
        struct Count:QObject{int moves=0,spont=0,leaves=0,focusOut=0;int lastPreview=-2;QWidget *tl=nullptr;QString log;
            bool eventFilter(QObject*,QEvent *e)override{
                if(e->type()==QEvent::MouseMove){++moves;if(e->spontaneous())++spont;}
                if(e->type()==QEvent::Leave){++leaves;log+=QString("leave@%1 ").arg(moves);}
                if(e->type()==QEvent::FocusOut){++focusOut;log+=QString("focusout@%1 ").arg(moves);}
                return false;}};
        static Count *counter=nullptr;
        if(!counter){counter=new Count;viewport->installEventFilter(counter);}
        auto finish=[&]{
            if(finished)return false;
            finished=true;
            if(shiftDown)key(false);
            if(running)pause();
            if(!clips0.isEmpty())s.clips=clips0;
            seek(origFrame);
            report("DONE");
            return false;
        };
        if(finished)return false;
        if(phase==0){
            origFrame=s.frame;shot0=-2;
            if(running)pause();
            clips0=s.clips;
            seek(160);
            activateWindow();raise();
            {
                HWND me=reinterpret_cast<HWND>(winId()),fg=GetForegroundWindow();
                DWORD other=GetWindowThreadProcessId(fg,nullptr),mine=GetCurrentThreadId();
                if(fg!=me && other!=mine)AttachThreadInput(mine,other,TRUE);
                BringWindowToTop(me);SetForegroundWindow(me);SetFocus(me);
                if(fg!=me && other!=mine)AttachThreadInput(mine,other,FALSE);
            }
            timeline->setFocus(Qt::OtherFocusReason);
            start=viewport->mapToGlobal(viewport->rect().center());
            QCursor::setPos(start);
            report(QString("INFO start frame=%1 count=%2 active=%3").arg(origFrame).arg(s.count).arg(int(isActiveWindow())));
            phase=1;return true;
        }
        if(phase==1){
            if(!waited(1500))return true;
            if(s.frame!=160){seek(160);return true;}
            QCursor::setPos(start);
            phase=9;return true;
        }
        if(phase==9){
            if(!waited(400))return true;
            for(const auto &clip:s.clips)if(!clip.lane && clip.begin<=s.frame && s.frame<clip.end)shotEnd=clip.end-1;
            auto f=QApplication::focusWidget();
            report(QString("INFO before frame=%1 shotEnd=%2 focus=%3 underCursor=%4 viewportFocus=%5").arg(s.frame).arg(shotEnd)
                   .arg(f?QString(f->metaObject()->className()):"none").arg(int(QApplication::widgetAt(QCursor::pos())==viewport)).arg(int(viewport->hasFocus())));
            {QString chain;for(QWidget *w=QApplication::widgetAt(QCursor::pos());w;w=w->parentWidget())chain+=QString(w->metaObject()->className())+"/"+w->objectName()+" < ";
             report(QString("INFO cursor=%1,%2 vpGlobal=%3,%4 %5x%6 visible=%7 chain=%8").arg(QCursor::pos().x()).arg(QCursor::pos().y()).arg(viewport->mapToGlobal(QPoint()).x()).arg(viewport->mapToGlobal(QPoint()).y()).arg(viewport->width()).arg(viewport->height()).arg(int(viewport->isVisible())).arg(chain));}
            // 64-final: the scrub restores the pointer to where Shift was pressed;
            // the cursor can drift from the phase-0 viewport centre before this.
            start=QCursor::pos();
            key(true);
            phase=2;return true;
        }
        if(phase==2){
            if(!waited(400))return true;
            {auto f=QApplication::focusWidget();report(QString("INFO after shift: fg=%1 qtShift=%2 async=%3 focus=%4").arg(int(GetForegroundWindow()==reinterpret_cast<HWND>(window()->winId()))).arg(int(bool(QApplication::queryKeyboardModifiers()&Qt::ShiftModifier))).arg(int(bool(GetAsyncKeyState(VK_SHIFT)&0x8000))).arg(f?QString(f->metaObject()->className()):"none"));}
            report(QString("CHECK shift_focuses_viewport: %1 viewportFocus=%2").arg(verdict(viewport->hasFocus())).arg(int(viewport->hasFocus())));
            anchor=timeline->viewPreview;shot0=s.shotId;
            report(QString("CHECK shift_starts_preview: %1 viewPreview=%2").arg(verdict(anchor>=0)).arg(anchor));
            if(anchor<0)return finish();
            phase=3;return true;
        }
        if(phase==3){
            if(!waited(60))return true;
            move(150);
            if(moves==0 || moves==3)report(QString("INFO step %1 preview=%2 pos=%3 moves=%4 spont=%5").arg(moves).arg(timeline->viewPreview).arg(QCursor::pos().x()).arg(counter->moves).arg(counter->spont));
            // Enough 150px steps to travel past the viewport's width, whatever the window size.
            if(++moves<qMax(8,viewport->width()/150+2))return true;
            phase=4;return true;
        }
        if(phase==4){
            if(!waited(400))return true;
            const int v=timeline->viewPreview;
            report(QString("INFO moves=%1 spontaneous=%2 leaves=%3 focusOut=%4 log=%5 active=%6 focus=%7").arg(counter->moves).arg(counter->spont).arg(counter->leaves).arg(counter->focusOut).arg(counter->log).arg(int(viewport->isActiveWindow())).arg(int(viewport->hasFocus())));
            report(QString("CHECK scrub_passes_shot_end: %1 anchor=%2 preview=%3 shotEnd=%4 count=%5").arg(verdict(v>shotEnd)).arg(anchor).arg(v).arg(shotEnd).arg(s.count));
            report(QString("CHECK scrub_exceeds_viewport_width: %1 travelled=%2 width=%3").arg(verdict(v-anchor>viewport->width() || v==s.count-1)).arg(v-anchor).arg(viewport->width()));
            report(QString("CHECK shot_kept_during_preview: %1 shot=%2 start=%3").arg(verdict(s.shotId==shot0)).arg(s.shotId).arg(shot0));
            report(QString("CHECK other_shot_rendered: %1 edgeFrame=%2x%3").arg(verdict(!viewport->edgeFrame.isNull())).arg(viewport->edgeFrame.width()).arg(viewport->edgeFrame.height()));
            report(QString("CHECK pointer_stays_in_viewport: %1").arg(verdict(QRect(viewport->mapToGlobal(QPoint()),viewport->size()).contains(QCursor::pos()))));
            key(false);
            phase=5;return true;
        }
        if(phase==5){
            if(!waited(500))return true;
            report(QString("CHECK release_ends_preview: %1 viewPreview=%2").arg(verdict(timeline->viewPreview<0)).arg(timeline->viewPreview));
            report(QString("CHECK release_keeps_head: %1 frame=%2").arg(verdict(s.frame==160)).arg(s.frame));
            report(QString("CHECK pointer_restored: %1 pos=%2,%3 start=%4,%5").arg(verdict((QCursor::pos()-start).manhattanLength()<=2))
                   .arg(QCursor::pos().x()).arg(QCursor::pos().y()).arg(start.x()).arg(start.y()));
            // Shift away from the viewport must not steal focus.
            timeline->setFocus(Qt::OtherFocusReason);
            QCursor::setPos(timeline->mapToGlobal(timeline->rect().center()));
            phase=6;return true;
        }
        if(phase==6){
            if(!waited(400))return true;
            key(true);
            phase=7;return true;
        }
        if(phase==7){
            if(!waited(400))return true;
            report(QString("CHECK shift_elsewhere_no_steal: %1 viewportFocus=%2 viewPreview=%3").arg(verdict(!viewport->hasFocus() && timeline->viewPreview<0))
                   .arg(int(viewport->hasFocus())).arg(timeline->viewPreview));
            key(false);
            phase=8;return true;
        }
        if(phase==8){
            if(!waited(300))return true;
            return finish();
        }
        return finish();
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round312.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host312.lib').replace('qt_shell.obj','round312.obj').replace('sfm_widgets.dll','round312.dll').replace('sfm_widgets.map','round312.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round312.cpp > round312-build.log 2>&1 && link @round312.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round312.dll',dest)
  return True
 stage.modules=probe
 out=d/('round312-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST312']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH312']=width
 os.environ['PY312']=sys.executable
 fixture=Path(os.getenv('FRAME312',str(d/'round222-1797390542653996500/history.dmx')))
 os.environ['FRAME312']=str(fixture)
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','90']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round312.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
