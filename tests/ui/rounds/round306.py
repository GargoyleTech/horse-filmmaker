import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage306=0;
    static QString id306;
    static int depth306=0;
    auto path306=qEnvironmentVariable("SFM_TEST306");
    if(!path306.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path306+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        window->request306=&request;
        if(!window->probe306(stage306,report))return false;
        ++stage306;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host306.lib")
 assert src.count('    window->tick();')==1
 assert src.count('    friend bool QtPump(EditorRequest &);')==1
 Path('round306.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    // The request QtPump last built (set by the round 306 hook before each
    // probe call): its refine flag is the focal-plane gate observable.
    EditorRequest *request306=nullptr;
    bool probe306(int stage,std::function<void(QString)> report){
        // Round 306: live checks of the round 305 work (QT_PARITY.md "Rounds
        // 303-305", audit305/impl_report.md). File menu captions and keys
        // (createmenus_aa9f0.cpp:45-57); the Graph Editor gear block
        // (Slot50_d4f50); console registrations and output of sfm_printElement,
        // sfm_watchfile_remove (wrong arg count is silent), sfm_memory and
        // ifm_ts_handle_size (sfm_watchfile_add and the stylesheet commands are
        // never run); the focal-plane refinement gate (moviedoc.cpp:15560-15567);
        // Mute/Unmute Clips enabled in the film and FX clip menus; double-click
        // on a film clip (enters the shot) and on an FX clip (nothing); Shift+
        // click on a track mute box (whole group, one undo step); New Light at
        // intensity 500 with the shipped s_LightControls ranges; New Camera from
        // the Work Camera (work pose, focus 72); export of one TGA frame into a
        // missing folder (OnExport CreateDirHierarchy). Every edit is undone,
        // every setting restored, nothing saved, no shell command is executed.
        Q_UNUSED(stage);
        static int phase=0,depth=0;
        static bool finished=false,pending=false;
        static QElapsedTimer clock,pendingClock;
        // Owned by qApp, not this Editor: structural edits and their undo
        // reload the session and replace the Editor (see round297/303).
        static QPointer<QTimer> watch;
        static QStringList boxes,answers;
        static QList<QStringList> menus;
        static QList<QMap<QString,int>> menuStates;
        static QPointer<QMenu> lastMenu;
        static bool answerInput=false,fillExport=false;
        static int exportFrame=-1;
        static QString exportPath;
        static QString fixturePath,oldUndo,origFilter,origLight,filmId;
        static void *oldFilm=nullptr;
        static qint64 fixtureSize=-1,fixtureTime=-1;
        static int origFrame=0,origMode=0,origLeft=0,origSpan=1,origScroll=0;
        static bool origFitted=false,origFocal=false,origOutliner=false,origUseWork=false,origHasWork=false;
        static CameraPose origWorkPose={};
        static QStringList origIds;
        static int markN=0;
        static QString rootGuid,rootType;
        static bool refine0=false;
        static int revision0=0;
        static QString fxTrack,newGroup,muteKey,fxId;
        static QStringList groups0,laneBefore;
        static bool createdGroup=false,createdTrack=false,createdTrack2=false,fxMade=false;
        static int fxFirst=-1,fxLen=0,fxShotB=0,fxShotE=0;
        static bool *cleanupFlag=nullptr;
        static QString cleanupLabel;
        static int left0=0,span0=1,frame0=0,mutedLane=-1,index0=0;
        static QMap<int,bool> mute0;
        static bool muteRestored=true;
        static QStringList lightKeys0,cameraKeys0;
        static QString newLight,newCamera,selected0;
        static CameraPose expectPose={};
        static bool lightMade=false,cameraMade=false;
        static QString exportDir,exportTarget;
        static QSize dims0[2];
        static int dpi0=0,layout0=0,vtarget0=6,atarget0=-1,codec0=-1,duration0=0,units0=0;
        static QString codecId0,fileBase0;
        static QPair<double,double> custom0;
        static bool rangeChosen0=false,customChosen0=false,writeDepth0=false,chosen0[2]={},exportSnap=false,decals0=false,commandsChosen0=false;
        static RenderCommand commands0[2];
        if(finished)return false;
        // A menu or modal opened by this probe runs a nested event loop that
        // can reach this hook again: never act from inside one.
        if(depth)return true;
        struct Depth{int &d;explicit Depth(int &x):d(x){++d;}~Depth(){--d;}} guard(depth);
        if(pending){
            if(pendingClock.elapsed()<30000)return true;
            report("NOTE a scheduled menu or dialog did not return within 30 s; closing what is open");
            if(auto m=QApplication::activePopupWidget())m->close();
            if(auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget()))dlg->reject();
            pending=false;
        }
        auto t=timeline;
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto clean=[](QString text){text.replace(QChar(13),QString());text.replace(QChar(10),QString(" | "));return text;};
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
        auto setView=[&](int a,int b){timeline->setTimeRange(qMax(0,a),qMin(qMax(1,s.count),qMax(a+1,b)),0);timeline->lastHeadFrame=s.frame;timeline->update();};
        auto rowY=[&](int i,int px)->int{
            int y0=-1,y1=-1;
            for(int y=timeline->clipTop();y<timeline->clipBottom();++y)if(timeline->clipAt(QPoint(px,y))==i){if(y0<0)y0=y;y1=y;}
            return y0<0?-1:(y0+y1)/2;
        };
        auto mouse=[&](QEvent::Type type,QPoint pt,Qt::MouseButton button,Qt::MouseButtons buttons,Qt::KeyboardModifiers mods){
            QMouseEvent ev(type,QPointF(pt),QPointF(timeline->mapToGlobal(pt)),button,buttons,mods);
            QCoreApplication::sendEvent(timeline,&ev);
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
        // Tracks of one track group that toggleTrack(group=true) walks.
        auto groupLanes=[&](const QString &key){
            QList<int> out;
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)
                if(it.key()>0 && !it->id.isEmpty() && !key.isEmpty() && it->groupKey==key)out<<it.key();
            return out;
        };
        auto fxRange=[&](int lane,int &b,int &e)->bool{
            auto it=s.tracks.constFind(lane);
            if(it==s.tracks.cend() || it->kind!=2 || !it->binding.base.film || !it->binding.base.tick)return false;
            b=0;e=s.count;
            if(auto shot=soundOwner(it->binding.base)){b=qMax(0,shot->begin);e=qMin(s.count,shot->end);}
            return e-b>=16;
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
            return QString("lane %1 not on screen").arg(lane);
        };
        // A point on a lane's mute box (timeline.h mousePressEvent: x in
        // [gut()+59,gut()+81) of the 21 px header; x=gut()+70 avoids the
        // synch box, which ends at gut()+60).
        auto headerPoint=[&](int lane,QPoint &pt)->bool{
            auto scan=[&]()->bool{
                for(const auto &r:timeline->laneRows()){
                    if(r.lane!=lane)continue;
                    const int y=r.top+10;
                    if(y>=timeline->clipTop() && y<timeline->clipBottom()){pt=QPoint(timeline->gut()+70,y);return true;}
                }
                return false;
            };
            if(scan())return true;
            if(auto bar=timeline->clipScroll)for(int v=0;v<=bar->maximum();v+=10){bar->setValue(v);timeline->update();if(scan())return true;}
            return false;
        };
        // One default Viewport FX clip on lane (the CreateClipOfType write of
        // round297's createFx / round303's create3).
        auto createFx=[&](int lane)->QString{
            using namespace SessionFile;
            if(movie || openRequested)return "busy";
            const auto track=s.tracks.constFind(lane);
            if(track==s.tracks.cend() || track->kind!=2)return QString("lane %1 is not an effects track").arg(lane);
            const auto &binding=track->binding.base;
            if(!binding.film || !binding.tick)return "effects track has no film binding";
            const QString trackId=track->id,groupId=track->groupKey;
            const QString ownerId=timeline->groupInfo(groupId).parent;
            const int tick0=binding.tick(binding.film,qRound(fxFirst*10000./s.fps));
            const int tick1=binding.tick(binding.film,qRound((fxFirst+2*fxLen)*10000./s.fps));
            if(tick1<=tick0)return QString("non-increasing ticks %1 %2").arg(tick0).arg(tick1);
            pause();
            QString error;
            QApplication::setOverrideCursor(Qt::WaitCursor);
            try{
                ClipHistory::Change step;
                step.label=QString("Probe306 Create FX Clip");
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
                    const auto guid=QUuid::createUuid().toRfc4122();
                    const int clip=out.add(QByteArray("DmeViewportFXClip"),QByteArray("Probe306 FX"),guid);
                    const int time=out.add("DmeTimeFrame","unnamed");
                    out.set(time,"start",7,word(tick0));
                    out.set(time,"duration",7,word(tick1-tick0));
                    out.set(time,"offset",7,word(0));
                    out.set(time,"scale",3,real(1));
                    out.set(clip,"timeFrame",1,word(time));
                    out.set(clip,"mute",4,flag(false));
                    out.set(clip,"trackGroups",15,refs({}));
                    out.set(clip,"displayScale",3,real(1));
                    out.set(clip,"color",8,word(0));
                    out.set(clip,"text",5,out.text(""));
                    children.push_back(clip);
                    TrackGroupEdit::writeList(out,src,laneId,"children",children);
                    error=finishTrackStructure(step,before,out.encode(),copies,s.frame);
                }
            }catch(const std::exception &e){error=utf(e.what());}
            QApplication::restoreOverrideCursor();
            return error;
        };
        // Console: each command is followed by an echo mark. The engine runs
        // both in order on its next frame, after the input echo lines.
        auto consoleText=[&]()->QString{if(consoleFlush)consoleFlush();return consoleDocument?consoleDocument->toPlainText():QString();};
        auto markText=[&]{return QString("probe306_mark_%1").arg(markN,3,10,QChar('0'));};
        auto sendCommand=[&](const QString &line){
            ++markN;clock.invalidate();
            consoleService.submit(line.toLocal8Bit().constData());
            consoleService.submit(QString("echo "+markText()).toLatin1().constData());
        };
        // The text between the echo of the mark command and the mark itself.
        auto commandOutput=[&](QString &out)->bool{
            const QString text=consoleText();
            const QString m=markText();
            const QString echoLine="> echo "+m;
            const int e=int(text.lastIndexOf(echoLine));
            if(e<0)return false;
            const int from=e+int(echoLine.size());
            for(int at=int(text.indexOf(m,from));at>=0;at=int(text.indexOf(m,at+1))){
                int end=at+int(m.size());
                // The engine echo command prints its arguments with a trailing space.
                while(end<text.size() && text.at(end)==QChar(32))++end;
                const bool startLine=at>0 && text.at(at-1)==QChar(10);
                const bool endLine=end>=text.size() || text.at(end)==QChar(10) || text.at(end)==QChar(13);
                if(startLine && endLine){out=text.mid(from,at-from).trimmed();return true;}
            }
            return false;
        };
        auto consoleTail=[&]{const QString text=consoleText();return clean(text.right(500));};
        auto visibleTexts=[](QMenu *m,bool all){
            QStringList out;
            if(!m)return out;
            for(auto a:m->actions()){
                if(!all && !a->isVisible())continue;
                QString text=a->text().section(QChar(9),0,0);text.remove(QChar('&'));
                out<<(a->isSeparator()?QString("-"):text);
            }
            return out;
        };
        auto angleDiff=[](float a,float b){double d=std::fmod(std::fabs(double(a)-double(b)),360.0);return d>180?360-d:d;};
        auto poseText=[](const CameraPose &p){
            return QString("[%1 %2 %3 | %4 %5 %6 | fov %7 focus %8]").arg(p.x,0,'f',3).arg(p.y,0,'f',3).arg(p.z,0,'f',3)
                .arg(p.pitch,0,'f',3).arg(p.yaw,0,'f',3).arg(p.roll,0,'f',3).arg(p.fov,0,'f',3).arg(p.focus,0,'f',3);
        };

        // Phase 0: baseline, watcher.
        if(phase==0){
            pause();
            fixturePath=qEnvironmentVariable("FRAME306");
            {const QFileInfo f(fixturePath);fixtureSize=f.exists()?f.size():-1;fixtureTime=f.exists()?f.lastModified().toMSecsSinceEpoch():-1;}
            origMode=t->mode;origLeft=t->left;origSpan=t->span;origFitted=t->movieFitted();origFrame=s.frame;origIds=t->clipIds;
            origScroll=t->clipScroll?t->clipScroll->value():0;
            origFocal=showFocalPlane;origOutliner=t->graphOutlinerShown();origFilter=filter?filter->text():QString();
            origUseWork=viewport->useWork;origLight=viewport->lightId;origHasWork=hasWork;origWorkPose=workPose;
            if(!watch){
                watch=new QTimer(QCoreApplication::instance());watch->setInterval(40);
                QObject::connect(watch,&QTimer::timeout,watch,[]{
                    // Record each popup's captions and enable states once, then close it.
                    if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){
                        if(m==lastMenu)return;
                        lastMenu=m;
                        QStringList texts;QMap<QString,int> states;
                        for(auto a:m->actions()){
                            QString text=a->text().section(QChar(9),0,0);text.remove(QChar('&'));
                            texts<<(a->isSeparator()?QString("-"):text+(a->isEnabled()?QString():QString(" [off]")));
                            if(!a->objectName().isEmpty())states[a->objectName()]=a->isEnabled()?1:0;
                        }
                        menus<<texts;menuStates<<states;
                        m->close();
                        return;
                    }
                    QWidget *mw=QApplication::activeModalWidget();
                    if(!mw || dynamic_cast<LayoffProgress*>(mw))return;
                    if(auto in=qobject_cast<QInputDialog*>(mw)){
                        if(answerInput){answers<<in->windowTitle()+"='"+in->textValue()+"'";answerInput=false;in->accept();}
                        else{boxes<<"input "+in->windowTitle();in->reject();}
                        return;
                    }
                    if(auto mb=qobject_cast<QMessageBox*>(mw)){boxes<<mb->windowTitle()+": "+QString(mb->text()).replace(QChar(10),QString(" | "));mb->done(0);return;}
                    if(auto dlg=qobject_cast<QDialog*>(mw)){
                        if(fillExport && dlg->objectName()=="QMovieLayoffSettingsDialog"){
                            // Image Sequence, TGA, Mono, Custom range of one
                            // frame, no audio, the missing-folder path; then Export.
                            fillExport=false;
                            QStringList notes;
                            if(auto c=dlg->findChild<QComboBox*>("ExportType"))c->setCurrentIndex(1);else notes<<"no ExportType";
                            if(auto c=dlg->findChild<QComboBox*>("ImageFormat")){const int i=c->findData(QString("tga"));if(i>=0)c->setCurrentIndex(i);else notes<<"no tga item";}
                            else notes<<"no ImageFormat";
                            for(auto c:dlg->findChildren<QComboBox*>())if(c->count()>=2 && c->itemText(0)=="Mono")c->setCurrentIndex(0);
                            if(auto c=dlg->findChild<QComboBox*>("ExportDuration"))c->setCurrentIndex(2);else notes<<"no ExportDuration";
                            if(auto b=dlg->findChild<QSpinBox*>("ExportFirst"))b->setValue(exportFrame);else notes<<"no ExportFirst";
                            if(auto b=dlg->findChild<QSpinBox*>("ExportLast"))b->setValue(exportFrame);else notes<<"no ExportLast";
                            if(auto b=dlg->findChild<QCheckBox*>("ExportAudio"))b->setChecked(false);else notes<<"no ExportAudio";
                            if(auto e=dlg->findChild<QLineEdit*>("ExportFilename"))e->setText(QDir::toNativeSeparators(exportPath));else notes<<"no ExportFilename";
                            boxes<<"watch filled Export Movie"+(notes.isEmpty()?QString():" ["+notes.join(",")+"]");
                            dlg->accept();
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
            report(QString("INFO start count=%1 fps=%2 shots=%3 soundClips=%4 effectsTracks=%5 head=%6 mode=%7 focal=%8 useWork=%9 hasWork=%10 levelLoaded=%11 fixture=%12 size=%13")
                   .arg(s.count).arg(s.fps).arg(shots).arg(sounds).arg(fxTracks).arg(s.frame).arg(origMode).arg(int(origFocal))
                   .arg(int(origUseWork)).arg(int(origHasWork)).arg(int(SessionMaps::levelLoaded))
                   .arg(QDir::toNativeSeparators(fixturePath)).arg(fixtureSize));
            phase=1;return true;
        }

        // Phase 1: (8) File menu captions, keys and order (createmenus_aa9f0.cpp:45-57).
        if(phase==1){
            QMenu *file=nullptr;
            for(auto a:menuBar()->actions())if(a->menu() && QString(a->text()).remove(QChar('&'))=="File"){file=a->menu();break;}
            if(!file){report("CHECK file_menu: FAIL no File menu");phase=2;return true;}
            const QList<QAction*> items=file->actions();
            struct Want{const char *name,*text;QKeySequence key;};
            const Want wants[]={
                {"NewDocument","New",QKeySequence(QKeySequence::New)},
                {"OpenDocument","Open...",QKeySequence(QKeySequence::Open)},
                {"SaveDocument","Save",QKeySequence(QKeySequence::Save)},
                {"SaveAsDocument","Save As...",QKeySequence()},
                {"LoadMap","Load Map",QKeySequence("Ctrl+L")},
                {"QuitApplication","Quit",QKeySequence(QKeySequence::Quit)}};
            QList<int> order;
            for(const auto &w:wants){
                QAction *a=nullptr;
                for(auto item:items)if(item->objectName()==QString::fromLatin1(w.name)){a=item;break;}
                const QString text=a?QString(a->text()).remove(QChar('&')):QString("<missing>");
                const QString key=a?a->shortcut().toString(QKeySequence::PortableText):QString();
                const bool ok=a && text==QString::fromLatin1(w.text) && a->shortcut()==w.key;
                report(QString("CHECK file_%1: %2 caption='%3' (expect '%4') key='%5' (expect '%6')")
                       .arg(QString::fromLatin1(w.name),verdict(ok),text,QString::fromLatin1(w.text),key,w.key.toString(QKeySequence::PortableText)));
                // fe8aa61f: Recent follows Open... (shared_menus.inl buildFile).
                if(QString::fromLatin1(w.name)=="SaveDocument"){
                    int recent=-1;
                    for(int i=0;i<items.size();++i)if(items[i]->menu() && QString(items[i]->text()).remove(QChar('&'))=="Recent"){recent=i;break;}
                    report(QString("CHECK file_Recent: %1 submenu 'Recent' at %2").arg(verdict(recent>=0)).arg(recent));
                    order<<recent;
                }
                order<<(a?int(items.indexOf(a)):-1);
            }
            bool ascending=true;
            for(int i=0;i<order.size();++i)if(order[i]<0 || (i && order[i]<=order[i-1]))ascending=false;
            QStringList idx;for(int i:order)idx<<QString::number(i);
            report(QString("CHECK file_order: %1 New<Open...<Recent<Save<Save As...<Load Map<Quit indices [%2] menu=[%3]")
                   .arg(verdict(ascending),idx.join(" "),visibleTexts(file,true).join(" | ")));
            phase=2;return true;
        }

        // Phase 2-4: (6) Graph Editor gear menu (Slot50_d4f50 block).
        if(phase==2){
            if(t->mode!=2)restoreMode(2);
            phase=3;return true;
        }
        if(phase==3){
            if(!waited(500,500,true))return true;
            auto button=qobject_cast<QToolButton*>(stripControls->gear);
            QMenu *gear=button?button->menu():nullptr;
            if(!gear || t->mode!=2){
                report(QString("CHECK graph_gear_top: FAIL gear=%1 mode=%2").arg(int(gear!=nullptr)).arg(t->mode));
                restoreMode(0);phase=10;return true;
            }
            emit gear->aboutToShow();
            const QStringList top=visibleTexts(gear,false);
            const QStringList want={"Show Outliner","-","Preview Edit Time","Paste Connect Mode","Paste Mode","-","Tool","Tangents","Options","-"};
            report(QString("CHECK graph_gear_top: %1 first=[%2] (expect [%3]) full=[%4]")
                   .arg(verdict(top.mid(0,want.size())==want),top.mid(0,want.size()).join(" | "),want.join(" | "),top.join(" | ")));
            auto top0=[&](const QString &title)->QAction*{
                for(auto a:gear->actions())if(a->isVisible() && !a->isSeparator() && QString(a->text().section(QChar(9),0,0)).remove(QChar('&'))==title)return a;
                return nullptr;
            };
            auto sub=[&](const QString &title)->QMenu*{auto a=top0(title);return a?a->menu():nullptr;};
            {
                QMenu *paste=sub("Paste Mode");
                const QStringList texts=visibleTexts(paste,true);
                QString checked;int checkedMode=-1;
                if(paste)for(auto a:paste->actions())if(a->isChecked()){checked=a->text();checkedMode=a->data().toInt();}
                const bool ok=texts==QStringList({"Overwrite","Insert","Merge"}) && checkedMode==t->pasteMode;
                report(QString("CHECK graph_gear_paste_mode: %1 [%2] (expect Overwrite | Insert | Merge per the Slot50_d4f50 comment) checked='%3' data=%4 pasteMode=%5")
                       .arg(verdict(ok),texts.join(" | "),checked).arg(checkedMode).arg(t->pasteMode));
            }
            {
                QMenu *tool=sub("Tool");
                QStringList base,keys;
                if(tool)for(auto a:tool->actions()){base<<a->text().section(QChar(9),0,0);keys<<a->text().section(QChar(9),1,1);}
                report(QString("CHECK graph_gear_tool: %1 [%2] keys [%3]").arg(verdict(base==QStringList({"Select","Drag","Pan","Scale","Zoom"})),base.join(" | "),keys.join(" | ")));
                QMenu *tangents=sub("Tangents");
                QStringList tan;
                if(tangents)for(auto a:tangents->actions())tan<<a->text().section(QChar(9),0,0);
                report(QString("CHECK graph_gear_tangents: %1 count=%2 [%3]")
                       .arg(verdict(tan.size()==8 && tan.value(0)=="Tangents Linear" && tan.value(7)=="Tangents Unweighted")).arg(tan.size()).arg(tan.join(" | ")));
                const QStringList options=visibleTexts(sub("Options"),true);
                report(QString("CHECK graph_gear_options: %1 [%2]")
                       .arg(verdict(options==QStringList({"Toggle Offset","Toggle Auto Frame","Toggle Curve Normalization"})),options.join(" | ")));
            }
            {
                auto outliner=top0("Show Outliner"),preview=top0("Preview Edit Time"),connectMode=top0("Paste Connect Mode");
                const bool ok=outliner && preview && connectMode && outliner->isChecked()==t->graphOutlinerShown() &&
                    preview->isChecked()==t->editPreview && connectMode->isChecked()==t->pasteConnect;
                report(QString("CHECK graph_gear_checks_live: %1 outliner=%2/%3 preview=%4/%5 pasteConnect=%6/%7").arg(verdict(ok))
                       .arg(outliner?int(outliner->isChecked()):-1).arg(int(t->graphOutlinerShown()))
                       .arg(preview?int(preview->isChecked()):-1).arg(int(t->editPreview))
                       .arg(connectMode?int(connectMode->isChecked()):-1).arg(int(t->pasteConnect)));
            }
            restoreMode(0);
            phase=4;return true;
        }
        if(phase==4){
            if(!waited(500,500,true))return true;
            auto button=qobject_cast<QToolButton*>(stripControls->gear);
            QMenu *gear=button?button->menu():nullptr;
            if(gear){
                emit gear->aboutToShow();
                const QStringList top=visibleTexts(gear,false);
                report(QString("CHECK graph_gear_hidden_in_clip_editor: %1 mode=%2 visible=[%3]")
                       .arg(verdict(t->mode==0 && !top.contains("Show Outliner") && !top.contains("Paste Mode"))).arg(t->mode).arg(top.join(" | ")));
            }
            phase=10;return true;
        }

        // Phase 10-15: (7) console registrations and output. Never runs
        // sfm_watchfile_add, a stylesheet command or a shell command.
        if(phase==10){
            if(!consoleService.submit || !consoleService.complete){report("CHECK console: SKIP no console service");phase=20;return true;}
            const QStringList names={"sfm_printElement","sfm_watchfile_remove","sfm_memory","sfm_reloadstylesheet","sfm_smallstylesheet","sfm_removestylesheet","ifm_ts_handle_size"};
            for(const auto &n:names){
                QStringList found;
                const QByteArray prefix=n.toLatin1();
                consoleService.complete(prefix.constData(),[](void *ctx,const char *name,const char *value,const char *help){
                    static_cast<QStringList*>(ctx)->append(QString::fromLatin1(name)+"|"+(value?QString::fromLatin1(value):QString("<command>"))+"|"+QString::fromLatin1(help?help:""));
                },&found);
                QString hit;
                for(const auto &f:found)if(f.section('|',0,0).compare(n,Qt::CaseInsensitive)==0)hit=f;
                const bool isVar=n=="ifm_ts_handle_size";
                const bool ok=!hit.isEmpty() && (isVar?hit.section('|',1,1)=="30":hit.section('|',1,1)=="<command>");
                report(QString("CHECK console_registered_%1: %2 entry='%3'%4").arg(n,verdict(ok),hit,isVar?QString(" (expect default 30)"):QString()));
            }
            rootGuid.clear();rootType.clear();
            try{
                dmx::Document doc(QFile::encodeName(fixturePath).constData());
                if(!doc.nodes.empty() && doc.nodes.front().guid.size()==16){
                    const auto &node=doc.nodes.front();
                    auto b=reinterpret_cast<const unsigned char*>(node.guid.data());
                    auto hx=[&](int i){return QString("%1").arg(int(b[i]),2,16,QChar('0'));};
                    // UuidToString layout: Data1..Data3 little-endian, Data4 bytes in order.
                    rootGuid=hx(3)+hx(2)+hx(1)+hx(0)+"-"+hx(5)+hx(4)+"-"+hx(7)+hx(6)+"-"+hx(8)+hx(9)+"-"+hx(10)+hx(11)+hx(12)+hx(13)+hx(14)+hx(15);
                    rootType=QString::fromLatin1(node.type.data(),int(node.type.size()));
                }
            }catch(const std::exception &e){report(QString("NOTE fixture root not read: %1").arg(utf(e.what())));}
            if(rootGuid.isEmpty()){report("CHECK console_printElement_root: FAIL no session root id");phase=12;sendCommand("sfm_watchfile_remove");return true;}
            report(QString("INFO session root %1 type %2").arg(rootGuid,rootType));
            sendCommand("sfm_printElement "+rootGuid);
            phase=11;return true;
        }
        if(phase==11){
            QString out;const bool got=commandOutput(out);
            if(!waited(300,8000,got))return true;
            const bool ok=got && out.contains("["+rootType+"] 0x") && out.contains("id:") && out.contains(rootGuid,Qt::CaseInsensitive);
            report(QString("CHECK console_printElement_root: %1 got=%2 output='%3'%4").arg(verdict(ok)).arg(int(got))
                   .arg(clean(out.left(400)),got?QString():" tail='"+consoleTail()+"'"));
            sendCommand("sfm_watchfile_remove");
            phase=12;return true;
        }
        if(phase==12){
            QString out;const bool got=commandOutput(out);
            if(!waited(300,8000,got))return true;
            report(QString("CHECK console_watchfile_remove_no_args_silent: %1 got=%2 output='%3'").arg(verdict(got && out.isEmpty())).arg(int(got)).arg(clean(out.left(300))));
            sendCommand("sfm_watchfile_remove probe306_a.txt probe306_b.txt");
            phase=13;return true;
        }
        if(phase==13){
            QString out;const bool got=commandOutput(out);
            if(!waited(300,8000,got))return true;
            report(QString("CHECK console_watchfile_remove_two_args_silent: %1 got=%2 output='%3'").arg(verdict(got && out.isEmpty())).arg(int(got)).arg(clean(out.left(300))));
            sendCommand("sfm_memory");
            phase=14;return true;
        }
        if(phase==14){
            QString out;const bool got=commandOutput(out);
            if(!waited(300,10000,got))return true;
            report(QString("CHECK console_sfm_memory_prints: %1 got=%2 chars=%3 head='%4'").arg(verdict(got && !out.isEmpty())).arg(int(got)).arg(out.size()).arg(clean(out.left(200))));
            sendCommand("ifm_ts_handle_size");
            phase=15;return true;
        }
        if(phase==15){
            QString out;const bool got=commandOutput(out);
            if(!waited(300,8000,got))return true;
            const QString want=QString(QChar(34))+"30"+QString(QChar(34));
            report(QString("CHECK console_ifm_ts_handle_size_default: %1 output='%2'").arg(verdict(got && out.contains(want))).arg(clean(out.left(300))));
            phase=20;return true;
        }

        // Phase 20-23: (10) the focal-plane gate. request306 holds the
        // previous pump's request; with Show Focal Plane on, refine stays off.
        if(phase==20){
            if(!request306){report("CHECK focal_plane_gate: SKIP no request pointer");phase=30;return true;}
            if(focalPlaneAction->isChecked())focalPlaneAction->setChecked(false);
            phase=21;return true;
        }
        if(phase==21){
            if(!waited(1500,1500,true))return true;
            refine0=request306->refine;revision0=s.revision;
            report(QString("INFO focal baseline (plane off) refine=%1 showingFocalPlane=%2/%3")
                   .arg(int(refine0)).arg(int(viewport->showingFocalPlane())).arg(int(secondary->showingFocalPlane())));
            focalPlaneAction->setChecked(true);
            phase=22;return true;
        }
        if(phase==22){
            if(!waited(1200,1200,true))return true;
            const bool showing=viewport->showingFocalPlane() || secondary->showingFocalPlane();
            const bool ok=showFocalPlane && showing && !request306->refine;
            report(QString("CHECK focal_plane_gate_refine_off: %1 showFocalPlane=%2 showing=%3 refine=%4 (expect 0; baseline %5) revision %6->%7")
                   .arg(verdict(ok)).arg(int(showFocalPlane)).arg(int(showing)).arg(int(request306->refine)).arg(int(refine0)).arg(revision0).arg(s.revision));
            focalPlaneAction->setChecked(origFocal);
            phase=23;return true;
        }
        if(phase==23){
            if(!waited(1500,1500,true))return true;
            const bool restored=showFocalPlane==origFocal && focalPlaneAction->isChecked()==origFocal;
            const bool refineBack=origFocal || !refine0 || request306->refine;
            report(QString("CHECK focal_plane_restored: %1 showFocalPlane=%2 (orig %3) refine=%4 (baseline %5)")
                   .arg(verdict(restored && refineBack)).arg(int(showFocalPlane)).arg(int(origFocal)).arg(int(request306->refine)).arg(int(refine0)));
            phase=30;return true;
        }

        // Phase 30-33: (5) the film clip menu offers one mute toggle, Mute for an
        // unmuted clip (clipMenu selects the clicked clip first); (3) a film clip double-click enters the shot.
        if(phase==30){
            if(t->mode)restoreMode(0);
            if(t->insideClip())t->leaveShot();
            int best=-1;
            for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane && (best<0 || s.clips[i].end-s.clips[i].begin>s.clips[best].end-s.clips[best].begin))best=i;
            if(best<0){report("CHECK clip_menu_film_mute_enabled: SKIP no film clip");phase=40;return true;}
            filmId=s.clips[best].id;
            t->setClipIds({});
            menus.clear();menuStates.clear();lastMenu=nullptr;
            pending=true;pendingClock.start();
            QTimer::singleShot(200,QCoreApplication::instance(),[w=QPointer<Editor>(this),film=filmId]{
                if(w && !w->openRequested){
                    int i=-1;
                    for(int k=0;k<s.clips.size();++k)if(s.clips[k].id==film)i=k;
                    const int before=int(menus.size());
                    if(i>=0)w->timeline->clipMenu(i,w->timeline->mapToGlobal(QPoint(w->timeline->width()/2,w->timeline->height()/2)));
                    if(menus.size()==before){menus<<QStringList{"<no popup>"};menuStates<<QMap<QString,int>();}
                }
                pending=false;
            });
            phase=31;return true;
        }
        if(phase==31){
            const auto st=menuStates.value(0);
            const bool ok=st.value("MuteClips",-1)==1 && st.value("UnmuteClips",-1)==-1;
            report(QString("CHECK clip_menu_film_mute_enabled: %1 MuteClips=%2 UnmuteClips=%3 (expect 1 -1; clipMenu selected the clicked unmuted clip) selection=%4 menu=[%5]")
                   .arg(verdict(ok)).arg(st.value("MuteClips",-1)).arg(st.value("UnmuteClips",-1)).arg(t->clipIds.size()).arg(menus.value(0).join(" | ")));
            t->setClipIds({});
            const int i=byId(filmId);
            if(i<0){report("CHECK film_double_click_enters_shot: FAIL film clip missing");phase=40;return true;}
            const Clip c=s.clips[i];
            const int pad=qMax(1,(c.end-c.begin)/10);
            setView(c.begin-pad,c.end+pad);
            const int px=t->x(c.begin+(c.end-c.begin)/2);
            const int y=rowY(i,px);
            if(y<0){report(QString("CHECK film_double_click_enters_shot: FAIL film clip not hittable at x=%1").arg(px));phase=40;return true;}
            left0=t->left;span0=t->span;frame0=s.frame;
            mouse(QEvent::MouseButtonDblClick,QPoint(px,y),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            mouse(QEvent::MouseButtonRelease,QPoint(px,y),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
            phase=32;return true;
        }
        if(phase==32){
            if(!waited(600,3000,t->insideClip()))return true;
            report(QString("CHECK film_double_click_enters_shot: %1 insideClip=%2 view [%3,+%4]->[%5,+%6] head %7->%8")
                   .arg(verdict(t->insideClip())).arg(int(t->insideClip())).arg(left0).arg(span0).arg(t->left).arg(t->span).arg(frame0).arg(s.frame));
            if(t->insideClip())t->leaveShot();
            phase=33;return true;
        }
        if(phase==33){
            if(!waited(400,400,true))return true;
            report(QString("CHECK film_leave_shot: %1 insideClip=%2").arg(verdict(!t->insideClip())).arg(int(t->insideClip())));
            seek(origFrame);
            phase=40;return true;
        }

        // Phase 40-42: an effects track whose shot has 16+ frames (add a
        // track group and an effects track if there is none).
        if(phase==40){
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it){
                int b=0,e=0;
                if(!fxRange(it.key(),b,e))continue;
                fxTrack=it->id;
                report(QString("INFO using existing effects track '%1' lane=%2 clips=%3 shot range [%4,%5)").arg(it->name).arg(it.key()).arg(it->elements.size()).arg(b).arg(e));
                break;
            }
            if(!fxTrack.isEmpty()){phase=44;return true;}
            int best=-1;
            for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane && (best<0 || s.clips[i].end-s.clips[i].begin>s.clips[best].end-s.clips[best].begin))best=i;
            if(best>=0)seek(s.clips[best].begin+(s.clips[best].end-s.clips[best].begin)/2);
            groups0=s.timelineGroups.keys();
            mark();answers.clear();boxes.clear();answerInput=true;
            editTrackStructure(TrackGroupEdit::AddGroup,{},0);
            phase=41;return true;
        }
        if(phase==41){
            if(!waited(800,10000,changed()))return true;
            answerInput=false;
            for(const auto &k:s.timelineGroups.keys())if(!groups0.contains(k)){newGroup=k;break;}
            createdGroup=!newGroup.isEmpty() && undoText().contains("Add Track Group");
            report("INFO add track group newGroup='"+newGroup+"' undo='"+undoText()+"' answers=["+answers.join(" ; ")+"] boxes=["+boxes.join(" ; ")+"]");
            if(newGroup.isEmpty()){report("CHECK fx_setup: FAIL no new track group appeared");phase=80;return true;}
            mark();answers.clear();answerInput=true;
            editTrackStructure(TrackGroupEdit::AddFX,newGroup,0);
            phase=42;return true;
        }
        if(phase==42){
            if(!waited(800,10000,changed()))return true;
            answerInput=false;
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)if(it->kind==2 && it->groupKey==newGroup){fxTrack=it->id;break;}
            createdTrack=!fxTrack.isEmpty() && undoText().contains("Insert Track");
            int b=0,e=0;
            const bool ok=!fxTrack.isEmpty() && fxRange(laneOf(fxTrack),b,e);
            report(QString("INFO add effects track '%1' range [%2,%3) undo='%4' answers=[%5] boxes=[%6]").arg(fxTrack).arg(b).arg(e).arg(undoText(),answers.join(" ; "),boxes.join(" ; ")));
            if(!ok){report("CHECK fx_setup: FAIL no effects track with a 16+ frame shot");phase=80;return true;}
            phase=44;return true;
        }

        // Phase 44-45: a track group with two or more tracks for (4); add a
        // second effects track to the effects track's group if none has.
        if(phase==44){
            muteKey.clear();
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)
                if(it.key()>0 && !it->id.isEmpty() && groupLanes(it->groupKey).size()>=2){muteKey=it->groupKey;break;}
            if(!muteKey.isEmpty()){
                report(QString("INFO group '%1' has %2 tracks for the Shift mute").arg(muteKey).arg(groupLanes(muteKey).size()));
                phase=46;return true;
            }
            const int lane=laneOf(fxTrack);
            muteKey=s.tracks.value(lane).groupKey;
            if(muteKey.isEmpty()){report("INFO effects track has no group key; the Shift mute check will skip");phase=46;return true;}
            mark();answers.clear();boxes.clear();answerInput=true;
            editTrackStructure(TrackGroupEdit::AddFX,muteKey,0);
            phase=45;return true;
        }
        if(phase==45){
            if(!waited(800,10000,changed()))return true;
            answerInput=false;
            createdTrack2=changed() && undoText().contains("Insert Track") && groupLanes(muteKey).size()>=2;
            report(QString("INFO second track in group '%1': tracks=%2 undo='%3' answers=[%4] boxes=[%5]")
                   .arg(muteKey).arg(groupLanes(muteKey).size()).arg(undoText(),answers.join(" ; "),boxes.join(" ; ")));
            phase=46;return true;
        }

        // Phase 46-47: one Viewport FX clip in one undo step.
        if(phase==46){
            const int lane=laneOf(fxTrack);
            if(!fxRange(lane,fxShotB,fxShotE)){report("CHECK fx_setup: FAIL effects track lost");phase=51;return true;}
            fxLen=qBound(2,(fxShotE-fxShotB)/6,200);fxFirst=fxShotB+fxLen;
            laneBefore=laneIds(lane);
            seek(fxFirst+fxLen);
            mark();boxes.clear();
            const QString err=createFx(lane);
            if(!err.isEmpty()){report("CHECK fx_setup: FAIL create '"+err+"'");phase=51;return true;}
            phase=47;return true;
        }
        if(phase==47){
            if(!waited(800,15000,changed()))return true;
            const int lane=laneOf(fxTrack);
            fxMade=undoText().contains("Probe306 Create FX Clip");
            fxId.clear();
            for(const auto &id:laneIds(lane))if(!laneBefore.contains(id))fxId=id;
            report(QString("CHECK fx_setup: %1 lane=%2 clip=%3 frames %4+%5 undo='%6' boxes=[%7]")
                   .arg(verdict(fxMade && !fxId.isEmpty())).arg(lane).arg(fxId).arg(fxFirst).arg(2*fxLen).arg(undoText(),boxes.join(" ; ")));
            if(!fxMade || fxId.isEmpty()){phase=51;return true;}
            phase=48;return true;
        }

        // Phase 48-50: (3) an FX clip double-click does nothing; (5) the FX
        // clip menu offers one mute toggle.
        if(phase==48){
            if(t->mode)restoreMode(0);
            if(t->insideClip())t->leaveShot();
            t->setClipIds({});
            const int lane=laneOf(fxTrack);
            QPoint pt;QRect rect;
            const QString err=locateAux(lane,auxIndexOf(lane,fxId),pt,rect);
            if(!err.isEmpty()){report("CHECK fx_double_click_does_nothing: FAIL "+err);report("CHECK clip_menu_fx_mute_enabled: FAIL "+err);phase=51;return true;}
            left0=t->left;span0=t->span;frame0=s.frame;
            mark();
            mouse(QEvent::MouseButtonDblClick,pt,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            mouse(QEvent::MouseButtonRelease,pt,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
            phase=49;return true;
        }
        if(phase==49){
            if(!waited(600,600,true))return true;
            const bool ok=t->left==left0 && t->span==span0 && s.frame==frame0 && !t->insideClip() && undoText()==oldUndo && s.film==oldFilm;
            report(QString("CHECK fx_double_click_does_nothing: %1 view [%2,+%3]->[%4,+%5] head %6->%7 insideClip=%8 undo='%9'")
                   .arg(verdict(ok)).arg(left0).arg(span0).arg(t->left).arg(t->span).arg(frame0).arg(s.frame).arg(int(t->insideClip())).arg(undoText()));
            const int lane=laneOf(fxTrack);
            QPoint pt;QRect rect;
            const QString err=locateAux(lane,auxIndexOf(lane,fxId),pt,rect);
            if(!err.isEmpty()){report("CHECK clip_menu_fx_mute_enabled: FAIL "+err);phase=51;return true;}
            t->setClipIds({});
            menus.clear();menuStates.clear();lastMenu=nullptr;
            pending=true;pendingClock.start();
            QTimer::singleShot(200,QCoreApplication::instance(),[w=QPointer<Editor>(this),pt]{
                if(w && !w->openRequested){
                    const int before=int(menus.size());
                    QMouseEvent ev(QEvent::MouseButtonPress,QPointF(pt),QPointF(w->timeline->mapToGlobal(pt)),Qt::RightButton,Qt::RightButton,Qt::NoModifier);
                    QCoreApplication::sendEvent(w->timeline,&ev);
                    QMouseEvent up(QEvent::MouseButtonRelease,QPointF(pt),QPointF(w->timeline->mapToGlobal(pt)),Qt::RightButton,Qt::NoButton,Qt::NoModifier);
                    QCoreApplication::sendEvent(w->timeline,&up);
                    if(menus.size()==before){menus<<QStringList{"<no popup>"};menuStates<<QMap<QString,int>();}
                }
                pending=false;
            });
            phase=50;return true;
        }
        if(phase==50){
            const auto st=menuStates.value(0);
            const bool ok=st.value("MuteClips",-1)==1 && st.value("UnmuteClips",-1)==-1;
            report(QString("CHECK clip_menu_fx_mute_enabled: %1 MuteClips=%2 UnmuteClips=%3 (expect 1 -1) selection=%4 menu=[%5]")
                   .arg(verdict(ok)).arg(st.value("MuteClips",-1)).arg(st.value("UnmuteClips",-1)).arg(t->clipIds.size()).arg(menus.value(0).join(" | ")));
            t->setClipIds({});
            phase=51;return true;
        }

        // Phase 51-53: (4) Shift+click on a track mute box mutes the whole
        // group in one undo step; one undo restores every track.
        if(phase==51){
            if(t->mode)restoreMode(0);
            if(t->insideClip())t->leaveShot();
            const QList<int> lanes=groupLanes(muteKey);
            if(lanes.size()<2){report(QString("CHECK track_shift_mute_group: SKIP no track group with two tracks (key '%1', %2 tracks)").arg(muteKey).arg(lanes.size()));phase=80;return true;}
            mutedLane=lanes.first();
            mute0.clear();
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)if(it.key()>0)mute0[it.key()]=trackMix(it.key()).muted;
            QPoint pt;
            if(!headerPoint(mutedLane,pt)){report(QString("CHECK track_shift_mute_group: FAIL lane %1 header not on screen").arg(mutedLane));phase=80;return true;}
            index0=history.index();
            mark();
            muteRestored=false;
            mouse(QEvent::MouseButtonPress,pt,Qt::LeftButton,Qt::LeftButton,Qt::ShiftModifier);
            mouse(QEvent::MouseButtonRelease,pt,Qt::LeftButton,Qt::NoButton,Qt::ShiftModifier);
            report(QString("INFO Shift+click mute box lane=%1 at %2,%3 group '%4' lanes=%5").arg(mutedLane).arg(pt.x()).arg(pt.y()).arg(muteKey).arg(lanes.size()));
            phase=52;return true;
        }
        if(phase==52){
            if(!waited(400,3000,history.index()!=index0))return true;
            const QList<int> lanes=groupLanes(muteKey);
            const bool want=!mute0.value(mutedLane);
            bool groupOk=true,othersOk=true;
            QStringList text;
            for(auto it=mute0.cbegin();it!=mute0.cend();++it){
                const bool now=trackMix(it.key()).muted;
                const bool inGroup=lanes.contains(it.key());
                text<<QString("%1%2:%3->%4").arg(inGroup?QString("*"):QString()).arg(it.key()).arg(int(it.value())).arg(int(now));
                if(inGroup)groupOk=groupOk && now==want;else othersOk=othersOk && now==it.value();
            }
            const int steps=history.index()-index0;
            const QString label=undoText();
            const bool ok=groupOk && othersOk && steps==1 && label.contains(want?QString("Mute Track"):QString("Unmute Track"));
            report(QString("CHECK track_shift_mute_group: %1 group->%2 groupOk=%3 othersOk=%4 steps=%5 (expect 1) undo='%6' lanes=[%7]")
                   .arg(verdict(ok)).arg(int(want)).arg(int(groupOk)).arg(int(othersOk)).arg(steps).arg(label,text.join(" ")));
            if(steps>=1){undoEdit();phase=53;return true;}
            muteRestored=true;
            phase=80;return true;
        }
        if(phase==53){
            if(!waited(400,3000,history.index()==index0))return true;
            bool ok=true;
            for(auto it=mute0.cbegin();it!=mute0.cend();++it)ok=ok && trackMix(it.key()).muted==it.value();
            muteRestored=ok;
            report(QString("CHECK track_shift_mute_one_undo_restores: %1 index %2 (expect %3) undo now='%4'").arg(verdict(ok && history.index()==index0)).arg(history.index()).arg(index0).arg(undoText()));
            phase=80;return true;
        }

        // Phase 80-81: undo what this probe created, newest first, only
        // while the top undo entry is that probe step.
        if(phase==80){
            struct Step{bool *flag;const char *label;};
            const Step steps[]={{&fxMade,"Probe306 Create FX Clip"},{&createdTrack2,"Insert Track"},{&createdTrack,"Insert Track"},{&createdGroup,"Add Track Group"}};
            for(const auto &k:steps){
                if(!*k.flag)continue;
                const QString u=undoText();
                if(!u.contains(QString::fromLatin1(k.label))){
                    report(QString("CHECK cleanup_%1: FAIL top undo '%2' is not this probe's step; stopping cleanup").arg(QString::fromLatin1(k.label).replace(QChar(' '),QChar('_')),u));
                    phase=59;return true;
                }
                report("INFO cleanup undo '"+u+"'");
                cleanupFlag=k.flag;cleanupLabel=QString::fromLatin1(k.label);
                mark();undoEdit();
                phase=81;return true;
            }
            phase=59;return true;
        }
        if(phase==81){
            if(!waited(800,15000,changed()))return true;
            if(!changed()){
                report(QString("CHECK cleanup_%1: FAIL undo of '%2' changed nothing within 15 s (undo now='%3'); stopping cleanup")
                       .arg(QString(cleanupLabel).replace(QChar(' '),QChar('_')),cleanupLabel,undoText()));
                cleanupFlag=nullptr;
                phase=59;return true;
            }
            if(cleanupFlag)*cleanupFlag=false;
            cleanupFlag=nullptr;
            phase=80;return true;
        }

        // Phase 60-62: (1) New Light through the ASE Add menu: intensity 500
        // and the shipped s_LightControls slider ranges; then undo.
        // Phase 59 seeks on its own: createLightAtSceneCamera refuses while
        // s.frame!=shown, and the hook only reenters once the head is drawn.
        if(phase==59){
            if(t->mode)restoreMode(0);
            if(t->insideClip())t->leaveShot();
            seek(origFrame);
            phase=60;return true;
        }
        if(phase==60){
            QAction *add=nullptr;
            if(aseCreateMenu)for(auto a:aseCreateMenu->actions())if(a->text()=="Create Animation Set for New Light")add=a;
            lightKeys0=lights.keys();
            mark();boxes.clear();
            if(add)add->trigger();else createLightAtSceneCamera();
            report(QString("INFO new light via %1").arg(add?QString("ASE Add > Create Animation Set for New Light"):QString("createLightAtSceneCamera()")));
            phase=61;return true;
        }
        if(phase==61){
            QString id;
            for(const auto &k:lights.keys())if(!lightKeys0.contains(k))id=k;
            if(!waited(600,8000,!id.isEmpty()))return true;
            {
                // The table itself (light_parameters.h lightParams, ifm.dll 0x10eff740).
                const auto &a=lightParams[0],&r=lightParams[4],&q=lightParams[11],&m=lightParams[8];
                const bool ok=a.low==0 && a.high==1000 && a.neutral==500 && r.low==0 && r.high==50 &&
                    q.low==0 && q.high==3000 && q.neutral==1500 && m.low==60 && m.high==3000 &&
                    lightConstructed(0)==500 && lightConstructed(9)==0 && lightConstructed(11)==1500;
                report(QString("CHECK light_table_shipped: %1 intensity %2..%3/%4 radius %5..%6 quadratic %7..%8/%9 maxDistance %10..%11")
                       .arg(verdict(ok)).arg(a.low).arg(a.high).arg(a.neutral).arg(r.low).arg(r.high).arg(q.low).arg(q.high).arg(q.neutral).arg(m.low).arg(m.high));
            }
            if(id.isEmpty()){report(QString("CHECK light_new_intensity_500: FAIL no light was added undo='%1' boxes=[%2] status='%3'").arg(undoText(),boxes.join(" ; "),statusBar()->currentMessage()));phase=63;return true;}
            newLight=id;lightMade=true;
            const SceneLight l=lights.value(id);
            const int age=l.tableAge();
            float v=0;
            const auto p0=lightParam(l.state,0,v,age);
            const auto p4=lightParam(l.state,4,v,age);
            const auto p8=lightParam(l.state,8,v,age);
            const auto p11=lightParam(l.state,11,v,age);
            const QString u=undoText();
            report(QString("CHECK light_new_intensity_500: %1 '%2' intensity=%3 (expect 500) added=%4 tableAge=%5 (expect current %6) legacyRanges=%7 undo='%8'")
                   .arg(verdict(l.state.intensity==500 && l.added && age==LightTableCurrent && !l.legacyRanges && u.contains("Add")))
                   .arg(l.name).arg(l.state.intensity).arg(int(l.added)).arg(age).arg(int(LightTableCurrent)).arg(int(l.legacyRanges)).arg(u));
            const bool ranges=p0.low==0 && p0.high==1000 && p0.neutral==500 && p4.low==0 && p4.high==50 &&
                p11.low==0 && p11.high==3000 && p11.neutral==1500 && p8.low==60 && p8.high==3000;
            report(QString("CHECK light_new_slider_ranges: %1 intensity %2..%3/%4 radius %5..%6 quadratic %7..%8/%9 maxDistance %10..%11 (distance %12)")
                   .arg(verdict(ranges)).arg(p0.low).arg(p0.high).arg(p0.neutral).arg(p4.low).arg(p4.high).arg(p11.low).arg(p11.high).arg(p11.neutral)
                   .arg(p8.low).arg(p8.high).arg(l.state.distance));
            if(u!=oldUndo && u.contains("Add")){mark();undoEdit();phase=62;return true;}
            report("CHECK light_new_undo: SKIP no light step on top of the undo stack");
            phase=63;return true;
        }
        if(phase==62){
            if(!waited(400,8000,!lights.contains(newLight)))return true;
            lightMade=lights.contains(newLight);
            report(QString("CHECK light_new_undo: %1 light %2 undo now='%3'").arg(verdict(!lightMade),lightMade?QString("still present"):QString("gone"),undoText()));
            phase=63;return true;
        }
        if(phase==63){
            if(filter && filter->text()!=origFilter)filter->setText(origFilter);
            phase=64;return true;
        }

        // Phase 64-66: (2) New Camera with the viewport on the Work Camera:
        // the camera takes the work pose and FOV, focus 72; then undo.
        if(phase==64){
            const QString shot=s.uid(s.shotId);
            auto group=cameraGroups.constFind(shot);
            if(group==cameraGroups.constEnd() || group->selected.isEmpty() || !viewport->available()){
                report("CHECK camera_from_work_created: SKIP no shot camera");phase=70;return true;
            }
            cameraKeys0=group->cameras.keys();selected0=group->selected;
            if(!viewport->useWork)viewport->toggleCamera();
            if(!viewport->useWork || !hasWork){report("CHECK camera_from_work_created: FAIL could not switch to the Work Camera");phase=67;return true;}
            // A work pose distinct from the scene camera and a focus the new
            // camera must not copy.
            CameraPose p=workPose;
            p.x+=24;p.y-=16;p.z+=8;p.pitch=10;p.roll=0;
            p.yaw=float(std::fmod(double(p.yaw)+20.0+540.0,360.0)-180.0);
            p.fov=p.fov+10<=100?p.fov+10:p.fov-10;
            p.focus=300;
            workPose=p;expectPose=p;++s.revision;
            report(QString("INFO work pose %1 scene pose %2").arg(poseText(p),poseText(sceneCameraPose())));
            mark();boxes.clear();
            if(timeline->createCameraAtHead)timeline->createCameraAtHead();
            phase=65;return true;
        }
        if(phase==65){
            const QString shot=s.uid(s.shotId);
            const auto group=cameraGroups.value(shot);
            newCamera.clear();
            for(const auto &k:group.cameras.keys())if(!cameraKeys0.contains(k))newCamera=k;
            const CameraPose now=sceneCameraPose();
            // (not "near": windows.h defines it as an empty macro)
            auto closeTo=[](float a,float b){return std::fabs(double(a)-double(b))<=0.05+1e-4*std::fabs(double(b));};
            const bool poseOk=closeTo(now.x,expectPose.x) && closeTo(now.y,expectPose.y) && closeTo(now.z,expectPose.z) &&
                angleDiff(now.pitch,expectPose.pitch)<=0.05 && angleDiff(now.yaw,expectPose.yaw)<=0.05 &&
                angleDiff(now.roll,expectPose.roll)<=0.05 && closeTo(now.fov,expectPose.fov);
            if(!waited(1500,8000,!newCamera.isEmpty() && poseOk))return true;
            cameraMade=!newCamera.isEmpty();
            const QString u=undoText();
            report(QString("CHECK camera_from_work_created: %1 camera=%2 selected=%3 undo='%4' (expect Create New Camera) useWork=%5 (expect 0) boxes=[%6]")
                   .arg(verdict(cameraMade && group.selected==newCamera && u.contains("Create New Camera") && !viewport->useWork))
                   .arg(cameraMade?group.cameras.value(newCamera).name:QString("<none>")).arg(int(group.selected==newCamera))
                   .arg(u).arg(int(viewport->useWork)).arg(boxes.join(" ; ")));
            report(QString("CHECK camera_from_work_pose: %1 scene %2 expect %3").arg(verdict(cameraMade && poseOk),poseText(now),poseText(expectPose)));
            const float focus=cameraMade?group.cameras.value(newCamera).pose.focus:0;
            report(QString("CHECK camera_from_work_focus_72: %1 stored focus=%2 (work focus was %3) scene focus=%4")
                   .arg(verdict(cameraMade && focus==72)).arg(focus).arg(expectPose.focus).arg(now.focus));
            if(cameraMade && u!=oldUndo && u.contains("Create New Camera")){mark();undoEdit();phase=66;return true;}
            phase=67;return true;
        }
        if(phase==66){
            const QString shot=s.uid(s.shotId);
            if(!waited(400,8000,!cameraGroups.value(shot).cameras.contains(newCamera)))return true;
            const auto group=cameraGroups.value(shot);
            cameraMade=group.cameras.contains(newCamera);
            report(QString("CHECK camera_from_work_undo: %1 camera %2 selected restored=%3 undo now='%4'")
                   .arg(verdict(!cameraMade && group.selected==selected0),cameraMade?QString("still present"):QString("gone"))
                   .arg(int(group.selected==selected0)).arg(undoText()));
            phase=67;return true;
        }
        if(phase==67){
            if(viewport->useWork!=origUseWork)viewport->toggleCamera();
            if(!origLight.isEmpty() && viewport->lightId!=origLight)viewport->lookThrough(origLight);
            workPose=origWorkPose;hasWork=origHasWork;++s.revision;
            phase=70;return true;
        }

        // Phase 70-72: (9) Export Movie as a one-frame TGA sequence into a
        // folder that does not exist yet: OnExport creates it.
        if(phase==70){
            if(!SessionMaps::levelLoaded){report("CHECK export_missing_folder_created: SKIP no map loaded, beginMovie refuses to render");phase=90;return true;}
            readExportSizes();
            dims0[0]=exportDimensions[0];dims0[1]=exportDimensions[1];dpi0=posterResolution;layout0=exportLayout;
            vtarget0=exportVideoTarget;atarget0=exportAudioTarget;codec0=exportMovieCodec;codecId0=exportCodecId;fileBase0=exportFileBase;
            duration0=exportDuration;units0=exportTimeUnits;custom0=customSeconds;rangeChosen0=exportRangeChosen;customChosen0=customRangeChosen;
            writeDepth0=exportWriteDepth;chosen0[0]=exportChosen[0];chosen0[1]=exportChosen[1];decals0=exportClearDecals;
            commandsChosen0=renderCommandsChosen;commands0[0]=renderCommands[0];commands0[1]=renderCommands[1];
            exportSnap=true;
            const QString base=QFileInfo(fixturePath).absolutePath()+"/probe306";
            QDir(base).removeRecursively();
            exportDir=base+"/new/deep";
            exportPath=exportDir+"/probe306.tga";
            exportFrame=qBound(0,origFrame,qMax(0,s.count-1));
            exportTarget=ImageSequence(exportPath,false,0).name(exportFrame);
            report(QString("INFO export frame %1 into missing folder %2 (exists=%3) target %4")
                   .arg(exportFrame).arg(QDir::toNativeSeparators(exportDir)).arg(int(QFileInfo::exists(exportDir))).arg(QFileInfo(exportTarget).fileName()));
            mark();boxes.clear();fillExport=true;
            pending=true;pendingClock.start();
            QTimer::singleShot(200,QCoreApplication::instance(),[w=QPointer<Editor>(this)]{
                if(w && !w->openRequested)w->movieExportDialog();
                pending=false;
            });
            phase=71;return true;
        }
        if(phase==71){
            const bool busy=movie || QApplication::activeModalWidget();
            if(!waited(800,30000,!busy && QFileInfo::exists(exportTarget)))return true;
            if(movie){report("NOTE export still running after 30 s, forcing finish");finishMovie(QString("probe306 timeout"));}
            fillExport=false;
            int type=-1,w=0,h=0;
            QFile f(exportTarget);
            if(f.open(QIODevice::ReadOnly)){
                const QByteArray head=f.read(18);
                if(head.size()==18){type=uchar(head[2]);w=uchar(head[12])|(uchar(head[13])<<8);h=uchar(head[14])|(uchar(head[15])<<8);}
            }
            const bool dirOk=QFileInfo(exportDir).isDir();
            const bool fileOk=(type==2 || type==10) && w>0 && h>0;
            report(QString("CHECK export_missing_folder_created: %1 folder exists=%2").arg(verdict(dirOk)).arg(int(dirOk)));
            report(QString("CHECK export_tga_frame_written: %1 %2 type=%3 %4x%5 files=[%6] boxes=[%7] undo='%8' (before '%9')")
                   .arg(verdict(fileOk),QFileInfo(exportTarget).fileName()).arg(type).arg(w).arg(h)
                   .arg(QDir(exportDir).entryList(QDir::Files).join(","),boxes.join(" ; "),undoText(),oldUndo));
            phase=72;return true;
        }
        if(phase==72){
            if(exportSnap){
                exportDimensions[0]=dims0[0];exportDimensions[1]=dims0[1];posterResolution=dpi0;exportLayout=layout0;
                exportVideoTarget=vtarget0;exportAudioTarget=atarget0;exportMovieCodec=codec0;exportCodecId=codecId0;exportFileBase=fileBase0;
                exportDuration=duration0;exportTimeUnits=units0;customSeconds=custom0;exportRangeChosen=rangeChosen0;customRangeChosen=customChosen0;
                exportWriteDepth=writeDepth0;exportChosen[0]=chosen0[0];exportChosen[1]=chosen0[1];exportClearDecals=decals0;
                renderCommandsChosen=commandsChosen0;renderCommands[0]=commands0[0];renderCommands[1]=commands0[1];
                pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
            }
            phase=90;return true;
        }

        // Phase 90: restore view, head, selection, mode and settings; nothing saved.
        if(phase==90){
            finished=true;
            pause();
            fillExport=false;answerInput=false;
            if(focalPlaneAction->isChecked()!=origFocal)focalPlaneAction->setChecked(origFocal);
            if(t->insideClip())t->leaveShot();
            if(t->mode!=origMode)restoreMode(origMode);
            if(t->graphOutlinerShown()!=origOutliner)t->setGraphOutlinerShown(origOutliner);
            if(filter && filter->text()!=origFilter)filter->setText(origFilter);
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
            const int lane=laneOf(fxTrack);
            const bool fxGone=fxId.isEmpty() || lane<0 || auxIndexOf(lane,fxId)<0;
            const bool groupGone=newGroup.isEmpty() || !s.timelineGroups.contains(newGroup);
            report(QString("CHECK edits_undone: %1 fx clip gone=%2 tracks %3 group gone=%4 light gone=%5 camera gone=%6 mute restored=%7 undo now='%8'")
                   .arg(verdict(fxGone && groupGone && !fxMade && !createdTrack && !createdTrack2 && !createdGroup && !lightMade && !cameraMade && muteRestored))
                   .arg(int(fxGone)).arg(createdTrack || createdTrack2?QString("still present"):QString("ok")).arg(int(groupGone))
                   .arg(int(!lightMade)).arg(int(!cameraMade)).arg(int(muteRestored)).arg(undoText()));
            const bool poseSame=!memcmp(&workPose,&origWorkPose,sizeof workPose);
            report(QString("CHECK settings_restored: %1 focal=%2/%3 mode=%4/%5 head=%6/%7 useWork=%8/%9 light='%10'/'%11' hasWork=%12/%13 workPose=%14 outliner=%15/%16 filter=%17")
                   .arg(verdict(showFocalPlane==origFocal && t->mode==origMode && s.frame==origFrame && viewport->useWork==origUseWork &&
                                viewport->lightId==origLight && hasWork==origHasWork && poseSame && t->graphOutlinerShown()==origOutliner &&
                                (!filter || filter->text()==origFilter)))
                   .arg(int(showFocalPlane)).arg(int(origFocal)).arg(t->mode).arg(origMode).arg(s.frame).arg(origFrame)
                   .arg(int(viewport->useWork)).arg(int(origUseWork)).arg(viewport->lightId,origLight).arg(int(hasWork)).arg(int(origHasWork))
                   .arg(poseSame?QString("same"):QString("differs")).arg(int(t->graphOutlinerShown())).arg(int(origOutliner))
                   .arg(!filter || filter->text()==origFilter?QString("same"):QString("differs")));
            const QFileInfo f(fixturePath);
            const qint64 size=f.exists()?f.size():-1,mtime=f.exists()?f.lastModified().toMSecsSinceEpoch():-1;
            report(QString("CHECK fixture_untouched: %1 size %2->%3 mtime %4->%5").arg(verdict(size==fixtureSize && mtime==fixtureTime)).arg(fixtureSize).arg(size).arg(fixtureTime).arg(mtime));
            if(watch)watch->stop();
            if(auto m=QApplication::activePopupWidget())m->close();
            if(auto dlg=qobject_cast<QDialog*>(QApplication::activeModalWidget()))dlg->reject();
            report(QString("CHECK no_modal_left: %1 boxes=[%2]").arg(verdict(!QApplication::activeModalWidget() && !QApplication::activePopupWidget()),boxes.join(" ; ")));
            report("DONE");
            return false;
        }
        phase=90;return true;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round306.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host306.lib').replace('qt_shell.obj','round306.obj').replace('sfm_widgets.dll','round306.dll').replace('sfm_widgets.map','round306.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round306.cpp > round306-build.log 2>&1 && link @round306.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round306.dll',dest)
  return True
 stage.modules=probe
 out=d/('round306-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST306']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH306']=width
 os.environ['PY306']=sys.executable
 fixture=Path(os.getenv('FRAME306',str(d/'round222-1797390542653996500/history.dmx')))
 os.environ['FRAME306']=str(fixture)
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','240']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round306.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
