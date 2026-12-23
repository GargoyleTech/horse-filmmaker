    Session::TimelineGroup groupInfo(const QString &key)const{
        auto found=s.timelineGroups.constFind(key);
        if(found!=s.timelineGroups.cend())return *found;
        // A newly created Sound or Narration group can precede its first DMX save.
        for(const auto &t:s.tracks)if(t.groupKey==key)
            return {clipGuid(s.trackHost.filmId),t.group,t.group,t.binding.groupHandle,0};
        return {};
    }
    void revealTrackElement(const QString &key){
        if(key.isEmpty() || mode)return;
        for(int lane:s.tracks.keys())if(s.tracks[lane].id==key){revealLane(lane);return;}
        updateClipScroll();
        for(const auto &r:laneRows())if(r.lane<0 && r.group==key){
            if(r.top<trackTop())clipScroll->setValue(clipScroll->value()+r.top-trackTop());
            else if(r.top+r.h>clipBottom())clipScroll->setValue(clipScroll->value()+r.top+r.h-clipBottom());
            break;
        }
    }
    QAction *trackCommand(QMenu &menu,QString title,TrackGroupEdit::Op op){
        auto action=menu.addAction(title);action->setProperty("trackOperation",int(op));return action;
    }
    bool dispatchTrackAction(QAction *choice,QString group,int lane){
        const auto v=choice->property("trackOperation");
        if(!v.isValid())return false;
        if(editTrackStructure)editTrackStructure(TrackGroupEdit::Op(v.toInt()),group,lane);
        return true;
    }
    void addSoundTrackAction(QMenu &menu,const QString &){
        // CreateActions 0x175e70 labels: Channel, Effects, Sound.
        auto sub=menu.addMenu(tr("Add Track"));
        trackCommand(*sub,tr("Channel"),TrackGroupEdit::AddChannel)->setObjectName("InsertChannelTrackIntoTrackGroup");
        trackCommand(*sub,tr("Effects"),TrackGroupEdit::AddFX)->setObjectName("InsertEffectsTrackIntoTrackGroup");
        trackCommand(*sub,tr("Sound"),TrackGroupEdit::AddSound)->setObjectName("InsertSoundTrackIntoTrackGroup");
    }
    void inspectTrackAction(QMenu &menu,int handle,QString name){
        auto a=menu.addAction(tr("Show in Element Viewer"),this,[this,handle,name]{
            if(inspectTrackElement)inspectTrackElement(handle,name);
        });
        a->setEnabled(handle!=-1);
        a->setObjectName("ShowInElementViewer");
    }
    // Film track commands that live on Editor: "renameMovie", "addFilm",
    // "editShotList", "exportShotList" and "sequence" (mute the shots' sounds
    // and copy them to a sequence track). Wired by Editor.
    std::function<void(QByteArray)> filmTrackCommand;
    // Add Film Clip (0x12c) and Add Overlay Clip (0x128), shared by the film
    // track and film track group menus. Add Overlay Clip inserts new overlay
    // clips at the head, as the timestrip Add Track Group menu does.
    void addFilmClipActions(QMenu &menu){
        auto film=menu.addAction(tr("Add Film Clip"));film->setObjectName("AddFilmclip");
        film->setEnabled(s.count>0 && bool(filmTrackCommand));
        connect(film,&QAction::triggered,this,[this]{
            QTimer::singleShot(0,this,[this]{if(filmTrackCommand && !mode)filmTrackCommand("addFilm");});
        });
        // ImportOverlays (0x128) imports overlay clips at the head, as the gear menu does.
        auto overlay=menu.addAction(tr("Add Overlay Clip"));overlay->setObjectName("ImportOverlays");
        overlay->setEnabled(s.count>0 && bool(filmTrackCommand));
        connect(overlay,&QAction::triggered,this,[this]{
            QTimer::singleShot(0,this,[this]{if(filmTrackCommand && !mode)filmTrackCommand("addOverlay");});
        });
    }
    // PopulateTrackMenu 0x1733a0, IsFilmTrack branch: title, then Show in
    // Element Viewer on the active movie's film track (CDmeFilmClip::GetFilmTrack).
    int filmTrackHandle(QString &name)const{
        FieldData info={};
        if(!s.film || !s.trackHost.filmId ||
           !QtScriptValue(s.film,-1,s.trackHost.filmId,"$filmTrack",-1,info) || !info.id || info.handle==-1)return -1;
        const int handle=info.handle;
        FieldData label={};
        name=QtScriptValue(s.film,handle,nullptr,"name",-1,label) && label.type==5 && label.value?
            QString::fromUtf8(static_cast<const char*>(label.value)):tr("Film");
        return handle;
    }
    void filmTrackActions(QMenu &menu){
        menu.addAction(tr("Film Track"))->setEnabled(false);menu.addSeparator();
        QString filmTrackName;
        const int filmTrack=filmTrackHandle(filmTrackName);
        inspectTrackAction(menu,filmTrack,filmTrackName);menu.addSeparator();
        auto command=[&](const QString &label,const char *id,const char *op,bool enabled=true){
            auto a=menu.addAction(label);a->setObjectName(QString::fromLatin1(id));
            a->setEnabled(enabled && bool(filmTrackCommand));
            connect(a,&QAction::triggered,this,[this,op=QByteArray(op)]{
                QTimer::singleShot(0,this,[this,op]{if(filmTrackCommand && !mode)filmTrackCommand(op);});
            });
            return a;
        };
        command(tr("Rename Active Movie"),"RenameCurrentMovie","renameMovie",s.trackHost.filmId!=nullptr);
        menu.addSeparator();
        clipSelectionMenu(menu,0);
        addFilmClipActions(menu);
        menu.addSeparator();
        const bool muted=isLaneMuted(0);
        auto mute=menu.addAction(muted?tr("Unmute Track"):tr("Mute Track"),this,[this]{toggleTrack(0,true);});
        mute->setObjectName(muted?"UnmuteTrack":"MuteTrack");
        mute->setEnabled(std::any_of(s.clips.cbegin(),s.clips.cend(),[](const Clip &c){return !c.lane;}));
        menu.addSeparator();
        command(tr("Edit Shot List..."),"EditShotList","editShotList");
        command(tr("Export Shot List..."),"ExportShotlist","exportShotList");
        menu.addSeparator();
        auto utilities=menu.addMenu(tr("Utilities"));
        const bool shots=std::any_of(s.clips.cbegin(),s.clips.cend(),[](const Clip &c){return !c.lane;});
        auto sequence=utilities->addAction(tr("Mute Sounds and Copy to Sequence"));
        sequence->setObjectName("MuteSoundsFromSequenceAndCopyToSequence");
        sequence->setEnabled(shots && bool(filmTrackCommand));
        connect(sequence,&QAction::triggered,this,[this]{
            QTimer::singleShot(0,this,[this]{if(filmTrackCommand && !mode)filmTrackCommand("sequence");});
        });
        utilities->addSeparator();
        auto compact=utilities->addAction(tr("Compact Track"));compact->setObjectName("CompactTrack");
        compact->setEnabled(!s.pictureGroupId.isEmpty() && bool(groupUtility));
        compact->setStatusTip(tr("Pack shots together from the first shot. Other tracks stay in place."));
        connect(compact,&QAction::triggered,this,[this,id=s.pictureGroupId]{
            QTimer::singleShot(0,this,[this,id]{if(groupUtility)groupUtility(id,"compact");});
        });
        // x64 extras after the retail items.
        if(!s.pictureGroupId.isEmpty()){
            menu.addSeparator();
            partAction(menu,ClipBindings::ExportTrack);
            partAction(menu,ClipBindings::ExportSequence);
        }
    }
    // PopulateTrackMenu 0x1733a0, non-film branch: title, Show in Element
    // Viewer, then Delete (DeleteTrack) and Rename (RenameTrack).
    void trackHeaderActions(QMenu &menu,int lane){
        const auto &t=s.tracks[lane];
        menu.addAction(t.kind==0?tr("Channel Track"):t.kind==2?tr("Effects Track"):tr("Sound Track"))->setEnabled(false);menu.addSeparator();
        inspectTrackAction(menu,t.binding.trackHandle,t.name);menu.addSeparator();
        trackCommand(menu,tr("Delete"),TrackGroupEdit::DeleteTrack)->setObjectName("DeleteTrack");
        trackCommand(menu,tr("Rename"),TrackGroupEdit::RenameTrack)->setObjectName("RenameTrack");
        menu.addSeparator();
    }
    // x64 track items, placed after the retail ones.
    void trackExtraActions(QMenu &menu,int lane){
        const auto &t=s.tracks[lane];
        bool up=false,down=false;
        for(int i:s.tracks.keys())if(s.tracks[i].groupKey==t.groupKey){up|=i<lane;down|=i>lane;}
        trackCommand(menu,tr("Move Track Up"),TrackGroupEdit::MoveUp)->setEnabled(up);
        trackCommand(menu,tr("Move Track Down"),TrackGroupEdit::MoveDown)->setEnabled(down);
        partAction(menu,ClipBindings::ExportTrack,t.id);
    }
    // Empty space below the tracks: CQTimelineClipView::AddContextMenuActions
    // 0x168b10 shows "Timeline", Add Track Group and Show/Hide Track Groups.
    void timelineAreaMenu(QPoint pos){
        emit editing();
        QMenu menu(this);
        menu.addAction(tr("Timeline"))->setEnabled(false);menu.addSeparator();
        trackCommand(menu,tr("Add Track Group..."),TrackGroupEdit::AddGroup);
        if(visibilityAction)menu.addAction(visibilityAction);
        auto choice=menu.exec(pos);
        if(!choice)return;
        menu.setParent(nullptr);
        dispatchTrackAction(choice,{},0);
    }
    void groupMenu(QString key,QPoint pos){
        emit editing();
        const bool picture=key.isNull();
        const auto info=groupInfo(key);
        QMenu menu(this);
        menu.addAction(picture?tr("Film Track Group"):tr("Track Group"))->setEnabled(false);
        menu.addSeparator();
        // PopulateTrackGroupMenu 0x172fa0 order: Show in Element Viewer,
        // Delete/Rename (sound groups), Show/Hide Track Groups..., Add Film/
        // Overlay Clip or Add Track, Cleanup, Utilities. x64 items follow.
        inspectTrackAction(menu,picture?s.pictureHandle:info.handle,picture?tr("Picture"):info.title);
        menu.addSeparator();
        if(!picture){
            trackCommand(menu,tr("Delete"),TrackGroupEdit::DeleteGroup)->setObjectName("RemoveTrackGroup");
            trackCommand(menu,tr("Rename"),TrackGroupEdit::RenameGroup)->setObjectName("RenameTrackGroup");
        }
        menu.addSeparator();
        if(visibilityAction){menu.addAction(visibilityAction);menu.addSeparator();}
        QAction *clean=nullptr,*overlay=nullptr,*detach=nullptr;
        if(picture)addFilmClipActions(menu);
        else addSoundTrackAction(menu,key);
        menu.addSeparator();
        auto cleanup=menu.addMenu(tr("Cleanup"));
        auto groupId=picture?s.pictureGroupId:key;
        cleanup->addAction(tr("Trim Handles"),this,[this,groupId]{
            if(trimTarget)trimTarget(groupId,true);
        })->setEnabled(!groupId.isEmpty());
        cleanup->addSeparator();
        // Retail lists Remove Muted Sounds for the film group too; it has no sounds there.
        clean=cleanup->addAction(tr("Remove Muted Sounds"));
        clean->setObjectName("RemoveMutedSounds");
        clean->setEnabled(!picture && (std::any_of(s.tracks.cbegin(),s.tracks.cend(),[&](const auto &lane){
            return lane.groupKey==key && lane.kind==1 && lane.binding.muted;
        }) || std::any_of(s.clips.cbegin(),s.clips.cend(),[&](const Clip &c){
            return c.lane && c.state.muted && s.tracks.value(c.lane).groupKey==key;
        })));
        auto reduce=cleanup->addAction(tr("Remove Redundant Keys in Logs"),this,[this,groupId]{
            if(reduceTarget)reduceTarget(groupId);
        });
        reduce->setObjectName("RemoveRedundantKeysInLogs");
        reduce->setEnabled(!picture && std::any_of(s.tracks.cbegin(),s.tracks.cend(),[&](const auto &lane){
            return lane.groupKey==groupId && lane.kind==0;
        }));
        menu.addSeparator();
        auto utilities=menu.addMenu(tr("Utilities"));
        auto sequence=utilities->addAction(tr("Mute Sounds and Copy to Sequence"));
        sequence->setEnabled(!picture && std::any_of(s.tracks.cbegin(),s.tracks.cend(),[&](const auto &lane){
            return lane.groupKey==groupId && lane.kind==1;
        }));
        sequence->setObjectName("MuteSoundsFromTrackGroupAndCopyToSequence");
        utilities->addSeparator();
        auto compact=utilities->addAction(tr("Compact Track"));
        compact->setObjectName("CompactTrack");
        compact->setEnabled(picture && !groupId.isEmpty());
        compact->setStatusTip(tr("Pack shots together from the first shot. Other tracks stay in place."));
        // x64 extras after the retail items.
        if(sequence->isEnabled() && !groupId.isEmpty()){
            utilities->addSeparator();
            utilities->addAction(tr("Export Sounds to Final Cut Pro XML..."),this,[this,groupId]{
                if(soundXML)soundXML({groupId});
            });
        }
        menu.addSeparator();
        if(!picture){
            bool up=false,down=false,past=false;
            for(const auto &row:laneRows())if(row.lane<0 && groupInfo(row.group).parent==info.parent){
                if(row.group==key)past=true;
                else if(past)down=true;else up=true;
            }
            trackCommand(menu,tr("Move Group Up"),TrackGroupEdit::GroupUp)->setEnabled(up);
            trackCommand(menu,tr("Move Group Down"),TrackGroupEdit::GroupDown)->setEnabled(down);
        }
        trackCommand(menu,tr("Add Track Group..."),TrackGroupEdit::AddGroup);
        if(picture && s.trackHost.filmId){
            overlay=menu.addAction(tr("Movie Material Overlay..."));
            detach=menu.addAction(tr("Remove Movie Overlay"));
            detach->setEnabled(s.attachedOverlays.contains(clipGuid(s.trackHost.filmId)));
        }
        partAction(menu,ClipBindings::ExportGroup,picture?s.pictureGroupId:key);
        if(picture){
            partAction(menu,ClipBindings::ExportTrack);
            partAction(menu,ClipBindings::ExportSequence);
        }
        auto choice=menu.exec(pos);
        if(!choice)return;
        menu.setParent(nullptr);
        if(choice==sequence || choice==compact){
            if(groupUtility)groupUtility(groupId,choice==compact?"compact":"sequence");
            return;
        }
        if(choice==overlay || choice==detach){
            if(overlayProperties)overlayProperties(clipGuid(s.trackHost.filmId),true,choice==detach);
            return;
        }
        if(choice==clean){if(cleanupSoundGroup)cleanupSoundGroup(key);return;}
        dispatchTrackAction(choice,key,0);
    }
