// Right-click menus for shots, sounds and effects or channel clips.
// Retail (AddCommonClipMenuItems 0x174880, PopulateFilmClipMenu 0x174f90 and
// PopulateSoundClipMenu 0x174df0) lists nearly every command at the top level.
// Here the everyday edits stay on top, in the same order for every clip type,
// and the rest is grouped by task. Retail commands keep their object names.
//
// A command can replace the timeline, so it runs after the popup has closed
// and once the stack menu is out of this widget's child list.
    struct ClipMenu {
        QMenu root;
        QStringList ids;
        QHash<QAction*,std::function<void()>> commands;
        ClipMenu(QWidget *owner,QStringList selection):root(owner),ids(std::move(selection)){root.setToolTipsVisible(true);}
        QAction *add(QMenu &menu,const QString &text,std::function<void()> run,bool enabled=true,const char *name=nullptr){
            auto a=menu.addAction(text);
            a->setEnabled(enabled);
            if(name)a->setObjectName(QString::fromLatin1(name));
            commands.insert(a,std::move(run));
            return a;
        }
    };
    void execClipMenu(ClipMenu &menu,QPoint pos){
        auto choice=menu.root.exec(pos);
        if(!choice || menu.ids!=clipIds)return;
        const auto run=menu.commands.value(choice);
        if(!run)return;
        menu.root.setParent(nullptr);
        run();
    }
    static QString clipMenuTitle(QString name,const QString &type,int count){
        if(count>1)return tr("%1 Selected Clips").arg(count);
        name=name.simplified();
        if(name.isEmpty())return type;
        if(name.size()>48)name=name.left(47)+QChar(0x2026);
        return name.replace("&","&&");
    }
    void addClipTitle(ClipMenu &m,const QString &name,const QString &clipType){
        const auto type=clipTypeTitle(clipType);
        auto title=m.root.addAction(clipMenuTitle(name,type,int(m.ids.size())));
        title->setEnabled(false);title->setToolTip(type);
        m.root.addSeparator();
    }
    bool filmSelected()const{
        return std::any_of(s.clips.cbegin(),s.clips.cend(),[this](const Clip &c){return !c.lane && hasClip(c.id);});
    }
    // Copied animation sets take over Paste on a shot (editStructure).
    static bool setsReady(){return Transfer::buffer.sets() && !Transfer::buffer.data.isEmpty();}
    QString filmPasteCaption()const{
        return clipBindings.caption(ClipBindings::Paste,setsReady()?tr("Paste Animation Set(s)"):tr("Paste"));
    }
    void addBlade(ClipMenu &m,QMenu &menu,bool bake){
        m.add(menu,bake?clipBindings.caption(ClipBindings::BladeBake,tr("Blade and Bake Offset")):
                clipBindings.caption(ClipBindings::Blade,tr("Blade at Playhead")),
            [this,ids=m.ids,bake]{invokeBlade(ids,bake);},bool(bladeAtHead) && timeInSelectedClips(),
            bake?"BladeClipsAndBakeOffset":"BladeClips");
    }
    // One toggle in place of retail's Mute Clips and Unmute Clips. A mixed
    // selection is muted first, like the V shortcut.
    void addMute(ClipMenu &m,const QString &muteText,const QString &unmuteText,std::function<void()> run={}){
        const bool on=muteClipSelection();
        if(!run)run=[this,on]{muteSelectedClips(on,true);};
        m.add(m.root,clipBindings.caption(ClipBindings::Toggle,on?muteText:unmuteText),run,true,on?"MuteClips":"UnmuteClips");
    }
    void rippleTrim(int i,bool start){
        const auto &c=s.clips.at(i);
        auto after=c.state;
        if(start){
            const qint64 delta=qint64(c.filmTime(s.frame))-after.start;
            if(delta<=0 || delta>=after.duration || after.offset+delta>=INT_MAX)return;
            after.duration-=int(delta);after.offset+=int(delta);
        }else after.duration=c.filmTime(s.frame+1)-after.start;
        if(commitEdge)commitEdge(i,after,0,false,start?tr("Ripple trim start"):tr("Ripple trim end"));
    }
    // clip is the clicked shot or sound, or -1 when only the commands for a
    // whole selection apply.
    void addTrimMenu(ClipMenu &m,int clip){
        auto trim=m.root.addMenu(tr("Trim"));
        auto edit=[&](const QString &text,std::function<void(int)> run,bool enabled=true){
            m.add(*trim,text,[this,id=s.clips.at(clip).id,run]{
                const int i=clipIndexOf(id);
                if(i>=0)run(i);
            },enabled);
        };
        if(clip>=0){
            const auto &c=s.clips.at(clip);
            const bool in=c.begin<s.frame && s.frame<c.end;
            const bool out=c.begin<=s.frame && s.frame<c.end-1;
            edit(tr("Trim Start to Playhead"),[this](int i){
                changeClips(editPlacement(i,TrimStart,s.frame-s.clips.at(i).begin),tr("Trim start"));},in);
            edit(tr("Trim End to Playhead"),[this](int i){
                changeClips(editPlacement(i,TrimEnd,s.frame+1-s.clips.at(i).end),tr("Trim end"));},out);
            if(!c.lane){
                edit(tr("Ripple Trim Start to Playhead"),[this](int i){rippleTrim(i,true);},in);
                edit(tr("Ripple Trim End to Playhead"),[this](int i){rippleTrim(i,false);},out);
            }
        }
        // Edit > Clip Position, which only acts with the head in the selection.
        const bool inside=timeInSelectedClips();
        for(bool sequence:{false,true}){
            trim->addSeparator();
            for(bool out:{false,true})for(bool roll:{false,true}){
                const QByteArray name=QByteArray(roll?"Roll":"Stick")+(out?"OutPosition":"InPosition")+(sequence?"Sequence":"");
                const QString label=(roll?tr("Roll %1 Position"):tr("Stick %1 Position")).arg(out?tr("Out"):tr("In"))+
                    (sequence?tr(" Sequence"):QString());
                forwardEditorAction(*trim,name.constData(),label,inside);
            }
        }
        trim->addSeparator();
        addBlade(m,*trim,true);
        if(clip>=0)edit(tr("Slip Media by Frames..."),[this](int i){
            bool ok=false;
            const int amount=QInputDialog::getInt(this,tr("Slip media"),tr("Source offset change in frames"),0,-s.count,s.count,1,&ok);
            if(ok && i<s.clips.size())changeClips(editPlacement(i,SlipMedia,amount),tr("Slip media"));
        });
    }
    QMenu *addClipSettings(ClipMenu &m){
        auto settings=m.root.addMenu(tr("Clip Settings"));
        const bool film=filmSelected();
        for(int cmd=ClipBindings::SetClipName;cmd<=ClipBindings::SetFadeTimes;++cmd){
            if(cmd==ClipBindings::SetTimeScale || cmd==ClipBindings::SetClipOverlayAlpha)settings->addSeparator();
            clipPropertyAction(*settings,cmd,cmd<ClipBindings::SetClipOverlayAlpha || cmd==ClipBindings::SetFadeTimes || film);
        }
        return settings;
    }
    void addThumbnails(QMenu &settings){
        if(!thumbnailActions || !filmSelected())return;
        settings.addSeparator();
        thumbnailActions(settings,clipIds);
    }
    QAction *addFilmCommand(ClipMenu &m,QMenu &menu,const QString &text,const char *op,const char *name){
        return m.add(menu,text,[this,ids=m.ids,op=QByteArray(op)]{if(filmCleanup)filmCleanup(ids,op);},bool(filmCleanup),name);
    }
    void addAnimationMenu(ClipMenu &m){
        auto menu=m.root.addMenu(tr("Animation && Sound"));
        addFilmCommand(m,*menu,tr("Import Animations"),"importAnimations","ImportAnimations");
        addFilmCommand(m,*menu,tr("Export Animation"),"exportAnimations","ExportAnimations");
        menu->addSeparator();
        addFilmCommand(m,*menu,tr("Reattach To Model"),"reattach","ReattachToModel");
        addFilmCommand(m,*menu,tr("Bake Static Transforms"),"bakeStatic","BakeStaticTransforms");
        menu->addSeparator();
        addFilmCommand(m,*menu,tr("Mute Sounds and Copy to Sequence"),"sequence",nullptr)->setStatusTip(
            tr("Copy sounds to a new sequence track and mute their entire source tracks."));
    }
    void addCleanupMenu(ClipMenu &m){
        auto cleanup=m.root.addMenu(tr("Cleanup"));
        addFilmCommand(m,*cleanup,tr("Trim Handles"),"trim","Trimhandles");
        auto resample=cleanup->addMenu(tr("Resample Logs"));
        addFilmCommand(m,*resample,tr("Quarter Frames"),"sample0.25","ResampleLogsOnSelectedClips");
        addFilmCommand(m,*resample,tr("Half Frames"),"sample0.5","ResampleLogsOnSelectedClipsHalfFrames");
        addFilmCommand(m,*resample,tr("Every Frame"),"sample1","ResampleLogsOnSelectedClipsEveryFrame");
        addFilmCommand(m,*resample,tr("Every 2nd Frame"),"sample2","ResampleLogsOnSelectedClipsEverySecondFrame");
        addFilmCommand(m,*resample,tr("Every 3rd Frame"),"sample3","ResampleLogsOnSelectedClipsEveryThirdFrame");
        addFilmCommand(m,*resample,tr("Every 4th Frame"),"sample4","ResampleLogsOnSelectedClipsEveryFourthFrame");
        cleanup->addSeparator();
        addFilmCommand(m,*cleanup,tr("Remove Invisible Objects"),"hidden","RemoveInvisibleObjects");
        addFilmCommand(m,*cleanup,tr("Remove Muted Sounds"),"sounds","RemoveMutedSounds");
        addFilmCommand(m,*cleanup,tr("Remove Orphaned ChannelsClips"),"orphan","RemoveOrphanedChannelsClipsFromSelectedClips");
        addFilmCommand(m,*cleanup,tr("Remove Redundant Keys in Logs"),"reduce","RemoveRedundantKeysInLogs");
        if(!selectedFilm().isEmpty())addFilmCommand(m,*cleanup,tr("Manage Takes"),"takes","ManageTakes");
    }
    // Commands for every selected sound; index is the last selected one.
    void addSoundActions(ClipMenu &m,QMenu &menu,int index,bool single){
        const auto &c=s.clips.at(index);
        const bool oneSound=selectedSoundCount()==1;
        clipPropertyAction(menu,ClipBindings::SetVolume);
        clipPropertyAction(menu,ClipBindings::ChangeSound);
        if(single)m.add(menu,tr("Extract Phonemes..."),[this,id=c.id]{
            const int i=clipIndexOf(id);
            if(i>=0)emit speechClip(i);
        });
        menu.addSeparator();
        clipPropertyAction(menu,c.showWave?ClipBindings::HideWaveformOnSelectedSoundClips:ClipBindings::ShowWaveformOnSelectedSoundClips);
        clipPropertyAction(menu,ClipBindings::RecalculateWaveformOnSelectedSoundClips);
        menu.addSeparator();
        clipPropertyAction(menu,ClipBindings::AuditionFile,oneSound);
        clipPropertyAction(menu,ClipBindings::OpenInExplorer,oneSound);
        // With a shot selected, Animation & Sound has the film version.
        if(filmSelected())return;
        menu.addSeparator();
        m.add(menu,tr("Mute Sounds and Copy to Sequence"),[this,ids=m.ids]{
            // Overlay and channel clips cannot be copied to a sequence.
            QStringList sounds;
            for(const auto &clip:s.clips)if(clip.lane && ids.contains(clip.id))sounds<<clip.id;
            if(soundsToSequence && !sounds.isEmpty())soundsToSequence(sounds);
        },bool(soundsToSequence),"MuteSoundsFromSoundClipsAndCopyToSequence")->setStatusTip(
            tr("Copy the selected sounds to a new sequence track and mute their entire source tracks."));
    }
    void addSelectMenu(ClipMenu &m,int lane){
        auto select=clipSelectionMenu(m.root,lane);
        if(!selectSynchedShots || !filmSelected())return;
        select->addSeparator();
        for(bool blade:{false,true})m.add(*select,
            blade?tr("Select and Blade Synched Clips Overlapping Shots"):tr("Select Synched Clips Overlapping Shots"),
            [this,ids=m.ids,blade]{if(selectSynchedShots)selectSynchedShots(ids,blade);});
    }
    void addFrameClips(ClipMenu &m,QMenu &menu){
        QString text=tr("Frame Clips");
        if(auto source=editorAction(QStringLiteral("FrameClips")); source && !source->shortcut().isEmpty())
            text+=QLatin1Char('\t')+source->shortcut().toString(QKeySequence::NativeText);
        m.add(menu,text,[this]{if(!mode)frameClips();},true,"FrameClips");
    }
    // Frame Clips for a selection; one clip also has its own destinations.
    void addGoToMenu(ClipMenu &m,int clip,bool single){
        if(!single){addFrameClips(m,m.root);return;}
        auto menu=m.root.addMenu(tr("Go To"));
        auto go=[&](const QString &text,std::function<void(int)> run){
            m.add(*menu,text,[this,id=s.clips.at(clip).id,run]{
                const int i=clipIndexOf(id);
                if(i>=0)run(i);
            });
        };
        go(tr("Go to Start"),[this](int i){emit seek(s.clips.at(i).begin);});
        go(tr("Go to Last Frame"),[this](int i){emit seek(s.clips.at(i).end-1);});
        menu->addSeparator();
        addFrameClips(m,*menu);
        go(tr("Zoom to Clip"),[this](int i){zoomClip(i);});
    }
    void addToBinAction(ClipMenu &m,QMenu &menu){
        if(addToBin)m.add(menu,tr("Add to Clip Bin"),[this,ids=m.ids]{if(addToBin)addToBin(ids);});
    }
    // Set Active Movie and the split open another root or session, so they
    // are last. clip is the clicked shot or sound, or -1 for none.
    void addExportMenu(ClipMenu &m,int clip){
        auto menu=m.root.addMenu(tr("Export && Session"));
        const bool film=filmSelected();
        if(film)clipPropertyAction(*menu,ClipBindings::ExportFilm);
        if(selectedSoundCount())clipPropertyAction(*menu,ClipBindings::ExportSound);
        m.add(*menu,tr("Export Sounds to Final Cut Pro XML..."),[this,ids=m.ids]{if(soundXML)soundXML(ids);});
        addToBinAction(m,*menu);
        // CreateActions 0x175e70 m_pAction288 (0x127), Unk_00184bd0.
        if(film)addFilmCommand(m,*menu,tr("Add Particle to Load On Startup"),"particleFiles","AddParticleToLoadOnStartup");
        menu->addSeparator();
        if(clip>=0){
            const auto &c=s.clips.at(clip);
            m.add(*menu,tr("Split at Playhead to New Session..."),[this,id=c.id]{
                const int i=clipIndexOf(id);
                if(i>=0)emit splitAt(i);
            },c.begin<s.frame && s.frame<c.end && !c.added);
        }
        if(!selectedFilm().isEmpty())clipPropertyAction(*menu,ClipBindings::SetActiveMovie);
    }
    void addInspect(ClipMenu &m,const Clip &c){
        if(!c.added)m.add(m.root,tr("Show in Element Viewer"),[this,id=c.id]{
            const int i=clipIndexOf(id);
            if(i>=0)emit inspectClip(i);
        });
    }
    void clipMenu(int i,QPoint pos){
        const Clip c=s.clips[i];
        if(!hasClip(c.id))setClipIds({c.id});
        update();
        ClipMenu m(this,clipIds);
        // The active clip can be anywhere in the selection, so commands take
        // the clicked clip by id.
        if(c.lane)addSoundMenu(m,i);else addShotMenu(m,i);
        execClipMenu(m,pos);
    }
    void addShotMenu(ClipMenu &m,int index){
        const Clip c=s.clips.at(index);
        const bool single=m.ids.size()==1;
        const int clip=single?index:-1;
        auto &menu=m.root;
        auto shot=[&](QMenu &to,const QString &text,std::function<void(int)> run,bool enabled=true){
            return m.add(to,text,[this,id=c.id,run]{
                const int i=clipIndexOf(id);
                if(i>=0)run(i);
            },enabled);
        };
        auto structure=[&](QMenu &to,const QString &text,int op,bool enabled=true){
            return shot(to,text,[this,op](int i){editStructure(i,op);},enabled);
        };
        addClipTitle(m,c.name,QStringLiteral("DmeFilmClip"));
        if(single){
            auto enter=shot(menu,tr("Enter Shot"),[this](int i){enterShot(i);});
            const auto tip=tr("Edit inside this shot without changing the saved session root.");
            enter->setStatusTip(tip);enter->setToolTip(tip);
            shot(menu,tr("Shot Properties..."),[this](int i){emit shotProperties(i);});
            menu.addSeparator();
        }
        const bool paste=canPasteClip(0);
        structure(menu,clipBindings.caption(ClipBindings::Cut,tr("Cut")),CutClip);
        structure(menu,clipBindings.caption(ClipBindings::Copy,tr("Copy")),CopyClip);
        auto put=structure(menu,filmPasteCaption(),PasteAtHead,paste || setsReady());
        if(setsReady())put->setObjectName("PasteAnimationSets");
        const auto remove=clipBindings.caption(ClipBindings::DeleteRight,tr("Delete (Close Gap)"));
        if(single)structure(menu,remove,Ripple);
        else m.add(menu,remove,[this,ids=m.ids]{if(deleteSelectedClips)deleteSelectedClips(ids,true);});
        structure(menu,clipBindings.caption(ClipBindings::Duplicate,tr("Duplicate")),single?Duplicate:DuplicateSelection);
        menu.addSeparator();
        addBlade(m,menu,false);
        addMute(m,single?tr("Mute Shot"):tr("Mute Clips"),single?tr("Unmute Shot"):tr("Unmute Clips"));
        menu.addSeparator();
        addTrimMenu(m,clip);
        auto arrange=menu.addMenu(tr("Insert && Arrange"));
        if(single){
            structure(*arrange,clipBindings.caption(ClipBindings::InsertBefore,tr("Insert Shot Before...")),InsertBefore);
            structure(*arrange,clipBindings.caption(ClipBindings::InsertAfter,tr("Insert Shot After...")),InsertAfter);
            arrange->addSeparator();
            structure(*arrange,tr("Paste Before"),PasteBefore,paste);
            structure(*arrange,tr("Paste After"),PasteAfter,paste);
            arrange->addSeparator();
            for(int step:{-1,1})shot(*arrange,step<0?tr("Move Shot Earlier"):tr("Move Shot Later"),[this,step](int i){
                changeClips(reorderShot(i,neighbour(i,step)),tr("Reorder shot"));
            },neighbour(index,step)>=0);
        }else{
            auto merge=addFilmCommand(m,*arrange,tr("Merge Clips"),"merge","MergeClips");
            merge->setStatusTip(tr("Extend the first clip across touching clips on each track. Later clips' contents are discarded."));
        }
        arrange->addSeparator();
        // Retail 0x290/0x294: the entries show the bindable action's id and key.
        for(bool black:{false,true}){
            const int cmd=black?ClipBindings::ReplaceWithBlack:ClipBindings::ReplaceWithGap;
            m.add(*arrange,clipBindings.caption(cmd,black?tr("Replace with Black"):tr("Delete and Leave Gap")),
                [this,ids=m.ids,black]{if(replaceShots)replaceShots(ids,black);})
                ->setObjectName(clipBindings.actions.at(cmd)->objectName());
        }
        auto settings=addClipSettings(m);
        if(single){
            settings->addSeparator();
            m.add(*settings,tr("Shot Material Overlay..."),[this,id=c.id]{if(overlayProperties)overlayProperties(id,true,false);});
            m.add(*settings,tr("Remove Shot Overlay"),[this,id=c.id]{if(overlayProperties)overlayProperties(id,true,true);},
                s.attachedOverlays.contains(c.id));
        }
        addThumbnails(*settings);
        if(shotLevelActions)shotLevelActions(menu,m.ids);
        addAnimationMenu(m);
        if(int sound=selectedSoundIndex();sound>=0){
            auto sounds=menu.addMenu(tr("Selected Sounds"));
            clipPropertyAction(*sounds,ClipBindings::Preview);
            addSoundActions(m,*sounds,sound,false);
        }
        addCleanupMenu(m);
        menu.addSeparator();
        addSelectMenu(m,0);
        addGoToMenu(m,index,single);
        addExportMenu(m,clip);
        addInspect(m,c);
    }
    void addSoundMenu(ClipMenu &m,int index){
        const Clip c=s.clips.at(index);
        const bool single=m.ids.size()==1;
        const int clip=single?index:-1;
        auto &menu=m.root;
        auto sound=[&](QMenu &to,const QString &text,std::function<void(int)> run,bool enabled=true){
            return m.add(to,text,[this,id=c.id,run]{
                const int i=clipIndexOf(id);
                if(i>=0)run(i);
            },enabled);
        };
        auto structure=[&](QMenu &to,const QString &text,int op,bool enabled=true){
            return sound(to,text,[this,op](int i){editStructure(i,op);},enabled);
        };
        addClipTitle(m,c.name,QStringLiteral("DmeSoundClip"));
        if(single){
            sound(menu,tr("Sound Properties..."),[this](int i){emit soundProperties(i);});
            menu.addSeparator();
        }
        const bool paste=canPasteClip(c.lane);
        structure(menu,clipBindings.caption(ClipBindings::Cut,tr("Cut")),CutClip);
        structure(menu,clipBindings.caption(ClipBindings::Copy,tr("Copy")),CopyClip);
        structure(menu,clipBindings.caption(ClipBindings::Paste,tr("Paste")),PasteAtHead,paste);
        const auto remove=clipBindings.caption(ClipBindings::DeleteRight,tr("Delete"));
        if(single)structure(menu,remove,Remove);
        else{
            m.add(menu,remove,[this,ids=m.ids]{if(deleteSelectedClips)deleteSelectedClips(ids,false);});
            structure(menu,clipBindings.caption(ClipBindings::Duplicate,tr("Duplicate")),DuplicateSelection);
        }
        menu.addSeparator();
        clipPropertyAction(menu,ClipBindings::Preview);
        addBlade(m,menu,false);
        addMute(m,single?tr("Mute Sound"):tr("Mute Clips"),single?tr("Unmute Sound"):tr("Unmute Clips"));
        menu.addSeparator();
        addTrimMenu(m,clip);
        addSoundActions(m,*menu.addMenu(tr("Sound")),index,single);
        addThumbnails(*addClipSettings(m));
        if(filmSelected())addAnimationMenu(m);
        auto track=menu.addMenu(tr("Track"));
        auto destinations=track->addMenu(tr("Move to Track"));
        for(auto lane:s.tracks.keys())if(lane!=c.lane && s.tracks[lane].kind==1){
            const auto &target=s.tracks.constFind(lane).value();
            sound(*destinations,(target.group+" / "+target.name).replace("&","&&"),[this,lane](int i){
                if(transferSounds)transferSounds(i,lane);
            },acceptsSounds(index,lane));
        }
        destinations->setEnabled(!destinations->actions().isEmpty());
        addCreateGroupAction(*track);
        if(single){
            track->addSeparator();
            structure(*track,tr("Paste Before"),PasteBefore,paste);
            structure(*track,tr("Paste After"),PasteAfter,paste);
            track->addSeparator();
            m.add(*track,tr("Add Sound at Playhead..."),[this,lane=c.lane]{emit addSoundAt(lane,s.frame);});
            m.add(*track,tr("Record Narration..."),[this,lane=c.lane]{emit narrate(lane);});
            track->addSeparator();
            m.add(*track,c.state.trackMuted?tr("Unmute Track"):tr("Mute Track"),[this,lane=c.lane]{toggleTrack(lane);});
        }
        menu.addSeparator();
        addSelectMenu(m,c.lane);
        addGoToMenu(m,index,single);
        addExportMenu(m,clip);
        addInspect(m,c);
    }
    // PopulateFXClipMenu 0x174d50 / PopulateChannelClipMenu 0x174cb0.
    void auxClipMenu(int lane,int index,QPoint pos){
        const auto c=s.tracks.value(lane).elements.at(index);
        if(!hasClip(c.id))setClipIds({c.id});
        const bool batch=clipIds.size()>1;
        ClipMenu m(this,clipIds);
        auto &menu=m.root;
        auto change=[&](QMenu &to,const QString &text,const char *op){
            return m.add(to,text,[this,lane,index,state=c.state,op=QString::fromLatin1(op)]{
                if(changeAux)changeAux(lane,index,op,state,0);
            });
        };
        auto clipboard=[&](const QString &text,const char *op,const char *name=nullptr){
            m.add(menu,text,[this,lane,op=QString::fromLatin1(op)]{if(clipboardAux)clipboardAux(op,lane,s.frame);},true,name);
        };
        addClipTitle(m,c.name,c.clipType);
        const bool overlay=!batch && c.clipType=="DmeMaterialOverlayFXClip",trigger=!batch && !c.triggerId.isEmpty();
        if(overlay || trigger){
            if(overlay)m.add(menu,tr("Overlay Properties..."),[this,id=c.id]{
                if(overlayProperties)overlayProperties(id,false,false);
            });
            if(trigger){
                change(menu,tr("Edit Command..."),"command");
                auto arm=change(menu,tr("Enable Command Trigger"),"arm");
                arm->setCheckable(true);arm->setChecked(c.armed);
            }
            menu.addSeparator();
        }
        clipboard(clipBindings.caption(ClipBindings::Cut,tr("Cut")),"cut","Cut");
        clipboard(clipBindings.caption(ClipBindings::Copy,tr("Copy")),"copy","Copy");
        // Retail leaves Paste enabled (0x174880) and an empty clipboard does
        // nothing; clipboardAux refuses a paste that does not fit.
        m.add(menu,clipBindings.caption(ClipBindings::Paste,tr("Paste")),[this,lane]{
            if(clipboardAux && !Transfer::buffer.auxiliary.isEmpty())clipboardAux("paste",lane,s.frame);
        },true,"Paste");
        // auxShortcut deletes on an unmodified Delete key.
        const auto remove=tr("Delete")+QLatin1Char('\t')+QKeySequence(QKeySequence::Delete).toString(QKeySequence::NativeText);
        if(batch)m.add(menu,remove,[this]{if(batchAux)batchAux("delete",{},false);},true,"Delete");
        else change(menu,remove,"delete")->setObjectName("Delete");
        clipboard(clipBindings.caption(ClipBindings::Duplicate,tr("Duplicate")),"duplicate");
        menu.addSeparator();
        addBlade(m,menu,false);
        if(batch)addMute(m,tr("Mute Clips"),tr("Unmute Clips"));
        else addMute(m,tr("Mute Clip"),tr("Unmute Clip"),[this,lane,index,state=c.state]{
            if(changeAux)changeAux(lane,index,"mute",state,0);
        });
        menu.addSeparator();
        addTrimMenu(m,-1);
        addThumbnails(*addClipSettings(m));
        auto track=menu.addMenu(tr("Track"));
        auto destinations=track->addMenu(tr("Move to Track"));
        for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)if(it.key()!=lane && it->kind==s.tracks.value(lane).kind)
            // GetClips_192860: only this track's selected clips move.
            // moveTrackItems narrows the selection in its undo step.
            m.add(*destinations,(it->group+" / "+it->name).replace("&","&&"),[this,c,to=it.key()]{
                if(transferAux)transferAux(c,to);
            },acceptsAux(c,it.key()));
        destinations->setEnabled(!destinations->actions().isEmpty());
        addCreateGroupAction(*track);
        menu.addSeparator();
        auxSelectionMenu(menu,lane,s.frame);
        auto go=menu.addMenu(tr("Go To"));
        auto destination=[&](const QString &text,bool zoom,bool end){
            m.add(*go,text,[this,c,batch,zoom,end]{
                int first=c.frameAt(c.state.start),last=c.frameAt(c.state.end())-1;
                if(batch)for(const auto *item:selectedAux()){
                    first=qMin(first,item->frameAt(item->state.start));
                    last=qMax(last,item->frameAt(item->state.end())-1);
                }
                first=qBound(0,first,s.count-1);last=qBound(first,last,s.count-1);
                if(zoom){span=last-first+1;left=first;update();}
                emit seek(end?last:first);
            });
        };
        destination(batch?tr("Go to Selection Start"):tr("Go to Start"),false,false);
        destination(batch?tr("Go to Selection Last Frame"):tr("Go to Last Frame"),false,true);
        go->addSeparator();
        addFrameClips(m,*go);
        destination(batch?tr("Zoom to Selection"):tr("Zoom to Clip"),true,false);
        if(filmSelected() || selectedSoundCount())addExportMenu(m,-1);
        else addToBinAction(m,menu);
        inspectTrackAction(menu,c.elementHandle,c.name);
        execClipMenu(m,pos);
    }
