import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage297=0;
    static QString id297;
    static int depth297=0;
    auto path297=qEnvironmentVariable("SFM_TEST297");
    if(!path297.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path297+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe297(stage297,report))return false;
        ++stage297;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8').replace('#include <cmath>','#include <cmath>\n#include <thread>',1)
 shutil.copyfile("ifm_host.lib","host297.lib")
 assert src.count('    window->tick();')==1
 Path('round297.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe297(int stage,std::function<void(QString)> report){
        // Round 297: live check of the round 296 runtime FX clip rendering
        // (x64_runtime overlays.cpp colorCorrect / hslGrain / viewportFx through
        // compositeOverlayStack, capture.inl NeedsMovieComposite via
        // MovieFxClipRendered) and the Select Effect labels (overlay_track.inl).
        // Each FX clip is created at the head on an effects track, one frame is
        // exported and compared with a baseline export of the same frame, then
        // the clip creation is undone. Everything stays in the disposable fixture.
        struct FxCase{QString name;QByteArray type;QVector<QPair<QByteArray,float>> values;bool needLookup=false,useLookup=false,identity=false;QString pick;};
        static int phase=0,caseIndex=0,frame0=-1,count0=-1,smokeBefore=0;
        static QVector<FxCase> cases;
        static QString sub,livePath,liveTarget,lutRel,fxTrack,newGroup,oldUndo,madeInfo;
        static QStringList ids0,groups0;
        static QByteArray basePixels;
        static double noise=0;
        static bool createdGroup=false,createdTrack=false,madeOk=false;
        static bool snap=false,chosen0=false,chosen1=false,depth0=false;
        static QSize dim0,dim1;
        static int dpi0=300,layout0=0,target0=6;
        static void *oldFilm=nullptr;
        static QElapsedTimer clock,waitClock,settle;
        // Owned by qApp, not this Editor: every structural edit or undo reloads
        // the session and QtStart deletes the Editor (releaseSessionViews), which
        // used to delete a this-parented watcher and leave this pointer dangling.
        static QPointer<QTimer> watch;
        static int watchTicks=0;
        static void *window0=nullptr;
        // Shared with the modal watcher: answers for the next input dialog and
        // the Select Effect row to pick, plus what the watcher saw.
        static QStringList boxes,answers,pickerLabels,smokeLabels;
        static bool answerInput=false;
        static QString pickLabel;
        const int W=128,H=72;
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto oneLine=[](QString t){return t.replace(QChar(10),QString(" | "));};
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
        // Lane numbers are reassigned on reload: resolve the effects track by id.
        auto laneOf=[&](const QString &id)->int{
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)if(it->kind==2 && it->id==id)return it.key();
            return -1;
        };
        auto fxCount=[&]{int n=0;for(const auto &t:s.tracks)if(t.kind==2)n+=t.elements.size();return n;};
        auto laneIds=[&](int lane){
            QStringList out;
            auto t=s.tracks.constFind(lane);
            if(t!=s.tracks.cend())for(const auto &c:t->elements)out<<c.id;
            return out;
        };
        // 24 or 32 bit uncompressed TGA to packed 3-byte pixels.
        auto readTga=[](const QString &p,QByteArray &px,int &w,int &h)->QString{
            QFile f(p);
            if(!f.open(QIODevice::ReadOnly))return "missing "+QFileInfo(p).fileName();
            const QByteArray b=f.readAll();
            if(b.size()<18)return QString("short file %1 bytes").arg(b.size());
            const int id=uchar(b.at(0)),type=uchar(b.at(2)),bpp=uchar(b.at(16));
            w=uchar(b.at(12))|(uchar(b.at(13))<<8);h=uchar(b.at(14))|(uchar(b.at(15))<<8);
            if(type!=2 || (bpp!=24 && bpp!=32))return QString("unsupported tga type=%1 bpp=%2").arg(type).arg(bpp);
            const int step=bpp/8,n=w*h;
            if(n<=0 || b.size()<18+id+n*step)return QString("truncated tga %1x%2 size=%3").arg(w).arg(h).arg(b.size());
            px.resize(n*3);
            for(int i=0;i<n;++i)for(int k=0;k<3;++k)px[i*3+k]=b.at(18+id+i*step+k);
            return {};
        };
        auto meanDiff=[](const QByteArray &a,const QByteArray &b)->double{
            if(a.isEmpty() || a.size()!=b.size())return -1;
            qint64 sum=0;
            for(int i=0;i<a.size();++i)sum+=qAbs(int(uchar(a.at(i)))-int(uchar(b.at(i))));
            return double(sum)/a.size();
        };
        // CreateClipOfType path of insertTimelineClip (overlay_track.inl) with
        // the type chosen and its effect fields set, so no Select Effect dialog.
        auto createFx=[&](int lane,int frame,const QByteArray &fxType,const QVector<QPair<QByteArray,float>> &values,const QByteArray &filename)->QString{
            using namespace SessionFile;
            if(movie || openRequested || frame<0 || frame>=s.count)return QString("busy or frame %1 outside [0,%2)").arg(frame).arg(s.count);
            const auto track=s.tracks.constFind(lane);
            if(track==s.tracks.cend() || track->kind!=2)return QString("lane %1 is not an effects track").arg(lane);
            const auto &binding=track->binding.base;
            if(!binding.film || !binding.tick)return QString("effects track has no film binding");
            if(auto shot=soundOwner(binding))
                if(frame<shot->begin || frame>=shot->end)return QString("frame %1 outside the track's shot [%2,%3)").arg(frame).arg(shot->begin).arg(shot->end);
            const QString trackId=track->id,groupId=track->groupKey;
            const QString ownerId=timeline->groupInfo(groupId).parent;
            const int start=binding.tick(binding.film,qRound(frame*10000./s.fps));
            constexpr int duration=10000;
            pause();
            QString error;
            QApplication::setOverrideCursor(Qt::WaitCursor);
            try{
                ClipHistory::Change step;
                step.label=tr("Create %1 Clip").arg(QString::fromLatin1(fxType));
                step.from.frame=s.frame;
                step.from.trackFocus=step.to.trackFocus=trackId;
                step.from.selectedClips=timeline->clipIds;
                if(!step.from.selectedClips.isEmpty())step.from.selection=step.from.selectedClips.last();
                if(cleanProject())step.from.generation=ClipHistory::journal.generation;
                QByteArray before;
                QMap<int,int> copies;
                error=renderBase(before,nullptr,copies);
                if(error.isEmpty()){
                    if(start>INT_MAX-duration)throw std::runtime_error("The effect clip exceeds the session time limit.");
                    dmx::Document src(dmx::Bytes(before.begin(),before.end()));
                    const int owner=Transfer::find(src,ownerId);
                    const int group=Transfer::find(src,groupId);
                    const int laneId=Transfer::find(src,trackId);
                    if(owner<0 || group<0 || laneId<0 || src[owner].type!="DmeFilmClip" ||
                       src[group].type!="DmeTrackGroup" || src[laneId].type!="DmeTrack" || src.num(laneId,"clipType",0)!=2)
                        throw std::runtime_error("Could not find the effects track.");
                    DmxWriter out;
                    out.import(src,before);
                    const auto guid=QUuid::createUuid().toRfc4122();
                    const int clip=out.add(fxType,tr("New Clip").toUtf8(),guid);
                    const int time=out.add("DmeTimeFrame","unnamed");
                    out.set(time,"start",7,word(start));
                    out.set(time,"duration",7,word(duration));
                    out.set(time,"offset",7,word(0));
                    out.set(time,"scale",3,real(1));
                    out.set(clip,"timeFrame",1,word(time));
                    out.set(clip,"mute",4,flag(false));
                    out.set(clip,"trackGroups",15,refs({}));
                    out.set(clip,"displayScale",3,real(1));
                    out.set(clip,"color",8,word(0));
                    // A text case draws "PROBE" in white DefaultLarge, centered (retail defaults).
                    const bool textFx=fxType=="DmeTextFXClip";
                    out.set(clip,"text",5,out.text(textFx?"PROBE":""));
                    if(fxType=="DmeColorCorrectionFXClip")out.set(clip,"filename",5,out.text(filename));
                    if(textFx){
                        for(const char *name:{"horizontalAlignment","verticalAlignment","xOffset","yOffset","xSpeed","ySpeed"})
                            out.set(clip,name,2,word(0));
                        out.set(clip,"textColor",8,word(-1));
                        bool outlineFont=false;for(const auto &v:values)if(v.first=="!outline")outlineFont=true;
                        out.set(clip,"font",5,out.text(outlineFont?"DefaultLargeOutline":"DefaultLarge"));
                    }
                    // A leading '?' marks a bool attribute (nonzero = true).
                    for(const auto &v:values){
                        if(v.first.startsWith('!'))continue;
                        if(v.first.startsWith('?'))out.set(clip,v.first.mid(1),4,flag(v.second!=0.f));
                        else out.set(clip,v.first,3,real(v.second));
                    }
                    auto children=TrackGroupEdit::readList(src,laneId,"children");
                    children.push_back(clip);
                    TrackGroupEdit::writeList(out,src,laneId,"children",children);
                    step.to.selection=clipGuid(guid.constData());
                    step.to.selectedClips=QStringList{step.to.selection};
                    error=finishTrackStructure(step,before,out.encode(),copies,frame);
                }
            }catch(const std::exception &e){error=utf(e.what());}
            QApplication::restoreOverrideCursor();
            return error;
        };
        // One frame (frame0) at WxH into probe297/<name>NNNN.tga, as round 286.
        auto startExport=[&](const QString &name)->bool{
            boxes.clear();
            livePath=sub+"/"+name+".tga";
            liveTarget=ImageSequence(livePath,false,0).name(frame0);
            QFile::remove(liveTarget);
            layoffOverwrite.clear();
            pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
            beginMovie(livePath,frame0,frame0+1,false,false,W,H,false,0,0,false,MovieEncoding());
            layoffOverwrite.clear();
            report("START export "+name+" target="+QFileInfo(liveTarget).fileName()+" frame="+QString::number(frame0)+" movieRunning="+QString::number(movie!=nullptr)+" boxesSoFar=["+boxes.join(" ; ")+"]");
            waitClock.start();settle.invalidate();
            return movie!=nullptr || QFileInfo::exists(liveTarget);
        };
        // True while the export or its error box is still pending.
        auto busy=[&](const QString &name)->bool{
            if(movie || QApplication::activeModalWidget()){
                if(waitClock.elapsed()<12000)return true;
                if(movie){report("NOTE "+name+": export still running after timeout, forcing finish");finishMovie(QString("probe297 timeout"));return true;}
                if(waitClock.elapsed()<14000)return true;
                report("NOTE "+name+": a modal stayed open: "+QApplication::activeModalWidget()->windowTitle());
                return false;
            }
            if(!settle.isValid()){settle.start();return true;}
            return settle.elapsed()<300;
        };

        // Phase 0: watcher, output dir, lookup search, cases, effects track.
        if(phase==0){
            pause();
            window0=this;
            if(!watch){
                watch=new QTimer(QCoreApplication::instance());watch->setInterval(40);
                QObject::connect(watch,&QTimer::timeout,watch,[]{
                    ++watchTicks;
                    if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){boxes<<"popup "+m->title();m->close();}
                    QWidget *mw=QApplication::activeModalWidget();
                    if(!pickLabel.isEmpty()){
                        static int ticks=0;
                        for(auto w:QApplication::topLevelWidgets())if(w->isVisible() && w->windowTitle()=="Select Effect"){if(mw!=w)qWarning("probe297 watcher: Select Effect is not the active modal widget (active=%s)",mw?qPrintable(mw->windowTitle()):"none");mw=w;break;}
                        if(++ticks%25==1){QString tops;for(auto w:QApplication::topLevelWidgets())if(w->isVisible())tops+=QString(w->metaObject()->className())+":"+w->windowTitle()+" ";
                            boxes<<QString("watch modal=%1 tops=[%2]").arg(QApplication::activeModalWidget()?QApplication::activeModalWidget()->windowTitle():QString("<none>")).arg(tops.trimmed());}
                    }
                    if(!mw || dynamic_cast<LayoffProgress*>(mw))return;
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
            QString base=qEnvironmentVariable("FRAME297");
            base=QFileInfo(base.isEmpty()?s.file:base).absolutePath();
            sub=base+"/probe297";
            QDir(sub).removeRecursively();
            const bool made=QDir().mkpath(sub);
            frame0=s.frame;
            report("SETUP dir="+QDir::toNativeSeparators(sub)+" made="+QString::number(made)+" frame="+QString::number(frame0)+" count="+QString::number(s.count)+
                   " fps="+QString::number(s.fps)+" shot='"+s.shot+"' levelLoaded="+QString::number(SessionMaps::levelLoaded)+" size="+QString::number(W)+"x"+QString::number(H));
            // Read-only search for stock 32^3 color24 lookups in the GAME search
            // paths of usermod/gameinfo.txt, in search order. The runtime reads
            // the filename game-relative (overlays.cpp colorLookup, "GAME").
            // The strongest non-identity lookup is chosen; shadowed paths are skipped.
            QString gameRoot;
            {
                QDir up(QCoreApplication::applicationDirPath());
                for(int i=0;i<5;++i){
                    if(QFileInfo::exists(up.filePath("usermod/gameinfo.txt"))){gameRoot=up.absolutePath();break;}
                    if(!up.cdUp())break;
                }
            }
            QStringList found;QSet<QString> seen;double best=0.5;
            lutRel.clear();
            if(!gameRoot.isEmpty())for(const QString &mod:{QString("usermod"),QString("tf_movies"),QString("tf"),QString("left4dead2_movies"),QString("hl2")}){
                const QDir modDir(gameRoot+"/"+mod);
                if(!modDir.exists())continue;
                QDirIterator it(modDir.absolutePath(),QStringList{"*.raw"},QDir::Files,QDirIterator::Subdirectories);
                while(it.hasNext()){
                    const QString p=it.next();
                    const QString rel=modDir.relativeFilePath(p);
                    const QString key=rel.toCaseFolded();
                    if(seen.contains(key)){found<<mod+"/"+rel+"(shadowed)";continue;}
                    seen.insert(key);
                    QFile f(p);
                    if(f.size()!=32*32*32*3){found<<mod+"/"+rel+"(size "+QString::number(f.size())+")";continue;}
                    if(!f.open(QIODevice::ReadOnly)){found<<mod+"/"+rel+"(unreadable)";continue;}
                    const QByteArray b=f.readAll();
                    if(b.size()!=32*32*32*3)continue;
                    qint64 dev=0;
                    for(int i=0,bb=0;bb<32;++bb)for(int g=0;g<32;++g)for(int r=0;r<32;++r,i+=3)
                        dev+=qAbs(int(uchar(b.at(i)))-((r<<3)|(r>>2)))+qAbs(int(uchar(b.at(i+1)))-((g<<3)|(g>>2)))+qAbs(int(uchar(b.at(i+2)))-((bb<<3)|(bb>>2)));
                    const double mean=double(dev)/b.size();
                    found<<QString("%1/%2(dev %3)").arg(mod,rel).arg(mean,0,'f',2);
                    if(mean>best){best=mean;lutRel=rel;}
                }
            }
            report("INFO lookup search gameRoot="+QDir::toNativeSeparators(gameRoot)+" found=["+found.join(", ")+"] chosen='"+lutRel+"'");
            cases.clear();
            {FxCase c;c.name="DmeColorCorrectionFXClip";c.type="DmeColorCorrectionFXClip";c.values={{"weight",1.f}};c.needLookup=c.useLookup=true;cases<<c;}
            {FxCase c;c.name="DmeHSLGrainFXClip";c.type="DmeHSLGrainFXClip";c.values={{"hue",0.f},{"saturation",.5f},{"lightness",.5f}};cases<<c;}
            {FxCase c;c.name="DmeViewportFXClip";c.type="DmeViewportFXClip";c.values={{"scalex",2.f},{"scaley",2.f},{"offsetx",0.f},{"offsety",0.f}};cases<<c;}
            {FxCase c;c.name="DmeTextFXClip";c.type="DmeTextFXClip";cases<<c;}
            {FxCase c;c.name="DmeTextFXClip_outline";c.type="DmeTextFXClip";c.values={{"!outline",1.f}};cases<<c;}
            // Engine post: full desaturation plus the dev/vignette multiply (overlays_enginepost.inl).
            {FxCase c;c.name="DmeEnginePostFXClip";c.type="DmeEnginePostFXClip";
             c.values={{"?vignette",1.f},{"?noise",0.f},{"?localContrast",0.f},{"?bloom",0.f},{"?TVGamma",0.f},
                       {"?Desaturation Enable",1.f},{"Desaturation",1.f},{"colorCorrectionWeight",0.f}};cases<<c;}
            {FxCase c;c.name="identity_cc_weight0";c.type="DmeColorCorrectionFXClip";c.values={{"weight",0.f}};c.useLookup=true;c.identity=true;cases<<c;}
            {FxCase c;c.name="identity_viewport_default";c.type="DmeViewportFXClip";c.identity=true;cases<<c;}
            // Every engine post term off: MovieFxClipRendered is false, no composite.
            {FxCase c;c.name="identity_enginepost_off";c.type="DmeEnginePostFXClip";c.identity=true;
             c.values={{"?vignette",0.f},{"?noise",0.f},{"?localContrast",0.f},{"?Desaturation Enable",0.f},{"colorCorrectionWeight",0.f}};cases<<c;}
            // Opt-in (PROBE297_POSTEXPORT_PICKER=1): the real Select Effect picker
            // after the export+undo-reload cycles above, answered by the watcher.
            // Default viewport (scale 1) leaves the frame identical.
            if(qEnvironmentVariableIntValue("PROBE297_POSTEXPORT_PICKER")==1)
                {FxCase c;c.name="postexport_picker_viewport";c.type="DmeViewportFXClip";c.identity=true;c.pick="Viewport Effect";cases<<c;}
            // Live exports rewrite the remembered export size; restore it at the end.
            readExportSizes();
            dim0=exportDimensions[0];dim1=exportDimensions[1];dpi0=posterResolution;layout0=exportLayout;target0=exportVideoTarget;
            depth0=exportWriteDepth;chosen0=exportChosen[0];chosen1=exportChosen[1];snap=true;
            if(!SessionMaps::levelLoaded){report("CHECK fx_all: SKIP no map loaded, beginMovie refuses to render");phase=50;return true;}
            // Reuse an effects track whose shot covers the head.
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it){
                if(it->kind!=2 || !it->binding.base.film || !it->binding.base.tick)continue;
                if(auto shot=soundOwner(it->binding.base))if(frame0<shot->begin || frame0>=shot->end)continue;
                fxTrack=it->id;
                report(QString("INFO using existing effects track '%1' lane=%2 clips=%3").arg(it->name).arg(it.key()).arg(it->elements.size()));
                break;
            }
            if(!fxTrack.isEmpty()){phase=5;return true;}
            // Otherwise Add Track Group..., then Add Track > Effects (track_group_controls.inl).
            groups0=s.timelineGroups.keys();
            mark();answers.clear();answerInput=true;
            editTrackStructure(TrackGroupEdit::AddGroup,{},0);
            report("INFO add track group issued parent='"+timeline->clipParent()+"' answers=["+answers.join(" ; ")+"] boxes=["+boxes.join(" ; ")+"]");
            phase=1;return true;
        }

        // Phase 1: new group; add an effects track to it.
        if(phase==1){
            if(!waited(800,10000,changed()))return true;
            answerInput=false;
            for(const auto &k:s.timelineGroups.keys())if(!groups0.contains(k)){newGroup=k;break;}
            report("INFO after add group newGroup='"+newGroup+"' name='"+timeline->groupInfo(newGroup).name+"' undo='"+undoText()+"' boxes=["+boxes.join(" ; ")+"]");
            if(newGroup.isEmpty()){report("CHECK fx_track_setup: FAIL no new track group appeared");phase=40;return true;}
            createdGroup=true;
            mark();answers.clear();answerInput=true;
            editTrackStructure(TrackGroupEdit::AddFX,newGroup,0);
            phase=2;return true;
        }

        // Phase 2: effects track created.
        if(phase==2){
            if(!waited(800,10000,changed()))return true;
            answerInput=false;
            int lane=-1;
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)if(it->kind==2 && it->groupKey==newGroup){fxTrack=it->id;lane=it.key();break;}
            const bool ok=!fxTrack.isEmpty();
            report(QString("CHECK fx_track_setup: %1 lane=%2 track='%3' answers=[%4] undo='%5' boxes=[%6]")
                   .arg(verdict(ok)).arg(lane).arg(ok?s.tracks.value(lane).name:QString()).arg(answers.join(" ; ")).arg(undoText()).arg(boxes.join(" ; ")));
            if(!ok){phase=40;return true;}
            createdTrack=true;
            phase=5;return true;
        }

        // Phase 5: smoke test of the real Select Effect picker before any export.
        if(phase==5){
            static int st=0;const int lane=laneOf(fxTrack);
            if(st==0){
                st=1;pickerLabels.clear();pickLabel="Viewport Effect";smokeBefore=fxCount();
                report(QString("INFO smoke_picker start lane=%1 fx=%2").arg(lane).arg(smokeBefore));
                QTimer::singleShot(250,this,[this,lane]{insertTimelineClip(lane,frame0);st=2;});
                return true;
            }
            if(st==1)return true;
            report(QString("CHECK smoke_picker: %1 fx %2->%3 labels=[%4] boxes=[%5]").arg(fxCount()==smokeBefore+1?"PASS":"FAIL").arg(smokeBefore).arg(fxCount()).arg(pickerLabels.join("|"),boxes.join(" ; ")));
            smokeLabels=pickerLabels;
            phase=10;return true;
        }
        // Phase 10-12: two baseline exports without an FX clip (the second measures render noise).
        if(phase==10){
            if(!startExport("base")){report("CHECK fx_baseline: FAIL export did not start boxes=["+boxes.join(" ; ")+"] status='"+statusBar()->currentMessage()+"'");phase=40;return true;}
            phase=11;return true;
        }
        if(phase==11){
            if(busy("base"))return true;
            int w=0,h=0;
            const QString err=readTga(liveTarget,basePixels,w,h);
            double mean=0,var=0;
            for(int i=0;i<basePixels.size();++i)mean+=uchar(basePixels.at(i));
            if(!basePixels.isEmpty())mean/=basePixels.size();
            for(int i=0;i<basePixels.size();++i){const double e=uchar(basePixels.at(i))-mean;var+=e*e;}
            if(!basePixels.isEmpty())var/=basePixels.size();
            const bool ok=err.isEmpty() && w==W && h==H;
            report(QString("CHECK fx_baseline: %1 %2x%3 err='%4' mean=%5 stddev=%6 boxes=[%7] waitedMs=%8")
                   .arg(verdict(ok)).arg(w).arg(h).arg(err).arg(mean,0,'f',2).arg(std::sqrt(var),0,'f',2).arg(boxes.join(" ; ")).arg(waitClock.elapsed()));
            if(ok && std::sqrt(var)<2)report("NOTE baseline is nearly flat; the viewport check may show no difference");
            if(!ok){phase=40;return true;}
            if(!startExport("base2")){report("NOTE base2 export did not start; noise floor 0");noise=0;caseIndex=0;phase=20;return true;}
            phase=12;return true;
        }
        if(phase==12){
            if(busy("base2"))return true;
            QByteArray px;int w=0,h=0;
            const QString err=readTga(liveTarget,px,w,h);
            noise=err.isEmpty()?qMax(0.0,meanDiff(basePixels,px)):0;
            report(QString("INFO noise floor base2 vs base diff=%1 err='%2'").arg(noise,0,'f',4).arg(err));
            caseIndex=0;phase=20;return true;
        }

        // Phase 20: create the next case's clip at frame0.
        if(phase==20){
            if(caseIndex>=cases.size()){phase=40;return true;}
            const auto c=cases[caseIndex];
            if(c.needLookup && lutRel.isEmpty()){
                report("CHECK fx_"+c.name+": SKIP no stock 32^3 color24 .raw lookup in the GAME search paths; a probe-written lookup "
                       "would have to go into the game tree (the fixture dir is not game-relative), which this probe does not write");
                ++caseIndex;return true;
            }
            const int lane=laneOf(fxTrack);
            if(lane<0){report("CHECK fx_"+c.name+": FAIL effects track "+fxTrack+" not found");phase=40;return true;}
            static int pickState=0; // 0 idle, 1 picker running from a fresh event-loop turn, 2 picker returned
            if(pickState==1)return true;
            if(pickState==0){count0=fxCount();ids0=laneIds(lane);boxes.clear();mark();}
            if(!c.pick.isEmpty() && pickState==0){
                pickerLabels.clear();pickLabel=c.pick;pickState=1;
                static int pickGen=0,ticksAtPick=0;
                const int gen=++pickGen;ticksAtPick=watchTicks;
                report(QString("INFO picker_diag %1: watcher alive=%2 active=%3 ticks=%4 editorReplacedSincePhase0=%5 modal=%6 movie=%7")
                       .arg(c.name).arg(int(!watch.isNull())).arg(int(watch && watch->isActive())).arg(watchTicks)
                       .arg(int(window0!=this)).arg(QApplication::activeModalWidget()?QApplication::activeModalWidget()->windowTitle():QString("none")).arg(int(movie!=nullptr)));
                QTimer::singleShot(250,this,[this,lane]{insertTimelineClip(lane,frame0);pickState=2;});
                // Fallback owned by qApp: proves Qt timers still fire inside the
                // picker's exec() and closes it so the run cannot hang.
                QTimer::singleShot(4000,QCoreApplication::instance(),[gen]{
                    if(gen!=pickGen || pickState!=1)return;
                    QWidget *pick=nullptr;
                    for(auto w:QApplication::topLevelWidgets())if(w->isVisible() && w->windowTitle()=="Select Effect"){pick=w;break;}
                    boxes<<QString("diag deadline fired inside exec: picker=%1 watcherAlive=%2 active=%3 ticksSincePick=%4")
                           .arg(pick?QString("open"):QString("absent")).arg(int(!watch.isNull())).arg(int(watch && watch->isActive())).arg(watchTicks-ticksAtPick);
                    qWarning("probe297 %s",qPrintable(boxes.last()));
                    if(auto dlg=qobject_cast<QDialog*>(pick))dlg->reject();
                });
                return true;
            }
            QString error;
            if(!c.pick.isEmpty()){
                pickState=0;
                report(QString("INFO picker_diag %1 returned: watcher ticks=%2 labels=[%3] boxes=[%4]")
                       .arg(c.name).arg(watchTicks).arg(pickerLabels.join("|"),boxes.join(" ; ")));
            }else error=createFx(lane,frame0,c.type,c.values,c.useLookup?lutRel.toUtf8():QByteArray());
            QStringList vals;for(const auto &v:c.values)vals<<QString::fromLatin1(v.first)+"="+QString::number(v.second);
            if(c.useLookup)vals<<"filename='"+lutRel+"'";
            report("INFO create "+c.name+" type="+QString::fromLatin1(c.type)+" lane="+QString::number(lane)+" via="+(c.pick.isEmpty()?QString("direct"):QString("picker"))+
                   " values=["+vals.join(", ")+"] error='"+oneLine(error)+"' boxes=["+boxes.join(" ; ")+"]");
            if(!error.isEmpty()){report("CHECK fx_"+c.name+": FAIL create error '"+oneLine(error)+"'");++caseIndex;return true;}
            phase=21;return true;
        }

        // Phase 21: clip present; export the frame.
        if(phase==21){
            if(!waited(1000,10000,changed()))return true;
            pickLabel.clear();
            const auto c=cases[caseIndex];
            const int lane=laneOf(fxTrack);
            const int count1=fxCount();
            madeOk=false;madeInfo="none";
            auto t=s.tracks.constFind(lane);
            if(t!=s.tracks.cend())for(const auto &e:t->elements)if(!ids0.contains(e.id)){
                const bool typeOk=e.clipType==QString::fromLatin1(c.type);
                const bool covers=e.begin<=frame0 && frame0<e.end;
                madeOk=typeOk;
                madeInfo=QString("'%1' type='%2' range=[%3,%4) covers%5=%6").arg(e.name,e.clipType).arg(e.begin).arg(e.end).arg(frame0).arg(int(covers));
                break;
            }
            report(QString("INFO created %1: fx clips %2->%3 clip=%4 undo='%5' boxes=[%6]").arg(c.name).arg(count0).arg(count1).arg(madeInfo,undoText(),boxes.join(" ; ")));
            if(!madeOk || count1!=count0+1){
                report(QString("CHECK fx_%1: FAIL clip not created as %2 (count %3->%4)").arg(c.name,QString::fromLatin1(c.type)).arg(count0).arg(count1));
                // Only undo an entry this case pushed: oldUndo was captured by mark() when the case started.
                if(undoText()!=oldUndo && undoText().contains(QString::fromLatin1(c.type))){mark();undoEdit();phase=23;return true;}
                ++caseIndex;phase=20;return true;
            }
            if(!startExport(c.name)){
                report("CHECK fx_"+c.name+": FAIL export did not start boxes=["+boxes.join(" ; ")+"]");
                mark();undoEdit();phase=23;return true;
            }
            phase=22;return true;
        }

        // Phase 22: compare with the baseline; undo the clip.
        if(phase==22){
            const auto c=cases[caseIndex];
            if(busy(c.name))return true;
            QByteArray px;int w=0,h=0;
            const QString err=readTga(liveTarget,px,w,h);
            const double diff=err.isEmpty()?meanDiff(basePixels,px):-1;
            const bool ok=err.isEmpty() && diff>=0 && (c.identity?diff<=noise+0.05:diff>noise+0.5);
            report(QString("CHECK fx_%1: %2 diff=%3 (noise=%4, expect %5) clip=%6 file=%7 err='%8' boxes=[%9]")
                   .arg(c.name,verdict(ok)).arg(diff,0,'f',4).arg(noise,0,'f',4)
                   .arg(c.identity?QString("<= noise+0.05, effect inactive so no composite"):QString("> noise+0.5"))
                   .arg(madeInfo,QFileInfo(liveTarget).fileName(),err,boxes.join(" ; ")));
            if(!ok && !c.identity && c.type=="DmeHSLGrainFXClip")report("NOTE HSL grain needs materials/Effects/FilmScan256.vtf; the runtime logs 'missing HSL grain texture' when it is absent");
            if(!ok && !c.identity && c.type=="DmeColorCorrectionFXClip")report("NOTE color correction falls back to the identity table when '"+lutRel+"' cannot be read from GAME (runtime logs 'missing color correction lookup')");
            if(!undoText().contains(QString::fromLatin1(c.type))){
                report("CHECK fx_"+c.name+"_undo: FAIL undo text '"+undoText()+"' is not our clip creation");
                ++caseIndex;phase=20;return true;
            }
            mark();undoEdit();
            phase=23;return true;
        }

        // Phase 23: undo restored the clip count and ids.
        if(phase==23){
            if(!waited(1000,10000,changed()))return true;
            const auto c=cases[caseIndex];
            const int lane=laneOf(fxTrack);
            const int count2=fxCount();
            const QStringList ids2=laneIds(lane);
            report(QString("CHECK fx_%1_undo: %2 fx clips %3 (before create %4) laneIds %5 undo now='%6' boxes=[%7]")
                   .arg(c.name,verdict(count2==count0 && ids2==ids0)).arg(count2).arg(count0).arg(ids2==ids0?QString("restored"):QString("differ")).arg(undoText(),boxes.join(" ; ")));
            ++caseIndex;phase=20;return true;
        }

        // Phase 40: picker labels; remove the effects track and group this probe added.
        if(phase==40){
            const QStringList expect={"Color Correction Effect","Engine Post Effect","HSL Grain Effect","Material Overlay Effect","Text Effect","Viewport Effect"};
            if(pickerLabels.isEmpty())pickerLabels=smokeLabels; // a later picker case that hung must not erase the smoke picker's labels
            if(pickerLabels.isEmpty())report("CHECK picker_labels: SKIP the Select Effect dialog was not reached");
            else{
                QStringList suffixed;for(const auto &l:pickerLabels)if(l.contains("(not rendered)"))suffixed<<l;
                report(QString("CHECK picker_labels: %1 [%2] suffixed=[%3] (expect [%4], none suffixed)")
                       .arg(verdict(pickerLabels==expect && suffixed.isEmpty()))
                       .arg(pickerLabels.join(" | "),suffixed.join(" | "),expect.join(" | ")));
            }
            if(createdTrack && undoText().contains("Insert Track")){mark();undoEdit();phase=41;return true;}
            phase=42;return true;
        }
        if(phase==41){
            if(!waited(1000,10000,changed()))return true;
            report(QString("INFO removed probe effects track: %1 undo now='%2'").arg(laneOf(fxTrack)<0?QString("gone"):QString("still present"),undoText()));
            phase=42;return true;
        }
        if(phase==42){
            if(createdGroup && undoText().contains("Add Track Group")){mark();undoEdit();phase=43;return true;}
            phase=50;return true;
        }
        if(phase==43){
            if(!waited(1000,10000,changed()))return true;
            report(QString("INFO removed probe track group: %1 undo now='%2'").arg(s.timelineGroups.contains(newGroup)?QString("still present"):QString("gone"),undoText()));
            phase=50;return true;
        }

        // Phase 50-51: restore export settings; nothing left open.
        if(phase==50){
            answerInput=false;pickLabel.clear();
            layoffOverwrite.clear();
            if(snap){
                exportDimensions[0]=dim0;exportDimensions[1]=dim1;posterResolution=dpi0;exportLayout=layout0;exportVideoTarget=target0;
                exportWriteDepth=depth0;exportChosen[0]=chosen0;exportChosen[1]=chosen1;
            }
            settle.start();phase=51;return true;
        }
        if(phase==51){
            if(settle.elapsed()<400)return true;
            if(watch)watch->stop();
            QStringList visible;
            for(auto w:QApplication::topLevelWidgets())if(w->isVisible() && (qobject_cast<QDialog*>(w) || dynamic_cast<LayoffProgress*>(w)))visible<<(w->windowTitle().isEmpty()?QString(w->metaObject()->className()):w->windowTitle());
            auto mw=QApplication::activeModalWidget();
            auto pw=QApplication::activePopupWidget();
            report(QString("CHECK no_modal_left: %1 modal=%2 popup=%3 visibleDialogs=[%4] movie=%5")
                   .arg(verdict(!mw && !pw && visible.isEmpty() && !movie)).arg(mw?mw->windowTitle():QString("none")).arg(pw?QString("yes"):QString("none")).arg(visible.join(",")).arg(int(movie!=nullptr)));
            report("DONE dir="+QDir::toNativeSeparators(sub)+" files=["+QDir(sub).entryList(QDir::Files).join(",")+"]");
            return false;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round297.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host297.lib').replace('qt_shell.obj','round297.obj').replace('sfm_widgets.dll','round297.dll').replace('sfm_widgets.map','round297.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round297.cpp > round297-build.log 2>&1 && link @round297.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round297.dll',dest)
  return True
 stage.modules=probe
 out=d/('round297-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST297']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH297']=width
 os.environ['PY297']=sys.executable
 fixture=Path(os.getenv('FRAME297',str(d/'round222-1797390542863996500/history.dmx')))
 os.environ['FRAME297']=str(fixture)
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','150']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round297.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
