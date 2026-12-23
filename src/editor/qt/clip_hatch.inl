    // CQTimelineTrackClipsView::PaintClip 0x1869c0 and PaintStripes 0x186260,
    // called by paintEvent 0x188340 for the clip of the active drag. Slanted
    // stripes tinted by time scale (g_ClipColorNormal yellow at 1, Slow green,
    // Fast red, alternating with black) run 4 px above and below the proposed
    // clip and fade out 125 px past each edge. They are brighter (alpha 120
    // instead of 60) over the estimated source media range, and a white 4 px
    // bar marks media zero. The clips paint over the hatch afterwards. An
    // in/out roll hatches the outgoing clip's upper and the incoming clip's
    // lower half.
    static QColor hatchScaleColor(float scale){
        if(scale==1.f)return QColor(255,255,0);
        return scale<1.f?QColor(0,255,0):QColor(255,0,0);
    }
    static QBrush hatchFade(QColor color,const QRectF &r,int from,int to){
        QLinearGradient gradient(r.x(),0,r.right(),0);
        color.setAlpha(from);gradient.setColorAt(0,color);
        color.setAlpha(to);gradient.setColorAt(1,color);
        return QBrush(gradient);
    }
    static void paintHatchStripes(QPainter &p,const QRectF &rect,double offset,double scale,
                                  const QBrush &first,const QBrush &second,bool flip){
        const double h=rect.height();
        if(h<=0 || rect.width()<=0 || !(scale>0) || !qIsFinite(scale) || !qIsFinite(offset))return;
        const double w=qMax(2.0,h*.25/scale),slant=h/scale,period=w*2;
        if(!qIsFinite(slant) || !qIsFinite(period) || (rect.width()+slant)/period>4000)return;
        const double start=offset-(std::floor((offset-rect.x())/period)+3.)*period;
        QPainterPath path;
        if(flip){
            path.moveTo(0,h);path.lineTo(w,h);path.lineTo(slant+w,0);path.lineTo(slant,0);
        }else{
            path.moveTo(0,0);path.lineTo(slant,h);path.lineTo(slant+w,h);path.lineTo(w,0);
        }
        path.closeSubpath();
        path.translate(start,rect.y());
        for(double px=start;px<rect.x()+rect.width()+period;px+=period){
            p.fillPath(path,first);path.translate(w,0);
            p.fillPath(path,second);path.translate(w,0);
        }
    }
    // EstimateMediaRange_17e680 in parent ticks for a proposed state: the
    // PCM length for sounds, the authored content bounds (AuxMediaRange) for
    // channel and effects clips, rescaled for a stretch preview.
    bool hatchMediaRange(const Clip &c,const ClipState &a,float scale,double &lo,double &hi)const{
        const double zero=double(a.start)-a.offset;
        if(!c.wave.isEmpty()){
            const auto wave=waves.constFind(c.wave);
            const double rate=double(scale)*c.ref.pitch;
            if(wave==waves.constEnd() || wave->rate<=0 || wave->channels<=0 || !(rate>0) || !qIsFinite(rate))return false;
            lo=zero;hi=zero+wave->count()*10000./(wave->rate*rate);
            return qIsFinite(hi);
        }
        int begin=0,end=0;
        if(!c.ref.mediaRange || !c.ref.clip || !(c.ref.scale>0) || !c.ref.mediaRange(c.ref.clip,begin,end))return false;
        const double original=double(c.state.start)-c.state.offset,ratio=double(c.ref.scale)/scale;
        lo=zero+(begin-original)*ratio;hi=zero+(end-original)*ratio;
        return qIsFinite(lo) && qIsFinite(hi);
    }
    double hatchPixel(const Clip &c,double tick)const{
        if(!qIsFinite(tick))return 0;
        return x(clipEdgeFrame(c,int(qBound(double(-INT_MAX+1),std::floor(tick+.5),double(INT_MAX-1)))));
    }
    void paintDragHatch(QPainter &p,const Clip &c,const ClipState &a,float scale,const QRectF &rect,
                        bool flip,int above,int below){
        if(!(scale>0) || !qIsFinite(scale) || rect.width()<=0)return;
        const double offset=hatchPixel(c,double(a.start)-a.offset);
        QColor color=hatchScaleColor(scale),stripe(0,0,0),mediaColor=color,mediaStripe=stripe;
        color.setAlpha(60);stripe.setAlpha(60);mediaColor.setAlpha(120);mediaStripe.setAlpha(120);
        const QRectF body=rect.adjusted(0,-above,0,below);
        double lo=0,hi=0;
        const bool hasMedia=hatchMediaRange(c,a,scale,lo,hi);
        QRectF media;
        if(hasMedia){
            const double l=hatchPixel(c,lo),r=hatchPixel(c,hi);
            media=QRectF(QPointF(qMin(l,r),body.top()),QPointF(qMax(l,r),body.bottom()));
        }
        p.save();
        p.setRenderHint(QPainter::Antialiasing,true);
        auto band=[&](const QRectF &r,const QBrush &a1,const QBrush &a2){
            if(r.isEmpty())return;
            p.save();p.setClipRect(r,Qt::IntersectClip);
            // Stripe only the visible part: clips are not clamped to the
            // viewport and may be far wider than the view when zoomed in.
            // The phase follows offset, so the stripes stay in place.
            bool invertible=false;
            const QTransform back=p.worldTransform().inverted(&invertible);
            QRectF shown=p.clipBoundingRect();
            if(invertible)shown&=back.mapRect(QRectF(p.window()));
            // Clamp horizontally only: the band height sets the stripe slant.
            if(shown.width()>0 && shown.height()>0)
                paintHatchStripes(p,QRectF(shown.left(),r.top(),shown.width(),r.height()),offset,scale,a1,a2,flip);
            p.restore();
        };
        band(body,QBrush(color),QBrush(stripe));
        if(hasMedia)band(body&media,QBrush(mediaColor),QBrush(mediaStripe));
        const QRectF before(body.left()-125,body.top(),125,body.height());
        band(before,hatchFade(color,before,0,60),hatchFade(stripe,before,0,60));
        if(hasMedia){
            const QRectF m=before&media;
            band(m,hatchFade(mediaColor,m,0,120),hatchFade(mediaStripe,m,0,120));
        }
        const QRectF after(body.right(),body.top(),125,body.height());
        band(after,hatchFade(color,after,60,0),hatchFade(stripe,after,60,0));
        if(hasMedia){
            const QRectF m=after&media;
            band(m,hatchFade(mediaColor,m,120,0),hatchFade(mediaStripe,m,120,0));
        }
        // FillVerticalBar_1868c0 at media zero, clip height, inside the hatch.
        if(offset>=before.left() && offset<=after.right())
            p.fillRect(QRectF(offset-2,rect.top(),4,rect.height()),Qt::white);
        p.restore();
    }
    void drawDragHatch(QPainter &p,const QMap<int,int> &tops){
        if(trackDrag || reorder)return;
        if(auxDrag){
            const Clip *c=auxMoved?draggedAux():nullptr;
            const auto top=c?tops.constFind(auxLane):tops.constEnd();
            if(!c || top==tops.constEnd())return;
            paintDragHatch(p,*c,auxPreview,auxScale>0?auxScale:c->ref.scale,
                           QRectF(auxRect(*c,top.value(),auxPreview)),true,4,4);
            return;
        }
        if(parentEdge || !clipDragged || dragClip<0 || dragClip>=s.clips.size() || !preview.contains(dragClip))return;
        const auto &c=s.clips[dragClip];
        const auto top=tops.constFind(c.lane);
        if(top==tops.constEnd())return;
        auto rectFor=[&](int i){
            const auto &k=s.clips[i];
            const auto a=preview.value(i,k.state);
            return QRectF(clipRect(k,top.value(),clipEdgeFrame(k,a.start),clipEdgeFrame(k,a.end())));
        };
        if(action==RollStart || action==RollEnd){
            int other=-1;
            for(auto it=preview.cbegin();it!=preview.cend();++it){
                const auto &k=s.clips[it.key()];
                if(it.key()!=dragClip && k.lane==c.lane && k.trackId==c.trackId){other=it.key();break;}
            }
            if(other>=0){
                const bool earlier=s.clips[other].state.start<c.state.start;
                const int out=earlier?other:dragClip,in=earlier?dragClip:other;
                QRectF upper=rectFor(out),lower=rectFor(in);
                upper.setBottom(upper.y()+upper.height()*.5);
                lower.setTop(lower.y()+lower.height()*.5);
                paintDragHatch(p,s.clips[out],preview.value(out),s.clips[out].ref.scale,upper,true,4,0);
                paintDragHatch(p,s.clips[in],preview.value(in),s.clips[in].ref.scale,lower,false,0,4);
                return;
            }
        }
        paintDragHatch(p,c,preview.value(dragClip),trimScale>0?trimScale:c.ref.scale,rectFor(dragClip),true,4,4);
    }
