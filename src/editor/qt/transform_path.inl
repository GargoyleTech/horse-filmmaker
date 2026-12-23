    // CQViewportArea::ShowManipulatorMenu 0x1a94f0. Samples live in world
    // space so moving the view and animating the pulse only reproject them.
    // CDmeTransformPath ctor 0x305480: 24 fps, Time Selection, flags 0x9c
    // (bookmarks, work camera, pulse, show; bumpers off). Show stays opt-in.
    struct PathDisplay {
        bool show=false,marks=true,pulse=true,bumpers=false;
        // Retail stops the Time Pulse while the movie plays; set by the editor.
        bool playing=false;
        int selection=1,rate=24,relative=1;
        QString id,error;
        void *dag=nullptr;
        int revision=-1,parentFrame=-1,headFrame=-1;
        bool headOk=false;
        float head[3]={};
        // Ctrl+middle-click plot point (BeginTimeScrub 0x1a7eb0, SetPathTarget
        // 0x1a1f10): the path follows a surface point on the nearest bone
        // control until the selection changes.
        QString target,targetSelected;
        QVector3D targetOffset,sampledOffset;
        bool sampledTarget=false;
        QVector<int> frames;
        QVector<float> xyz;
        QTimer timer;
        QElapsedTimer clock,sampled;
        qint64 cost=0;
    } trail;
public:
    void invalidateTransformPath(){trail.dag=nullptr;if(trail.show)update();}
    void setTransformPathPlaying(bool on){if(trail.playing==on)return;trail.playing=on;if(trail.show)update();}
    void installTransformPathMenu(QMenu *menu,QSettings &prefs,QString prefix){
        prefix+="/TransformPath/";
        auto toggle=[this,&prefs,prefix](QMenu *parent,QString title,QString key,bool *flag){
            auto action=parent->addAction(title);
            *flag=prefs.value(prefix+key,*flag).toBool();
            action->setCheckable(true);action->setChecked(*flag);
            connect(action,&QAction::toggled,this,[this,&prefs,prefix,key,flag](bool on){
                *flag=on;prefs.setValue(prefix+key,on);update();
            });
        };
        auto choice=[this,&prefs,prefix](QMenu *parent,QString title,QString key,int *field,QStringList labels,QList<int> values){
            auto sub=parent->addMenu(title);
            int saved=prefs.value(prefix+key,*field).toInt();
            if(values.contains(saved))*field=saved;
            auto group=new QActionGroup(sub);
            for(int i=0;i<values.size();++i){
                int value=values[i];
                auto action=sub->addAction(labels[i]);group->addAction(action);
                action->setCheckable(true);action->setChecked(value==*field);
                connect(action,&QAction::triggered,this,[this,&prefs,prefix,key,field,value]{
                    *field=value;prefs.setValue(prefix+key,value);invalidateTransformPath();
                });
            }
        };
        choice(menu,tr("Transform Path Duration"),"Selection",&trail.selection,{tr("Time Selection"),tr("Shot Timeframe")},{1,0});
        auto options=menu->addMenu(tr("Transform Path Options"));
        auto display=options->addMenu(tr("Display"));
        toggle(display,tr("Show Path"),"Show",&trail.show);
        toggle(display,tr("Bookmarks"),"Bookmarks",&trail.marks);
        toggle(display,tr("Time Pulse"),"Pulse",&trail.pulse);
        toggle(display,tr("Bumpers"),"Bumpers",&trail.bumpers);
        choice(options,tr("Units"),"Rate",&trail.rate,{"24 fps","12 fps","6 fps","3 fps"},{24,12,6,3});
        choice(options,tr("Relative To"),"Relative",&trail.relative,{tr("World"),tr("Work Camera")},{0,1});
        trail.timer.setSingleShot(true);
        connect(&trail.timer,&QTimer::timeout,this,[this]{update();});
        trail.clock.start();
    }
