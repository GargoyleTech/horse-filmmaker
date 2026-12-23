    QList<QAction*> positionActions;
    QAction *playInAction=nullptr,*playOutAction=nullptr;
    void refreshPositionActions(){
        if(!playInAction || !playOutAction)return;
        const bool clip=!timeline->mode;
        for(auto a:positionActions)a->setEnabled(clip && (!a->property("sequence").toBool() || !timeline->insideClip()));
        playInAction->setShortcut(QKeySequence(clip?"Ctrl+Alt+I":"I"));
        playOutAction->setShortcut(QKeySequence(clip?"Ctrl+Alt+O":"O"));
    }
    void installPositionActions(QMenu *edit){
        auto menu=edit->addMenu(tr("Clip Position"));
        for(bool sequence:{false,true}){
            if(sequence)menu->addSeparator();
            for(bool out:{false,true})for(bool roll:{false,true}){
                QString title=out?(roll?tr("Roll Out Position"):tr("Stick Out Position")):
                                  (roll?tr("Roll In Position"):tr("Stick In Position"));
                if(sequence)title=out?(roll?tr("Roll Out Position Sequence"):tr("Stick Out Position Sequence")):
                                      (roll?tr("Roll In Position Sequence"):tr("Stick In Position Sequence"));
                auto a=menu->addAction(title);
                a->setObjectName(QString(roll?"Roll":"Stick")+(out?"OutPosition":"InPosition")+(sequence?"Sequence":""));
                a->setProperty("sequence",sequence);a->setAutoRepeat(false);
                a->setShortcut(QKeySequence(QString(sequence?"Alt+":"")+(roll?"Shift+":"")+(out?"O":"I")));
                a->setStatusTip(roll?tr("Align the media at the playhead with this edge, preserving duration."):
                    sequence && !out?tr("Jump to the beginning of the sequence."):tr("Trim at the playhead. Later shots follow the cut."));
                connect(a,&QAction::triggered,this,[this,title,sequence,out,roll]{positionAtHead(title,sequence,out,roll);});
                positionActions.append(a);
            }
        }
    }
    void positionAtHead(QString title,bool sequence,bool out,bool roll){
        using namespace SessionFile;
        if(movie || take || inGame || scriptRunning || openRequested || timeline->mode ||
           (sequence && timeline->insideClip()) || QApplication::mouseButtons()!=Qt::NoButton)return;
        pause();
        if(sequence && !roll && !out){seek(0);return;}
        QString error;
        int target=s.frame,shot=-1,jump=-1;
        bool mixed=false;
        ClipState picture{};
        ClipChanges sounds;
        QVector<AuxBatchItem> items;
        QMap<QString,ClipState> aux;
        try{
            if(sequence)target=out?(roll?s.count-1:s.frame-1):0;
            else{
                const bool fallback=timeline->clipIds.isEmpty() && timeline->showPictureRow();
                auto edit=[&](const Clip &c,int index){
                    if(!timeline->inClipLane(c.lane) || !(fallback?!c.lane:timeline->hasClip(c.id)))return;
                    const int head=c.filmTime(s.frame);
                    if(head<c.state.start || head>=c.state.end())return;
                    int snapped=0;
                    if(!c.lane && !out && !roll){
                        int end=ClipPosition::checked(qint64(c.state.end())-head+c.state.start);
                        snapped=c.filmTime(qRound(c.ref.global(c.ref.film,end)*s.fps/10000.));
                    }
                    auto a=ClipPosition::at(c.state,head,!c.lane,out,roll,snapped);
                    if(!c.lane){
                        if(shot>=0)throw std::runtime_error("More than one picture clip contains the playhead.");
                        shot=index;picture=a;
                        // The film clip is edited last, so its jump wins.
                        if(!out)jump=c.begin;
                        else if(roll)jump=c.end-1;
                        return;
                    }
                    if(out && roll)target=s.frame-1;
                    if(a==c.state)return;
                    if(index>=0)sounds[index]=a;
                    else{
                        auto &lane=s.tracks[c.lane];
                        items.append({c,lane.groupKey,timeline->groupInfo(lane.groupKey).parent,lane.kind});
                        aux.insert(c.id,a);
                    }
                };
                for(int i=0;i<s.clips.size();++i)edit(s.clips.at(i),i);
                for(auto c:timeline->selectedAux())edit(*c,-1);
                if(shot<0 && sounds.isEmpty() && items.isEmpty()){
                    // Retail StickRollSelectedClips plays PlayErrorSound here.
                    playUndoDeny();
                    statusBar()->showMessage(tr("Move the playhead inside a selected clip or a shot."),3500);return;
                }
                if(jump>=0)target=jump;
                // CMovieDoc::StickRollSelectedClips edits a mixed selection in
                // one undo step: non-film clips first, then the film clip.
                if(shot>=0 && picture==s.clips.at(shot).state)shot=-1;
                mixed=(shot>=0)+!sounds.isEmpty()+!items.isEmpty()>1;
                if(!sounds.isEmpty() && !mixed){
                    timeline->changeClips(sounds,title);seek(target);return;
                }
                if(shot<0 && sounds.isEmpty() && items.isEmpty()){seek(target);return;}
            }
            ClipHistory::Change step;step.label=title;step.from.frame=s.frame;
            step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
            step.from.explicitEmptyClips=step.to.explicitEmptyClips=timeline->clipIds.isEmpty();
            if(!timeline->clipIds.isEmpty())step.from.selection=step.to.selection=timeline->clipIds.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                QByteArray after=before;
                if(sequence)after=ClipPosition::sequence(before,qRound(s.frame*10000./s.fps),out,roll);
                else{
                    if(!sounds.isEmpty()){
                        // Let the exporter write the sound timing without
                        // touching live playback objects, as synced moves do.
                        QScopedValueRollback<QVector<Clip>> restore(s.clips);
                        for(auto i=sounds.cbegin();i!=sounds.cend();++i){
                            auto &c=s.clips[i.key()];c.state=i.value();c.sync();
                        }
                        error=renderBase(after,nullptr,copies);
                        if(!error.isEmpty())throw std::runtime_error(error.toStdString());
                    }
                    if(!items.isEmpty())after=writeAuxPositions(after,items,aux);
                    // The shot ripple re-associates synchronized clips from
                    // their edited starts, like UpdateAssociatedClips.
                    if(shot>=0)after=rippleShotData(after,s.clips.at(shot),picture);
                }
                if(before==after){seek(target);return;}
                int count=0;
                error=encodeOverrides(before,count,copies);
                if(error.isEmpty()){
                    QScopedValueRollback<int> oldCount(s.count),oldFirst(s.playIn),oldStop(s.playEnd);
                    const int length=ClipHistory::length(after);
                    s.playEnd=s.playEnd==s.count?length:qMin(s.playEnd,length);
                    s.count=length;
                    if(s.playIn>=s.playEnd){s.playIn=0;s.playEnd=length;}
                    error=encodeOverrides(after,count,copies);
                }
                if(error.isEmpty())error=finishStructure(step,before,after,target);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        if(!error.isEmpty())statusBar()->showMessage(title+" - "+error,7000);
    }
