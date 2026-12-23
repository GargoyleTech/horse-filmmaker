import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
# Round 316 (64-final): viewports render at their exact size on screen. Checks
# the image size for several panel shapes, one image shared at the larger size,
# two cameras at their own sizes, crop and fill showing the same camera frame,
# still images at a size of their own, an export that matches the viewport, and
# a burst of resizes. Set QT_SCALE_FACTOR=1.5 to cover fractional scaling.
hook=r"""
    static int stage316=0;
    auto path316=qEnvironmentVariable("SFM_TEST316");
    if(!path316.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path316+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        if(!window->probe316(stage316,report))return false;
        ++stage316;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host316.lib")
 assert src.count('    window->tick();')==1
 Path('round316.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe316(int stage,std::function<void(QString)> report){
        static int phase=0,step=0;static qint64 key=0,key2=0;
        static QElapsedTimer still,limit;static QImage kept,stillImage;static ViewFraming keptFraming;static QString target;
        static int canceled=0;
        static bool chosen0=false,chosen1=false,depth0=false;
        static QSize dim0,dim1;static int dpi0=300,layout0=0,target0=6;
        const QString dir=qEnvironmentVariable("SFM_TEST316");
        const float aspect=viewport->cameraAspect();
        auto verdict=[](bool ok){return ok?QString("PASS"):QString("FAIL");};
        auto text=[](QSize v){return QString("%1x%2").arg(v.width()).arg(v.height());};
        // What the host should have rendered for this panel alone.
        auto want=[&](Viewport *v){
            const auto a=v->surface();
            return FitCameraGate(a.width,a.height,aspect,a.fill);
        };
        auto size=[](const ViewFraming &f){return QSize(f.width,f.height);};
        auto matches=[&](Viewport *v,const ViewFraming &f){
            return v->frame.size()==size(f) && v->framing.gate.width==f.gate.width && v->framing.gate.height==f.gate.height &&
                v->framing.gate.x==f.gate.x && v->framing.gate.y==f.gate.y;
        };
        auto fit=[](Viewport *v,QSize wanted){auto w=v->window();w->resize(w->size()+wanted-v->size());};
        auto settled=[&](int quiet=1200){
            if(!limit.isValid())limit.start();
            const auto a=viewport->frame.cacheKey(),b=secondary->frame.cacheKey();
            if(a!=key || b!=key2 || !still.isValid()){key=a;key2=b;still.start();}
            if(still.elapsed()<quiet && limit.elapsed()<15000)return false;
            still.invalidate();limit.invalidate();return true;
        };
        auto shot=[&](Viewport *v,const QString &name){
            v->frame.save(dir+"/"+name+"-frame.png");v->grab().save(dir+"/"+name+"-widget.png");
        };
        auto difference=[](const QImage &left,const QImage &right,double *worst=nullptr){
            if(left.isNull() || left.size()!=right.size())return -1.;
            const QImage a=left.convertToFormat(QImage::Format_RGB888),b=right.convertToFormat(QImage::Format_RGB888);
            double sum=0,most=0;
            for(int y=0;y<a.height();++y)for(int x=0;x<a.width()*3;++x){
                const int d=qAbs(int(a.constScanLine(y)[x])-int(b.constScanLine(y)[x]));sum+=d;most=qMax(most,double(d));
            }
            if(worst)*worst=most;
            return sum/(3.*a.width()*a.height());
        };
        const QList<QSize> sizes={QSize(480,270),QSize(960,540),QSize(1501,843),QSize(700,700),QSize(1500,400),QSize(333,517)};
        if(phase==0){
            pause();
            viewport->cropAction->setChecked(true);secondary->cropAction->setChecked(true);
            viewport->thirdsAction->setChecked(false);viewport->safeAction->setChecked(false);
            workspace->movePage(PanelWorkspace::Primary,nullptr,PanelWorkspace::Float);
            fit(viewport,sizes[0]);phase=1;return true;
        }
        if(phase==1){
            if(!settled())return true;
            const auto expect=want(viewport);
            report(QString("CHECK size_%1: %2 widget=%3 ratio=%4 expect=%5 image=%6").arg(step).arg(verdict(matches(viewport,expect)))
                .arg(text(viewport->size())).arg(viewport->devicePixelRatioF()).arg(text(size(expect)),text(viewport->frame.size())));
            const auto layout=viewport->imageLayout(viewport->framing);
            report(QString("CHECK exact_%1: %2 image=%3,%4 %5x%6").arg(step).arg(verdict(layout.exact)).arg(layout.image.x()).arg(layout.image.y())
                .arg(layout.image.width()).arg(layout.image.height()));
            // Every image pixel must land unfiltered on one screen pixel.
            QImage painted(layout.area.size,QImage::Format_RGB888);painted.fill(Qt::black);
            {QPainter p(&painted);p.translate(-layout.area.offset);p.scale(layout.area.ratio,layout.area.ratio);
             viewport->paintImage(p,viewport->frame,viewport->framing);}
            double worst=0;const double mean=difference(painted.copy(layout.image.toRect()),viewport->frame,&worst);
            report(QString("CHECK unfiltered_%1: %2 mean=%3 worst=%4").arg(step).arg(verdict(mean==0)).arg(mean).arg(worst));
            // What the window really shows. Fractional scaling puts the panel
            // between physical pixels, which QWidget::grab does not reproduce.
            // Windows returns black for the part of a window below the monitor.
            const auto top=viewport->window();
            top->move(top->screen()->geometry().topLeft());
            top->repaint();
            const QImage screen=top->screen()->grabWindow(top->winId()).toImage();
            const QPointF at=QPointF(viewport->mapTo(top,QPoint()))*layout.area.ratio+layout.area.offset;
            const QImage seen=screen.copy(QRect(QPoint(qRound(at.x()),qRound(at.y())),layout.area.size)).copy(layout.image.toRect()).convertToFormat(QImage::Format_RGB888);
            const QImage sent=viewport->frame.convertToFormat(QImage::Format_RGB888);
            const QRectF monitor=top->screen()->geometry();
            const QPointF corner=QPointF(top->mapToGlobal(QPoint()))-monitor.topLeft();
            const int rows=qBound(0,int((monitor.height()-corner.y())*layout.area.ratio-at.y()-layout.image.y()),sent.height());
            const int columns=qBound(0,int((monitor.width()-corner.x())*layout.area.ratio-at.x()-layout.image.x()),sent.width());
            int off=0,edge=0;
            if(seen.size()==sent.size() && rows*2>=sent.height() && columns*2>=sent.width())for(int y=0;y<rows;++y)for(int x=0;x<columns;++x){
                bool same=true;
                for(int k=0;k<3;++k)same=same && qAbs(int(seen.constScanLine(y)[x*3+k])-int(sent.constScanLine(y)[x*3+k]))<=1;
                if(!same){++off;if(!x || !y || x==sent.width()-1 || y==sent.height()-1)++edge;}
            }else off=edge=-1;
            seen.save(dir+QString("/size%1-screen.png").arg(step));
            report(QString("CHECK on_screen_%1: %2 different=%3 of %4 border=%5 rows=%6/%7 columns=%8/%9").arg(step)
                .arg(verdict(off>=0 && off*50<rows*columns && edge<8)).arg(off).arg(rows*columns).arg(edge)
                .arg(rows).arg(sent.height()).arg(columns).arg(sent.width()));
            shot(viewport,QString("size%1").arg(step));
            if(++step<sizes.size()){fit(viewport,sizes[step]);return true;}
            fit(viewport,QSize(1100,400));phase=2;return true;
        }
        if(phase==2){ // Keep the cropped image, then fill the same panel.
            if(!settled())return true;
            kept=viewport->frame.copy();keptFraming=viewport->framing;shot(viewport,"crop-wide");
            viewport->cropAction->setChecked(false);phase=3;return true;
        }
        if(phase==3 || phase==5){
            if(!settled())return true;
            const QString name=phase==3?"wide":"tall";
            const auto expect=want(viewport);
            report(QString("CHECK fill_%1_covers_panel: %2 surface=%3x%4 image=%5 gate=%6,%7 %8x%9").arg(name,verdict(matches(viewport,expect) &&
                expect.width==viewport->surface().width && expect.height==viewport->surface().height)).arg(viewport->surface().width).arg(viewport->surface().height)
                .arg(text(viewport->frame.size())).arg(viewport->framing.gate.x).arg(viewport->framing.gate.y).arg(viewport->framing.gate.width).arg(viewport->framing.gate.height));
            double worst=0;const double mean=difference(viewport->gateImage(),kept,&worst);
            report(QString("CHECK fill_%1_same_camera_frame: %2 mean=%3 worst=%4").arg(name,verdict(mean>=0 && mean<1.5)).arg(mean).arg(worst));
            // The surroundings show the scene, not black bars.
            const auto &g=viewport->framing.gate;const QImage around=phase==3?viewport->frame.copy(0,0,g.x,viewport->frame.height()):viewport->frame.copy(0,0,viewport->frame.width(),g.y);
            QImage black(around.size(),QImage::Format_RGB888);black.fill(Qt::black);
            const double light=difference(around,black);
            report(QString("CHECK fill_%1_draws_outside: %2 mean=%3").arg(name,verdict(light>1)).arg(light));
            shot(viewport,"fill-"+name);
            viewport->gateImage().save(dir+"/fill-"+name+"-gate.png");kept.save(dir+"/fill-"+name+"-crop.png");
            if(phase==3){viewport->cropAction->setChecked(true);fit(viewport,QSize(500,800));phase=4;return true;}
            workspace->open(PanelWorkspace::Secondary);
            if(!viewport->sameCamera(secondary))secondary->toggleCamera();
            viewport->cropAction->setChecked(true);
            fit(viewport,QSize(480,270));fit(secondary,QSize(960,540));phase=6;return true;
        }
        if(phase==4){
            if(!settled())return true;
            kept=viewport->frame.copy();viewport->cropAction->setChecked(false);phase=5;return true;
        }
        if(phase==6){ // One camera: both panels use the larger image.
            if(!settled())return true;
            const auto large=want(secondary);
            report(QString("CHECK shared_uses_larger: %1 same=%2 shared=%3 primary=%4 secondary=%5 expect=%6")
                .arg(verdict(viewport->sameCamera(secondary) && viewport->framing.shared && matches(viewport,large) && matches(secondary,large)))
                .arg(int(viewport->sameCamera(secondary))).arg(int(viewport->framing.shared)).arg(text(viewport->frame.size()),text(secondary->frame.size()),text(size(large))));
            // A cropped small panel next to a filled large one.
            secondary->cropAction->setChecked(false);fit(secondary,QSize(1000,420));phase=7;return true;
        }
        if(phase==7){
            if(!settled())return true;
            const auto large=want(secondary);
            const bool cropped=viewport->imageLayout(viewport->framing).visible==viewport->imageLayout(viewport->framing).gate;
            report(QString("CHECK shared_crop_and_fill: %1 shared=%2 primary=%3 secondary=%4 expect=%5 cropped=%6")
                .arg(verdict(viewport->framing.shared && cropped && matches(viewport,large) && matches(secondary,large)))
                .arg(int(viewport->framing.shared)).arg(text(viewport->frame.size()),text(secondary->frame.size()),text(size(large))).arg(int(cropped)));
            shot(viewport,"shared-crop");shot(secondary,"shared-fill");
            secondary->toggleCamera();phase=8;return true;
        }
        if(phase==8){ // Two cameras: each panel has its own image.
            if(!settled())return true;
            report(QString("CHECK distinct_own_sizes: %1 primary=%2 secondary=%3").arg(verdict(!viewport->sameCamera(secondary) &&
                matches(viewport,want(viewport)) && matches(secondary,want(secondary)))).arg(text(viewport->frame.size()),text(secondary->frame.size())));
            shot(viewport,"distinct-shot");shot(secondary,"distinct-work");
            stillImage=QImage();
            // The second request is identical and arrives as soon as the first is done.
            captureStill(viewport,QSize(1280,720),[this](const QImage &first){
                captureStill(viewport,QSize(1280,720),[first](const QImage &image){
                    stillImage=image==first?image:QImage(1,1,QImage::Format_RGB888);
                });
            });
            limit.start();phase=9;return true;
        }
        if(phase==9){
            if(stillImage.isNull() && limit.elapsed()<30000)return true;
            stillImage.save(dir+"/still.png");limit.invalidate();
            report(QString("CHECK still_twice: %1 image=%2 viewport=%3").arg(verdict(stillImage.size()==QSize(1280,720) && matches(viewport,want(viewport))))
                .arg(text(stillImage.size()),text(viewport->frame.size())));
            // Another camera in the panel must cancel the picture, not end up in it.
            canceled=0;
            captureStill(viewport,QSize(1280,720),[](const QImage &image){canceled=image.isNull()?1:2;});
            viewport->toggleCamera();limit.start();phase=14;return true;
        }
        if(phase==14){
            if(!canceled && limit.elapsed()<5000)return true;
            report(QString("CHECK still_canceled_by_camera: %1 result=%2").arg(verdict(canceled==1)).arg(canceled));
            limit.invalidate();viewport->toggleCamera();
            secondary->toggleCamera();secondary->cropAction->setChecked(true);step=0;phase=10;return true;
        }
        if(phase==10){ // Size changes on every tick, as in a border drag.
            static qint64 slowest=0,last=0;static int images=0;
            if(!step){limit.start();last=0;}
            else{
                const qint64 now=limit.elapsed();slowest=qMax(slowest,now-last);last=now;
                if(viewport->frame.cacheKey()!=key){key=viewport->frame.cacheKey();++images;}
                if(step==89){
                    report(QString("INFO resize ticks=89 ms=%1 slowest_tick_ms=%2 images=%3").arg(now).arg(slowest).arg(images));
                    limit.invalidate();
                }
            }
            fit(viewport,QSize(400+(step*37)%700,250+(step*53)%400));
            if(step%7==3)viewport->cropAction->toggle();
            if(++step<90)return true;
            viewport->cropAction->setChecked(true);fit(viewport,QSize(960,540));fit(secondary,QSize(480,270));phase=11;return true;
        }
        if(phase==11){
            if(!settled(2500))return true;
            report(QString("CHECK resize_burst: %1 image=%2 expect=%3").arg(verdict(matches(viewport,want(viewport))))
                .arg(text(viewport->frame.size()),text(size(want(viewport)))));
            kept=viewport->frame.copy();
            report(QString("CHECK still_matches_viewport_scale: %1 mean=%2").arg(verdict(difference(stillImage.scaled(kept.size(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation),kept)<4))
                .arg(difference(stillImage.scaled(kept.size(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation),kept)));
            readExportSizes();dim0=exportDimensions[0];dim1=exportDimensions[1];dpi0=posterResolution;layout0=exportLayout;
            target0=exportVideoTarget;depth0=exportWriteDepth;chosen0=exportChosen[0];chosen1=exportChosen[1];
            target=ImageSequence(dir+"/export.png",false,0).name(s.frame);
            layoffOverwrite.clear();pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
            beginMovie(dir+"/export.png",s.frame,s.frame+1,false,false,kept.width(),kept.height(),false,0,0,false,MovieEncoding());
            limit.start();phase=12;return true;
        }
        if(phase==12){
            if(movie && limit.elapsed()<30000)return true;
            if(movie){finishMovie(QString("probe316 timeout"));return true;}
            limit.invalidate();
            kept.save(dir+"/preview.png");
            const QImage out(target);double worst=0;const double mean=difference(kept,out,&worst);
            report(QString("CHECK preview_matches_export: %1 mean=%2 worst=%3 export=%4").arg(verdict(mean>=0 && mean<2)).arg(mean).arg(worst).arg(text(out.size())));
            exportDimensions[0]=dim0;exportDimensions[1]=dim1;posterResolution=dpi0;exportLayout=layout0;
            exportVideoTarget=target0;exportWriteDepth=depth0;exportChosen[0]=chosen0;exportChosen[1]=chosen1;
            phase=13;return true;
        }
        if(phase==13){ // The viewports get their memory back after an export.
            if(!settled())return true;
            report(QString("CHECK after_export: %1 image=%2").arg(verdict(matches(viewport,want(viewport)))).arg(text(viewport->frame.size())));
            report("DONE");return false;
        }
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round316.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host316.lib').replace('qt_shell.obj','round316.obj').replace('sfm_widgets.dll','round316.dll').replace('sfm_widgets.map','round316.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round316.cpp > round316-build.log 2>&1 && link @round316.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round316.dll',dest)
  return True
 stage.modules=probe
 out=d/('round316-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST316']=str(out)
 fixture=Path(os.getenv('FRAME316',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start',os.getenv('START316','160'),'--silent','--timeout','180']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round316.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
