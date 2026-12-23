    void groupSelectedClips(){
        if(movie || openRequested || take || inGame || scriptRunning || !s.trackHost.filmId || timeline->mode)return;
        const auto ids=timeline->clipIds;
        if(ids.isEmpty())return;
        QString parent;
        for(const auto &id:ids){
            int index=timeline->clipIndexOf(id);
            const Clip *clip=index>=0?&s.clips.at(index):timeline->auxById(id);
            if(!clip || !clip->lane){statusBar()->showMessage(tr("Select sound, channel or effect clips to group."),4500);return;}
            auto key=s.tracks.value(clip->lane).groupKey;
            auto owner=timeline->groupInfo(key).parent;
            if(owner.isEmpty())owner=clipGuid(s.trackHost.filmId);
            if(!parent.isEmpty() && owner!=parent){statusBar()->showMessage(tr("Group clips within one movie or shot."),4500);return;}
            parent=owner;
        }
        pause();
        bool ok=false;
        auto label=tr("Create Group");
        auto name=QInputDialog::getText(this,label,tr("Group Name:"),QLineEdit::Normal,{},&ok);
        if(!ok || name.trimmed().isEmpty() || ids!=timeline->clipIds || openRequested)return;
        QString error;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        try{
            ClipHistory::Change step;
            step.label=label;step.from.frame=s.frame;
            step.from.selectedClips=step.to.selectedClips=ids;
            step.from.selection=step.to.selection=ids.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                auto after=TrackGroupEdit::groupClips(before,parent,ids,name,step.to.trackFocus,step.from.trackFocus);
                if(after!=before)error=finishTrackStructure(step,before,after,copies,s.frame);
                else statusBar()->showMessage(tr("The selected clips are already on that track."),4000);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    void editTrackStructure(TrackGroupEdit::Op op,QString key,int lane){
        using namespace TrackGroupEdit;
        if(movie || openRequested || !s.trackHost.filmId)return;
        auto group=timeline->groupInfo(key);
        const QString parent=key.isEmpty()?timeline->clipParent():group.parent;
        const auto track=s.tracks.value(lane);
        if(parent.isEmpty() || (lane && track.groupKey!=key))return;
        pause();
        // Prompts follow 0x17c560, 0x17d830, 0x17de90 and 0x17dbb0; the
        // history labels are their undo guard names, not the dialog titles.
        QString label,name,prompt,history;
        switch(op){
        case AddGroup:label=tr("Create Track Group");prompt=tr("Track Group Name:");history=tr("Add Track Group");break;
        case AddChannel:case AddSound:case AddFX:label=tr("Create Track");prompt=tr("Track Name:");history=tr("Insert Track");break;
        case RenameGroup:label=tr("Rename Track Group");prompt=tr("Track Group Name:");name=group.name;break;
        case RenameTrack:label=tr("Rename Track");prompt=tr("Track Name:");name=track.rawName;break;
        case DeleteTrack:label=tr("Delete Track");break;
        case DeleteGroup:label=tr("Delete Track Group");history=tr("Remove Track Group");break;// 0x17c7b0 guard
        case GroupUp:case GroupDown:label=tr("Move Track Group");break;
        case MoveUp:case MoveDown:label=tr("Move Track");break;
        }
        if(history.isEmpty())history=label;
        if(op==AddGroup){
            // GenerateUniqueName("Track Group ") over the clip's groups:
            // the bare prefix counts as 1, a suffix as its atoi value, and
            // no match keeps the bare prefix. x64 trims names, so the
            // trimmed prefix is treated as the exact match. StringAfterPrefix
            // compares case-insensitively.
            QStringList used;
            for(const auto &g:s.timelineGroups)if(g.parent==parent)used.append(g.name);
            for(const auto &t:s.tracks)if(t.added && parent==clipGuid(s.trackHost.filmId))used.append(t.group);
            const QString prefix=QStringLiteral("Track Group ");
            qint64 next=0;
            for(const auto &n:used){
                qint64 index=-1;
                if(!n.compare(prefix,Qt::CaseInsensitive) || !n.compare(prefix.trimmed(),Qt::CaseInsensitive))index=1;
                else if(n.startsWith(prefix,Qt::CaseInsensitive))index=std::strtoll(n.mid(prefix.size()).toLatin1().constData(),nullptr,10);
                if(index>=next && index<std::numeric_limits<int>::max())next=index+1;
            }
            name=next>0?prefix+QString::number(next):prefix.trimmed();
        }else if(addsTrack(op)){
            // Retail uses the shared "track" prefix (matched case-insensitively,
            // as StringAfterPrefix does) and advances past the highest suffix in the group.
            const QString prefix=QStringLiteral("track");
            qint64 next=0;
            for(const auto &t:s.tracks){
                if(t.groupKey!=key || !t.rawName.startsWith(prefix,Qt::CaseInsensitive))continue;
                const QByteArray suffix=t.rawName.mid(prefix.size()).toLatin1();
                const qint64 index=suffix.isEmpty()?1:std::strtoll(suffix.constData(),nullptr,10);
                if(index>=next && index<std::numeric_limits<int>::max())next=index+1;
            }
            name=prefix;
            if(next)name+=QString::number(next);
        }
        if(!prompt.isEmpty()){
            bool ok=false;
            name=QInputDialog::getText(this,label,prompt,QLineEdit::Normal,name,&ok).trimmed();
            if(!ok || name.isEmpty())return;
        }
        if(op==DeleteTrack || op==DeleteGroup){
            const auto message=op==DeleteTrack?tr("Remove track %1 and its clips from this group?").arg(track.name):
                tr("Remove group %1 and all its tracks?").arg(group.title);
            if(QMessageBox::question(this,label,message,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        }
        QString neighbor;
        if(op==GroupUp || op==GroupDown || op==MoveUp || op==MoveDown){
            QStringList visible;
            if(lane){
                for(const auto &t:s.tracks)if(t.groupKey==key)visible.append(t.id);
            }else for(const auto &r:timeline->laneRows())
                if(r.lane<0 && timeline->groupInfo(r.group).parent==parent)visible.append(r.group);
            const int i=visible.indexOf(lane?track.id:key);
            if(i<0)return;
            neighbor=visible.value(i+((op==GroupUp || op==MoveUp)?-1:1));
            if(neighbor.isEmpty())return;
        }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;
            step.label=history;step.from.frame=s.frame;
            step.from.trackFocus=lane?track.id:key;
            step.to.trackFocus=op==DeleteTrack?key:op==DeleteGroup?QString():step.from.trackFocus;
            step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
            if(op==DeleteTrack || op==DeleteGroup)for(const auto &c:s.clips)
                if(c.lane && (op==DeleteTrack?c.lane==lane:s.tracks.value(c.lane).groupKey==key))
                    step.to.selectedClips.removeAll(c.id);
            if(op==DeleteTrack || op==DeleteGroup)for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it){
                if(op==DeleteTrack?it.key()!=lane:it->groupKey!=key)continue;
                for(const auto &c:it->elements)step.to.selectedClips.removeAll(c.id);
            }
            if(!step.from.selectedClips.isEmpty())step.from.selection=step.from.selectedClips.last();
            if(!step.to.selectedClips.isEmpty())step.to.selection=step.to.selectedClips.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                QString created;
                // The shot may have never had audio. Both changes share a
                // single history checkpoint and the same parent GUID.
                auto source=before;
                if(op==AddSound && key.isEmpty() && timeline->insideClip()){
                    source=TrackGroupEdit::rewrite(before,parent,{}, {},AddGroup,QStringLiteral("Sound"),&key);
                    if(key.isEmpty())throw std::runtime_error("Could not resolve the shot's Sound group.");
                }
                auto after=TrackGroupEdit::rewrite(source,parent,key,track.id,op,name,&created,neighbor);
                if(!created.isEmpty())step.to.trackFocus=created;
                if(after!=before)error=finishTrackStructure(step,before,after,copies,s.frame);
                else if(op==AddGroup)statusBar()->showMessage(tr("This track group already exists."),3000);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    // Clip Editor header drags. StartTrackGroupDrag 0x16a7e0 and
    // StartTrackDrag 0x16a880 open the "Drag Track Group Operation" and
    // "Drag Track Operation" undo scopes. Lane 0 moves the group itself.
    void dragTrackStructure(QString key,int lane,QString anchor,bool after){
        if(movie || openRequested || take || inGame || scriptRunning || !s.trackHost.filmId ||
           timeline->mode || key.isEmpty() || anchor.isEmpty())return;
        const QString parent=timeline->groupInfo(key).parent;
        const auto track=s.tracks.value(lane);
        if(parent.isEmpty() || (lane && (track.groupKey!=key || track.id.isEmpty())))return;
        pause();
        const QString label=lane?tr("Drag Track Operation"):tr("Drag Track Group Operation");
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;
            step.label=label;step.from.frame=s.frame;
            step.from.trackFocus=step.to.trackFocus=lane?track.id:key;
            step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
            if(!step.from.selectedClips.isEmpty())step.from.selection=step.to.selection=step.from.selectedClips.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                auto edited=TrackGroupEdit::reorderRow(before,parent,key,lane?track.id:QString(),anchor,after);
                if(edited!=before)error=finishTrackStructure(step,before,edited,copies,s.frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
