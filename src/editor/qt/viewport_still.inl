    // A picture of one viewport's camera frame at a size of its own, rendered
    // by the host next to the viewports. Saved images would otherwise have the
    // resolution of whatever size the panel happens to be. The request goes
    // out with QtPump and the picture comes back through QtPresent. The
    // receiver always gets an answer. A null image means there is none, and the
    // status bar already says why.
    struct ViewportStill{
        QSize size;
        QPointer<Viewport> panel;
        int frame=-1,shot=-1,id=0;
        bool work=false;
        QString light;
        std::function<void(const QImage &)> done;
        QElapsedTimer waiting,asked;
    } viewportStill;
    int stillCount=0;
    void captureStill(Viewport *panel,QSize size,std::function<void(const QImage &)> done){
        if(viewportStill.done){
            statusBar()->showMessage(tr("Still rendering the previous viewport image."),4000);return;
        }
        viewportStill.size=size;viewportStill.panel=panel;
        viewportStill.frame=s.frame;viewportStill.shot=s.shotId;viewportStill.id=++stillCount;
        viewportStill.work=panel->useWork;viewportStill.light=panel->lightId;
        viewportStill.done=std::move(done);viewportStill.waiting.start();
    }
    // Hand the picture over from the event loop. A receiver can open a dialog,
    // which must not run inside the host's render callback.
    void finishStill(const QImage &image){
        auto job=std::move(viewportStill);
        viewportStill=ViewportStill();
        if(!job.done)return;
        QTimer::singleShot(0,this,[done=std::move(job.done),image]{done(image);});
    }
    // ExportViewportImage (exportviewportimage_a1af0.cpp:55-57, 89-99) stretches
    // the displayed sample to the wanted size. Used when nothing can render.
    void finishStillFromView(){
        QImage image;
        if(viewportStill.panel)image=viewportStill.panel->gateImage();
        if(!image.isNull() && image.size()!=viewportStill.size)
            image=image.scaled(viewportStill.size,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        if(image.isNull())statusBar()->showMessage(tr("No viewport image is available."),5000);
        else editorWarning("viewport","The viewport image could not be rendered at its own size. The picture on screen was used instead.");
        finishStill(image);
    }
    bool stillCurrent()const{
        const auto panel=viewportStill.panel;
        return panel && panel->useWork==viewportStill.work && panel->lightId==viewportStill.light &&
            viewportStill.frame==s.frame && viewportStill.shot==s.shotId && !openRequested;
    }
    void requestStill(EditorRequest &r,bool idle){
        r.still=r.stillWidth=r.stillHeight=0;r.stillSecondary=false;
        if(!viewportStill.done)return;
        if(!stillCurrent()){
            finishStill(QImage());
            statusBar()->showMessage(tr("The viewport image was canceled because the view changed."),4000);
            return;
        }
        // An open dialog keeps the host from drawing. Do not count that time.
        if(viewportStill.asked.isValid() && viewportStill.asked.elapsed()>1000)viewportStill.waiting.restart();
        viewportStill.asked.start();
        // Without progress the host cannot draw this frame.
        if(!idle || viewportStill.waiting.elapsed()>15000){finishStillFromView();return;}
        // These need an ordinary redraw first.
        if(r.edgeClip || r.rebuildingThumbnail || r.frustumQuery)return;
        r.still=viewportStill.id;
        r.stillWidth=viewportStill.size.width();r.stillHeight=viewportStill.size.height();
        r.stillSecondary=viewportStill.panel==secondary;
        r.refine=true;r.stereoFlip=false;
    }
    void presentStill(const QImage &image,int frame,int pass,int total){
        if(!viewportStill.done || frame!=viewportStill.frame || !stillCurrent())return;
        viewportStill.waiting.restart();
        if(pass<total)return;
        // The backbuffer fallback has its own size.
        finishStill(image.size()==viewportStill.size?image:
            image.scaled(viewportStill.size,Qt::IgnoreAspectRatio,Qt::SmoothTransformation));
    }
    // Storyboard artwork: the camera's shape within 1280x720.
    QSize artworkSize()const{
        return QSizeF(viewport->cameraAspect(),1).scaled(1280,720,Qt::KeepAspectRatio).toSize();
    }
