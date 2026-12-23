// The engine owns Valve001 and its message pump. Keep the Qt editor and
// the document alive while the engine receives input in its own window.
#include <commctrl.h>
#pragma comment(lib,"comctl32.lib")
namespace GameView {
    static HWND hwnd=nullptr;
    static bool exitRequested=false,armed=false,startRequested=false;
    static QLabel *monitor=nullptr;
    static void showMonitor(const QString &state,const QColor &color){
        if(!hwnd)return;
        if(!monitor){
            monitor=new QLabel(nullptr,Qt::Tool|Qt::FramelessWindowHint|Qt::WindowDoesNotAcceptFocus|Qt::WindowTransparentForInput);
            monitor->setAttribute(Qt::WA_ShowWithoutActivating);
            monitor->setAttribute(Qt::WA_TransparentForMouseEvents);
            monitor->setTextFormat(Qt::PlainText);monitor->setAlignment(Qt::AlignCenter);
            monitor->setMinimumWidth(260);
            SetWindowLongPtr((HWND)monitor->winId(),GWLP_HWNDPARENT,reinterpret_cast<LONG_PTR>(hwnd));
        }
        if(monitor->text()!=state){
            if(monitor->property("accent").toString()!=color.name()){
                monitor->setProperty("accent",color.name());
                monitor->setStyleSheet(QString("QLabel {background:#191a1e;color:#f3f3f3;border-left:5px solid %1;padding:6px 12px;font-weight:bold;}").arg(color.name()));
            }
            monitor->setText(state);monitor->adjustSize();
        }
        // On the first show Qt resizes the native window to its layout.
        // Read the new physical bounds before centering on the game.
        if(!monitor->isVisible())monitor->show();
        RECT r={};GetClientRect(hwnd,&r);
        POINT origin={};ClientToScreen(hwnd,&origin);
        auto h=reinterpret_cast<HWND>(monitor->winId());
        RECT bounds={};GetWindowRect(h,&bounds);
        int x=origin.x+(r.right-(bounds.right-bounds.left))/2,y=origin.y+12;
        if(bounds.left!=x || bounds.top!=y)
            SetWindowPos(h,nullptr,x,y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
    }
    static LONG_PTR style=0;
    static QString title,recordTitle;
    static QPoint cursor;
    // The backquote console. The engine's drop-down console is the editor's GameUI stub, so
    // Game Mode drops a second view of the editor Console (same log, history and command line)
    // over the top of the game. Backquote shows it and gives it the keyboard, which also frees
    // the mouse (the input system releases capture on focus loss); backquote again hides it and
    // hands the keyboard back to the game. The toggle is taken from the pump, not the subclass.
    static ConsolePanel *console=nullptr;
    static bool consoleRequested=false;
    static void hideConsole(bool refocusGame){
        if(!console || console->isHidden())return;
        console->hide();
        if(refocusGame && hwnd && IsWindow(hwnd)){SetForegroundWindow(hwnd);SetFocus(hwnd);}
    }
    static void placeConsole(){
        RECT r={};GetClientRect(hwnd,&r);
        POINT origin={};ClientToScreen(hwnd,&origin);
        int height=qMax(200,int(r.bottom*0.45));
        SetWindowPos(reinterpret_cast<HWND>(console->winId()),HWND_TOP,origin.x,origin.y,r.right,height,SWP_NOACTIVATE);
    }
    // Backquote and F11 in the Console, caught before Qt like the game window's keys: a Qt
    // window shortcut would need the Console to be the active window.
    static LRESULT CALLBACK consoleFilter(HWND h,UINT message,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
        if((message==WM_KEYDOWN || message==WM_KEYUP) && (w==VK_OEM_3 || w==VK_F11)){
            if(message==WM_KEYDOWN && !(l&(1LL<<30))){
                if(w==VK_F11){exitRequested=true;console->hide();}
                else consoleRequested=true;
            }
            return 0;
        }
        if(message==WM_CHAR && w=='`')return 0;
        if(message==WM_NCDESTROY)RemoveWindowSubclass(h,consoleFilter,id);
        return DefSubclassProc(h,message,w,l);
    }
    static void showConsole(){
        if(!hwnd)return;
        if(!console){
            console=new ConsolePanel;
            console->setWindowFlags(Qt::Tool|Qt::FramelessWindowHint);
            console->setWindowTitle(QObject::tr("Game Mode Console"));
            console->setAutoFillBackground(true);
            // The editor's panel does the appending; keep this view on the newest line.
            QObject::connect(consoleDocument,&QTextDocument::contentsChanged,console,[]{
                if(console->isVisible())console->output->verticalScrollBar()->setValue(console->output->verticalScrollBar()->maximum());
            });
            auto native=reinterpret_cast<HWND>(console->winId());
            SetWindowLongPtr(native,GWLP_HWNDPARENT,reinterpret_cast<LONG_PTR>(hwnd));
            SetWindowSubclass(native,consoleFilter,2,0);
        }
        console->show();placeConsole();
        console->output->verticalScrollBar()->setValue(console->output->verticalScrollBar()->maximum());
        console->raise();console->activateWindow();
        SetForegroundWindow(reinterpret_cast<HWND>(console->winId()));
        console->input->setFocus(Qt::ShortcutFocusReason);
    }
    static LRESULT CALLBACK filter(HWND h,UINT message,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
        if(armed && (message==WM_KEYDOWN || message==WM_KEYUP) && w==VK_F8){
            if(message==WM_KEYDOWN && !(l&(1LL<<30)))startRequested=true;
            return 0;
        }
        if(message==WM_CLOSE){exitRequested=true;return 0;}
        // Backquote opens the Console (above) instead of reaching the engine's key bindings.
        if((message==WM_KEYDOWN || message==WM_KEYUP) && w==VK_OEM_3){
            if(message==WM_KEYDOWN && !(l&(1LL<<30)))consoleRequested=true;
            return 0;
        }
        if(message==WM_CHAR && w=='`')return 0;
        if((message==WM_KEYDOWN || message==WM_KEYUP) && (w==VK_F11 || w==VK_ESCAPE)){
            if(message==WM_KEYDOWN && w==VK_ESCAPE && !(l&(1LL<<30))){
                auto closeLoadout=reinterpret_cast<int(*)()>(GetProcAddress(GetModuleHandleW(L"client.dll"),"SfmCloseTfLoadout"));
                if(closeLoadout && closeLoadout())return 0;
            }
            if(message==WM_KEYDOWN && !(l&(1LL<<30)))exitRequested=true;
            return 0;
        }
        if(message==WM_NCDESTROY){
            RemoveWindowSubclass(h,filter,id);hwnd=nullptr;exitRequested=true;
        }
        return DefSubclassProc(h,message,w,l);
    }
}
bool QtGameOpen(void *handle){
    using namespace GameView;
    HWND h=static_cast<HWND>(handle);
    if(!window || hwnd || !h || h!=engineWindow || !IsWindow(h) ||
       GetWindowThreadProcessId(h,nullptr)!=GetCurrentThreadId())return false;
    if(!SetWindowSubclass(h,filter,1,0))return false;
    hwnd=h;exitRequested=false;recordTitle.clear();
    wchar_t previous[1024]={};GetWindowTextW(h,previous,1024);
    title=QString::fromWCharArray(previous);
    style=GetWindowLongPtr(h,GWL_EXSTYLE);
    RECT rect={};GetWindowRect(h,&rect);
    int width=rect.right-rect.left,height=rect.bottom-rect.top;
    // Win32 positions use physical pixels. Qt screen geometry is logical.
    MONITORINFO monitor={sizeof(MONITORINFO)};
    auto owner=reinterpret_cast<HWND>(editorFrame->winId());
    if(!GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&monitor)){
        RemoveWindowSubclass(h,filter,1);hwnd=nullptr;return false;
    }
    const RECT &work=monitor.rcWork;
    int x=qMax(work.left,(work.left+work.right-width)/2);
    int y=qMax(work.top,(work.top+work.bottom-height)/2);
    cursor=QCursor::pos();
    SetWindowLongPtr(h,GWL_EXSTYLE,(style&~WS_EX_TOOLWINDOW)|WS_EX_APPWINDOW);
    SetWindowTextW(h,L"Source Filmmaker - Game Mode     [F11 to return to editor]");
    SetWindowPos(h,HWND_TOP,x,y,0,0,SWP_NOSIZE|SWP_FRAMECHANGED|SWP_SHOWWINDOW);
    if(IsIconic(h))ShowWindow(h,SW_RESTORE);
    SetForegroundWindow(h);SetFocus(h);
    window->setEnabled(false);
    // A background launch can activate a window locally before Windows
    // gives the process foreground input. Both mouse exports check focus.
    return IsWindowVisible(h) && GetActiveWindow()==h;
}
void QtGameStandby(){
    GameView::armed=true;GameView::startRequested=false;
    auto text=QObject::tr("READY     F8 to start     F11 to cancel");
    SetWindowTextW(GameView::hwnd,(LPCWSTR)text.utf16());
    GameView::showMonitor(text,QColor("#80badd"));
}
bool QtGameStartRequested(){
    bool start=GameView::startRequested;
    GameView::startRequested=false;
    return start;
}
bool QtGamePump(){
    // Both windows share a Win32 queue. ExcludeUserInputEvents would
    // sequester the game's key messages in Qt until the editor resumes.
    app->processEvents(QEventLoop::AllEvents,2);
    if(GameView::consoleRequested){
        GameView::consoleRequested=false;
        if(GameView::console && GameView::console->isVisible())GameView::hideConsole(true);
        else GameView::showConsole();
    }
    if(GameView::armed && GameView::monitor && !GameView::exitRequested)
        GameView::showMonitor(GameView::monitor->text(),QColor("#80badd"));
    // Focus loss and minimization do not end Game Mode. The input system
    // releases mouse capture on focus loss and resumes it when appropriate.
    return !GameView::exitRequested && GameView::hwnd && IsWindow(GameView::hwnd);
}
void QtGameClose(){
    using namespace GameView;
    armed=startRequested=consoleRequested=false;
    delete GameView::monitor;GameView::monitor=nullptr;
    delete GameView::console;GameView::console=nullptr;
    if(window)window->stopGameVoice();
    auto h=hwnd;
    if(window && window->inGame)window->setEnabled(true);
    if(h && IsWindow(h)){
        bool focused=GetForegroundWindow()==h;
        RemoveWindowSubclass(h,filter,1);
        ShowWindow(h,SW_HIDE);
        SetWindowLongPtr(h,GWL_EXSTYLE,style);
        SetWindowTextW(h,(LPCWSTR)title.utf16());
        if(window && !focused)SetActiveWindow((HWND)editorFrame->winId());
        if(focused && window){
            editorFrame->raise();editorFrame->activateWindow();
            QCursor::setPos(cursor);
        }
    }
    hwnd=nullptr;exitRequested=false;
    if(window){window->gameCommand=NoGameCommand;window->inGame=false;window->timeline->reveal();}
}
void QtGameStatus(const char *text){
    if(window)window->statusBar()->showMessage(utf(text),6500);
}
GameCommand QtGameCommand(CameraPose &pose,bool &setFov,bool &draw,GameRecordSettings &record){
    auto action=window->gameCommand;window->gameCommand=NoGameCommand;
    if(window->movie || window->take || window->openRequested || scriptRunning || QApplication::activeModalWidget())return NoGameCommand;
    if(action!=NoGameCommand && !SessionMaps::levelLoaded){
        window->statusBar()->showMessage(QObject::tr("Load a map before using game commands."),5000);
        return NoGameCommand;
    }
    draw=window->drawInGame->isChecked();setFov=window->teleportFov->isChecked();
    if(action==NoGameCommand)return action;
    if(action==EnterGame || action==RecordGameCamera)window->inGame=true;
    if(action==RecordGameCamera)record=window->recordSettings;
    pose=window->gamePose;
    return action;
}

