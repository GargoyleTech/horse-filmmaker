import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage286=0;
    static QString id286;
    static int depth286=0;
    auto path286=qEnvironmentVariable("SFM_TEST286");
    if(!path286.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path286+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe286(stage286,report))return false;
        ++stage286;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host286.lib")
 assert src.count('    window->tick();')==1
 Path('round286.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe286(int stage,std::function<void(QString)> report){
        static int phase=0;
        static QString sub,liveTarget,livePath;
        static QByteArray liveOriginal;
        static int liveFirst=0;
        static QElapsedTimer waitClock,settle;
        static QFile *hold=nullptr;
        static bool snap=false,chosen0=false,chosen1=false,depth0=false;
        static QSize dim0,dim1;
        static int dpi0=300,layout0=0,target0=6;
        static QTimer *watch=nullptr;
        static QStringList boxes,progress;
        auto verdict=[&](bool ok,const QString &name,const QString &detail){report(QString(ok?"PASS ":"FAIL ")+name+": "+detail);};
        auto bytesOf=[](const QString &p)->QByteArray{QFile f(p);if(!f.open(QIODevice::ReadOnly))return QByteArray("<missing>");return f.readAll();};
        auto writeBytes=[](const QString &p,const QByteArray &b)->bool{QFile f(p);if(!f.open(QIODevice::WriteOnly|QIODevice::Truncate))return false;return f.write(b)==b.size();};
        // Siblings named <file>.<anything>: .sfmold copies and QTemporaryFile leftovers.
        auto leftovers=[](const QString &p)->QStringList{
            QFileInfo fi(p);QStringList out;
            for(const auto &n:fi.absoluteDir().entryList(QDir::Files|QDir::Hidden|QDir::System))
                if(n.startsWith(fi.fileName()+".",Qt::CaseInsensitive))out<<n;
            return out;
        };
        auto key=[](const QString &p){return QFileInfo(p).absoluteFilePath().toCaseFolded();};
        auto hex=[](const QByteArray &b){return QString::fromLatin1(b.left(8).toHex());};
        auto oneLine=[](QString t){return t.replace(QChar(10),QString(" | "));};
        auto finishLive=[&](const QString &name){
            if(movie){report("NOTE "+name+": export still running after timeout, forcing finish");finishMovie(QString("probe286 timeout"));}
        };
        if(phase==0){
            pause();
            // Dismiss every modal except the layoff progress, which is recorded.
            if(!watch){
                watch=new QTimer(this);watch->setInterval(40);
                QObject::connect(watch,&QTimer::timeout,this,[]{
                    if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){boxes<<"popup";m->close();}
                    for(auto w:QApplication::topLevelWidgets())if(auto lp=dynamic_cast<LayoffProgress*>(w))if(lp->isVisible()){
                        QStringList labels,buttons;
                        for(auto l:lp->findChildren<QLabel*>())labels<<"label";
                        for(auto b:lp->findChildren<QPushButton*>())buttons<<b->text();
                        auto bars=lp->findChildren<QProgressBar*>();
                        QString d=QString("title=%1 modality=%2 bars=%3 range=%4-%5 labels=%6 buttons=[%7]").arg(lp->windowTitle()).arg(int(lp->windowModality()))
                            .arg(bars.size()).arg(bars.isEmpty()?-1:bars[0]->minimum()).arg(bars.isEmpty()?-1:bars[0]->maximum()).arg(labels.size()).arg(buttons.join(","));
                        if(!progress.contains(d))progress<<d;
                    }
                    auto mw=QApplication::activeModalWidget();
                    if(!mw || dynamic_cast<LayoffProgress*>(mw))return;
                    if(auto mb=qobject_cast<QMessageBox*>(mw)){boxes<<mb->windowTitle()+": "+QString(mb->text()).replace(QChar(10),QString(" | "));mb->done(0);return;}
                    if(auto d=qobject_cast<QDialog*>(mw)){boxes<<"dialog "+d->windowTitle();d->reject();}
                });
            }
            watch->start();
            QString base=qEnvironmentVariable("FRAME286");
            base=QFileInfo(base.isEmpty()?s.file:base).absolutePath();
            sub=base+"/probe286";
            QDir(sub).removeRecursively();
            const bool made=QDir().mkpath(sub);
            report("SETUP dir="+QDir::toNativeSeparators(sub)+" made="+QString::number(made)+" frame="+QString::number(s.frame)+" levelLoaded="+QString::number(SessionMaps::levelLoaded));
            const uchar bgr[12]={10,20,30,40,50,60,70,80,90,100,110,120};
            // U1 confirmed overwrite of a sequence frame replaces it, no leftovers.
            try{
                ImageSequence seq(sub+"/u1_.tga",false,0);
                const QString p=seq.name(7);
                writeBytes(p,"ORIGINAL-U1");
                seq.replace<<key(p);
                const bool rep=seq.replaces(p) && seq.replaces(p.toUpper());
                const QString err=seq.save(bgr,2,2,7);
                const QByteArray now=bytesOf(p);
                const bool ok=err.isEmpty() && now.size()==30 && now.at(2)==2 && leftovers(p).isEmpty() && rep;
                verdict(ok,"U1 confirmed frame overwrite replaced","name="+QFileInfo(p).fileName()+" replaces(caseless)="+QString::number(rep)+" err='"+oneLine(err)+"' size="+QString::number(now.size())+" head="+hex(now)+" leftovers=["+leftovers(p).join(",")+"] (expect err empty, 30 byte TGA, no leftovers)");
            }catch(...){report("FAIL U1 exception");}
            // U2 confirmed overwrite whose target cannot be moved aside fails and keeps the original.
            try{
                ImageSequence seq(sub+"/u2.tga",true,0);
                const QString p=seq.name(0);
                const QByteArray orig("ORIGINAL-U2-bytes");
                writeBytes(p,orig);
                seq.replace<<key(p);
                QFile h(p);const bool opened=h.open(QIODevice::ReadOnly);
                bool lockSane=!QFile::rename(p,p+".lockprobe");
                if(!lockSane)QFile::rename(p+".lockprobe",p);
                const QString err=seq.save(bgr,2,2,0);
                h.close();
                const QByteArray now=bytesOf(p);
                const bool ok=!err.isEmpty() && now==orig && leftovers(p).isEmpty();
                verdict(ok,"U2 locked target restored byte-identical","held="+QString::number(opened)+" lockEffective="+QString::number(lockSane)+" err='"+oneLine(err)+"' identical="+QString::number(now==orig)+" leftovers=["+leftovers(p).join(",")+"] (expect error, identical, no leftovers)");
            }catch(...){report("FAIL U2 exception");}
            // U3 an unconfirmed existing target is never replaced.
            try{
                ImageSequence seq(sub+"/u3.tga",true,0);
                const QString p=seq.name(0);
                const QByteArray orig("ORIGINAL-U3");
                writeBytes(p,orig);
                const QString err=seq.save(bgr,2,2,0);
                const QByteArray now=bytesOf(p);
                verdict(!err.isEmpty() && now==orig && leftovers(p).isEmpty(),"U3 unconfirmed target kept","err='"+oneLine(err)+"' identical="+QString::number(now==orig)+" leftovers=["+leftovers(p).join(",")+"] (expect error, identical)");
            }catch(...){report("FAIL U3 exception");}
            // U4 commitFile restores the moved-aside original when the new file cannot be renamed in.
            try{
                const QString p=sub+"/u4.pfm";
                const QByteArray orig("ORIGINAL-U4-restore");
                writeBytes(p,orig);
                QTemporaryFile t(p+".XXXXXX");
                bool opened=t.open();t.write("NEW");t.close();
                // QTemporaryFileEngine::close() only seeks to 0 and keeps the
                // handle, so a static QFile::remove of the name fails on
                // Windows; the member remove() really closes and deletes it.
                const bool removed=t.remove();
                const bool committed=ImageSequence::commitFile(t,p,true);
                const QByteArray now=bytesOf(p);
                verdict(!committed && now==orig && leftovers(p).isEmpty(),"U4 failed rename restores aside copy","tmpOpened="+QString::number(opened)+" tmpRemoved="+QString::number(removed)+" committed="+QString::number(committed)+" identical="+QString::number(now==orig)+" leftovers=["+leftovers(p).join(",")+"] (expect committed=0, identical, no leftovers)");
            }catch(...){report("FAIL U4 exception");}
            // U5 a stray .sfmold sibling is not clobbered; the PFM overwrite succeeds.
            try{
                const QString p=sub+"/u5.pfm";
                writeBytes(p,"ORIGINAL-U5");
                writeBytes(p+".sfmold","KEEP");
                const float rgb[3]={0.25f,0.5f,1.0f};
                const QString err=ImageSequence::savePFM(p,rgb,1,1,false,true);
                const QByteArray now=bytesOf(p);
                const QByteArray keep=bytesOf(p+".sfmold");
                const QStringList left=leftovers(p);
                // layoffframe.cpp:505 header "PF\\n1 1\\n-1.000000\\n" (17 bytes) + 1 RGB float pixel (12).
                verdict(err.isEmpty() && now.startsWith("PF") && now.size()==29 && keep=="KEEP" && left==QStringList{"u5.pfm.sfmold"},"U5 pfm overwrite keeps stray sfmold",
                    "err='"+oneLine(err)+"' size="+QString::number(now.size())+" head="+hex(now)+" sfmold='"+QString::fromLatin1(keep)+"' leftovers=["+left.join(",")+"] (expect 29 byte PF file, sfmold=KEEP, only u5.pfm.sfmold)");
            }catch(...){report("FAIL U5 exception");}
            // U6 SequenceQueue (poster, synchronous): success replaces, locked target fails and keeps it.
            try{
                ImageSequence seq(sub+"/u6.tga",true,0);
                const QString p=seq.name(0);
                writeBytes(p,"ORIGINAL-U6");
                seq.replace<<key(p);
                QString r,dr;
                {SequenceQueue q;r=q.submit(seq,MovieEncoding(),2,2,0,0,bgr,nullptr,nullptr,nullptr);dr=q.drain();}
                const QByteArray now=bytesOf(p);
                const bool okA=r.isEmpty() && dr.isEmpty() && now.size()==30 && leftovers(p).isEmpty();
                verdict(okA,"U6a queue confirmed overwrite","submit='"+oneLine(r)+"' drain='"+oneLine(dr)+"' size="+QString::number(now.size())+" leftovers=["+leftovers(p).join(",")+"] (expect empty errors, 30 bytes)");
                const QByteArray orig=bytesOf(p);
                QFile h(p);h.open(QIODevice::ReadOnly);
                QString r2,dr2;
                {SequenceQueue q;r2=q.submit(seq,MovieEncoding(),2,2,0,0,bgr+0,nullptr,nullptr,nullptr);dr2=q.drain();}
                h.close();
                const QByteArray after=bytesOf(p);
                verdict(!r2.isEmpty() && r2.contains("u6.tga") && after==orig && leftovers(p).isEmpty(),"U6b queue locked target kept","submit='"+oneLine(r2)+"' drain='"+oneLine(dr2)+"' identical="+QString::number(after==orig)+" leftovers=["+leftovers(p).join(",")+"] (expect error naming u6.tga, identical)");
            }catch(...){report("FAIL U6 exception");}
            // U7 a failing EXR configuration (pass mask without pass data) leaves the target alone.
            try{
                const QString p=sub+"/u7.exr";
                const QByteArray orig("ORIGINAL-U7");
                writeBytes(p,orig);
                const float rgb[3]={1,1,1};
                const QString err=ImageSequence::saveEXR(p,rgb,nullptr,1,1,1u,nullptr,false,false,0,true);
                const QByteArray now=bytesOf(p);
                verdict(!err.isEmpty() && now==orig && leftovers(p).isEmpty(),"U7 failing EXR config keeps target","err='"+oneLine(err)+"' identical="+QString::number(now==orig)+" leftovers=["+leftovers(p).join(",")+"] (expect 'Missing EXR pass data.', identical)");
            }catch(...){report("FAIL U7 exception");}
            // U8 LayoffProgress UI (not shown).
            try{
                {
                    LayoffProgress p(this,false,64,36);
                    auto bars=p.findChildren<QProgressBar*>();
                    QStringList labels;for(auto l:p.findChildren<QLabel*>())labels<<l->text();
                    QStringList buttons;QPushButton *cancel=nullptr;for(auto b:p.findChildren<QPushButton*>()){buttons<<b->text();cancel=b;}
                    p.updateProgress(1,2);
                    const int value=bars.isEmpty()?-1:bars[0]->value();
                    p.reject();
                    const bool ok=p.windowTitle()=="Movie Layoff Progress" && bars.size()==1 && bars[0]->maximum()==100 && labels.contains("Time Remaining: -") &&
                        buttons==QStringList{"Cancel"} && value==50 && p.wasCanceled() && cancel && !cancel->isEnabled() && !p.isVisible();
                    verdict(ok,"U8a movie LayoffProgress","title='"+p.windowTitle()+"' bars="+QString::number(bars.size())+" max="+QString::number(bars.isEmpty()?-1:bars[0]->maximum())+" labels=["+labels.join("|")+"] buttons=["+buttons.join(",")+"] value@1/2="+QString::number(value)+" canceled="+QString::number(p.wasCanceled())+" cancelEnabled="+QString::number(cancel?cancel->isEnabled():-1)+" visible="+QString::number(p.isVisible()));
                }
                {
                    LayoffProgress p(this,true,16,16);
                    auto bars=p.findChildren<QProgressBar*>();
                    QStringList labels;for(auto l:p.findChildren<QLabel*>())labels<<l->text();
                    p.setTiles(2,1,1,2);
                    QStringList after;for(auto l:p.findChildren<QLabel*>())after<<l->text();
                    const bool ok=p.windowTitle()=="Exporting Poster..." && p.poster && labels.contains("Prepare rendering poster...") && after.contains("Rendering 1 of 2 tiles.") &&
                        bars.size()==1 && bars[0]->maximum()==2 && bars[0]->value()==1;
                    verdict(ok,"U8b poster LayoffProgress","title='"+p.windowTitle()+"' labels=["+labels.join("|")+"] afterTiles=["+after.join("|")+"] bar="+QString::number(bars.isEmpty()?-1:bars[0]->value())+"/"+QString::number(bars.isEmpty()?-1:bars[0]->maximum()));
                }
            }catch(...){report("FAIL U8 exception");}
            // Live exports rewrite the remembered export size; restore it at the end.
            readExportSizes();
            dim0=exportDimensions[0];dim1=exportDimensions[1];dpi0=posterResolution;layout0=exportLayout;target0=exportVideoTarget;
            depth0=exportWriteDepth;chosen0=exportChosen[0];chosen1=exportChosen[1];snap=true;
            phase=1;return true;
        }
        auto startLive=[&](const QString &name,bool confirm,bool lockTarget)->bool{
            boxes.clear();progress.clear();
            liveFirst=s.frame;
            livePath=sub+"/live.tga";
            liveTarget=ImageSequence(livePath,false,0).name(liveFirst);
            liveOriginal=QByteArray("ORIGINAL-LIVE-")+name.toLatin1();
            QFile::remove(liveTarget);
            writeBytes(liveTarget,liveOriginal);
            layoffOverwrite.clear();
            if(confirm)layoffOverwrite<<liveTarget;
            if(lockTarget){hold=new QFile(liveTarget);hold->open(QIODevice::ReadOnly);}
            pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
            const bool loaded=SessionMaps::levelLoaded;
            beginMovie(livePath,liveFirst,liveFirst+1,false,false,16,16,false,0,0,false,MovieEncoding());
            // A 16x16 one-frame export can finish before the 40 ms watch timer
            // fires, so also sample the progress dialog MovieWriter just showed.
            for(auto w:QApplication::topLevelWidgets())if(auto lp=dynamic_cast<LayoffProgress*>(w))if(lp->isVisible()){
                QStringList buttons;for(auto b:lp->findChildren<QPushButton*>())buttons<<b->text();
                auto bars=lp->findChildren<QProgressBar*>();
                QString d=QString("title=%1 modality=%2 bars=%3 range=%4-%5 labels=%6 buttons=[%7]").arg(lp->windowTitle()).arg(int(lp->windowModality()))
                    .arg(bars.size()).arg(bars.isEmpty()?-1:bars[0]->minimum()).arg(bars.isEmpty()?-1:bars[0]->maximum()).arg(lp->findChildren<QLabel*>().size()).arg(buttons.join(","));
                if(!progress.contains(d))progress<<d;
            }
            layoffOverwrite.clear();
            report("START "+name+" target="+QFileInfo(liveTarget).fileName()+" confirm="+QString::number(confirm)+" locked="+QString::number(lockTarget)+" levelLoaded="+QString::number(loaded)+" movieRunning="+QString::number(movie!=nullptr)+" boxesSoFar=["+boxes.join(" ; ")+"]");
            waitClock.start();settle.invalidate();
            return loaded;
        };
        // True while the export or its error box is still pending.
        auto busy=[&](const QString &name)->bool{
            if(movie || QApplication::activeModalWidget()){
                if(waitClock.elapsed()<12000)return true;
                if(movie){finishLive(name);return true;}
                if(waitClock.elapsed()<14000)return true;
                report("NOTE "+name+": a modal stayed open: "+QApplication::activeModalWidget()->windowTitle());
                return false;
            }
            if(!settle.isValid()){settle.start();return true;}
            return settle.elapsed()<300;
        };
        auto releaseHold=[&]{if(hold){hold->close();delete hold;hold=nullptr;}};
        if(phase==1){
            if(!startLive("L1",false,false)){report("SKIP L1-L3: no map loaded, beginMovie refuses to render (status bar 'Load a map before rendering.')");phase=10;return true;}
            phase=2;return true;
        }
        if(phase==2){
            if(busy("L1"))return true;
            const QByteArray now=bytesOf(liveTarget);
            verdict(now==liveOriginal && !boxes.isEmpty() && boxes.join(" ").contains("exists") && leftovers(liveTarget).isEmpty(),"L1 live export, unconfirmed existing frame",
                "identical="+QString::number(now==liveOriginal)+" boxes=["+boxes.join(" ; ")+"] leftovers=["+leftovers(liveTarget).join(",")+"] waitedMs="+QString::number(waitClock.elapsed())+" (expect 'already exists' error box, identical)");
            report("INFO L1 progress=["+progress.join(" ; ")+"]");
            phase=3;return true;
        }
        if(phase==3){startLive("L2",true,true);phase=4;return true;}
        if(phase==4){
            if(busy("L2"))return true;
            releaseHold();
            const QByteArray now=bytesOf(liveTarget);
            verdict(now==liveOriginal && !boxes.isEmpty() && leftovers(liveTarget).isEmpty(),"L2 live export, confirmed but locked target restored",
                "identical="+QString::number(now==liveOriginal)+" boxes=["+boxes.join(" ; ")+"] leftovers=["+leftovers(liveTarget).join(",")+"] waitedMs="+QString::number(waitClock.elapsed())+" (expect 'Could not save frame' error box, identical, no .sfmold)");
            report("INFO L2 progress=["+progress.join(" ; ")+"]");
            phase=5;return true;
        }
        if(phase==5){startLive("L3",true,false);phase=6;return true;}
        if(phase==6){
            if(busy("L3"))return true;
            const QByteArray now=bytesOf(liveTarget);
            const int expect=18+16*16*3;
            const bool ok=now!=liveOriginal && now.size()==expect && now.at(2)==2 && uchar(now.at(12))==16 && uchar(now.at(14))==16 && boxes.isEmpty() && leftovers(liveTarget).isEmpty();
            verdict(ok,"L3 live export, confirmed target replaced",
                "size="+QString::number(now.size())+"/"+QString::number(expect)+" head="+hex(now)+" boxes=["+boxes.join(" ; ")+"] leftovers=["+leftovers(liveTarget).join(",")+"] status='"+statusBar()->currentMessage()+"' waitedMs="+QString::number(waitClock.elapsed())+" (expect 786 byte 16x16 TGA, no box, no leftovers)");
            QStringList all;for(const auto &p:QStringList(progress))all<<p;
            const bool seen=!all.isEmpty() && all.join(" ").contains("Movie Layoff Progress") && all.join(" ").contains("Cancel");
            verdict(seen,"L4 LayoffProgress shown during live export","seen=["+all.join(" ; ")+"] (expect title Movie Layoff Progress, WindowModal=1, 1 bar 0-100, Cancel)");
            phase=10;return true;
        }
        if(phase==10){
            releaseHold();
            layoffOverwrite.clear();
            if(snap){
                exportDimensions[0]=dim0;exportDimensions[1]=dim1;posterResolution=dpi0;exportLayout=layout0;exportVideoTarget=target0;
                exportWriteDepth=depth0;exportChosen[0]=chosen0;exportChosen[1]=chosen1;
            }
            settle.start();phase=11;return true;
        }
        if(phase==11){
            if(settle.elapsed()<400)return true;
            if(watch)watch->stop();
            QStringList visible;
            for(auto w:QApplication::topLevelWidgets())if(w->isVisible() && (qobject_cast<QDialog*>(w) || dynamic_cast<LayoffProgress*>(w)))visible<<(w->windowTitle().isEmpty()?QString(w->metaObject()->className()):w->windowTitle());
            auto mw=QApplication::activeModalWidget();
            auto pw=QApplication::activePopupWidget();
            verdict(!mw && !pw && visible.isEmpty() && !movie,"L5 no modal or progress left open","modal="+QString(mw?mw->windowTitle():"none")+" popup="+QString(pw?"yes":"none")+" visibleDialogs=["+visible.join(",")+"] movie="+QString::number(movie!=nullptr)+" boxesTotalLast=["+boxes.join(" ; ")+"]");
            report("DONE dir="+QDir::toNativeSeparators(sub)+" files=["+QDir(sub).entryList(QDir::Files).join(",")+"]");
            return false;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round286.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host286.lib').replace('qt_shell.obj','round286.obj').replace('sfm_widgets.dll','round286.dll').replace('sfm_widgets.map','round286.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round286.cpp > round286-build.log 2>&1 && link @round286.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round286.dll',dest)
  return True
 stage.modules=probe
 out=d/('round286-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST286']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH286']=width
 os.environ['PY286']=sys.executable
 fixture=Path(os.getenv('FRAME286',str(d/'round222-1797390542863996500/history.dmx')))
 os.environ['FRAME286']=str(fixture)
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','65']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round286.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
