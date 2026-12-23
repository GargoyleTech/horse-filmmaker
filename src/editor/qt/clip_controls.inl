    QAction *undoClipAction=nullptr,*redoClipAction=nullptr;
    void refreshEditMenu(){
        auto &j=ClipHistory::journal;
        auto refresh=[](QAction *action,QString verb,QString label,bool enabled){
            if(!action)return;
            action->setText(label.isEmpty()?verb:verb+" '"+label.replace("&","&&")+"'");
            action->setEnabled(enabled);
        };
        refresh(undoClipAction,tr("Undo"),history.canUndo()?history.undoText():j.back.isEmpty()?QString():j.back.last().label,
            history.canUndo() || !j.back.isEmpty());
        refresh(redoClipAction,tr("Redo"),history.canRedo()?history.redoText():j.forward.isEmpty()?QString():j.forward.last().label,
            history.canRedo() || !j.forward.isEmpty());
    }
    void scheduleStructure(int action,const ClipHistory::Change &step){
        auto &j=ClipHistory::journal;
        bool reverse=action<0;
        const auto &goal=reverse?step.from:step.to;
        // Tree expansion follows the live panel through undo and redo.
        // Do not let unrelated edits collapse a branch the user is inspecting.
        captureSetView(goal);
        captureShotLists();
        captureStoryboard();
        captureClipBin();
        j.browserFocus=browser && browser->hasFocus();
        j.browserScroll=browser?browser->scrollPosition():0;
        j.expandedShot=s.uid(s.shotId);
        j.expandedRows.clear();
        for(QTreeWidgetItemIterator it(sets);*it;++it)
            if(unfilteredOpen(*it))j.expandedRows.insert(rowIdentity(*it));
        j.expandedRows.remove(QString());
        auto &request=j.pending;
        request.viewer=goal.arrayFocus.guid.isEmpty()?ClipHistory::Viewer{}:captureViewer(goal.arrayFocus);
        request.action=action;request.step=step;request.document=s.file;
        if(action==1 && browser && !timeline->mode && !timeline->insideClip()){
            const auto anchor=browser->selectionAnchor();
            if(step.from.selectedClips.contains(anchor))request.step.from.browserAnchor=anchor;
            if(step.to.selectedClips.contains(anchor))request.step.to.browserAnchor=anchor;
        }
        request.rollback=reverse?request.step.to:request.step.from;
        request.diskHash=s.diskHash;request.backup=protectedCopy;
        request.work=hasWork;request.pose=workPose;request.usingWork=viewport->useWork;request.secondaryWork=secondary->useWork;
        request.levels=timeline->clipLevels;
        request.mode=timeline->mode;timeline->clipView(request.left,request.span);
        if(!goal.sequenceMap.isEmpty()){
            request.levels.clear();request.left=0;request.span=0;
            request.usingWork=request.secondaryWork=false;
        }
        nextFile=goal.path().toLocal8Bit();
        nextMap=(goal.sequenceMap.isEmpty()?s.map:goal.sequenceMap).toLocal8Bit();
        nextFrame=goal.frame;openRequested=true;
    }
    void restoreClipView(){
        auto &j=ClipHistory::journal;
        if(j.switched){
            j.switched=false;
            if(j.boardOpen)QTimer::singleShot(0,this,[this]{resumeStoryboard();});
            if(j.binOpen)QTimer::singleShot(0,this,[this]{resumeClipBin();});
            if(j.shotLists)QTimer::singleShot(0,this,[this]{resumeShotLists();});
            arrayFocus=j.basis.arrayFocus;
            savedCurrentControl=j.basis.currentControl;
            pendingSetView=std::move(j.sets);
            pendingExpandedShot=j.expandedShot;
            pendingExpandedRows=std::move(j.expandedRows);
            pendingControlSelection=asSet(j.basis.selectedControls);
            pendingGraphFilter=j.basis.graph;
            pendingGraphView=j.basis.graphView;
            protectedCopy=j.backup;restoredUnsaved=j.dirty || SessionRecovery::snapshot(s.file);
            viewport->useWork=j.usingWork;secondary->useWork=j.secondaryWork;
            focusObject=j.object;
            restoreMode(j.mode);
            timeline->restoreClipLevels(j.levels);
            timeline->resumeClipView(j.left,j.span,j.selection);
            timeline->revealTrackElement(j.basis.trackFocus);
            if(j.basis.explicitEmptyClips || !j.basis.selectedClips.isEmpty())timeline->setClipIds(j.basis.selectedClips);
            const bool inBrowser=j.browserFocus && !timeline->mode && !timeline->insideClip() &&
                browserContainer && !browserContainer->isHidden();
            if(inBrowser)browser->setFocus();
            else if(j.object.isEmpty())timeline->setFocus();else sets->setFocus();
            if(browser && !timeline->mode){
                // Wait for the reloaded strip to lay out its cards and scroll range.
                QTimer::singleShot(0,browser,[this,x=j.browserScroll,inBrowser,anchor=j.basis.browserAnchor]{
                    browser->restoreScrollPosition(x,inBrowser,anchor);
                });
            }
            dirty(history.isClean());markRecovery();
        }
        refreshEditMenu();
    }
    // CDragClipInOutOperation 0x190ed0 mode 11 (In/Out Scale Scale): two
    // adjoining shots on the film track move their shared cut and each
    // stretches its media over the new duration. The outer ends stay put,
    // so nothing ripples; synchronized clips that start inside either shot
    // keep their media time, as in rippleShotData.
    QByteArray rescaleCutData(const QByteArray &data,const Clip &out,const ClipState &outAfter,float outScale,
                              const Clip &in,const ClipState &inAfter,float inScale)const{
        using namespace SessionFile;
        if(out.lane || in.lane || out.added || in.added || out.trackId!=in.trackId || out.state.end()!=in.state.start ||
           outAfter.start!=out.state.start || inAfter.end()!=in.state.end() || outAfter.end()!=inAfter.start ||
           outAfter.duration<=0 || inAfter.duration<=0 ||
           outAfter.muted!=out.state.muted || inAfter.muted!=in.state.muted ||
           outAfter.trackMuted!=out.state.trackMuted || inAfter.trackMuted!=in.state.trackMuted ||
           !qIsFinite(outScale) || outScale<=0 || !qIsFinite(inScale) || inScale<=0)
            throw std::runtime_error("Select two adjoining movie shots with positive durations.");
        const dmx::Document src(dmx::Bytes(data.begin(),data.end()));
        if(src.nodes.empty())throw std::runtime_error("The session is empty.");
        if(auto overlay=src[0].find(overlayName))
            if(overlay->kind!=6 || !src.binary(*overlay).empty())
                throw std::runtime_error("Restore the session's editor settings before scaling the shots.");
        const int film=src[0].ref("activeClip");
        if(film<0 || src[film].type!="DmeFilmClip")throw std::runtime_error("Could not find the active movie.");
        const int track=Transfer::find(src,out.trackId);
        if(src[track].type!="DmeTrack")throw std::runtime_error("Could not find the selected film track.");
        const auto children=TrackGroupEdit::readList(src,track,"children");
        const TrackOwners owners(src);
        auto safeTick=[](double value){
            if(!qIsFinite(value) || value<=-INT_MAX || value>=INT_MAX)
                throw std::runtime_error("The scale would exceed the session time limit.");
            const qint64 result=qRound64(value);
            if(result<=-INT_MAX || result>=INT_MAX)throw std::runtime_error("The scale would exceed the session time limit.");
            return result;
        };
        struct Shot {const Clip *clip;ClipState after;float scale;int id,tf;qint64 offset;float oldScale;};
        Shot shots[2]={{&out,outAfter,outScale,-1,-1,0,1.f},{&in,inAfter,inScale,-1,-1,0,1.f}};
        DmxWriter w;w.import(src,data);
        for(auto &shot:shots){
            const Clip &c=*shot.clip;
            shot.id=Transfer::find(src,c.id);
            if(src[shot.id].type!="DmeFilmClip" || shot.id==film ||
               std::count(children.begin(),children.end(),shot.id)!=1)
                throw std::runtime_error("Could not find the shots at the cut on the film track.");
            const auto *timeRef=src[shot.id].find("timeFrame");
            shot.tf=src[shot.id].ref("timeFrame");
            if(!timeRef || timeRef->kind!=1 || shot.tf<0 || src[shot.tf].type!="DmeTimeFrame")
                throw std::runtime_error("A shot has no supported time frame.");
            if(owners.placements[shot.id]!=1 || owners.timing[shot.tf]!=1)
                throw std::runtime_error("A shot shares its placement or time frame.");
            auto tick=[&](const char *key,bool required)->qint64{
                const auto *a=src[shot.tf].find(key);
                if(!a){if(required)throw std::runtime_error("A shot is missing required timing data.");return 0;}
                if(a->kind!=7)throw std::runtime_error("Unsupported shot timing.");
                return qint64(src.number(*a));
            };
            const auto *scaleField=src[shot.tf].find("scale");
            if(scaleField && scaleField->kind!=3)throw std::runtime_error("Unsupported shot time scale.");
            shot.oldScale=scaleField?float(src.number(*scaleField)):1.f;
            shot.offset=tick("offset",false);
            if(tick("start",true)!=c.state.start || tick("duration",true)!=c.state.duration ||
               shot.offset!=c.state.offset || shot.oldScale!=c.ref.scale || !qIsFinite(shot.oldScale) || shot.oldScale<=0)
                throw std::runtime_error("The shots' timing has changed.");
            safeTick(double(shot.after.offset)*shot.scale);
            safeTick(double(qint64(shot.after.offset)+shot.after.duration)*shot.scale);
            if(shot.after.start!=c.state.start)w.replaceField(src,shot.tf,"start",7,word(shot.after.start));
            if(shot.after.duration!=c.state.duration)w.replaceField(src,shot.tf,"duration",7,word(shot.after.duration));
            if(shot.after.offset!=c.state.offset)w.replaceField(src,shot.tf,"offset",7,word(shot.after.offset));
            if(shot.scale!=shot.oldScale)w.replaceField(src,shot.tf,"scale",3,real(shot.scale));
        }
        owners.mapSynced(w,src,film,[&](qint64 start,qint64)->qint64{
            for(const auto &shot:shots){
                const auto &o=shot.clip->state;
                if(start<o.start || start>=o.end())continue;
                const double media=double(start-o.start+shot.offset)*shot.oldScale;
                return safeTick(media/shot.scale+shot.after.start-shot.after.offset);
            }
            return start;
        });
        return w.encode();
    }
    void commitClipEdge(int index,const ClipState &state,float scale,bool preceding,const QString &label){
        // In/Out Scale Scale leaves both proposed shots here; take them on
        // every call so a cancelled drag cannot leak into a later edit.
        const ClipChanges cut=timeline?std::exchange(timeline->cutChanges,ClipChanges()):ClipChanges();
        const QMap<int,float> cutScales=timeline?std::exchange(timeline->cutScales,QMap<int,float>()):QMap<int,float>();
        if(movie || openRequested || index<0 || index>=s.clips.size())return;
        const Clip clip=s.clips[index];
        const bool twoShots=scale>0 && cut.size()==2 && cutScales.size()==2 && cut.contains(index) && cut.value(index)==state;
        // A Clip Scale about a playhead at the clip start with a zero offset
        // changes only the scale: still commit it.
        if((clip.state==state && !(scale>0 && scale!=clip.ref.scale)) || (clip.lane && scale<=0))return;
        pause();QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;step.label=label;
            step.from.frame=s.frame;step.from.selection=step.to.selection=clip.id;
            step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;int privateCount=0;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                QByteArray after;
                if(twoShots){
                    const int out=cut.firstKey(),in=cut.lastKey();
                    if(out<0 || in>=s.clips.size())throw std::runtime_error("The shots at the cut have changed.");
                    const bool ordered=s.clips[out].state.start<s.clips[in].state.start;
                    const int left=ordered?out:in,right=ordered?in:out;
                    after=rescaleCutData(before,s.clips[left],cut.value(left),cutScales.value(left),
                                         s.clips[right],cut.value(right),cutScales.value(right));
                }else after=clip.lane?SessionFile::stretchSoundData(before,clip,state,scale):
                    SessionFile::rippleShotData(before,clip,state,scale,preceding);
                error=SessionFile::encodeOverrides(before,privateCount,copies);
                if(error.isEmpty()){
                    QScopedValueRollback<int> restoreEnd(s.playEnd);
                    if(s.playEnd==s.count)s.playEnd=ClipHistory::length(after);
                    error=SessionFile::encodeOverrides(after,privateCount,copies);
                }
                if(error.isEmpty())error=finishStructure(step,before,after,s.frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    // Shot overrides are checksummed against the final DMX. Encode each
    // side of the undo transaction only after all structural writes finish.
    QString finishTrackStructure(ClipHistory::Change &step,QByteArray before,QByteArray after,
                                 const QMap<int,int> &copies,int frame){
        if(before==after)return {};
        int count=0;
        auto error=SessionFile::encodeOverrides(before,count,copies);
        if(error.isEmpty())error=SessionFile::encodeOverrides(after,count,copies);
        return error.isEmpty()?finishStructure(step,before,after,frame):error;
    }
    void changeFilmGap(int frame,int op){
        using namespace SessionFile;
        if(movie || openRequested || frame<0 || frame>=s.count)return;
        pause();
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        // Retail undo scopes: RemoveEmptyGap, InsertSlug and AddNewFilmClip.
        const QString label=op==CloseGap?tr("Remove Empty Gap"):op==GapSlug?tr("Replace Gap With Slug"):tr("Add New Film Clip");
        try{
            ClipHistory::Change step;step.label=label;step.from.frame=s.frame;
            step.from.selectedClips=timeline->clipIds;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                QByteArray guid=QUuid::createUuid().toRfc4122();
                auto after=editFilmGap(before,qRound(frame*10000./s.fps),op,guid);
                if(op==GapSlug)step.to.selection=clipGuid(guid.constData());
                error=finishTrackStructure(step,before,after,copies,frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    void bladeAtHead(QStringList ids,bool bake){
        using namespace SessionFile;
        if(movie || openRequested || ids!=timeline->clipIds)return;
        pause();
        if(ids.isEmpty() && (timeline->insideClip() || !timeline->pictureHeaderHeight())){
            playUndoDeny();
            statusBar()->showMessage(tr("Select a visible clip to blade it."),3500);
            return;
        }
        QMap<QString,int> cuts;
        QVector<Clip> clips;
        auto consider=[&](const Clip &c){
            if(ids.isEmpty()?c.lane!=0:!timeline->hasClip(c.id))return;
            int tick=c.filmTime(s.frame);
            if(tick<=c.state.start || tick>=c.state.end())return;
            clips<<c;cuts[c.id]=tick;
        };
        for(const auto &c:s.clips)consider(c);
        if(!ids.isEmpty())for(const auto &lane:s.tracks)if(lane.kind!=1)
            for(const auto &c:lane.elements)consider(c);
        if(cuts.isEmpty()){
            // Retail SplitClips/SplitSelectedClips: PlayErrorSound when nothing splits.
            playUndoDeny();
            statusBar()->showMessage(tr("Move the playhead inside a clip to blade it."),3500);
            return;
        }
        // Both blades run CMovieDoc::SplitClipsAtTime -> SplitClips, whose
        // undo scope is "Split Clips" (moviedoc.cpp 0x4467).
        const QString label=tr("Split Clips");
        QString error;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        try{
            ClipHistory::Change step;step.label=label;step.from.frame=s.frame;
            step.from.selectedClips=step.to.selectedClips=ids;
            step.from.explicitEmptyClips=step.to.explicitEmptyClips=ids.isEmpty();
            if(!ids.isEmpty())step.from.selection=ids.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before,after;QMap<int,int> copies;QMap<QString,QString> created;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty())after=bladeAtTicks(before,cuts,bake,copies,created);
            if(error.isEmpty() && created.size()!=cuts.size())error=tr("The clip selection changed before the cut.");
            if(error.isEmpty())for(auto c:clips){
                const QString right=created.value(c.id);
                if(!ids.isEmpty())step.to.selectedClips<<right;
                if(!bake || (c.lane && s.tracks.value(c.lane).kind==1))continue;
                int delta=cuts.value(c.id)-c.state.start;
                c.id=right;c.state.start+=delta;c.state.duration-=delta;c.state.offset+=delta;
                if(c.state.offset)error=bakeSplit(after,c,{});
                if(!error.isEmpty())break;
            }
            if(error.isEmpty()){
                if(!ids.isEmpty())step.to.selection=step.to.selectedClips.last();
                int privateCount=0;
                error=SessionFile::encodeOverrides(before,privateCount,{});
                if(error.isEmpty())error=SessionFile::encodeOverrides(after,privateCount,copies);
                if(error.isEmpty())error=finishStructure(step,before,after,s.frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    void selectSynchedShots(QStringList ids,bool blade){
        using namespace SessionFile;
        if(movie || openRequested || ids!=timeline->clipIds)return;
        ShotRuns shots;
        for(const auto &c:s.clips)if(!c.lane && timeline->hasClip(c.id))
            shots.append(qMakePair(c.state.start,c.state.end()));
        const auto runs=contiguousShots(shots);
        if(runs.isEmpty())return;
        pause();
        if(!blade){
            auto add=[&](const Clip &c){
                if(!c.ref.ownerShot && !c.id.isEmpty() && overlapsShots(runs,c.state.start,c.state.end()))
                    ids<<c.id;
            };
            for(const auto &c:s.clips)if(c.lane && s.tracks.value(c.lane).synched)add(c);
            for(const auto &lane:s.tracks)if(lane.synched && lane.kind!=1)
                for(const auto &c:lane.elements)add(c);
            timeline->setClipIds(ids);return;
        }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        const QString label=tr("Blade Clips Overlapping Shot");
        QString error;
        try{
            ClipHistory::Change step;step.label=label;step.from.frame=s.frame;
            step.from.selectedClips=ids;step.from.selection=ids.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                const auto after=bladeSynchedShots(before,runs,ids);
                if(after==before)timeline->setClipIds(ids);
                else{
                    step.to.selectedClips=ids;step.to.selection=ids.last();
                    error=finishTrackStructure(step,before,after,copies,s.frame);
                }
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    void commitSyncedClips(const ClipChanges &edits,const QMap<QString,int> &starts,const QString &label,int follow){
        using namespace SessionFile;
        if(movie || openRequested)return;
        pause();
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            QVector<AuxBatchItem> items;
            for(const auto &lane:s.tracks)if(lane.synched && lane.kind!=1)
                for(const auto &c:lane.elements)if(!c.ref.ownerShot && starts.contains(c.id))
                    items.append({c,lane.groupKey,s.timelineGroups.value(lane.groupKey).parent,lane.kind});
            ClipHistory::Change step;step.label=label;step.from.frame=s.frame;
            step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
            if(!timeline->clipIds.isEmpty())step.from.selection=step.to.selection=timeline->clipIds.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before,after;
            QMap<int,int> copies;
            int frame=s.frame;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                // Let the regular exporter sort picture references and write
                // sound changes without ever changing live playback objects.
                QScopedValueRollback<QVector<Clip>> restore(s.clips);
                for(auto i=edits.cbegin();i!=edits.cend();++i){
                    auto &c=s.clips[i.key()];c.state=i.value();c.sync();
                }
                if(follow>=0)frame=s.clips[follow].begin;
                error=renderBase(after,nullptr,copies);
            }
            if(error.isEmpty()){
                if(!items.isEmpty())after=rewriteAuxBatch(after,items,"move",starts,false);
                // Use parent movie ticks, including the fractional last frame.
                // Only newly displaced synchronized clips can request growth.
                dmx::Document doc(dmx::Bytes(after.begin(),after.end()));
                int film=doc[0].ref("activeClip"),tf=doc[film].ref("timeFrame");
                auto offset=qint64(doc.num(tf,"offset"));
                double scale=doc.num(tf,"scale",1);
                auto begin=ClipPaste::media(offset,scale);
                auto end=ClipPaste::media(offset+ClipPaste::tick(doc,tf,"duration"),scale);
                qint64 needed=end;
                auto consider=[&](const Clip &clip,int target){
                    if(target>clip.state.start && clip.state.start<end && clip.state.end()>begin)
                        needed=qMax(needed,qint64(target)+clip.state.duration);
                };
                for(auto i=edits.cbegin();i!=edits.cend();++i){
                    const auto &clip=s.clips[i.key()];
                    if(clip.lane && !clip.ref.ownerShot && s.tracks.value(clip.lane).synched)
                        consider(clip,i->start);
                }
                for(const auto &lane:s.tracks)if(lane.synched && lane.kind!=1)
                    for(const auto &clip:lane.elements)if(!clip.ref.ownerShot && starts.contains(clip.id))
                        consider(clip,starts.value(clip.id));
                if(needed>end){
                    if(TrackOwners(doc).timing[tf]!=1)throw std::runtime_error("The movie time frame is shared.");
                    const int duration=ClipPaste::movieLength(doc,tf,int(begin),needed-end,true,false);
                    DmxWriter out;out.import(doc,after);
                    out.setTick(doc,tf,tf,"duration",duration);
                    after=out.encode();
                }
                int count=0;
                error=SessionFile::encodeOverrides(before,count,copies);
                if(error.isEmpty()){
                    QScopedValueRollback<int> restore(s.playEnd);
                    if(s.playEnd==s.count)s.playEnd=ClipHistory::length(after);
                    error=SessionFile::encodeOverrides(after,count,copies);
                }
                if(error.isEmpty())error=finishStructure(step,before,after,frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
    void moveSoundsToTrack(int index,int lane){
        if(movie || openRequested || index<0 || index>=s.clips.size() || !s.tracks.contains(lane))return;
        moveTrackItems(s.clips[index],lane);
    }
    void moveTrackItems(Clip clip,int lane){
        if(movie || openRequested || !clip.lane || clip.lane==lane || !s.tracks.contains(lane))return;
        const auto src=s.tracks.constFind(clip.lane);
        const auto dest=s.tracks.value(lane);
        if(src==s.tracks.cend() || dest.kind!=src->kind)return;
        const auto &clips=dest.kind==1?s.clips:src->elements;
        QMap<QString,SoundTransfer::Placement> items;
        for(const auto &c:clips)if(c.lane==clip.lane && timeline->hasClip(c.id)){
            SoundTransfer::Placement placement;
            if(!SoundTransfer::placement(c,dest.binding.base,placement)){
                QMessageBox::warning(this,tr("Move Clips"),tr("The selected clips must fit within both tracks' shot boundaries and time scales."));
                return;
            }
            items.insert(c.id,placement);
        }
        // GetClips_192860: a clip move takes only the pressed track's
        // selected clips. The live selection narrows only when the step
        // applies, so a refused move keeps it and undo restores it all.
        const QStringList moved=dest.kind==1?timeline->clipIds:timeline->laneSelection(clip.lane);
        if(!items.contains(clip.id) || (dest.kind!=1 && items.size()!=moved.size()))return;
        pause();
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;step.label=(dest.kind==1?tr("Move Sounds to %1"):items.size()>1?tr("Move Clips to %1"):tr("Move Clip to %1")).arg(dest.name);
            step.from.trackFocus=clip.trackId;step.to.trackFocus=dest.id;
            step.from.frame=s.frame;step.from.selection=step.to.selection=clip.id;
            step.from.selectedClips=timeline->clipIds;step.to.selectedClips=moved;
            if(dest.kind==1)step.to.selectedClips.erase(std::remove_if(step.to.selectedClips.begin(),step.to.selectedClips.end(),
                [&](const QString &id){return !items.contains(id);}),step.to.selectedClips.end());
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                auto after=SoundTransfer::move(before,clip.trackId,dest.id,items,dest.kind);
                error=finishTrackStructure(step,before,after,copies,s.frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,tr("Move Clips"),error);
    }
    // One-shot undo name for the next applyStructure (browserAddShot uses
    // retail AddNewFilmClipToSequence's "Add New Film Clip To Sequence").
    QString structureLabel;
    QString applyStructure(int index,int op,int frames){
        using namespace ClipHistory;
        const QString labelOverride=std::exchange(structureLabel,QString());
        if(index<0 || index>=s.clips.size() || movie || openRequested || op<1 || op>8)return tr("Select a clip first.");
        const Clip c=s.clips[index];
        if(op==1 || op==7)return tr("Use Blade from the Clip Editor.");
        if(c.lane && op!=2)return tr("Select a picture clip.");
        if(op==4 || op==5)if(frames<=0)return tr("Enter a positive duration.");
        static const char *labels[]={"","Split Clips","Delete Clip","Ripple Delete Shot",
            "Insert Shot Before","Insert Shot After","Duplicate Shot","Split Clips","Bake Time Offset"};
        ClipHistory::Change step;step.label=labelOverride.isEmpty()?tr(labels[op]):labelOverride;
        int privateCount=0;
        QByteArray before,after;
        QMap<int,int> copies;
        QString error=renderBase(after,nullptr,copies);
        if(!error.isEmpty())return error;
        before=after;
        error=SessionFile::encodeOverrides(before,privateCount,copies);
        if(!error.isEmpty())return error;
        step.from.frame=s.frame;step.from.selection=c.id;
        if(cleanProject())step.from.generation=journal.generation;
        int frame=s.frame;
        if(op==2 || op==3){
            after=before;
            error=deleteClipData(after,c,op==3);
            frame=c.begin;
        }else{
            if(op==8){
                error=bakeSplit(after,c,copies);step.to.selection=c.id;
            }else{
                error=insertShot(after,c,op==4,op==6,frames,copies);
                frame=op==4?c.begin:c.end;
            }
            if(!error.isEmpty())return error;
            const int oldEnd=s.playEnd;
            if(oldEnd==s.count)s.playEnd=length(after);
            error=SessionFile::encodeOverrides(after,privateCount,copies);
            s.playEnd=oldEnd;
        }
        if(!error.isEmpty())return error;
        return finishStructure(step,before,after,frame);
    }
    QString finishStructure(ClipHistory::Change &step,const QByteArray &before,const QByteArray &after,int frame){
        using namespace ClipHistory;
        QString map;QString error=SessionFile::validate(after,map);
        if(!error.isEmpty())return error;
        int count=length(after);
        if(count<1 || !SessionMaps::valid(map))return tr("The edited session has no playable map or duration.");
        step.to.frame=qBound(0,frame,count-1);structureCount=count;
        // Re-encoding an unchanged session may allocate new element IDs.
        // Reuse the loaded file when all local edits have been undone.
        if(!history.index() && journal.floor.file && !loadedAdjustments)
            step.from.file=journal.floor.file,step.from.hash=journal.floor.hash;
        else if(!history.index() && !loadedAdjustments && journal.basis.file && journal.basis.hash==s.fingerprint)
            step.from.file=journal.basis.file,step.from.hash=journal.basis.hash;
        else if(!step.from.put(before))return tr("Could not store the pre-edit session for undo.");
        if(!step.to.put(after))return tr("Could not store the edited session.");
        journal.pending.localOperations=qMax(1,appliedOperations());
        if(!journal.floor.file && !journal.basis.file && history.index()>0 && !loadedAdjustments){
            // Preserve pre-existing edits as one undoable block. Never
            // substitute an externally modified file for the loaded basis.
            SessionFile::Loaded original;
            if(SessionFile::readSource(s.basePath,original) && original.hash==s.fingerprint){
                auto &initial=journal.pending.initial;
                initial.frame=s.frame;
                initial.selection=step.from.selection;
                if(!initial.put(original.data))return tr("Could not store the original session for undo.");
            }
        }
        scheduleStructure(1,step);return {};
    }
