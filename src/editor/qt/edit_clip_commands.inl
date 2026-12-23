    // Retail Edit targets the focused panel. The browser shares the timeline's
    // selection but Delete there leaves a gap, while timeline Delete ripples.
    bool clipMenuCommand(QWidget *focus,int command,bool execute){
        if(!focus || !timeline || timeline->mode || command<0 || command>3 ||
           movie || openRequested || take || inGame || scriptRunning)return false;
        const bool cards=browserContainer && browser &&
            (focus==browserContainer || browserContainer->isAncestorOf(focus));
        if(!cards && focus!=timeline && !timeline->isAncestorOf(focus))return false;
        if(!cards && command<3 && (command==2?!Transfer::buffer.bookmarks.isEmpty():timeline->selectedIndex()>=0))
            return timeline->bookmarkClipboard(command,execute);
        const int mark=timeline->selectedIndex();
        if(!cards && mark>=0 && command!=2){
            if(command!=3)return false;
            if(execute)timeline->removeMark(mark);
            return true;
        }

        const auto &ids=timeline->clipIds;
        int index=timeline->clipSelection();
        if(cards && index>=0 && s.clips[index].lane)index=-1;
        const Clip *aux=!cards && index<0 && !ids.isEmpty()?timeline->auxById(ids.last()):nullptr;
        const int lane=index>=0?s.clips[index].lane:aux?aux->lane:0;
        if(command==2){
            const auto &source=Transfer::buffer;
            if(!source.auxiliary.isEmpty()){
                if(cards || !s.trackHost.filmId || !timeline->clipboardAux)return false;
                // Opening Edit moves the pointer away from the timeline. Use
                // the selected lane or the original tracks, never the menu Y.
                const int dest=aux?lane:-1;
                if(aux && !timeline->canPasteAux(dest))return false;
                const bool mixed=std::any_of(source.auxiliary.cbegin(),source.auxiliary.cend(),
                    [&](const auto &a){return a.kind!=source.auxiliary.first().kind;});
                if(!aux || mixed)for(const auto &a:source.auxiliary){
                    if(std::none_of(s.tracks.cbegin(),s.tracks.cend(),[&](const auto &t){
                        return t.id==a.track && t.kind==a.kind;
                    }))return false;
                }
                if(execute)timeline->clipboardAux("paste",dest,s.frame);
                return true;
            }
            if(aux || !timeline->inClipLane(lane))return false;
            if(source.sets()){
                if(source.data.isEmpty() || lane || (index<0 && (shown!=s.frame || s.shotId==-1)))return false;
            }else if(!canPasteClip(lane))return false;
            if(execute)timeline->editStructure(index,Timestrip::PasteAtHead);
            return true;
        }
        if(ids.isEmpty())return false;
        if(aux){
            if(!s.trackHost.filmId || timeline->selectedAux().size()!=ids.size())return false;
            if(command==3){
                if(execute){
                    QKeyEvent remove(QEvent::KeyPress,Qt::Key_Delete,Qt::NoModifier);
                    timeline->auxShortcut(&remove);
                }
            }else{
                if(!timeline->clipboardAux)return false;
                if(execute)timeline->clipboardAux(command==0?"cut":"copy",lane,s.frame);
            }
            return true;
        }
        if(index<0 || !timeline->inClipLane(lane))return false;
        if(cards && browser->selectedIds().size()!=ids.size())return false;
        // Match the transfer writer's placement and single-clock constraints.
        QList<const Clip*> selected;
        bool otherShot=false;
        for(const auto &c:s.clips){
            if(!timeline->hasClip(c.id)){if(!c.lane)otherShot=true;continue;}
            if(bool(c.lane)!=bool(lane))return false;
            selected.append(&c);
        }
        if(selected.size()!=ids.size() || (!lane && command!=1 && !otherShot))return false;
        if(command==3){
            if(execute){
                // Retail SendKey_a0830 delivers Delete to the browser, whose
                // OnRemoveClip names the undo step "Remove Clips".
                if(cards)browserDeleteClips(browser->selectedIds(),false,false,1,tr("Remove Clips"));
                else{
                    QKeyEvent remove(QEvent::KeyPress,Qt::Key_Delete,Qt::NoModifier);
                    timeline->clipShortcut(&remove);
                }
            }
            return true;
        }
        if(selected.size()>1){
            std::sort(selected.begin(),selected.end(),[](const Clip *a,const Clip *b){
                return a->state.start<b->state.start;
            });
            const auto *first=selected.first();
            qint64 end=first->state.start;
            for(auto c:selected){
                if(c->ref.film!=first->ref.film || c->state.start<end || c->state.duration<=0)return false;
                end=qint64(c->state.start)+c->state.duration;
                if(end-first->state.start>=INT_MAX)return false;
            }
        }
        if(execute)timeline->editStructure(index,command==0?Timestrip::CutClip:Timestrip::CopyClip);
        return true;
    }
