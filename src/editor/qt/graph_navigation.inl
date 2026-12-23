    // Retail CQGraphEditorView mousePressEvent (0xd3810), UpdateDragAxis
    // (0xcb3d0) and Manipulate (0xcb6e0). Only the current gesture overrides
    // the selected tool. Preview against the original keys on every event.
public:
    enum GraphTool { GraphSelect,GraphMove,GraphPan,GraphScale,GraphZoom };
    int graphTool()const{return primaryGraphTool;}
    bool graphToolActive()const{return nav.button!=Qt::NoButton;}
    void setGraphTool(int tool){
        if(tool<GraphSelect || tool>GraphZoom || tool==primaryGraphTool)return;
        graphToolCancel();primaryGraphTool=tool;unsetCursor();
        // A Q/W/E/R/T shortcut changes the tool without a mouse move.
        const QPoint here=mapFromGlobal(QCursor::pos());
        if(mode==2 && tool!=GraphSelect && underMouse() && here.x()>=gutter && graphCanvas(here.y()))
            setCursor(graphToolCursor(tool,0));
        update();
    }
private:
    int primaryGraphTool=GraphSelect;
    struct GraphGesture {
        int op=GraphSelect,axis=0;
        Qt::MouseButton button=Qt::NoButton;
        QPoint origin,pointer;
        int left=0,span=1,frame=0;
        float low=0,high=1;
        bool scrub=false;
        // Retail m_b1c/m_b1d (UpdateInputState 0xd35b0): releasing the Alt
        // or Ctrl that started the gesture ends it at once.
        Qt::KeyboardModifiers required;
        QString status;
    } nav;
    // Retail keyPressEvent/keyReleaseEvent (graph_editor_view.cpp) feed
    // UpdateInputState. A filter on this widget keeps timeline.h untouched.
    struct GraphKeyWatch:QObject{
        Timestrip *view;
        explicit GraphKeyWatch(Timestrip *v):QObject(v),view(v){}
        bool eventFilter(QObject *o,QEvent *e)override{
            if(o==view && (e->type()==QEvent::KeyPress || e->type()==QEvent::KeyRelease))
                view->graphModifierKey(static_cast<QKeyEvent*>(e));
            return false;
        }
    };
    QObject *graphKeyWatch=nullptr;
    void watchGraphKeys(){
        if(graphKeyWatch)return;
        graphKeyWatch=new GraphKeyWatch(this);installEventFilter(graphKeyWatch);
    }
    // CreateCursors (0xcf670) cursors 7-9, default hot spot, and
    // UpdateInputState's m_nSelectMode: Ctrl+Alt add, Alt remove, Ctrl toggle.
    static QCursor graphSelectCursor(Qt::KeyboardModifiers mods){
        static const QCursor *images=[]{
            static const char *names[]={"sfm_select_add","sfm_select_remove","sfm_select_toggle"};
            auto list=new QCursor[3];
            for(int i=0;i<3;++i){
                QPixmap image(QString("tools:images/cursors/%1.png").arg(names[i]));
                list[i]=image.isNull()?QCursor(Qt::ArrowCursor):QCursor(image);
            }
            return list;
        }();
        const bool ctrl=mods&Qt::ControlModifier,alt=mods&Qt::AltModifier;
        const int selectMode=alt?(ctrl?1:2):ctrl?3:0;
        return selectMode?images[selectMode-1]:QCursor(Qt::ArrowCursor);
    }
    // GetCurrentCursor (0xcb910) for the Select tool while idle. Keys and
    // tangents keep their x64 hover cursor.
    bool graphSelectHover(QPoint p,Qt::KeyboardModifiers mods,Qt::MouseButtons buttons){
        if(mode!=2 || primaryGraphTool!=GraphSelect || buttons!=Qt::NoButton || graphToolActive() ||
           drag || box || panning || scrubbing || dragMark>=0 ||
           p.x()<gutter || !graphCanvas(p.y()) || markHit(p)>=0)return false;
        if(curve){
            int t;
            if(hitTangent(p).side || (multi()?rowAt(p,t)!=nullptr:nearestKey(p,t)))return false;
        }
        setCursor(graphSelectCursor(mods));return true;
    }
    // A modifier key press or release re-runs the input at the current
    // pointer, as retail UpdateInputState does from the key events.
    void graphModifierKey(QKeyEvent *e){
        const int k=e->key();
        if(mode!=2 || e->isAutoRepeat() || (k!=Qt::Key_Control && k!=Qt::Key_Alt && k!=Qt::Key_Shift))return;
        const QPoint p=mapFromGlobal(QCursor::pos());
        const Qt::MouseButtons buttons=QApplication::mouseButtons();
        QMouseEvent replay(QEvent::MouseMove,QPointF(p),QPointF(QCursor::pos()),Qt::NoButton,buttons,e->modifiers());
        if(graphToolActive()){
            graphToolMove(&replay);
            if(!graphToolActive() && underMouse())graphSelectHover(p,e->modifiers(),Qt::NoButton);
            return;
        }
        if(curve && (drag || box)){
            if(box)setCursor(graphSelectCursor(e->modifiers()));
            moveKeys(&replay);return;
        }
        if(underMouse())graphSelectHover(p,e->modifiers(),buttons);
    }
    // The timeline stores whole frames. Preserve the fractional wheel
    // range between events so gentle trackpad input can still zoom in.
    double wheelSpan=0;
    int wheelLeft=-1,wheelWidth=-1,wheelFrame=-1;
    // CQGraphEditorView::CreateCursors (0xcf670) and GetCurrentCursor
    // (0xcb910): Move uses the standard size cursors, Pan the sfm_move
    // images, Scale sfm_scale and Zoom sfm_magnify. An axis-locked
    // gesture (retail m_n16c 2/3, x64 nav.axis 2/3) shows the
    // horizontal or vertical variant. Allocated once, as retail does.
    static QCursor graphToolCursor(int op,int axis){
        static const QCursor *images=[]{
            static const char *names[]={"sfm_move","sfm_move_horizontal","sfm_move_vertical",
                "sfm_scale_all","sfm_scale_horizontal","sfm_scale_vertical",
                "sfm_magnify","sfm_zoom_horizontal","sfm_zoom_vertical"};
            auto list=new QCursor[9];
            for(int i=0;i<9;++i){
                QPixmap image(QString("tools:images/cursors/%1.png").arg(names[i]));
                list[i]=image.isNull()?QCursor(i%3==1?Qt::SizeHorCursor:i%3==2?Qt::SizeVerCursor:Qt::SizeAllCursor):QCursor(image);
            }
            return list;
        }();
        const int variant=axis==2?1:axis==3?2:0;
        switch(op){
        case GraphMove:return QCursor(variant==1?Qt::SizeHorCursor:variant==2?Qt::SizeVerCursor:Qt::SizeAllCursor);
        case GraphPan:return images[variant];
        case GraphScale:return images[3+variant];
        case GraphZoom:return images[6+variant];
        default:return QCursor(Qt::ArrowCursor);
        }
    }
    // Retail sets the view cursor from the toolbar mode while idle. Keys
    // and tangents keep their x64 hover tooltip and size cursor.
    bool graphToolHover(QMouseEvent *e){
        if(mode==2)watchGraphKeys();
        if(mode==2 && primaryGraphTool==GraphSelect && (e->modifiers()&(Qt::ControlModifier|Qt::AltModifier))){
            if(!graphSelectHover(e->pos(),e->modifiers(),e->buttons()))return false;
            setToolTip(e->y()<28?rulerText(at(e->x()),false):s.time(at(e->x())));
            e->accept();return true;
        }
        if(mode!=2 || primaryGraphTool==GraphSelect || e->buttons()!=Qt::NoButton ||
           drag || box || panning || scrubbing || dragMark>=0 ||
           e->position().x()<gutter || !graphCanvas(e->position().y()) || markHit(e->pos())>=0)return false;
        if(curve){
            int t;
            if(hitTangent(e->pos()).side || (multi()?rowAt(e->pos(),t)!=nullptr:nearestKey(e->pos(),t)))return false;
        }
        setCursor(graphToolCursor(primaryGraphTool,0));
        setToolTip(QString());
        e->accept();return true;
    }
    void resetGraphToolGesture(){nav=GraphGesture();wheelSpan=0;}
    QString graphToolStatus()const{return validMove?nav.status:tr("   Cannot place keys here");}
    void zoomGraphTime(double factor,bool wheel=false){
        // ZoomTimeAbout_d6470 pivots around the playhead. ScaleAboutTime
        // clamps only seconds per pixel, so the view may pass the movie ends.
        const double limit=maxTimeSpan();
        if(wheel && wheelLeft==left && wheelWidth==span && wheelFrame==s.frame && wheelSpan>0)
            wheelSpan=qBound(1.,factor*wheelSpan,limit);
        else wheelSpan=wheel?qBound(1.,factor*span,limit):0.;
        int size=boundSpan(wheel?wheelSpan:factor*span);
        left=boundLeft(s.frame-(s.frame-left)*double(size)/span,size);
        span=size;
        if(wheel){wheelLeft=left;wheelWidth=span;wheelFrame=s.frame;}
    }
    void zoomGraphValue(double factor,int py){
        double frac=qBound(0.,double(py-graphValueTop())/graphScaleHeight(),1.);
        double pivot=high*(1.-frac)+low*frac;
        double range=qBound(.00001,(double(high)-low)*factor,1.e12);
        float lo=float(pivot-(1.-frac)*range),hi=float(pivot+frac*range);
        if(qIsFinite(lo) && qIsFinite(hi) && hi>lo){low=lo;high=hi;}
    }
    bool graphToolWheel(QWheelEvent *e){
        if(mode!=2)return false;
        if(!graphCanvas(e->position().y())){
            // The time strips forward the wheel to ITimeStripInterface slot
            // 10 (0xd6610): time zoom about the playhead, any modifiers,
            // instead of the Clip Editor's pointer-anchored ruler zoom.
            e->accept();
            if(drag || box || graphToolActive() || scrubbing || panning || dragMark>=0)return true;
            const int angle=e->angleDelta().y();
            const double delta=angle?angle:e->pixelDelta().y()*3.0;
            if(delta){zoomGraphTime(std::pow(1.001,-delta),true);update();}
            return true;
        }
        e->accept();
        if(drag || box || graphToolActive())return true;
        // CQGraphEditorView::wheelEvent (0xd0030) zooms value around the
        // cursor with Ctrl or Alt and time around the playhead without Ctrl.
        // Qt can deliver fractions of a notch or pixel-only scroll input.
        const int angle=e->angleDelta().y();
        const double steps=angle?angle/120.0:e->pixelDelta().y()/40.0;
        if(!steps)return true;
        const bool ctrl=e->modifiers()&Qt::ControlModifier;
        if(ctrl || (e->modifiers()&Qt::AltModifier))
            zoomGraphValue(std::pow(1.1,-steps),e->position().toPoint().y());
        if(!ctrl)zoomGraphTime(std::pow(1.001,-120.0*steps),true);
        update();return true;
    }
    int graphOperation(Qt::MouseButton button,Qt::KeyboardModifiers mods)const{
        if(button==Qt::RightButton){
            if(mods&Qt::AltModifier)return GraphZoom;
            if(mods&Qt::ControlModifier)return GraphScale;
        }
        if(button==Qt::MiddleButton){
            if(mods&Qt::AltModifier)return GraphPan;
            return primaryGraphTool==GraphScale?GraphScale:GraphMove;
        }
        return button==Qt::LeftButton?primaryGraphTool:GraphSelect;
    }
    bool graphToolPress(QMouseEvent *e){
        if(mode==2)watchGraphKeys();
        // mousePressEvent 0xd3810 feeds a press during an input to
        // UpdateInputState, which can switch an Alt gesture's operation.
        if(graphToolActive() && mode==2){graphToolButtons(e->pos(),e->modifiers(),e->buttons());e->accept();return true;}
        if(mode!=2 || e->x()<gutter || !graphCanvas(e->y()) || width()<=gutter || graphScaleHeight()<=1)return false;
        int op=graphOperation(e->button(),e->modifiers());
        if(op==GraphSelect || drag || box || scrubbing || panning || dragMark>=0)return false;
        if(op==GraphMove || op==GraphScale){
            emit editing();syncSelection();
            // Let an ordinary left-click establish the initial selection.
            if(!curve || !selectedCount())return e->button()!=Qt::LeftButton;
            previousHandles=handleSelection;beforeRows=chosenRows;prior=picked;
            startFrame=previewFrame=s.frame;press=corner=e->pos();moved=validMove=false;
            initial=curve->keys;
            if(multi()){
                movingRows=captureRows();
                for(auto i=movingRows.constBegin();i!=movingRows.constEnd();++i)
                    initialRows[i.key()]=rowCurve(i.key())->keys;
            }else moving=captureKeys(true);
            // Middle-dragging a selected tangent operates on the handles
            // even when the press is not directly over a control point.
            if(op==GraphMove && !handleSelection.isEmpty()){
                for(auto it=handleSelection.constBegin();it!=handleSelection.constEnd();++it){
                    auto c=multi()?rowCurve(it.key()):curve;
                    if(!c || c->id!=it.key())continue;
                    auto ts=multi()?chosenRows.value(c->id):picked;
                    for(auto h=it->constBegin();h!=it->constEnd();++h)if(ts.contains(h.key())){
                        tangentRow=c->id;tangentTick=h.key();
                        tangentSide=h.value()==1?-1:h.value()==2?1:e->x()<x(c->frame(h.key()))?-1:1;
                        break;
                    }
                    if(tangentSide)break;
                }
                breakTangents=e->modifiers()&Qt::ControlModifier;toggleHandleOnClick=false;tangentGrabbed=false;
            }
            drag=nextGesture();
        }
        selectedMark.clear();
        nav.op=op;nav.origin=nav.pointer=e->pos();nav.button=e->button();nav.frame=s.frame;
        nav.low=low;nav.high=high;nav.left=left;nav.span=span;
        nav.scrub=op==GraphPan && (e->modifiers()&Qt::ControlModifier);
        // 0xd3810 sets m_b1c for Alt+RMB and Alt+MMB, m_b1d for Ctrl+RMB.
        if(e->button()==Qt::RightButton || (e->button()==Qt::MiddleButton && op==GraphPan))
            nav.required=(e->modifiers()&Qt::AltModifier)?Qt::AltModifier:Qt::ControlModifier;
        setCursor(graphToolCursor(op,0));
        update();e->accept();return true;
    }
    // StartInput (0xcb2e0) restarts the view gesture from the current view
    // and pointer. The pressed button still ends it, as in retail.
    void rebaseGraphGesture(QPoint p,int op,Qt::KeyboardModifiers mods){
        const auto button=nav.button;
        nav=GraphGesture();
        nav.op=op;nav.origin=nav.pointer=p;nav.button=button;nav.frame=s.frame;
        nav.low=low;nav.high=high;nav.left=left;nav.span=span;
        nav.scrub=op==GraphPan && (mods&Qt::ControlModifier);
        if(op!=primaryGraphTool)nav.required=Qt::AltModifier;
        setCursor(graphToolCursor(op,0));update();
    }
    // UpdateInputState (0xd35b0): with Alt held, Left+Middle zooms, Middle
    // alone after a zoom pans, and Left alone after a zoom returns to the
    // toolbar operation. Retail restarts a select, move or scale input there;
    // x64 only restarts Pan and Zoom and otherwise ends the view gesture.
    void graphToolButtons(QPoint p,Qt::KeyboardModifiers mods,Qt::MouseButtons buttons){
        if(!graphToolActive() || !(mods&Qt::AltModifier) || (nav.op!=GraphPan && nav.op!=GraphZoom))return;
        const bool l=buttons&Qt::LeftButton,m=buttons&Qt::MiddleButton;
        int next=nav.op;
        if(l && m)next=GraphZoom;
        else if(!l && m && nav.op==GraphZoom)next=GraphPan;
        else if(l && !m && nav.op==GraphZoom)next=primaryGraphTool;
        if(next==nav.op)return;
        if(next==GraphPan || next==GraphZoom)rebaseGraphGesture(p,next,mods);
        else{graphToolFinish();graphSelectHover(p,mods,Qt::NoButton);}
    }
    // CDmeGraphEditorCurve::ScaleKeys (0x73d9b0) uses the mouse-down
    // time/value pivot, including separate native pivots for normalized rows.
    bool scaleGraphRow(GraphChange &edit,const GraphBlock &block,double timeScale,double valueScale)const{
        double pivot=nav.left+(nav.origin.x()-timeOrigin())*double(nav.span)/timeWidth();
        double range[]={pivot,pivot};
        if(!prepare(edit,block,ScaleKeys,timeScale,0,range,false))return false;
        double display=nav.low+double(graphBaseline()-nav.origin.y())*(double(nav.high)-nav.low)/graphScaleHeight();
        double origin=nativeValue(curve,display);
        QMap<int,int> target;
        for(const auto &e:block.data)target[e.tick]=e.tick;
        for(auto i=edit.movedFrom.constBegin();i!=edit.movedFrom.constEnd();++i)target[i.value()]=i.key();
        for(const auto &e:block.data){
            int dest=target.value(e.tick);
            if(valueScale!=1.){
                float v=float(origin+(e.value-origin)*valueScale);
                if(!qIsFinite(v) || !allowed(v))return false;
                edit.values[dest]=v;edit.poses.remove(dest);
            }
            if(!block.styles.contains(e.tick))continue;
            auto state=edit.styles.value(dest,block.styles.value(e.tick));
            if(valueScale!=1.){
                state.inDelta*=float(valueScale);state.outDelta*=float(valueScale);
                if(!qIsFinite(state.inDelta) || !qIsFinite(state.outDelta))return false;
            }else if(timeScale!=1.){
                auto length=[&](int t){
                    return t?qRound(qBound(1.,qAbs(timeScale)*t,double(INT_MAX-1))):0;
                };
                state.inTime=length(state.inTime);state.outTime=length(state.outTime);
            }
            state.flags|=1;edit.styles[dest]=state;
        }
        // Scale is constrained to one axis. Time changes already retime
        // support samples in prepare(). For value changes scale the entire
        // interior of a selected interval, tapering at stationary neighbors.
        if(valueScale!=1.){
            for(const auto &run:block.runs){
                bool a=target.contains(run.lo),b=target.contains(run.hi);
                double v0=curve->keys.value(run.lo),v1=curve->keys.value(run.hi);
                // A one-ended scale of a hand-edited segment changes
                // that handle only. Reconstruct its guide from the stored
                // slopes instead of tilting the stationary tangent.
                if(a!=b && !graphOffset && (block.styles.contains(run.lo) || block.styles.contains(run.hi))){
                    GraphBlock::Entry lo={run.lo,curve->frame(run.lo),float(v0),{},false};
                    GraphBlock::Entry hi={run.hi,curve->frame(run.hi),float(v1),{},false};
                    auto guide=originalGuide(lo,hi);
                    guide.a.value=edit.values.value(run.lo);
                    guide.b.value=edit.values.value(run.hi);
                    if(a)guide.shape.m0*=valueScale;
                    if(b)guide.shape.m1*=valueScale;
                    for(const auto &e:run.data){
                        if(!edit.values.contains(e.tick))continue;
                        float v=float(guide.value(e.tick));
                        if(!qIsFinite(v) || !allowed(v))return false;
                        edit.values[e.tick]=v;edit.poses.remove(e.tick);
                    }
                    continue;
                }
                for(const auto &e:run.data){
                    if(!edit.values.contains(e.tick))continue;
                    double w=(double(e.tick)-run.lo)/(double(run.hi)-run.lo);
                    if(e.tick==run.hi-1 && e.value==v0)w=0;
                    else if(e.tick==run.lo+1 && e.value==v1)w=1;
                    double change=a && b?e.value-origin:(a?(1.-w)*(v0-origin):w*(v1-origin));
                    float v=float(e.value+change*(valueScale-1.));
                    if(!qIsFinite(v) || !allowed(v))return false;
                    edit.values[e.tick]=v;edit.poses.remove(e.tick);
                }
            }
        }
        return !graphOffset || offsetMovedKeys(edit,target,ScaleKeys,valueScale);
    }
    void previewGraphTool(QMouseEvent *e,QPoint delta){
        moved=true;corner=e->pos();
        if(tangentSide){moveTangent(e,delta);return;}
        restoreLayer();restoreRows();
        bool scale=nav.op==GraphScale;
        double timeScale=1.+.02*delta.x(),valueScale=1.-.02*delta.y();
        const double rawFrames=delta.x()*double(nav.span)/timeWidth();
        const double frames=snapToFrame?qRound(rawFrames):rawFrames;
        float displacement=float(-delta.y()*(double(nav.high)-nav.low)/graphScaleHeight());
        if(scale?delta.isNull():(!frames && !displacement)){
            moved=validMove=false;
            setCursor(graphToolCursor(nav.op,nav.axis));update();return;
        }
        if(scale){
            nav.status=nav.axis==2?tr("   Time %1%").arg(timeScale*100,0,'f',1):
                                 tr("   Value %1%").arg(valueScale*100,0,'f',1);
        }else nav.status=tr("   Move %1f   %2").arg(frames).arg(displacement,0,'g',5);
        previewFrame=s.frame;
        if(multi()){
            Changes edits;AxisChanges layers;
            if(scale){
                validMove=!movingRows.isEmpty();
                for(auto i=movingRows.constBegin();i!=movingRows.constEnd();++i){
                    auto c=rowCurve(i.key());
                    if(!c){validMove=false;break;}
                    ScopedLog use(*this,c);
                    if(!scaleGraphRow(edits[i.key()],i.value(),timeScale,valueScale)){validMove=false;break;}
                }
            }else validMove=prepareRows(edits,movingRows,SlideKeys,frames,displacement,true,!snapToFrame);
            validMove=validMove && solveRows(edits,layers);
            if(validMove)previewRows(edits,layers);
        }else{
            proposal=GraphChange();
            validMove=scale?scaleGraphRow(proposal,moving,timeScale,valueScale):
                prepare(proposal,moving,SlideKeys,frames,float(nativeDelta(curve,displacement)),nullptr,true,nullptr,!snapToFrame);
            previewKeys();
        }
        setCursor(validMove?graphToolCursor(nav.op,nav.axis):QCursor(Qt::ForbiddenCursor));update();
    }
    bool graphToolMove(QMouseEvent *e){
        if(!graphToolActive())return graphToolHover(e);
        if(mode!=2 || width()<=gutter || graphScaleHeight()<=1){graphToolCancel();return true;}
        // UpdateInputState (0xd35b0) ends the input as soon as the Alt or
        // Ctrl that started it is no longer held, then follows the buttons.
        if(nav.required && !(e->modifiers()&nav.required)){
            graphToolFinish();
            if(underMouse())graphSelectHover(e->pos(),e->modifiers(),Qt::NoButton);
            e->accept();return true;
        }
        graphToolButtons(e->pos(),e->modifiers(),e->buttons());
        if(!graphToolActive()){e->accept();return true;}
        nav.pointer=e->pos();
        QPoint d=e->pos()-nav.origin;
        if(nav.axis==0 && (nav.op==GraphScale || (e->modifiers()&Qt::ShiftModifier)))nav.axis=1;
        if(nav.axis==1){
            if(qAbs(d.x())>4 && qAbs(d.x())>=qAbs(d.y()))nav.axis=2;
            else if(qAbs(d.y())>4)nav.axis=3;
            else return true;
        }
        if(nav.axis==2)d.setY(0);
        if(nav.axis==3)d.setX(0);
        if(nav.op==GraphPan || nav.op==GraphZoom){
            setCursor(graphToolCursor(nav.op,nav.axis));
            left=nav.left;span=nav.span;low=nav.low;high=nav.high;
            if(nav.op==GraphZoom){
                double factor=std::pow(1.005,-double(d.x()));
                if(nav.axis!=3)zoomGraphTime(factor);
                if(nav.axis!=2)zoomGraphValue(nav.axis==3?std::pow(1.025,double(d.y())):factor,e->pos().y());
            }else{
                int frames=qRound(d.x()*double(nav.span)/timeWidth());
                if(nav.scrub){
                    int target=qBound(first,nav.frame-frames,last);
                    if(target!=s.frame)emit seek(target);
                }else left=boundLeft(nav.left-frames,span);
                double shift=d.y()*(double(nav.high)-nav.low)/graphScaleHeight();
                float lo=float(nav.low+shift),hi=float(nav.high+shift);
                if(qIsFinite(lo) && qIsFinite(hi) && hi>lo){low=lo;high=hi;}
            }
            update();
        }else if(moved || !d.isNull())previewGraphTool(e,d);
        e->accept();return true;
    }
    bool graphToolRelease(QMouseEvent *e){
        if(!graphToolActive())return false;
        if(e->button()!=nav.button){
            if(mode==2)graphToolButtons(e->pos(),e->modifiers(),e->buttons());
            return true;
        }
        graphToolMove(e);
        if(!graphToolActive())return true;
        graphToolFinish();return true;
    }
    // EndInput (0xd34e0): a view gesture keeps its view, a move or scale
    // applies its preview.
    void graphToolFinish(){
        if(!graphToolActive())return;
        if(nav.op==GraphPan || nav.op==GraphZoom){resetGraphToolGesture();unsetCursor();return;}
        if(tangentSide){finishTangent();return;}
        bool apply=moved && validMove && curve && curve->keys==initial;
        for(auto i=initialRows.constBegin();i!=initialRows.constEnd();++i){
            auto c=rowCurve(i.key());if(!c || c->keys!=i.value())apply=false;
        }
        auto edits=requestedPreview;auto change=proposal;
        bool scale=nav.op==GraphScale;
        stopKeys();
        if(apply){
            if(multi())applyRows(edits,scale?tr("Scale graph keys"):tr("Move graph keys"));
            else applyKeys(change);
        }
    }
    bool graphToolCancel(){
        if(!graphToolActive())return false;
        if(nav.op==GraphPan || nav.op==GraphZoom){
            left=nav.left;span=nav.span;low=nav.low;high=nav.high;
            if(nav.scrub && s.frame!=nav.frame)emit seek(nav.frame);
        }else{
            picked=prior;chosenRows=beforeRows;handleSelection=previousHandles;
        }
        stopKeys();return true;
    }