void QtRecordSound(const GameSoundEvent &event){window->gameTracks.sounds.append(event);}
void QtRecordSample(const GameCameraSample &sample){window->gameSamples.append(sample);}
void QtRecordProgress(double time,int frames){
    if(!GameView::hwnd)return;
    auto &opt=window->recordSettings;
    window->tickGameVoice(frames);
    QString state=time<0?QObject::tr("Pre-roll %1 s").arg(-time,0,'f',1):
        opt.count && frames>=opt.count?QObject::tr("Post-roll %1 s").arg(qMax(0.,opt.count/opt.fps+opt.tail-time),0,'f',1):
        QObject::tr("REC %1 frames").arg(frames);
    GameView::armed=false;
    bool capturing=time>=0 && (!opt.count || frames<opt.count);
    auto label=capturing && opt.count?QObject::tr("REC   %1 / %2 frames").arg(frames).arg(opt.count):state;
    QString mic;
    if(window->gameVoiceRunning)mic=QObject::tr(" + MIC");
    else if(!window->gameVoiceError.isEmpty())mic=QObject::tr(" (microphone error)");
    state+=mic;label+=mic;
    if(window->gameVoiceRunning)label+=QString("  %1%").arg(qRound(100*window->gameVoiceInput.peak));
    GameView::showMonitor(label+QObject::tr("     F11 to stop"),QColor(capturing?"#ec5148":"#edbb61"));
    auto text=QString("Source Filmmaker - %1     [F11 to stop]").arg(state);
    if(GameView::recordTitle!=text){SetWindowTextW(GameView::hwnd,(LPCWSTR)text.utf16());GameView::recordTitle=text;}
}
void QtRecordEnd(bool keep,const char *error){if(window)window->finishGameTake(keep,error);}

