    QMap<QString,int> auxStarts;
    int auxPressY=0;
    QStringList auxTransferIds;
    const Clip *auxById(const QString &id)const{
        if(id.isEmpty())return nullptr;
        for(auto lane=s.tracks.cbegin();lane!=s.tracks.cend();++lane)
            for(const auto &c:lane->elements)if(c.id==id)return &c;
        return nullptr;
    }
    QVector<const Clip*> selectedAux()const{
        QVector<const Clip*> items;
        for(auto lane=s.tracks.cbegin();lane!=s.tracks.cend();++lane)
            for(const auto &c:lane->elements)if(hasClip(c.id))items<<&c;
        return items;
    }
    // The active non-film clip (channel, effects or sound) and its movie
    // frames. Outside the film view retail Ctrl and Shift presses accept any
    // track clip as the anchor. x64 divergence: the batch move, nudge,
    // clipboard, delete and mute paths act on channel/effects clips only, so
    // a sound anchor only bounds a Shift range here and selections never mix
    // sound clips with channel or effects clips.
    bool auxAnchor(int &lane,double &first,double &last)const{
        if(clipIds.isEmpty())return false;
        if(const Clip *a=auxById(clipIds.last())){
            lane=a->lane;first=clipEdgeFrame(*a,a->state.start);last=clipEdgeFrame(*a,a->state.end());
            return true;
        }
        const int i=clipIndexOf(clipIds.last());
        if(i<0 || !s.clips[i].lane)return false;
        lane=s.clips[i].lane;first=s.clips[i].begin;last=s.clips[i].end;
        return true;
    }
    void selectAuxPress(const Clip &c,Qt::KeyboardModifiers mods){
        pendingToggle=pendingSingle=false;
        int anchorLane=-1;double anchorFirst=0,anchorLast=0;
        const bool anchor=auxAnchor(anchorLane,anchorFirst,anchorLast);
        if(mods==Qt::ControlModifier && anchor && auxById(clipIds.last())){
            if(hasClip(c.id))pendingToggle=true;
            else{auto ids=clipIds;ids<<c.id;setClipIds(ids);}
        }else if(mods==Qt::ShiftModifier && anchor){
            // SelectRange 0x188930 (clipsview_selrange_r11.cpp), non-film
            // branch: every clip on the visible tracks between both clips
            // inside their joint time range. Retail includes sound rows; x64
            // skips them (see auxAnchor) so the batch commands can act.
            QVector<int> lanes;
            for(const auto &row:laneRows())if(row.lane>0)lanes<<row.lane;
            int a=lanes.indexOf(anchorLane),b=lanes.indexOf(c.lane);
            if(a>b)qSwap(a,b);
            // Sound rows store whole frames; allow for rounded tick edges.
            const double slack=1e-3;
            const auto left=qMin(anchorFirst,clipEdgeFrame(c,c.state.start))-slack;
            const auto right=qMax(anchorLast,clipEdgeFrame(c,c.state.end()))+slack;
            QStringList ids;
            if(a>=0)for(int n=a;n<=b;++n){
                auto lane=s.tracks.constFind(lanes[n]);
                if(lane==s.tracks.cend() || lane->kind==1)continue;
                for(const auto &v:lane->elements)if(v.id!=c.id && clipEdgeFrame(v,v.state.start)>=left &&
                    clipEdgeFrame(v,v.state.end())<=right)ids<<v.id;
            }
            ids<<c.id;setClipIds(ids);
        }else if(!hasClip(c.id))setClipIds({c.id});
        else pendingSingle=!mods;
    }
    void selectAuxTrack(int lane,int side,int frame,bool allOfKind){
        auto source=s.tracks.constFind(lane);
        if(source==s.tracks.cend())return;
        QStringList ids;
        for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it){
            if(allOfKind?it->kind!=source->kind:it.key()!=lane)continue;
            for(const auto &c:it->elements)
                if(!side || (side<0?clipEdgeFrame(c,c.state.end())<=frame:clipEdgeFrame(c,c.state.start)>=frame))ids<<c.id;
        }
        selectedMark.clear();setClipIds(ids);
    }
    // CMovieDoc::SelectInTrack (0x2a60d0) and SelectInTrackGroup (0x2ace10).
    // Each clip is compared with the head in its own parent time. Before
    // keeps clips that end strictly before the head; after keeps clips that
    // start at or after it. Retail's group scope covers every track kind in
    // the group; x64 leaves the group's sound clips out (see auxAnchor).
    void selectAuxAtHead(int lane,int side,bool group){
        auto source=s.tracks.constFind(lane);
        if(source==s.tracks.cend())return;
        const QString key=source->groupKey;
        QStringList ids;
        for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it){
            if(group?it->groupKey!=key:it.key()!=lane)continue;
            if(it->kind==1)continue;
            for(const auto &c:it->elements){
                if(!side){ids<<c.id;continue;}
                const int head=c.filmTime(s.frame);
                if(head==INT_MIN)continue;
                if(side<0?c.state.end()<head:c.state.start>=head)ids<<c.id;
            }
        }
        selectedMark.clear();setClipIds(ids);
    }
    void auxSelectionMenu(QMenu &menu,int lane,int frame){
        // SelectMenu 0x1701c0 (selectmenu_r12.cpp) for channel and effects
        // tracks: the track, its track group, all clips, then scratch sounds,
        // labelled with the head in seconds. Retail uses the head, not the
        // pointer, so the clicked frame is unused.
        Q_UNUSED(frame);
        auto sub=menu.addMenu(tr("Select"));
        const QString time=QString::number(s.fps>0?s.frame/s.fps:0.,'f',3);
        QString trackName=s.tracks.value(lane).name;
        if(trackName.isEmpty())trackName=tr("unnamed");
        auto entry=[&](QString label,int side,bool group,const char *id){
            sub->addAction(label,this,[this,lane,side,group]{selectAuxAtHead(lane,side,group);})->setObjectName(id);
        };
        entry(tr("Clips in '%1' before %2").arg(trackName,time),-1,false,"SelectClipsBeforeTime");
        entry(tr("Clips in '%1' after %2").arg(trackName,time),1,false,"SelectClipsAfterTime");
        sub->addSeparator();
        entry(tr("All Clips before %1").arg(time),-1,true,"SelectAllClipsBeforeTime");
        entry(tr("All Clips after %1").arg(time),1,true,"SelectAllClipsAfterTime");
        sub->addSeparator();
        entry(tr("All Clips"),0,true,"SelectAllClips");
        sub->addSeparator();
        // SelectScratchSoundClips 0x2acfd0 replaces the selection with the
        // track's scratch sounds; channel and effects tracks have none.
        sub->addAction(tr("Select Scratch Sound Clips"),this,[this]{selectedMark.clear();setClipIds({});})
            ->setObjectName("SelectScratchClips");
        // x64 items after the retail block, independent of the head.
        sub->addSeparator();
        sub->addAction(tr("All Clips on Track"),this,[this,lane]{selectAuxTrack(lane,0,0,false);});
        sub->addAction(s.tracks.value(lane).kind==0?tr("Select All Channel Clips"):tr("Select All Effects Clips"),
                       this,[this,lane]{selectAuxTrack(lane,0,0,true);});
    }
    QMap<QString,int> auxGroupStarts(const Clip &anchor,int target)const{
        auto items=selectedAux();
        if(items.size()!=clipIds.size())return {};
        auto moves=movePlacementGroup(anchor,target,items,false);
        QMap<QString,int> starts;
        if(moves.isEmpty())return starts;
        for(int i=0;i<items.size();++i)starts.insert(items[i]->id,moves.value(i,items[i]->state).start);
        return starts;
    }
    QMap<QString,int> auxGroupOffsets(const Clip &anchor,int target,int movieTarget)const{
        const auto items=selectedAux();
        if(items.size()!=clipIds.size() || target==INT_MIN)return {};
        const int origin=anchor.ref.global(anchor.ref.film,anchor.state.start);
        if(origin==INT_MIN || movieTarget==origin)return {};
        QMap<const void*,qint64> shifts;
        shifts.insert(anchor.ref.film,qint64(target)-anchor.state.start);
        QMap<QString,int> offsets;
        bool changed=false;
        for(const auto *clip:items){
            const auto &ref=clip->ref;
            if(!shifts.contains(ref.film)){
                const int from=ref.tick(ref.film,origin);
                const int to=ref.tick(ref.film,movieTarget);
                if(from==INT_MIN || to==INT_MIN)return {};
                shifts.insert(ref.film,qint64(to)-from);
            }
            const qint64 offset=qint64(clip->state.offset)-shifts.value(ref.film);
            if(!SessionFile::validAuxSlipOffset(*clip,offset))return {};
            offsets.insert(clip->id,int(offset));
            changed|=offset!=clip->state.offset;
        }
        if(!changed)offsets.clear();
        return offsets;
    }
    void bumpAux(int step){
        if(clipIds.isEmpty() || !batchAux)return;
        auto c=auxById(clipIds.last());if(!c)return;
        const int frame=c->frameAt(c->state.start);
        const qint64 target=qint64(c->state.start)+c->filmTime(frame+step)-c->filmTime(frame);
        if(target<=-INT_MAX || target>=INT_MAX)return;
        auto starts=auxGroupStarts(*c,int(target));
        if(starts.isEmpty())return;
        // Unk_00181ab0/00181ba0: one scope for every selected clip.
        auxUndoLabel=step<0?tr("Bump Clip Back 1 Frame"):tr("Bump Clip Forward 1 Frame");
        batchAux("move",starts,false);
        auxUndoLabel.clear();
    }
