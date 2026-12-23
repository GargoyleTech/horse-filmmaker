    void editAuxClip(int lane,int index,QString op,ClipState proposed,float newScale){
        using namespace SessionFile;
        // Drags pass their retail scope name (Drag Edge/Clip/Move Clips
        // Operation); take it before any early return.
        const QString given=timeline?std::exchange(timeline->auxUndoLabel,QString()):QString();
        // A slide drag also leaves its neighbours' timing (lane element
        // index to state); only a "timing" commit of that lane uses it.
        QMap<int,ClipState> slide=timeline?std::exchange(timeline->auxSlide,QMap<int,ClipState>()):QMap<int,ClipState>();
        if(op!="timing" || (timeline && lane!=timeline->auxLane))slide.clear();
        if(movie || openRequested || !s.trackHost.filmId)return;
        const auto track=s.tracks.constFind(lane);
        if(track==s.tracks.constEnd() || (track->kind!=0 && track->kind!=2) ||
           index<0 || index>=track->elements.size())return;
        const Clip clip=track->elements[index];
        const int kind=track->kind;
        const QString groupId=track->groupKey;
        const QString parentId=s.timelineGroups.value(groupId).parent;
        if(parentId.isEmpty() || clip.id.isEmpty() || clip.trackId!=track->id)return;

        if(op=="arm"){
            if(clip.triggerId.isEmpty() || !clip.ref.triggerAt)return;
            pause();
            if(!clip.armed){
                const auto line=QString::fromUtf8(clip.triggerText);
                if(line.isEmpty() || line.toUtf8()!=clip.triggerText || line.contains(QRegularExpression("[\\p{Cc}\\p{Cf}]"))){
                    QMessageBox::warning(this,tr("Command Trigger"),tr("Edit this command as a single line before enabling it."));return;
                }
                QMessageBox box(QMessageBox::Warning,tr("Enable Command Trigger"),
                    tr("Run this console command when the playhead reaches the trigger? Only enable commands you trust. Reloading the session disables it.\n\n%1").arg(line),
                    QMessageBox::Yes|QMessageBox::Cancel,this);
                box.setTextFormat(Qt::PlainText);box.setDefaultButton(QMessageBox::Cancel);
                if(box.exec()!=QMessageBox::Yes || openRequested || movie)return;
            }
            if(!s.tracks.contains(lane) || index>=s.tracks[lane].elements.size())return;
            auto &live=s.tracks[lane].elements[index];
            if(live.id!=clip.id || live.triggerText!=clip.triggerText)return;
            live.armed=!clip.armed;
            // Enabling after an event must not replay it on the next repaint.
            live.active=live.armed && live.ref.triggerAt(live.ref,live.filmTime(s.frame),live.triggerText.constData());
            if(live.armed)s.armedTriggers.insert({lane,index},true);
            else s.armedTriggers.remove({lane,index});
            timeline->update();return;
        }
        QString label;
        if(op=="timing"){
            // A Clip Scale about a playhead at the clip start with a zero
            // offset changes only the scale.
            if(proposed==clip.state && !(newScale>0 && newScale!=clip.ref.scale) && slide.isEmpty())return;
            label=!given.isEmpty()?given:newScale?tr("Stretch Clip"):tr("Edit Clip Timing");
        }else if(op=="mute")label=clip.state.muted?tr("Unmute Clip"):tr("Mute Clip");
        else if(op=="command" && !clip.triggerId.isEmpty())label=tr("Edit Command");
        else if(op=="rename")label=tr("Rename Clip");
        // RemoveSelectedClips 0x181380 records "Remove Clips" for one clip too.
        else if(op=="delete")label=tr("Remove Clips");
        else return;

        pause();
        QByteArray name;
        if(op=="command"){
            bool ok=false;
            const auto text=QInputDialog::getText(this,label,tr("Enter command"),QLineEdit::Normal,QString::fromUtf8(clip.triggerText),&ok);
            name=text.toUtf8();
            if(!ok || text.trimmed().isEmpty() || name.contains('\0') || name==clip.triggerText || movie || openRequested)return;
        }else if(op=="rename"){
            bool ok=false;
            const QString entered=QInputDialog::getText(this,label,tr("Clip Name"),QLineEdit::Normal,clip.name,&ok).trimmed();
            if(!ok || entered.isEmpty() || entered==clip.name || movie || openRequested)return;
            name=entered.toUtf8();
            if(name.contains('\0'))return;
        }

        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;
            step.label=label;
            step.from.frame=s.frame;
            step.from.trackFocus=step.to.trackFocus=clip.trackId;
            step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
            if(op=="delete")step.to.selectedClips.removeAll(clip.id);
            if(!step.from.selectedClips.isEmpty())step.from.selection=step.from.selectedClips.last();
            if(!step.to.selectedClips.isEmpty())step.to.selection=step.to.selectedClips.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;
            QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                const dmx::Document src(dmx::Bytes(before.begin(),before.end()));
                const int parent=Transfer::find(src,parentId);
                const int group=Transfer::find(src,groupId);
                const int laneTrack=Transfer::find(src,clip.trackId);
                const int item=Transfer::find(src,clip.id);
                if(parent<0 || src[parent].type!="DmeFilmClip" ||
                   group<0 || src[group].type!="DmeTrackGroup" ||
                   laneTrack<0 || src[laneTrack].type!="DmeTrack" || item<0)
                    throw std::runtime_error("Could not find the selected clip and its track.");

                const auto groups=TrackGroupEdit::readList(src,parent,"trackGroups");
                const auto tracks=TrackGroupEdit::readList(src,group,"tracks");
                auto children=TrackGroupEdit::readList(src,laneTrack,"children");
                const auto placement=std::find(children.begin(),children.end(),item);
                const auto *clipType=src[laneTrack].find("clipType");
                if(std::count(groups.begin(),groups.end(),group)!=1 ||
                   std::count(tracks.begin(),tracks.end(),laneTrack)!=1 ||
                   placement==children.end() || std::find(placement+1,children.end(),item)!=children.end() ||
                   (clipType && (clipType->kind!=2 || src.number(*clipType)!=kind)) ||
                   (!clipType && kind!=0) || (kind==0 && src[item].type!="DmeChannelsClip"))
                    throw std::runtime_error("The selected clip's track placement has changed.");

                const TrackOwners owners(src);
                if((parent!=src[0].ref("activeClip") && owners.placements[parent]!=1) ||
                   owners.placements[group]!=1 || owners.placements[laneTrack]!=1)
                    throw std::runtime_error("The selected clip is on a shared track, group, or shot.");
                if(op!="delete" && owners.placements[item]!=1)
                    throw std::runtime_error("The selected clip has more than one track placement.");

                DmxWriter out;
                out.import(src,before);
                if(op=="delete"){
                    children.erase(placement);
                    TrackGroupEdit::writeList(out,src,laneTrack,"children",children);
                }else if(op=="command"){
                    const auto channels=TrackGroupEdit::readList(src,item,"channels");
                    const int target=Transfer::find(src,clip.triggerId);
                    if(channels.size()!=1 || channels.front()<0 || target<0 || src[target].type!="DmeGameCommand" ||
                       src[channels.front()].ref("toElement")!=target || src[channels.front()].str("toAttribute")!="active" ||
                       src[target].str("command")!=clip.triggerText.constData())
                        throw std::runtime_error("The command trigger has changed.");
                    for(int i=0;i<int(src.nodes.size());++i)
                        if(i!=channels.front() && src[i].type=="DmeChannel" && src[i].ref("toElement")==target)
                            throw std::runtime_error("This command is shared between channels. Edit it in the Element Viewer.");
                    out.replaceField(src,target,"command",5,out.text(name));
                }else if(op=="rename"){
                    const QByteArray oldName=clip.name.toUtf8();
                    if(src[item].name!=dmx::View(oldName.constData(),size_t(oldName.size())))
                        throw std::runtime_error("The selected clip's name has changed.");
                    out.rename(item,name);
                }else if(op=="mute"){
                    const auto *mute=src[item].find("mute");
                    if(mute?(mute->kind!=4 || src.number(*mute)!=int(clip.state.muted)):clip.state.muted)
                        throw std::runtime_error("The selected clip's mute state has changed.");
                    out.replaceField(src,item,"mute",4,flag(!clip.state.muted));
                }else{
                    // One clip's timing; a slide (15) also writes both
                    // neighbours on the same track in this undo step.
                    auto writeTiming=[&](const Clip &cl,int node,const ClipState &want,float stretch){
                        const auto *timeRef=src[node].find("timeFrame");
                        const int clock=src[node].ref("timeFrame");
                        if(!timeRef || timeRef->kind!=1 || clock<0 || src[clock].type!="DmeTimeFrame" ||
                           clipGuid(src[clock].guid.data())!=cl.timeId || owners.timing[clock]!=1)
                            throw std::runtime_error("The clip has a missing or shared time frame.");

                        const auto *scaleField=src[clock].find("scale");
                        if(scaleField && scaleField->kind!=3)
                            throw std::runtime_error("The clip has an unsupported time scale.");
                        const double scale=scaleField?src.number(*scaleField):1.;
                        if(!qIsFinite(scale) || scale<=0 ||
                           scale!=cl.ref.scale || !qIsFinite(cl.ref.parentScale) || cl.ref.parentScale<=0 ||
                           !qIsFinite(s.fps) || s.fps<=0)
                            throw std::runtime_error("The clip has an invalid or changed clock.");

                        const float appliedScale=stretch?stretch:float(scale);
                        if(!qIsFinite(appliedScale) || appliedScale<=0)
                            throw std::runtime_error("Invalid time scale for stretched clip.");
                        if(appliedScale!=scale)out.replaceField(src,clock,"scale",3,real(appliedScale));
                        auto validTick=[](double tick){return qIsFinite(tick) && tick>-INT_MAX && tick<INT_MAX;};
                        if(want.muted!=cl.state.muted || want.trackMuted!=cl.state.trackMuted ||
                           want.duration<=0 || !validTick(want.start) ||
                           !validTick(qint64(want.start)+want.duration) || !validTick(want.offset) ||
                           !validTick(qint64(want.offset)+want.duration) ||
                           !validTick(std::floor(float(want.offset)*appliedScale+.5f)) ||
                           !validTick(std::floor(float(qint64(want.offset)+want.duration)*appliedScale+.5f)))
                            throw std::runtime_error("The new timing exceeds the clip's clock limits.");

                        auto writeTick=[&](const char *field,int oldTick,int newTick){
                            const auto *attr=src[clock].find(field);
                            if(attr?(attr->kind!=7 || src.number(*attr)!=oldTick):oldTick!=0)
                                throw std::runtime_error("The clip's timing has changed.");
                            if(oldTick!=newTick)out.replaceField(src,clock,field,7,word(newTick));
                        };
                        writeTick("start",cl.state.start,want.start);
                        writeTick("duration",cl.state.duration,want.duration);
                        writeTick("offset",cl.state.offset,want.offset);
                    };
                    writeTiming(clip,item,proposed,newScale);
                    for(auto it=slide.cbegin();it!=slide.cend();++it){
                        if(it.key()<0 || it.key()>=track->elements.size() || it.key()==index)
                            throw std::runtime_error("The neighbouring clips have changed.");
                        const Clip &other=track->elements[it.key()];
                        const int node=Transfer::find(src,other.id);
                        if(other.trackId!=clip.trackId || owners.placements[node]!=1 ||
                           std::count(children.begin(),children.end(),node)!=1)
                            throw std::runtime_error("A neighbouring clip is shared or no longer on the track.");
                        writeTiming(other,node,it.value(),0);
                    }
                }
                error=finishTrackStructure(step,before,out.encode(),copies,s.frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
