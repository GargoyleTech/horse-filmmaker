    // Retail CQTimelineEditor::ZoomIntoClip (0x173ad0). The host reads
    // the movie and its direct film children. Keep navigation by GUID so
    // a structural reload cannot leave a clip pointer in the return path.
    struct ClipLevel {
        QString id;
        int left=0,span=0,scroll=0;
    };
    QList<ClipLevel> clipLevels;
    std::function<void()> clipLevelChanged;
    bool insideClip()const{return !clipLevels.isEmpty();}
    QAction *visibilityAction=nullptr;
    bool showShotTracks=false,showHiddenGroups=false;
    QMap<QString,bool> previewVisibility;
    QMap<QString,QString> previewGroupNames;
    QString pictureLabel()const{
        return previewGroupNames.value(s.pictureGroupId,s.pictureName.isEmpty() || s.pictureName=="subClipTrackGroup"?tr("Picture"):s.pictureName);
    }
    QString clipParent()const{
        if(insideClip())return clipLevels.last().id;
        return s.trackHost.filmId?clipGuid(s.trackHost.filmId):QString();
    }
    int trackScrollPosition()const{return clipScroll->value();}
    void restoreTrackScroll(int pos){updateClipScroll();clipScroll->setValue(pos);update();}
    void refreshTrackVisibility(){
        cancelClipGesture();
        setClipIds(clipIds);
        updateClipScroll();update();
    }
    bool inClipGroup(const QString &key)const{
        auto g=s.timelineGroups.constFind(key);
        // Unsaved Sound and Narration groups are attached directly to the movie.
        if(g==s.timelineGroups.cend())return !insideClip() && (showHiddenGroups || previewVisibility.value(key,true));
        if(!showHiddenGroups && !previewVisibility.value(key,g->visible))return false;
        return (!insideClip() && showShotTracks) || g->parent==clipParent();
    }
    bool inClipLane(int lane)const{
        if(!lane)return !insideClip();
        auto track=s.tracks.constFind(lane);
        return track!=s.tracks.cend() && inClipGroup(track->groupKey);
    }
    int pictureHeaderHeight()const{return insideClip() || previewVisibility.value(s.pictureGroupId,s.pictureVisible) || showHiddenGroups?20:0;}
    bool showPictureRow()const{return !insideClip() && pictureHeaderHeight() && !pictureMinimized;}
    void notifyClipLevel(){
        dragMark=-1;markFocus.clear();markAnchor.clear();
        if(clipLevelChanged)clipLevelChanged();
        updateClipScroll();update();
    }
    void shotHeaderMenu(QPoint pos){
        const int i=clipIndexOf(clipParent());
        if(i<0)return;
        const Clip c=s.clips.at(i);
        emit editing();
        QMenu menu(this);
        auto up=menu.addAction(tr("Return to Parent Clip"));
        auto jump=menu.addAction(tr("Go to Source Frame..."));
        jump->setEnabled(currentMarks() && c.end>c.begin);
        auto bookmarks=menu.addAction(tr("Edit Bookmarks..."));
        auto choice=menu.exec(pos);
        if(!choice || !insideClip() || clipParent()!=c.id)return;
        if(choice==up){leaveShot();return;}
        if(choice==bookmarks){emit bookmarkList();return;}
        auto t=currentMarks();if(!t)return;
        auto source=[&](int frame){return t->tick(frame)*double(s.fps)/10000.;};
        double a=source(c.begin),b=source(c.end-1);
        if(a>b)std::swap(a,b);
        bool ok=false;
        double frame=QInputDialog::getDouble(this,tr("Go to Source Frame"),tr("Source frame"),
            qBound(a,source(s.frame),b),a,b,6,&ok);
        if(!ok || !insideClip() || clipParent()!=c.id || !(t=currentMarks()))return;
        emit seek(qBound(c.begin,t->frame(qRound(frame*10000./s.fps)),c.end-1));
        reveal();
    }
    void enterShot(int i){
        if(mode || insideClip() || i<0 || i>=s.clips.size() || s.clips[i].lane)return;
        const Clip c=s.clips.at(i);
        cancelClipGesture();selectedMark.clear();
        clipLevels.append(ClipLevel{c.id,left,span,clipScroll->value()});
        setClipIds({});
        QString firstGroup;
        bool open=false;
        for(const auto &key:s.groupOrder)if(inClipGroup(key)){
            if(firstGroup.isEmpty())firstGroup=key;
            if(!groupMinimized.contains(key))open=true;
        }
        if(!open && !firstGroup.isEmpty())groupMinimized.remove(firstGroup);
        clipScroll->setValue(0);
        notifyClipLevel();
        emit seek(c.begin);
        span=qBound(1,c.end-c.begin,s.count);left=qBound(0,c.begin,s.count-span);
        lastHeadFrame=s.frame;restoredClipFrame=s.frame;
        setFocus();update();
    }
    void leaveShot(){
        if(!insideClip())return;
        cancelClipGesture();selectedMark.clear();
        const auto level=clipLevels.takeLast();
        left=level.left;span=qMax(1,level.span);
        lastHeadFrame=s.frame;restoredClipFrame=s.frame;
        setClipIds(clipIndexOf(level.id)>=0?QStringList{level.id}:QStringList{});
        notifyClipLevel();
        clipScroll->setValue(level.scroll);setFocus();update();
    }
    void restoreClipLevels(const QList<ClipLevel> &levels){
        clipLevels.clear();
        for(const auto &level:levels){
            int i=clipIndexOf(level.id);
            if(i<0 || s.clips[i].lane)break;
            clipLevels.append(level);
        }
        notifyClipLevel();
    }
