    // The session stores absolute or playhead-relative movie ticks. Only
    // project into the active shot at the boundary to frame-based editing.
    // CQMotionEditorView resets to a fresh range each time Shift is
    // pressed. A second drag before releasing Shift defines the falloffs.
    bool extendMotionHold=false;
    struct MotionDrag {
        bool active=false,create=false,region=false,miss=false;
        int a=0,b=0,pressX=0,lastX=0,grabOffset=0,frames[4]={};
        int renderFrame=-1;
        MotionRange original,preview;
        bool retiming=false,valid=true,right=false,extend=false,ruler=false;
        int shift=0;
        MarkList marks;
    } timeDrag;
    // CQMotionEditorView::GetCursor_11dc90: Shift (mode 9) and a coincident
    // edge group split, a single edge resizes, a region (mode 8) moves.
    // Ruler drags are an x64 path and keep the hand cursor.
    static Qt::CursorShape motionDragCursor(const MotionDrag &h){
        if(h.ruler)return Qt::ClosedHandCursor;
        if(h.miss)return Qt::ArrowCursor;
        if(h.create)return Qt::SplitHCursor;
        if(h.region)return Qt::SizeAllCursor;
        return h.a!=h.b?Qt::SplitHCursor:Qt::SizeHorCursor;
    }
    static qint64 motionTick(int frame){return qRound64(frame*10000./s.fps);}
    qint64 motionPixelTime(int px)const{
        double frame=frameAtPixel(px);
        return qRound64(qBound(0.,frame,double(s.count-1))*10000./s.fps);
    }
    qint64 snapMotionTime(qint64 time)const{
        return snapToFrame?qRound64(qRound64(time*s.fps/10000.)*10000./s.fps):time;
    }
    static bool motionInfinite(int tick){return tick==-INT_MAX || tick==INT_MAX;}
    static void motionFrames(int *out,const MotionRange &r){
        qint64 base=r.relative?motionTick(s.frame):0;
        for(int i=0;i<4;++i){
            int t=r.ticks[i];
            if(motionInfinite(t))out[i]=i<2?INT_MIN:INT_MAX;
            else out[i]=int(qBound(qint64(INT_MIN+1),qRound64((t+base)*s.fps/10000.),qint64(INT_MAX-1)));
        }
    }
    void motionFrames(int *out)const{
        motionFrames(out,timeDrag.active?timeDrag.preview:scrubMotionSelection());
    }
    static bool setMotionFrame(MotionRange &r,int i,int frame){
        if(frame==INT_MIN || frame==INT_MAX){r.ticks[i]=i<2?-INT_MAX:INT_MAX;return true;}
        qint64 t=motionTick(frame)-(r.relative?motionTick(s.frame):0);
        if(t<=-INT_MAX || t>=INT_MAX)return false;
        r.ticks[i]=int(t);return true;
    }
    void cancelTimeDrag(){
        if(!timeDrag.active)return;
        Floating::restore();
        bool cancel=timeDrag.retiming;
        timeDrag=MotionDrag();unsetCursor();
        if(cancel){
            emit motionTiming(0);
            if(curve==&graph.display)graph.sync();
        }
        update();
    }
    // False when the range is rejected (invalid, bad falloff, or a failed
    // floating rebuild/retime); an unchanged no-op range counts as accepted.
    bool commitTimeSelection(const MotionRange &after,const QString &label,int head=-1,bool retime=false,int shift=0,int leftType=-1,int rightType=-1){
        cancelTimeDrag();
        int previous=Floating::attachedHead();
        bool moved=previous>=0 && previous!=s.frame;
        if(leftType<0)leftType=motionDefaults.falloff[0];
        if(rightType<0)rightType=motionDefaults.falloff[1];
        bool sameFalloff=leftType==motionDefaults.falloff[0] && rightType==motionDefaults.falloff[1];
        if(leftType>15 || rightType>15 || !after.valid())return false;
        if(sameFalloff && after==motionDefaults.selection && !retime && !moved && (head<0 || head==s.frame))return true;
        if(moved && head<0)head=s.frame;
        struct Change:QUndoCommand{
            Timestrip *strip;
            MotionRange before,after;
            int from,to,oldLeft,oldRight,newLeft,newRight;
            Change(Timestrip *t,const MotionRange &r,int head,int l,int h):strip(t),before(motionDefaults.selection),after(r),
                from(head<0?-1:s.frame),to(head),oldLeft(motionDefaults.falloff[0]),oldRight(motionDefaults.falloff[1]),newLeft(l),newRight(h){}
            void apply(const MotionRange &r,int head,int l,int h){
                strip->cancelTimeDrag();
                motionDefaults.falloff[0]=l;motionDefaults.falloff[1]=h;
                motionDefaults.selection=r;emit strip->motionAttached(r.relative);
                if(head>=0){s.frame=qBound(0,head,s.count-1);strip->reveal();}
                else strip->update();
            }
            void undo()override{apply(before,from,oldLeft,oldRight);}
            void redo()override{apply(after,to,newLeft,newRight);}
        };
        emit editing();
        auto change=new Change(this,after,head,leftType,rightType);change->setText(label);
        if(moved)change->from=previous;
        // Neither Change nor a selection-carrying Floating::Edit merges, so
        // a successful push always advances the index.
        int pushed=history->index();
        Floating::change(*history,change,retime,shift);
        return history->index()!=pushed;
    }
    void attachSelection(){
        auto r=motionDefaults.selection;
        qint64 delta=motionTick(s.frame)*(r.relative?1:-1);
        for(auto &t:r.ticks)if(!motionInfinite(t)){
            qint64 v=t+delta;if(v<=-INT_MAX || v>=INT_MAX)return;
            t=int(v);
        }
        r.relative=!r.relative;
        commitTimeSelection(r,tr("Change Time Selection Attachment"));
    }
    void configureMotionOption(QAction *a,MotionBindings::Command cmd){
        using M=MotionBindings;
        bool value=false;
        switch(cmd){
        case M::AttachTimeSelection:value=motionDefaults.selection.relative;break;
        case M::AutofallOffToBookmarksMode:value=autoFalloffToBookmarks;break;
        case M::ToggleFloatingModificationLayer:value=Floating::enabled;break;
        case M::ToggleDeleteAddsSamplesAtEdges:value=addDeleteEdges;break;
        case M::ToggleBookmarksAttachedToLogs:value=attachMotionMarks;break;
        case M::ShowSamplePoints:value=showSamplePoints;break;
        case M::ShowWaveform:value=showSoundwave;break;
        case M::SetTransformMode:value=writeMode==3;break;
        case M::SetOverwriteMode:value=writeMode==2;break;
        case M::SetOffsetMode:value=writeMode==1;break;
        default:return;
        }
        a->setText(motionBindings.caption(cmd));
        a->setEnabled(cmd!=M::AutofallOffToBookmarksMode || motionDefaults.selection.relative);
        a->setCheckable(true);a->setChecked(value);
    }
    void runMotionCommand(MotionBindings::Command cmd,const QPoint *menuPoint=nullptr){
        using M=MotionBindings;
        if(mode!=1 || timeDrag.active || dragMark>=0)return;
        if(!menuPoint && (cmd==M::CutSamples || cmd==M::CopySamples) && selectedIndex()>=0){
            bookmarkClipboard(cmd==M::CutSamples?0:1);return;
        }
        if(!menuPoint && cmd==M::PasteSamples && !Transfer::buffer.bookmarks.isEmpty()){bookmarkClipboard(2);return;}
        switch(cmd){
        case M::SetTransformMode:case M::SetOverwriteMode:case M::SetOffsetMode:
            writeMode=3-(cmd-M::SetTransformMode);emit writeModeChanged(writeMode);break;
        case M::SelectAllTime:resetSelection();break;
        case M::SelectCurrentShot:{
            auto r=motionDefaults.selection;
            for(int i=0;i<4;++i)if(!setMotionFrame(r,i,i<2?first:last))return;
            commitTimeSelection(r,tr("Select Current Shot"));break;
        }
        case M::CutSamples:emit deleteSelectedMotion(true);break;
        case M::CopySamples:emit copySelectedMotion();break;
        case M::PasteSamples:emit pasteSelectedMotion();break;
        case M::DeleteSamples:
            if(!menuPoint && selectedIndex()>=0)removeMark(selectedIndex());
            else emit deleteSelectedMotion(false);
            break;
        case M::AttachTimeSelection:attachSelection();break;
        case M::EditTimeSelection:editTimeSelection();break;
        case M::AddBookmarkAtHead:setMark(-1,s.frame,false);break;
        case M::AddBookmarkAtTimeSelection:bookmarkMotionSelection();break;
        case M::FrameSelection:frameMotionShot();break;
        case M::FrameTimeSelection:{
            int bounds[6];
            if(motionSelection(bounds))frameMotionRange(bounds[0],bounds[3]);
            break;
        }
        case M::SetFalloffInterpolationLinear:
        case M::SetFalloffInterpolationEaseIn:
        case M::SetFalloffInterpolationEaseOut:
        case M::SetFalloffInterpolationEaseInOut:{
            auto pos=mapFromGlobal(menuPoint?*menuPoint:QCursor::pos());
            if(!rect().contains(pos))return;
            int edges[4];motionSelectionPixels(edges,scrubMotionSelection());
            int f=pos.x(),index=cmd-M::SetFalloffInterpolationLinear;
            emit motionFalloffPicked(f<edges[1]?0:f>edges[2]?1:2,index?index+1:6);
            break;
        }
        case M::ToggleFloatingModificationLayer:
            if(Floating::active())Floating::finish(*history);
            Floating::enabled=!Floating::enabled;break;
        case M::ToggleDeleteAddsSamplesAtEdges:addDeleteEdges=!addDeleteEdges;break;
        case M::ToggleBookmarksAttachedToLogs:
            attachMotionMarks=!attachMotionMarks;emit motionMarksAttached(attachMotionMarks);break;
        case M::AutofallOffToBookmarksMode:
            if(motionDefaults.selection.relative)autoFalloffToBookmarks=!autoFalloffToBookmarks;
            break;
        case M::ShowSamplePoints:showSamplePoints=!showSamplePoints;update();break;
        case M::ShowWaveform:showSoundwave=!showSoundwave;emit soundwaveChanged(showSoundwave);update();break;
        default:break;
        }
    }
    void timeSelectionMenu(const QPoint &pos,int strip=-1){
        emit editing();
        using M=MotionBindings;
        QMenu menu(this);
        QMap<QAction*,M::Command> commands;
        auto item=[&](M::Command cmd,QMenu *parent=nullptr){
            auto a=(parent?parent:&menu)->addAction(motionBindings.caption(cmd));
            configureMotionOption(a,cmd);commands[a]=cmd;
            if(cmd==M::FrameTimeSelection){
                int bounds[6];a->setEnabled(motionSelection(bounds));
            }
        };
        // ShowSamplesMenu 0x11edc0 + 0x116e80 retail order; x64 extras follow.
        item(M::SelectAllTime);
        item(M::CutSamples);item(M::CopySamples);item(M::PasteSamples);item(M::DeleteSamples);
        menu.addSeparator();
        item(M::AddBookmarkAtHead);item(M::AddBookmarkAtTimeSelection);
        menu.addSeparator();
        auto filters=menu.addMenu(tr("Filters"));
        auto smooth=filters->addAction(tr("Smooth Samples"));
        auto jitter=filters->addAction(tr("Jitter Samples"));
        auto resample=menu.addMenu(tr("Resample"));
        const QString rates[]={tr("At Bookmarks"),tr("On Quarter Frames"),tr("On Half Frames"),
            tr("On Frames"),tr("Every 2 Frames"),tr("Every 3 Frames"),tr("Every 4 Frames")};
        QMap<QAction*,int> jobs;
        for(int i=0;i<7;++i)jobs[resample->addAction(rates[i])]=i;
        jobs[menu.addAction(tr("Remove Redundant Keys"))]=-1;
        menu.addSeparator();
        item(M::ToggleFloatingModificationLayer);item(M::ToggleDeleteAddsSamplesAtEdges);
        item(M::ShowSamplePoints);item(M::ShowWaveform);
        menu.addSeparator();
        item(M::SelectCurrentShot);item(M::AttachTimeSelection);item(M::EditTimeSelection);
        auto writeModes=menu.addMenu(tr("Write Mode"));
        for(int i=M::SetTransformMode;i<=M::SetOffsetMode;++i)item(M::Command(i),writeModes);
        item(M::FrameSelection);item(M::FrameTimeSelection);
        auto falloff=menu.addMenu(tr("Falloff Interpolation"));
        for(int i=M::SetFalloffInterpolationLinear;i<=M::SetFalloffInterpolationEaseInOut;++i)
            item(M::Command(i),falloff);
        item(M::ToggleBookmarksAttachedToLogs);item(M::AutofallOffToBookmarksMode);
        if(strip>=0)addRulerMenu(menu,strip!=0);
        auto a=menu.exec(pos);
        if(commands.contains(a))runMotionCommand(commands.value(a),&pos);
        else if(a==smooth || a==jitter)emit filterSamples(a==jitter);
        else if(jobs.contains(a))emit sampleOperation(jobs.value(a));
    }
