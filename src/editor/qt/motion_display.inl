    // CQMotionEditor reserves a 35 px upper strip and a 19 px lower strip.
    enum { motionBookmarkHeight=15,motionRulerHeight=19,motionCanvasTop=35 };
    int motionCanvasBottom()const{return height()-motionRulerHeight;}
    bool motionCanvas(int y)const{return y>=motionCanvasTop && y<motionCanvasBottom();}
    void motionSelectionPixels(int *pixels, const MotionRange &range) const {
        const qint64 base = range.relative ? motionTick(s.frame) : 0;
        for (int i = 0; i < 4; ++i) {
            if (motionInfinite(range.ticks[i])) {
                pixels[i] = i < 2 ? gut() : width() - 1;
            } else {
                const auto frame = (base + range.ticks[i]) * s.fps / 10000.;
                pixels[i] = x(frame);
            }
        }
    }
    bool motionRulerSelection(int px)const{
        int edge[4];
        motionSelectionPixels(edge, scrubMotionSelection());
        return px >= edge[0] && px <= edge[3];
    }
    void pressMotionRuler(QMouseEvent *e){
        if(e->button()==Qt::RightButton){timeSelectionMenu(e->globalPos(),e->y()>=motionCanvasBottom()?1:0);return;}
        if(e->button()!=Qt::LeftButton)return;
        const bool lowerStrip=e->y()>=motionCanvasBottom();
        const bool nearHead=qAbs(x(s.frame)-e->x())<10;
        // The upper bookmark row is always a seek target when no marker was hit.
        if(e->y()>motionBookmarkHeight && !nearHead && motionRulerSelection(e->x())){
            startTimeDrag(e,true);return;
        }
        if(lowerStrip){
            startTimelinePan(e);setCursor(Qt::SizeHorCursor);
        }else{
            scrubbing=true;emit seek(at(e->x()));update();
        }
    }
    int hoverFrame=-1;
    void previewMotionAt(QPoint pt){
        if(mode!=1 || !motionCanvas(pt.y()) || !rect().contains(pt) || timeDrag.active ||
           panning || scrubbing || dragMark>=0 || s.shotId==-1 || last<first){endMotionPreview();return;}
        // Preview stays on this shot so a hover cannot reload the selected rig.
        int frame=qBound(first,at(pt.x()),last);
        if(frame==hoverFrame)return;
        // UpdateCursor_11dd50 shows the Shift (mode 9) cursor on entry.
        if(hoverFrame<0){setFocus(Qt::OtherFocusReason);emit editing();setCursor(Qt::SplitHCursor);}
        hoverFrame=frame;update();
    }
    void endMotionPreview(){
        if(hoverFrame<0)return;
        hoverFrame=-1;
        // keyReleaseEvent (0x11e470 path): re-test the hover without Shift.
        const QPoint pt=mapFromGlobal(QCursor::pos());
        if(mode==1 && !timeDrag.active && motionCanvas(pt.y()) && rect().contains(pt))
            setCursor(motionDragCursor(motionHit(pt.x(),false)));
        else unsetCursor();
        update();
    }
