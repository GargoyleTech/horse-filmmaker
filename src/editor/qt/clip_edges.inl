// The recovered drag mode numbers come from GetInEdgeHit_197b70 and
// GetOutEdgeHit_197bc0. Re-evaluate modifiers throughout an edge drag.
    int trimMode=0;
    bool rippleEdge=false;
    float trimScale=0;
    std::function<void(int,ClipState,float,bool,QString)> commitEdge;
    // CDragParentClipEdgeOperation ("Drag FilmView Edge Operation"): while
    // zoomed into a shot, 10 px handles just outside its start and end
    // (CQTimelineFilmView::HitTest 0x17afc0) trim the shot itself. The drag
    // reuses the shot edge path with dragClip on the parent shot.
    bool parentEdge=false;
    // GetHitDescription_195250.
    static QString parentHitText(int hit){
        if(hit==1)return tr("Roll Parent In");
        if(hit==5)return tr("Roll Parent Out");
        if(hit==4 || hit==8)return tr("Roll Parent");
        return {};
    }
    int parentEdgeHit(QPoint pos,Qt::KeyboardModifiers mods)const{
        // Retail hit-tests the film view row. Inside a shot the x64 picture
        // header is that row; keep its return icon usable.
        if(mode || !insideClip() || pos.x()<gut()+22 || pos.x()>=timeRight() || pos.y()<picTop() || pos.y()>=filmTopY())return 0;
        const int i=clipIndexOf(clipParent());
        if(i<0 || s.clips[i].lane)return 0;
        const auto &c=s.clips[i];
        const int x0=x(clipEdgeFrame(c,c.state.start)),x1=x(clipEdgeFrame(c,c.state.end()));
        const bool ctrl=(mods&(Qt::ShiftModifier|Qt::ControlModifier|Qt::AltModifier))==Qt::ControlModifier;
        if(pos.x()>=x0-10 && pos.x()<x0)return ctrl?4:1;
        if(pos.x()>=x1 && pos.x()<x1+10)return ctrl?8:5;
        return 0;
    }
    void startParentEdge(int hit,QMouseEvent *e){
        const int i=clipIndexOf(clipParent());
        if(!hit || i<0)return;
        emit editing();
        parentEdge=true;reorder=false;
        action=hit>=5?TrimEnd:TrimStart;
        dragClip=i;clipX=e->x();clipY=e->y();clipPressLeft=left;
        pendingSingle=pendingToggle=clipDragged=false;
        trackDrag=false;dropLane=-1;preview.clear();clipSnapText.clear();clipSnapCandidates.clear();
        chooseEdgeMode(e->modifiers());setEdgeCursor();update();
    }
    // InitCursors 0x172000: keys 1-8 are the in/out edge modes of
    // GetInEdgeHit/GetOutEdgeHit, 9-13 the in/out cut modes and 14-16 the
    // clip body modes, each with the retail hotspot.
    QCursor timelineCursor(int hit)const{
        struct Entry {const char *file;int x,y;};
        static const Entry table[]={{nullptr,0,0},
            {"sfm_dragin_roll",12,16},{"sfm_dragin",12,16},{"sfm_dragin_scale",12,16},{"sfm_dragin_creategap",8,16},
            {"sfm_dragout_roll",19,16},{"sfm_dragout",19,16},{"sfm_dragout_scale",19,16},{"sfm_dragout_creategap",23,16},
            {"sfm_inout_rr",-1,-1},{"sfm_inout_rs",-1,-1},{"sfm_inout_scale",-1,-1},{"sfm_inout_sr",-1,-1},{"sfm_inout_ss",-1,-1},
            {"sfm_cliproll",-1,-1},{"sfm_cliprsr",-1,-1},{"sfm_clipscale",-1,-1}};
        if(hit<1 || hit>16)return QCursor(Qt::ArrowCursor);
        static QHash<int,QCursor> cache;
        auto it=cache.constFind(hit);
        if(it!=cache.constEnd())return it.value();
        const QPixmap pix(QString("tools:images/cursors/%1.png").arg(QLatin1String(table[hit].file)));
        const QCursor cursor=pix.isNull()?QCursor(Qt::SizeHorCursor):QCursor(pix,table[hit].x,table[hit].y);
        cache.insert(hit,cursor);
        return cursor;
    }
    // The Qt gestures in retail numbering (HitTest_166990): edges follow
    // GetInEdgeHit 0x197b70 and GetOutEdgeHit 0x197bc0, a cut shared by two
    // film clips GetInOutHit 0x197c50 and the body GetClipBodyHit 0x197c10.
    // Plain body: 0. The former x64 Ctrl+Shift rolling cut on a shot edge
    // shadowed retail Shift+Ctrl (Roll In/Out without ripple); the plain
    // In/Out Roll Roll drag at a shared cut replaces it.
    int clipHitMode(const Clip &c,EditKind kind,Qt::KeyboardModifiers mods)const{
        Q_UNUSED(c);
        if(kind==SlipMedia)return 14;
        if(kind==SlideClip)return 15;
        if(kind==ScaleClip)return 16;
        if(kind==RollStart || kind==RollEnd)return inOutHit(mods);
        if(kind!=TrimStart && kind!=TrimEnd)return 0;
        return edgeKind(mods)+(kind==TrimEnd?4:0);
    }
    // GetInOutHit_197c50.
    static int inOutHit(Qt::KeyboardModifiers mods){
        const bool shift=mods&Qt::ShiftModifier,ctrl=mods&Qt::ControlModifier,alt=mods&Qt::AltModifier;
        if(shift && ctrl && alt)return 11;
        if(!shift && ctrl && alt)return 13;
        if(!shift && !ctrl && alt)return 10;
        if(!shift && ctrl && !alt)return 12;
        return 9;
    }
    // GetClipBodyHit_197c10: Shift+Ctrl Clip Roll (slip), Shift+Alt Clip
    // Roll Stick Roll (slide), Shift+Ctrl+Alt Clip Scale. Anything else is
    // hit 0, a select or move (plain Shift keeps the x64 reorder or track
    // change).
    static EditKind clipBodyAction(Qt::KeyboardModifiers mods){
        const bool shift=mods&Qt::ShiftModifier,ctrl=mods&Qt::ControlModifier,alt=mods&Qt::AltModifier;
        if(shift && ctrl && !alt)return SlipMedia;
        if(shift && !ctrl && alt)return SlideClip;
        if(shift && ctrl && alt)return ScaleClip;
        return MoveClip;
    }
    // Effects and channel clips take the same body modes. Their slide edits
    // both neighbours through auxSlide in the one changeAux commit.
    static EditKind auxBodyAction(Qt::KeyboardModifiers mods){
        return clipBodyAction(mods);
    }
    int auxHitCode()const{
        if(auxAction==SlipMedia)return 14;
        if(auxAction==SlideClip)return 15;
        if(auxAction==ScaleClip)return 16;
        if(auxAction==TrimStart || auxAction==TrimEnd)return auxKind+(auxAction==TrimEnd?4:0);
        return 0;
    }
    // CDragClipInOutOperation 0x191c20 / 0x190ed0: the mode (9-13) of a drag
    // at a cut shared by two film clips, re-evaluated with the modifiers.
    int inOutMode=0,inOutY=0;
    Qt::KeyboardModifiers dragMods;
    // In/Out Scale Scale (11) rescales both shots at the cut. trimScale is
    // the dragged shot's new scale; cutScales holds both, and cutChanges the
    // two proposed states, which the editor takes in commitClipEdge.
    QMap<int,float> cutScales;
    ClipChanges cutChanges;
    // The retail hit code of the active clip drag (GetDescription 0x1983b0).
    int dragHitCode()const{
        if(parentEdge)return 0;
        if(inOutMode)return inOutMode;
        if(trimMode)return trimMode;
        if(action==SlipMedia)return 14;
        if(action==SlideClip)return 15;
        if(action==ScaleClip)return 16;
        return 0;
    }
    // GetClipHitDescription_198350 with GetClipHitName_197e20.
    static QString clipHitText(int hit,bool film,Qt::KeyboardModifiers mods){
        static const char *const names[]={"",
            QT_TR_NOOP("Roll In"),QT_TR_NOOP("Stick In"),QT_TR_NOOP("Scale In"),QT_TR_NOOP("Create Gap In"),
            QT_TR_NOOP("Roll Out"),QT_TR_NOOP("Stick Out"),QT_TR_NOOP("Scale Out"),QT_TR_NOOP("Create Gap Out"),
            QT_TR_NOOP("In/Out Roll Roll"),QT_TR_NOOP("In/Out Roll Stick"),QT_TR_NOOP("In/Out Scale Scale"),
            QT_TR_NOOP("In/Out Stick Roll"),QT_TR_NOOP("In/Out Stick Stick"),
            QT_TR_NOOP("Clip Roll"),QT_TR_NOOP("Clip Roll Stick Roll"),QT_TR_NOOP("Clip Scale")};
        if(hit<1 || hit>16)return {};
        QString text=tr(names[hit]);
        if(hit<14 && (hit==3 || (film && !(mods&Qt::ShiftModifier))))text+=tr(", Ripple");
        return text;
    }
    void setEdgeCursor(){
        const int hit=dragHitCode()?dragHitCode():parentEdge?trimMode:0;
        if(hit)setCursor(timelineCursor(hit));
        else unsetCursor();
    }
    // UpdateHover 0x187400 and 0x17b670 send the hit description to the
    // session status bar. Only clear text this view put there.
    QString hoverStatus;
    void showHitStatus(const QString &text){
        if(text==hoverStatus)return;
        const QString shown=hoverStatus;
        hoverStatus=text;
        // An empty tip clears the bar outright: leave any message posted
        // since (blade or stick errors, save notices) in place.
        if(text.isEmpty()){
            QWidget *w=parentWidget();
            while(w && !qobject_cast<QMainWindow*>(w))w=w->parentWidget();
            if(auto main=qobject_cast<QMainWindow*>(w)){
                auto bar=main->findChild<QStatusBar*>(QString(),Qt::FindDirectChildrenOnly);
                if(bar && bar->currentMessage()!=shown)return;
            }
        }
        QStatusTipEvent tip(text);
        QCoreApplication::sendEvent(this,&tip);
    }
    // mouseMoveEvent 0x17b5a0 hooks the application key events while the
    // pointer is over the clips, so Shift, Ctrl and Alt update the hover
    // cursor and an active edge drag without moving the mouse.
    bool modifierHook=false;
    Qt::KeyboardModifiers hoverModifiers;
    void hookHoverModifiers(bool on){
        if(on==modifierHook)return;
        modifierHook=on;
        if(on)qApp->installEventFilter(this);
        else qApp->removeEventFilter(this);
    }
    bool eventFilter(QObject *object,QEvent *event)override{
        if(!mode && (event->type()==QEvent::KeyPress || event->type()==QEvent::KeyRelease)){
            const auto key=static_cast<QKeyEvent*>(event);
            const Qt::KeyboardModifier flag=key->key()==Qt::Key_Shift?Qt::ShiftModifier:
                key->key()==Qt::Key_Control?Qt::ControlModifier:key->key()==Qt::Key_Alt?Qt::AltModifier:Qt::NoModifier;
            if(flag!=Qt::NoModifier && !key->isAutoRepeat()){
                auto mods=key->modifiers();
                mods.setFlag(flag,event->type()==QEvent::KeyPress);
                refreshHoverModifiers(mods);
            }
        }
        return QWidget::eventFilter(object,event);
    }
    void refreshHoverModifiers(Qt::KeyboardModifiers mods){
        if(mods==hoverModifiers || mode || !isVisible() || stripDrag || panning || scrubbing || dragMark>=0)return;
        const QPoint global=QCursor::pos(),pos=mapFromGlobal(global);
        if(!rect().contains(pos) && dragClip<0 && !auxDrag)return;
        QMouseEvent move(QEvent::MouseMove,QPointF(pos),QPointF(global),Qt::NoButton,QApplication::mouseButtons(),mods);
        mouseMoveEvent(&move);
    }
    int edgeKind(Qt::KeyboardModifiers mods)const{
        const bool shift=mods&Qt::ShiftModifier,ctrl=mods&Qt::ControlModifier,alt=mods&Qt::AltModifier;
        return shift && ctrl && alt?3:!shift && ctrl && !alt?4:!shift && alt && !ctrl?2:1;
    }
    void chooseEdgeMode(Qt::KeyboardModifiers mods){
        trimMode=0;rippleEdge=false;trimScale=0;inOutMode=0;dragMods=mods;
        cutScales.clear();cutChanges.clear();
        if(action==SlipMedia || action==SlideClip || action==ScaleClip){
            // CDragClipBodyOperation::OnMouseMove 0x18f1a0: a body hit of 0
            // keeps the previous mode.
            const EditKind body=clipBodyAction(mods);
            if(body!=MoveClip)action=body;
            return;
        }
        // Slot19_198060: GetInOutHit always names a mode.
        if(action==RollStart || action==RollEnd){
            inOutMode=inOutHit(mods);
            if(!clipDragged)inOutY=clipY;
            return;
        }
        if(action!=TrimStart && action!=TrimEnd)return;
        const bool end=action==TrimEnd;
        const bool film=!s.clips[dragClip].lane;
        bool shift=mods&Qt::ShiftModifier,ctrl=mods&Qt::ControlModifier,alt=mods&Qt::AltModifier;
        if(parentEdge){
            // CDragParentClipEdgeOperation::HitToMode 0x1951d0: Ctrl alone
            // selects 4/8, anything else 1/5. Never a ripple or stretch.
            action=end?TrimEnd:TrimStart;
            trimMode=(!shift && ctrl && !alt?4:1)+(end?4:0);
            return;
        }
        action=end?TrimEnd:TrimStart;
        int kind=edgeKind(mods);
        trimMode=kind+(end?4:0);
        rippleEdge=film && (!shift || kind==3);
    }
    // GetPreviewTime_1984c0 chooses the source boundary, which can
    // be opposite the pointer. Sample one tick inside an outgoing cut.
    QString requestEdgePreview(EditorRequest &r)const{
        if(!mode && auxDrag && auxMoved && auxKind && auxKind!=3 && s.count>0){
            const auto *clip=draggedAux();
            if(!clip || !clip->ref.clip || auxPreview.duration<=0 || auxPreview==clip->state)return {};
            const bool tail=auxKind==2?auxAction==TrimStart:auxAction==TrimEnd;
            const int tick=tail?auxPreview.end()-1:auxPreview.start;
            const int global=clip->ref.global(clip->ref.film,tick);
            // Route the exact edge through the shot preview path, keeping
            // both the published playhead and the active selection intact.
            for(const auto &shot:s.clips){
                if(shot.lane || s.pictureGroupMuted || shot.state.muted || shot.state.trackMuted || !shot.ref.clip ||
                   shot.id.isEmpty() || (clip->ref.ownerShot && shot.ref.clip!=clip->ref.ownerShot))continue;
                const int parent=shot.ref.tick(shot.ref.film,global);
                if(parent<shot.state.start || parent>=shot.state.end())continue;
                const double media=clip->ref.ownerShot?tick:
                    std::floor(float(qint64(parent)-shot.state.start+shot.state.offset)*shot.ref.scale+.5f);
                if(!qIsFinite(media) || media<=-INT_MAX || media>=INT_MAX)return {};
                r.edgeClip=shot.ref.clip;r.edgeGlobal=global;r.edgeMedia=int(media);
                r.frame=int(qBound(qint64(0),qRound64(global*s.fps/10000.),qint64(s.count-1)));
                r.previewElement=clip->ref.clip;
                r.previewStart=auxPreview.start;r.previewDuration=auxPreview.duration;r.previewOffset=auxPreview.offset;
                return shot.id;
            }
            return {};
        }
        if(mode || dragClip<0 || dragClip>=s.clips.size() || trackDrag || reorder || s.count<=0)return {};
        int index=dragClip;
        bool tail=trimMode==2 || trimMode==5 || trimMode==8;
        if(inOutMode){
            // CDragClipInOutOperation 0x191c20 / 0x190ed0: the upper half of
            // the row previews the outgoing clip's last tick, the lower half
            // the incoming clip's first.
            if(action!=RollStart && action!=RollEnd)return {};
            const bool upper=inOutY<filmTopY()+filmRowH()*.5+6;
            if(upper!=(action==RollEnd))index=neighbour(dragClip,action==RollEnd?1:-1);
            if(index<0)return {};
            tail=upper;
        }else if(!trimMode || trimMode==3 || trimMode==7)return {};
        const auto &c=s.clips[index];
        const auto a=preview.value(index,c.state);
        if(a.duration<=0 || !c.ref.global)return {};
        const int tick=tail?a.end()-1:a.start;
        if(c.lane){
            r.frame=qBound(0,tail?c.frameAt(a.end())-1:c.frameAt(a.start),s.count-1);
            return {};
        }
        // Scale Scale previews through the shot's proposed scale.
        const float scale=inOutMode==11?cutScales.value(index,c.ref.scale):c.ref.scale;
        if(!c.ref.clip || c.id.isEmpty() || !(scale>0))return {};
        const double media=std::floor(float(qint64(tick)-a.start+a.offset)*scale+.5f);
        if(!qIsFinite(media) || media<=-INT_MAX || media>=INT_MAX)return {};
        r.edgeClip=c.ref.clip;
        r.edgeGlobal=c.ref.global(c.ref.film,tick);
        r.edgeMedia=int(media);
        r.frame=int(qBound(qint64(0),qRound64(r.edgeGlobal*s.fps/10000.),qint64(s.count-1)));
        return c.id;
    }
    QString edgeLabel()const{
        if(parentEdge)return parentHitText(trimMode);
        if(trimMode==3 || trimMode==7)return tr("Stretch clip");
        if(trimMode==4 || trimMode==8)return rippleEdge?
            (trimMode==4?tr("Move shot and following shots"):tr("Move shot and preceding shots")):tr("Move sound");
        if(trimMode==2 || trimMode==6)return rippleEdge?tr("Ripple trim opposite end"):tr("Trim opposite end");
        if(rippleEdge)return trimMode==1?tr("Ripple trim start"):tr("Ripple trim end");
        return actionTitle(action);
    }
    // Undo names of the retail drag starters (editor_ops_r6.cpp 0x16a340..
    // 0x16a740), chosen by mousePressEvent 0x188e40 from the hit code:
    // edges 1-8, adjacent-shot in/out 9-13, Shift body hits 14-16, and a
    // plain body drag that drops as film or other clips. edgeLabel() stays
    // the status text.
    QString edgeUndoLabel(int i)const{
        if(parentEdge)return tr("Drag Film Edge Operation");
        if(action==RollStart || action==RollEnd)return tr("Drag Film InOut Operation");
        if(trimMode)return tr("Drag Edge Operation");
        if(action==SlipMedia || action==SlideClip || action==ScaleClip)return tr("Drag Clip Operation");
        const bool film=i>=0 && i<s.clips.size() && !s.clips[i].lane;
        return film?tr("Drag Move Film Clips Operation"):tr("Drag Move Clips Operation");
    }
    // FindAdjacentClipAt_1667a0: within the margin (5 px, 1 px for clips of
    // 25 px or less) of a cut shared exactly with the previous or next film
    // clip on the same track. RollStart: the cut at this clip's start.
    EditKind adjacentCut(int i,int px,int start,int end)const{
        const Clip &c=s.clips[i];
        const int width=end-start;
        if(c.lane || width<=3)return MoveClip;
        const int margin=width<=25?1:5;
        const int prev=neighbour(i,-1),next=neighbour(i,1);
        if(prev>=0 && !s.clips[prev].lane && s.clips[prev].state.end()==c.state.start && px<start+margin)return RollStart;
        if(next>=0 && !s.clips[next].lane && s.clips[next].state.start==c.state.end() && px>=end-margin)return RollEnd;
        return MoveClip;
    }
    // CDragClipInOutOperation::OnMouseMove 0x190ed0 for a cut target in the
    // parent's time. The outgoing (left) clip's end is rolled (9, 10: media
    // fixed, ClipTrim_17ba80) or stuck (12, 13: offset follows, 17bb70); the
    // incoming clip's start is rolled (9, 12: offset follows, 17bad0) or
    // stuck (10, 13: 17bb20). ClampInOutDelta_197fa0 keeps a tick on each
    // side; film clips then snap the cut to a frame.
    ClipChanges inOutPreview(int target){
        if(dragClip<0 || dragClip>=s.clips.size() || (action!=RollStart && action!=RollEnd))return {};
        if(inOutMode<9 || inOutMode>13)return {};
        // Early returns below must not leave a previous move's scales behind.
        if(inOutMode==11){cutScales.clear();cutChanges.clear();trimScale=0;}
        const int out=action==RollStart?neighbour(dragClip,-1):dragClip;
        const int in=action==RollStart?dragClip:neighbour(dragClip,1);
        if(out<0 || in<0)return {};
        const Clip &b=s.clips[out],&a=s.clips[in];
        const ClipState ob=b.state,oa=a.state;
        if(b.lane || a.lane || ob.end()!=oa.start || ob.duration<=0 || oa.duration<=0)return {};
        qint64 dt=qint64(target)-oa.start;
        if(ob.duration<=-dt)dt=1-qint64(ob.duration);
        if(oa.duration<=dt)dt=qint64(oa.duration)-1;
        qint64 cut=oa.start+dt;
        if(s.fps>0 && a.ref.global){
            const qint64 lo=qMax(qint64(ob.start)+1,qint64(b.filmTime(b.begin+1)));
            const qint64 hi=qMin(qint64(oa.end())-1,qint64(a.filmTime(a.end-1)));
            if(lo>hi)return {};
            const int frame=qRound(a.ref.global(a.ref.film,int(cut))*s.fps/10000.);
            cut=qBound(lo,qint64(a.filmTime(frame)),hi);
        }
        dt=cut-oa.start;
        if(!dt)return {};
        ClipState nb=ob,na=oa;
        nb.duration=int(cut-ob.start);
        na.start=int(cut);na.duration=int(qint64(oa.end())-cut);
        if(inOutMode==11){
            // Scale Scale (ClipTrim_17bc50 / 17bbc0, then 0x190ed0 from the
            // original values): each shot's media stretches over its new
            // duration. offset *= dur/origDur, scale = origScale/(dur/origDur).
            if(!(b.ref.scale>0) || !(a.ref.scale>0))return {};
            const double rb=double(nb.duration)/ob.duration,ra=double(na.duration)/oa.duration;
            const double offB=qRound64(ob.offset*rb),offA=qRound64(oa.offset*ra);
            const float scaleB=float(b.ref.scale/rb),scaleA=float(a.ref.scale/ra);
            auto fits=[](double v){return qIsFinite(v) && v>-INT_MAX && v<INT_MAX;};
            if(!fits(offB) || !fits(offA) || !qIsFinite(scaleB) || !qIsFinite(scaleA) || scaleB<=0 || scaleA<=0 ||
               !fits(offB+nb.duration) || !fits(offA+na.duration) ||
               !fits(std::floor(float(offB)*scaleB+.5f)) || !fits(std::floor(float(offB+nb.duration)*scaleB+.5f)) ||
               !fits(std::floor(float(offA)*scaleA+.5f)) || !fits(std::floor(float(offA+na.duration)*scaleA+.5f)))return {};
            nb.offset=int(offB);na.offset=int(offA);
            if(nb.duration<=0 || na.duration<=0 || b.frameAt(nb.start)>=b.frameAt(nb.end()) ||
               a.frameAt(na.start)>=a.frameAt(na.end()))return {};
            ClipChanges changes;changes[out]=nb;changes[in]=na;
            cutScales.clear();cutScales[out]=scaleB;cutScales[in]=scaleA;
            cutChanges=changes;
            // Release commits through commitEdge, which takes cutChanges.
            trimScale=cutScales.value(dragClip);
            return changes;
        }
        const qint64 offB=inOutMode==12 || inOutMode==13?qint64(ob.offset)-dt:ob.offset;
        const qint64 offA=inOutMode==9 || inOutMode==12?qint64(oa.offset)+dt:oa.offset;
        if(offB<=-INT_MAX || offB>=INT_MAX || offA<=-INT_MAX || offA>=INT_MAX)return {};
        nb.offset=int(offB);na.offset=int(offA);
        if(nb.duration<=0 || na.duration<=0 || b.frameAt(nb.start)>=b.frameAt(nb.end()) ||
           a.frameAt(na.start)>=a.frameAt(na.end()))return {};
        ClipChanges changes;changes[out]=nb;changes[in]=na;
        return changes;
    }
    // CDragClipBodyOperation::OnMouseMove 0x18f1a0 mode 15 (Clip Roll Stick
    // Roll): the clip moves by the delta, the previous clip on the track
    // grows by it and the next clip's start and offset follow it, each
    // neighbour keeping a tick (a frame for film clips).
    ClipChanges slidePreview(int target){
        if(dragClip<0 || dragClip>=s.clips.size())return {};
        const Clip &c=s.clips[dragClip];
        const ClipState o=c.state;
        const int prev=neighbour(dragClip,-1),next=neighbour(dragClip,1);
        qint64 lo=-INT_MAX+1,hi=INT_MAX-1;
        if(prev>=0){
            const auto &p=s.clips[prev];
            lo=1-qint64(p.state.duration);
            if(!c.lane)lo=qMax(lo,qint64(p.filmTime(p.begin+1))-p.state.end());
        }else if(!c.lane)lo=qMin(qint64(c.filmTime(0)),qint64(o.start))-o.start;
        if(next>=0){
            const auto &n=s.clips[next];
            hi=qint64(n.state.duration)-1;
            if(!c.lane)hi=qMin(hi,qint64(n.filmTime(n.end-1))-n.state.start);
        }else if(!c.lane)hi=qMax(qint64(c.filmTime(s.count)),qint64(o.end()))-o.end();
        if(c.lane){
            // Same movie / owner-shot range a plain move gets in editPlacementAt.
            int bl=c.filmTime(0),bh=c.filmTime(s.count);
            if(auto owner=soundOwner(c.ref)){
                bl=c.filmTime(qMax(0,owner->begin));
                bh=c.filmTime(qMin(s.count,owner->end));
            }
            lo=qMax(lo,qint64(qMin(bl,o.start))-o.start);
            hi=qMin(hi,qint64(qMax(bh,o.end()))-o.end());
        }
        if(lo>hi)return {};
        qint64 dt=qBound(lo,qint64(target)-o.start,hi);
        if(!dt)return {};
        auto fits=[](qint64 v){return v>-INT_MAX && v<INT_MAX;};
        ClipChanges changes;
        ClipState a=o;
        if(!fits(qint64(o.start)+dt) || !fits(qint64(o.end())+dt))return {};
        a.start=int(o.start+dt);changes[dragClip]=a;
        if(prev>=0){
            auto p=s.clips[prev].state;
            p.duration=int(p.duration+dt);changes[prev]=p;
        }
        if(next>=0){
            auto n=s.clips[next].state;
            if(!fits(qint64(n.offset)+dt))return {};
            n.start=int(n.start+dt);n.duration=int(n.duration-dt);n.offset=int(n.offset+dt);
            changes[next]=n;
        }
        for(auto it=changes.cbegin();it!=changes.cend();++it){
            const auto &k=s.clips[it.key()];
            if(it->duration<=0 || k.frameAt(it->start)>=k.frameAt(it->end()))return {};
        }
        return changes;
    }
    // Mode 16 (Clip Scale): scale by (press - head) / (pointer - head) in
    // pixels and keep the media under the playhead in place:
    // offset = (offset + head - start) / f - (head - start).
    bool scaleAboutHead(const Clip &c,int px,int press,ClipState &a,float &scale)const{
        const int head=x(s.frame);
        const int dx0=press-head,dx1=px-head;
        if(!dx0 || !dx1 || !(c.ref.scale>0))return false;
        const double f=double(dx0)/dx1;
        const double newScale=c.ref.scale*f;
        if(!(f>0) || !qIsFinite(newScale) || newScale<=0 || newScale>=1e6)return false;
        const double media=double(c.filmTime(s.frame))-c.state.start;
        const double offset=(c.state.offset+media)/f-media;
        if(!qIsFinite(offset) || offset<=-INT_MAX || offset+c.state.duration>=INT_MAX ||
           float(offset)*float(newScale)<=-INT_MAX || float(offset+c.state.duration)*float(newScale)>=INT_MAX)return false;
        a=c.state;a.offset=int(qRound64(offset));
        scale=float(newScale);
        return true;
    }
    ClipChanges scalePreview(int px){
        if(dragClip<0 || dragClip>=s.clips.size())return {};
        ClipState a{};float scale=0;
        if(!scaleAboutHead(s.clips[dragClip],px,clipX,a,scale))return {};
        trimScale=scale;
        ClipChanges changes;changes[dragClip]=a;
        return changes;
    }
    // Project the drag into the shot's parent time domain. Only the
    // proposed states are painted until the whole edit is accepted.
    ClipChanges edgePreview(int target){
        const auto &c=s.clips[dragClip];
        const auto &old=c.state;
        const bool tail=trimMode>4;
        int kind=trimMode-(tail?4:0);
        if(!rippleEdge && kind!=3){
            if(kind==4){
                qint64 start=qint64(target)-(tail?old.duration:0);
                if(start<=-INT_MAX || start>=INT_MAX)return {};
                return editPlacementAt(dragClip,MoveClip,int(start));
            }
            auto changes=editPlacementAt(dragClip,action,target);
            if(kind==2 && changes.contains(dragClip)){
                auto &a=changes[dragClip];
                qint64 offset=qint64(old.offset)+(tail?old.duration-a.duration:0);
                if(offset<=-INT_MAX || offset>=INT_MAX)return {};
                a.offset=int(offset);
            }
            return changes;
        }
        if(old.duration<=0)return {};
        const auto grid=[&](qint64 tick)->qint64{
            if(tick<=-INT_MAX || tick>=INT_MAX)return tick;
            int f=qRound(c.ref.global(c.ref.film,int(tick))*s.fps/10000.);
            return c.filmTime(f);
        };
        qint64 delta=qint64(target)-(tail?old.end():old.start);
        if(!delta)return {};
        qint64 start=old.start,duration=old.duration,offset=old.offset;
        if(kind==4){
            qint64 lo=c.filmTime(0),hi=c.filmTime(s.count);
            if(tail){
                int next=neighbour(dragClip,1);
                if(next>=0)hi=s.clips[next].state.start;
                for(const auto &other:s.clips)if(other.trackId==c.trackId && other.state.start<old.start)
                    lo=qMax(lo,qint64(old.start)+c.filmTime(0)-other.state.start);
                delta=qMin(delta,hi-old.end());
            }else{
                int prev=neighbour(dragClip,-1);
                if(prev>=0)lo=s.clips[prev].state.end();
            }
            start=grid(qMax(lo,start+delta));
            duration=grid(start+old.duration)-start;
        }else if(rippleEdge){
            // The left handle keeps the shot's timeline start in place
            // and changes the outgoing cut by the inverse mouse delta.
            qint64 end=grid(qint64(old.end())+(tail?delta:-delta));
            duration=qMax(end,qint64(c.filmTime(c.begin+1)))-start;
            if((kind==1 && !tail) || (kind==2 && tail))offset+=old.duration-duration;
        }else{
            auto change=editPlacementAt(dragClip,action,target);
            if(!change.contains(dragClip))return {};
            start=change[dragClip].start;duration=change[dragClip].duration;
        }
        if(duration<=0 || duration>=INT_MAX || start<=-INT_MAX || start+duration>=INT_MAX)return {};
        if(kind==3){
            const double ratio=double(duration)/old.duration;
            offset=qRound64(old.offset*ratio);
            trimScale=float(c.ref.scale/ratio);
            if(!qIsFinite(trimScale) || trimScale<=0)return {};
        }
        if(offset<=-INT_MAX || offset>=INT_MAX || offset+duration>=INT_MAX)return {};
        ClipState a=old;a.start=int(start);a.duration=int(duration);a.offset=int(offset);
        if(a==old || c.frameAt(a.start)>=c.frameAt(a.end()))return {};
        ClipChanges changes;changes[dragClip]=a;
        if(!rippleEdge)return changes;
        const bool before=trimMode==8;
        qint64 shift=before?start-old.start:start+duration-old.end();
        for(int i=0;i<s.clips.size();++i){
            const auto &other=s.clips[i];
            if(!shift || other.trackId!=c.trackId || i==dragClip)continue;
            auto b=other.state;
            if(before?b.start>=old.start:b.start<=old.start)continue;
            qint64 moved=grid(b.start+shift),end=grid(moved+b.duration);
            if(moved<=-INT_MAX || end>=INT_MAX || end<=moved || end-moved>=INT_MAX)return {};
            b.start=int(moved);b.duration=int(end-moved);
            if(b!=other.state)changes[i]=b;
        }
        return changes;
    }
    // Match by the original half-open shot range. Offsets precede time
    // scaling, so an ordinary left trim leaves surviving media stationary.
    qint64 syncedStart(const ClipChanges &changes,int start,bool dragging)const{
        for(auto it=changes.cbegin();it!=changes.cend();++it){
            const auto &shot=s.clips[it.key()];
            const auto &old=shot.state;
            if(shot.lane || start<old.start || start>=old.end())continue;
            const qint64 local=qint64(start)-old.start+old.offset;
            const qint64 origin=qint64(it->start)-it->offset;
            const float scaled=!dragging?0.f:it.key()==dragClip && trimScale>0?trimScale:cutScales.value(it.key(),0.f);
            if(scaled>0){
                double t=double(local)*shot.ref.scale/scaled+origin;
                return qIsFinite(t) && t>-INT_MAX && t<INT_MAX?qRound64(t):INT_MAX;
            }
            return origin+local;
        }
        if(dragging && rippleEdge && changes.contains(dragClip)){
            const auto &old=s.clips[dragClip].state;
            const auto a=changes.value(dragClip);
            if(trimMode==8 && start<old.start)return qint64(start)+a.start-old.start;
            if(trimMode!=8 && start>=old.end())return qint64(start)+a.end()-old.end();
        }
        return start;
    }
    bool followPicture(ClipChanges &changes,QMap<QString,int> &aux,bool dragging)const{
        bool film=false;
        for(auto i=changes.cbegin();i!=changes.cend();++i)if(!s.clips[i.key()].lane){film=true;break;}
        if(!film)return true;
        auto move=[&](const Clip &c,int index){
            if(c.ref.ownerShot)return true;
            qint64 start=syncedStart(changes,c.state.start,dragging);
            if(start==c.state.start)return true;
            if(start<=-INT_MAX || start+c.state.duration>=INT_MAX)return false;
            if(index<0)aux.insert(c.id,int(start));
            else {auto a=c.state;a.start=int(start);changes.insert(index,a);}
            return true;
        };
        for(int i=0;i<s.clips.size();++i){
            const auto &c=s.clips[i];
            if(c.lane && !changes.contains(i) && s.tracks.value(c.lane).synched && !move(c,i))return false;
        }
        for(const auto &lane:s.tracks)if(lane.synched && lane.kind!=1)
            for(const auto &c:lane.elements)if(!move(c,-1))return false;
        return true;
    }
    QMap<QString,int> syncedPreview;