#include "motion_range_dialog.inl"
    void frameMotionRange(int a,int b){
        if(a<0 || b<a || b>=s.count)return;
        const int pixels=timeWidth(),pad=qMin(30,pixels/4);
        const int length=b-a+1;
        const double target=double(length)*pixels/(pixels-2*pad);
        span=qBound(qMin(12,s.count),qRound(qMin(target,double(s.count))),s.count);
        left=qBound(0,a-(span-length)/2,s.count-span);
        lastHeadFrame=s.frame;update();
    }
    void frameMotionShot(){
        // CQMotionEditor::FrameSelection_Slot50 (0x116f20) targets the shot.
        if(first>last)return;
        if(s.frame<first || s.frame>last)emit seek(qBound(first,s.frame,last));
        frameMotionRange(first,last);
    }
    // CQMotionEditorView::HitTest (0x11da00). A narrow center hit moves
    // coincident boundaries together. Grab either side to separate them.
    MotionDrag motionHit(int px,bool shift)const{
        MotionDrag h;
        h.original=h.preview=motionDefaults.selection;
        motionFrames(h.frames,h.original);h.pressX=px;
        int pixels[4];motionSelectionPixels(pixels,h.original);
        int closestEdge=-1,best=INT_MAX;
        if(!shift){
            // Retail tests the hold boundary (times[1] / times[2]), so an
            // infinite falloff with a finite hold is not an edge grab.
            if(h.original.ticks[1]==-INT_MAX && px-gut()<10){h.b=1;return h;}
            if(h.original.ticks[2]==INT_MAX && width()-px<=10){h.a=2;h.b=3;return h;}
            for(int i=0;i<4;++i){
                if(motionInfinite(h.original.ticks[i]))continue;
                int d=qAbs(pixels[i]-px);
                if(d<best){closestEdge=i;best=d;}
            }
            if(closestEdge>=0){
                int delta=px-pixels[closestEdge];
                if(best<10 || (best<20 && ((closestEdge==0 && delta<0) || (closestEdge==3 && delta>0)))){
                    h.grabOffset=delta;h.a=h.b=closestEdge;
                    while(h.b<3 && h.original.ticks[h.b+1]==h.original.ticks[closestEdge])++h.b;
                    if(delta < -5)h.b=h.a;
                    if(delta > 5)h.a=h.b;
                    return h;
                }
            }
            if(px>=pixels[0] && px<=pixels[3]){
                h.region=true;
                h.a=px<pixels[1]?0:px<pixels[2]?1:2;
                h.b=h.a+1;
                while(h.a && h.original.ticks[h.a]==h.original.ticks[h.a-1])--h.a;
                while(h.b<3 && h.original.ticks[h.b]==h.original.ticks[h.b+1])++h.b;
                return h;
            }
        }
        h.create=shift;h.miss=!shift;return h;
    }
    void chooseTimeRegion(qint64 tick){
        // GetTimeSelectionRegion (0x1a0f50): move the nearest group
        // directly to the cursor, without the normal handle grab offset.
        auto &h=timeDrag;
        h.right=true;h.create=h.region=false;
        h.grabOffset=0;
        auto f=tick-(h.original.relative?motionTick(s.frame):0);
        const auto &ticks=h.original.ticks;
        auto mid=[&](int i){return (qint64(ticks[i])+ticks[i+1])*.5;};
        h.a=h.b=f<=ticks[1]?(f>mid(0)?1:0):f>=ticks[2]?(f>=mid(2)?3:2):(f>mid(1)?2:1);
        while(h.a>0 && ticks[h.a-1]==ticks[h.a])--h.a;
        while(h.b<3 && ticks[h.b+1]==ticks[h.b])++h.b;
    }
    void startTimeDrag(QMouseEvent *e,bool wholeSelection=false){
        emit editing();
        if(wholeSelection){
            timeDrag=MotionDrag();
            timeDrag.original=timeDrag.preview=motionDefaults.selection;
            motionFrames(timeDrag.frames,timeDrag.original);
            timeDrag.pressX=e->x();
            timeDrag.b=3;
            timeDrag.region=timeDrag.ruler=true;
        }else timeDrag=motionHit(e->x(),e->modifiers()&Qt::ShiftModifier);
        if(timeDrag.miss)return;
        if(timeDrag.create && e->button()==Qt::LeftButton)Floating::finish(*history);
        if((e->modifiers()&Qt::AltModifier) && !(e->modifiers()&Qt::ShiftModifier) &&
           timeDrag.frames[0]==INT_MIN && timeDrag.frames[3]==INT_MAX){
            timeDrag.create=false;timeDrag.region=true;timeDrag.a=0;timeDrag.b=3;
        }
        if(!(e->modifiers()&Qt::ShiftModifier))extendMotionHold=false;
        timeDrag.extend=extendMotionHold && timeDrag.create;
        if(e->button()==Qt::RightButton){
            chooseTimeRegion(motionPixelTime(timeDrag.pressX));
        }
        timeDrag.lastX=e->x();timeDrag.active=true;
        setCursor(motionDragCursor(timeDrag));
        if(timeDrag.create || timeDrag.right)previewTimeDrag(e);
    }
    void showTimePreview(const MotionRange &next,qint64 shift,bool retime){
        auto &h=timeDrag;
        h.valid=next.valid();h.preview=next;
        if(retime && h.valid && (next!=h.original || (shift && next.ticks[0]==-INT_MAX && next.ticks[3]==INT_MAX))){
            if(motionInfinite(next.ticks[0])!=motionInfinite(h.original.ticks[0]) ||
               motionInfinite(next.ticks[3])!=motionInfinite(h.original.ticks[3]) ||
               shift<=-INT_MAX || shift>=INT_MAX)h.valid=false;
            if(h.valid){
                Floating::restore();
                h.retiming=true;h.shift=int(shift);
                if(Floating::active())timePreview(Floating::preview(true,h.shift),nullptr);
                else emit motionTiming(1);
                update();return;
            }
        }
        if(h.retiming){h.retiming=false;h.marks=MarkList();emit motionTiming(0);}
        if(h.valid && next!=h.original)h.valid=Floating::preview();
        else Floating::restore();
        if(curve==&graph.display)graph.sync();
        setCursor(h.valid?motionDragCursor(h):Qt::ForbiddenCursor);
        update();
    }
    void previewTimeDrag(QMouseEvent *e){
        previewTimeDrag(e->x(),e->modifiers());
    }
    // CQMotionEditorView 0x11e380/0x11e470: modifiers change the
    // operation even when the pointer hasn't delivered another move.
    bool motionModifier(QKeyEvent *e,bool down){
        if(!timeDrag.active || (e->key()!=Qt::Key_Alt && e->key()!=Qt::Key_Control))return false;
        if(!e->isAutoRepeat() && !timeDrag.create){
            auto mods=e->modifiers();
            mods.setFlag(e->key()==Qt::Key_Alt?Qt::AltModifier:Qt::ControlModifier,down);
            previewTimeDrag(timeDrag.lastX,mods);
        }
        e->accept();return true;
    }
    void previewTimeDrag(int px,Qt::KeyboardModifiers mods,int startFrame=-1,int endFrame=-1){
        const bool viewport=startFrame>=0;
        auto &h=timeDrag;
        h.lastX=px;h.renderFrame=-1;
        // Work in movie ticks until the final write to the attached range.
        // Reserve sentinels outside even the sum of two finite DmeTime values.
        constexpr qint64 inf=qint64(1)<<50;
        const qint64 base=h.original.relative?motionTick(s.frame):0;
        qint64 v[4],old[4];
        for(int i=0;i<4;++i){
            int tick=h.original.ticks[i];
            old[i]=v[i]=motionInfinite(tick)?(i<2?-inf:inf):base+tick;
        }
        const int a=h.a,b=h.b;
        const qint64 origin=viewport?motionTick(startFrame):motionPixelTime(h.pressX);
        qint64 f=viewport?motionTick(endFrame):snapMotionTime(motionPixelTime(px-h.grabOffset));
        qint64 shift=0;
        bool retime=!h.create && (mods&Qt::AltModifier);
        bool remap=(mods&Qt::ControlModifier) && v[0]!=-inf && v[3]!=inf;
        if(h.create){
            qint64 end=viewport?f:px<gut()+10?-inf:px>width()-10?inf:f;
            qint64 start=snapMotionTime(origin);
            qint64 lo=qMin(start,end),hi=qMax(start,end);
            if(h.extend){
                v[0]=lo;v[3]=hi;std::sort(v,v+4);
                if(v[0]==-inf)v[1]=-inf;
                if(v[3]==inf)v[2]=inf;
            }else{v[0]=v[1]=lo;v[2]=v[3]=hi;}
        }else if(px==h.pressX && !h.right){showTimePreview(h.original,0,false);return;}
        else if(h.region){
            // DragTimeSelection_118b50 snaps each translated edge separately.
            qint64 d=motionPixelTime(px)-origin;
            int l=a,r=b;
            while(l<=b && v[l]==-inf)++l;
            while(r>=a && v[r]==inf)--r;
            if(l>r){showTimePreview(h.original,snapMotionTime(d),retime);return;}
            qint64 lo=a==2?v[remap?0:1]:0;
            qint64 hi=b==1?v[remap?3:2]:motionTick(s.count-1);
            d=qBound(qMin(lo,v[l])-v[l],d,qMax(hi,v[r])-v[r]);
            for(int i=l;i<=r;++i)v[i]=snapMotionTime(old[i]+d);
            if(a==2)v[2]=qMax(v[2],lo);
            if(b==1)v[1]=qMin(v[1],hi);
            shift=snapMotionTime(d);
        }else{
            if(a>0 && a!=1)f=qMax(f,v[remap?0:a-1]);
            if(b<3 && b!=2)f=qMin(f,v[remap?3:b+1]);
            for(int i=a;i<=b;++i)v[i]=f;
            if(!viewport && !retime && !remap){
                if(px<gut()+10 && b==1 && (f<=v[0] || v[0]==-inf))v[0]=v[1]=-inf;
                if(px>width()-10 && a==2 && (f>=v[3] || v[3]==inf))v[2]=v[3]=inf;
            }
        }
        if(remap && !h.create){
            auto scale=[&](int i,int l,int r){
                if(old[r]<=old[l] || v[l]>v[r])return;
                double ratio=double(old[i]-old[l])/(old[r]-old[l]);
                v[i]=qBound(v[l],snapMotionTime(v[l]+qRound64(ratio*(v[r]-v[l]))),v[r]);
            };
            for(int i=1;i<a;++i)scale(i,0,a);
            for(int i=b+1;i<3;++i)scale(i,b,3);
        }
        v[0]=qMin(v[0],v[1]);v[3]=qMax(v[3],v[2]);
        MotionRange next=h.original;
        for(int i=0;i<4;++i){
            if(v[i]==-inf || v[i]==inf)next.ticks[i]=v[i]<0?-INT_MAX:INT_MAX;
            else if(v[i]-base<=-INT_MAX || v[i]-base>=INT_MAX){
                showTimePreview(h.original,0,false);return;
            }else next.ticks[i]=int(v[i]-base);
        }
        // 0x118760 previews the edited edge. 0x118b50 follows the
        // first hold in a translated region. Creation follows the moving
        // end even when dragging backwards (0x119480 and 0x1195b0).
        if(!retime && s.shotId!=-1 && first<=last){
            qint64 tick=h.create?(viewport?f:motionPixelTime(px)):v[h.region && a==0?1:a];
            if(tick!=-inf && tick!=inf)
                h.renderFrame=int(qBound(qint64(first),qRound64(tick*s.fps/10000.),qint64(last)));
        }
        showTimePreview(next,shift,retime);
    }
    void finishTimeDrag(QMouseEvent *e){
        previewTimeDrag(e);commitTimeDrag(e->modifiers());
    }
    void commitTimeDrag(Qt::KeyboardModifiers mods){
        if(!timeDrag.valid){cancelTimeDrag();return;}
        if(timeDrag.retiming){
            if(Floating::active())acceptRetime();
            else emit motionTiming(2);
            cancelTimeDrag();return;
        }
        auto next=timeDrag.preview;
        int head=-1;
        if(timeDrag.create){
            extendMotionHold=!timeDrag.extend && (mods&Qt::ShiftModifier);
            int v[4];motionFrames(v,next);
            head=v[1]==INT_MIN?(v[2]==INT_MAX?0:v[2]):v[2]==INT_MAX?v[1]:int((qint64(v[1])+v[2])/2);
            head=qBound(0,head,s.count-1);
            if(next.relative)for(auto &tick:next.ticks)if(!motionInfinite(tick)){
                auto translated=tick+motionTick(s.frame)-motionTick(head);
                if(translated<=-INT_MAX || translated>=INT_MAX){cancelTimeDrag();return;}
                tick=int(translated);
            }
        }
        // drawtimeregions_11c5c0 case 9 commits the range, then jumps to its
        // center under CDisableUndoScopeGuard: undo keeps the playhead.
        // Jump first so a floating layer rebuilds at the new head (its own
        // "moved" logic then owns the head); undo the jump on rejection.
        int old=s.frame;
        bool jump=head>=0 && head!=s.frame;
        if(jump)s.frame=head;
        if(!commitTimeSelection(next,tr("Modify Time Selection"))){
            if(jump){s.frame=old;update();}
        }else if(jump)reveal();
    }
    bool motionShortcut(QKeyEvent *k,bool overrideOnly){
        int key=k->key();
        if(timeDrag.active){
            if(!overrideOnly && key==Qt::Key_Escape)cancelTimeDrag();
            return true;
        }
        if(floatingKey(k,overrideOnly))return true;
        return motionBindings.route(k);
    }
