#include "particle_startup.inl"
    void removeMutedSoundsFromTrack(int lane,QString groupKey={}){
        if(lane>0 && (!s.tracks.contains(lane) || s.tracks[lane].kind!=1))return;
        const auto id=lane>0?s.tracks[lane].id:groupKey;
        if(!id.isEmpty())cleanTimeline({id},"sounds",id);
    }
    QStringList chooseTakes(const QList<QPair<QString,QString>> &takes){
        QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        dialog.setWindowTitle(tr("Choose Takes To Delete"));
        QVBoxLayout layout(&dialog);
        QListWidget list;
        list.setWordWrap(false);
        list.setSelectionMode(QAbstractItemView::ExtendedSelection);
        for(const auto &entry:takes){
            auto item=new QListWidgetItem(entry.second,&list);
            item->setData(Qt::UserRole,entry.first);
        }
        layout.addWidget(&list);
        QDialogButtonBox buttons(Qt::Horizontal);
        auto remove=buttons.addButton(tr("Delete"),QDialogButtonBox::AcceptRole);
        buttons.addButton(tr("Cancel"),QDialogButtonBox::RejectRole);
        remove->setEnabled(false);
        connect(&list,&QListWidget::itemSelectionChanged,&dialog,[&]{
            remove->setEnabled(!list.selectedItems().isEmpty());
        });
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        layout.addWidget(&buttons);
        QStringList chosen;
        if(dialog.exec()==QDialog::Accepted)for(auto item:list.selectedItems())
            chosen<<item->data(Qt::UserRole).toString();
        return chosen;
    }
    void cleanTimeline(QStringList targets,QByteArray op,QString focus={},QStringList modelIds={}){
        using namespace SessionFile;
        if(movie || openRequested || targets.isEmpty())return;
        const bool merge=op=="merge";
        const bool trim=op.startsWith("trim");
        const bool sample=op.startsWith("sample"),logsOnly=sample || op=="reduce";
        const bool takes=op=="takes",hidden=op=="hidden";
        if(takes && targets.size()!=1)return;
        const bool bake=op=="bakeStatic",sequence=op=="sequence";
        const bool startupParticle=op=="particleFiles";
        const QString label=startupParticle?tr("Add Particle File To Load"):op=="groups"?tr("Rebuild control groups"):op=="reattach"?(modelIds.isEmpty()?tr("Reattach Models in Clips"):tr("Reattach Model to Animation Set")):op=="compact"?tr("Compact clips"):bake?tr("Bake Static Transforms"):sequence?tr("Mute Sounds and Copy To Sequence"):takes?tr("Delete Takes"):hidden?tr("Remove Invisible Objects"):
            sample?tr("Resample Logs"):logsOnly?tr("Remove Redundant Keys In Logs"):trim?tr("Trim Handles"):merge?tr("Merge Clips"):op=="orphan"?tr("Remove Orphaned ChannelsClips"):tr("Remove Muted Sounds");
        pause();
        int handles=0,logs=-1;bool effects=false;
        if(trim){
            auto selection=timeline->clipIds;
            // "trimFilms" is the Element Viewer's Trim Handles...: same shot
            // scope, titled by the viewer's film targets.
            const bool films=op=="trimFilms";
            if(!chooseTrimHandles(op=="trim" || films?"shot":op=="trimGroup"?"group":"track",handles,effects,logs,films?targets.size():-1) ||
               movie || openRequested || selection!=timeline->clipIds)return;
        }
        QByteArray particleFile;
        if(startupParticle){
            auto selection=timeline->clipIds;
            particleFile=chooseStartupParticleFile();
            if(particleFile.isEmpty() || movie || openRequested || selection!=timeline->clipIds)return;
        }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;step.label=label;step.from.frame=s.frame;
            step.from.selectedClips=timeline->clipIds;
            if(!timeline->clipIds.isEmpty())step.from.selection=timeline->clipIds.last();
            step.from.trackFocus=step.to.trackFocus=focus;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before,after;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                QStringList removed,ambiguous;
                if(startupParticle)after=addStartupParticleFile(before,targets,particleFile);
                else if(op=="groups")after=rebuildControlGroups(before,targets.first(),modelIds.value(0));
                else if(op=="reattach"){
                    QStringList report;
                    after=reattachModels(before,targets,report,modelIds);
                    for(const auto &line:report)editorWarning("reattach",line);
                }else if(op=="compact")after=compactPicture(before,targets.first());
                else if(bake)after=bakeStaticTransforms(before,targets);
                else if(sequence)after=muteToSequence(before,targets);
                else if(takes){
                    const auto rows=shotTakes(before,targets.first());
                    QApplication::restoreOverrideCursor();
                    if(rows.isEmpty()){
                        statusBar()->showMessage(tr("This shot has no scene takes with matching track groups."),5000);
                        return;
                    }
                    const auto chosen=chooseTakes(rows);
                    if(chosen.isEmpty() || movie || openRequested || timeline->clipIds!=step.from.selectedClips)return;
                    QApplication::setOverrideCursor(Qt::WaitCursor);
                    after=deleteTakes(before,targets.first(),chosen,removed);
                }else if(hidden)after=cleanHiddenObjects(before,targets,s.edits,removed);
                else if(logsOnly){
                    const double seconds=sample?op.mid(6).toDouble()/s.fps:0;
                    if(sample && !(seconds>0 && qIsFinite(seconds)))throw std::runtime_error("Invalid sampling interval.");
                    int oldKeys=0,newKeys=0;
                    after=cleanClipLogs(before,targets,seconds,oldKeys,newKeys);
                    if(before!=after)statusBar()->showMessage(tr("Animation keys changed from %1 to %2.").arg(oldKeys).arg(newKeys),5000);
                }else if(trim)after=trimHandles(before,targets,handles,effects,logs,removed);
                else if(merge)after=mergeClips(before,targets,removed,&ambiguous);
                else if(op=="orphan")after=cleanOrphanChannels(before,targets,removed);
                else after=cleanMutedSounds(before,targets,removed);
                // A track cleanup removes individual clips even if the track
                // itself is muted. Show the actual serialized result before
                // applying it and allow the user to inspect those clips.
                if(op=="sounds" && before!=after && targets.size()==1){
                    QString trackName;
                    bool soundTrack=false;
                    for(const auto &track:s.tracks)if(track.id==targets.first() && track.kind==1){
                        soundTrack=true;trackName=track.name;break;
                    }
                    if(soundTrack){
                        removed.removeDuplicates();
                        QApplication::restoreOverrideCursor();
                        QMessageBox dialog(QMessageBox::Question,tr("Remove Muted Sounds"),
                            tr("Remove %n individually muted sound clip(s) from track \"%1\"?",nullptr,removed.size()).arg(trackName),
                            QMessageBox::NoButton,this);
                        auto remove=dialog.addButton(tr("Remove"),QMessageBox::AcceptRole);
                        auto select=dialog.addButton(tr("Select Clips"),QMessageBox::ActionRole);
                        dialog.addButton(QMessageBox::Cancel);
                        dialog.exec();
                        if(movie || openRequested || timeline->clipIds!=step.from.selectedClips)return;
                        if(dialog.clickedButton()==select){timeline->setClipIds(removed);return;}
                        if(dialog.clickedButton()!=remove)return;
                        QApplication::setOverrideCursor(Qt::WaitCursor);
                    }
                }
                for(const auto &name:ambiguous)
                    editorWarning("timeline",tr("Multiple clips end at the start of '%1'. Skipped this merge.").arg(name));
                if(after==before){
                    if(merge)timeline->setClipIds({});
                    statusBar()->showMessage(startupParticle?tr("The selected shots already load this particle file."):op=="groups"?tr("Control groups already match the defaults."):op=="reattach"?tr("No models changed. See the console for details."):op=="compact"?tr("The picture track is already compact."):bake?tr("No static transforms to bake."):sequence?tr("No eligible sounds to copy."):merge?tr("No unique matching adjacent clips to merge."):tr("Nothing to clean up."),4500);
                }else{
                    if(!merge)for(const auto &id:timeline->clipIds)if(!removed.contains(id))step.to.selectedClips<<id;
                    if(!step.to.selectedClips.isEmpty())step.to.selection=step.to.selectedClips.last();
                    step.to.explicitEmptyClips=step.to.selectedClips.isEmpty();
                    int count=0;
                    error=encodeOverrides(before,count,copies);
                    if(error.isEmpty()){
                        ClipDelete::OverrideScope restore;
                        if(merge || trim)for(const auto &c:s.clips)if(!c.lane && removed.contains(c.id))
                            ClipDelete::adjustOverrides(c,false,0);
                        if(takes || hidden){
                            QSet<QString> dropped(removed.cbegin(),removed.cend());
                            for(auto it=s.edits.begin();it!=s.edits.end();){
                                const auto &key=it.key();
                                if(targets.contains(key.section('/',0,0)) && dropped.contains(key.section('/',1,1)))
                                    it=s.edits.erase(it);
                                else ++it;
                            }
                        }
                        error=encodeOverrides(after,count,copies);
                    }
                    if(error.isEmpty())error=finishStructure(step,before,after,s.frame);
                    // Retail reads the config at once (ReadParticleConfigFile(...,true,true)).
                    if(error.isEmpty() && startupParticle && !QtStartupParticles(particleFile.constData()))
                        editorWarning("particles",tr("The shot lists %1, but it could not be loaded. The x64 client only loads .pcf files under particles/.").arg(utf(particleFile.constData())));
                }
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
