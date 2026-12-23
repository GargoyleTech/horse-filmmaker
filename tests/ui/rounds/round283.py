import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage283=0;
    static QString id283;
    static int depth283=0;
    auto path283=qEnvironmentVariable("SFM_TEST283");
    if(!path283.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path283+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe283(stage283,report))return false;
        ++stage283;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host283.lib")
 assert src.count('    window->tick();')==1
 Path('round283.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe283(int stage,std::function<void(QString)> report){
        // Round 283: Clip Editor / timeline (rounds 278-280).
        static int phase=0,wait=0,dragLane=0;
        static QString shotId,groupKey,dragId,anchorId,parentKey;
        static QStringList order0;
        static bool groupMode=false;
        auto &j=ClipHistory::journal;
        const QString logPath=qEnvironmentVariable("SFM_TEST283");
        // Timer callbacks outlive this call: log through a by-value path.
        auto late=[logPath](QString text){QFile log(logPath+"/report.log");if(log.open(QIODevice::Append))log.write((text+QChar(10)).toUtf8());};
        auto pf=[](bool ok){return QString(ok?"PASS":"FAIL");};
        auto steps=[&]{return QString("hist=%1/%2 back=%3 fwd=%4 open=%5").arg(history.index()).arg(history.count())
            .arg(j.back.size()).arg(j.forward.size()).arg(openRequested?1:0);};
        auto shotIndex=[&]()->int{
            for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane && s.clips[i].id==shotId)return i;
            for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane)return i;
            return -1;
        };
        auto act=[&](const char *name)->QAction*{return findChild<QAction*>(QString::fromLatin1(name));};
        // Reject whatever modal opens next (none is expected) so --silent never hangs.
        auto guardModal=[this,late](QString name){
            auto tries=std::make_shared<int>(0);
            auto tick=std::make_shared<std::function<void()>>();
            *tick=[=]{
                if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){late(name+" popup: "+m->title());m->close();return;}
                if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                    QString text;if(auto box=qobject_cast<QMessageBox*>(d))text=box->text();
                    late("UNEXPECTED MODAL "+name+": "+d->windowTitle()+" "+text);d->reject();return;
                }
                if(++*tries<40)QTimer::singleShot(50,this,*tick);
            };
            QTimer::singleShot(50,this,*tick);
        };
        auto hover=[&](QPoint pt,Qt::KeyboardModifiers mods){
            QMouseEvent ev(QEvent::MouseMove,QPointF(pt),QPointF(timeline->mapToGlobal(pt)),Qt::NoButton,Qt::NoButton,mods);
            QCoreApplication::sendEvent(timeline,&ev);
        };
        auto cursorText=[&]{
            const QCursor c=timeline->cursor();
            return QString("shape=%1 hot=%2,%3 status='%4' bar='%5'").arg(int(c.shape())).arg(c.hotSpot().x()).arg(c.hotSpot().y())
                .arg(timeline->hoverStatus,statusBar()->currentMessage());
        };
        auto sameCursor=[&](int hit){
            const QCursor c=timeline->cursor();
            if(!hit)return c.shape()==Qt::OpenHandCursor;
            const QCursor e=timeline->timelineCursor(hit);
            if(e.shape()!=Qt::BitmapCursor)return c.shape()==e.shape();
            return c.shape()==Qt::BitmapCursor && c.pixmap().cacheKey()==e.pixmap().cacheKey() && c.hotSpot()==e.hotSpot();
        };
        auto endHover=[&]{timeline->hookHoverModifiers(false);timeline->showHitStatus(QString());timeline->unsetCursor();};
        auto removeSynthetic=[&]{
            s.clips.erase(std::remove_if(s.clips.begin(),s.clips.end(),[](const Clip &c){return c.id.startsWith("probe283");}),s.clips.end());
        };
        auto synthetic=[&](const char *id,int lane,int start,int duration){
            Clip c=s.clips.value(qMax(0,shotIndex()));
            c.id=QString::fromLatin1(id);c.lane=lane;c.added=false;c.begin=0;c.end=1;
            c.state.start=start;c.state.duration=duration;c.state.offset=0;c.state.muted=c.state.trackMuted=false;
            return c;
        };
        // Track ids of one group in lane order, or the sibling group order.
        auto rowOrder=[&]()->QStringList{
            QStringList out;
            if(!groupMode){for(auto t=s.tracks.cbegin();t!=s.tracks.cend();++t)if(t.key()>0 && t->groupKey==groupKey)out<<t->id;return out;}
            for(const auto &key:s.groupOrder)if(timeline->groupInfo(key).parent==parentKey)out<<key;
            return out;
        };
        auto positionAction=[&](const char *name)->QAction*{
            for(auto a:positionActions)if(a->objectName()==QLatin1String(name))return a;
            return act(name);
        };

        if(phase==0){
            pause();
            if(timeline->mode)restoreMode(0);
            int shots=0,sounds=0,aux=0;
            for(const auto &c:s.clips){if(!c.lane)++shots;else ++sounds;}
            for(const auto &t:s.tracks)aux+=t.elements.size();
            const int i=shotIndex();
            if(i>=0)shotId=s.clips[i].id;
            report(QString("SETUP count=%1 fps=%2 clips=%3 shots=%4 soundClips=%5 tracks=%6 auxItems=%7 shot=%8 [%9,%10) timeline=%11x%12 visible=%13 cursorPng=%14")
                .arg(s.count).arg(s.fps).arg(s.clips.size()).arg(shots).arg(sounds).arg(s.tracks.size()).arg(aux).arg(shotId)
                .arg(i>=0?s.clips[i].begin:-1).arg(i>=0?s.clips[i].end:-1).arg(timeline->width()).arg(timeline->height())
                .arg(timeline->isVisible()).arg(int(timeline->timelineCursor(1).shape())));
            timeline->left=0;timeline->span=qMax(1,s.count);timeline->update();
            phase=1;return true;
        }

        // CHECK 1: Home/End in the Clip Editor seek the whole movie.
        if(phase==1){
            auto top=act("JumpToSequenceTop"),bottom=act("JumpToSequenceBottom");
            if(!top || !bottom)report(QString("FAIL HOME_END_CLIP: actions missing top=%1 bottom=%2").arg(top!=nullptr).arg(bottom!=nullptr));
            else{
                seek(s.count/2);
                bottom->trigger();const int end=s.frame;
                top->trigger();const int home=s.frame;
                report(QString("%1 HOME_END_CLIP mode=%2 End->%3 (expect %4) Home->%5 (expect 0) keys=%6/%7")
                    .arg(pf(end==s.count-1 && home==0)).arg(timeline->mode).arg(end).arg(s.count-1).arg(home)
                    .arg(top->shortcut().toString(),bottom->shortcut().toString()));
            }
            restoreMode(1);
            phase=2;wait=0;return true;
        }

        // CHECK 2: Home/End in the Motion Editor land on the strip's first and last visible frame.
        if(phase==2){
            if(++wait<3)return true;
            auto top=act("JumpToSequenceTop"),bottom=act("JumpToSequenceBottom");
            if(timeline->mode!=1 || !top || !bottom)report(QString("SKIP HOME_END_STRIP: mode=%1").arg(timeline->mode));
            else if(s.count<6)report(QString("SKIP HOME_END_STRIP: count=%1").arg(s.count));
            else{
                const int span=qMax(3,s.count/3),left=qBound(0,s.count/4,qMax(0,s.count-span));
                timeline->span=span;timeline->left=left;
                seek(left+span/2);
                const int l0=timeline->left,s0=timeline->span,expectEnd=qBound(0,l0+s0-1,s.count-1);
                bottom->trigger();
                const int end=s.frame;
                const bool visible=end>=l0 && end<l0+s0;
                const int l1=timeline->left,expectHome=qBound(0,l1,s.count-1);
                top->trigger();
                const int home=s.frame;
                report(QString("%1 HOME_END_STRIP mode=%2 locked=%3 strip=[%4,%5) End->%6 (expect %7, inside strip=%8) strip after End left=%9 Home->%10 (expect %11)")
                    .arg(pf(end==expectEnd && visible && home==expectHome)).arg(timeline->mode).arg(timeline->locked).arg(l0).arg(l0+s0)
                    .arg(end).arg(expectEnd).arg(visible).arg(l1).arg(home).arg(expectHome));
            }
            restoreMode(0);
            phase=3;wait=0;return true;
        }

        if(phase==3){
            if(++wait<3)return true;
            if(timeline->mode)restoreMode(0);
            if(timeline->insideClip())timeline->leaveShot();
            timeline->left=0;timeline->span=qMax(1,s.count);
            const int i=shotIndex();

            // CHECK 3: trim cursors and status hit text while hovering a shot's edges and body.
            if(i<0)report("SKIP TRIM_CURSORS: no shot clip");
            else{
                const Clip c=s.clips[i];
                const double begin=timeline->clipEdgeFrame(c,c.state.start);
                int start=timeline->x(begin),end=timeline->x(timeline->clipEdgeFrame(c,c.state.end()));
                if(begin>=timeline->left)start=qMax(start,qMax(timeline->gut(),timeline->x(0)+20)+1);
                const int width=qMax(0,end-start),zone=width<=3?0:width<=25?2:10;
                const int mid=(start+end)/2;
                int y0=-1,y1=-1;
                for(int y=timeline->clipTop();y<timeline->clipBottom();++y)if(timeline->clipAt(QPoint(mid,y))==i){if(y0<0)y0=y;y1=y;}
                if(y0<0 || zone==0)report(QString("SKIP TRIM_CURSORS: shot not hittable x=[%1,%2) zone=%3 size=%4x%5")
                    .arg(start).arg(end).arg(zone).arg(timeline->width()).arg(timeline->height()));
                else{
                    const int y=(y0+y1)/2,inset=qMin(3,zone-1);
                    const QPoint in(start+inset,y),out(end-1-inset,y),body(mid,y);
                    report(QString("INFO TRIM geometry x=[%1,%2) y=[%3,%4] zone=%5 hitIn=%6 hitOut=%7 hitBody=%8")
                        .arg(start).arg(end).arg(y0).arg(y1).arg(zone).arg(int(timeline->hitAction(i,in.x(),Qt::NoModifier)))
                        .arg(int(timeline->hitAction(i,out.x(),Qt::NoModifier))).arg(int(timeline->hitAction(i,body.x(),Qt::NoModifier))));
                    struct Case {const char *name;QPoint at;Qt::KeyboardModifiers mods;int hit;const char *text;};
                    const Case cases[]={
                        {"in plain",in,Qt::NoModifier,1,"Roll In, Ripple"},
                        {"out plain",out,Qt::NoModifier,5,"Roll Out, Ripple"},
                        {"in Shift",in,Qt::ShiftModifier,1,"Roll In"},
                        {"in Alt",in,Qt::AltModifier,2,"Stick In, Ripple"},
                        {"out Ctrl",out,Qt::ControlModifier,8,"Create Gap Out, Ripple"},
                        {"in Ctrl+Shift",in,Qt::ControlModifier|Qt::ShiftModifier,1,"Roll In"},
                        {"out Ctrl+Alt+Shift",out,Qt::ControlModifier|Qt::AltModifier|Qt::ShiftModifier,7,"Scale Out"},
                        {"body plain",body,Qt::NoModifier,0,""},
                        {"body Alt",body,Qt::AltModifier,0,""},
                        {"body Ctrl+Shift",body,Qt::ControlModifier|Qt::ShiftModifier,14,"Clip Roll"}};
                    int passed=0;
                    for(const auto &k:cases){
                        hover(k.at,k.mods);
                        const bool ok=timeline->hoverStatus==QString::fromLatin1(k.text) && sameCursor(k.hit);
                        passed+=ok;
                        report(QString("%1 TRIM_CURSOR %2 expect hit=%3 '%4': %5").arg(pf(ok),QString::fromLatin1(k.name)).arg(k.hit)
                            .arg(QString::fromLatin1(k.text),cursorText()));
                    }
                    endHover();
                    report(QString("%1 TRIM_CURSORS %2/%3 cases").arg(pf(passed==int(std::size(cases)))).arg(passed).arg(int(std::size(cases))));
                }
            }

            // CHECK 4: overlapping clip row stacking geometry (synthetic clips on an unused lane).
            if(i<0)report("SKIP STACK_ROWS: no clip to copy");
            else{
                const int fake=1000283,T=1000000;
                s.clips<<synthetic("probe283A",fake,T,20000)<<synthetic("probe283B",fake,T+10000,20000)
                       <<synthetic("probe283D",fake,T+12000,10000)<<synthetic("probe283C",fake,T+25000,15000);
                int h=0;const int base=timeline->clipBandInset(s.clips.last(),h);
                const auto &k=timeline->clipStacking();
                const int a=k.offsets.value("probe283A",0),b=k.offsets.value("probe283B",0),dd=k.offsets.value("probe283D",0),
                          c=k.offsets.value("probe283C",0),bottom=k.bottoms.value(fake,-1);
                const bool ok=a==0 && b==h+3 && dd==2*h+6 && c==0 && bottom==base+3*h+6;
                removeSynthetic();
                report(QString("%1 STACK_ROWS base=%2 h=%3 offsets A=%4 (0) B=%5 (%6) D=%7 (%8) C=%9 (0) bottom=%10 (%11)")
                    .arg(pf(ok)).arg(base).arg(h).arg(a).arg(b).arg(h+3).arg(dd).arg(2*h+6).arg(c).arg(bottom).arg(base+3*h+6));
            }

            // CHECK 5: Replace with Gap / Black via their QActions refuse a sound-only or mixed selection.
            if(i<0)report("SKIP REPLACE_GAP_SOUND: no shot");
            else{
                auto gap=timeline->clipBindings.actions.value(ClipBindings::ReplaceWithGap);
                auto black=timeline->clipBindings.actions.value(ClipBindings::ReplaceWithBlack);
                const auto savedReplace=timeline->replaceShots;
                const QStringList savedIds=timeline->clipIds;
                const auto savedSet=timeline->clipSet;
                int calls=0;
                timeline->replaceShots=[&calls](QStringList,bool){++calls;};
                QString sound,soundKind="real";
                for(const auto &c:s.clips)if(c.lane>0){sound=c.id;break;}
                if(sound.isEmpty()){
                    int lane=1000283;
                    for(auto t=s.tracks.cbegin();t!=s.tracks.cend();++t)if(t.key()>0 && t->kind==1){lane=t.key();break;}
                    s.clips<<synthetic("probe283S",lane,s.clips[shotIndex()].state.start,10000);
                    sound="probe283S";soundKind=QString("synthetic lane=%1").arg(lane);
                }
                auto run=[&](QStringList ids,QAction *a,int cmd){
                    calls=0;
                    timeline->clipIds=ids;timeline->clipSet=QSet<QString>(ids.cbegin(),ids.cend());
                    if(a && a->isEnabled())a->trigger();else timeline->runClipCommand(cmd);
                    return calls;
                };
                const QString before=steps();
                const int control=run({shotId},gap,ClipBindings::ReplaceWithGap);
                const int soundGap=run({sound},gap,ClipBindings::ReplaceWithGap);
                const int soundBlack=run({sound},black,ClipBindings::ReplaceWithBlack);
                const int mixed=run({shotId,sound},gap,ClipBindings::ReplaceWithGap);
                timeline->replaceShots=savedReplace;
                timeline->clipIds=savedIds;timeline->clipSet=savedSet;
                removeSynthetic();
                const QString after=steps();
                report(QString("%1 REPLACE_GAP_SOUND action=%2 '%3' enabled=%4 sound=%5 (%6) calls: shotControl=%7 (1) soundGap=%8 (0) soundBlack=%9 (0) mixed=%10 (0) steps %11 -> %12")
                    .arg(pf(control==1 && soundGap==0 && soundBlack==0 && mixed==0 && before==after))
                    .arg(gap?gap->objectName():QString("<none>"),gap?gap->text():QString()).arg(gap && gap->isEnabled())
                    .arg(sound,soundKind).arg(control).arg(soundGap).arg(soundBlack).arg(mixed).arg(before,after));
            }

            // CHECK 6: Blade Clips with the head on the selected shot's first frame: nothing to split, no undo step.
            auto blade=timeline->clipBindings.actions.value(ClipBindings::Blade);
            if(i<0 || !blade)report("SKIP BLADE_NOOP_SHOT_START: no shot or action");
            else{
                const Clip c=s.clips[i];
                timeline->setClipIds({c.id});seek(c.begin);
                const int tick=c.filmTime(s.frame);
                if(tick>c.state.start)report(QString("SKIP BLADE_NOOP_SHOT_START: head tick %1 > start %2 (a real cut would happen)").arg(tick).arg(c.state.start));
                else{
                    guardModal("BLADE_NOOP_SHOT_START");
                    const QString before=steps();
                    blade->trigger();
                    const QString after=steps();
                    report(QString("%1 BLADE_NOOP_SHOT_START action=%2 enabled=%3 frame=%4 tick=%5 start=%6 steps %7 -> %8 status='%9'")
                        .arg(pf(before==after)).arg(blade->objectName()).arg(blade->isEnabled()).arg(s.frame).arg(tick).arg(c.state.start)
                        .arg(before,after,statusBar()->currentMessage()));
                }
            }

            // CHECK 7: Stick In Position at the selected shot's first frame changes nothing: no undo step.
            auto stick=positionAction("StickInPosition");
            if(i<0 || !stick)report("SKIP STICK_NOOP_SHOT_START: no shot or action");
            else if(openRequested)report("SKIP STICK_NOOP_SHOT_START: a reload is pending");
            else{
                const Clip c=s.clips[i];
                timeline->setClipIds({c.id});seek(c.begin);
                guardModal("STICK_NOOP_SHOT_START");
                const QString before=steps();
                stick->trigger();
                const QString after=steps();
                report(QString("%1 STICK_NOOP_SHOT_START action=%2 enabled=%3 frame=%4 steps %5 -> %6 status='%7'")
                    .arg(pf(before==after)).arg(stick->objectName()).arg(stick->isEnabled()).arg(s.frame)
                    .arg(before,after,statusBar()->currentMessage()));
            }
            phase=4;wait=0;return true;
        }

        if(phase==4){
            const int i=shotIndex();
            if(!timeline->insideClip()){
                if(i<0 || ++wait>6){report("SKIP INSIDE_SHOT checks: could not enter the shot");phase=10;return true;}
                timeline->setClipIds({});
                timeline->enterShot(i);
                return true;
            }
            const Clip c=s.clips[i];

            // CHECK 8: Roll Parent In/Out hover handles just outside the current shot.
            {
                const int span0=qMax(1,c.end-c.begin);
                timeline->span=qMax(1,qRound(span0*1.4));timeline->left=c.begin-qRound(span0*0.2);
                const int x0=timeline->x(timeline->clipEdgeFrame(c,c.state.start)),x1=timeline->x(timeline->clipEdgeFrame(c,c.state.end()));
                const int y=timeline->picTop()+10;
                const QPoint pin(x0-5,y),pout(x1+5,y);
                struct Case {const char *name;QPoint at;Qt::KeyboardModifiers mods;int hit;const char *text;};
                const Case cases[]={{"in plain",pin,Qt::NoModifier,1,"Roll Parent In"},
                                    {"in Ctrl",pin,Qt::ControlModifier,4,"Roll Parent"},
                                    {"out plain",pout,Qt::NoModifier,5,"Roll Parent Out"}};
                int passed=0,usable=0;
                for(const auto &k:cases){
                    const int hit=timeline->parentEdgeHit(k.at,k.mods);
                    if(hit!=k.hit){report(QString("SKIP PARENT_EDGE %1: parentEdgeHit=%2 at x=%3 (x0=%4 x1=%5 gut=%6 right=%7)")
                        .arg(QString::fromLatin1(k.name)).arg(hit).arg(k.at.x()).arg(x0).arg(x1).arg(timeline->gut()).arg(timeline->timeRight()));continue;}
                    ++usable;
                    hover(k.at,k.mods);
                    const bool ok=timeline->hoverStatus==QString::fromLatin1(k.text) && sameCursor(k.hit);
                    passed+=ok;
                    report(QString("%1 PARENT_EDGE %2 expect '%3': %4").arg(pf(ok),QString::fromLatin1(k.name),QString::fromLatin1(k.text),cursorText()));
                }
                endHover();
                if(usable)report(QString("%1 PARENT_EDGE_HOVER %2/%3").arg(pf(passed==usable)).arg(passed).arg(usable));
                timeline->left=c.begin;timeline->span=span0;timeline->update();
            }

            // CHECK 9: Stick In Position inside a shot with nothing selected: deny, no undo step.
            auto stick=positionAction("StickInPosition");
            if(!stick)report("SKIP STICK_EMPTY_INSIDE: no action");
            else{
                timeline->setClipIds({});
                seek(c.begin+(c.end-c.begin)/2);
                statusBar()->clearMessage();
                guardModal("STICK_EMPTY_INSIDE");
                const QString before=steps();
                stick->trigger();
                const QString after=steps(),msg=statusBar()->currentMessage();
                report(QString("%1 STICK_EMPTY_INSIDE enabled=%2 frame=%3 steps %4 -> %5 status='%6' (expect 'Move the playhead inside a selected clip or a shot.')")
                    .arg(pf(before==after)).arg(stick->isEnabled()).arg(s.frame).arg(before,after,msg));
            }

            // CHECK 10: Blade Clips inside a shot with nothing selected: deny, no undo step.
            auto blade=timeline->clipBindings.actions.value(ClipBindings::Blade);
            if(!blade || openRequested)report("SKIP BLADE_EMPTY_INSIDE: no action or reload pending");
            else{
                timeline->setClipIds({});
                statusBar()->clearMessage();
                guardModal("BLADE_EMPTY_INSIDE");
                const QString before=steps();
                blade->trigger();
                const QString after=steps(),msg=statusBar()->currentMessage();
                report(QString("%1 BLADE_EMPTY_INSIDE enabled=%2 steps %3 -> %4 status='%5' (expect 'Select a visible clip to blade it.')")
                    .arg(pf(before==after)).arg(blade->isEnabled()).arg(before,after,msg));
            }

            // CHECK 11: a visible track grows to fit stacked rows of overlapping clips.
            {
                int lane=0,hBefore=0;
                for(const auto &r:timeline->laneRows())if(r.lane>0 && !s.tracks.value(r.lane).collapsed){lane=r.lane;hBefore=r.h;break;}
                if(!lane)report("SKIP STACK_TRACK_GROWTH: no visible expanded track");
                else{
                    const int T=1500000000;
                    s.clips<<synthetic("probe283E",lane,T,20000)<<synthetic("probe283F",lane,T+10000,20000);
                    int h=0;const int base=timeline->clipBandInset(s.clips.last(),h);
                    const auto &k=timeline->clipStacking();
                    const int offF=k.offsets.value("probe283F",0),bottom=k.bottoms.value(lane,0);
                    int hAfter=-1;
                    for(const auto &r:timeline->laneRows())if(r.lane==lane){hAfter=r.h;break;}
                    const int band=timeline->soundClipBandH(timeline->soundTrackScale(s.tracks.value(lane)));
                    const int expect=qMax(timeline->collapsedLaneH()+band,bottom+6);
                    removeSynthetic();
                    int hRestored=-1;
                    for(const auto &r:timeline->laneRows())if(r.lane==lane){hRestored=r.h;break;}
                    report(QString("%1 STACK_TRACK_GROWTH lane=%2 kind=%3 h before=%4 with overlap=%5 (expect %6, >= %7) offsetF=%8 (expect %9) restored=%10")
                        .arg(pf(offF==h+3 && hAfter==expect && hAfter>=base+2*h+3+6 && hRestored==hBefore)).arg(lane).arg(s.tracks.value(lane).kind)
                        .arg(hBefore).arg(hAfter).arg(expect).arg(base+2*h+9).arg(offF).arg(h+3).arg(hRestored));
                }
            }

            // CHECK 12 setup: reorder a track (or a track group) through the drag commit path.
            groupKey.clear();dragId.clear();anchorId.clear();dragLane=0;groupMode=false;
            {
                QMap<QString,QList<int>> byGroup;QStringList keys;
                for(auto t=s.tracks.cbegin();t!=s.tracks.cend();++t){
                    if(t.key()<=0 || t->id.isEmpty() || t->groupKey.isEmpty() || timeline->groupInfo(t->groupKey).parent.isEmpty())continue;
                    if(!byGroup.contains(t->groupKey))keys<<t->groupKey;
                    byGroup[t->groupKey]<<t.key();
                }
                // Prefer a group shown in this shot.
                std::stable_sort(keys.begin(),keys.end(),[&](const QString &a,const QString &b){return timeline->inClipGroup(a)>timeline->inClipGroup(b);});
                for(const auto &key:keys)if(byGroup[key].size()>=2){
                    groupKey=key;dragLane=byGroup[key].first();dragId=s.tracks.value(dragLane).id;anchorId=s.tracks.value(byGroup[key].last()).id;break;
                }
                if(groupKey.isEmpty()){
                    QMap<QString,QStringList> siblings;
                    for(const auto &key:s.groupOrder){const auto p=timeline->groupInfo(key).parent;if(!p.isEmpty())siblings[p]<<key;}
                    for(auto it=siblings.cbegin();it!=siblings.cend();++it)if(it->size()>=2){
                        groupMode=true;parentKey=it.key();groupKey=it->first();dragId=groupKey;anchorId=it->last();dragLane=0;break;
                    }
                }
                if(!groupMode && !groupKey.isEmpty())parentKey=timeline->groupInfo(groupKey).parent;
            }
            if(groupKey.isEmpty()){report("SKIP TRACK_REORDER: no group with two tracks and no two sibling groups");phase=10;return true;}
            order0=rowOrder();
            const QString before=steps();
            guardModal("TRACK_REORDER");
            dragTrackStructure(groupKey,dragLane,anchorId,true);
            report(QString("INFO TRACK_REORDER issued groupMode=%1 group=%2 lane=%3 drag=%4 anchor=%5 after=1 order=[%6] steps %7 -> %8")
                .arg(groupMode).arg(groupKey).arg(dragLane).arg(dragId,anchorId,order0.join(","),before,steps()));
            if(!openRequested){report("FAIL TRACK_REORDER: no structural edit was scheduled");phase=10;return true;}
            phase=5;wait=0;return true;
        }

        // CHECK 12: the reorder committed with the retail undo label.
        if(phase==5){
            if(++wait<5)return true;
            QStringList expect=order0;expect.removeAll(dragId);expect<<dragId;
            const QStringList now=rowOrder();
            const QString label=j.back.isEmpty()?QString():j.back.last().label;
            refreshEditMenu();
            const QString want=groupMode?"Drag Track Group Operation":"Drag Track Operation";
            report(QString("%1 TRACK_REORDER order=[%2] (expect [%3]) journal label='%4' (expect '%5') undo='%6' qundo=%7 %8")
                .arg(pf(now==expect && label==want)).arg(now.join(","),expect.join(","),label,want,undoClipAction->text())
                .arg(history.canUndo()?history.undoText():QString("-")).arg(steps()));
            undoEdit();
            phase=6;wait=0;return true;
        }

        // CHECK 13: undo restores the original order.
        if(phase==6){
            if(++wait<5)return true;
            const QStringList now=rowOrder();
            refreshEditMenu();
            report(QString("%1 TRACK_REORDER_UNDO order=[%2] (expect [%3]) redo='%4' %5")
                .arg(pf(now==order0)).arg(now.join(","),order0.join(","),redoClipAction->text(),steps()));
            phase=10;return true;
        }

        if(phase==10){report("DONE");return false;}
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round283.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host283.lib').replace('qt_shell.obj','round283.obj').replace('sfm_widgets.dll','round283.dll').replace('sfm_widgets.map','round283.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round283.cpp > round283-build.log 2>&1 && link @round283.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round283.dll',dest)
  return True
 stage.modules=probe
 out=d/('round283-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST283']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH283']=width
 os.environ['PY283']=sys.executable
 fixture=Path(os.getenv('FRAME283',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','65']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round283.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