template<class T> static void copyGameValues(QVector<T> &out,const QVector<T> &old,const T *data,int count){
    if(!count)return;
    size_t bytes=size_t(count)*sizeof(*data);
    if(old.size()==count && !memcmp(old.constData(),data,bytes))out=old;
    else{out.resize(count);memcpy(out.data(),data,bytes);}
}
void QtRecordTemp(const GameTempEvent &event){window->gameTracks.events.append(event);}
void QtRecordParticle(int id,int frame,const char *name,int seed,bool emitting,
                      int count,const GameEntityPose *points,const int *objects){
    auto &take=window->gameTracks;
    if(!take.particleIds.contains(id)){
        GameParticleTrack track;track.id=id;track.name=utf(name);track.seed=seed?seed:(id?id:1);
        take.particleIds[id]=take.particles.size();take.particles.append(track);
    }
    auto &keys=take.particles[take.particleIds.value(id)].keys;
    GameParticleKey k;k.frame=frame;k.emitting=emitting;
    const auto &last=keys.isEmpty()?k:keys.last();
    copyGameValues(k.points,last.points,points,count);
    copyGameValues(k.objects,last.objects,objects,count);
    keys.append(k);
}
void QtRecordEntity(const GameEntitySample &e){
    auto &tracks=window->gameTracks.entities;
    auto &indices=window->gameTracks.entityIds;
    if(!indices.contains(e.id)){
        indices[e.id]=tracks.size();
        GameEntityTrack t;t.id=e.id;
        t.path=QDir::fromNativeSeparators(utf(e.path));
        t.isSprite=e.sprite!=nullptr;
        t.name=t.isSprite?t.path:QFileInfo(t.path).completeBaseName()+"_"+QString::number(e.id);
        t.brush=e.brush;t.viewModel=e.viewModel;t.player=e.player;
        t.localPlayer=e.localPlayer;t.localAttachment=e.localAttachment;
        t.paintRgb=e.paintRgb;
        for(int i=0;i<e.paintedMaterialCount;++i)t.paintedMaterials.append(QByteArray(e.paintedMaterials[i]));
        if(e.weaponPaint && *e.weaponPaint && e.weaponMaterial && *e.weaponMaterial){
            t.weaponPaint=QByteArray(e.weaponPaint);
            t.weaponMaterial=QByteArray(e.weaponMaterial);
            t.weaponOverride=e.weaponOverride;
        }
        for(int i=0;i<e.bones;++i){t.boneNames<<utf(e.boneNames[i]);t.parents<<e.parents[i];}
        for(int i=0;i<e.flexCount;++i)t.flexNames<<utf(e.flexNames[i]);
        tracks.append(t);
    }
    auto &track=tracks[indices.value(e.id)];
    auto &keys=track.keys;
    GameEntityKey k;
    if(e.sprite)k.sprite=*e.sprite;
    if(e.portal && !e.sprite){k.portal=*e.portal;k.hasPortal=true;track.isPortal=true;}
    if(e.target){k.gaze=true;memcpy(k.target,e.target,sizeof(k.target));}
    k.frame=e.frame;k.visible=true;k.skin=e.skin;k.body=e.body;k.sequence=e.sequence;k.flags=e.flags;
    // Share unchanged pose arrays for prop-heavy maps. Missing frames
    // remain gaps, so despawns and later reappearances survive recording.
    const GameEntityKey &last=keys.isEmpty()?k:keys.last();
    copyGameValues(k.poses,last.poses,e.poses,e.bones+1);
    copyGameValues(k.flex,last.flex,e.flex,e.flexCount);
    keys.append(k);
}
