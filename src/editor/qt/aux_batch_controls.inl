    void editAuxBatch(QString op,const QMap<QString,int> &ticks,bool mute){
        using namespace SessionFile;
        // Drags and bumps pass their retail scope name (Drag ... Operation,
        // Bump Clip ... 1 Frame); take it before any early return.
        const QString given=timeline?std::exchange(timeline->auxUndoLabel,QString()):QString();
        if(movie || openRequested || !s.trackHost.filmId || timeline->clipIds.isEmpty())return;
        QVector<AuxBatchItem> items;
        const auto ids=timeline->clipIds;
        // Undo scopes of RemoveSelectedClips 0x181380 ("Remove Clips") and
        // OnMuteSelectedClips ("Mute Clips" / "Unmute Clips").
        const auto label=!given.isEmpty() && (op=="move" || op=="slip")?given:
            op=="move"?tr("Move Selected Clips"):op=="slip"?tr("Slip Selected Clips"):op=="delete"?tr("Remove Clips"):
            mute?tr("Mute Clips"):tr("Unmute Clips");
        QString focus;
        for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it){
            if(it->kind==1)continue;
            for(const auto &c:it->elements)if(timeline->hasClip(c.id)){
                items.append(AuxBatchItem{c,it->groupKey,s.timelineGroups.value(it->groupKey).parent,it->kind});
                if(c.id==ids.last())focus=c.trackId;
            }
        }
        // MuteSelectedClips_182d20 covers every selected clip type: a mixed
        // selection's film/sound part is muted by the timeline first, so a
        // mute may name only the aux part of the selection.
        if(op=="mute" && focus.isEmpty() && !items.isEmpty() && items.size()<ids.size())focus=items.last().clip.trackId;
        if((op=="mute"?items.isEmpty() || items.size()>ids.size():items.size()!=ids.size()) || focus.isEmpty()){
            QMessageBox::warning(this,label,tr("The selected clips have changed or appear on multiple tracks. Select them again."));
            return;
        }
        pause();
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;
            step.label=label;
            step.from.frame=s.frame;
            step.from.trackFocus=step.to.trackFocus=focus;
            step.from.selectedClips=ids;step.from.selection=ids.last();
            if(op!="delete"){step.to.selectedClips=ids;step.to.selection=ids.last();}
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;
            QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                auto after=rewriteAuxBatch(before,items,op,ticks,mute);
                if(before!=after)error=finishTrackStructure(step,before,after,copies,s.frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
