    // Use the same command handlers as the timeline's remappable shortcuts.
    // Opening Edit must never alter key selection or prepare a motion edit.
    bool graphMenuCommand(QWidget *focus,int command,bool execute){
        if(!focus || !timeline || command<0 || command>3 || movie || openRequested)return false;
        const bool onStrip=focus==timeline || timeline->isAncestorOf(focus);
        const bool onTree=timeline->mode==2 && graphOutliner &&
            (focus==graphOutliner || graphOutliner->isAncestorOf(focus));
        if((!onStrip && !onTree) || timeline->dragMark>=0)return false;

        // As with Delete on the keyboard, selected bookmarks take priority
        // even when no editable curve is visible.
        if(command<3 && (command==2?!Transfer::buffer.bookmarks.isEmpty():timeline->selectedIndex()>=0))
            return timeline->bookmarkClipboard(command,execute);
        const bool mark=command==3 && timeline->selectedIndex()>=0;
        if(timeline->mode==2){
            using G=GraphBindings;
            if(timeline->box || timeline->drag || timeline->graphToolActive() || timeline->panning)return false;
            if(!mark){
                if(!timeline->curve)return false;
                if(command==2){
                    if(!timeline->graphPasteable())
                        return false;
                }else if(command==3 && !timeline->hasGraphSelection())return false;
            }
            static constexpr G::Command commands[]={G::Cut,G::Copy,G::Paste,G::DeleteSelectedKeys};
            if(execute)timeline->runGraphCommand(commands[command]);
            return true;
        }
        if(timeline->mode==1){
            using M=MotionBindings;
            if(timeline->timeDrag.active)return false;
            if(!mark){
                int bounds[6];
                if(!timeline->motionSelection(bounds) || motionTargets().isEmpty())return false;
                if(command==2 && motionCopy.isEmpty())return false;
            }
            static constexpr M::Command commands[]={M::CutSamples,M::CopySamples,M::PasteSamples,M::DeleteSamples};
            if(execute)timeline->runMotionCommand(commands[command]);
            return true;
        }
        return false;
    }