public:
    // CQViewportArea states 8-12 convert dx / fps to time. One viewport
    // pixel moves one frame regardless of the timeline zoom level.
    int viewPreview=-1,viewOrigin=-1;
    bool beginViewPreview(){
        if(timeDrag.active || panning || scrubbing || dragMark>=0 || s.shotId==-1 ||
           s.frame<first || s.frame>last || viewPreview>=0)return false;
        emit editing();viewPreview=s.frame;motionWheelRemainder=0;update();return true;
    }
    // mousemoveevent.cpp:195-208 adds dx/fps to the time unclamped: the scrub
    // runs over the whole movie, not only the current shot.
    void moveViewPreview(int anchor,int dx,Qt::KeyboardModifiers mods=Qt::ShiftModifier){
        if(viewPreview<0 || s.count<=0)return;
        viewPreview=int(qBound(qint64(0),qint64(anchor)+dx,qint64(s.count-1)));
        if(viewOrigin>=0 && timeDrag.active)previewTimeDrag(0,mods,viewOrigin,viewPreview);
        update();
    }
    bool viewPreviewOutsideShot()const{return viewPreview>=0 && (viewPreview<first || viewPreview>last);}
    int viewPreviewInShot()const{return qBound(first,viewPreview,last);}
    // A viewport preview past the current shot renders the other shot through
    // the shot edge preview (requestEdgePreview), so the published shot, its
    // scene items and the selection stay put until the preview ends.
    QString requestViewShotPreview(EditorRequest &r)const{
        if(!viewPreviewOutsideShot())return {};
        const int f=viewPreview;
        for(const auto &c:s.clips){
            if(c.lane || c.begin>f || f>=c.end || s.pictureGroupMuted || c.state.muted || c.state.trackMuted ||
               !c.ref.clip || !c.ref.tick || c.id.isEmpty() || !(c.ref.scale>0) || c.state.duration<=0)continue;
            const qint64 global=motionTick(f);
            if(global<=-INT_MAX || global>=INT_MAX)return {};
            const int parent=qBound(c.state.start,c.ref.tick(c.ref.film,int(global)),c.state.end()-1);
            const double media=std::floor(float(qint64(parent)-c.state.start+c.state.offset)*c.ref.scale+.5f);
            if(!qIsFinite(media) || media<=-INT_MAX || media>=INT_MAX)return {};
            r.edgeClip=c.ref.clip;r.edgeGlobal=int(global);r.edgeMedia=int(media);r.frame=f;
            return c.id;
        }
        return {};
    }
    void refreshViewRange(Qt::KeyboardModifiers mods){
        if(viewPreview>=0 && viewOrigin>=0 && timeDrag.active && !timeDrag.create)
            previewTimeDrag(0,mods,viewOrigin,viewPreview);
    }
    void startViewRange(bool right,Qt::KeyboardModifiers mods=Qt::ShiftModifier){
        if(viewPreview<0 || mode!=1)return;
        viewOrigin=viewPreview;
        if(!right)Floating::finish(*history);
        timeDrag=MotionDrag();
        timeDrag.original=timeDrag.preview=motionDefaults.selection;
        timeDrag.active=true;timeDrag.create=!right;timeDrag.extend=!right && extendMotionHold;
        if(right)chooseTimeRegion(motionTick(viewOrigin));
        previewTimeDrag(0,mods,viewOrigin,viewOrigin);
    }
    void endViewPreview(bool commit,bool shift=false){
        int frame=viewPreview;viewPreview=-1;
        bool range=viewOrigin>=0;viewOrigin=-1;
        if(range && timeDrag.active){
            if(commit)commitTimeDrag(shift?Qt::ShiftModifier:Qt::NoModifier);
            else cancelTimeDrag();
        }else if(commit && frame>=0 && !range)emit seek(frame);
        if(!shift)extendMotionHold=false;
        motionWheelRemainder=0;update();
    }
    void releaseViewShift(){extendMotionHold=false;}
    void viewWheel(QWheelEvent *e){
        if(viewPreview>=0 && viewOrigin<0 && mode==1 && e->modifiers().testFlag(Qt::ShiftModifier))motionWheel(e);
    }
    // Unk_1182b0: a Motion Editor operation that starts while paused
    // previews the nearest hold edge: the left hold before it, the right
    // hold minus one tick after it, or the left hold when it has no width.
    // SlotAc19_1f3e50 ends the preview when the operation finishes.
    int holdEdgePreview=-1;
    void beginHoldEdgePreview(){
        holdEdgePreview=-1;
        if(mode!=1 || s.shotId==-1 || first>last || s.frame<first || s.frame>last)return;
        const auto r=editingSelection();
        if(!r.valid())return;
        const qint64 base=r.relative?motionTick(s.frame):0,t=motionTick(s.frame);
        const qint64 leftHold=motionInfinite(r.ticks[1])?LLONG_MIN:base+r.ticks[1];
        const qint64 rightHold=motionInfinite(r.ticks[2])?LLONG_MAX:base+r.ticks[2];
        qint64 tick;
        if(t<leftHold)tick=leftHold;
        else if(t<rightHold)return;
        else if(leftHold==rightHold){if(t==leftHold)return;tick=leftHold;}
        else tick=rightHold-1;
        if(tick==LLONG_MIN || tick==LLONG_MAX)return;
        const double exact=double(tick)*s.fps/10000.;
        qint64 frame=qint64(exact);
        if(tick==leftHold)frame=qRound64(exact);
        else if(double(frame)>exact)--frame;
        const int at=int(qBound(qint64(first),frame,qint64(last)));
        if(at!=s.frame){holdEdgePreview=at;update();}
    }
    void endHoldEdgePreview(){
        if(holdEdgePreview<0)return;
        holdEdgePreview=-1;update();
    }
    int motionRenderFrame()const{
        if(viewPreview>=0)return viewPreview;
        if(mode!=1)return -1;
        if(holdEdgePreview>=0)return holdEdgePreview;
        if(timeDrag.active)return timeDrag.valid?timeDrag.renderFrame:-1;
        return hoverFrame;
    }
private:
    void hoverMotion(QMouseEvent *e){
        const int px=e->x(),py=e->y();
        const QString time=motionCanvas(py)?s.time(at(px)):rulerText(at(px),py>=motionCanvasBottom());
        if(motionCanvas(py)){
            // CQMotionEditorView 0x11e060 and CMovieDoc 0x278c50 use temporary preview time.
            if(!e->buttons() && (e->modifiers()&Qt::ShiftModifier))previewMotionAt(e->pos());
            auto h=motionHit(px,e->modifiers()&Qt::ShiftModifier);
            infinityHighlight(!h.miss && !h.create && !h.region?(px<=20?-1:px>=width()-20?1:0):0);
            setCursor(motionDragCursor(h));
            setToolTip(tr("%1   Hold Shift to preview. Shift-drag to select. Alt-drag to retime. Shift-wheel changes falloffs, with Alt to retime. Right-click for sample options.").arg(time));
            return;
        }
        infinityHighlight(0);
        if(py<=motionBookmarkHeight){
            setCursor(Qt::ArrowCursor);
            setToolTip(tr("%1   Double-click to add a bookmark.").arg(time));
            return;
        }
        // CQTimestripWidget::GetCursor_19abf0: SizeHor within 10 px of the
        // head, the sfm_ts_full_region cursor over the time selection and the
        // arrow elsewhere (upper HitTest 0x19d860, lower 0x19afa0).
        const bool nearHead=qAbs(x(s.frame)-px)<10;
        const bool selection=!nearHead && motionRulerSelection(px);
        if(selection)setCursor(fullRegionCursor());
        else setCursor(nearHead?Qt::SizeHorCursor:Qt::ArrowCursor);
        setToolTip(selection?tr("%1   Drag the time selection. Alt-drag to retime.").arg(time):
            py>=motionCanvasBottom()?tr("%1   Drag to pan the timeline.").arg(time):time);
    }
    // DrawTicks_19b780 places short, half-step and major ticks on both rulers.
    void drawTimeTicks(QPainter &p,int top,int stripHeight,bool lowerStrip,QColor labelColor)const{
        const int display=rulerMode(lowerStrip);
        const bool showFrames=display==TimeDisplay::Frames || display==TimeDisplay::Timecode;
        const double fps=s.fps>0?s.fps:24.;
        const double framesPerUnit=showFrames?1.:fps;
        int power=int(std::ceil(std::log10(3.*span/(framesPerUnit*timeWidth()))));
        if(showFrames)power=qMax(-1,power);
        const double minor=std::pow(10.,power);
        const double majorStep=10.*minor;
        // Graph strips run over the outliner column (retail 0xd74d0).
        const double startFrame=frameAtPixel(mode==2?valueGutter:0);
        const double endFrame=frameAtPixel(width());
        const double firstTick=std::floor(startFrame/(framesPerUnit*majorStep))*10.;
        const double lastTick=std::ceil(endFrame/(framesPerUnit*majorStep))*10.;
        p.save();
        if(p.fontMetrics().height()>stripHeight-5){
            auto font=p.font();font.setPixelSize(qMax(9,stripHeight-8));p.setFont(font);
        }
        const QFontMetrics fm=p.fontMetrics();
        const int baseline=lowerStrip?top+stripHeight-fm.descent()-1:top+fm.ascent();
        const int edge=lowerStrip?top:top+stripHeight-1;
        const int count=int(lastTick-firstTick);
        int labelRight=-4;
        for(int i=0;i<=count;++i){
            const double units=(firstTick+i)*minor;
            const int px=x(units*framesPerUnit);
            if(px<0 || px>=width())continue;
            const bool major=i%10==0;
            const int size=major?6:i%5==0?5:3;
            p.setPen(Qt::black);p.drawLine(px,edge,px,edge+(lowerStrip?size:-size));
            if(major){
                auto label=QString::number(units,'f',qMax(0,-power-1));
                const int labelWidth=fm.horizontalAdvance(label);
                const int labelLeft=px-labelWidth/2;
                if(labelLeft<qMax(mode==2?valueGutter:0,labelRight+4) || labelLeft+labelWidth>timeRight())continue;
                p.setPen(labelColor);p.drawText(labelLeft,baseline,label);
                labelRight=labelLeft+labelWidth;
            }
        }
        p.restore();
    }
    void drawMotionEditor(QPainter &p){
        int bottom=motionCanvasBottom();
        p.fillRect(rect(),QColor(80,80,80));
        p.fillRect(0,0,width(),motionBookmarkHeight,QColor(54,54,54));
        p.setPen(QColor(37,37,37));
        p.drawLine(0,0,width(),0);p.drawLine(0,motionBookmarkHeight,width(),motionBookmarkHeight);
        p.drawLine(0,0,0,height());p.drawLine(width()-1,0,width()-1,height());

        p.save();p.setClipRect(0,motionCanvasTop,width(),bottom-motionCanvasTop);
        // DrawTimeRegions_11c5c0: m_color94 (0x26) outside the shot, m_color84 inside.
        p.fillRect(0,motionCanvasTop,width(),bottom-motionCanvasTop,QColor(38,38,38));
        if(s.shotId!=-1)
            p.fillRect(x(first),motionCanvasTop,qMax(0,x(last+1)-x(first)),bottom-motionCanvasTop,QColor(128,128,128));
        drawMotionAudio(p);drawMotionSamples(p);
        p.restore();

        drawTimeTicks(p,motionBookmarkHeight+1,motionRulerHeight,false,QColor(205,205,205));
        drawTimeTicks(p,bottom,motionRulerHeight,true,QColor(205,205,205));
        p.setPen(Qt::black);p.drawLine(0,motionCanvasTop-1,width(),motionCanvasTop-1);
        p.drawLine(0,bottom,width(),bottom);
        motionOverlay(p);
        const int head=x(s.frame),top=motionBookmarkHeight+1;
        p.setPen(QColor(129,150,173));p.drawLine(head,motionCanvasTop-3,head,bottom);
        p.drawPixmap(head-upper.width()/2,top,upper);
        p.drawPixmap(head-lower.width()/2,bottom,lower);
        // CQMotionEditorOverlayView::paintEvent 0x19a270 draws a second
        // (green) head at the document preview time while previewing.
        if(int preview=previewHeadFrame();preview>=0){
            loadPreviewHeads();
            int px=x(preview);
            p.setPen(QColor(133,173,129));p.drawLine(px,motionCanvasTop-3,px,bottom);
            p.drawPixmap(px-upperPreview.width()/2,top,upperPreview);
            p.drawPixmap(px-lowerPreview.width()/2,bottom,lowerPreview);
            // x64: the preview time as a small tag under the ruler.
            auto label=s.time(preview);
            int w=p.fontMetrics().horizontalAdvance(label)+12;
            QRect tag(qBound(0,px-w/2,qMax(0,width()-w)),motionCanvasTop,w,p.fontMetrics().height()+4);
            p.fillRect(tag,QColor(133,173,129));p.setPen(Qt::black);p.drawText(tag,Qt::AlignCenter,label);
        }
        drawMarks(p);
    }
    // CMovieDoc::IsPreviewing / GetPreviewTime: viewport Shift-preview,
    // bookmark drags, Motion Editor hover and time-selection drags, and
    // Graph Editor key drags with edit preview.
    int previewHeadFrame()const{
        if(int frame=bookmarkRenderFrame();frame>=0)return frame;
        if(int frame=motionRenderFrame();frame>=0)return frame;
        if(mode==2)if(int frame=graphRenderFrame();frame!=s.frame)return frame;
        return -1;
    }
    QPixmap upperPreview,lowerPreview;
    void loadPreviewHeads(){
        if(upperPreview.isNull())upperPreview.load("tools:images/sfm/timeline_upper_previewhead.png");
        if(lowerPreview.isNull())lowerPreview.load("tools:images/sfm/timeline_lower_previewhead.png");
    }
    // CQTimestripWidget ctor (tsw_ctor.cpp:23) loads the full-region cursor.
    QCursor fullRegion;
    bool fullRegionLoaded=false;
    QCursor fullRegionCursor(){
        if(!fullRegionLoaded){
            fullRegionLoaded=true;
            QPixmap pixmap("tools:images/cursors/sfm_ts_full_region.png");
            fullRegion=pixmap.isNull()?QCursor(Qt::OpenHandCursor):QCursor(pixmap);
        }
        return fullRegion;
    }
    // DrawPlayhead_19a820 for the Clip and Graph editors: the line runs
    // from below the upper head pixmap to the top of the lower ruler, and
    // a green preview head follows while the document is previewing.
    void drawPlayheads(QPainter &p){
        const int top=mode==2?graphTop():27,bottom=mode==2?graphBottom():height()-19;
        auto head=[&](int frame,bool preview){
            const int a=x(frame);
            const QPixmap &up=preview?upperPreview:upper,&down=preview?lowerPreview:lower;
            p.setPen(preview?QColor(133,173,129):QColor(129,150,173));p.drawLine(a,top,a,bottom);
            p.drawPixmap(a-up.width()/2,top-up.height(),up);
            p.drawPixmap(a-down.width()/2,height()-down.height(),down);
        };
        head(s.frame,false);
        if(int preview=previewHeadFrame();preview>=0){loadPreviewHeads();head(preview,true);}
    }
    // CQMotionEditorView draws line segments between stored samples.
    // Keep these independent of the Graph Editor's interpolation handles.
    QStringList sampleRows;
    QMap<QString,int> sampleParts;
    bool showSamplePoints=false;
public:
    bool showSoundwave=false;
    void setMotionRows(const QStringList &ids,const QMap<QString,int> &parts){
        if(sampleRows==ids && sampleParts==parts)return;
        Floating::reset();sampleRows=ids;sampleParts=parts;update();
    }
private:
    int hoverInfinity=0;
    void infinityHighlight(int side){
        if(hoverInfinity!=side){hoverInfinity=side;update();}
    }
    // CQMotionEditorOverlayView (0x199750) spans both rulers and the canvas.
    void motionOverlay(QPainter &p){
        const int top=motionBookmarkHeight+1,bottom=height(),band=motionRulerHeight;
        const auto range = timeDrag.active ? timeDrag.preview : scrubMotionSelection();
        int px[4];
        motionSelectionPixels(px, range);
        QColor tint=Floating::active()?QColor(140,100,34):QColor(52,100,45);
        auto alpha=[&](int a){auto color=tint;color.setAlpha(a);return color;};
        p.save();p.setClipRect(0,top,width(),bottom-top);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(tint);
        if(px[2]>px[1])p.fillRect(px[1],top,px[2]-px[1],bottom-top,alpha(160));
        else p.drawLine(px[1],top,px[1],bottom);
        for(int side=0;side<2;++side){
            int outer=px[side?3:0],inner=px[side?2:1];
            int dx=inner-outer;
            if(!dx)continue;
            int type=motionDefaults.falloff[side];
            // BuildFalloffPolygon_199570 applies EaseValue twice, with
            // independent top and bottom edges and at most 100 columns.
            auto ease=[&](float t)->float{
                if(type==2)return float(std::sin(t*1.5707963267948966));
                if(type==3)return float(1.-std::cos(t*1.5707963267948966));
                if(type==4)return t*t*(3-2*t);
                return t;
            };
            // Keep retail's double ease for the four common choices.
            // Extended modes use the evaluator instead of a straight ramp.
            bool extended=type!=6 && (type<2 || type>4);
            int n=type==6?2:type==15?3:qBound(2,qAbs(dx),100);
            QPolygon polygon(2*n);
            for(int i=0;i<n;++i){
                float t=float(i)/(n-1),w=ease(ease(t));
                if(extended)w=i==n-1?1.f:QtMotionFalloff(t,type);
                int pos=outer+int(t*dx);
                if(type==15 && i==n-2)pos=inner;
                polygon[i]=QPoint(pos,int(bottom-band+band*w));
                polygon[2*n-i-1]=QPoint(pos,int(top+band-band*w));
            }
            QLinearGradient ramp(outer,0,inner,0);
            ramp.setColorAt(0,alpha(64));ramp.setColorAt(1,alpha(128));
            // Draw the gradient and the boundary separately so the
            // outline remains visible over both the shot and waveform.
            p.setPen(Qt::NoPen);p.setBrush(ramp);p.drawPolygon(polygon);
            p.setPen(tint.lighter(125));p.setBrush(Qt::NoBrush);p.drawPolygon(polygon);
        }
        p.setRenderHint(QPainter::Antialiasing,false);
        p.setPen(Qt::black);
        for(int x:{px[0]-1,px[3]})p.drawLine(x,top+band,x,bottom-band);
        p.setPen(QColor(255,255,255,160));
        for(int x:{px[1],px[2]})p.drawLine(x,top,x,bottom);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(tint);
        int n=(bottom-top)/20;
        float step=n ? float(bottom-top)/n : 0.f;
        for(int side:{-1,1}){
            if(!motionInfinite(range.ticks[side<0?1:2]))continue;
            int at=side<0?gut():width()-1;
            p.setBrush(side==hoverInfinity?tint:QColor(tint.red()/2,tint.green()/2,tint.blue()/2,160));
            for(int i=0;i<n;++i){
                QPolygon marker;
                marker<<QPoint(at,top+int(i*step))<<QPoint(at-side*10,top+int((i+.5f)*step))
                      <<QPoint(at,top+int((i+1)*step));
                p.drawConvexPolygon(marker);
            }
        }
        p.restore();
    }
    // RebuildSoundClipRects_11f810 adds a wave only for sound clips with
    // Show Waveform set, not muted at group, track or clip level, that
    // overlap the current shot. Solo exclusion is the x64 mixer's mute.
    void drawMotionAudio(QPainter &p){
        if(!showSoundwave || s.shotId==-1)return;
        p.save();p.setOpacity(.55);
        for(const auto &clip:s.clips){
            if(!clip.lane || !clip.showWave || clip.end<=left || clip.begin>=left+span)continue;
            if(clip.end<=first || clip.begin>last)continue;
            bool off=s.inheritedMute(clip) || s.excludedBySolo(clip) || clip.state.muted || clip.state.trackMuted;
            if(auto owner=soundOwner(clip.ref))off|=owner->state.muted || owner->state.trackMuted;
            if(off)continue;
            // UpdateView_11ec00: each wave band starts 10% down the
            // canvas and is 80% of its height.
            int canvasHeight=motionCanvasBottom()-motionCanvasTop;
            QRect wave(x(clip.begin)-1,motionCanvasTop+int(canvasHeight*.1),
                qMax(2,x(clip.end)-x(clip.begin)+2),qMax(1,int(canvasHeight*.8)));
            drawWave(p,clip,clip.state,wave,false);
        }
        p.restore();
    }
    void drawMotionSamples(QPainter &p){
        // ComputeBounds_11de70 shares one padded range per position
        // component across the entire selection. Quaternion tracks show
        // their angular distance from identity as a fraction of pi.
        GraphRange bounds[3];
        for(const auto &id:sampleRows){
            auto m=motions.constFind(id);
            if(m==motions.constEnd() || m->rotation)continue;
            for(const auto &k:m->keys)for(int i=0;i<3;++i)bounds[i].include(k.v[i]);
        }
        const QColor scalar(214,214,214),axis[]={QColor(214,66,79),QColor(67,192,60),QColor(70,102,214)};
        p.setBrush(Qt::NoBrush);
        const int sampleHeight=motionCanvasBottom()-motionCanvasTop-1;
        auto heightAt=[&](double fraction){return motionCanvasTop+qRound(sampleHeight*(1.-qBound(0.,fraction,1.)));};
        auto line=[&](const QPolygon &points,const QColor &tint){
            if(points.isEmpty())return;
            p.setPen(tint);
            if(points.first().x()>gut())p.drawLine(QPoint(gut(),points.first().y()),points.first());
            p.drawPolyline(points);
            if(points.last().x()<width())p.drawLine(points.last(),QPoint(width(),points.last().y()));
            if(showSamplePoints)for(const auto &point:points)p.drawEllipse(point,2,2);
        };
        for(const auto &id:sampleRows){
            if(auto c=curveFor(id)){
                QPolygon points;
                auto i=c->keys.upperBound(c->time(left));
                if(i!=c->keys.constBegin())--i;
                for(;i!=c->keys.constEnd();++i){
                    int px=x(c->frame(i.key()));
                    points<<QPoint(px,heightAt(i.value()));
                    if(px>=width())break;
                }
                line(points,scalar);
                continue;
            }
            auto m=motions.constFind(id);
            if(m==motions.constEnd() || !m->animated || m->keys.isEmpty())continue;
            int parts=(sampleParts.value(m->target)>>1)&7;
            QPolygon points[3];
            int start=qMax(0,m->index(m->log.tick(m->log,left))-1);
            for(int j=start;j<m->keys.size();++j){
                auto &k=m->keys.at(j);int px=x(m->log.frame(m->log,k.tick));
                if(m->rotation)points[0]<<QPoint(px,heightAt(2.*std::acos(qMin(1.,std::fabs(double(k.v[3]))))/3.141592653589793));
                else for(int i=0;i<3;++i)if(parts&(1<<i)){
                    auto &r=bounds[i];
                    points[i]<<QPoint(px,heightAt((k.v[i]-r.lo+.1)/(r.hi-r.lo+.2)));
                }
                if(px>=width())break;
            }
            if(m->rotation)line(points[0],scalar);
            else for(int i=0;i<3;++i)line(points[i],axis[i]);
        }
    }
