import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage303=0;
    static QString id303;
    static int depth303=0;
    auto path303=qEnvironmentVariable("SFM_TEST303");
    if(!path303.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path303+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe303(stage303,report))return false;
        ++stage303;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host303.lib")
 assert src.count('    window->tick();')==1
 assert src.count('    friend bool QtPump(EditorRequest &);')==1
 Path('round303.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe303(int stage,std::function<void(QString)> report){
        // Round 303: live check of the rounds 301-302 clip work (clip_edges.inl,
        // clip_snap.inl, clipview.inl, aux_clip_view.inl, aux_clip_controls.inl,
        // clip_controls.inl commitClipEdge). Hover hit codes at an abutting
        // film cut (GetInOutHit_197c50: 9,10,12,13,11) and on a shot body
        // (GetClipBodyHit_197c10: 14,15,16); real drags through synthesized
        // mouse events: In/Out Roll Roll, In/Out Scale Scale, body Shift+Ctrl
        // slip and Shift+Ctrl+Alt scale; a Shift+Alt slide of the middle of
        // three FX clips; Cut/Copy/Paste/Delete clip menu captions; Add Clip
        // to Track at the playhead; snap descriptions. Every edit is undone
        // and checked; nothing is saved. A fixture without an abutting cut
        // gets one from Split Clips at a shot's middle (undone at the end).
        Q_UNUSED(stage);
        static int phase=0,depth=0;
        static bool finished=false,pending=false,bladed=false,createdGroup=false,createdTrack=false,fxMade=false,hasSound=false;
        static QElapsedTimer clock,pendingClock;
        static QString outId,inId,fxTrack,newGroup,oldUndo,dragStatus,fixturePath;
        static QStringList origIds,groups0,fxIds,laneBefore;
        static QMap<QString,ClipState> baseStates;
        static QMap<QString,float> baseScales;
        static QVector<ClipState> fxBase;
        static void *oldFilm=nullptr;
        static int origFrame=0,origMode=0,origLeft=0,origSpan=1,origScroll=0;
        static int fxFirst=-1,fxLen=0,fxShotB=0,fxShotE=0,addHead=-1,addClick=-1;
        static double expectScale=0;
        static bool origFitted=false;
        // The shot Split Clips cut in two (phase 0), checked whole in phase 90.
        static QString origShotId;
        static ClipState origShotState;
        static float origShotScale=0;
        static int origShots=-1;
        static bool splitMade=false;
        // The cleanup step phase 80 started; its flag clears only once
        // phase 81 sees the undo happen.
        static bool *cleanupFlag=nullptr;
        static QString cleanupLabel;
        static qint64 fixtureSize=-1,fixtureTime=-1;
        // Owned by qApp, not this Editor: structural edits and their undo
        // reload the session and replace the Editor (see round297).
        static QPointer<QTimer> watch;
        static QStringList boxes,answers,pickerLabels;
        static QList<QStringList> menus;
        static QString menuTarget,pickLabel;
        static bool answerInput=false;
        static QPointer<QMenu> lastMenu;
        if(finished)return false;
        // A menu or modal opened by this probe runs a nested event loop that
        // can reach this hook again: never act from inside one.
        if(depth)return true;
        struct Depth{int &d;explicit Depth(int &x):d(x){++d;}~Depth(){--d;}} guard(depth);
        if(pending){
            if(pendingClock.elapsed()<20000)return true;
            report("NOTE a scheduled menu or picker did not return within 20 s; closing what is open");
            if(auto m=QApplication::activePopupWidget())m->close();
            if(auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget()))dlg->reject();
            pending=false;
        }
        auto t=timeline;
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto undoText=[&]()->QString{refreshEditMenu();return undoClipAction?undoClipAction->text():QString();};
        auto changed=[&]{return s.film!=oldFilm || undoText()!=oldUndo;};
        auto mark=[&]{oldFilm=s.film;oldUndo=undoText();};
        // Returns true once at least minMs passed and either done or maxMs passed.
        auto waited=[&](int minMs,int maxMs,bool done)->bool{
            if(!clock.isValid())clock.start();
            const qint64 e=clock.elapsed();
            if(e<minMs || (!done && e<maxMs))return false;
            clock.invalidate();return true;
        };
        auto byId=[&](const QString &id)->int{for(int i=0;i<s.clips.size();++i)if(s.clips[i].id==id)return i;return -1;};
        auto stateOf=[&](const QString &id)->ClipState{const int i=byId(id);return i<0?ClipState{}:s.clips[i].state;};
        auto scaleOf=[&](const QString &id)->float{const int i=byId(id);return i<0?0.f:s.clips[i].ref.scale;};
        auto st=[](const ClipState &a){return QString("[start=%1 dur=%2 off=%3]").arg(a.start).arg(a.duration).arg(a.offset);};
        auto sameScale=[](double a,double b,double rel){return qAbs(a-b)<=rel*qMax(1e-6,qMax(qAbs(a),qAbs(b)));};
        auto snapshot=[&](const QStringList &ids){
            baseStates.clear();baseScales.clear();
            for(const auto &id:ids){baseStates[id]=stateOf(id);baseScales[id]=scaleOf(id);}
        };
        auto restored=[&]()->bool{
            for(auto it=baseStates.cbegin();it!=baseStates.cend();++it){
                const int i=byId(it.key());
                if(i<0 || s.clips[i].state!=it.value() || !sameScale(s.clips[i].ref.scale,baseScales.value(it.key()),1e-6))return false;
            }
            return true;
        };
        auto pairText=[&]{
            return QString("out=%1 scale=%2 in=%3 scale=%4").arg(st(stateOf(outId))).arg(scaleOf(outId),0,'g',9)
                .arg(st(stateOf(inId))).arg(scaleOf(inId),0,'g',9);
        };
        auto laneOf=[&](const QString &id)->int{
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)if(it->kind==2 && it->id==id)return it.key();
            return -1;
        };
        auto laneIds=[&](int lane){
            QStringList out;
            auto it=s.tracks.constFind(lane);
            if(it!=s.tracks.cend())for(const auto &c:it->elements)out<<c.id;
            return out;
        };
        auto auxIndexOf=[&](int lane,const QString &id)->int{
            auto it=s.tracks.constFind(lane);
            if(it==s.tracks.cend())return -1;
            for(int n=0;n<int(it->elements.size());++n)if(it->elements[n].id==id)return n;
            return -1;
        };
        auto auxState=[&](int lane,const QString &id)->ClipState{
            const int n=auxIndexOf(lane,id);
            return n<0?ClipState{}:s.tracks.value(lane).elements[n].state;
        };
        auto mouse=[&](QEvent::Type type,QPoint pt,Qt::MouseButton button,Qt::MouseButtons buttons,Qt::KeyboardModifiers mods){
            QMouseEvent ev(type,QPointF(pt),QPointF(timeline->mapToGlobal(pt)),button,buttons,mods);
            QCoreApplication::sendEvent(timeline,&ev);
        };
        // Press, two moves and release with the same modifiers; the status
        // text of the active operation is read before the release.
        auto drag=[&](QPoint from,int dx,Qt::KeyboardModifiers mods){
            dragStatus.clear();
            mouse(QEvent::MouseButtonPress,from,Qt::LeftButton,Qt::LeftButton,mods);
            mouse(QEvent::MouseMove,from+QPoint(dx/2,0),Qt::NoButton,Qt::LeftButton,mods);
            mouse(QEvent::MouseMove,from+QPoint(dx,0),Qt::NoButton,Qt::LeftButton,mods);
            dragStatus=timeline->hoverStatus;
            mouse(QEvent::MouseButtonRelease,from+QPoint(dx,0),Qt::LeftButton,Qt::NoButton,mods);
        };
        auto endHover=[&]{timeline->hookHoverModifiers(false);timeline->showHitStatus(QString());timeline->unsetCursor();};
        auto sameCursor=[&](int hit){
            const QCursor c=timeline->cursor();
            if(!hit)return c.shape()==Qt::OpenHandCursor;
            const QCursor e=timeline->timelineCursor(hit);
            if(e.shape()!=Qt::BitmapCursor)return c.shape()==e.shape();
            return c.shape()==Qt::BitmapCursor && c.pixmap().cacheKey()==e.pixmap().cacheKey() && c.hotSpot()==e.hotSpot();
        };
        auto setView=[&](int a,int b){timeline->setTimeRange(qMax(0,a),qMin(qMax(1,s.count),qMax(a+1,b)),0);timeline->lastHeadFrame=s.frame;timeline->update();};
        auto rowY=[&](int i,int px)->int{
            int y0=-1,y1=-1;
            for(int y=timeline->clipTop();y<timeline->clipBottom();++y)if(timeline->clipAt(QPoint(px,y))==i){if(y0<0)y0=y;y1=y;}
            return y0<0?-1:(y0+y1)/2;
        };
        // The widest pair of film clips sharing a cut on one track.
        auto findPair=[&]()->bool{
            int best=-1,bestLen=0;
            for(int i=0;i<s.clips.size();++i){
                const auto &a=s.clips[i];
                if(a.lane)continue;
                const int n=neighbour(i,1);
                if(n<0 || s.clips[n].lane || a.state.end()!=s.clips[n].state.start)continue;
                const int len=qMin(a.end-a.begin,s.clips[n].end-s.clips[n].begin);
                if(len>bestLen){bestLen=len;best=i;}
            }
            if(best<0 || bestLen<8)return false;
            outId=s.clips[best].id;inId=s.clips[neighbour(best,1)].id;
            return true;
        };
        // Frames the pair across the strip; returns the incoming shot's
        // first hittable pixel (FindAdjacentClipAt_1667a0 margin) and its
        // geometry, or an error.
        auto cutPoint=[&](QPoint &pt,int &inStart,int &inEnd)->QString{
            const int o=byId(outId),n=byId(inId);
            if(o<0 || n<0)return "the shots at the cut are missing";
            const Clip b=s.clips[o],a=s.clips[n];
            const int pad=qMax(1,(a.end-b.begin)/10);
            setView(b.begin-pad,a.end+pad);
            inStart=timeline->x(timeline->clipEdgeFrame(a,a.state.start));
            inEnd=timeline->x(timeline->clipEdgeFrame(a,a.state.end()));
            const int width=inEnd-inStart;
            const int px=inStart+(width>25?2:0);
            const int y=rowY(n,px);
            if(y<0)return QString("incoming shot not hittable at x=%1 [%2,%3) size=%4x%5").arg(px).arg(inStart).arg(inEnd).arg(timeline->width()).arg(timeline->height());
            const EditKind kind=timeline->hitAction(n,px,Qt::NoModifier);
            if(kind!=RollStart)return QString("hitAction at x=%1 is %2, not RollStart (width %3 px)").arg(px).arg(int(kind)).arg(width);
            pt=QPoint(px,y);
            return {};
        };
        struct HoverCase{const char *name;QPoint at;Qt::KeyboardModifiers mods;int hit;const char *text;};
        auto runHover=[&](const QString &group,int index,const QVector<HoverCase> &cases)->int{
            int passed=0;
            for(const auto &k:cases){
                const int code=timeline->clipHitMode(s.clips[index],timeline->hitAction(index,k.at.x(),k.mods),k.mods);
                mouse(QEvent::MouseMove,k.at,Qt::NoButton,Qt::NoButton,k.mods);
                const QString want=QString::fromLatin1(k.text);
                const bool ok=code==k.hit && timeline->hoverStatus==want && sameCursor(k.hit);
                passed+=ok;
                report(QString("CHECK %1_%2: %3 hit=%4 (expect %5) status='%6' (expect '%7') cursorShape=%8 bar='%9'")
                       .arg(group,QString::fromLatin1(k.name),verdict(ok)).arg(code).arg(k.hit).arg(timeline->hoverStatus,want)
                       .arg(int(timeline->cursor().shape())).arg(statusBar()->currentMessage()));
            }
            endHover();
            return passed;
        };
        // Cut, Copy, Paste and Delete in that order (CreateActions 0x175e70).
        auto captionsOk=[](const QStringList &m)->bool{
            const int c=int(m.indexOf(QString("Cut")));
            return c>=0 && c+3<m.size() && m[c+1]=="Copy" && m[c+2]=="Paste" && (m[c+3]=="Delete" || m[c+3]=="Delete (Close Gap)");
        };
        // The aux clip n on lane under the strip: a body pixel below the
        // 21 px track header, scrolling the clip area if needed.
        auto locateAux=[&](int lane,int n,QPoint &pt,QRect &rect)->QString{
            setView(fxFirst-fxLen,fxFirst+4*fxLen);
            auto it=s.tracks.constFind(lane);
            if(it==s.tracks.cend() || n<0 || n>=int(it->elements.size()))return "effects clip missing";
            if(it->collapsed)return "effects track is collapsed";
            const Clip c=it->elements[n];
            auto scan=[&]()->bool{
                for(const auto &r:timeline->laneRows()){
                    if(r.lane!=lane)continue;
                    int y0=-1,y1=-1,top0=0;
                    for(int y=qMax(r.top+21,timeline->clipTop());y<qMin(r.top+r.h,timeline->clipBottom());++y){
                        int top=0;
                        if(timeline->laneAt(y,&top)!=lane)continue;
                        const QRect box=timeline->auxRect(c,top,c.state);
                        if(timeline->auxAt(lane,top,QPoint(box.center().x(),y))!=n)continue;
                        if(y0<0){y0=y;top0=top;}
                        y1=y;
                    }
                    if(y0<0)continue;
                    rect=timeline->auxRect(c,top0,c.state);
                    pt=QPoint(rect.center().x(),(y0+y1)/2);
                    return true;
                }
                return false;
            };
            if(scan())return {};
            if(auto bar=timeline->clipScroll)for(int v=0;v<=bar->maximum();v+=10){bar->setValue(v);timeline->update();if(scan())return {};}
            QStringList rows;for(const auto &r:timeline->laneRows())rows<<QString("%1@%2+%3").arg(r.lane).arg(r.top).arg(r.h);
            return QString("lane %1 not on screen rows=[%2]").arg(lane).arg(rows.join(" "));
        };
        // Three abutting default Viewport FX clips on lane in one undo step
        // (the CreateClipOfType write of round297's createFx).
        auto create3=[&](int lane)->QString{
            using namespace SessionFile;
            if(movie || openRequested)return "busy";
            const auto track=s.tracks.constFind(lane);
            if(track==s.tracks.cend() || track->kind!=2)return QString("lane %1 is not an effects track").arg(lane);
            const auto &binding=track->binding.base;
            if(!binding.film || !binding.tick)return "effects track has no film binding";
            const QString trackId=track->id,groupId=track->groupKey;
            const QString ownerId=timeline->groupInfo(groupId).parent;
            int ticks[4];
            for(int k=0;k<4;++k)ticks[k]=binding.tick(binding.film,qRound((fxFirst+k*fxLen)*10000./s.fps));
            for(int k=0;k<3;++k)if(ticks[k+1]<=ticks[k])return QString("non-increasing ticks %1 %2").arg(ticks[k]).arg(ticks[k+1]);
            pause();
            QString error;
            QApplication::setOverrideCursor(Qt::WaitCursor);
            try{
                ClipHistory::Change step;
                step.label=QString("Probe303 Create FX Clips");
                step.from.frame=s.frame;
                step.from.trackFocus=step.to.trackFocus=trackId;
                step.from.selectedClips=timeline->clipIds;
                if(!step.from.selectedClips.isEmpty())step.from.selection=step.from.selectedClips.last();
                if(cleanProject())step.from.generation=ClipHistory::journal.generation;
                QByteArray before;
                QMap<int,int> copies;
                error=renderBase(before,nullptr,copies);
                if(error.isEmpty()){
                    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
                    const int owner=Transfer::find(src,ownerId);
                    const int group=Transfer::find(src,groupId);
                    const int laneId=Transfer::find(src,trackId);
                    if(owner<0 || group<0 || laneId<0 || src[owner].type!="DmeFilmClip" ||
                       src[group].type!="DmeTrackGroup" || src[laneId].type!="DmeTrack" || src.num(laneId,"clipType",0)!=2)
                        throw std::runtime_error("Could not find the effects track.");
                    DmxWriter out;
                    out.import(src,before);
                    auto children=TrackGroupEdit::readList(src,laneId,"children");
                    for(int k=0;k<3;++k){
                        const auto guid=QUuid::createUuid().toRfc4122();
                        const int clip=out.add(QByteArray("DmeViewportFXClip"),QString("Probe303 FX %1").arg(k+1).toUtf8(),guid);
                        const int time=out.add("DmeTimeFrame","unnamed");
                        out.set(time,"start",7,word(ticks[k]));
                        out.set(time,"duration",7,word(ticks[k+1]-ticks[k]));
                        out.set(time,"offset",7,word(0));
                        out.set(time,"scale",3,real(1));
                        out.set(clip,"timeFrame",1,word(time));
                        out.set(clip,"mute",4,flag(false));
                        out.set(clip,"trackGroups",15,refs({}));
                        out.set(clip,"displayScale",3,real(1));
                        out.set(clip,"color",8,word(0));
                        out.set(clip,"text",5,out.text(""));
                        children.push_back(clip);
                    }
                    TrackGroupEdit::writeList(out,src,laneId,"children",children);
                    error=finishTrackStructure(step,before,out.encode(),copies,s.frame);
                }
            }catch(const std::exception &e){error=utf(e.what());}
            QApplication::restoreOverrideCursor();
            return error;
        };

        // Phase 0: baseline, watcher, an abutting film cut (blade if none).
        if(phase==0){
            pause();
            fixturePath=qEnvironmentVariable("FRAME303");
            {const QFileInfo f(fixturePath);fixtureSize=f.exists()?f.size():-1;fixtureTime=f.exists()?f.lastModified().toMSecsSinceEpoch():-1;}
            origMode=t->mode;origLeft=t->left;origSpan=t->span;origFitted=t->movieFitted();origFrame=s.frame;origIds=t->clipIds;
            origScroll=t->clipScroll?t->clipScroll->value():0;
            if(!watch){
                watch=new QTimer(QCoreApplication::instance());watch->setInterval(40);
                QObject::connect(watch,&QTimer::timeout,watch,[]{
                    // Record each popup's captions once, then close it, or
                    // choose menuTarget (by object name) with Return.
                    if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){
                        if(m==lastMenu)return;
                        lastMenu=m;
                        QStringList texts;QAction *hit=nullptr;
                        for(auto a:m->actions()){
                            QString text=a->text().section(QChar(9),0,0);text.remove(QChar('&'));
                            texts<<(a->isSeparator()?QString("-"):text);
                            if(!menuTarget.isEmpty() && a->objectName()==menuTarget && a->isEnabled())hit=a;
                        }
                        menus<<texts;
                        if(hit){
                            boxes<<"watch chose "+menuTarget;menuTarget.clear();
                            m->setActiveAction(hit);
                            QKeyEvent key(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
                            QCoreApplication::sendEvent(m,&key);
                        }else m->close();
                        return;
                    }
                    QWidget *mw=QApplication::activeModalWidget();
                    if(!pickLabel.isEmpty())
                        for(auto w:QApplication::topLevelWidgets())if(w->isVisible() && w->windowTitle()=="Select Effect"){mw=w;break;}
                    if(!mw)return;
                    if(auto in=qobject_cast<QInputDialog*>(mw)){
                        if(answerInput){answers<<in->windowTitle()+"='"+in->textValue()+"'";answerInput=false;in->accept();}
                        else{boxes<<"input "+in->windowTitle();in->reject();}
                        return;
                    }
                    if(auto mb=qobject_cast<QMessageBox*>(mw)){boxes<<mb->windowTitle()+": "+QString(mb->text()).replace(QChar(10),QString(" | "));mb->done(0);return;}
                    if(auto dlg=qobject_cast<QDialog*>(mw)){
                        auto list=dlg->findChild<QListView*>();
                        if(dlg->windowTitle()=="Select Effect" && list && list->model()){
                            QStringList labels;QModelIndex want;
                            for(int r=0;r<list->model()->rowCount();++r){
                                const auto idx=list->model()->index(r,0);
                                const QString text=idx.data().toString();
                                labels<<text;
                                if(!pickLabel.isEmpty() && text==pickLabel)want=idx;
                            }
                            pickerLabels=labels;
                            if(want.isValid()){list->setCurrentIndex(want);pickLabel.clear();boxes<<"watch accepted Select Effect";dlg->accept();}
                            else{boxes<<"Select Effect without a target row '"+pickLabel+"'";pickLabel.clear();dlg->reject();}
                            return;
                        }
                        boxes<<"dialog "+dlg->windowTitle();dlg->reject();
                    }
                });
            }
            watch->start();
            if(t->mode)restoreMode(0);
            if(t->insideClip())t->leaveShot();
            int shots=0,sounds=0,fxTracks=0;
            for(const auto &c:s.clips){if(!c.lane)++shots;else ++sounds;}
            for(const auto &k:s.tracks)if(k.kind==2)++fxTracks;
            hasSound=sounds>0;
            origShots=shots;
            report(QString("INFO start count=%1 fps=%2 shots=%3 soundClips=%4 effectsTracks=%5 head=%6 mode=%7 snapClips=%8 snapToFrame=%9 fixture=%10 size=%11")
                   .arg(s.count).arg(s.fps).arg(shots).arg(sounds).arg(fxTracks).arg(s.frame).arg(origMode).arg(int(t->snapClips)).arg(int(t->snapToFrame))
                   .arg(QDir::toNativeSeparators(fixturePath)).arg(fixtureSize));
            if(findPair()){report("INFO abutting cut found: "+pairText());phase=3;return true;}
            int best=-1;
            for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane && (best<0 || s.clips[i].end-s.clips[i].begin>s.clips[best].end-s.clips[best].begin))best=i;
            if(best<0 || s.clips[best].end-s.clips[best].begin<16){
                report("CHECK inout_setup: FAIL no abutting film cut and no shot of 16+ frames to split");phase=80;return true;
            }
            const Clip c=s.clips[best];
            origShotId=c.id;origShotState=c.state;origShotScale=c.ref.scale;
            seek(c.begin+(c.end-c.begin)/2);
            t->setClipIds({c.id});
            report(QString("INFO no abutting cut: Split Clips on '%1' [%2,%3) at %4").arg(c.name).arg(c.begin).arg(c.end).arg(s.frame));
            mark();
            bladeAtHead(t->clipIds,false);
            phase=1;return true;
        }
        if(phase==1){
            if(!waited(800,10000,changed()))return true;
            const QString u=undoText();
            bladed=u.contains("Split Clips");
            splitMade=bladed;
            const bool pair=bladed && findPair();
            report(QString("CHECK inout_setup: %1 split undo='%2' boxes=[%3] %4").arg(verdict(pair),u,boxes.join(" ; "),pair?pairText():QString()));
            phase=pair?3:80;return true;
        }

        // Phase 3: hover at the cut and on the body, snap descriptions, then
        // an In/Out Roll Roll drag (plain) to the right.
        if(phase==3){
            QPoint cut;int inStart=0,inEnd=0;
            QString err=cutPoint(cut,inStart,inEnd);
            if(!err.isEmpty()){report("CHECK inout_geometry: FAIL "+err);phase=80;return true;}
            const int o=byId(outId),n=byId(inId);
            const Qt::KeyboardModifiers none=Qt::NoModifier,sh=Qt::ShiftModifier,ct=Qt::ControlModifier,al=Qt::AltModifier;
            runHover("inout_hover",n,{
                {"plain",cut,none,9,"In/Out Roll Roll, Ripple"},
                {"alt",cut,al,10,"In/Out Roll Stick, Ripple"},
                {"ctrl",cut,ct,12,"In/Out Stick Roll, Ripple"},
                {"ctrl_alt",cut,ct|al,13,"In/Out Stick Stick, Ripple"},
                {"shift_ctrl_alt",cut,sh|ct|al,11,"In/Out Scale Scale"}});
            // The outgoing shot's side of the same cut (RollEnd).
            {
                const Clip b=s.clips[o];
                const int px=timeline->x(timeline->clipEdgeFrame(b,b.state.end()))-3;
                const int y=rowY(o,px);
                if(y<0 || timeline->hitAction(o,px,Qt::NoModifier)!=RollEnd)
                    report(QString("CHECK inout_hover_outgoing_side: FAIL no RollEnd hit at x=%1 y=%2 kind=%3").arg(px).arg(y).arg(y<0?-1:int(timeline->hitAction(o,px,Qt::NoModifier))));
                else runHover("inout_hover_outgoing",o,{{"plain",QPoint(px,y),none,9,"In/Out Roll Roll, Ripple"},{"shift_ctrl_alt",QPoint(px,y),sh|ct|al,11,"In/Out Scale Scale"}});
            }
            const QPoint body((inStart+inEnd)/2,cut.y());
            runHover("body_hover",n,{
                {"shift_ctrl",body,sh|ct,14,"Clip Roll"},
                {"shift_alt",body,sh|al,15,"Clip Roll Stick Roll"},
                {"shift_ctrl_alt",body,sh|ct|al,16,"Clip Scale"},
                {"alt",body,al,0,""},
                {"plain",body,none,0,""}});
            // Snap descriptions (SoftSnapRec::GetDescription_197850) through
            // the drop target of a plain move of the outgoing shot.
            {
                const Clip b=s.clips[o],a=s.clips[n];
                t->setClipIds({b.id});
                seek(a.begin+(a.end-a.begin)/2);
                cutPoint(cut,inStart,inEnd);
                const qint64 origin=b.ref.global(b.ref.film,b.state.start);
                const int press=timeline->gut()+40;
                auto pxFor=[&](qint64 target){return press+qRound(double(target-origin)*s.fps/10000.*timeline->timeWidth()/timeline->span);};
                const qint64 edge=a.ref.global(a.ref.film,a.state.start);
                timeline->clipDropTarget(b,pxFor(edge),press,MoveClip,0);
                const QString want=QString("Shot: '%1' start [ %2 ]").arg(a.name,QString::number(a.state.start/10000.,'f',3));
                const QString got=timeline->clipSnapText;
                report(QString("CHECK snap_description_shot_edge: %1 text='%2' (expect '%3') tick=%4 (expect %5) candidates=%6")
                       .arg(verdict(got==want && timeline->clipSnapTick==edge),got,want).arg(timeline->clipSnapTick).arg(edge).arg(timeline->clipSnapCandidates.size()));
                const qint64 head=timeline->motionTick(s.frame);
                timeline->clipDropTarget(b,pxFor(head),press,MoveClip,0);
                report(QString("CHECK snap_description_head: %1 text='%2' (expect '[ head ]') tick=%3 (expect %4)")
                       .arg(verdict(timeline->clipSnapText=="[ head ]" && timeline->clipSnapTick==head),timeline->clipSnapText).arg(timeline->clipSnapTick).arg(head));
                timeline->clipSnapText.clear();timeline->clipSnapCandidates.clear();
                t->setClipIds({});
            }
            err=cutPoint(cut,inStart,inEnd);
            if(!err.isEmpty()){report("CHECK inout_roll_roll_drag: FAIL "+err);phase=80;return true;}
            snapshot({outId,inId});
            const int dx=qBound(6,(inEnd-inStart)/3,80);
            report(QString("INFO roll roll drag from x=%1 by %2 px %3").arg(cut.x()).arg(dx).arg(pairText()));
            mark();boxes.clear();
            drag(cut,dx,Qt::NoModifier);
            endHover();
            phase=4;return true;
        }
        if(phase==4){
            if(!waited(600,10000,changed()))return true;
            const ClipState b0=baseStates.value(outId),a0=baseStates.value(inId),b1=stateOf(outId),a1=stateOf(inId);
            const qint64 dt=qint64(a1.start)-a0.start;
            const bool shape=dt>0 && b1.start==b0.start && b1.duration==b0.duration+dt && b1.offset==b0.offset &&
                a1.duration==a0.duration-dt && a1.offset==a0.offset+dt && b1.end()==a1.start;
            const bool scales=sameScale(scaleOf(outId),baseScales.value(outId),1e-6) && sameScale(scaleOf(inId),baseScales.value(inId),1e-6);
            const QString u=undoText();
            report(QString("CHECK inout_roll_roll_drag: %1 cut moved by %2 ticks (expect > 0), outgoing end and incoming start/offset follow, scales unchanged=%3 %4 boxes=[%5]")
                   .arg(verdict(shape && scales)).arg(dt).arg(int(scales)).arg(pairText(),boxes.join(" ; ")));
            report(QString("CHECK inout_roll_roll_status: %1 '%2' (expect 'In/Out Roll Roll, Ripple')").arg(verdict(dragStatus=="In/Out Roll Roll, Ripple"),dragStatus));
            report(QString("CHECK inout_roll_roll_undo_label: %1 '%2' (expect Drag Film InOut Operation)").arg(verdict(u.contains("Drag Film InOut Operation")),u));
            if(u!=oldUndo && u.contains("Drag Film InOut Operation")){mark();undoEdit();phase=5;return true;}
            report("CHECK inout_roll_roll_undo_restores: SKIP no drag step to undo");
            phase=6;return true;
        }
        if(phase==5){
            if(!waited(600,10000,changed()))return true;
            report(QString("CHECK inout_roll_roll_undo_restores: %1 %2 undo now='%3'").arg(verdict(restored()),pairText(),undoText()));
            phase=6;return true;
        }

        // Phase 6: In/Out Scale Scale (Shift+Ctrl+Alt at the cut).
        if(phase==6){
            QPoint cut;int inStart=0,inEnd=0;
            const QString err=cutPoint(cut,inStart,inEnd);
            if(!err.isEmpty()){report("CHECK inout_scale_scale_drag: FAIL "+err);phase=9;return true;}
            snapshot({outId,inId});
            const int dx=qBound(6,(inEnd-inStart)/3,80);
            report(QString("INFO scale scale drag from x=%1 by %2 px %3").arg(cut.x()).arg(dx).arg(pairText()));
            mark();boxes.clear();
            drag(cut,dx,Qt::ShiftModifier|Qt::ControlModifier|Qt::AltModifier);
            endHover();
            phase=7;return true;
        }
        if(phase==7){
            if(!waited(800,15000,changed()))return true;
            const ClipState b0=baseStates.value(outId),a0=baseStates.value(inId),b1=stateOf(outId),a1=stateOf(inId);
            const qint64 dt=qint64(a1.start)-a0.start;
            const bool shape=dt>0 && b1.start==b0.start && b1.duration==b0.duration+dt && a1.duration==a0.duration-dt && b1.end()==a1.start;
            // ClipTrim_17bc50/17bbc0: scale = origScale/(dur/origDur) per shot.
            const double wantB=b0.duration>0 && b1.duration>0?baseScales.value(outId)/(double(b1.duration)/b0.duration):0;
            const double wantA=a0.duration>0 && a1.duration>0?baseScales.value(inId)/(double(a1.duration)/a0.duration):0;
            const bool scales=wantB>0 && wantA>0 && sameScale(scaleOf(outId),wantB,1e-3) && sameScale(scaleOf(inId),wantA,1e-3) &&
                !sameScale(scaleOf(outId),baseScales.value(outId),1e-6) && !sameScale(scaleOf(inId),baseScales.value(inId),1e-6);
            const QString u=undoText();
            report(QString("CHECK inout_scale_scale_drag: %1 cut moved by %2 ticks; scales out %3->%4 (expect %5) in %6->%7 (expect %8) %9 boxes=[%10]")
                   .arg(verdict(shape && scales)).arg(dt).arg(baseScales.value(outId),0,'g',9).arg(scaleOf(outId),0,'g',9).arg(wantB,0,'g',9)
                   .arg(baseScales.value(inId),0,'g',9).arg(scaleOf(inId),0,'g',9).arg(wantA,0,'g',9).arg(pairText(),boxes.join(" ; ")));
            report(QString("CHECK inout_scale_scale_status: %1 '%2' (expect 'In/Out Scale Scale')").arg(verdict(dragStatus=="In/Out Scale Scale"),dragStatus));
            report(QString("CHECK inout_scale_scale_undo_label: %1 '%2' (expect Drag Film InOut Operation)").arg(verdict(u.contains("Drag Film InOut Operation")),u));
            if(u!=oldUndo && u.contains("Drag Film InOut Operation")){mark();undoEdit();phase=8;return true;}
            report("CHECK inout_scale_scale_undo_restores: SKIP no drag step to undo");
            phase=9;return true;
        }
        if(phase==8){
            if(!waited(800,15000,changed()))return true;
            report(QString("CHECK inout_scale_scale_undo_restores: %1 %2 undo now='%3'").arg(verdict(restored()),pairText(),undoText()));
            phase=9;return true;
        }

        // Phase 9: body Shift+Ctrl (14, Clip Roll) slips the incoming shot.
        if(phase==9){
            QPoint cut;int inStart=0,inEnd=0;
            const QString err=cutPoint(cut,inStart,inEnd);
            if(!err.isEmpty()){report("CHECK body_slip_drag: FAIL "+err);phase=12;return true;}
            const QPoint body((inStart+inEnd)/2,cut.y());
            snapshot({outId,inId});
            const int dx=qBound(6,(inEnd-inStart)/5,60);
            mark();boxes.clear();
            drag(body,dx,Qt::ShiftModifier|Qt::ControlModifier);
            endHover();
            phase=10;return true;
        }
        if(phase==10){
            if(!waited(600,10000,changed()))return true;
            const ClipState a0=baseStates.value(inId),a1=stateOf(inId);
            const bool ok=a1.start==a0.start && a1.duration==a0.duration && a1.offset!=a0.offset &&
                stateOf(outId)==baseStates.value(outId) && sameScale(scaleOf(inId),baseScales.value(inId),1e-6);
            const QString u=undoText();
            report(QString("CHECK body_slip_drag: %1 offset %2->%3, start and duration kept, outgoing shot untouched %4 boxes=[%5]")
                   .arg(verdict(ok)).arg(a0.offset).arg(a1.offset).arg(pairText(),boxes.join(" ; ")));
            report(QString("CHECK body_slip_status: %1 '%2' (expect 'Clip Roll')").arg(verdict(dragStatus=="Clip Roll"),dragStatus));
            report(QString("CHECK body_slip_undo_label: %1 '%2' (expect Drag Clip Operation)").arg(verdict(u.contains("Drag Clip Operation")),u));
            if(u!=oldUndo && u.contains("Drag Clip Operation")){mark();undoEdit();phase=11;return true;}
            report("CHECK body_slip_undo_restores: SKIP no drag step to undo");
            phase=12;return true;
        }
        if(phase==11){
            if(!waited(600,10000,changed()))return true;
            report(QString("CHECK body_slip_undo_restores: %1 %2 undo now='%3'").arg(verdict(restored()),pairText(),undoText()));
            phase=12;return true;
        }

        // Phase 12: body Shift+Ctrl+Alt (16, Clip Scale) about a playhead at
        // the incoming shot's first frame.
        if(phase==12){
            const int n=byId(inId);
            if(n<0){report("CHECK body_scale_drag: FAIL incoming shot missing");phase=15;return true;}
            seek(s.clips[n].begin);
            QPoint cut;int inStart=0,inEnd=0;
            const QString err=cutPoint(cut,inStart,inEnd);
            if(!err.isEmpty()){report("CHECK body_scale_drag: FAIL "+err);phase=15;return true;}
            const QPoint body((inStart+inEnd)/2,cut.y());
            const int dx=qBound(8,(inEnd-body.x())/2,80);
            const int head=timeline->x(s.frame);
            expectScale=body.x()!=head && body.x()+dx!=head?scaleOf(inId)*double(body.x()-head)/(body.x()+dx-head):0;
            snapshot({outId,inId});
            report(QString("INFO body scale drag head=%1 x=%2 press=%3 by %4 px expect scale %5 %6")
                   .arg(s.frame).arg(head).arg(body.x()).arg(dx).arg(expectScale,0,'g',9).arg(pairText()));
            mark();boxes.clear();
            drag(body,dx,Qt::ShiftModifier|Qt::ControlModifier|Qt::AltModifier);
            endHover();
            phase=13;return true;
        }
        if(phase==13){
            if(!waited(800,15000,changed()))return true;
            const ClipState a0=baseStates.value(inId),a1=stateOf(inId);
            const bool ok=a1.start==a0.start && a1.duration==a0.duration && expectScale>0 &&
                sameScale(scaleOf(inId),expectScale,2e-2) && !sameScale(scaleOf(inId),baseScales.value(inId),1e-6) &&
                stateOf(outId)==baseStates.value(outId);
            const QString u=undoText();
            report(QString("CHECK body_scale_drag: %1 scale %2->%3 (expect about %4) start and duration kept %5 boxes=[%6]")
                   .arg(verdict(ok)).arg(baseScales.value(inId),0,'g',9).arg(scaleOf(inId),0,'g',9).arg(expectScale,0,'g',9).arg(pairText(),boxes.join(" ; ")));
            report(QString("CHECK body_scale_status: %1 '%2' (expect 'Clip Scale')").arg(verdict(dragStatus=="Clip Scale"),dragStatus));
            report(QString("CHECK body_scale_undo_label: %1 '%2' (expect Drag Clip Operation)").arg(verdict(u.contains("Drag Clip Operation")),u));
            if(u!=oldUndo && u.contains("Drag Clip Operation")){mark();undoEdit();phase=14;return true;}
            report("CHECK body_scale_undo_restores: SKIP no drag step to undo");
            phase=15;return true;
        }
        if(phase==14){
            if(!waited(800,15000,changed()))return true;
            report(QString("CHECK body_scale_undo_restores: %1 %2 undo now='%3'").arg(verdict(restored()),pairText(),undoText()));
            phase=15;return true;
        }

        // Phase 15: film and sound clip menus from a fresh event-loop turn.
        if(phase==15){
            QString soundId;
            for(const auto &c:s.clips)if(c.lane>0){soundId=c.id;break;}
            hasSound=!soundId.isEmpty();
            menus.clear();lastMenu=nullptr;menuTarget.clear();
            pending=true;pendingClock.start();
            QTimer::singleShot(200,QCoreApplication::instance(),[w=QPointer<Editor>(this),film=inId,soundId]{
                for(const QString &id:{film,soundId}){
                    if(id.isEmpty())continue;
                    if(!w || w->openRequested)break;
                    int i=-1;
                    for(int k=0;k<s.clips.size();++k)if(s.clips[k].id==id)i=k;
                    if(i<0){menus<<QStringList{"<missing clip>"};continue;}
                    w->timeline->setClipIds({});
                    const int before=int(menus.size());
                    w->timeline->clipMenu(i,w->timeline->mapToGlobal(QPoint(w->timeline->width()/2,w->timeline->height()/2)));
                    if(menus.size()==before)menus<<QStringList{"<no popup>"};
                }
                pending=false;
            });
            phase=16;return true;
        }
        if(phase==16){
            const QStringList film=menus.value(0),sound=menus.value(1);
            report(QString("CHECK clip_menu_film_captions: %1 [%2]").arg(verdict(captionsOk(film)),film.join(" | ")));
            if(!hasSound)report("CHECK clip_menu_sound_captions: SKIP the fixture has no sound clip");
            else report(QString("CHECK clip_menu_sound_captions: %1 [%2]").arg(verdict(captionsOk(sound)),sound.join(" | ")));
            t->setClipIds({});
            phase=17;return true;
        }

        // Phase 17-19: an effects track whose shot has 16+ frames (add a
        // track group and an effects track if there is none).
        auto fxRange=[&](int lane,int &b,int &e)->bool{
            auto it=s.tracks.constFind(lane);
            if(it==s.tracks.cend() || it->kind!=2 || !it->binding.base.film || !it->binding.base.tick)return false;
            b=0;e=s.count;
            if(auto shot=soundOwner(it->binding.base)){b=qMax(0,shot->begin);e=qMin(s.count,shot->end);}
            return e-b>=16;
        };
        if(phase==17){
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it){
                int b=0,e=0;
                if(!fxRange(it.key(),b,e))continue;
                fxTrack=it->id;
                report(QString("INFO using existing effects track '%1' lane=%2 clips=%3 shot range [%4,%5)").arg(it->name).arg(it.key()).arg(it->elements.size()).arg(b).arg(e));
                break;
            }
            if(!fxTrack.isEmpty()){phase=20;return true;}
            int best=-1;
            for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane && (best<0 || s.clips[i].end-s.clips[i].begin>s.clips[best].end-s.clips[best].begin))best=i;
            if(best>=0)seek(s.clips[best].begin+(s.clips[best].end-s.clips[best].begin)/2);
            groups0=s.timelineGroups.keys();
            mark();answers.clear();boxes.clear();answerInput=true;
            editTrackStructure(TrackGroupEdit::AddGroup,{},0);
            phase=18;return true;
        }
        if(phase==18){
            if(!waited(800,10000,changed()))return true;
            answerInput=false;
            for(const auto &k:s.timelineGroups.keys())if(!groups0.contains(k)){newGroup=k;break;}
            createdGroup=!newGroup.isEmpty() && undoText().contains("Add Track Group");
            report("INFO add track group newGroup='"+newGroup+"' undo='"+undoText()+"' answers=["+answers.join(" ; ")+"] boxes=["+boxes.join(" ; ")+"]");
            if(newGroup.isEmpty()){report("CHECK fx_setup: FAIL no new track group appeared");phase=80;return true;}
            mark();answers.clear();answerInput=true;
            editTrackStructure(TrackGroupEdit::AddFX,newGroup,0);
            phase=19;return true;
        }
        if(phase==19){
            if(!waited(800,10000,changed()))return true;
            answerInput=false;
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)if(it->kind==2 && it->groupKey==newGroup){fxTrack=it->id;break;}
            createdTrack=!fxTrack.isEmpty() && undoText().contains("Insert Track");
            int b=0,e=0;
            const bool ok=!fxTrack.isEmpty() && fxRange(laneOf(fxTrack),b,e);
            report(QString("INFO add effects track '%1' range [%2,%3) undo='%4' answers=[%5] boxes=[%6]").arg(fxTrack).arg(b).arg(e).arg(undoText(),answers.join(" ; "),boxes.join(" ; ")));
            if(!ok){report("CHECK fx_setup: FAIL no effects track with a 16+ frame shot");phase=80;return true;}
            phase=20;return true;
        }

        // Phase 20-21: three abutting FX clips in one step.
        if(phase==20){
            const int lane=laneOf(fxTrack);
            if(!fxRange(lane,fxShotB,fxShotE)){report("CHECK fx_setup: FAIL effects track lost");phase=80;return true;}
            fxLen=qBound(2,(fxShotE-fxShotB)/6,200);fxFirst=fxShotB+fxLen;
            laneBefore=laneIds(lane);
            seek(fxFirst+fxLen);
            mark();boxes.clear();
            const QString err=create3(lane);
            if(!err.isEmpty()){report("CHECK fx_setup: FAIL create '"+err+"'");phase=80;return true;}
            phase=21;return true;
        }
        if(phase==21){
            if(!waited(800,15000,changed()))return true;
            const int lane=laneOf(fxTrack);
            fxMade=undoText().contains("Probe303 Create FX Clips");
            QVector<QPair<int,QString>> made;
            auto it=s.tracks.constFind(lane);
            if(it!=s.tracks.cend())for(const auto &c:it->elements)if(!laneBefore.contains(c.id))made<<qMakePair(c.state.start,c.id);
            std::sort(made.begin(),made.end());
            fxIds.clear();fxBase.clear();
            for(const auto &m:made){fxIds<<m.second;fxBase<<auxState(lane,m.second);}
            bool abut=fxIds.size()==3 && fxBase[0].end()==fxBase[1].start && fxBase[1].end()==fxBase[2].start;
            QStringList text;for(const auto &a:fxBase)text<<st(a);
            report(QString("CHECK fx_setup: %1 lane=%2 new clips=%3 abutting=%4 frames %5+3x%6 states=[%7] undo='%8' boxes=[%9]")
                   .arg(verdict(fxMade && abut)).arg(lane).arg(fxIds.size()).arg(int(abut)).arg(fxFirst).arg(fxLen)
                   .arg(text.join(" "),undoText(),boxes.join(" ; ")));
            if(!fxMade || !abut){phase=80;return true;}
            // The FX clip menu through a real right press on the middle clip.
            QPoint pt;QRect rect;
            const QString err=locateAux(lane,auxIndexOf(lane,fxIds[1]),pt,rect);
            if(!err.isEmpty()){report("CHECK clip_menu_fx_captions: FAIL "+err);report("CHECK fx_slide_drag: FAIL "+err);phase=25;return true;}
            menus.clear();lastMenu=nullptr;menuTarget.clear();
            pending=true;pendingClock.start();
            QTimer::singleShot(200,QCoreApplication::instance(),[w=QPointer<Editor>(this),pt]{
                if(w && !w->openRequested){
                    QMouseEvent ev(QEvent::MouseButtonPress,QPointF(pt),QPointF(w->timeline->mapToGlobal(pt)),Qt::RightButton,Qt::RightButton,Qt::NoModifier);
                    QCoreApplication::sendEvent(w->timeline,&ev);
                    QMouseEvent up(QEvent::MouseButtonRelease,QPointF(pt),QPointF(w->timeline->mapToGlobal(pt)),Qt::RightButton,Qt::NoButton,Qt::NoModifier);
                    QCoreApplication::sendEvent(w->timeline,&up);
                }
                pending=false;
            });
            phase=22;return true;
        }

        // Phase 22-24: Shift+Alt slide (15) of the middle FX clip.
        if(phase==22){
            const QStringList fx=menus.value(0);
            report(QString("CHECK clip_menu_fx_captions: %1 [%2]").arg(verdict(captionsOk(fx)),fx.join(" | ")));
            const int lane=laneOf(fxTrack);
            QPoint pt;QRect rect;
            const QString err=locateAux(lane,auxIndexOf(lane,fxIds.value(1)),pt,rect);
            if(!err.isEmpty()){report("CHECK fx_slide_drag: FAIL "+err);phase=25;return true;}
            const int dx=qBound(8,rect.width()/4,60);
            report(QString("INFO fx slide drag lane=%1 rect=%2,%3 %4x%5 from x=%6 by %7 px").arg(lane).arg(rect.x()).arg(rect.y()).arg(rect.width()).arg(rect.height()).arg(pt.x()).arg(dx));
            mark();boxes.clear();
            drag(pt,dx,Qt::ShiftModifier|Qt::AltModifier);
            endHover();
            phase=23;return true;
        }
        if(phase==23){
            if(!waited(800,15000,changed()))return true;
            const int lane=laneOf(fxTrack);
            const ClipState p0=fxBase.value(0),m0=fxBase.value(1),n0=fxBase.value(2);
            const ClipState p1=auxState(lane,fxIds.value(0)),m1=auxState(lane,fxIds.value(1)),n1=auxState(lane,fxIds.value(2));
            const qint64 dt=qint64(m1.start)-m0.start;
            const bool ok=dt!=0 && m1.duration==m0.duration && m1.offset==m0.offset &&
                p1.start==p0.start && p1.duration==p0.duration+dt && p1.offset==p0.offset &&
                n1.start==n0.start+dt && n1.duration==n0.duration-dt && n1.offset==n0.offset+dt && n1.end()==n0.end();
            const QString u=undoText();
            report(QString("CHECK fx_slide_drag: %1 middle moved %2 ticks; prev %3->%4 middle %5->%6 next %7->%8 boxes=[%9]")
                   .arg(verdict(ok)).arg(dt).arg(st(p0),st(p1),st(m0),st(m1),st(n0),st(n1)).arg(boxes.join(" ; ")));
            report(QString("CHECK fx_slide_status: %1 '%2' (expect 'Clip Roll Stick Roll')").arg(verdict(dragStatus=="Clip Roll Stick Roll"),dragStatus));
            report(QString("CHECK fx_slide_undo_label: %1 '%2' (expect Drag Clip Operation)").arg(verdict(u.contains("Drag Clip Operation")),u));
            if(u!=oldUndo && u.contains("Drag Clip Operation")){mark();undoEdit();phase=24;return true;}
            report("CHECK fx_slide_one_undo_restores_all: SKIP no drag step to undo");
            phase=25;return true;
        }
        if(phase==24){
            if(!waited(800,15000,changed()))return true;
            const int lane=laneOf(fxTrack);
            bool ok=fxIds.size()==3;
            QStringList text;
            for(int k=0;k<fxIds.size();++k){const auto a=auxState(lane,fxIds[k]);text<<st(a);ok=ok && a==fxBase[k];}
            report(QString("CHECK fx_slide_one_undo_restores_all: %1 [%2] undo now='%3'").arg(verdict(ok),text.join(" "),undoText()));
            phase=25;return true;
        }

        // Phase 25-27: the track menu's Add Clip to Track starts at the
        // playhead, not at the clicked frame (PopulateTrackMenu 0x1733a0).
        if(phase==25){
            const int lane=laneOf(fxTrack);
            if(lane<0 || fxFirst<0){report("CHECK track_add_clip_at_playhead: SKIP no effects track");phase=80;return true;}
            addHead=qBound(fxShotB,fxFirst+3*fxLen+qMax(1,fxLen/2),fxShotE-1);
            addClick=qBound(fxShotB,fxFirst+fxLen/2,fxShotE-1);
            if(addClick==addHead)addClick=fxShotB;
            seek(addHead);
            setView(fxShotB,fxShotE);
            const int px=timeline->x(addClick);
            laneBefore=laneIds(lane);
            menus.clear();lastMenu=nullptr;boxes.clear();pickerLabels.clear();
            menuTarget="AddClipToTrack";pickLabel="Viewport Effect";
            mark();
            pending=true;pendingClock.start();
            const QPoint at(px,timeline->height()/2);
            QTimer::singleShot(200,QCoreApplication::instance(),[w=QPointer<Editor>(this),lane,px,at]{
                if(w && !w->openRequested)w->timeline->gapMenu(lane,px,w->timeline->mapToGlobal(at));
                pending=false;
            });
            report(QString("INFO add clip to track lane=%1 head=%2 clicked frame=%3 x=%4").arg(lane).arg(addHead).arg(addClick).arg(px));
            phase=26;return true;
        }
        if(phase==26){
            if(!waited(800,15000,changed()))return true;
            const int lane=laneOf(fxTrack);
            const QString leftTarget=menuTarget;
            menuTarget.clear();pickLabel.clear();
            QString made;int frame=-1;QString type;
            auto it=s.tracks.constFind(lane);
            if(it!=s.tracks.cend())for(const auto &c:it->elements)if(!laneBefore.contains(c.id)){made=c.id;frame=c.frameAt(c.state.start);type=c.clipType;break;}
            const QString u=undoText();
            report(QString("CHECK track_add_clip_at_playhead: %1 new clip %2 type='%3' starts at frame %4 (expect head %5, not clicked %6) undo='%7' menu=[%8] picker=[%9] boxes=[%10]%11")
                   .arg(verdict(!made.isEmpty() && frame==addHead)).arg(made.isEmpty()?QString("<none>"):made).arg(type).arg(frame).arg(addHead).arg(addClick)
                   .arg(u,menus.value(0).join(" | "),pickerLabels.join(" | "),boxes.join(" ; "))
                   .arg(leftTarget.isEmpty()?QString():QString(" (menu item %1 not found)").arg(leftTarget)));
            if(!made.isEmpty() && u!=oldUndo && u.contains("Create") && u.contains("Clip") && !u.contains("Probe303")){mark();undoEdit();phase=27;return true;}
            phase=80;return true;
        }
        if(phase==27){
            if(!waited(800,15000,changed()))return true;
            const int lane=laneOf(fxTrack);
            report(QString("CHECK track_add_clip_undo: %1 lane ids %2 undo now='%3'").arg(verdict(laneIds(lane)==laneBefore))
                   .arg(laneIds(lane)==laneBefore?QString("restored"):QString("differ"),undoText()));
            phase=80;return true;
        }

        // Phase 80-81: undo what this probe created, newest first, only
        // while the top undo entry is that probe step.
        if(phase==80){
            struct Step{bool *flag;const char *label;};
            const Step steps[]={{&fxMade,"Probe303 Create FX Clips"},{&createdTrack,"Insert Track"},{&createdGroup,"Add Track Group"},{&bladed,"Split Clips"}};
            for(const auto &k:steps){
                if(!*k.flag)continue;
                const QString u=undoText();
                if(!u.contains(QString::fromLatin1(k.label))){
                    // Flags stay set: edits_undone then reports what remains.
                    report(QString("CHECK cleanup_%1: FAIL top undo '%2' is not this probe's step; stopping cleanup").arg(QString::fromLatin1(k.label).replace(QChar(' '),QChar('_')),u));
                    phase=90;return true;
                }
                report("INFO cleanup undo '"+u+"'");
                cleanupFlag=k.flag;cleanupLabel=QString::fromLatin1(k.label);
                mark();undoEdit();
                phase=81;return true;
            }
            phase=90;return true;
        }
        if(phase==81){
            if(!waited(800,15000,changed()))return true;
            if(!changed()){
                report(QString("CHECK cleanup_%1: FAIL undo of '%2' changed nothing within 15 s (undo now='%3'); stopping cleanup")
                       .arg(QString(cleanupLabel).replace(QChar(' '),QChar('_')),cleanupLabel,undoText()));
                cleanupFlag=nullptr;
                phase=90;return true;
            }
            if(cleanupFlag)*cleanupFlag=false;
            cleanupFlag=nullptr;
            phase=80;return true;
        }

        // Phase 90: restore the view, head, selection and mode; nothing saved.
        if(phase==90){
            finished=true;
            pause();
            endHover();
            menuTarget.clear();pickLabel.clear();answerInput=false;
            int shotsNow=0;
            for(const auto &c:s.clips)if(!c.lane)++shotsNow;
            bool pairOk=true;
            if(splitMade && !bladed){
                // The split was undone: the original shot is whole again and
                // the two pieces (outId/inId) are gone, so compare the shot.
                const int i=byId(origShotId);
                pairOk=i>=0 && s.clips[i].state==origShotState && sameScale(s.clips[i].ref.scale,origShotScale,1e-6) && shotsNow==origShots;
            }
            else if(!baseStates.isEmpty())pairOk=restored();
            const int lane=laneOf(fxTrack);
            const bool fxGone=fxIds.isEmpty() || std::none_of(fxIds.cbegin(),fxIds.cend(),[&](const QString &id){return lane>=0 && auxIndexOf(lane,id)>=0;});
            const bool groupGone=newGroup.isEmpty() || !s.timelineGroups.contains(newGroup);
            report(QString("CHECK edits_undone: %1 shots at the cut restored=%2 probe FX clips gone=%3 effects track %4 group gone=%5 split undone=%6 shots %7->%8 undo now='%9'")
                   .arg(verdict(pairOk && fxGone && groupGone && !createdTrack && !createdGroup && !bladed)).arg(int(pairOk)).arg(int(fxGone))
                   .arg(createdTrack?QString("still present"):QString("ok")).arg(int(groupGone)).arg(int(!bladed))
                   .arg(origShots).arg(shotsNow).arg(undoText()));
            if(t->mode!=origMode)restoreMode(origMode);
            QStringList keep;
            for(const auto &id:origIds){
                bool found=byId(id)>=0;
                for(auto it=s.tracks.cbegin();!found && it!=s.tracks.cend();++it)for(const auto &c:it->elements)if(c.id==id){found=true;break;}
                if(found)keep<<id;
            }
            t->setClipIds(keep);
            seek(origFrame);
            if(origFitted)t->fitMovie();
            else{t->span=t->boundSpan(origSpan);t->left=t->boundLeft(origLeft,t->span);t->lastHeadFrame=s.frame;t->update();}
            if(t->clipScroll)t->clipScroll->setValue(origScroll);
            const QFileInfo f(fixturePath);
            const qint64 size=f.exists()?f.size():-1,mtime=f.exists()?f.lastModified().toMSecsSinceEpoch():-1;
            report(QString("CHECK fixture_untouched: %1 size %2->%3 mtime %4->%5").arg(verdict(size==fixtureSize && mtime==fixtureTime)).arg(fixtureSize).arg(size).arg(fixtureTime).arg(mtime));
            report(QString("CHECK view_restored: %1 head=%2/%3 mode=%4/%5 selection=%6/%7").arg(verdict(s.frame==origFrame && t->mode==origMode))
                   .arg(s.frame).arg(origFrame).arg(t->mode).arg(origMode).arg(keep.size()).arg(origIds.size()));
            if(watch)watch->stop();
            if(auto m=QApplication::activePopupWidget())m->close();
            report(QString("CHECK no_modal_left: %1 boxes=[%2]").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget()),boxes.join(" ; ")));
            report("DONE");
            return false;
        }
        phase=80;return true;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round303.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host303.lib').replace('qt_shell.obj','round303.obj').replace('sfm_widgets.dll','round303.dll').replace('sfm_widgets.map','round303.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round303.cpp > round303-build.log 2>&1 && link @round303.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round303.dll',dest)
  return True
 stage.modules=probe
 out=d/('round303-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST303']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH303']=width
 os.environ['PY303']=sys.executable
 fixture=Path(os.getenv('FRAME303',str(d/'round222-1797390542653996500/history.dmx')))
 os.environ['FRAME303']=str(fixture)
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','240']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round303.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
