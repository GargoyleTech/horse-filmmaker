// Per-shot levels. A film shot's DmeFilmClip.mapname names its level (empty:
// the session level). With Options > "load each shot's level" on, moving onto
// a shot of another level holds the prior shot's frame, has the host change
// level, then carries on: playback resumes, an export renders the next frame.
// A level load blocks the engine thread, so no QtPump runs while it happens.

static int shotAt(int frame){
    for(int i=0;i<s.clips.size();++i){
        const Clip &c=s.clips[i];
        if(!c.lane && !c.state.muted && c.begin<=frame && frame<c.end)return i;
    }
    return -1;
}
static bool onLiveLevel(int frame){
    const int i=shotAt(frame);
    return i>=0 && SessionMaps::same(SessionMaps::levelFor(s.clips[i]),SessionMaps::live());
}
// The frame to keep on screen: the last one of the prior shot in the direction
// of travel when that shot is on the loaded level, else the frame shown now.
int heldShotFrame(int index)const{
    const Clip &c=s.clips[index];
    if(shown>=c.begin && shown<c.end)return shown;
    const bool forward=running?!reversePreview:shown<c.begin;
    const int prior=forward?c.begin-1:c.end;
    if(prior>=0 && prior<s.count && onLiveLevel(prior))return prior;
    return shown;
}
bool shotFrameHeld=false;
QString levelWarning;       // kept on the status bar over refine progress
// Keep the host from evaluating a frame that belongs to another level.
void holdShotFrame(EditorRequest &request,int frame){
    if(frame>=0)request.frame=frame;
    request.edgeClip=nullptr;request.previewElement=nullptr;
    request.refine=request.rebuildingThumbnail=false;
    shotFrameHeld=true;     // QtPump drops the edge preview's identity
}
void loadGateLevel(){
    using namespace SessionMaps;
    gate.phase=Gate::Load;gate.since.restart();
    autoLevel=same(gate.level,s.map)?QString():gate.level;
    reloadRequested=true;++s.revision;
    if(movie)movie->waitedForLevel();
    statusBar()->showMessage(tr("Loading level %1...").arg(gate.level));
    scriptAppSignal("LevelLoadingStarted");
    // Paint now: the host loads the level before Qt runs again.
    for(auto *view:{viewport,secondary})if(view && view->isVisible())view->repaint();
}
// Called from QtPump once the clock has advanced and before the host reads
// the request and QtRequestedMap().
void serviceShotLevels(EditorRequest &request){
    using namespace SessionMaps;
    const bool exporting=movie!=nullptr;
    if(gate.phase!=Gate::Idle && (!gOptions.autoLoadShotMaps || gate.exporting!=exporting ||
       take || inGame || openRequested))gate=Gate();
    if(pinNext){
        const int i=shotAt(s.frame);
        pinned=i<0?QString():s.clips[i].id;pinNext=false;
    }
    if(!gOptions.autoLoadShotMaps || take || inGame || openRequested || particleTool)return;

    if(gate.phase==Gate::Present){
        // Scrubbed or played on elsewhere: judge the new position instead.
        if(!exporting && (s.frame!=gate.target || running))gate=Gate();
        else if(shown!=gate.held && gate.since.elapsed()<1000){holdShotFrame(request,gate.held);return;}
        else{loadGateLevel();holdShotFrame(request,gate.held);return;}
    }
    if(gate.phase==Gate::Load){
        if(reloadRequested || QtMapLoadState(live().toLocal8Bit().constData())!=0){
            if(gate.since.elapsed()<90000){
                if(!exporting)holdShotFrame(request,gate.held);
                return;
            }
            const QString level=gate.level;
            autoFailed.insert(level.toLower());gate=Gate();
            if(exporting){request.exporting=false;finishMovie(tr("Timed out loading level %1.").arg(level));}
            else statusBar()->showMessage(tr("Timed out loading level %1.").arg(level),8000);
            return;
        }
        gate.phase=Gate::Arrive;gate.since.restart();
        if(movie)movie->waitedForLevel();
    }
    if(gate.phase==Gate::Arrive){
        if(!exporting && !running && s.frame==gate.target && shown!=s.frame && gate.since.elapsed()<5000)return;
        const Gate done=gate;gate=Gate();
        statusBar()->clearMessage();
        if(!exporting && done.resume && !running && s.frame==done.target){
            timeline->review=done.review;reviewReturn=done.reviewReturn;
            startShuttle(done.rate);
        }
        return;
    }

    static QElapsedTimer dwell;
    static int dwellFrame=-1;
    int frame=s.frame;
    if(exporting){
        // Frames still in the readback queue belong to the loaded level.
        if(movie->pendingReadback>=0 || movie->next>=movie->stop)return;
        frame=movie->cuts.source(movie->next);
    }else if(!levelLoaded || unloadRequested || reloadRequested)return;
    const int i=shotAt(frame);
    if(i>=0 && s.clips[i].id!=pinned)pinned.clear();
    const QString want=i<0?QString():levelFor(s.clips[i]);
    const bool stay=i<0 || same(want,live()) || (!exporting && s.clips[i].id==pinned);
    // A trim or a view preview can ask for a frame of a shot elsewhere.
    auto guardPreview=[&]{
        if(exporting || (request.frame==s.frame && !request.edgeClip))return;
        const int j=shotAt(request.frame);
        if(j>=0 && !same(levelFor(s.clips[j]),live()))holdShotFrame(request,shown);
    };
    if(stay){dwellFrame=-1;guardPreview();return;}
    if(!exporting){
        // Another gesture owns the view: decide once it ends.
        if(scriptRunning || request.edgeClip || QApplication::activeModalWidget()){guardPreview();return;}
        // Scrubbing across several shots loads only where the head rests.
        if(!running){
            if(dwellFrame!=s.frame || !dwell.isValid()){dwellFrame=s.frame;dwell.restart();}
            if(dwell.elapsed()<300){holdShotFrame(request,heldShotFrame(i));return;}
        }
    }
    dwellFrame=-1;
    const bool failed=autoFailed.contains(want.toLower());
    if(failed || !valid(want)){
        const QString reason=tr("Shot '%1' uses level %2, which cannot be loaded.").arg(s.clips[i].name,want);
        autoFailed.insert(want.toLower());
        if(exporting){request.exporting=false;finishMovie(reason);}
        else if(!failed){
            pause();
            levelWarning=reason+" "+details(want);
            statusBar()->showMessage(levelWarning,10000);
        }
        return;
    }
    gate=Gate();
    gate.exporting=exporting;gate.level=want;
    if(!exporting){
        const Clip &c=s.clips[i];
        gate.resume=running;
        gate.held=heldShotFrame(i);
        if(running){
            // Resume from the cut, not from wherever the clock overshot to.
            const int target=qBound(0,reversePreview?c.end-1:c.begin,qMax(0,s.count-1));
            gate.rate=reversePreview?-qAbs(shuttle.rate):qAbs(shuttle.rate);
            // Set review aside: pause() would end it and move the head.
            gate.review=timeline->review;gate.reviewReturn=reviewReturn;
            timeline->review={0,0};
            pause();
            if(running){        // a held transport cannot be interrupted
                timeline->review=gate.review;gate=Gate();guardPreview();return;
            }
            reviewReturn=gate.reviewReturn;
            if(s.frame!=target){s.frame=target;scrubRequested=true;timeline->reveal();}
        }
        gate.target=s.frame;
    }
    gate.since.restart();
    if(gate.held>=0 && gate.held!=shown){
        gate.phase=Gate::Present;holdShotFrame(request,gate.held);
        return;
    }
    loadGateLevel();
    if(!exporting)holdShotFrame(request,gate.held);
}
// The GPU readback queue renders ahead. Stop it where the level changes.
int shotLevelStop(int stop)const{
    const int i=shotAt(s.frame);
    const QString level=i<0?SessionMaps::live():SessionMaps::levelFor(s.clips[i]);
    for(const Clip &c:s.clips)
        if(!c.lane && !c.state.muted && c.begin>s.frame && c.begin<stop &&
           !SessionMaps::same(SessionMaps::levelFor(c),level))stop=c.begin;
    return stop;
}
// Refuse an export up front instead of failing part way through it.
QString unavailableShotLevel(int first,int stop,const ExportCuts &cuts)const{
    if(!gOptions.autoLoadShotMaps)return {};
    for(const Clip &c:s.clips){
        if(c.lane || c.state.muted || c.end<=first || c.begin>=stop)continue;
        if(SessionMaps::same(SessionMaps::levelFor(c),SessionMaps::live()))continue;
        bool exported=cuts.spans.isEmpty();
        for(const auto &span:cuts.spans)exported|=c.begin<span.end && span.start<c.end;
        if(exported && !SessionMaps::valid(SessionMaps::levelFor(c)))
            return tr("Shot '%1' uses level %2, which cannot be loaded.").arg(c.name,SessionMaps::levelFor(c));
    }
    return {};
}
// A session (re)opened on a shot with its own level loads that level
// directly instead of the session level first. The host asks for
// QtRequestedMap() after the clips are registered.
void seedShotLevel(){
    using namespace SessionMaps;
    gate=Gate();
    if(!gOptions.autoLoadShotMaps)return;
    const int i=shotAt(s.frame);
    if(i<0)return;
    const QString want=levelFor(s.clips[i]);
    autoLevel=same(want,s.map) || !valid(want)?QString():want;
}
void applyShotLevel(const QStringList &ids,const QString &level){
    if(movie || take || inGame || openRequested || scriptRunning)return;
    if(!level.isEmpty() && !SessionMaps::valid(level)){
        QMessageBox::warning(this,tr("Change Shot Level"),SessionMaps::details(level));return;
    }
    QStringList changed;
    for(const Clip &c:s.clips)if(!c.lane && ids.contains(c.id) && c.level!=level)changed<<c.id;
    if(changed.isEmpty())return;
    pause();
    history.beginMacro(changed.size()>1?tr("Change %1 Shot Levels").arg(changed.size()):tr("Change Shot Level"));
    for(const auto &id:changed)submitField({QByteArray::fromHex(id.toLatin1()),"mapname"},level);
    history.endMacro();
    if(!level.isEmpty()){
        QStringList recent=settings.value("ShotLevels/Recent").toStringList();
        recent.removeAll(level);recent.prepend(level);
        while(recent.size()>6)recent.removeLast();
        settings.setValue("ShotLevels/Recent",recent);
    }
}
// The Load Map picker.
void chooseShotLevel(const QStringList &ids,const QString &current){
    pause();
    QString pick=current;
    if(pickSessionMap(this,settings,pick,current))applyShotLevel(ids,pick);
}
// "Change Shot Level" for the film shots among ids.
void shotLevelMenu(QMenu &menu,const QStringList &ids){
    QStringList shots;
    QString shared;
    bool mixed=false;
    for(const Clip &c:s.clips)if(!c.lane && ids.contains(c.id)){
        if(shots.isEmpty())shared=c.level;else if(shared!=c.level)mixed=true;
        shots<<c.id;
    }
    if(shots.isEmpty())return;
    const bool enabled=!movie && !take && !inGame && !openRequested;
    auto sub=menu.addMenu(tr("Change Shot Level"));
    sub->setEnabled(enabled);
    sub->addAction(mixed?tr("Level: (several)"):shared.isEmpty()?tr("Level: %1 (session)").arg(s.map):
        tr("Level: %1").arg(shared))->setEnabled(false);
    // Each action waits for the popup to close before it opens a dialog.
    auto choose=sub->addAction(tr("Choose Map..."));
    connect(choose,&QAction::triggered,this,[this,shots,current=mixed || shared.isEmpty()?s.map:shared]{
        QTimer::singleShot(0,this,[this,shots,current]{chooseShotLevel(shots,current);});
    });
    const auto recent=settings.value("ShotLevels/Recent").toStringList();
    if(!recent.isEmpty())sub->addSeparator();
    for(const QString &level:recent){
        auto action=sub->addAction(level);
        action->setCheckable(true);
        action->setChecked(!mixed && !level.compare(shared,Qt::CaseInsensitive));
        connect(action,&QAction::triggered,this,[this,shots,level]{
            QTimer::singleShot(0,this,[this,shots,level]{applyShotLevel(shots,level);});
        });
    }
    sub->addSeparator();
    auto inherit=sub->addAction(tr("Use Session Level (%1)").arg(s.map));
    inherit->setEnabled(mixed || !shared.isEmpty());
    connect(inherit,&QAction::triggered,this,[this,shots]{
        QTimer::singleShot(0,this,[this,shots]{applyShotLevel(shots,QString());});
    });
    // With automatic loading off the shot's level can still be viewed.
    if(!gOptions.autoLoadShotMaps && shots.size()==1){
        auto load=sub->addAction(tr("Load This Shot's Level"));
        connect(load,&QAction::triggered,this,[this,id=shots.first()]{
            QTimer::singleShot(0,this,[this,id]{loadShotLevel(id);});
        });
    }
}
void loadShotLevel(const QString &id){
    if(movie || take || inGame || openRequested)return;
    for(const Clip &c:s.clips)if(!c.lane && c.id==id){
        const QString want=SessionMaps::levelFor(c);
        if(!SessionMaps::valid(want)){
            QMessageBox::warning(this,tr("Change Shot Level"),SessionMaps::details(want));return;
        }
        if(SessionMaps::levelLoaded && SessionMaps::same(want,SessionMaps::live()))return;
        pause();
        SessionMaps::autoLevel=SessionMaps::same(want,s.map)?QString():want;
        SessionMaps::reloadRequested=true;++s.revision;
        statusBar()->showMessage(tr("Loading level %1...").arg(want),5000);
        return;
    }
}
