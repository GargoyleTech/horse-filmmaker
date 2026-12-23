    QAction *pasteSetsAction=nullptr;
    static bool lockedBelow(QTreeWidgetItem *row){
        auto id=row->data(0,Qt::UserRole+8).toString();
        if(!id.isEmpty() && currentLink(id).flags)return true;
        for(int i=0;i<row->childCount();++i)if(lockedBelow(row->child(i)))return true;
        return false;
    }
    // CopyAnimationSets (0x92010) warns, Ok/Cancel, when a copied set has
    // locked transforms or rigs. Retail asks per set; ask once per copy.
    bool confirmCopyLocks(const QStringList &objects){
        bool risky=false;
        for(const auto &id:objects)if(Biped::active.contains(id) || !attachedScriptRigs(id).isEmpty()){risky=true;break;}
        for(QTreeWidgetItemIterator it(sets);*it && !risky;++it)
            if(objects.contains(objectId(*it)) && lockedBelow(*it))risky=true;
        if(!risky)return true;
        QApplication::setOverrideCursor(Qt::ArrowCursor);
        const bool ok=QMessageBox::warning(this,tr("Copy AnimationSet Warning"),
            tr("Some of the copied animation sets have locked controls or rigs on them, which could cause problems when pasting them.\nDo you want to continue?"),
            QMessageBox::Ok|QMessageBox::Cancel,QMessageBox::Ok)==QMessageBox::Ok;
        QApplication::restoreOverrideCursor();
        return ok;
    }
    QString removeSets(QByteArray &after,const QString &shot,QStringList ids){
        ClipDelete::OverrideScope saved;
        // Locked children must be removed before their parents. Work on
        // a private copy and commit only if the whole selection succeeded.
        while(!ids.isEmpty()){
            const int size=ids.size();
            QString error;
            for(int i=ids.size()-1;i>=0;--i){
                auto id=ids[i];
                error=deleteSetData(after,shot,id);
                if(!error.isEmpty())continue;
                ids.removeAt(i);
                const auto prefix=shot+"/"+id+"/";
                auto it=s.edits.lowerBound(prefix);
                while(it!=s.edits.end() && it.key().startsWith(prefix))it=s.edits.erase(it);
            }
            if(size==ids.size())return error;
        }
        return {};
    }
    QString copyToBuffer(int index,bool cut,const QStringList &objects={},bool removeOnly=false){
        if(movie || openRequested)return tr("Finish the current operation before copying.");
        if(objects.isEmpty() && (index<0 || index>=s.clips.size()))return tr("Select a clip to copy.");
        Transfer::Source b;
        if(!objects.isEmpty()){
            if(shown!=s.frame || s.shotId==-1)return tr("Select animation sets on the current frame.");
            if((cut || removeOnly) && refuseCameraDelete(objects))return {};
            if(!cut && !removeOnly && !confirmCopyLocks(objects))return {};
            b.clip=s.uid(s.shotId);b.tick=s.shotTicks;b.objects=objects;
            b.label=tr("%1 animation set(s)").arg(objects.size());
        }else{
            const auto &c=s.clips[index];
            b.clip=c.id;b.sound=c.lane!=0;b.label=c.name;
        }
        SessionFile::Loaded loaded;
        int count=0;
        auto error=renderSession(loaded.data,count);
        if(!error.isEmpty())return error;
        if(cut || removeOnly){
            auto after=loaded.data;
            if(objects.isEmpty()){
                const auto &c=s.clips[index];
                dmx::Document doc(dmx::Bytes(after.begin(),after.end()));
                ClipPaste::graph(doc,doc[0].ref("activeClip"),Transfer::find(doc,c.id));
                error=deleteClipData(after,c,!c.lane);
            }else{
                if(cut){
                    // Deletion can succeed for a child locked to an outside
                    // parent. Verify the cut could actually be pasted first.
                    auto probe=loaded.data;
                    QMap<int,int> copies;
                    error=pasteSetData(probe,b.clip,loaded.data,b.clip,objects,0,copies);
                    if(!error.isEmpty())return error;
                }
                error=removeSets(after,b.clip,objects);
            }
            if(!error.isEmpty())return error;
            ClipHistory::Change step;
            step.label=removeOnly?tr("Delete AnimationSets"):objects.isEmpty()?tr("Cut Clip"):tr("Cut Animation Sets");
            step.from.frame=s.frame;step.from.selection=b.clip;step.from.object=objects.value(0);
            for(const auto &id:objects)step.from.selectedControls<<"set/"+id;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            error=finishStructure(step,loaded.data,after,objects.isEmpty()?s.clips[index].begin:s.frame);
            if(!error.isEmpty())return error;
        }
        if(removeOnly)return {};
        loaded.restore();b.data=loaded.data;b.settings=loaded.overrides;
        Transfer::buffer=b;
        pasteSetsAction->setEnabled(b.sets());
        statusBar()->showMessage(tr("Copied %1").arg(b.label),3500);
        return {};
    }
    QString copySelectedClips(bool cut,bool duplicate){
        if(movie || openRequested)return tr("Finish the current operation before copying.");
        QList<int> order;
        for(int i=0;i<s.clips.size();++i)if(timeline->hasClip(s.clips[i].id))order<<i;
        if(order.isEmpty() || order.size()!=timeline->clipIds.size())return tr("Select the clips again.");
        std::stable_sort(order.begin(),order.end(),[](int a,int b){return s.clips[a].state.start<s.clips[b].state.start;});
        const auto &first=s.clips[order.first()];
        Transfer::Source b;b.clip=first.id;b.sound=first.lane!=0;
        b.label=tr("%n clip(s)",nullptr,order.size());
        for(int i:order){
            const auto &c=s.clips[i];
            if(bool(c.lane)!=b.sound || c.ref.film!=first.ref.film)
                return tr("Copy clips sharing one parent time frame.");
            const auto offset=qint64(c.state.start)-first.state.start;
            if(offset<b.extent)return tr("The selected clips overlap. Choose a non-overlapping selection for a single destination track.");
            if(c.state.duration<=0 || offset+c.state.duration>=INT_MAX)return tr("The selection has unsupported timing.");
            b.sequence<<c.id;b.offsets<<int(offset);b.extent=int(offset+c.state.duration);
        }
        SessionFile::Loaded source;int count=0;
        auto error=renderSession(source.data,count);if(!error.isEmpty())return error;
        auto before=source.data;
        source.restore();b.data=source.data;b.settings=source.overrides;
        {
            dmx::Document doc(dmx::Bytes(b.data.begin(),b.data.end()));
            for(const auto &id:b.sequence)ClipPaste::graph(doc,doc[0].ref("activeClip"),Transfer::find(doc,id));
        }
        if(duplicate)return pasteFrom(b,order.last(),12,first.lane,s.frame);
        if(cut){
            auto after=before;
            error=deleteClipBatch(after,order,!b.sound);if(!error.isEmpty())return error;
            // RemoveSelectedClips 0x181380 labels Cut and Delete "Remove Clips".
        ClipHistory::Change step;step.label=tr("Remove Clips");
            step.from.frame=s.frame;step.from.selection=b.clip;step.from.selectedClips=timeline->clipIds;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            error=finishStructure(step,before,after,first.begin);if(!error.isEmpty())return error;
        }
        Transfer::buffer=b;pasteSetsAction->setEnabled(false);
        statusBar()->showMessage(tr("Copied %1").arg(b.label),3500);
        return {};
    }
    QString pasteFrom(Transfer::Source b,int index,int op,int lane,int frame,QStringList extra={}){
        const bool duplicateSets=op==18 && b.sets();
        if(movie || openRequested || (!duplicateSets && b.data.isEmpty()))return tr("Nothing available to paste.");
        if(!b.auxiliary.isEmpty())return tr("Select a compatible channel or effects track.");
        const Clip *pick=index>=0 && index<s.clips.size()?&s.clips[index]:nullptr;
        if(pick)lane=pick->lane;
        if(b.sets() && (lane || (!pick && (shown!=s.frame || s.shotId==-1))))return tr("Choose a destination shot.");
        if(!b.sets() && b.sound!=(lane>0))return tr("Select a compatible track.");
        ClipHistory::Change step;
        // Clip paste (0x170710) uses the plain "Paste" undo name.
            step.label=b.sets()?tr("Paste Animation Set"):tr("Paste");
        if(duplicateSets){
            step.label=b.objects.size()==1?tr("Duplicate Animation Set"):tr("Duplicate Animation Sets");
            step.from.selection=b.clip;step.from.object=b.objects.first();
            for(const auto &id:b.objects)step.from.selectedControls<<"set/"+id;
        }
        if(!b.sequence.isEmpty()){
            step.label=tr("Paste");extra=b.sequence.mid(1);
        }
        step.from.frame=s.frame;
        if(!b.sets())step.from.selectedClips=timeline->clipIds;
        if(pick)step.from.selection=pick->id;
        // Retail 0x184340 pastes into all selected film clips under one
        // undo guard. ASE paste (no pick) remains local to the current shot.
        if(pick && op==15 && b.sets() && timeline->clipIds.contains(pick->id)){
            step.from.selectedClips=timeline->clipIds;
            step.to.selectedClips=step.from.selectedClips;
            // A range can include sound clips and auxiliary track elements.
            for(const auto &clip:s.clips)
                if(!clip.lane && clip.id!=pick->id && timeline->hasClip(clip.id))extra<<clip.id;
            if(!extra.isEmpty())step.label=tr("Paste Animation Set(s) into Clips");
        }
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        int privateCount=0;
        QByteArray after;
        QMap<int,int> copies;
        auto error=renderBase(after,nullptr,copies);
        if(!error.isEmpty())return error;
        QByteArray before=after;
        error=SessionFile::encodeOverrides(before,privateCount,copies);
        if(!error.isEmpty())return error;
        int at=0;
        QString track;
        if(b.sets()){
            auto dest=pick?pick->id:s.uid(s.shotId);
            if(duplicateSets){
                // Work from this transaction's exact snapshot. Generated
                // objects can acquire fresh IDs on a second serialization.
                SessionFile::Loaded snapshot;snapshot.data=before;
                QString warning;
                if(!snapshot.restore(warning) && !warning.isEmpty())return warning;
                b.data=snapshot.data;b.settings=snapshot.overrides;
            }
            step.to.selection=dest;
            if(pick && (frame<pick->begin || frame>=pick->end))frame=pick->begin;
            error=pasteSetData(after,dest,b.data,b.clip,b.objects,op==16?s.shotTicks-b.tick:0,copies);
        }else{
            const Clip *film=nullptr;
            for(const auto &c:s.clips)if(!c.lane){film=&c;break;}
            if(!film)return tr("This movie has no picture track.");
            // Empty lanes have no clip to supply the parent clock. Use
            // the track binding for shots as well as movie-level sounds.
            Clip target;
            if(lane){
                auto row=s.tracks.constFind(lane);
                if(row==s.tracks.constEnd() || row->kind!=1)return tr("Select a sound track.");
                target.ref=row->binding.base;
                if(!target.ref.film || !target.ref.tick || !target.ref.global)return tr("The sound track has no time frame.");
                film=&target;track=row->id;
            }else track=film->trackId;
            at=film->filmTime(frame);
            if(pick && op==11){
                qint64 start=qint64(pick->state.start)-(b.sound?(b.extent?b.extent:sourceDuration(b)):0);
                if(start<=INT_MIN || start>=INT_MAX)return tr("There is not enough room before this clip.");
                at=int(start);
            }else if(pick && op==12)at=pick->state.end();
            else if(!lane && op==13){
                // Retail inserts before an exact cut, after the current shot
                // inside it, and against the preceding edge in a gap.
                at=film->filmTime(0);
                for(auto &c:s.clips)if(!c.lane){
                    if(c.begin==frame){at=c.state.start;break;}
                    if(c.begin<frame)at=qMax(at,c.state.end());
                }
            }else{
                // Use actual tick edges at frame-rounded boundaries.
                for(auto &c:s.clips)if(c.lane==lane){
                    if(c.begin==frame){at=c.state.start;break;}
                    if(c.end==frame)at=c.state.end();
                }
            }
            if(at<film->filmTime(0))return tr("There is not enough room before this clip.");
            frame=film->frameAt(at);
            error=pasteClipData(after,track,at,b.data,b.clip,copies,b.offsets.value(1));
        }
        if(!error.isEmpty())return error;
        ClipDelete::OverrideScope saved;
        dmx::Document source(dmx::Bytes(b.data.begin(),b.data.end()));
        QString setDestination=step.to.selection;
        const int origin=at;
        int item=0;
        for(;;){
            dmx::Document result(dmx::Bytes(after.begin(),after.end()));
            QHash<QString,QString> remap;
            for(auto i=copies.constBegin();i!=copies.constEnd();++i){
                const auto &node=source[i.key()];
                if(node.type=="DmeDag" || node.type=="DmeGameModel" || node.type=="DmeCamera" || node.type=="DmeFilmClip" ||
                   node.type=="DmeSoundClip" || node.type=="DmeProjectedLight" || node.type=="DmeGameParticleSystem")
                    remap.insert(Transfer::guid(source,i.key()),Transfer::guid(result,i.value()));
            }
            if(b.sets()){
                // The focused row and the selection are independent. Preserve
                // every new set across reload and redo, including nested rows.
                if(setDestination==step.to.selection)step.to.object=remap.value(b.objects.first());
                for(const auto &id:b.objects){
                    auto copy=remap.value(id);
                    if(copy.isEmpty())return tr("Cannot find a pasted animation set in the new session.");
                    if(setDestination==step.to.selection)step.to.selectedControls<<"set/"+copy;
                }
            }
            auto target=b.sets()?setDestination:remap.value(b.clip);
            if(step.to.selection.isEmpty())step.to.selection=target;
            if(target.isEmpty() || (b.sets() && step.to.object.isEmpty()))
                return tr("Cannot find the pasted object in the new session.");
            if(!b.sets())step.to.selectedClips<<target;
            // Apply the copied settings to the new owners only. Native log
            // values remain available for Reset after saving and reopening.
            const auto prefix=b.clip+"/";
            for(auto i=b.settings.lowerBound(prefix);i!=b.settings.constEnd() && i.key().startsWith(prefix);++i){
                auto key=i.key().mid(prefix.size());
                if(key.contains('/')){
                    auto owner=key.section('/',0,0);
                    if(!remap.contains(owner))continue;
                    key=remap.value(owner)+"/"+key.section('/',1);
                }else if(b.sets()){
                    // A compact key belongs to the source shot's active
                    // camera. Its copy is inactive in the destination.
                    int cam=source[Transfer::find(source,b.clip)].ref("camera");
                    if(cam<0)continue;
                    auto copy=remap.value(Transfer::guid(source,cam));
                    if(copy.isEmpty())continue;
                    key=copy+"/"+key;
                }
                s.edits[target+"/"+key]=i.value();
            }
            if(extra.isEmpty())break;
            if(b.sets()){
                setDestination=extra.takeFirst();
                error=pasteSetData(after,setDestination,b.data,b.clip,b.objects,0,copies);
                if(!error.isEmpty())return error;
                continue;
            }
            int reserve=0;
            if(!b.sequence.isEmpty()){
                ++item;
                qint64 start=qint64(origin)+b.offsets.at(item);
                if(start>=INT_MAX)return tr("The pasted clips exceed the supported time range.");
                at=int(start);
                if(item+1<b.offsets.size())reserve=b.offsets[item+1]-b.offsets[item];
            }else{
                int tf=source[Transfer::find(source,b.clip)].ref("timeFrame");
                at+=int(source.num(tf,"duration"));
            }
            b.clip=extra.takeFirst();
            error=pasteClipData(after,track,at,b.data,b.clip,copies,reserve);
            if(!error.isEmpty())return error;
        }
        if(s.playEnd==s.count)s.playEnd=ClipHistory::length(after);
        error=SessionFile::encodeOverrides(after,privateCount,{});
        if(!error.isEmpty())return error;
        return finishStructure(step,before,after,frame);
    }
    static int sourceDuration(const Transfer::Source &b){
        dmx::Document src(dmx::Bytes(b.data.begin(),b.data.end()));
        return int(src.num(src[Transfer::find(src,b.clip)].ref("timeFrame"),"duration"));
    }
    QString transferClip(int index,int op,int lane,int frame){
        if(op==18 || ((op==9 || op==10) && timeline->clipIds.size()>1))
            return copySelectedClips(op==10,op==18);
        if(op==9 || op==10)return copyToBuffer(index,op==10);
        return pasteFrom(Transfer::buffer,index,op,lane,frame);
    }
    QString duplicateSelection(const QStringList &objects){
        if(objects.isEmpty() || movie || openRequested || take || scriptRunning || inGame ||
           shown!=s.frame || s.shotId==-1)return tr("Select whole animation sets on the current frame.");
        for(const auto &id:objects){
            if(!hierarchy.nodes.contains(id) || hierarchy.nodes.value(id).groupOnly())
                return tr("Select whole animation sets, not folders or individual controls.");
            if(Biped::active.contains(id))return tr("Remove the biped rig before duplicating this selection.");
        }
        const auto shot=s.uid(s.shotId);
        const auto &first=objects.first();
        if(objects.size()==1 && !hierarchy.nodes.value(first).dagSet && !lights.contains(first) && !particles.contains(first) &&
           !cameraGroups.value(shot).cameras.contains(first))return editSet(first,true);
        Transfer::Source local;local.clip=shot;local.objects=objects;
        return pasteFrom(local,-1,18,0,s.frame);
    }
    bool transferableSetRow(QTreeWidgetItem *item)const{
        const auto id=objectId(item);
        if(id.isEmpty())return false;
        const auto node=hierarchy.nodes.value(id);
        if(node.dagSet)return id!=hierarchy.root && !node.parent.isEmpty();
        return !node.folder && (item->data(0,Qt::UserRole).isValid() || lights.contains(id) ||
            particles.contains(id) || cameraGroups.value(s.uid(s.shotId)).cameras.contains(id));
    }
    void transferSets(int op){
        pause();
        QString error;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        try{
            if(op==9 || op==10 || op==17 || op==18){
                QStringList objects;
                for(auto item:sets->selectedItems()){
                    auto id=objectId(item);
                    if(!transferableSetRow(item)){
                        error=tr("Select whole animation sets, not folders or individual controls.");break;
                    }
                    if(!objects.contains(id))objects.append(id);
                }
                if(error.isEmpty() && !objects.isEmpty())error=op==18?duplicateSelection(objects):copyToBuffer(-1,op==10,objects,op==17);
            }else if(!Transfer::buffer.sets())error=tr("Copy animation sets first.");
            else error=pasteFrom(Transfer::buffer,-1,op,0,s.frame);
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,tr("Animation Set Editor"),error);
    }
    QString chooseShots(const QString &path){
        SessionFile::Loaded loaded;
        QString map;
        auto error=SessionFile::prepareSource(path,loaded,map);
        if(!error.isEmpty())return error;
        loaded.restore();
        Transfer::Source batch;
        batch.data=loaded.data;batch.settings=loaded.overrides;
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Import Shots from %1").arg(QFileInfo(path).fileName()));
        QVBoxLayout layout(&dialog);
        auto note=new QLabel(tr("Insert the selected picture clips in order at the playhead. The destination map is %1. Source audio tracks stay in the original session.").arg(s.map));
        note->setWordWrap(true);layout.addWidget(note);
        if(map.compare(s.map,Qt::CaseInsensitive))
            layout.addWidget(new QLabel(tr("Source map %1 may have different scenery.").arg(map)));
        QTreeWidget list;list.setRootIsDecorated(false);list.setSelectionMode(QAbstractItemView::ExtendedSelection);
        list.setHeaderLabels(QStringList()<<tr("Shot")<<tr("Start (s)")<<tr("Duration (s)"));
        layout.addWidget(&list);
        {
            dmx::Document doc(dmx::Bytes(batch.data.begin(),batch.data.end()));
            int film=doc[0].ref("activeClip"),group=doc[film].ref("subClipTrackGroup");
            if(group<0){
                auto id=Transfer::guid(doc,film);
                batch.data=shotSession(batch.data,{id},SceneTree::name(doc[film]),map,s.fps);
                auto entry=new QTreeWidgetItem(&list,QStringList()<<SceneTree::name(doc[film])<<"0.000"
                    <<QString::number(doc.num(doc[film].ref("timeFrame"),"duration")/10000.,'f',3));
                entry->setData(0,Qt::UserRole,id);
            }else for(int track:doc[group].refs("tracks"))if(track>=0 && doc.num(track,"clipType")==3)
                for(int i:doc[track].refs("children"))if(i>=0 && doc[i].type=="DmeFilmClip"){
                    int tf=doc[i].ref("timeFrame");
                    auto entry=new QTreeWidgetItem(&list,QStringList()<<SceneTree::name(doc[i])
                        <<QString::number(doc.num(tf,"start")/10000.,'f',3)
                        <<QString::number(doc.num(tf,"duration")/10000.,'f',3));
                    entry->setData(0,Qt::UserRole,Transfer::guid(doc,i));
                }
        }
        if(!list.topLevelItemCount())return tr("This session contains no shots.");
        list.setCurrentItem(list.topLevelItem(0));list.setColumnWidth(0,260);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        buttons.button(QDialogButtonBox::Ok)->setText(tr("Import"));
        connect(buttons.addButton(tr("Select All"),QDialogButtonBox::ActionRole),SIGNAL(clicked()),&list,SLOT(selectAll()));
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
        connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        connect(&list,SIGNAL(itemDoubleClicked(QTreeWidgetItem*,int)),&dialog,SLOT(accept()));
        layout.addWidget(&buttons);dialog.resize(550,440);
        if(dialog.exec()!=QDialog::Accepted)return {};
        QStringList ids;
        for(int i=0;i<list.topLevelItemCount();++i){
            auto row=list.topLevelItem(i);
            if(row->isSelected())ids<<row->data(0,Qt::UserRole).toString();
        }
        if(ids.isEmpty())return tr("No shots selected.");
        batch.clip=ids.takeFirst();
        return pasteFrom(batch,-1,13,0,s.frame,ids);
    }
