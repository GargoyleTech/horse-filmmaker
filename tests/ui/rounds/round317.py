import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
# Round 317 (64-final): the other cameras and render modes in a filled viewport,
# and the still images that Storyboard asks for. Checks that handles project to
# the same place in the camera frame with and without cropping, the work camera,
# a light view, lighting off, thumbnail and stereo flip sizes, and that filling
# the storyboard yields as soon as the user seeks or plays. Uses mtt_heavy.
hook=r"""
    static int stage317=0;
    auto path317=qEnvironmentVariable("SFM_TEST317");
    if(!path317.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path317+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        if(!window->probe317(stage317,report))return false;
        ++stage317;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host317.lib")
 assert src.count('    window->tick();')==1
 Path('round317.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe317(int stage,std::function<void(QString)> report){
        static int phase=0,step=0,flips=0,wrong=0,head=0,files=0;static qint64 key=0;
        static QElapsedTimer still,limit;static QImage scene,lit,work;static ViewFraming sceneFraming;
        static QList<QPointF> cropped;static bool refined=false;static QSet<qint64> images;
        static QString light;
        const QString dir=qEnvironmentVariable("SFM_TEST317");
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto text=[](QSize v){return QString("%1x%2").arg(v.width()).arg(v.height());};
        auto fit=[](Viewport *v,QSize wanted){auto w=v->window();w->resize(w->size()+wanted-v->size());};
        auto settled=[&](int quiet=1200){
            if(!limit.isValid())limit.start();
            const auto a=viewport->frame.cacheKey();
            if(a!=key || !still.isValid()){key=a;still.start();}
            if(still.elapsed()<quiet && limit.elapsed()<15000)return false;
            still.invalidate();limit.invalidate();return true;
        };
        // One image pixel per screen pixel, and the picture reaches every edge.
        auto covers=[&]{
            const auto l=viewport->imageLayout(viewport->framing);
            return l.exact && l.image.topLeft()==QPointF() && l.image.size()==QSizeF(l.area.size);
        };
        auto difference=[](const QImage &left,const QImage &right){
            if(left.isNull() || left.size()!=right.size())return -1.;
            const QImage a=left.convertToFormat(QImage::Format_RGB888),b=right.convertToFormat(QImage::Format_RGB888);
            double sum=0;
            for(int y=0;y<a.height();++y)for(int x=0;x<a.width()*3;++x)sum+=qAbs(int(a.constScanLine(y)[x])-int(b.constScanLine(y)[x]));
            return sum/(3.*a.width()*a.height());
        };
        auto shot=[&](const QString &name){viewport->frame.save(dir+"/"+name+"-frame.png");viewport->grab().save(dir+"/"+name+"-widget.png");};
        // Points in front of the camera, as fractions of the camera's frame.
        auto places=[&](double *ray){
            QList<QPointF> out;const HandleView v=viewport->projection();const QRectF gate=viewport->gateRect();*ray=0;
            for(int i=0;i<9;++i){
                const QVector3D p=v.eye+v.f*400+v.r*float((i%3-1)*90)+v.u*float((i/3-1)*50);
                QPointF at;if(!v.project(p,at))continue;
                out<<QPointF((at.x()-gate.x())/gate.width(),(at.y()-gate.y())/gate.height());
                *ray=qMax(*ray,double((v.ray(at)-(p-v.eye).normalized()).length()));
            }
            return out;
        };
        auto artwork=[&]{return QDir(s.file+".boards").entryList({"*.png"},QDir::Files).size();};
        auto board=[&]{return findChild<QDialog*>("ShotStoryboard");};
        auto filling=[&]{
            for(auto b:board()->findChildren<QPushButton*>())if(b->text().startsWith(tr("Stop (%1 left)").left(5)))return true;
            return false;
        };
        static QElapsedTimer total;static int shown=-1;
        if(!total.isValid())total.start();
        if(phase!=shown){shown=phase;report(QString("INFO phase %1 at %2 ms").arg(phase).arg(total.elapsed()));}
        if(phase==0){
            pause();viewport->thirdsAction->setChecked(false);viewport->safeAction->setChecked(false);
            workspace->movePage(PanelWorkspace::Primary,nullptr,PanelWorkspace::Float);
            viewport->cropAction->setChecked(true);if(viewport->useWork)viewport->toggleCamera();
            refined=progressiveRefinementOn();
            phase=1;return true;
        }
        if(phase==1){fit(viewport,QSize(900,506));phase=2;return true;}
        if(phase==2){ // Handles in a cropped viewport.
            if(!settled())return true;
            double ray=0;cropped=places(&ray);
            report(QString("CHECK crop_projection: %1 points=%2 ray=%3").arg(verdict(cropped.size()==9 && ray<1e-4)).arg(cropped.size()).arg(ray));
            viewport->cropAction->setChecked(false);fit(viewport,QSize(1000,420));phase=3;return true;
        }
        if(phase==3){
            if(!settled())return true;
            double ray=0,worst=0;const auto filled=places(&ray);
            for(int i=0;i<qMin(filled.size(),cropped.size());++i)worst=qMax(worst,QLineF(filled[i],cropped[i]).length());
            report(QString("CHECK fill_projection: %1 points=%2 ray=%3 worst=%4").arg(verdict(filled.size()==9 && ray<1e-4 && worst<.002)).arg(filled.size()).arg(ray).arg(worst));
            scene=viewport->frame;sceneFraming=viewport->framing;shot("scene");
            viewport->copyAndUseWork();phase=4;return true;
        }
        if(phase==4){ // The work camera copied from the scene camera.
            if(!settled())return true;
            work=viewport->frame;shot("work");
            report(QString("INFO refinement=%1 work redrawn=%2").arg(int(refined)).arg(int(work.cacheKey()!=scene.cacheKey())));
            const double mean=difference(scene,work);
            if(step)report(QString("CHECK work_moved: %1 mean=%2").arg(verdict(covers() && mean>2)).arg(mean));
            else report(QString("CHECK work_fill: %1 image=%2 mean=%3").arg(verdict(viewport->useWork && covers() && mean>=0 && mean<12)).arg(text(work.size())).arg(mean));
            // Move it, so the picture cannot be the scene camera's.
            if(!step){step=1;workPose.yaw+=15;++s.revision;return true;}
            for(const auto &l:lights)if(l.shot==s.uid(s.shotId)){
                viewport->lookThrough(l.id);
                if(!viewport->lightId.isEmpty()){light=l.id;break;}
            }
            phase=5;return true;
        }
        if(phase==5){
            if(!light.isEmpty() && !settled())return true;
            shot("light");
            if(light.isEmpty())report("CHECK light_fill: SKIP no light in this shot");
            else{
                const auto l=viewport->imageLayout(viewport->framing);
                report(QString("CHECK light_fill: %1 image=%2 gate=%3 changed=%4").arg(verdict(!viewport->lightId.isEmpty() && l.exact && difference(work,viewport->frame)!=0))
                    .arg(text(viewport->frame.size()),text(QSize(viewport->framing.gate.width,viewport->framing.gate.height))).arg(difference(work,viewport->frame)));
            }
            viewport->showScene();phase=6;return true;
        }
        if(phase==6){
            if(!settled())return true;
            const double mean=difference(scene,viewport->frame);
            report(QString("CHECK scene_restored: %1 mean=%2").arg(verdict(!viewport->overrideView() && mean>=0 && mean<.5)).arg(mean));
            lightingAction->setChecked(false);phase=7;return true;
        }
        if(phase==7){
            if(!settled())return true;
            lit=viewport->frame;shot("unlit");
            const double mean=difference(scene,lit);
            report(QString("CHECK lighting_off_fill: %1 image=%2 mean=%3").arg(verdict(covers() && mean>1)).arg(text(lit.size())).arg(mean));
            lightingAction->setChecked(true);
            toggleProgressiveRefinement(false);stereoFlip->setChecked(true);
            flips=wrong=0;images.clear();limit.start();phase=8;return true;
        }
        if(phase==8){ // Both eyes at the exact size, one after the other.
            if(limit.elapsed()<3000){
                const auto k=viewport->frame.cacheKey();
                if(limit.elapsed()>800 && !images.contains(k)){
                    images.insert(k);++flips;if(!covers())++wrong;
                    if(flips==1)lit=viewport->frame;
                    if(flips==2){shot("stereo");head=qRound(1000*difference(lit,viewport->frame));}
                }
                return true;
            }
            report(QString("CHECK stereo_flip_fill: %1 images=%2 wrong=%3 eyes_differ=%4").arg(verdict(flips>4 && !wrong && head>0)).arg(flips).arg(wrong).arg(head/1000.));
            stereoFlip->setChecked(false);toggleProgressiveRefinement(refined);limit.invalidate();
            phase=9;return true;
        }
        if(phase==9){
            if(!settled())return true;
            const double mean=difference(scene,viewport->frame);
            report(QString("CHECK modes_restored: %1 mean=%2").arg(verdict(mean>=0 && mean<.5)).arg(mean));
            // Refined pictures take several ticks, which leaves time to interrupt them.
            toggleProgressiveRefinement(true);
            QDir(s.file+".boards").removeRecursively();
            head=s.frame;showStoryboard();QMetaObject::invokeMethod(board(),"fillMissing");
            limit.start();phase=10;return true;
        }
        if(phase==10){ // Three shots, then the user seeks away.
            if(artwork()<3 && limit.elapsed()<60000)return true;
            files=artwork();
            bool sized=files>0;
            for(const auto &f:QDir(s.file+".boards").entryList({"*.png"},QDir::Files))sized=sized && QImage(s.file+".boards/"+f).size()==artworkSize();
            report(QString("CHECK storyboard_fill: %1 pictures=%2 size=%3 viewport=%4 ms=%5").arg(verdict(files>=3 && sized))
                .arg(files).arg(text(artworkSize()),text(viewport->frame.size())).arg(limit.elapsed()));
            limit.start();phase=11;return true;
        }
        if(phase==11){
            if(!viewportStill.done && limit.elapsed()<10000)return true;
            report(QString("INFO seek while still renders=%1").arg(int(bool(viewportStill.done))));
            files=artwork();head=s.frame>100?s.frame-37:s.frame+37;seek(head);
            limit.start();phase=12;return true;
        }
        if(phase==12){
            if(limit.elapsed()<2500)return true;
            report(QString("CHECK storyboard_yields_to_seek: %1 frame=%2 expect=%3 filling=%4 new=%5")
                .arg(verdict(s.frame==head && !filling() && artwork()==files)).arg(s.frame).arg(head).arg(int(filling())).arg(artwork()-files));
            QMetaObject::invokeMethod(board(),"fillMissing");limit.start();phase=13;return true;
        }
        if(phase==13){
            if(!viewportStill.done && limit.elapsed()<10000)return true;
            report(QString("INFO play while still renders=%1").arg(int(bool(viewportStill.done))));
            files=artwork();startShuttle(8);limit.start();phase=14;return true;
        }
        if(phase==14){
            if(limit.elapsed()<1500)return true;
            report(QString("CHECK storyboard_yields_to_play: %1 running=%2 filling=%3 new=%4")
                .arg(verdict(running && !filling() && artwork()==files)).arg(int(running)).arg(int(filling())).arg(artwork()-files));
            pause();board()->hide();toggleProgressiveRefinement(refined);viewport->cropAction->setChecked(true);
            report("DONE");return false;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round317.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host317.lib').replace('qt_shell.obj','round317.obj').replace('sfm_widgets.dll','round317.dll').replace('sfm_widgets.map','round317.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round317.cpp > round317-build.log 2>&1 && link @round317.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round317.dll',dest)
  return True
 stage.modules=probe
 out=d/('round317-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST317']=str(out)
 fixture=Path(os.getenv('FRAME317',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start',os.getenv('START317','1650'),'--silent','--timeout','180']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round317.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
