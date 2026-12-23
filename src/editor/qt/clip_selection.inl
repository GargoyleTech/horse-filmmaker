// CQTimelineTrackClipsView::SelectOnPress (0x188c50) and SelectRange
// (0x188930). The active clip is the tail, including after a Ctrl toggle.
    QStringList clipIds;
    QSet<QString> clipSet;
    bool pendingToggle=false,pendingSingle=false,clipDragged=false;
    std::function<void()> selectionChangedInClips;
    std::function<void(QStringList,bool)> deleteSelectedClips,replaceShots;
    std::function<void(QStringList,int)> deletePicture;
    std::function<void(QStringList,QByteArray)> editClipLabels,editClipTiming,editClipEffects;
    std::function<void(QStringList)> addToBin;
    std::function<void(QMenu&,QStringList)> thumbnailActions;
    std::function<void(QMenu&,QStringList)> shotLevelActions;   // Change Shot Level
    std::function<void(QString)> activateMovie;
    std::function<void(QStringList,bool)> exportClips;
    std::function<bool(QPoint)> overMovieView;
    QString selectedFilm()const{
        QString film;
        for(const auto &c:s.clips)if(!c.lane && hasClip(c.id)){
            if(!film.isEmpty())return {};
            film=c.id;
        }
        return film;
    }
    std::function<void(QString,int)> exportPart;
    void partAction(QMenu &menu,int command,QString id={}){
        auto a=menu.addAction(clipBindings.caption(command));
        a->setObjectName(clipBindings.actions.at(command)->objectName());
        connect(a,&QAction::triggered,this,[this,id,command]{if(exportPart)exportPart(id,command);});
    }
    void runClipProperty(int command){
        if(command>=ClipBindings::ExportSequence){
            if(!exportPart)return;
            if(command==ClipBindings::ExportSequence){exportPart({},command);return;}
            auto pos=mapFromGlobal(QCursor::pos());
            int lane=rect().contains(pos)?laneAt(pos.y()):-1;
            auto group=rect().contains(pos)?groupRowAt(pos.y()):QString();
            if(command==ClipBindings::ExportGroup && !group.isEmpty()){exportPart(group,command);return;}
            if(lane<0 && !clipIds.isEmpty()){
                int index=clipSelection();
                const auto *clip=index>=0?&s.clips.at(index):auxById(clipIds.last());
                if(clip)lane=clip->lane;
            }
            if(lane<0)return;
            if(!lane)exportPart(command==ClipBindings::ExportGroup?s.pictureGroupId:QString(),command);
            else if(s.tracks.contains(lane)){
                const auto &track=s.tracks[lane];
                exportPart(command==ClipBindings::ExportGroup?track.groupKey:track.id,command);
            }
            return;
        }
        if(clipIds.isEmpty())return;
        if(command==ClipBindings::ExportFilm || command==ClipBindings::ExportSound){
            if(exportClips)exportClips(clipIds,command==ClipBindings::ExportSound);
            return;
        }
        if(command==ClipBindings::Preview){
            int index=selectedSoundIndex();
            if(index>=0 && soundCommand)soundCommand(index,"preview");
            return;
        }
        if(command==ClipBindings::SetActiveMovie){
            const auto id=selectedFilm();
            if(activateMovie && !id.isEmpty())activateMovie(id);
            return;
        }
        auto op=clipBindings.actions.at(command)->data().toByteArray();
        if(command<=ClipBindings::SetClipText){
            if(editClipLabels)editClipLabels(clipIds,op);
        }else if(command<=ClipBindings::BakeTimeOffset){
            if(editClipTiming)editClipTiming(clipIds,op);
        }else if(command<=ClipBindings::SetFadeTimes){
            if(command!=ClipBindings::SetFadeTimes &&
               std::none_of(s.clips.cbegin(),s.clips.cend(),[this](const Clip &c){return !c.lane && hasClip(c.id);}))return;
            if(editClipEffects)editClipEffects(clipIds,op);
        }else{
            int index=selectedSoundIndex();
            if(index<0 || !soundCommand)return;
            if((command==ClipBindings::AuditionFile || command==ClipBindings::OpenInExplorer) && selectedSoundCount()!=1)return;
            soundCommand(index,QString::fromLatin1(op));
        }
    }
    void clipPropertyAction(QMenu &menu,int command,bool enabled=true){
        auto action=menu.addAction(clipBindings.caption(command));
        action->setEnabled(enabled && !clipIds.isEmpty());
        if(command==ClipBindings::SetActiveMovie){
            const auto tip=tr("Make this clip the saved session root and clear the current clip stack.");
            action->setStatusTip(tip);action->setToolTip(tip);
            menu.setToolTipsVisible(true);
        }
        connect(action,&QAction::triggered,this,[this,command,ids=clipIds]{
            if(ids==clipIds)runClipProperty(command);
        });
    }
    bool showWaveOnSelect=true;
    std::function<void(int,QString)> soundCommand;
    std::function<void(QStringList)> soundXML;
    // Selected sound clip IDs to cleanTimeline(ids,"sequence"); wired by Editor.
    std::function<void(QStringList)> soundsToSequence;
    // GetSelectedSoundClipCount 0x16b7b0: only sound clips count, so a shot
    // selected next to one sound keeps Play Sound and Open in Explorer.
    int selectedSoundCount()const{
        int count=0;
        for(const auto &id:clipIds){
            int i=clipIndexOf(id);
            if(i>=0 && s.clips.at(i).lane)++count;
        }
        return count;
    }
    int selectedSoundIndex()const{
        for(auto it=clipIds.crbegin();it!=clipIds.crend();++it){
            int i=clipIndexOf(*it);
            if(i>=0 && s.clips.at(i).lane)return i;
        }
        return -1;
    }
    std::function<void(QStringList,QByteArray)> filmCleanup;
    bool hasClip(const QString &id)const{return clipSet.contains(id);}
    void clearClipMark(){selectedMark.clear();update();}
    int clipIndexOf(const QString &id)const{
        if(!id.isEmpty())for(int i=0;i<s.clips.size();++i)if(s.clips[i].id==id)return i;
        return -1;
    }
    int clipSelection()const{return clipIds.isEmpty()?-1:clipIndexOf(clipIds.last());}
    void setClipIds(QStringList ids){
        ids.removeAll(QString());ids.removeDuplicates();
        if(ids.size()==1){
            int i=clipIndexOf(ids.first());
            const Clip *c=i>=0?&s.clips.at(i):auxById(ids.first());
            if(!c || !inClipLane(c->lane))ids.clear();
        }else if(!ids.isEmpty()){
            // Range and Select All can span thousands of clips. Preserve anchor
            // order while pruning IDs outside the active movie or shot.
            QSet<QString> allowed;
            for(const auto &c:s.clips)if(inClipLane(c.lane))allowed.insert(c.id);
            for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)
                if(inClipGroup(it->groupKey))for(const auto &c:it->elements)allowed.insert(c.id);
            ids.erase(std::remove_if(ids.begin(),ids.end(),[&](const QString &id){
                return !allowed.contains(id);
            }),ids.end());
        }
        if(ids==clipIds)return;
        clipIds=ids;clipSet=QSet<QString>(ids.cbegin(),ids.cend());
        if(selectionChangedInClips)selectionChangedInClips();
        update();
    }
    void selectClipRange(int anchor,int target){
        const auto &a=s.clips[anchor],&b=s.clips[target];
        if(bool(a.lane)!=bool(b.lane)){setClipIds({b.id});return;}
        QSet<int> lanes;
        if(!a.lane)lanes.insert(0);
        else{
            QList<int> visible;
            for(auto row:laneRows())if(row.lane>0)visible<<row.lane;
            int from=visible.indexOf(a.lane),to=visible.indexOf(b.lane);
            if(from>to)qSwap(from,to);
            if(from>=0)for(int j=from;j<=to;++j)lanes.insert(visible[j]);
        }
        QStringList ids;
        for(const auto &c:s.clips)if(lanes.contains(c.lane) && c.id!=b.id &&
            c.begin>=qMin(a.begin,b.begin) && c.end<=qMax(a.end,b.end))ids<<c.id;
        ids<<b.id;setClipIds(ids);
    }
    void selectClipPress(int i,Qt::KeyboardModifiers mods){
        const auto &c=s.clips[i];int anchor=clipSelection();
        pendingSingle=pendingToggle=clipDragged=false;
        const auto keys=mods&(Qt::ControlModifier|Qt::ShiftModifier|Qt::AltModifier);
        if(keys==Qt::ControlModifier){
            if(hasClip(c.id))pendingToggle=true;
            else if(anchor>=0 && bool(c.lane)==bool(s.clips[anchor].lane)){
                auto ids=clipIds;ids<<c.id;setClipIds(ids);
            }else setClipIds({c.id});
        }else if(keys==Qt::ShiftModifier && anchor>=0)selectClipRange(anchor,i);
        else if(!hasClip(c.id))setClipIds({c.id});
        else pendingSingle=!keys;
    }
    void selectTrackClips(int lane,int side,int groupLane=-1){
        QStringList ids;
        for(const auto &c:s.clips)if(inClipLane(c.lane) && (lane<0?bool(c.lane):c.lane==lane) &&
            (groupLane<0 || s.tracks.value(c.lane).groupKey==s.tracks.value(groupLane).groupKey) &&
            (side==0 || (side<0?c.end<s.frame:c.begin>=s.frame)))ids<<c.id;
        selectedMark.clear();setClipIds(ids);
    }
    // CQTimelineTrackClipsView::mousePressEvent (0x188e40) checks the W key
    // (IsKeyPressed 0x6a1820) before starting a film strip drag. Read the
    // physical key because the pointer may be over an unfocused timeline.
    bool selectRightKeyHeld()const{
        return QApplication::activeWindow() && (::GetAsyncKeyState('W')&0x8000);
    }
    // InitCursors 0x172000 and GetDragCursor 0x168860: Shift selects within
    // the track, otherwise within the whole track group.
    QCursor selectRightCursor(bool trackOnly)const{
        static const QPixmap single("tools:images/cursors/sfm_select_after.png");
        static const QPixmap multi("tools:images/cursors/sfm_multiselect_after.png");
        const QPixmap &pix=trackOnly?single:multi;
        return pix.isNull()?QCursor(Qt::PointingHandCursor):QCursor(pix);
    }
    // SelectClipsToTheRight 0x16e830: clear the selection, then select every
    // clip that starts at or after the pointer time on the track (Shift) or
    // the track group, skipping collapsed tracks (DMESKIP_INVISIBLE).
    void selectClipsRight(int px,int lane,bool trackOnly){
        const double t=left+double(px-timeOrigin())*span/timeWidth();
        const QString group=lane?s.tracks.value(lane).groupKey:QString();
        auto inScope=[&](int l){
            if(trackOnly || !lane)return l==lane;
            return l>0 && s.tracks.value(l).groupKey==group;
        };
        QStringList ids;
        for(const auto &c:s.clips)
            if(inClipLane(c.lane) && inScope(c.lane) && !(c.lane && s.tracks.value(c.lane).collapsed) &&
               clipEdgeFrame(c,c.state.start)>=t)ids<<c.id;
        for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)
            if(inScope(it.key()) && !it->collapsed && inClipGroup(it->groupKey))
                for(const auto &c:it->elements)if(c.frameAt(c.state.start)>=t)ids<<c.id;
        selectedMark.clear();setClipIds(ids);update();
    }
    // CMoveFilmStripTimelineOperation (0x196de0, 0x196f30): a left drag on
    // empty track space slides the strip under the head. Redo forces the
    // head lock, so the head keeps its screen position and time moves
    // opposite to the pointer. The x64 strip keeps a click without movement
    // as a seek. The constructor pauses playback. OnMouseUp 0x196d50 throws:
    // with the head locked, a gesture under 500 ms and Shift up, it starts
    // playback at the velocity of the last 100 ms of samples (AddSample
    // 0x196eb0, GetVelocity 0x196cc0), or pauses when that is zero.
    // filmStripThrow takes a shuttle rate in eighths of real time; 0 pauses.
    std::function<void(int)> filmStripThrow;
    bool stripDrag=false,stripMoved=false;
    int stripX=0,stripFrame=0,stripLeft=0;
    QElapsedTimer stripClock;
    QVector<QPair<qint64,int>> stripSamples;
    void startFilmStrip(int px){
        if(filmStripThrow)filmStripThrow(0);
        stripDrag=true;stripMoved=false;stripX=px;stripFrame=s.frame;stripLeft=left;
        stripClock.start();stripSamples.clear();
        setCursor(Qt::ClosedHandCursor);
    }
    int filmStripThrowRate()const{
        if(stripSamples.size()<2 || s.fps<=0 || timeWidth()<=0)return 0;
        const auto &first=stripSamples.first(),&last=stripSamples.last();
        const double seconds=(last.first-first.first)*0.001;
        if(seconds<=0)return 0;
        // Movie seconds per real second: pixels per second over pixels per movie second.
        const double velocity=-(last.second-first.second)/seconds*double(span)/timeWidth()/s.fps;
        return qBound(-64,qRound(velocity*8),64);
    }
    void moveFilmStrip(int px){
        if(!stripDrag || s.count<=0)return;
        const qint64 now=stripClock.elapsed();
        stripSamples.append({now,px});
        while(stripSamples.size()>1 && stripSamples.first().first<now-100)stripSamples.removeFirst();
        if(!stripMoved && qAbs(px-stripX)<=2)return;
        stripMoved=true;
        const int target=qBound(0,stripFrame-qRound(double(px-stripX)*span/timeWidth()),s.count-1);
        if(target!=s.frame)emit seek(target);
        left=qBound(1-span,stripLeft+s.frame-stripFrame,s.count-1);
        update();
    }
    void finishFilmStrip(int px,bool cancel=false){
        if(!stripDrag)return;
        const bool moved=stripMoved;
        stripDrag=stripMoved=false;
        unsetCursor();
        if(!moved && !cancel)emit seek(at(px));
        if(moved && !cancel && locked && stripClock.elapsed()<500 &&
           !(QGuiApplication::keyboardModifiers()&Qt::ShiftModifier) && filmStripThrow){
            // Sample the release too, so a pointer held still before
            // release trims the stale movement out of the 100 ms window.
            const qint64 now=stripClock.elapsed();
            stripSamples.append({now,px});
            while(stripSamples.size()>1 && stripSamples.first().first<now-100)stripSamples.removeFirst();
            filmStripThrow(filmStripThrowRate());
        }
        stripSamples.clear();
        update();
    }
    // CQTimelineTrackClipsView::mouseMoveEvent 0x189170 hands the selected
    // clips to QDrag as a data-ref list (CQDmDataRefMimeData). x64 clip
    // gestures stay internal until the pointer leaves the Clip Editor; then
    // the selection becomes an in-process element drag: every clip GUID in
    // x-sfm-clip-bin-links, and x-sfm-element-ref for one clip, which the
    // Element Viewer, its root button and the timeline shot drop accept.
    // Retail refuses a selection that mixes film clips with other clips.
    // A single shot dropped on the movie view still becomes the active
    // movie (the retail TargetMoveAction branch, SetCurrentMovie).
    bool dragClipsOut(QMouseEvent *e){
        if(dragClip<0 || dragClip>=s.clips.size() || !clipDragged || action!=MoveClip || trackDrag)return false;
        if(!(e->buttons()&Qt::LeftButton) || rect().adjusted(-8,-8,8,8).contains(e->pos()))return false;
        // Overshooting the edge keeps the internal move (it clamps and commits
        // on release); hand off only over another widget that takes drops.
        // The movie view keeps the release branch (SetActiveMovie).
        const QPoint global=e->globalPosition().toPoint();
        if(overMovieView && overMovieView(global))return false;
        QWidget *target=QApplication::widgetAt(global);
        while(target && !target->acceptDrops() && !target->isWindow())target=target->parentWidget();
        if(!target || !target->acceptDrops() || target==this || isAncestorOf(target))return false;
        const Clip causing=s.clips[dragClip];
        QStringList ids=clipIds;
        if(!ids.contains(causing.id))ids={causing.id};
        int shots=0;
        QByteArray raw;
        for(const auto &id:ids){
            const int i=clipIndexOf(id);
            const Clip *c=i>=0?&s.clips.at(i):auxById(id);
            if(!c)continue;
            if(!c->lane)++shots;
            const QByteArray bytes=QByteArray::fromHex(id.toLatin1());
            if(bytes.size()==16 && bytes.toHex()==id.toLatin1().toLower())raw+=bytes;
        }
        if(raw.isEmpty() || (shots && shots!=ids.size()))return false;
        const QPoint press(clipX,clipY);
        int top=0;laneAt(clipY,&top);
        const QRect source=clipRect(causing,top,clipEdgeFrame(causing,causing.state.start),
                                    clipEdgeFrame(causing,causing.state.end())).intersected(rect());
        const bool singleShot=ids.size()==1 && !causing.lane;
        cancelClipGesture();
        auto mime=new QMimeData;
        mime->setData("application/x-sfm-clip-bin-links",raw);
        if(raw.size()==16)mime->setData("application/x-sfm-element-ref",raw);
        mime->setData("application/x-sfm-original-event-x",QByteArray::number(press.x()));
        mime->setData("application/x-sfm-original-event-y",QByteArray::number(press.y()));
        QDrag drag(this);
        drag.setMimeData(mime);
        if(!source.isEmpty()){
            drag.setPixmap(grab(source));
            drag.setHotSpot(press-source.topLeft());
        }
        const auto result=drag.exec(Qt::CopyAction|Qt::MoveAction|Qt::LinkAction,Qt::LinkAction);
        if(result==Qt::IgnoreAction && singleShot && clipIds.size()==1 && clipIds.first()==causing.id &&
           overMovieView && overMovieView(QCursor::pos()))
            runClipProperty(ClipBindings::SetActiveMovie);
        return true;
    }
    QMenu *clipSelectionMenu(QMenu &menu,int lane){
        // SelectMenu 0x1701c0 (selectmenu_r12.cpp): the track, its track
        // group, all clips, then scratch sounds, labelled with head seconds.
        auto sub=menu.addMenu(tr("Select"));
        auto entry=[&](QString name,int track,int side,const char *id){
            sub->addAction(name,this,[this,track,side,lane]{selectTrackClips(track,side,track<0?lane:-1);})->setObjectName(id);
        };
        const QString time=QString::number(s.fps>0?s.frame/s.fps:0.,'f',3);
        QString trackName=lane?s.tracks.value(lane).name:s.pictureName;
        if(trackName.isEmpty())trackName=lane?tr("unnamed"):tr("Film");
        // The film group holds only the film track; sound groups scope by lane.
        const int group=lane?-1:0;
        entry(tr("Clips in '%1' before %2").arg(trackName,time),lane,-1,"SelectInTrackBefore");
        entry(tr("Clips in '%1' after %2").arg(trackName,time),lane,1,"SelectInTrackAfter");
        sub->addSeparator();
        entry(tr("All Clips before %1").arg(time),group,-1,"SelectInTrackGroupBefore");
        entry(tr("All Clips after %1").arg(time),group,1,"SelectInTrackGroupAfter");
        sub->addSeparator();
        entry(tr("All Clips"),group,0,"SelectAllInTrackGroup");
        sub->addSeparator();
        auto scratch=sub->addAction(tr("Select Scratch Sound Clips"),this,[this,lane]{
            QStringList ids;
            for(const auto &c:s.clips)if(c.lane==lane && c.wave.contains("sfm_scratch",Qt::CaseInsensitive))ids<<c.id;
            selectedMark.clear();setClipIds(ids);
        });
        scratch->setObjectName("SelectScratchSoundClips");
        scratch->setEnabled(lane>0);
        // x64: the whole track regardless of the head.
        if(lane){sub->addSeparator();entry(tr("All Clips on Track"),lane,0,"SelectAllInTrack");}
        return sub;
    }
    // Keep adjacent cuts sample-exact by applying one tick delta per parent.
    // Clamp to the nearest unselected shot or parent boundary as a group.
    ClipChanges movePlacementGroup(const Clip &ref,int target,const QVector<const Clip*> &items,bool fullFrame)const{
        const int origin=ref.ref.global(ref.ref.film,ref.state.start);
        const qint64 distanceTicks=qint64(ref.ref.global(ref.ref.film,target))-origin;
        if(!distanceTicks)return {};
        auto propose=[&](qint64 distance,ClipChanges &changes){
            QMap<const void*,qint64> shifts;
            // Anchor the selected parent on the actual grabbed tick even if
            // its time scale prevents an exact round trip through movie time.
            shifts[ref.ref.film]=qint64(distance==distanceTicks?target:
                ref.ref.tick(ref.ref.film,int(origin+distance)))-ref.state.start;
            for(int i=0;i<items.size();++i){
                const auto &c=*items[i];auto a=c.state;
                if(!shifts.contains(c.ref.film))
                    shifts[c.ref.film]=qint64(c.ref.tick(c.ref.film,int(origin+distance)))-c.ref.tick(c.ref.film,origin);
                int lo=c.filmTime(0),hi=c.filmTime(s.count);
                if(auto owner=soundOwner(c.ref)){
                    lo=c.filmTime(qMax(0,owner->begin));hi=c.filmTime(qMin(s.count,owner->end));
                }
                if(!c.lane)for(const auto &other:s.clips){
                    if(other.trackId!=c.trackId || hasClip(other.id))continue;
                    if(other.state.end()<=a.start)lo=qMax(lo,other.state.end());
                    if(other.state.start>=a.end())hi=qMin(hi,other.state.start);
                }
                const qint64 delta=shifts.value(c.ref.film);
                if(qint64(a.start)+delta<qMin(a.start,lo) || qint64(a.end())+delta>qMax(a.end(),hi))return false;
                a.start=int(a.start+delta);
                if(fullFrame && c.frameAt(a.start)>=c.frameAt(a.end()))return false;
                if(delta)changes.insert(i,a);
            }
            return true;
        };
        ClipChanges requested;
        if(propose(distanceTicks,requested))return requested;
        qint64 low=0,high=qAbs(distanceTicks);
        ClipChanges best;
        while(low<high){
            qint64 mid=low+(high-low+1)/2;ClipChanges attempt;
            if(propose(distanceTicks<0?-mid:mid,attempt)){best=attempt;low=mid;}
            else high=mid-1;
        }
        return best;
    }
    ClipChanges moveClipGroupTicks(int anchor,int target)const{
        if(anchor<0 || anchor>=s.clips.size())return {};
        QVector<int> indices;
        QVector<const Clip*> items;
        for(int i=0;i<s.clips.size();++i)if(hasClip(s.clips[i].id)){
            indices<<i;items<<&s.clips.at(i);
        }
        if(indices.size()!=clipIds.size())return {};
        auto moved=movePlacementGroup(s.clips.at(anchor),target,items,true);
        ClipChanges result;
        for(auto i=moved.cbegin();i!=moved.cend();++i)result.insert(indices[i.key()],i.value());
        return result;
    }
    ClipChanges moveClipGroup(int frames)const{
        int i=clipSelection();if(i<0 || !frames)return {};
        const auto &c=s.clips[i];
        qint64 target=qint64(c.state.start)+c.filmTime(c.begin+frames)-c.filmTime(c.begin);
        return target<=-INT_MAX || target>=INT_MAX?ClipChanges():moveClipGroupTicks(i,int(target));
    }
