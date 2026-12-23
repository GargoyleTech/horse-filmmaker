    HandleDrag drag3d;
    QString hover,menuPreview;
    bool relativeMotionActive=false;
    QPoint motionAnchor,motionStart;
    QPointF motionCursor,handlePoint;
    bool handleMoved=false;
    // Modifiers last handed to drag3d.move, so the snap overlay matches
    // the snap state the drag actually used.
    Qt::KeyboardModifiers handleMods;
    // Relative drags warp the real pointer. Replay at the last accumulated
    // position so pressing a modifier never jumps to the viewport center.
    bool gestureModifier(QKeyEvent *e,bool down){
        Qt::KeyboardModifier flag;
        switch(e->key()){
            case Qt::Key_Shift:flag=Qt::ShiftModifier;break;
            case Qt::Key_Control:flag=Qt::ControlModifier;break;
            case Qt::Key_Alt:flag=Qt::AltModifier;break;
            default:return false;
        }
        if(!pickingControls() && !drag3d.active() && previewButton==Qt::NoButton)return false;
        if(!e->isAutoRepeat()){
            auto mods=e->modifiers();mods.setFlag(flag,down);
            if(pickingControls())pickMods=mods;
            else if(drag3d.active()){
                if(handleMoved){handleMods=mods;drag3d.move(handlePoint,mods);}
                if(!drag3d.active()){endRelativeMotion(true);unsetCursor();}
            }else if(strip && flag!=Qt::ShiftModifier)strip->refreshViewRange(mods);
            update();
        }
        e->accept();return true;
    }
    void endRelativeMotion(bool restore){
        if(!relativeMotionActive)return;
        relativeMotionActive=false;unsetCursor();
        if(restore && isActiveWindow())QCursor::setPos(motionStart);
    }
    // CQViewportArea::WarpCursor 0x1a1880. Captured time and screen
    // drags use relative motion. Ring and axis hits stay absolute.
    bool relativeMotion(QMouseEvent *e,bool release,Qt::MouseButton heldButton,QPointF origin){
        if(!release && e->spontaneous()){
            if(!(e->buttons()&heldButton) || !isActiveWindow() ||
               GetCapture()!=reinterpret_cast<HWND>(effectiveWinId())){
                stopInput(false);update();return false;
            }
            if(!relativeMotionActive){
                auto visible=screenForPoint(motionStart)->geometry().intersected(QRect(mapToGlobal(QPoint()),size()));
                if(!visible.isEmpty() && QCursor::pos()!=motionStart){
                    motionAnchor=motionStart;motionCursor=origin;
                    relativeMotionActive=true;setCursor(Qt::BlankCursor);
                }
            }
        }
        if(relativeMotionActive){
            const QPoint delta=QCursor::pos()-motionAnchor;
            motionCursor+=delta;
            if(!release && !delta.isNull()){
                auto visible=screenForPoint(motionStart)->geometry().intersected(QRect(mapToGlobal(QPoint()),size()));
                if(visible.isEmpty()){stopInput(false);update();return false;}
                QCursor::setPos(visible.center());motionAnchor=QCursor::pos();
            }
        }
        return true;
    }
    // BeginPreviewDrag 0x1a1770 blanks the cursor; mouseMoveEvent (0x1aba90)
    // accumulates WarpCursor deltas for drag states 8/9 with no button held, so
    // the Shift scrub is not bounded by the viewport width. motionStart is the
    // pointer position when Shift began; endScrub puts the pointer back there.
    void hoverScrubMotion(QMouseEvent *e){
        if(!e->spontaneous() || !isActiveWindow())return;
        auto visible=screenForPoint(motionStart)->geometry().intersected(QRect(mapToGlobal(QPoint()),size()));
        if(visible.isEmpty())return;
        if(!relativeMotionActive){
            if(QCursor::pos()==motionStart)return;
            motionAnchor=motionStart;motionCursor=QPointF(previewX,mapFromGlobal(motionStart).y());
            relativeMotionActive=true;setCursor(Qt::BlankCursor);
        }
        const QPoint delta=QCursor::pos()-motionAnchor;
        if(delta.isNull())return;
        motionCursor+=delta;
        QCursor::setPos(visible.center());motionAnchor=QCursor::pos();
    }
    bool moveScrub(QMouseEvent *e,bool release){
        if(previewButton==Qt::NoButton){if(!release)hoverScrubMotion(e);}
        else if(!relativeMotion(e,release,previewButton,mapFromGlobal(motionStart)))return false;
        int x=relativeMotionActive?qRound(motionCursor.x()):e->x();
        if(strip)strip->moveViewPreview(previewAnchor,x-previewX,e->modifiers());
        return true;
    }
    void moveHandle(QMouseEvent *e,bool release){
        const bool screen=!drag3d.rotation && (drag3d.handle==ScreenGizmo::Move || drag3d.movingPivot());
        if(screen && !relativeMotion(e,release,Qt::LeftButton,drag3d.press))return;
        handlePoint=relativeMotionActive?motionCursor:e->position();
        handleMoved=true;handleMods=e->modifiers();
        drag3d.move(handlePoint,handleMods);
        if(release || !drag3d.active())endRelativeMotion(true);
    }
    int hot=-1;
    bool hasHandles()const{
        return !frame.isNull() && available() && tools3d.timeline && !tools3d.hidden && tools3d.frame==s.frame;
    }
    // DrawControls 0x1a69c0 bPivotPick: a Ctrl screen translation shows
    // every selectable control as a snap candidate.
    bool snapPicking()const{
        return drag3d.active() && !drag3d.rotation && (drag3d.handle==ScreenGizmo::Move || drag3d.movingPivot()) &&
            handleMoved && (handleMods&Qt::ControlModifier);
    }
    // PickControl_1a63d0 excludes already-selected controls from snap
    // candidates, matching HandleDrag::screenTranslation's own filter.
    bool snapCandidate(const WorldHandle &h)const{
        if(!drag3d.movingPivot() && (h.id==drag3d.activeControl || tools3d.explicitPositions.contains(h.id)))return false;
        return canLasso(h) && !suppressedControls.contains(h.id) && !unpickableControls.contains(h.id);
    }
    // Control markers and links: while snap picking, DrawControls draws only
    // the pickable candidates. The dragged control keeps its gizmo.
    bool drawnControl(const WorldHandle &h)const{
        return snapPicking()?snapCandidate(h):shown(h);
    }
    bool shown(const WorldHandle &h)const{
        if(pickingControls() || h.id==menuPreview)return canLasso(h);
        if(snapPicking() && snapCandidate(h))return true;
        return !viewingThrough(h) && (tools3d.showAll() || h.id==tools3d.selected || tools3d.highlightedParts.contains(h.id) || tools3d.participants().contains(h.id)) && !suppressedControls.contains(h.id);
    }
    int partAt(QPoint pos)const{
        if(!hasHandles() || tools3d.mode==ViewTools::Select)return -1;
        auto t=worldHandles.constFind(tools3d.selected);
        if(t==worldHandles.constEnd() || !shown(*t))return -1;
        return GizmoShape(projection(),*t).hit(pos);
    }
    template<class Visit> void visitControlHits(QPoint pos,bool force,double radius,Visit visit)const{
        auto view=projection();if(!view.area.contains(pos))return;
        auto eligible=[&](const WorldHandle &h){return canLasso(h) && (force || shown(h));};
        for(const auto &h:worldHandles){
            if(!eligible(h))continue;
            QPointF p;if(!view.project(h.pivot,p))continue;
            double distance=pointDistance(p,pos);
            // Preserve subpixel ordering within a joint's nearest mouse pixel,
            // but give that pixel priority over a crossing link.
            if(distance<radius)visit(h.id,p.toPoint()==pos?distance-1.:distance);
        }
        forControlLinks(view,[&](const WorldHandle &source,const WorldHandle &,QPointF a,QPointF b){
            if(!eligible(source))return;
            double distance=controlLinkDistance(pos,a,b);
            if(distance<radius)visit(source.id,distance);
        });
    }
    QString controlAt(QPoint pos,bool force=false)const{
        if(!hasHandles())return {};
        QString closest;double best=10;
        visitControlHits(pos,force,best,[&](const QString &id,double score){
            if(score<best){closest=id;best=score;}
        });
        return closest;
    }
    bool pressHandle(QMouseEvent *e){
        if(e->button()!=Qt::LeftButton || !hasHandles() || e->modifiers()&Qt::AltModifier)return false;
        int part=partAt(e->pos());
        if(part>=0){
            emit editScene();
            auto h=worldHandles.value(tools3d.selected);
            if(drag3d.start(projection(),h,part,e->pos())){
                drag3d.nearZ=qMax(1.f,frustumPlane("znear",3.f));
                drag3d.farZ=qMax(drag3d.nearZ+1.f,frustumPlane("zfar",16384.f*1.7320508f));
                handleMoved=false;handleMods={};motionStart=e->globalPosition().toPoint();held.clear();hot=part;setCursor(Qt::ClosedHandCursor);
            }else{
                auto why=drag3d.rejection;
                if(why.isEmpty())why=tr("Try a different viewing angle or select another handle.");
                emit unavailableHandle(h.name.isEmpty()?why:tr("%1 - %2").arg(h.name,why));
            }
            return true;
        }
        auto id=controlAt(e->pos(),e->modifiers()&Qt::ControlModifier);
        if(id.isEmpty())return false;
        emit picked(id,false);return true;
    }
    void hoverHandle(QPoint pos){
        auto part=partAt(pos);QString id=part>=0?tools3d.selected:controlAt(pos);
        if(id==hover && hot==part)return;
        hover=id;hot=part;
        if(hot>=0)setCursor(Qt::OpenHandCursor);
        else if(!hover.isEmpty())setCursor(Qt::PointingHandCursor);
        else unsetCursor();
        update();
    }
    QString axisRestriction(int parts,bool turn)const{
        int axes=(parts>>(turn?4:1))&7;
        if(axes==7)return {};
        if(!axes)return turn?tr("Select rotation to rotate"):tr("Select position to move");
        QStringList names;
        if(axes&1)names<<(turn?tr("Pitch"):tr("X"));
        if(axes&2)names<<(turn?tr("Yaw"):tr("Y"));
        if(axes&4)names<<(turn?tr("Roll"):tr("Z"));
        return tr("%1 only").arg(names.join(", "));
    }
    void paintHandles(QPainter &p){
        if(!hasHandles())return;
        auto view=projection();
        p.save();p.setClipRect(view.area);p.setRenderHint(QPainter::Antialiasing);
        if(!pickingControls())paintTransformPath(p,view);
        QtBoneStyle style;QtReadBoneStyle(style);
        QSet<QString> linked,lit;
        QString lassoText;
        if(drawingLasso()){lit=lassoContents(view);lassoText=lassoCaption(lit);}
        if(cycleFrame>=0 && (!sameCycleView(view) || (!cycleId.isEmpty() && cycleId!=tools3d.selected)))clearControlCycle();
        const bool snapping=snapPicking();
        const auto highlight=drawingLasso()?QString():snapping?drag3d.snapId:!menuPreview.isEmpty()?menuPreview:!cycleId.isEmpty()?cycleId:hover;
        forControlLinks(view,[&](const WorldHandle &source,const WorldHandle &,QPointF from,QPointF to){
            if(!drawnControl(source))return;
            auto color=skeletonColor(source,style,source.id==highlight || lit.contains(source.id));
            if(source.shape==1)drawHelperLink(p,from,to,style.radius,color,style.solid);
            else drawSkeletonLink(p,from,to,style.radius,color,style.solid);
            linked.insert(source.id);
        });
        for(const auto &h:worldHandles)if(h.kind==5 && drawnControl(h)){
            auto t=transforms.constFind(h.id);if(t==transforms.constEnd())continue;
            auto eye=eyePoints.constFind(t->model);if(eye==eyePoints.constEnd())continue;
            QPointF a,b;if(!view.project(eye->origin,a) || !view.project(h.pivot,b))continue;
            p.setPen(QPen(QColor(109,223,234,190),1.25,Qt::DashLine));p.drawLine(a,b);
        }
        QString label;
        QPointF popup;
        struct LassoName {QPointF point;QString text;QColor color;};
        QVector<LassoName> names;
        const qreal labelOffset=p.fontMetrics().height()*.5;
        for(const auto &h:worldHandles){
            if(!drawnControl(h))continue;
            QPointF pos;if(!view.project(h.pivot,pos) || !view.area.contains(pos.toPoint()))continue;
            bool over=h.id==highlight;
            auto c=skeletonColor(h,style,over || lit.contains(h.id));
            qreal size=3*style.radius;
            p.setPen(style.solid?QPen(Qt::NoPen):QPen(c,1));
            p.setBrush(style.solid?QBrush(c):QBrush(Qt::NoBrush));
            if(h.shape==3){
                p.drawEllipse(pos,2.7*style.radius,2.7*style.radius);
            }else if(h.shape==2 || !linked.contains(h.id)){
                p.drawConvexPolygon(QPolygonF{pos+QPointF(-size,0),pos+QPointF(0,-size),pos+QPointF(size,0),pos+QPointF(0,size)});
            }
            if(over && hot<0 && !drag3d.active()){
                label=h.name;popup=pos;
            }else if(drawingLasso() && lit.contains(h.id) && !h.name.isEmpty()){
                names.append({pos,h.name,c});
            }else if((showTransformLabels || (over && snapping)) && !h.name.isEmpty()){
                // Keep the control name anchored to its marker. A small
                // shadow keeps it readable over a bright scene.
                const QPointF at=pos+QPointF(labelOffset,-labelOffset);
                p.setPen(QColor(0,0,0,220));
                p.drawText(at+QPointF(1,1),h.name);
                p.setPen(c);
                p.drawText(at,h.name);
            }
        }
        auto it=worldHandles.constFind(tools3d.selected);
        if(drawingLasso()){
            p.setClipRect(rect());p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor(0,0,0,150),3));p.drawPolyline(screenPath);
            p.setPen(Qt::white);p.drawPolyline(screenPath);
            p.setPen(QPen(QColor(255,255,255,150),1,Qt::DashLine));p.drawLine(screenPath.first(),screenPath.last());
            label=lassoText;popup=screenPath.last();
            if(!names.isEmpty()){
                // Fan dense labels into columns outside the gesture. Keep the
                // selection count exact even if the viewport runs out of rows.
                const auto area=view.area.adjusted(4,4,-4,-4);
                auto box=screenPath.boundingRect().toAlignedRect().intersected(area);
                auto fm=p.fontMetrics();
                const int line=fm.height()+2,capacity=qMax(0,area.height()/line);
                int reserve=fm.horizontalAdvance(label)+24;
                if(names.size()>capacity)reserve+=fm.horizontalAdvance(tr("   +%1 more").arg(names.size()));
                if(box.width()<reserve && area.width()>=reserve){
                    int center=qBound(area.left()+reserve/2,box.center().x(),area.right()-(reserve-1)/2);
                    box.setLeft(center-reserve/2);box.setWidth(reserve);
                }
                const int left=box.left()-area.left()-14,right=area.right()-box.right()-14;
                int n=int(names.size()),l=left>=68?capacity:0,r=right>=68?capacity:0;
                if(!l && !r && area.width()>180){
                    // A large lasso can cover both gutters. Use the outside
                    // edges of the view in that case.
                    l=r=capacity;
                }
                const int visible=qMin(n,l+r);
                const int first=qBound(qMax(0,visible-r),visible/2,qMin(visible,l));
                std::stable_sort(names.begin(),names.end(),[](auto &a,auto &b){return a.point.x()<b.point.x();});
                int widest=0;
                for(auto &name:names)widest=qMax(widest,fm.horizontalAdvance(name.text)+12);
                const int gutter=qMin(area.width()/3,qMax(72,widest));
                auto column=[&](int from,int count,bool before){
                    if(!count)return;
                    auto begin=names.begin()+from;
                    std::stable_sort(begin,begin+count,[](auto &a,auto &b){return a.point.y()<b.point.y();});
                    int span=before?left:right;
                    int width=qMin(gutter,span>=68?span:gutter);
                    int edge=before?area.left():area.right()-width+1;
                    int x=span>=68?(before?box.left()-width-14:box.right()+14):edge;
                    int top=qBound(area.top(),box.center().y()-count*line/2,area.bottom()+1-count*line);
                    p.fillRect(x,top,width,count*line,QColor(12,14,16,210));
                    for(int i=0;i<count;++i){
                        const auto &name=names[from+i];
                        QRect row(x,top+i*line,width,line);
                        auto tint=name.color;tint.setAlpha(65);p.setPen(QPen(tint,1));
                        p.drawLine(name.point,QPointF(before?row.right():row.left(),row.center().y()));
                        p.setPen(name.color);
                        p.drawText(row.adjusted(5,0,-5,0),Qt::AlignVCenter|(before?Qt::AlignRight:Qt::AlignLeft),
                            fm.elidedText(name.text,Qt::ElideMiddle,width-10));
                    }
                };
                column(0,first,true);column(n-(visible-first),visible-first,false);
                if(n>visible)label+=tr("   +%1 more").arg(n-visible);
                popup=QPointF(box.center().x()-fm.horizontalAdvance(label)/2-14,
                    box.top()-line-6>=area.top()?box.top():qMin(area.bottom(),box.bottom()+line+10));
            }
        }
        if(!pickingControls() && it!=worldHandles.constEnd() && shown(*it) && tools3d.mode!=ViewTools::Select){
            if(hot>=0 && hot!=ScreenGizmo::Pivot && !dragging() && menuPreview.isEmpty()){
                bool turn=tools3d.rotate() || hot==ScreenGizmo::Free || hot==ScreenGizmo::Roll;
                int parts=tools3d.channelParts(it->id);
                auto restriction=axisRestriction(parts,turn);
                if(turn && (parts&0x70) && !(parts&0x0e) && !it->offset.isNull())
                    restriction=restriction.isEmpty()?tr("Rotate in place"):tr("%1  |  Rotate in place").arg(restriction);
                if(!restriction.isEmpty() && view.project(tools3d.gizmoCenter(*it),popup))label=restriction;
            }
            if(tools3d.mode==ViewTools::Screen){
                auto h=*it;
                if(drag3d.movingPivot())h.offset=drag3d.pivotPreview;
                auto shape=GizmoShape(view,h);
                if(shape.valid)ScreenGizmo::draw(p,drag3d.rotation && drag3d.active()?drag3d.screenCenter:shape.pivot,
                    drag3d.active()?drag3d.handle:hot,drag3d.active(),drag3d.press,drag3d.screenCursor,drag3d.lastAngle);
            }else{
                GizmoShape(view,*it).draw(p,drag3d.active()?drag3d.handle:hot);
                if(drag3d.active() && drag3d.rotation){
                    QPointF start,end;
                    if(view.project(drag3d.h.pivot+drag3d.firstRay,start) &&
                       view.project(drag3d.h.pivot+drag3d.ringHit,end)){
                        p.setPen(Qt::yellow);p.drawLine(drag3d.projectedPivot,start);p.drawLine(drag3d.projectedPivot,end);
                    }
                }
            }
        }
        if(drag3d.active()){
            popup=drag3d.press+QPointF(4,-12);
            if(drag3d.rotation)label=tr("%1°").arg(drag3d.lastAngle,0,'f',1);
            else label=(drag3d.movingPivot()?tr("Pivot  %1   %2   %3"):tr("Δ  %1   %2   %3")).arg(drag3d.lastDelta.x(),0,'f',2)
                .arg(drag3d.lastDelta.y(),0,'f',2).arg(drag3d.lastDelta.z(),0,'f',2);
        }
        if(drag3d.active()){
            if(GizmoShape::plane(drag3d.handle)){
                static const char *planes[]={"YZ","XZ","XY"};
                label+=tr("  |  %1 plane").arg(planes[drag3d.handle-GizmoShape::YZ]);
            }
            if(drag3d.tracing){
                if(drag3d.surfaceHit){
                    label+=drag3d.surfaceModel<0?tr("  |  World surface"):tr("  |  Model surface");
                    // DrawAxisRing 0x1a38a0: yellow 10-unit normal and a
                    // 5-unit, 24-segment ring in the surface plane.
                    auto at=drag3d.surfacePoint,n=drag3d.surfaceNormal.normalized();
                    QPointF contact,tip;
                    if(!n.isNull() && view.project(at,contact)){
                        p.setBrush(Qt::NoBrush);p.setPen(QColor(255,255,0));
                        if(view.project(at+n*10.f,tip))p.drawLine(contact,tip);
                        auto right=QVector3D::crossProduct(n,qAbs(n.x())>qAbs(n.y())?QVector3D(0,1,0):QVector3D(1,0,0)).normalized();
                        auto up=QVector3D::crossProduct(n,right).normalized()*5.f;right*=5.f;
                        QPolygonF ring;
                        for(int i=0;i<=24;++i){
                            double t=6.283185307179586*i/24;QPointF pt;
                            if(!view.project(at+right*float(std::cos(t))+up*float(std::sin(t)),pt)){ring.clear();break;}
                            ring<<pt;
                        }
                        p.drawPolyline(ring);
                    }
                }else label+=tr("  |  No surface");
            }
            if(!drag3d.snapId.isEmpty()){
                auto target=worldHandles.constFind(drag3d.snapId);QPointF pt;
                if(target!=worldHandles.cend() && view.project(target->pivot,pt)){
                    p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor(112,255,143),2));p.drawEllipse(pt,9.,9.);
                    label+=tr("  |  Snap to %1").arg(target->name);
                }
            }
            if(!drag3d.movingPivot()){
                auto restriction=axisRestriction(drag3d.parts,drag3d.rotation);
                if(!restriction.isEmpty())label+="  |  "+restriction;
            }
            if(!drag3d.followers.empty() || drag3d.inherited || drag3d.skipped){
                label+=tr("  |  %1 direct").arg(1+int(drag3d.followers.size()));
                if(drag3d.inherited)label+=tr(", %1 inherited").arg(drag3d.inherited);
                if(drag3d.skipped)label+=tr(", %1 skipped").arg(drag3d.skipped);
            }
        }
        if(!cycleId.isEmpty() && menuPreview.isEmpty() && !dragging()){
            label=p.fontMetrics().elidedText(cycleText,Qt::ElideMiddle,qMax(1,view.area.width()-12));popup=cyclePoint;
        }
        if(!label.isEmpty()){
            QFontMetrics fm=p.fontMetrics();int w=fm.horizontalAdvance(label)+10,h=fm.height()+4;
            int x=qBound(view.area.left(),int(popup.x()+9),qMax(view.area.left(),view.area.right()-w));
            int y=qMax(view.area.top(),int(popup.y()-h-4));
            p.fillRect(x,y,w,h,QColor(20,20,20,220));p.setPen(Qt::white);
            p.drawText(x+5,y+2+fm.ascent(),label);
        }
        p.restore();
    }
