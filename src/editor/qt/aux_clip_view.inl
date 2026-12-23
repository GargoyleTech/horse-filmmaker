    // Channel and effects clips have independent payloads. Map their bounds
    // through the parent clock on each draw, including after shot edits.
    bool auxDrag=false,auxMoved=false;
    int auxLane=0,auxIndex=-1,auxPress=0;
    EditKind auxAction=MoveClip;
    ClipState auxPreview{};
    // Optional undo label for the next changeAux/batchAux call. The editor
    // takes (and clears) it; empty keeps the per-op default label.
    QString auxUndoLabel;
    // Clip Roll Stick Roll (15): the proposed states of the dragged clip's
    // neighbours (element index on auxLane). The editor takes it with the
    // "timing" changeAux so all three clips change in one undo step.
    QMap<int,ClipState> auxSlide;
    // Retail starts every timeline drag under its operation's scope
    // (CQTimelineEditorOps 0x16a340/0x16a3e0/0x16a530): sound and overlay
    // clips use the same names as film clip drags (edgeUndoLabel).
    QString auxDragUndoLabel()const{
        if(auxAction==TrimStart || auxAction==TrimEnd)return tr("Drag Edge Operation");
        if(auxAction==SlipMedia || auxAction==SlideClip || auxAction==ScaleClip)return tr("Drag Clip Operation");
        return tr("Drag Move Clips Operation");
    }
    QRect auxRect(const Clip &c,int top,const ClipState &a)const{
        auto r=clipRect(c,top,clipEdgeFrame(c,a.start),clipEdgeFrame(c,a.end()));
        r.setWidth(qMax(3,r.width()));return r;
    }
    int auxAt(int lane,int top,QPoint point)const{
        auto it=s.tracks.constFind(lane);
        if(it==s.tracks.cend() || it->kind==1 || it->collapsed || !clipViewport().contains(point))return -1;
        for(int n=int(it->elements.size())-1;n>=0;--n){
            const auto &c=it->elements[n];
            if(auxRect(c,top,c.state).contains(point))return n;
        }
        return -1;
    }
    void drawAuxClips(QPainter &p,const QMap<int,int> &tops){
        for(auto it=tops.cbegin();it!=tops.cend();++it){
            auto lane=s.tracks.constFind(it.key());
            if(lane==s.tracks.cend() || lane->kind==1)continue;
            auto solo=s.soloFor(lane->kind);
            bool muted=lane->binding.muted || lane->binding.groupMuted || (!solo.isEmpty() && lane->id!=solo);
            if(auto owner=soundOwner(lane->binding.base))muted|=s.pictureGroupMuted || owner->state.muted || owner->state.trackMuted;
            for(int i=0;i<lane->elements.size();++i){
                const auto &c=lane->elements[i];
                auto a=auxDrag && it.key()==auxLane && i==auxIndex?auxPreview:c.state;
                if(auxDrag && it.key()==auxLane && auxSlide.contains(i))a=auxSlide.value(i);
                if(dragClip>=0 && !trackDrag && !preview.isEmpty())a.start=syncedPreview.value(c.id,a.start);
                if(auxDrag && !auxStarts.isEmpty()){
                    if(auxAction==SlipMedia)a.offset=auxStarts.value(c.id,a.offset);
                    else a.start=auxStarts.value(c.id,a.start);
                }
                auto r=auxRect(c,it.value(),a);
                if(!r.intersects(clipViewport()))continue;
                const bool selected=hasClip(c.id);
                p.save();p.setClipRect(r,Qt::IntersectClip);
                // Retail clip colors (InitColors 0x171c20, map +0x300, read by
                // PaintBackground 0x166cb0 when the clip has no color): FX
                // 0x793030, channel 0x796f30, opaque.
                const QColor fallback=lane->kind==2?QColor(0x79,0x30,0x30):QColor(0x79,0x6f,0x30);
                drawClipFill(p,r,c,fallback,muted || a.muted,a!=c.state);
                p.setPen(QPen(selected?QColor(255,194,81):QColor(172,172,172),selected?2:1));
                p.drawRect(r.adjusted(0,0,-1,-1));
                const bool trigger=!c.triggerId.isEmpty();
                const QString name=trigger?QString::fromUtf8(c.triggerText):c.name.isEmpty()?c.clipType:c.name;
                const float scale=auxDrag && it.key()==auxLane && i==auxIndex && auxScale>0?auxScale:c.ref.scale;
                drawClipText(p,r,c,a,name,scale,selected,muted || a.muted,false);
                if(trigger)p.fillRect(QRect(r.center().x(),r.top()+1,2,r.height()-2),c.armed?Qt::green:Qt::darkGray);
                p.restore();
            }
        }
    }
    void zoomAux(const Clip &c){
        int begin=qBound(0,c.frameAt(c.state.start),s.count-1);
        span=qBound(1,c.frameAt(c.state.end())-begin,s.count);left=qBound(0,begin,s.count-span);
        emit seek(begin);update();
    }
    bool acceptsAux(const Clip &c,int lane)const{
        auto to=s.tracks.constFind(lane),from=s.tracks.constFind(c.lane);
        SoundTransfer::Placement p;
        if(lane==c.lane || to==s.tracks.cend() || from==s.tracks.cend() || to->kind!=from->kind)return false;
        int count=0;
        for(const auto &item:from->elements)if(hasClip(item.id)){
            if(!SoundTransfer::placement(item,to->binding.base,p))return false;
            ++count;
        }
        // GetClips_192860 (cdragmoveclipsoperation/undo.cpp:100-120): only the
        // selected clips on the pressed clip's track change tracks; a
        // selection on other tracks stays where it is.
        return count>0 && hasClip(c.id);
    }
    QStringList laneSelection(int lane)const{
        QStringList ids;auto it=s.tracks.constFind(lane);
        if(it!=s.tracks.cend())for(const auto &item:it->elements)if(hasClip(item.id))ids<<item.id;
        return ids;
    }
    void pressAux(QMouseEvent *e,int lane,int index,int top){
        emit editing();
        const auto c=s.tracks.value(lane).elements.at(index);
        selectedMark.clear();
        if(e->button()==Qt::RightButton){auxClipMenu(lane,index,e->globalPos());return;}
        auxLane=lane;auxIndex=index;auxPress=e->x();auxPressY=e->y();auxPreview=c.state;auxStarts.clear();auxSlide.clear();
        const auto r=auxRect(c,top,c.state);
        const int edge=qMin(5,r.width()/3);
        auxAction=auxPress<r.left()+edge?TrimStart:auxPress>r.right()-edge?TrimEnd:
            auxBodyAction(e->modifiers());
        auxTransferIds.clear();
        if(auxAction==MoveClip && e->modifiers()==Qt::ShiftModifier)
            auxTransferIds=hasClip(c.id)?laneSelection(lane):QStringList{c.id};
        selectAuxPress(c,auxAction==MoveClip?e->modifiers():Qt::NoModifier);
        auxDrag=true;auxMoved=false;trackDrag=false;dropLane=-1;auxScale=0;clipSnapText.clear();clipSnapCandidates.clear();
        auxKind=auxAction==TrimStart || auxAction==TrimEnd?edgeKind(e->modifiers()):0;
        setAuxCursor();
    }
    int auxKind=0;
    float auxScale=0;
    // GetCursor 0x1728e0 for the drag mode, re-evaluated with the modifiers.
    void setAuxCursor(){
        if(auxAction==MoveClip)setCursor(Qt::ClosedHandCursor);
        else setCursor(timelineCursor(auxHitCode()));
    }
    const Clip *draggedAux()const{
        auto it=s.tracks.constFind(auxLane);
        if(it==s.tracks.cend() || auxIndex<0 || auxIndex>=it->elements.size())return nullptr;
        return &it->elements[auxIndex];
    }
    // GetDescription 0x1983b0: the GetClipHitName text for every clip type
    // (", Ripple" only for Scale In here). A plain move, hit 0, has none.
    QString auxLabel()const{
        return clipHitText(auxHitCode(),false,Qt::NoModifier);
    }
    void moveAux(int px,int py,Qt::KeyboardModifiers mods){
        if(!auxMoved && qAbs(px-auxPress)<3 && qAbs(py-auxPressY)<3)return;
        const auto *clip=draggedAux();
        if(!clip){cancelClipGesture();return;}
        // Only the pressed lane's part of the selection is fixed here; other
        // tracks keep theirs, so a cancelled or refused transfer leaves it
        // intact and moveTrackItems records the full selection for undo.
        if(!auxMoved && (mods&Qt::ShiftModifier) && !auxTransferIds.isEmpty()){
            const auto lane=laneSelection(auxLane);
            if(lane!=auxTransferIds){
                QStringList ids;
                for(const auto &id:clipIds)if(!lane.contains(id))ids<<id;
                for(const auto &id:auxTransferIds)if(!ids.contains(id))ids<<id;
                setClipIds(ids);
            }
        }
        auxMoved=true;
        const auto &a=clip->state;
        const bool tail=auxAction==TrimEnd;
        const int edge=tail?a.end():a.start;
        auxKind=tail || auxAction==TrimStart?edgeKind(mods):0;
        if(auxAction==SlipMedia || auxAction==SlideClip || auxAction==ScaleClip){
            // A body drag follows GetClipBodyHit; a hit of 0 keeps the mode.
            const EditKind body=auxBodyAction(mods);
            if(body!=MoveClip)auxAction=body;
        }
        auxScale=0;auxPreview=a;auxStarts.clear();auxSlide.clear();clipSnapText.clear();clipSnapCandidates.clear();
        trackDrag=auxAction==MoveClip && (mods&Qt::ShiftModifier);
        dropLane=-1;
        if(trackDrag){
            const int lane=laneAt(py);
            if(acceptsAux(*clip,lane))dropLane=lane;
            setCursor(dropLane>0?Qt::DragMoveCursor:Qt::ForbiddenCursor);
            update();return;
        }
        setAuxCursor();
        if(px==auxPress){update();return;}
        if(auxAction==ScaleClip){
            // Clip Scale (16) rescales the dragged clip around the playhead.
            ClipState scaled{};float scale=0;
            if(scaleAboutHead(*clip,px,auxPress,scaled,scale)){auxPreview=scaled;auxScale=scale;}
            update();return;
        }
        if(auxAction==SlideClip){
            slideAux(*clip,int(clipDropTarget(*clip,px,auxPress,auxAction,15)));
            update();return;
        }
        const auto target=clipDropTarget(*clip,px,auxPress,auxAction,auxKind+(tail?4:0));
        if(auxAction==SlipMedia && clipIds.size()>1){
            auxStarts=auxGroupOffsets(*clip,int(target),clipSnapTick);
            auxPreview.offset=auxStarts.value(clip->id,a.offset);
            update();return;
        }
        if(auxAction==MoveClip && clipIds.size()>1){
            auxStarts=auxGroupStarts(*clip,int(target));
            auxPreview.start=auxStarts.value(clip->id,a.start);
            if(auxPreview.start!=target)clipSnapText.clear();
            update();return;
        }
        const qint64 delta=target-edge;
        qint64 start=a.start,duration=a.duration,offset=a.offset;
        if(auxAction==MoveClip || auxKind==4)start+=delta;
        else if(auxAction==SlipMedia)offset-=delta;
        else if(tail){
            duration+=delta;
            if(auxKind==2)offset-=delta;
        }else{
            start+=delta;duration-=delta;
            if(auxKind==1)offset+=delta;
        }
        if(auxKind==3 && a.duration>0 && duration>0 && duration<INT_MAX){
            const double ratio=double(duration)/a.duration;
            offset=qRound64(a.offset*ratio);
            auxScale=float(clip->ref.scale/ratio);
        }
        const float scale=auxKind==3?auxScale:clip->ref.scale;
        if(duration>0 && duration<INT_MAX && start>-INT_MAX && start+duration<INT_MAX &&
           offset>-INT_MAX && offset+duration<INT_MAX && qIsFinite(scale) && scale>0 &&
           float(offset)*scale>-INT_MAX && float(offset+duration)*scale<INT_MAX){
            auxPreview.start=int(start);auxPreview.duration=int(duration);auxPreview.offset=int(offset);
        }else{auxScale=0;clipSnapText.clear();}
        update();
    }
    // CDragClipBodyOperation 0x18f1a0 mode 15 (Clip Roll Stick Roll) on an
    // effects or channel track: the clip moves by the delta, the previous
    // clip on the track (FindPrevFilmClip) grows by it and the next clip's
    // start and offset follow it while its end stays, each neighbour keeping
    // at least a tick. Without neighbours this is a plain move.
    void slideAux(const Clip &c,int target){
        const auto lane=s.tracks.constFind(auxLane);
        if(lane==s.tracks.cend())return;
        const auto &items=lane->elements;
        const ClipState o=c.state;
        int prev=-1,next=-1;
        for(int n=0;n<items.size();++n){
            if(n==auxIndex)continue;
            const auto &k=items[n].state;
            if(k.end()<=o.start && (prev<0 || k.end()>items[prev].state.end()))prev=n;
            if(k.start>=o.end() && (next<0 || k.start<items[next].state.start))next=n;
        }
        qint64 lo=-INT_MAX+1-qint64(o.start),hi=INT_MAX-1-qint64(o.end());
        if(prev>=0)lo=qMax(lo,1-qint64(items[prev].state.duration));
        if(next>=0)hi=qMin(hi,qint64(items[next].state.duration)-1);
        if(lo>hi)return;
        const qint64 dt=qBound(lo,qint64(target)-o.start,hi);
        if(!dt)return;
        auto valid=[](const Clip &k,const ClipState &v){
            auto fits=[](double tick){return qIsFinite(tick) && tick>-INT_MAX && tick<INT_MAX;};
            const float scale=k.ref.scale;
            return v.duration>0 && qIsFinite(scale) && scale>0 && fits(v.start) && fits(qint64(v.start)+v.duration) &&
                fits(v.offset) && fits(qint64(v.offset)+v.duration) && fits(std::floor(float(v.offset)*scale+.5f)) &&
                fits(std::floor(float(qint64(v.offset)+v.duration)*scale+.5f));
        };
        ClipState moved=o;moved.start=int(o.start+dt);
        if(!valid(c,moved))return;
        QMap<int,ClipState> neighbours;
        if(prev>=0){
            auto p=items[prev].state;p.duration=int(p.duration+dt);
            if(!valid(items[prev],p))return;
            neighbours.insert(prev,p);
        }
        if(next>=0){
            auto n=items[next].state;
            if(qint64(n.offset)+dt<=-INT_MAX || qint64(n.offset)+dt>=INT_MAX)return;
            n.start=int(n.start+dt);n.duration=int(n.duration-dt);n.offset=int(n.offset+dt);
            if(!valid(items[next],n))return;
            neighbours.insert(next,n);
        }
        auxPreview=moved;auxSlide=neighbours;
    }
    bool canPasteAux(int lane)const{
        const auto &clips=Transfer::buffer.auxiliary;
        if(clips.isEmpty())return false;
        auto track=s.tracks.constFind(lane);
        if(track==s.tracks.cend() || track->kind==1)return false;
        for(const auto &a:clips)if(a.kind!=clips.first().kind)return true;
        return clips.first().kind==track->kind;
    }
    bool auxShortcut(QKeyEvent *e){
        if(isBladeShortcut(e))return false;
        if(!Transfer::buffer.auxiliary.isEmpty() && e->matches(QKeySequence::Paste)){
            if(auxDrag || dragClip>=0 || dragMark>=0 || panning || scrubbing || e->isAutoRepeat())return true;
            auto pos=mapFromGlobal(QCursor::pos());
            int lane=rect().contains(pos)?laneAt(pos.y()):-1;
            if(lane<=0 || s.tracks.value(lane).kind==1){
                const auto *active=clipIds.isEmpty()?nullptr:auxById(clipIds.last());
                lane=active?active->lane:-1;
            }
            if(clipboardAux)clipboardAux("paste",lane,s.frame);
            return true;
        }
        if(clipIds.isEmpty() || clipSelection()>=0)return false;
        for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)
            for(int i=0;i<it->elements.size();++i){
                const auto &c=it->elements[i];if(c.id!=clipIds.last())continue;
                if(auxDrag || e->isAutoRepeat())return true;
                if(e->modifiers()==Qt::ControlModifier && (e->key()==Qt::Key_C || e->key()==Qt::Key_X || e->key()==Qt::Key_D)){
                    if(clipboardAux)clipboardAux(e->key()==Qt::Key_C?"copy":e->key()==Qt::Key_X?"cut":"duplicate",it.key(),s.frame);
                    return true;
                }
                if(e->matches(QKeySequence::SelectAll)){selectAuxTrack(it.key(),0,s.frame,true);return true;}
                QString op;
                if(!e->modifiers() && (e->key()==Qt::Key_Delete || e->key()==Qt::Key_Backspace))op="delete";
                if((e->modifiers()==Qt::ShiftModifier && e->key()==Qt::Key_M) ||
                   (e->modifiers()==Qt::NoModifier && e->key()==Qt::Key_V))op="mute";
                if(!op.isEmpty()){
                    if(clipIds.size()>1){
                        if(op=="mute")muteSelectedClips(muteClipSelection(),true);
                        else if(batchAux)batchAux(op,{},false);
                    }
                    else if(changeAux)changeAux(it.key(),i,op,c.state,0);
                }
                return true;
            }
        return false;
    }
