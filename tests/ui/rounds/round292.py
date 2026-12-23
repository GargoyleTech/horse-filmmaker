import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage292=0;
    static QString id292;
    static int depth292=0;
    auto path292=qEnvironmentVariable("SFM_TEST292");
    if(!path292.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path292+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe292(stage292,report))return false;
        ++stage292;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host292.lib")
 assert src.count('    window->tick();')==1
 Path('round292.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe292(int stage,std::function<void(QString)> report){
        // Round 292: shared time view (CQTimeHelper / GetTimeHelper_165ad0, timeline.h,
        // clipview.inl, motion_display.inl). Clip, Motion and Graph share one view; only
        // an explicit Frame command or a new movie re-ranges it. Zoom limits, wheel zoom
        // about the head, scrub-release EnsureTimeVisible(head,30) and 30 px fit margins.
        static int phase=0;
        static QElapsedTimer clock;
        static QString oldUndo,shot0Id,shotA;
        static void *oldFilm=nullptr;
        static int origMode=0,origLeft=0,origSpan=1,L0=0,S0=1,heldLeft=0,heldSpan=0;
        static int aBegin=-1,aEnd=-1,bBegin=-1,bEnd=-1,shots0=-1,splitAt=900,firstA=-1,lastA=-1;
        static bool origFitted=false;
        const QString logPath=qEnvironmentVariable("SFM_TEST292");
        // Timer callbacks outlive this call: log through a by-value path.
        auto late=[logPath](QString text){QFile log(logPath+"/report.log");if(log.open(QIODevice::Append))log.write((text+QChar(10)).toUtf8());};
        // Dismiss any modal or popup left open so --silent never blocks.
        auto dismiss=[&](const QString &where){
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("MODAL "+where+": popup "+m->title());m->close();}
            if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                QString text;if(auto box=qobject_cast<QMessageBox*>(d))text=box->text();
                report("MODAL "+where+": dialog "+d->windowTitle()+" "+text);d->reject();
            }
            if(auto w=QApplication::activeModalWidget())if(!qobject_cast<QDialog*>(w)){report("MODAL "+where+": widget "+w->windowTitle());w->close();}
        };
        // Reject a modal opened synchronously inside an action (e.g. the blade's QMessageBox::warning).
        auto guardModal=[this,late](QString name){
            auto tries=std::make_shared<int>(0);
            auto tick=std::make_shared<std::function<void()>>();
            *tick=[=]{
                if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){late("UNEXPECTED POPUP "+name+": "+m->title());m->close();return;}
                if(auto d=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                    QString text;if(auto box=qobject_cast<QMessageBox*>(d))text=box->text();
                    late("UNEXPECTED MODAL "+name+": "+d->windowTitle()+" "+text);d->reject();return;
                }
                if(++*tries<60)QTimer::singleShot(50,this,*tick);
            };
            QTimer::singleShot(50,this,*tick);
        };
        // Returns true once at least minMs passed and either done or maxMs passed.
        auto waited=[&](int minMs,int maxMs,bool done)->bool{
            if(!clock.isValid())clock.start();
            const qint64 e=clock.elapsed();
            if(e<minMs || (!done && e<maxMs))return false;
            clock.invalidate();return true;
        };
        auto undoText=[&]()->QString{refreshEditMenu();return undoClipAction?undoClipAction->text():QString();};
        auto changed=[&]{return s.film!=oldFilm || undoText()!=oldUndo;};
        auto mark=[&]{oldFilm=s.film;oldUndo=undoText();};
        auto steps=[&]{auto &j=ClipHistory::journal;return QString("hist=%1/%2 back=%3 fwd=%4 open=%5").arg(history.index()).arg(history.count())
            .arg(j.back.size()).arg(j.forward.size()).arg(openRequested?1:0);};
        auto shotList=[&](QVector<const Clip*> &out)->QString{
            out.clear();QStringList all;
            for(const auto &c:s.clips)if(!c.lane && c.end>c.begin)out<<&c;
            std::sort(out.begin(),out.end(),[](const Clip *a,const Clip *b){return a->begin<b->begin;});
            for(auto c:out)all<<QString("'%1'[%2,%3) id=%4 h=%5").arg(c->name).arg(c->begin).arg(c->end).arg(c->id).arg(c->elementHandle);
            return all.join(", ");
        };
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto inA=[&]{return aBegin<=s.frame && s.frame<aEnd;};
        auto inB=[&]{return bBegin<=s.frame && s.frame<bEnd;};
        auto t=timeline;
        const char *modeNames[]={"Clip","Motion","Graph"};
        auto view=[&]{
            return QString("[%1 left=%2 span=%3 origin=%4 width=%5 fitted=%6 head=%7 headX=%8 shot='%9']")
                .arg(QString::fromLatin1(modeNames[qBound(0,t->mode,2)])).arg(t->left).arg(t->span).arg(t->timeOrigin()).arg(t->timeWidth())
                .arg(int(t->movieFitted())).arg(s.frame).arg(t->x(s.frame)).arg(s.shot);
        };
        // Frame range a..b exactly across the strip (no margin), head left alone.
        auto setView=[&](int a,int b){t->setTimeRange(a,b,0);t->lastHeadFrame=s.frame;t->update();};
        auto sameView=[&]{return t->left==L0 && t->span==S0;};
        auto holdView=[&]{L0=t->left;S0=t->span;};
        auto within=[](double a,double b,double tol){return qIsFinite(a) && qIsFinite(b) && qAbs(a-b)<=tol;};
        // One frame's width in pixels: integer left/span rounding moves the head by up to this.
        auto frameTol=[&]{return 1.0+double(t->timeWidth())/qMax(1,t->span);};
        auto canvasY=[&]{return t->mode?(t->graphTop()+t->graphBottom())/2:t->height()/2;};
        // Synthetic plain wheel notches (+ = away from the user = zoom in), no modifiers.
        auto wheel=[&](int notches,QPoint pos){
            for(int i=0;i<qAbs(notches);++i){
                QWheelEvent ev(QPointF(pos),QPointF(t->mapToGlobal(pos)),QPoint(),QPoint(0,notches>0?120:-120),
                               Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
                QApplication::sendEvent(t,&ev);
            }
        };
        // Left press + release at pos on the time strip (a scrub without motion).
        auto scrubClick=[&](QPoint pos)->QString{
            QMouseEvent press(QEvent::MouseButtonPress,QPointF(pos),QPointF(t->mapToGlobal(pos)),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(t,&press);
            const bool scrub=t->scrubbing;const int during=s.frame;const int dl=t->left,ds=t->span;
            QMouseEvent release(QEvent::MouseButtonRelease,QPointF(pos),QPointF(t->mapToGlobal(pos)),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
            QApplication::sendEvent(t,&release);
            return QString("pressScrubbing=%1 frameOnPress=%2 viewOnPress=%3/%4").arg(int(scrub)).arg(during).arg(dl).arg(ds);
        };
        // Pixel margins of frames a and b from the strip's time edges.
        auto margins=[&](int a,int b,int &lo,int &hi){lo=t->x(a)-t->timeOrigin();hi=t->timeOrigin()+t->timeWidth()-t->x(b);};
        auto marginCheck=[&](const char *name,int a,int b){
            int lo=0,hi=0;margins(a,b,lo,hi);
            report(QString("CHECK %1: %2 frames [%3,%4] leftMargin=%5 rightMargin=%6 (expect 30 +-2) %7")
                   .arg(QString::fromLatin1(name)).arg(verdict(within(lo,30,2) && within(hi,30,2))).arg(a).arg(b).arg(lo).arg(hi).arg(view()));
        };
        auto restoreView=[&]{
            if(t->mode!=origMode)restoreMode(origMode);
            if(origFitted)t->fitMovie();
            else{t->span=t->boundSpan(origSpan);t->left=t->boundLeft(origLeft,t->span);t->lastHeadFrame=s.frame;t->update();}
        };
        auto finish=[&]{
            restoreView();
            report(QString("INFO restored view %1 (orig mode=%2 left=%3 span=%4 fitted=%5)").arg(view()).arg(origMode).arg(origLeft).arg(origSpan).arg(int(origFitted)));
            dismiss("end");
            report(QString("CHECK no_modal_left: %1").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget())));
            report("DONE");
            return false;
        };
        dismiss(QString("phase%1").arg(phase));

        // Phase 0: baseline; Clip Editor with a non-fit view [300,700), head at 500.
        if(phase==0){
            pause();
            origMode=t->mode;origLeft=t->left;origSpan=t->span;origFitted=t->movieFitted();
            QVector<const Clip*> shots;
            const QString all=shotList(shots);
            shots0=shots.size();
            report(QString("INFO start %1 count=%2 fps=%3 shots(%4): %5").arg(view()).arg(s.count).arg(s.fps).arg(shots0).arg(all));
            if(s.count<1300){report(QString("CHECK fixture_length: FAIL count=%1 < 1300").arg(s.count));return finish();}
            for(auto c:shots)if(c->begin<splitAt && splitAt<c->end){shot0Id=c->id;break;}
            if(t->mode)restoreMode(0);
            seek(500);
            setView(300,700);
            phase=1;return true;
        }

        // Phase 1: view set in Clip; switch to Motion.
        if(phase==1){
            if(!waited(600,600,true))return true;
            holdView();
            report(QString("CHECK clip_view_set: %1 %2 (expect left=300 span=400, not fitted)")
                   .arg(verdict(t->mode==0 && t->left==300 && t->span==400 && !t->movieFitted())).arg(view()));
            restoreMode(1);
            phase=2;return true;
        }

        // Phase 2: Motion keeps the Clip view; switch to Graph.
        if(phase==2){
            if(!waited(600,600,true))return true;
            report(QString("CHECK motion_keeps_view: %1 %2 (expect left=%3 span=%4)").arg(verdict(t->mode==1 && sameView())).arg(view()).arg(L0).arg(S0));
            restoreMode(2);
            phase=3;return true;
        }

        // Phase 3: Graph keeps it; back to Clip.
        if(phase==3){
            if(!waited(600,600,true))return true;
            report(QString("CHECK graph_keeps_view: %1 %2 (expect left=%3 span=%4)").arg(verdict(t->mode==2 && sameView())).arg(view()).arg(L0).arg(S0));
            restoreMode(0);
            phase=4;return true;
        }

        // Phase 4: Clip after the round trip; wheel zoom about the head (pointer elsewhere).
        if(phase==4){
            if(!waited(600,600,true))return true;
            report(QString("CHECK clip_keeps_view_roundtrip: %1 %2 (expect left=%3 span=%4)").arg(verdict(t->mode==0 && sameView())).arg(view()).arg(L0).arg(S0));
            const QPoint pos(t->timeOrigin()+t->timeWidth()/4,t->height()/2);
            const int x0=t->x(s.frame),span0=t->span;
            wheel(1,pos);
            const int x1=t->x(s.frame),span1=t->span;
            report(QString("CHECK wheel_in_clip_keeps_head_x: %1 span %2->%3 headX %4->%5 tol=%6 pointerX=%7 %8")
                   .arg(verdict(span1<span0 && within(x0,x1,frameTol()))).arg(span0).arg(span1).arg(x0).arg(x1).arg(frameTol()).arg(pos.x()).arg(view()));
            wheel(-1,pos);
            const int x2=t->x(s.frame),span2=t->span;
            report(QString("CHECK wheel_out_clip_keeps_head_x: %1 span %2->%3 headX %4->%5 (expect span back to ~%6) %7")
                   .arg(verdict(span2>span1 && within(x1,x2,frameTol()) && within(span2,span0,2))).arg(span1).arg(span2).arg(x1).arg(x2).arg(span0).arg(view()));
            restoreMode(1);
            setView(300,700);
            phase=5;return true;
        }

        // Phase 5: wheel zoom in Motion keeps the head x.
        if(phase==5){
            if(!waited(600,600,true))return true;
            const QPoint pos(t->timeOrigin()+t->timeWidth()/4,canvasY());
            const int x0=t->x(s.frame),span0=t->span;
            wheel(1,pos);
            const int x1=t->x(s.frame),span1=t->span;
            wheel(-1,pos);
            const int x2=t->x(s.frame),span2=t->span;
            report(QString("CHECK wheel_motion_keeps_head_x: %1 span %2->%3->%4 headX %5->%6->%7 %8")
                   .arg(verdict(t->mode==1 && span1<span0 && span2>span1 && within(x0,x1,frameTol()) && within(x1,x2,frameTol())))
                   .arg(span0).arg(span1).arg(span2).arg(x0).arg(x1).arg(x2).arg(view()));
            restoreMode(2);
            setView(300,700);
            phase=6;return true;
        }

        // Phase 6: wheel zoom in Graph (canvas, then lower ruler) keeps the head x.
        if(phase==6){
            if(!waited(600,600,true))return true;
            const QPoint canvas(t->timeOrigin()+t->timeWidth()/4,canvasY());
            const QPoint ruler(t->timeOrigin()+t->timeWidth()/4,t->graphBottom()+5);
            const int x0=t->x(s.frame),span0=t->span;
            wheel(1,canvas);
            const int x1=t->x(s.frame),span1=t->span;
            wheel(-1,ruler);
            const int x2=t->x(s.frame),span2=t->span;
            report(QString("CHECK wheel_graph_keeps_head_x: %1 span %2->%3(canvas)->%4(ruler) headX %5->%6->%7 %8")
                   .arg(verdict(t->mode==2 && span1<span0 && span2>span1 && within(x0,x1,frameTol()) && within(x1,x2,frameTol())))
                   .arg(span0).arg(span1).arg(span2).arg(x0).arg(x1).arg(x2).arg(view()));
            restoreMode(0);
            phase=7;return true;
        }

        // Phase 7: zoom limits in Clip (wheel, View zoom actions, direct calls).
        if(phase==7){
            if(!waited(600,600,true))return true;
            setView(300,700);
            const double fps=s.fps>0 && qIsFinite(s.fps)?s.fps:24.;
            const int expectMax=int(qBound(1.,fps*qMin(10.*qMax(t->timeWidth(),2000),40000.),1.e7));
            auto bounded=[&]{
                const int room=t->maxTimeSpan();
                const double f=t->frameAtPixel(t->timeOrigin()+t->timeWidth());
                return t->span>=1 && t->left>=-room && t->left<=qMax(0,s.count)+room-t->span && qIsFinite(f) && qAbs(t->x(s.frame))<20000000;
            };
            const QPoint pos(t->timeOrigin()+t->timeWidth()/4,t->height()/2);
            wheel(150,pos);
            report(QString("CHECK wheel_zoom_in_clamps: %1 span=%2 (expect 1 frame) bounded=%3 %4")
                   .arg(verdict(t->span==1 && bounded())).arg(t->span).arg(int(bounded())).arg(view()));
            wheel(-250,pos);
            report(QString("CHECK wheel_zoom_out_clamps: %1 span=%2 maxTimeSpan=%3 expected %4 (10 s/px over max(width,2000) px, capped 40000 s) bounded=%5 %6")
                   .arg(verdict(t->span==t->maxTimeSpan() && t->span==expectMax && bounded())).arg(t->span).arg(t->maxTimeSpan()).arg(expectMax).arg(int(bounded())).arg(view()));
            setView(300,700);
            for(int i=0;i<80;++i)zoomIn();
            const int minSpan=t->span;const bool minOk=bounded();
            for(int i=0;i<80;++i)zoomOut();
            report(QString("CHECK zoom_actions_clamp: %1 80x zoomIn span=%2 bounded=%3; 80x zoomOut span=%4 (max %5) bounded=%6 %7")
                   .arg(verdict(minSpan==1 && minOk && t->span==t->maxTimeSpan() && bounded())).arg(minSpan).arg(int(minOk))
                   .arg(t->span).arg(t->maxTimeSpan()).arg(int(bounded())).arg(view()));
            t->zoom(1.e-12,s.frame);const int tiny=t->span;const bool tinyOk=bounded();
            t->zoom(1.e12,s.frame);const int huge=t->span;const bool hugeOk=bounded();
            report(QString("CHECK zoom_extreme_factors_finite: %1 zoom(1e-12) span=%2 bounded=%3; zoom(1e12) span=%4 bounded=%5 %6")
                   .arg(verdict(tiny==1 && tinyOk && huge==t->maxTimeSpan() && hugeOk)).arg(tiny).arg(int(tinyOk)).arg(huge).arg(int(hugeOk)).arg(view()));
            t->zoom(std::numeric_limits<double>::infinity(),s.frame);
            report(QString("INFO zoom(+inf) -> span=%1 bounded=%2 %3 (non-finite factor; retail has no such input)").arg(t->span).arg(int(bounded())).arg(view()));
            setView(300,700);
            seek(500);
            phase=8;return true;
        }

        // Phase 8: scrub release within 30 px of the right edge pulls the view; left edge holds.
        if(phase==8){
            if(!waited(600,600,true))return true;
            if(t->left!=300 || t->span!=400)setView(300,700);
            const int beforeLeft=t->left;
            const int px=t->timeOrigin()+t->timeWidth()-8;
            const QString how=scrubClick(QPoint(px,t->height()-9));
            const int right=t->timeOrigin()+t->timeWidth()-t->x(s.frame);
            report(QString("CHECK scrub_release_right_margin: %1 clickX=%2 frame=%3 rightMargin=%4 (expect 30 +-%5) left %6->%7 (far edge holds) %8 %9")
                   .arg(verdict(!t->scrubbing && within(right,30,frameTol()+1) && within(t->left,beforeLeft,1))).arg(px).arg(s.frame).arg(right)
                   .arg(frameTol()+1).arg(beforeLeft).arg(t->left).arg(how).arg(view()));
            holdView();
            phase=9;return true;
        }

        // Phase 9: the pulled view survives the frame render; then the left edge.
        if(phase==9){
            if(!waited(800,800,true))return true;
            report(QString("CHECK scrub_release_right_stable: %1 %2 (expect left=%3 span=%4)").arg(verdict(sameView())).arg(view()).arg(L0).arg(S0));
            setView(300,700);
            const double rightFrame=t->frameAtPixel(t->timeOrigin()+t->timeWidth());
            const int px=t->timeOrigin()+8;
            const QString how=scrubClick(QPoint(px,t->height()-9));
            const int lo=t->x(s.frame)-t->timeOrigin();
            const double rightAfter=t->frameAtPixel(t->timeOrigin()+t->timeWidth());
            report(QString("CHECK scrub_release_left_margin: %1 clickX=%2 frame=%3 leftMargin=%4 (expect 30 +-%5) rightEdgeFrame %6->%7 (far edge holds) %8 %9")
                   .arg(verdict(within(lo,30,frameTol()+1) && within(rightFrame,rightAfter,1.5))).arg(px).arg(s.frame).arg(lo).arg(frameTol()+1)
                   .arg(rightFrame,0,'f',1).arg(rightAfter,0,'f',1).arg(how).arg(view()));
            holdView();
            const int mid=t->timeOrigin()+t->timeWidth()/2;
            const QString how2=scrubClick(QPoint(mid,t->height()-9));
            report(QString("CHECK scrub_release_middle_no_reframe: %1 frame=%2 %3 %4").arg(verdict(sameView())).arg(s.frame).arg(how2).arg(view()));
            phase=10;return true;
        }

        // Phase 10: Clip movie fit leaves 30 px; switch to Motion with a fitted view.
        if(phase==10){
            if(!waited(800,800,true))return true;
            report(QString("CHECK scrub_release_middle_stable: %1 %2").arg(verdict(sameView())).arg(view()));
            t->fitMovie();
            report(QString("INFO fitMovie fitted=%1").arg(int(t->movieFitted())));
            marginCheck("fit_movie_margins_clip",0,qMax(1,s.count));
            restoreMode(1);
            phase=11;return true;
        }

        // Phase 11: a fitted view is refitted for the Motion strip width; Frame (fitShot) leaves 30 px.
        if(phase==11){
            if(!waited(600,600,true))return true;
            report(QString("CHECK fit_kept_in_motion: %1 fitted=%2 %3").arg(verdict(t->movieFitted())).arg(int(t->movieFitted())).arg(view()));
            marginCheck("fit_movie_margins_motion",0,qMax(1,s.count));
            t->fitShot();
            marginCheck("fit_shot_margins_motion",t->first,t->last+1);
            restoreMode(2);
            phase=12;return true;
        }

        // Phase 12: Graph fitShot; Clip frameClips on the selected shot; Shot ID overlay reachability.
        if(phase==12){
            if(!waited(600,600,true))return true;
            report(QString("INFO graph after fitShot in motion %1").arg(view()));
            t->fitShot();
            marginCheck("fit_shot_margins_graph",t->first,t->last+1);
            restoreMode(0);
            QVector<const Clip*> shots;shotList(shots);
            const Clip *cur=nullptr;for(auto c:shots)if(c->begin<=s.frame && s.frame<c->end){cur=c;break;}
            if(cur){
                t->setClipIds({cur->id});
                t->frameClips();
                int lo=0,hi=0;margins(cur->begin,cur->end,lo,hi);
                report(QString("CHECK frame_clips_margins: %1 shot '%2' [%3,%4) leftMargin=%5 rightMargin=%6 (expect 30 +-3, pad=min(30,width/4)) %7")
                       .arg(verdict(within(lo,30,3) && within(hi,30,3))).arg(cur->name).arg(cur->begin).arg(cur->end).arg(lo).arg(hi).arg(view()));
            }else report("CHECK frame_clips_margins: SKIP head not in a shot");
            // Shot ID overlay outside shots (viewport.h): text '<NO SHOT FOUND>' top, movie time bottom-right.
            int gaps=0,gapFrame=-1;
            for(int f=0;f<s.count;++f){
                bool covered=false;for(auto c:shots)if(c->begin<=f && f<c->end){covered=true;break;}
                if(!covered){++gaps;if(gapFrame<0)gapFrame=f;}
            }
            report(QString("CHECK shot_id_overlay_outside_shot: SKIP probe runs only while s.shotId!=-1 and the overlay text is painted, not readable; "
                           "uncovered frames=%1 first=%2 showShotIdOverlay=%3 (expected outside shots: top '<NO SHOT FOUND>', bottom-right = movie time %4)")
                   .arg(gaps).arg(gapFrame).arg(int(showShotIdOverlay)).arg(gapFrame>=0?s.time(gapFrame):QString("-")));
            if(shot0Id.isEmpty()){
                report(QString("CHECK shot_change_keeps_view: SKIP no shot spans frame %1").arg(splitAt));
                return finish();
            }
            t->setClipIds({shot0Id});
            seek(splitAt);
            phase=13;return true;
        }

        // Phase 13: Blade Clips at 900 to get two shots (as round 288).
        if(phase==13){
            if(!waited(600,600,true))return true;
            if(t->mode)restoreMode(0);
            auto blade=t->clipBindings.actions.value(ClipBindings::Blade);
            if(t->clipIds!=QStringList{shot0Id})t->setClipIds({shot0Id});
            setView(600,1200);holdView();
            heldLeft=t->left;heldSpan=t->span;
            const QString before=steps();
            mark();
            guardModal("BLADE");
            if(blade && blade->isEnabled())blade->trigger();
            else t->runClipCommand(ClipBindings::Blade);
            report(QString("INFO blade_issued action=%1 enabled=%2 frame=%3 steps %4 -> %5 changed=%6")
                   .arg(blade?blade->objectName():QString("<none>")).arg(blade && blade->isEnabled()).arg(s.frame).arg(before,steps()).arg(int(openRequested || changed())));
            phase=14;return true;
        }

        // Phase 14: two shots; set a view covering the cut; Motion, head in shot A.
        if(phase==14){
            if(!waited(1200,8000,changed()))return true;
            QVector<const Clip*> shots;
            const QString all=shotList(shots);
            report(QString("INFO after blade reload %1 (before reload left=%2 span=%3) shots(%4): %5 undo='%6'")
                   .arg(view()).arg(heldLeft).arg(heldSpan).arg(shots.size()).arg(all).arg(undoText()));
            report(QString("INFO blade_reload_keeps_view: %1").arg(t->left==heldLeft && t->span==heldSpan?"kept":"reframed"));
            if(shots.size()<2 || shots[0]->end!=splitAt){
                report("CHECK shot_change_keeps_view: SKIP blade did not produce two shots split at 900");
                if(undoText().contains("Split Clips")){phase=20;mark();undoEdit();return true;}
                return finish();
            }
            aBegin=shots[0]->begin;aEnd=shots[0]->end;bBegin=shots[1]->begin;bEnd=shots[1]->end;
            restoreMode(1);
            seek(700);
            setView(600,1200);
            phase=15;return true;
        }

        // Phase 15: Motion in shot A; seek into shot B (inside the view).
        if(phase==15){
            if(!waited(1000,1000,true))return true;
            holdView();shotA=s.shot;firstA=t->first;lastA=t->last;
            report(QString("INFO motion in shot A inA=%1 first=%2 last=%3 %4").arg(int(inA())).arg(firstA).arg(lastA).arg(view()));
            seek(1100);
            phase=16;return true;
        }

        // Phase 16: shot change in Motion keeps the view; to Graph.
        if(phase==16){
            if(!waited(1000,1000,true))return true;
            report(QString("CHECK shot_change_keeps_view_motion: %1 inB=%2 shot '%3'->'%4' range [%5,%6]->[%7,%8] %9 (expect left=%10 span=%11)")
                   .arg(verdict(inB() && t->mode==1 && sameView())).arg(int(inB())).arg(shotA,s.shot).arg(firstA).arg(lastA).arg(t->first).arg(t->last)
                   .arg(view()).arg(L0).arg(S0));
            restoreMode(2);
            phase=17;return true;
        }

        // Phase 17: Graph keeps it; seek back into shot A.
        if(phase==17){
            if(!waited(800,800,true))return true;
            report(QString("CHECK graph_keeps_view_shot_b: %1 %2 (expect left=%3 span=%4)").arg(verdict(t->mode==2 && sameView())).arg(view()).arg(L0).arg(S0));
            seek(700);
            phase=18;return true;
        }

        // Phase 18: shot change in Graph keeps the view; to Clip.
        if(phase==18){
            if(!waited(1000,1000,true))return true;
            report(QString("CHECK shot_change_keeps_view_graph: %1 inA=%2 %3 (expect left=%4 span=%5)").arg(verdict(inA() && t->mode==2 && sameView())).arg(int(inA())).arg(view()).arg(L0).arg(S0));
            restoreMode(0);
            phase=19;return true;
        }

        // Phase 19: Clip keeps it; undo our blade.
        if(phase==19){
            if(!waited(800,800,true))return true;
            report(QString("CHECK clip_keeps_view_after_shots: %1 %2 (expect left=%3 span=%4)").arg(verdict(t->mode==0 && sameView())).arg(view()).arg(L0).arg(S0));
            if(!undoText().contains("Split Clips")){report(QString("CHECK undo_blade: FAIL undo text '%1' is not our blade").arg(undoText()));return finish();}
            mark();
            guardModal("UNDO_BLADE");
            undoEdit();
            phase=20;return true;
        }

        // Phase 20: blade undone; restore the original view.
        if(phase==20){
            if(!waited(1200,8000,changed()))return true;
            QVector<const Clip*> shots;
            const QString all=shotList(shots);
            report(QString("CHECK undo_blade: %1 shots(%2) (orig %3): %4 undo now='%5' %6")
                   .arg(verdict(shots.size()==shots0)).arg(shots.size()).arg(shots0).arg(all).arg(undoText()).arg(steps()));
            return finish();
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round292.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host292.lib').replace('qt_shell.obj','round292.obj').replace('sfm_widgets.dll','round292.dll').replace('sfm_widgets.map','round292.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round292.cpp > round292-build.log 2>&1 && link @round292.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round292.dll',dest)
  return True
 stage.modules=probe
 out=d/('round292-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST292']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH292']=width
 os.environ['PY292']=sys.executable
 fixture=Path(os.getenv('FRAME292',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','90']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round292.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
