    bool toggleHandleOnClick=false;
    // Set when a press grabbed a specific handle rather than a middle drag.
    bool tangentGrabbed=false;
    bool pressTangent(QMouseEvent *e){
        previousHandles=handleSelection;
        auto h=hitTangent(e->pos());
        if(!h.side)return false;
        int t=0;
        auto c=multi()?rowAt(e->pos(),t):nearestKey(e->pos(),t)?curve:nullptr;
        // Yield to any key nearestKey/rowAt would pick when the click is
        // at least as close to that key as to the handle's tip.
        if(c && !(multi()?rowMask(c->id):sampleMask()).contains(t)){
            const QPoint keyAt(x(c->frame(t)),graphY(c,c->keys.value(t)));
            const int manhattan=(keyAt-e->pos()).manhattanLength();
            if(manhattan<=5 || (manhattan<10 && QLineF(keyAt,e->pos()).length()<=QLineF(h.line.p2(),e->pos()).length()))return false;
        }
        press=corner=e->pos();prior=picked;beforeRows=chosenRows;startFrame=s.frame;moved=false;
        auto mods=e->modifiers();
        toggleHandleOnClick=isHandleSelected(h) && (mods&Qt::ControlModifier) && !(mods&Qt::AltModifier);
        if(!isHandleSelected(h) || (mods&Qt::AltModifier)){
            HandleSelection hits;hits[h.id][h.tick]=sideBit(h.side);
            selectHandles(hits,mods);
        }
        if(!multi())key=h.tick;
        if(e->button()==Qt::RightButton){recordPick(1);update();keyMenu(e->globalPos());return true;}
        if(!isHandleSelected(h)){recordPick(1);update();return true;}
        tangentRow=h.id;tangentSide=h.side;tangentTick=h.tick;tangentGrabbed=true;
        drag=nextGesture();initial=curve->keys;
        if(multi())for(auto i=handleSelection.constBegin();i!=handleSelection.constEnd();++i)
            if(auto track=rowCurve(i.key()))initialRows[i.key()]=track->keys;
        breakTangents=mods&Qt::ControlModifier;
        setCursor(Qt::CrossCursor);update();return true;
    }
    // Proposed tangent state per row while an endpoint side is dragged.
    QMap<QString,TangentKeys> dragStates;
    // nothing is set when no selected side on this row can be edited
    // (adjacent-tick neighbors, or no handle selected on a picked key).
    bool adjustHandles(GraphChange &edit,QPoint delta,bool *nothing=nullptr){
        const auto id=curve->id;
        const auto sides=handleSelection.value(id);
        const auto old=graphTangentState.value(id);
        edit.values=curve->keys;edit.generated=sampleMask();edit.selection=picked;
        QMap<int,Tangent> segments,outside;
        bool stateOnly=false;
        struct Side { Tangent t; bool segment; };
        for(auto it=sides.constBegin();it!=sides.constEnd();++it){
            int tick=it.key();if(!picked.contains(tick))continue;
            auto state=old.value(tick);
            bool weighted=state.flags&4,unified=(state.flags&2) && !breakTangents;
            QVector<Side> list;
            for(const auto &t:handlePair(curve,tick,edit.generated,false))list.append({t,true});
            // Retail MoveKeys 0x73cf20 also edits the first key's in side,
            // the last key's out side and a side whose neighbor lies outside
            // the shot, through the key's own offsets alone.
            for(int side:{-1,1}){
                bool segment=false;
                for(const auto &e:list)if(e.t.side==side)segment=true;
                Tangent t;
                if(!segment && endpointSide(curve,tick,edit.generated,side,t))list.append({t,false});
            }
            // The grabbed handle itself must be editable. Otherwise the drag
            // would only move other handles, or drive the opposite side and
            // mirror it against the pointer.
            if(tangentGrabbed && id==tangentRow && tick==tangentTick){
                bool editable=false;
                for(const auto &e:list)if(e.t.side==tangentSide)editable=true;
                if(!editable){if(nothing)*nothing=false;return false;}
            }
            // The displayed handle of each editable side, as eachHandle
            // draws it, is where the pointer offset starts.
            QLineF lines[2];bool have[2]={false,false};
            for(const auto &e:list)if(e.segment || e.t.a.tick!=e.t.b.tick){
                int i=e.t.side>0;
                lines[i]=tangentLine(curve,e.t,weighted);have[i]=true;
                if(!e.segment && lines[i].length()<1.e-9)lines[i]=loneTangent(curve,tick,curve->keys.value(tick),state,e.t.side,nullptr,false);
            }
            // eachHandle mirrors a lone side only against a side that
            // handlePair keeps for display, so narrow or off-canvas
            // segments do not seed the mirror here either.
            bool shown[2]={false,false};
            for(const auto &p:handlePair(curve,tick,edit.generated,true))shown[p.side>0]=true;
            for(const auto &e:list)if(!e.segment && e.t.a.tick==e.t.b.tick){
                int i=e.t.side>0;
                lines[i]=loneTangent(curve,tick,curve->keys.value(tick),state,e.t.side,have[!i] && shown[!i]?&lines[!i]:nullptr,weighted);
            }
            int driver=it.value()==3?tangentSide:it.value()==1?-1:1;
            if(unified && list.size()==1)driver=list.first().t.side;
            double ratio=1;
            QPointF direction;
            for(int pass=0;pass<2;++pass)for(const auto &e:list){
                const auto &t=e.t;
                bool follow=unified && t.side!=driver;
                if(follow!=(pass==1) || (!follow && !(it.value()&sideBit(t.side))))continue;
                const auto line=lines[t.side>0];
                auto v=line.p2()-line.p1();
                if(follow)v=-direction*(line.length()*ratio);
                else v+=QPointF(delta);
                if(graphScaleHeight()<=1)return false;
                if(!e.segment){
                    // Write only the key's stored offset, as 0x73cf20 does.
                    // An unweighted side stores its 60 px display vector
                    // plus the pointer offset (ApplyMoveUnweighted 0x733940).
                    const bool lone=t.a.tick==t.b.tick;
                    const double ppt=pixelsPerTick(curve,tick,t.side);
                    if(ppt<=0)return false;
                    if(!weighted && std::hypot(v.x(),v.y())<1.e-9)v=QPointF(t.side*60.,0);
                    const double duration=double(t.b.tick)-t.a.tick;
                    const double room=qMin(double(INT_MAX-1),lone?(t.side>0?double(INT_MAX)-2-tick:double(tick)-double(INT_MIN)-2):duration-1);
                    if(room<1)return false;
                    double raw=t.side*v.x()/ppt;
                    // Shorten an unweighted vector to fit the outside
                    // segment so its slope survives.
                    if(!weighted && raw>room){v*=room/raw;raw=room;}
                    double ticks=qBound(1.,std::round(raw),room);
                    double actualX=t.side*ticks*ppt;
                    double value=-v.y()*nativeDelta(curve,high-low)/graphScaleHeight();
                    if(!qIsFinite(value) || !qIsFinite(actualX))return false;
                    if(!follow && unified){
                        double length=std::hypot(actualX,v.y());
                        if(length<1.e-9)return false;
                        direction=QPointF(actualX,v.y())/length;
                        ratio=line.length()>0?length/line.length():1.;
                    }
                    if(t.side<0){state.inTime=int(ticks);state.inDelta=float(value);state.inMode=0;}
                    else{state.outTime=int(ticks);state.outDelta=float(value);state.outMode=0;}
                    if(!lone){
                        // Preview the outside segment with the new side.
                        auto shape=dragShapes.value(id).value(t.a.tick,t.shape);
                        const double w=weighted?ticks/duration:GraphBezier::normal;
                        // fitSegment's reading: m1=-inDelta*d/inTime.
                        if(t.side<0){shape.m1=-value*duration/ticks;shape.w1=w;}
                        else{shape.m0=value*duration/ticks;shape.w0=w;}
                        dragShapes[id][t.a.tick]=shape;
                        outside[t.a.tick]=Tangent{t.a,t.b,shape,t.side};
                    }
                    if(id==tangentRow && tick==tangentTick && t.side==tangentSide)
                        dragWeight=!weighted?0:lone?-1:ticks/duration;
                    stateOnly=true;
                    continue;
                }
                double duration=double(t.b.tick)-t.a.tick;
                double pixels=(t.b.frame-t.a.frame)*timeWidth()/span;
                if(pixels<=0)return false;
                // Weighted offsets are in native ticks. Unweighted handles
                // rotate at a fixed display length and keep one-third time.
                double ticks=qBound(1.,std::round(t.side*v.x()*duration/pixels),duration-1);
                double actualX=t.side*pixels*ticks/duration;
                double slope=-v.y()*nativeDelta(curve,high-low)/graphScaleHeight()*pixels/actualX;
                if(!qIsFinite(slope))return false;
                double w=weighted?ticks/duration:GraphBezier::normal;
                if(!follow && unified){
                    double length=std::hypot(actualX,v.y());
                    direction=QPointF(actualX,v.y())/length;
                    ratio=line.length()>0?length/line.length():1.;
                }
                if(!segments.contains(t.a.tick))segments.insert(t.a.tick,t);
                auto &seg=segments[t.a.tick];
                if(t.side<0){seg.shape.m1=slope;seg.shape.w1=w;state.inMode=0;}
                else{seg.shape.m0=slope;seg.shape.w0=w;state.outMode=0;}
                if(id==tangentRow && tick==tangentTick && t.side==tangentSide)dragWeight=weighted?w:0;
            }
            if(breakTangents)state.flags&=~2;
            state.flags|=1;edit.styles[tick]=state;
        }
        for(const auto &t:segments){
            const auto &v=t.shape;
            if(!buildSegment(edit,t.a,t.b,Spline,v.m0,v.m1,v.w0,v.w1))return false;
            rememberSegment(edit,t.a,t.b,v);
            dragShapes[id][t.a.tick]=v;
        }
        // Unk_743c20 re-evaluates the log after MoveKeys 0x73cf20, so a side
        // whose neighbour lies outside the shot also updates playback on that
        // segment, beyond the shot edge too. Bake it from the previewed shape
        // without rememberSegment: the stored offsets stay exactly as written
        // above and the outside key's own state is untouched. A segment held
        // by a stepped outside key, a very long span, or a bake that fails
        // (values out of range) keeps the stored offsets only, as before.
        for(const auto &t:outside){
            if(segments.contains(t.a.tick) || t.b.frame-t.a.frame>20000.)continue;
            if(t.side<0 && old.value(t.a.tick).outMode==3)continue;
            GraphChange trial=edit;
            const auto &v=t.shape;
            if(buildSegment(trial,t.a,t.b,Spline,v.m0,v.m1,v.w0,v.w1))edit=std::move(trial);
        }
        if(nothing)*nothing=segments.isEmpty() && !stateOnly;
        if(stateOnly){
            auto &preview=dragStates[id];
            preview=old;
            for(auto i=edit.styles.constBegin();i!=edit.styles.constEnd();++i)preview[i.key()]=i.value();
        }
        return !segments.isEmpty() || stateOnly;
    }
    void moveTangent(QMouseEvent *e,QPoint delta){
        if(e->modifiers()&Qt::ShiftModifier){
            if(qAbs(delta.x())>qAbs(delta.y()))delta.setY(0);else delta.setX(0);
        }
        breakTangents|=bool(e->modifiers()&Qt::ControlModifier);
        restoreLayer();restoreRows();dragShapes.clear();dragStates.clear();dragWeight=0;
        if(multi()){
            Changes edits;AxisChanges layers;validMove=true;
            for(auto i=handleSelection.constBegin();i!=handleSelection.constEnd();++i){
                auto c=rowCurve(i.key());if(!c){validMove=false;break;}
                ScopedLog use(*this,c);
                // A row whose selected sides cannot be edited is skipped
                // so it does not block the rows that can.
                bool nothing=false;
                if(!adjustHandles(edits[i.key()],delta,&nothing)){
                    if(nothing){edits.remove(i.key());continue;}
                    validMove=false;break;
                }
            }
            validMove=validMove && !edits.isEmpty() && solveRows(edits,layers);
            if(validMove)previewRows(edits,layers);
        }else{
            proposal=GraphChange();validMove=adjustHandles(proposal,delta);previewKeys();
        }
        if(!validMove){dragShapes.clear();dragStates.clear();}
        setCursor(validMove?Qt::CrossCursor:Qt::ForbiddenCursor);update();
    }
    void finishTangent(){
        if(!moved && toggleHandleOnClick){
            HandleSelection hits;hits[tangentRow][tangentTick]=sideBit(tangentSide);
            selectHandles(hits,Qt::ControlModifier);
        }
        bool apply=moved && validMove && curve->keys==initial;
        for(auto i=initialRows.constBegin();i!=initialRows.constEnd();++i){
            auto c=rowCurve(i.key());if(!c || c->keys!=i.value())apply=false;
        }
        auto one=proposal;auto edits=requestedPreview;stopKeys();
        if(!apply)return;
        // A tangent drag is retail's CMoveGraphEditorKeysOperation, whose
        // undo entry is "Move Keys" (0x197240).
        const QString label=tr("Move Keys");
        if(multi())applyRows(edits,label);
        else applyKeys(one,&label);
    }
