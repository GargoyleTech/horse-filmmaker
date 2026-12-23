    // CQMotionEditor starts with autofalloff enabled (motion_editor_c4.cpp,
    // 0x117e40). This is a view action, not a DmeTimeSelection attribute.
    bool autoFalloffToBookmarks=true;

    MotionRange motionSelectionAtHead()const{
        auto r=motionDefaults.selection;
        if(mode!=1 || !autoFalloffToBookmarks || !r.relative || timeDrag.active ||
           (motionInfinite(r.ticks[1]) && motionInfinite(r.ticks[2])))return r;

        // A seek may cross a cut before the next image has been evaluated.
        // Resolve the destination's active set rather than using s.shotId.
        const MarkTrack *track=nullptr;
        for(const auto &clip:s.clips)if(!clip.lane && clip.begin<=s.frame && s.frame<clip.end){
            auto it=markTracks.constFind(clip.id);
            if(it!=markTracks.constEnd())track=&it.value();
            break;
        }
        if(!track || track->marks().isEmpty())return r;

        // AutoFalloffToBookmarks in clipeditortimelinepage.cpp uses strict
        // neighbors in shot time. A bookmark at the head is not a bound.
        const auto &host=track->host;
        qint64 head=motionTick(s.frame);
        if(head<=-INT_MAX || head>=INT_MAX)return r;
        int local=host.convert(host,int(head),false);
        int before=-INT_MAX,after=INT_MAX;
        for(const auto &mark:track->marks()){
            if(mark.tick<local && mark.tick>before)before=mark.tick;
            if(mark.tick>local && mark.tick<after)after=mark.tick;
        }
        // Keep infinite sides intact. A missing neighbor on a finite side
        // means one second in movie time, even on a stretched shot.
        if(!motionInfinite(r.ticks[1])){
            qint64 d=before==-INT_MAX?-10000:qint64(host.convert(host,before,true))-head;
            r.ticks[0]=int(qBound(qint64(-INT_MAX+1),d,qint64(0)));
            r.ticks[1]=0;
        }
        if(!motionInfinite(r.ticks[2])){
            qint64 d=after==INT_MAX?10000:qint64(host.convert(host,after,true))-head;
            r.ticks[2]=0;
            r.ticks[3]=int(qBound(qint64(0),d,qint64(INT_MAX-1)));
        }
        return r;
    }
    MotionRange scrubMotionSelection()const{
        if(runningSelection.phase>=RunningSelection::FadeIn)return runningSelection.preview;
        return scrubbing?motionSelectionAtHead():motionDefaults.selection;
    }
    void finishAutoFalloff(){
        // The engine may still report the preceding shot during a seek.
        // Finish its edits before the new shot receives the time change.
        if(Floating::active() && (s.frame<first || s.frame>last)){
            Floating::finish(*history);return;
        }
        commitTimeSelection(motionSelectionAtHead(),tr("Change Time Selection"));
    }
public:
    void autoFalloffOnSeek(){
        // Scrub previews resolve the current bounds when drawn. Record
        // the entire gesture once on release. Playback does not seek.
        if(mode==1 && !scrubbing && !timeDrag.active)finishAutoFalloff();
    }
private:
    QElapsedTimer motionWheelClock;
    int motionWheelRemainder=0;

    bool motionWheel(QWheelEvent *e){
        const bool shift=e->modifiers()&Qt::ShiftModifier;
        const auto phase=e->phase();
        const bool blocked=timeDrag.active || scrubbing || panning || dragMark>=0;
        // Unphased mouse wheels have no gesture boundaries. Expire a
        // partial step after a pause so it cannot carry into a later scroll.
        if(mode!=1 || blocked || !shift || phase==Qt::ScrollBegin ||
           phase==Qt::ScrollMomentum ||
           (phase==Qt::NoScrollPhase && motionWheelClock.isValid() && motionWheelClock.hasExpired(400)))
            motionWheelRemainder=0;
        if(mode!=1)return false;
        e->accept();
        if(blocked)return true;

        // Match Graph Editor sensitivity: 40 pixels or 120 angle units per notch.
        // Some platforms report an Alt wheel as horizontal.
        const bool alt=e->modifiers()&Qt::AltModifier;
        const int angle=e->angleDelta().y()?e->angleDelta().y():alt?e->angleDelta().x():0;
        const qint64 delta=angle?angle:3*qint64(e->pixelDelta().y());
        if(!shift){
            if(!delta)return true;
            zoomGraphTime(std::pow(1.001,-double(delta)),true);
            update();return true;
        }
        if(phase==Qt::ScrollMomentum)return true;
        const qint64 pending=motionWheelRemainder+delta;
        const int steps=int(pending/120);
        motionWheelRemainder=phase==Qt::ScrollEnd?0:int(pending%120);
        if(delta)motionWheelClock.start();
        // CQMotionEditor (0x117020) and OffsetTimeSelection (0x118a10).
        // Expand from the longer ramp and contract from the shorter one.
        if(!steps)return true;
        auto r=motionDefaults.selection;
        qint64 a=qint64(r.ticks[1])-r.ticks[0],b=qint64(r.ticks[3])-r.ticks[2];
        qint64 duration=qMax<qint64>(0,(steps>0?qMax(a,b):qMin(a,b))+motionTick(steps));
        qint64 origin=r.relative?motionTick(s.frame):0;
        for(int i:{0,3}){
            if(motionInfinite(r.ticks[i]))continue;
            int hold=r.ticks[i?2:1];
            qint64 t=origin+hold+(i?duration:-duration);
            // Snap only the edited edge, retaining subframe hold ticks.
            qint64 snapped=snapMotionTime(t)-origin;
            qint64 result=i?qMax<qint64>(snapped,hold):qMin<qint64>(snapped,hold);
            if(result<=-INT_MAX || result>=INT_MAX)return true;
            r.ticks[i]=int(result);
        }
        // 0x117020 passes Alt to CSetTimeSelectionOperation (0x263c60),
        // which retimes the samples and names the entry "Retime Time
        // Selection". Reuse the Alt-drag preview and commit path.
        if(alt){
            if(r==motionDefaults.selection)return true;
            emit editing();
            timeDrag=MotionDrag();
            timeDrag.original=timeDrag.preview=motionDefaults.selection;
            motionFrames(timeDrag.frames,timeDrag.original);
            timeDrag.active=true;
            showTimePreview(r,0,true);
            // A failed sample preview has already reported its reason.
            if(timeDrag.active && timeDrag.retiming && timeDrag.valid)commitTimeDrag(Qt::NoModifier);
            else cancelTimeDrag();
            return true;
        }
        commitTimeSelection(r,tr("Modify Time Selection"));
        return true;
    }