public:
    void installMotionViewMenu(QMenu *menu){
        auto sep=menu->addSeparator();
        connect(menu,&QMenu::aboutToShow,this,[this,sep]{sep->setVisible(mode==1);});
        for(int i=MotionBindings::AutofallOffToBookmarksMode;i<=MotionBindings::ToggleBookmarksAttachedToLogs;++i){
            auto cmd=MotionBindings::Command(i);
            auto a=menu->addAction(motionBindings.caption(cmd));
            a->setProperty("motionViewProxy",true);
            connect(menu,&QMenu::aboutToShow,this,[this,a,cmd]{
                a->setVisible(mode==1);
                if(mode==1)configureMotionOption(a,cmd);
            });
            connect(a,&QAction::triggered,this,[this,cmd]{runMotionCommand(cmd);});
        }
    }
    void installWriteModeMenu(QMenu *menu){
        for(int i=MotionBindings::SetTransformMode;i<=MotionBindings::SetOffsetMode;++i){
            auto cmd=MotionBindings::Command(i);
            auto a=menu->addAction(motionBindings.caption(cmd));
            connect(menu,&QMenu::aboutToShow,this,[this,a,cmd]{configureMotionOption(a,cmd);});
            connect(a,&QAction::triggered,this,[this,cmd]{runMotionCommand(cmd);});
        }
    }
    MotionRange floatingRange()const{return timeDrag.active?timeDrag.preview:motionDefaults.selection;}
    void cancelFloatingPreview(){cancelTimeDrag();}
    bool floatingKey(QKeyEvent *k,bool overrideOnly){
        if(timeDrag.active || !Floating::active() || locked || (k->modifiers()&~Qt::KeypadModifier))return false;
        int key=k->key();
        if(key!=Qt::Key_Escape && key!=Qt::Key_Enter && key!=Qt::Key_Return)return false;
        if(!overrideOnly && !k->isAutoRepeat())Floating::finish(*history,key==Qt::Key_Escape);
        return true;
    }
    bool addDeleteEdges=true,attachMotionMarks=true;
    void retimeRanges(MotionRange &from,MotionRange &to,int &shift,int *bounds)const{
        from=timeDrag.original;to=timeDrag.preview;shift=timeDrag.shift;
        for(int i=0;i<4;++i)bounds[i]=qBound(first,timeDrag.frames[i],last);
        bounds[4]=first;bounds[5]=last;
    }
    void timePreview(bool valid,const MarkList *marks){
        timeDrag.valid=valid;timeDrag.marks=marks?*marks:MarkList();
        if(curve==&graph.display)graph.sync();
        setCursor(valid?Qt::SizeAllCursor:Qt::ForbiddenCursor);update();
    }
    void acceptRetime(){
        auto next=timeDrag.preview;timeDrag.retiming=false;
        commitTimeSelection(next,tr("Retime Time Selection"),-1,Floating::active(),timeDrag.shift);
    }
    void toggleMotionAttachment(){emit editing();attachSelection();}
private:
