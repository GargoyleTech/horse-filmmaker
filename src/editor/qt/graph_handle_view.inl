    struct Handle {
        QString id;
        int tick=0,side=0;
        QLineF line;
        bool weighted=false,broken=false;
    };
    // Resolve each side against the next authored bookmark on this row.
    // The dense samples that implement a curve are not extra handles.
    QVector<Tangent> handlePair(const Curve *c,int tick,const SampleMask &mask,bool visible,bool framing=false)const{
        QVector<Tangent> result;
        const auto &data=c->keys;
        auto at=data.constFind(tick);
        if(at==data.constEnd() || mask.contains(tick))return result;
        const auto preview=dragShapes.constFind(c->id);
        for(int side:{-1,1}){
            auto n=at;
            if(side<0){
                while(n!=data.constBegin()){--n;if(!mask.contains(n.key()))break;}
                if(n==at || mask.contains(n.key()))continue;
            }else{
                do{++n;}while(n!=data.constEnd() && mask.contains(n.key()));
                if(n==data.constEnd())continue;
            }
            // Display keeps every handle, as retail 0xddcf0 has no spacing
            // or shot test. Editing still needs an in-shot neighbor.
            if(!visible && !inShot(c->frame(n.key())))continue;
            auto left=side<0?n:at,right=side<0?at:n;
            Tangent t={{left.key(),c->frame(left.key()),left.value()},
                       {right.key(),c->frame(right.key()),right.value()},{0,0},side};
            // Adjacent native ticks have no room for a tangent but are
            // still neighboring keys for Frame Selection.
            if(!visible && double(t.b.tick)-t.a.tick<=1){
                if(framing)result.append(t);
                continue;
            }
            // Display skips segments that are off the canvas, between
            // adjacent ticks, or too narrow to hold a usable handle, before
            // fitting. eachHandle hides such a side rather than treating it
            // as a lone endpoint, so dense curves stay cheap to paint and
            // hit-test and tiny handles do not cover their keys.
            if(visible && (double(t.b.tick)-t.a.tick<=1 || x(t.b.frame)<gutter-70 || x(t.a.frame)>width()+70 ||
                           x(t.b.frame)-x(t.a.frame)<12))continue;
            if(visible && preview!=dragShapes.constEnd() && preview->contains(t.a.tick))t.shape=preview->value(t.a.tick);
            else t.shape=fitSegment(t,data,nullptr,c->id);
            result.append(t);
        }
        return result;
    }
    // Retail MoveKeys 0x73cf20 edits a selected side through the key's own
    // in/out time and delta, with no neighbor needed. Report the sides that
    // have no editable segment for that reason: no authored neighbor (the
    // first key's in side, the last key's out side) or a neighbor outside
    // the shot. Adjacent native ticks stay excluded. A lone side returns
    // a==b; an outside neighbor fills in the segment and its fitted shape.
    bool endpointSide(const Curve *c,int tick,const SampleMask &mask,int side,Tangent &out)const{
        const auto &data=c->keys;
        auto at=data.constFind(tick);
        if(at==data.constEnd() || mask.contains(tick))return false;
        auto n=at;
        bool found=false;
        if(side<0){
            while(n!=data.constBegin()){--n;if(!mask.contains(n.key())){found=true;break;}}
        }else for(++n;n!=data.constEnd();++n)if(!mask.contains(n.key())){found=true;break;}
        const GraphBlock::Entry self={tick,c->frame(tick),at.value()};
        out={self,self,{0,0},side};
        if(!found)return true;
        if(inShot(c->frame(n.key())))return false;
        const GraphBlock::Entry other={n.key(),c->frame(n.key()),n.value()};
        out.a=side<0?other:self;out.b=side<0?self:other;
        if(double(out.b.tick)-out.a.tick<=1)return false;
        out.shape=fitSegment(out,data,nullptr,c->id);
        return true;
    }
    // Display pixels per native tick next to a key, toward side.
    double pixelsPerTick(const Curve *c,int tick,int side)const{
        const qint64 room=side>0?qint64(INT_MAX)-1-tick:qint64(tick)-qint64(INT_MIN)-1;
        const int r=int(qMin<qint64>(100000,room));
        if(r<=0 || span<=0)return 0;
        const double p=(c->frame(tick+side*r)-c->frame(tick))*side*timeWidth()/span/r;
        return qIsFinite(p) && p>0?p:0;
    }
    QLineF tangentLine(const Curve *c,const Tangent &t,bool weighted)const{
        const auto &k=t.side>0?t.a:t.b;
        double w=t.side>0?t.shape.w0:t.shape.w1;
        double dx=(t.b.frame-t.a.frame)*timeWidth()/span;
        double dy=-(t.side>0?t.shape.m0:t.shape.m1)*graphScaleHeight()/nativeDelta(c,high-low);
        QPointF start(x(k.frame),graphY(c,k.value));
        QLineF line(start,start+QPointF(dx,dy)*(t.side*w));
        if(!weighted)line.setLength(60.);
        return line;
    }
    // A side with no authored neighbor uses the key's stored offset, or
    // mirrors the other side as graph_insert seeds new endpoint keys.
    QLineF loneTangent(const Curve *c,int tick,float value,const TangentState &state,int side,
                       const QLineF *other,bool weighted)const{
        int time=side<0?state.inTime:state.outTime;
        double delta=side<0?state.inDelta:state.outDelta;
        if(time<=0){
            time=side<0?state.outTime:state.inTime;
            delta=side<0?-state.outDelta:-state.inDelta;
        }
        if(qAbs(qint64(tick)+qint64(side)*time)>=INT_MAX)time=0;
        QPointF start(x(c->frame(tick)),graphY(c,value)),v;
        if(time>0)v=QPointF((c->frame(tick+side*time)-c->frame(tick))*timeWidth()/span,
                            -delta*graphScaleHeight()/nativeDelta(c,high-low));
        else if(other)v=other->p1()-other->p2();
        if(!qIsFinite(v.x()) || !qIsFinite(v.y()) || std::hypot(v.x(),v.y())<1.e-9 || side*v.x()<0)v=QPointF(side,0);
        QLineF line(start,start+v);
        if(!weighted || time<=0)line.setLength(60.);
        return line;
    }
    // Retail 0xddcf0 hides the in side after a stepped key and the out
    // side of a stepped key. Endpoints use the key's own offsets.
    template<class Visitor> void eachHandle(bool previous,const Visitor &visit)const{
        if(mode!=2 || !curve || (drag && !tangentSide) || high<=low || graphScaleHeight()<=1 || width()<=gutter)return;
        auto row=[&](Curve *c,const SampleMask &keys,const SampleMask &hidden){
            // An endpoint tangent drag previews through its proposed state.
            const auto preview=dragStates.constFind(c->id);
            const auto states=preview!=dragStates.constEnd()?preview.value():graphTangentState.value(c->id);
            const auto &data=c->keys;
            for(int t:keys){
                auto at=data.constFind(t);
                if(at==data.constEnd() || hidden.contains(t))continue;
                const auto state=states.value(t);
                const bool weighted=state.flags&4;
                // Unweighted handles stay within 61 px of their key.
                int kx=x(c->frame(t));
                if(!weighted && (kx<gutter-70 || kx>width()+70))continue;
                auto prev=at,next=at;
                bool hasPrev=false,hasNext=false;
                while(prev!=data.constBegin()){--prev;if(!hidden.contains(prev.key())){hasPrev=true;break;}}
                for(++next;next!=data.constEnd();++next)if(!hidden.contains(next.key())){hasNext=true;break;}
                // A weighted handle stays inside its neighbor span, and a
                // lone side points away from the key, so cull spans that
                // lie wholly off the canvas.
                if(weighted){
                    // A lone weighted side takes its length from the stored
                    // offset, so extend by its projected end instead.
                    double lo=hasPrev?x(c->frame(prev.key())):qMin(double(kx),loneTangent(c,t,at.value(),state,-1,nullptr,true).x2());
                    double hi=hasNext?x(c->frame(next.key())):qMax(double(kx),loneTangent(c,t,at.value(),state,1,nullptr,true).x2());
                    // 70 px also covers the 60 px fallback stem.
                    if(hi<gutter-70 || lo>width()+70)continue;
                }
                const bool stepped=state.outMode==3;
                const bool prevStepped=hasPrev && states.value(prev.key()).outMode==3;
                const bool drawIn=hasPrev?!prevStepped:!stepped;
                const bool drawOut=!stepped && (hasNext || !hasPrev || !prevStepped);
                QLineF lines[2];bool have[2]={false,false};
                for(const auto &pair:handlePair(c,t,hidden,true)){
                    int i=pair.side>0;
                    lines[i]=tangentLine(c,pair,weighted);have[i]=true;
                    if(lines[i].length()<1.e-9)lines[i]=loneTangent(c,t,at.value(),state,pair.side,nullptr,false);
                }
                // A side whose neighbor segment handlePair culled for display
                // is hidden, not drawn as a lone endpoint.
                const bool neighbor[2]={hasPrev,hasNext};
                for(int i=0;i<2;++i)if(!have[i] && !neighbor[i])
                    lines[i]=loneTangent(c,t,at.value(),state,i?1:-1,have[!i]?&lines[!i]:nullptr,weighted);
                Handle h{c->id,t,-1,lines[0],weighted,!(state.flags&2)};
                if(drawIn && (have[0] || !hasPrev))visit(h);
                h.side=1;h.line=lines[1];h.broken=false;
                if(drawOut && (have[1] || !hasNext))visit(h);
            }
        };
        if(multi()){
            const auto &set=previous?beforeRows:chosenRows;
            for(const auto &id:rows)if(!set.value(id).isEmpty())if(auto c=rowCurve(id))
                row(c,set.value(id),rowMask(id));
        }else row(curve,previous?prior:picked,sampleMask());
    }
    static int sideBit(int side){return side<0?1:2;}
    bool isHandleSelected(const Handle &h)const{
        return handleSelection.value(h.id).value(h.tick)&sideBit(h.side);
    }
    void paintTangents(QPainter &p)const{
        p.save();p.setRenderHint(QPainter::Antialiasing);
        p.setClipRect(QRect(gutter,graphTop(),width()-gutter,graphBottom()-graphTop()),Qt::IntersectClip);
        // SoftGraphViewXform colors: tangent (96,64,64), selected
        // (255,255,32), and (64,64,128) for the in side of a broken key.
        // Weighted ends are filled squares; unweighted ones are outlined
        // squares one pixel past the 60 px stem.
        eachHandle(false,[&](const Handle &h){
            bool selected=isHandleSelected(h);
            QColor color=selected?QColor(255,255,32):h.broken?QColor(64,64,128):QColor(96,64,64);
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(color,1.));p.drawLine(h.line);
            p.setRenderHint(QPainter::Antialiasing,false);
            QLineF end=h.line;
            if(!h.weighted)end.setLength(h.line.length()+1.);
            QPoint c=end.p2().toPoint();
            if(h.weighted)p.fillRect(c.x()-2,c.y()-2,5,5,color);
            else{p.setBrush(Qt::NoBrush);p.drawRect(c.x()-2,c.y()-2,4,4);}
        });
        p.restore();
    }
    // Retail 0xdda70 redraws each segment beside a selected key in
    // (224,224,224), including the hold before the first or after the
    // last key. Clip the drawn polyline to those key spans.
    void paintSelectedSegments(QPainter &p,const Curve *c,const Keys &shown,const SampleMask &chosen,
                               const SampleMask &mask,const QPolygonF &path,qreal penWidth)const{
        if(chosen.isEmpty() || path.size()<2)return;
        QVector<int> authored;
        for(auto i=shown.constBegin();i!=shown.constEnd();++i)
            if(!mask.contains(i.key()) || chosen.contains(i.key()))authored<<i.key();
        QVector<QPair<int,int>> spans;
        for(int i=0;i<authored.size();++i){
            if(!chosen.contains(authored[i]))continue;
            int l=i>0?x(c->frame(authored[i-1])):gutter-1,r=i+1<authored.size()?x(c->frame(authored[i+1])):width()+1;
            if(!spans.isEmpty() && l<=spans.last().second)spans.last().second=qMax(spans.last().second,r);
            else spans.append({l,r});
        }
        // Spans are sorted and disjoint, so the region appends cheaply and
        // the polyline is drawn once however many spans there are.
        QRegion region;
        for(const auto &extent:spans){
            if(extent.second<gutter || extent.first>width())continue;
            region+=QRect(extent.first,graphTop()-2,qMax(1,extent.second-extent.first),graphBottom()-graphTop()+4);
        }
        if(region.isEmpty())return;
        p.save();
        p.setClipRegion(region,Qt::IntersectClip);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor(224,224,224),penWidth));p.drawPolyline(path);
        p.restore();
    }
    // SoftGraphViewXform keys are 5 px squares: black, or (255,255,32)
    // when selected. A key whose handle is selected turns black again.
    QColor keyGlyphColor(const QString &id,int tick,bool chosen)const{
        return chosen && !handleSelection.value(id).value(tick)?QColor(255,255,32):QColor(0,0,0);
    }
    Handle hitTangent(QPoint point)const{
        Handle hit;
        double best=7;
        eachHandle(false,[&](const Handle &h){
            // A stem shorter than 5 px sits on its key; clicking there
            // must still pick the key.
            if(h.line.length()<5)return;
            double d=QLineF(h.line.p2(),point).length();
            if(d>6){
                // Retail also picks a handle along its stem. Leave room
                // around the center so clicking the key still moves it.
                QPointF v=h.line.p2()-h.line.p1(),w=QPointF(point)-h.line.p1();
                double u=(v.x()*w.x()+v.y()*w.y())/(h.line.length()*h.line.length());
                if(u<0 || u>1 || u*h.line.length()<8)return;
                d=QLineF(point,h.line.pointAt(u)).length()+4.;
            }
            if(d<best){best=d;hit=h;}
        });
        return hit;
    }
    static bool lineInBox(const QRect &box,const QLineF &l){
        QRectF r(box);
        if(r.contains(l.p1()) || r.contains(l.p2()))return true;
        QPointF corners[]={r.topLeft(),r.topRight(),r.bottomRight(),r.bottomLeft(),r.topLeft()};
        QPointF pt;
        for(int i=0;i<4;++i)
            if(l.intersects(QLineF(corners[i],corners[i+1]),&pt)==QLineF::BoundedIntersection)return true;
        return false;
    }
    // Preserve the key selection from mouse-down so a marquee across a
    // stem works even after its first motion has crossed empty space.
    void selectHandles(const HandleSelection &hits,Qt::KeyboardModifiers mods){
        bool ctrl=mods&Qt::ControlModifier,alt=mods&Qt::AltModifier;
        if(ctrl || alt || (mods&Qt::ShiftModifier)){handleSelection=previousHandles;chosenRows=beforeRows;picked=prior;}
        else{handleSelection.clear();picked.clear();chosenRows.clear();}
        for(auto i=hits.constBegin();i!=hits.constEnd();++i){
            auto &selected=multi()?chosenRows[i.key()]:picked;
            auto &sides=handleSelection[i.key()];
            for(auto j=i->constBegin();j!=i->constEnd();++j){
                int tick=j.key(),bits=j.value();
                if(ctrl && !alt)bits^=sides.value(tick);
                if(alt && !ctrl)bits=sides.value(tick)&~bits;
                if(!bits){if(sides.remove(tick))selected.remove(tick);}
                else{selected.insert(tick);sides[tick]=bits;}
            }
            if(sides.isEmpty())handleSelection.remove(i.key());
        }
    }
    // Retail 0xd34e0 expands even a stationary click by two pixels.
    QRect graphBoxRect()const{
        return QRect(press,corner).normalized().adjusted(-2,-2,2,2)
            .intersected(QRect(gutter,graphTop(),width()-gutter,graphBottom()-graphTop()));
    }
    bool selectGraphBox(Qt::KeyboardModifiers mods,bool final){
        const QRect rect=graphBoxRect();
        const bool ctrl=mods&Qt::ControlModifier,alt=mods&Qt::AltModifier;
        const bool keep=ctrl || alt || (mods&Qt::ShiftModifier);
        handleSelection.clear();
        if(multi())chosenRows=keep?beforeRows:SampleMasks{};
        else picked=keep?prior:SampleMask{};
        if(rect.isEmpty())return false;
        auto each=[&](auto visit){
            if(multi()){
                for(const auto &id:rows)if(auto c=rowCurve(id))visit(c,rowMask(id),chosenRows[id]);
            }else visit(curve,sampleMask(),picked);
        };
        // 0xd3250 tests all active components before considering any stems.
        // A toggled-off key still counts as a hit.
        bool found=false;
        each([&](const Curve *c,const SampleMask &mask,SampleMask &selection){
            for(auto i=c->keys.constBegin();i!=c->keys.constEnd();++i){
                double f=c->frame(i.key());
                if(mask.contains(i.key()) || !inShot(f) || !rect.contains(QPoint(x(f),graphY(c,i.value()))))continue;
                found=true;
                if((alt && !ctrl) || (ctrl && !alt && selection.contains(i.key())))selection.remove(i.key());
                else{selection.insert(i.key());if(!multi())key=i.key();}
            }
        });
        pickTier=0;
        if(found)return true;
        HandleSelection hits;
        eachHandle(true,[&](const Handle &h){
            if(lineInBox(rect,h.line))hits[h.id][h.tick]|=sideBit(h.side);
        });
        if(!hits.isEmpty()){selectHandles(hits,mods);pickTier=1;return true;}
        // Sample native curves only on release. Use the same polyline as
        // paint so quaternion wraps and weighted curves follow the display.
        if(!final)return false;
        each([&](const Curve *c,const SampleMask &mask,SampleMask &selection){
            if(c->keys.isEmpty())return;
            const auto path=graphRowPath(c,c->keys);
            bool crossed=false;
            for(int i=1;i<path.size();++i){
                if(qMin(path[i-1].x(),path[i].x())>rect.right()+1 || qMax(path[i-1].x(),path[i].x())<rect.left())continue;
                if(lineInBox(rect,QLineF(path[i-1],path[i]))){crossed=true;break;}
            }
            if(!crossed)return;
            // 0x722c00 toggles an entire component together. A partial
            // selection therefore becomes a complete one on Ctrl-click.
            SampleMask authored;
            for(auto i=c->keys.constBegin();i!=c->keys.constEnd();++i)
                if(!mask.contains(i.key()) && inShot(c->frame(i.key())))authored.insert(i.key());
            if(authored.isEmpty())return;
            found=true;
            if((alt && !ctrl) || (ctrl && !alt && selection.contains(authored)))selection.subtract(authored);
            else selection.unite(authored);
        });
        if(found)pickTier=2;
        syncSelection();
        return found;
    }
    // CQGraphEditorView::DrawRubberBand 0xd1500. The selection changes only
    // on release. Meanwhile keys in the band are drawn as they will change
    // (0xdd660): green m_c10 to add, blue m_c11 to remove. The band is an
    // unfilled m_c6 outline without antialiasing.
    void drawGraphBox(QPainter &p)const{
        const QRect rect=graphBoxRect();
        const auto mods=QApplication::keyboardModifiers();
        const bool ctrl=mods&Qt::ControlModifier,alt=mods&Qt::AltModifier;
        const bool keep=ctrl || alt || (mods&Qt::ShiftModifier);
        auto preview=[&](const Curve *c,const SampleMask &mask,const SampleMask &before){
            const SampleMask empty;
            const SampleMask &selection=keep?before:empty;
            for(auto i=c->keys.constBegin();i!=c->keys.constEnd();++i){
                double f=c->frame(i.key());if(mask.contains(i.key()) || !inShot(f))continue;
                const QPoint pt(x(f),graphY(c,i.value()));
                if(!rect.contains(pt))continue;
                const bool selected=selection.contains(i.key());
                if(alt && !ctrl && !selected)continue;
                const bool remove=(alt && !ctrl) || (ctrl && !alt && selected);
                p.fillRect(pt.x()-2,pt.y()-2,5,5,remove?QColor(64,64,255):QColor(32,255,32));
            }
        };
        if(!rect.isEmpty()){
            if(multi()){
                for(const auto &id:rows)if(auto c=rowCurve(id))preview(c,rowMask(id),beforeRows.value(id));
            }else if(curve)preview(curve,sampleMask(),prior);
        }
        if(!moved)return;
        p.save();p.setRenderHint(QPainter::Antialiasing,false);
        p.setPen(QColor(192,192,192,128));p.setBrush(Qt::NoBrush);
        p.drawRect(rect);
        p.restore();
    }
    QString tangentMessage()const{
        if(!validMove)return tr("   Cannot apply tangent here");
        if(dragWeight>0)return tr("   Weight %1%").arg(dragWeight*100,0,'f',1);
        // A lone weighted side has no segment to take a percentage of.
        if(dragWeight<0)return tr("   Weighted");
        return tr("   Unweighted");
    }