private:
    void paintTransformPath(QPainter &p,const HandleView &view){
        auto &t=trail;
        paintPlotPoint(p,view);
        if(!t.show || drag3d.active() || !(s.fps>0) || suppressedControls.contains(tools3d.selected))return;
        // Plotting is a Motion/Graph Editor action on the current shot: drop the
        // target when it leaves that context so the selection's path shows again.
        if(!t.target.isEmpty()){
            auto target=transforms.constFind(t.target);
            if(t.targetSelected!=tools3d.selected || target==transforms.cend() || target->shot!=s.shotId || !strip || strip->mode==0)
                t.target.clear();
        }
        const bool plotted=!t.target.isEmpty();
        auto it=transforms.constFind(plotted?t.target:tools3d.selected);
        if(it==transforms.cend() || it->shot!=s.shotId || !it->ref.dag)return;
        const float plotOffset[3]={t.targetOffset.x(),t.targetOffset.y(),t.targetOffset.z()};
        const float *offset=plotted?plotOffset:nullptr;
        auto key=s.uid(s.shotId);
        auto host=cameraGroups.value(key).host;
        if(!host.shot)return;
        int first=0,last=s.count-1,bounds[6];
        for(const auto &c:s.clips)if(!c.lane && c.id==key){
            first=qMax(0,c.begin);last=qMin(last,c.end-1);break;
        }
        // CDmeTransformPath::DoPaint 0x3071f0 / DrawSampleList 0x2ff9c0. No
        // time selection behaves like a fully infinite one (all hold).
        const bool hasTs=tools3d.timeline->mode==1 && tools3d.timeline->motionSelection(bounds);
        if(t.selection && tools3d.timeline->mode==1){
            if(!hasTs)return;
            first=qMax(first,bounds[0]);last=qMin(last,bounds[3]);
        }
        if(first>last)return;
        bool open[4]={true,true,true,true};
        if(hasTs){
            const auto range=tools3d.timeline->editingSelection();
            for(int i=0;i<4;++i)open[i]=range.ticks[i]==-2147483647 || range.ticks[i]==2147483647;
        }
        const bool infinite=open[0] && open[1] && open[2] && open[3];
        enum { HeadMark=1,LeftBumper,RightBumper,HoldBumper,HoldBox,BookMark };
        QMap<int,int> special;
        auto mark=[&](int f,int kind){if(f>=first && f<=last && !special.contains(f))special.insert(f,kind);};
        if(t.bumpers || infinite){
            if(!open[0])mark(bounds[0],LeftBumper);
            if(!open[3])mark(bounds[3],RightBumper);
            if(!open[1])mark(bounds[1],HoldBumper);
            if(!open[2] && bounds[1]!=bounds[2])mark(bounds[2],HoldBumper);
        }else if(hasTs && !open[1] && bounds[1]==bounds[2])mark(bounds[1],HoldBox);
        QSet<int> marks;
        if(t.marks){
            auto track=markTracks.constFind(key);
            if(track!=markTracks.cend())for(const auto &m:track->marks()){
                int f=track->frame(m.tick);
                if(f>=first && f<=last && marks.size()<4088)marks.insert(f);
            }
            if(t.bumpers || infinite)for(int f:marks)mark(f,BookMark);
        }
        QSet<int> samples=marks;
        samples<<first<<last;
        for(auto i=special.cbegin();i!=special.cend();++i)samples.insert(i.key());
        double interval=qMax(1.,s.fps/t.rate);
        int room=4096-int(samples.size());
        if(room>0){
            interval=qMax(interval,double(last-first)/(room+1));
            for(int i=1;i<=room && i*interval<last-first;++i)samples.insert(first+qRound(i*interval));
        }
        auto frames=samples.values();std::sort(frames.begin(),frames.end());
        int anchor=t.relative?s.frame:-1;
        const bool stale=t.dag!=it->ref.dag || t.id!=it.key() || t.frames!=frames || t.revision!=s.clipRevision ||
            t.sampledTarget!=plotted || (plotted && t.sampledOffset!=t.targetOffset);
        // Work Camera keys the path on the playhead's parent frame. While the
        // playhead moves, throttle those resamples to at most ~20% of paint
        // time (min 100 ms) and keep drawing the last path meanwhile.
        bool resample=stale;
        if(!stale && t.parentFrame!=anchor){
            const qint64 wait=qMax<qint64>(100,4*t.cost),waited=t.sampled.isValid()?t.sampled.elapsed():wait;
            if(waited>=wait)resample=true;
            else if(!t.timer.isActive())t.timer.start(int(wait-waited));
        }
        if(resample){
            t.dag=it->ref.dag;t.id=it.key();t.frames=frames;t.revision=s.clipRevision;t.parentFrame=anchor;
            t.sampledTarget=plotted;t.sampledOffset=t.targetOffset;
            t.xyz.resize(3*frames.size());
            t.sampled.start();
            const char *error=QtTransformPath(s.film,host.shot,t.dag,s.fps,frames.constData(),int(frames.size()),t.xyz.data(),t.relative,offset);
            t.cost=t.sampled.restart();
            t.error=error?QString::fromUtf8(error):QString();
            t.headFrame=-1;
        }
        // Playhead sample (DMETRANSFORMPATH_FLAG_CURTIME), cached apart from
        // the path so scrubbing does not resample the whole range.
        const int now=s.frame;
        bool headShown=false;float headXyz[3]={};
        if(t.error.isEmpty() && now>=first && now<=last){
            auto at=std::lower_bound(frames.cbegin(),frames.cend(),now);
            if(at!=frames.cend() && *at==now && t.parentFrame==anchor){
                const int i=int(at-frames.cbegin());
                for(int c=0;c<3;++c)headXyz[c]=t.xyz[3*i+c];
                headShown=true;
            }else{
                if(t.headFrame!=now){
                    t.headFrame=now;
                    t.headOk=!QtTransformPath(s.film,host.shot,t.dag,s.fps,&now,1,t.head,t.relative,offset);
                }
                headShown=t.headOk;
                for(int c=0;c<3;++c)headXyz[c]=t.head[c];
            }
        }
        p.save();
        if(!t.error.isEmpty()){
            auto area=view.area.adjusted(8,8,-8,-8);
            p.setPen(QColor(255,207,122));
            p.drawText(area,Qt::AlignLeft|Qt::AlignBottom|Qt::TextWordWrap,tr("Transform path: %1").arg(t.error));
            p.restore();return;
        }
        // SFM.TxFormPathTS* scheme defaults (ApplySchemeSettings, boxrocket.res).
        static const QColor faces[5]={{50,50,50},{140,140,140},{4,162,0},{140,140,140},{50,50,50}};
        static const QColor borders[5]={{100,100,100},{255,255,255},{18,255,0},{255,255,255},{100,100,100}};
        auto region=[&](int f){
            if(!hasTs)return 2;
            if(f<bounds[0])return 0;
            if(f<bounds[1])return 1;
            if(f>bounds[3])return 4;
            return f>bounds[2]?3:2;
        };
        // GetAmountForTime: only Time Selection duration fades by weight.
        auto amount=[&](int f)->float{
            if(!t.selection || !hasTs)return 1.f;
            switch(region(f)){
            case 1:return QtMotionFalloff(float(f-bounds[0])/qMax(1,bounds[1]-bounds[0]),motionDefaults.falloff[0]);
            case 3:return QtMotionFalloff(float(bounds[3]-f)/qMax(1,bounds[3]-bounds[2]),motionDefaults.falloff[1]);
            case 2:return 1.f;
            default:return 0.f;
            }
        };
        auto faded=[](QColor c,float a){c.setAlphaF(c.alphaF()*qBound(0.f,a,1.f));return c;};
        // The pulse head sweeps the drawn range in real time; samples in the
        // trailing 0.4 s widen their border toward flMaxBorder.
        const double span=qMax(1e-4,double(last-first)),oneFrame=s.fps/t.rate;
        const double headOfPulse=first+std::fmod(t.clock.elapsed()*.001*s.fps,span),tailOfPulse=headOfPulse-.4*s.fps;
        auto radius=[&](int f,float maxBorder){
            float border=1;
            if(t.pulse && !t.playing && f>=tailOfPulse && f<=headOfPulse){
                double scale=1,end=headOfPulse-oneFrame;
                if(headOfPulse-f>oneFrame)scale=end>tailOfPulse?qBound(0.,(f-tailOfPulse)/(end-tailOfPulse),1.):0.;
                border+=float((maxBorder-1)*scale);
            }
            return double(int(2+border-1));
        };
        QPointF previous;bool linked=false;
        for(int i=0;i<frames.size();++i){
            QPointF pt;int f=frames[i];
            if(!view.project(QVector3D(t.xyz[3*i],t.xyz[3*i+1],t.xyz[3*i+2]),pt)){linked=false;continue;}
            const float a=amount(f);
            if(linked && pt!=previous){
                p.setPen(QPen(faded(QColor(125,125,125,127),a),1));p.drawLine(previous,pt);
            }
            previous=pt;linked=true;
            const int r=region(f);
            p.setPen(QPen(faded(borders[r],a),1));p.setBrush(faded(faces[r],a));
            const double size=radius(f,4);
            p.drawEllipse(pt,size,size);
        }
        // Special samples draw on top in DoPaint's second DrawSampleList pass.
        auto draw=[&](int f,int kind,QPointF pt){
            QColor face,border;
            switch(kind){
            case HeadMark:face=QColor(80,130,235);border=QColor(100,150,255);break;
            case LeftBumper:face=Qt::black;border=QColor(255,255,0);break;
            case RightBumper:face=QColor(255,255,0);border=Qt::black;break;
            case HoldBumper:case HoldBox:face=QColor(4,162,0);border=QColor(18,255,0);break;
            default:break;
            }
            if(kind==BookMark){
                const double x=qRound(pt.x()),y=qRound(pt.y());
                p.setPen(Qt::NoPen);p.setBrush(QColor(128,196,255,128));
                p.drawConvexPolygon(QPolygonF{{x+3.5,y+13},{x+3.5,y+6.5},{x,y},{x-3.5,y+6.5},{x-3.5,y+13}});
            }else if(kind==HeadMark || kind==HoldBox){
                const double size=radius(f,kind==HeadMark?6:4);
                p.setPen(QPen(border,1));p.setBrush(face);p.drawEllipse(pt,size,size);
            }else{
                const QPoint c=pt.toPoint();
                p.setPen(QPen(border,1));p.setBrush(face);p.drawRect(QRect(c.x()-2,c.y()-2,4,4));
            }
        };
        if(headShown){
            QPointF pt;
            if(view.project(QVector3D(headXyz[0],headXyz[1],headXyz[2]),pt))draw(now,HeadMark,pt);
        }
        for(auto k=special.cbegin();k!=special.cend();++k){
            if(k.key()==now && headShown)continue;
            auto at=std::lower_bound(frames.cbegin(),frames.cend(),k.key());
            if(at==frames.cend() || *at!=k.key())continue;
            const int i=int(at-frames.cbegin());
            QPointF pt;
            if(view.project(QVector3D(t.xyz[3*i],t.xyz[3*i+1],t.xyz[3*i+2]),pt))draw(k.key(),k.value(),pt);
        }
        p.restore();
        if(t.pulse && !t.playing && last>first && !t.timer.isActive())t.timer.start(33);
    }
    // CQViewportArea drag state 7: Ctrl+middle-click or drag in the Motion or
    // Graph Editor (mousePressEvent viewport_area_r7g.cpp, BeginTimeScrub
    // 0x1a7eb0). Trace the puppet under the cursor, take the bone control whose
    // origin is nearest the hit and plot the path through that surface point.
    // Shift also moves that control's pivot to the hit (SetPivotFromWorld 0x1a16b0).
    bool plotting=false,plotPivot=false,plotPivotFailed=false;
    QString plotControl,plotPivotControl;
    QVector3D plotHit,plotPivotOffset;
    bool beginPlot(QMouseEvent *e){
        if(monitorOnly || !strip || strip->mode==0 || !hasHandles() || button!=Qt::NoButton ||
           previewButton!=Qt::NoButton || previewAnchor>=0 || drag3d.active() || plotting ||
           e->button()!=Qt::MiddleButton || !(e->modifiers()&Qt::ControlModifier) ||
           !imageRect().contains(e->pos()))return false;
        endScrub();setFocus();emit editScene();
        held.clear();fly=Fly{};hover.clear();hot=-1;
        plotting=true;plotPivot=e->modifiers().testFlag(Qt::ShiftModifier);plotPivotFailed=false;
        plotControl.clear();plotPivotControl.clear();
        plotPoint(e->pos());
        return true;
    }
    void endPlot(){
        if(!plotting)return;
        // Release only ends the drag. The plotted point stays on the path.
        plotting=false;plotControl.clear();QtEndSurfaceTrace();update();
    }
    void plotPoint(QPoint pos){
        if(!plotting || !hasHandles())return;
        const auto view=projection();
        if(!view.area.contains(pos))return;
        const auto dir=view.ray(pos);
        float eye[]={view.eye.x(),view.eye.y(),view.eye.z()},ray[]={dir.x(),dir.y(),dir.z()},hit[3],normal[3];
        int model=-1;
        if(!QtSurfaceTrace(eye,ray,nullptr,0,hit,normal,model) || model<0)return;
        const QVector3D point(hit[0],hit[1],hit[2]);
        QString best;float distance=0;
        for(const auto &h:worldHandles){
            auto t=transforms.constFind(h.id);
            if(h.kind>1 || t==transforms.cend() || t->shot!=s.shotId || t->model!=model || t->bone<-1 || !t->ref.dag ||
               suppressedControls.contains(h.id) || unpickableControls.contains(h.id))continue;
            const float d=(h.pivot-point).lengthSquared();
            if(best.isEmpty() || d<distance){best=h.id;distance=d;}
        }
        auto h=worldHandles.constFind(best);
        if(best.isEmpty() || h==worldHandles.cend())return;
        bool ok=false;
        const QVector3D local=h->worldBasis.inverted(&ok).mapVector(point-h->pivot);
        if(!ok || !qIsFinite(local.lengthSquared()))return;
        plotControl=best;plotHit=point;
        trail.target=best;trail.targetSelected=tools3d.selected;trail.targetOffset=local;
        if(plotPivot && !plotPivotFailed && (best!=plotPivotControl || local!=plotPivotOffset)){
            if(ScreenGizmo::setPivot(best,local)){plotPivotControl=best;plotPivotOffset=local;}
            else{plotPivotFailed=true;emit unavailableHandle(tr("This control has no editable pivot."));}
        }
        update();
    }
    // paintevent.cpp state 7: the plot control and its name in the bone
    // highlight color, with a marker on the traced surface point.
    // 3dmovetransformtool.cpp:971-1000 (sfm_showplotpointtriangle): 2 draws
    // each animation set puppet's wireframe in green (DrawWireFrameVGui), 1 the
    // traced triangle in red. Both are 2D and ignore depth, like the VGUI lines.
    void paintPlotTriangles(QPainter &p,const HandleView &view){
        const int mode=QtPlotPointTriangle();
        if(mode!=1 && mode!=2)return;
        p.save();
        p.setRenderHint(QPainter::Antialiasing,false);
        if(mode==2){
            QSet<int> models;
            for(const auto &t:transforms)if(t.shot==s.shotId && t.model>=0)models.insert(t.model);
            struct Sink {const HandleView *view;QVector<QLineF> lines;} sink{&view,{}};
            for(int model:models)QtSurfaceTriangles(model,&sink,[](void *ctx,const float *xyz,int count){
                auto &out=*static_cast<Sink*>(ctx);
                for(int i=0;i<count;++i){
                    QPointF pt[3];bool ok=true;
                    for(int c=0;c<3 && ok;++c)ok=out.view->project(QVector3D(xyz[9*i+3*c],xyz[9*i+3*c+1],xyz[9*i+3*c+2]),pt[c]);
                    if(!ok)continue;
                    for(int c=0;c<3;++c)out.lines.append(QLineF(pt[c],pt[(c+1)%3]));
                }
            });
            p.setPen(QPen(QColor(100,255,100),0));
            p.drawLines(sink.lines);
        }
        float corners[9];
        if(mode==1 && QtSurfaceTraceTriangle(corners)){
            QPointF pt[3];bool ok=true;
            for(int c=0;c<3 && ok;++c)ok=view.project(QVector3D(corners[3*c],corners[3*c+1],corners[3*c+2]),pt[c]);
            if(ok){
                p.setPen(QPen(QColor(255,0,0),0));
                for(int c=0;c<3;++c)p.drawLine(pt[c],pt[(c+1)%3]);
            }
        }
        p.restore();
    }
    void paintPlotPoint(QPainter &p,const HandleView &view){
        if(plotting)paintPlotTriangles(p,view);
        if(!plotting || plotControl.isEmpty())return;
        auto h=worldHandles.constFind(plotControl);
        if(h==worldHandles.cend())return;
        QtBoneStyle style;QtReadBoneStyle(style);
        const auto *c=style.color[QtBoneStyle::Highlight];
        const QColor color(c[0],c[1],c[2],c[3]);
        QPointF pivot,hit;
        p.save();
        const bool pivotShown=view.project(h->pivot,pivot),hitShown=view.project(plotHit,hit);
        p.setPen(QPen(color,1.5));
        if(pivotShown && hitShown)p.drawLine(pivot,hit);
        if(hitShown){p.setBrush(Qt::NoBrush);p.drawEllipse(hit,4.,4.);}
        if(pivotShown){
            p.setBrush(color);p.drawEllipse(pivot,3.,3.);
            const QString name=controlLabel?controlLabel(plotControl):h->name;
            p.setPen(color);p.drawText(pivot+QPointF(8,-6),name);
        }
        p.restore();
    }
