    // C3DMoveTransformTool::RunningTimeSelectionThink (tools3d/.../paint.cpp).
    // The first RELEASE fixes the outer edge. While playing, only paint a
    // preview so aborting cannot dirty the session or create undo steps.
    struct RunningSelection {
        enum Phase { Idle, Armed, FadeIn, Hold, FadeOut } phase=Idle;
        int frame[4]={};
        MotionRange preview;
    } runningSelection;

public:
    bool selectingDuringPlayback()const{return runningSelection.phase!=RunningSelection::Idle;}
    void cancelRunningSelection(){
        if(!selectingDuringPlayback())return;
        runningSelection=RunningSelection();update();
    }
    void advanceRunningSelection(bool turn){
        auto &r=runningSelection;
        if(!selectingDuringPlayback())return;
        if(mode!=1 || turn || timeDrag.active || scrubbing){cancelRunningSelection();return;}
        if(r.phase==RunningSelection::Armed)return;
        // Each phase pins one more edge. Mirror the preview on a reverse
        // ping-pong leg, and abort on a loop or direction change.
        int firstMoving=r.phase==RunningSelection::FadeIn?1:r.phase==RunningSelection::Hold?2:3;
        for(int i=firstMoving;i<4;++i)r.frame[i]=s.frame;
        r.preview=motionDefaults.selection;
        r.preview.relative=false;
        for(int i=0;i<4;++i){
            int frame=r.frame[r.frame[0]>r.frame[3]?3-i:i];
            if(!setMotionFrame(r.preview,i,frame)){cancelRunningSelection();return;}
        }
        update();
    }
    void stopRunningSelection(){
        if(!selectingDuringPlayback())return;
        advanceRunningSelection(false);
        auto r=runningSelection;
        cancelRunningSelection();
        if(r.phase!=RunningSelection::FadeOut)return;
        int head=int((qint64(r.frame[1])+r.frame[2])/2);
        if(motionDefaults.selection.relative){
            r.preview.relative=true;
            for(auto &tick:r.preview.ticks){
                auto offset=tick-motionTick(head);
                if(offset<=-INT_MAX || offset>=INT_MAX)return;
                tick=int(offset);
            }
        }
        commitTimeSelection(r.preview,tr("Modify Time Selection"),head);
    }
    void runningSelectionKey(bool down){
        auto &r=runningSelection;
        switch(r.phase){
        case RunningSelection::Idle:
            if(down && mode==1 && !timeDrag.active && !scrubbing && !panning && dragMark<0)
                r.phase=RunningSelection::Armed;
            return;
        case RunningSelection::Armed:
            if(down)return;
            r.frame[0]=s.frame;r.phase=RunningSelection::FadeIn;
            advanceRunningSelection(false);return;
        case RunningSelection::FadeIn:
            advanceRunningSelection(false);
            if(down && selectingDuringPlayback())r.phase=RunningSelection::Hold;
            return;
        case RunningSelection::Hold:
            advanceRunningSelection(false);
            if(!down && selectingDuringPlayback())r.phase=RunningSelection::FadeOut;
            return;
        case RunningSelection::FadeOut:
            if(down){emit editing();stopRunningSelection();}
            return;
        }
    }
private:
