    void auxClipboard(QString op,int lane,int frame){
        using namespace SessionFile;
        if(movie || openRequested || !s.trackHost.filmId)return;
        pause();
        const bool pasting=op=="paste",duplicate=op=="duplicate",cut=op=="cut";
        const auto label=pasting?tr("Paste Clips"):duplicate?tr("Duplicate Clips"):cut?tr("Cut Clips"):tr("Copy Clips");
        QString error;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        try{
            QByteArray before;
            QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(!error.isEmpty())throw std::runtime_error(error.toStdString());
            Transfer::Source b;
            const auto ids=timeline->clipIds;
            QVector<AuxBatchItem> items;
            if(pasting)b=Transfer::buffer;
            else{
                for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it){
                    if(it->kind==1)continue;
                    for(const auto &c:it->elements)if(timeline->hasClip(c.id))
                        items.append({c,it->groupKey,s.timelineGroups.value(it->groupKey).parent,it->kind});
                }
                if(items.isEmpty() || items.size()!=ids.size())
                    throw std::runtime_error("Select channel or effects clips with unique placements.");
                b.data=before;
                AuxPaste::capture(b,items);
            }
            if(b.auxiliary.isEmpty())throw std::runtime_error("Copy channel or effects clips first.");
            ClipHistory::Change step;
            // Retail undo scopes: Cut is Copy plus RemoveSelectedClips
            // ("Remove Clips"); PasteClips 0x18aeb0 records "Paste".
            step.label=cut?tr("Remove Clips"):pasting?tr("Paste"):label;step.from.frame=s.frame;
            step.from.selectedClips=ids;
            step.from.trackFocus=step.to.trackFocus=s.tracks.value(lane).id;
            if(!ids.isEmpty())step.from.selection=ids.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            if(cut){
                auto after=rewriteAuxBatch(before,items,"delete",{},false);
                error=finishTrackStructure(step,before,after,copies,s.frame);
            }
            if(!pasting && !duplicate && error.isEmpty()){
                Transfer::buffer=b;
                pasteSetsAction->setEnabled(false);
                statusBar()->showMessage(tr("Copied %1 clip(s)").arg(items.size()),3000);
            }
            if(pasting || duplicate){
                int first=INT_MAX,last=INT_MIN;
                bool mixed=false;
                for(const auto &a:b.auxiliary){
                    first=qMin(first,a.begin);last=qMax(last,a.end);
                    mixed|=a.kind!=b.auxiliary.first().kind;
                }
                const int at=duplicate?last:qRound(frame*10000./s.fps);
                QVector<AuxPaste::Destination> destinations;
                for(const auto &a:b.auxiliary){
                    auto dest=s.tracks.constFind(lane);
                    if(duplicate || mixed || lane<=0){
                        dest=s.tracks.cbegin();
                        while(dest!=s.tracks.cend() && dest->id!=a.track)++dest;
                    }
                    if(dest==s.tracks.cend() || dest->kind!=a.kind)
                        throw std::runtime_error("Choose a compatible track. Mixed selections need their original tracks.");
                    const auto &r=dest->binding.base;
                    const auto parent=s.timelineGroups.value(dest->groupKey).parent;
                    if(!r.film || !r.tick || !(r.parentScale>0) || !qIsFinite(r.parentScale))
                        throw std::runtime_error("The destination track has no usable clock.");
                    const qint64 begin=qint64(at)+a.begin-first,end=qint64(at)+a.end-first;
                    if(begin<=-INT_MAX || begin>=INT_MAX || end<=-INT_MAX || end>=INT_MAX)
                        throw std::runtime_error("The pasted selection exceeds the session time limit.");
                    const double ratio=double(r.parentScale)/a.parentScale;
                    const double offset=a.offset*ratio,duration=a.duration*ratio;
                    if(!qIsFinite(offset) || !qIsFinite(duration) || qAbs(offset)>=INT_MAX || duration>=INT_MAX)
                        throw std::runtime_error("The destination time scale is out of range.");
                    qint64 start=r.tick(r.film,int(begin));
                    if(a.parent==parent && ratio==1)
                        start=qint64(a.start)+r.tick(r.film,at)-r.tick(r.film,first);
                    int lo=r.tick(r.film,0),hi=r.tick(r.film,qRound(s.count*10000./s.fps));
                    if(auto shot=soundOwner(r)){
                        lo=r.tick(r.film,shot->ref.global(shot->ref.film,shot->state.start));
                        hi=r.tick(r.film,shot->ref.global(shot->ref.film,shot->state.end()));
                    }
                    if(start<lo || start+qRound64(duration)>hi || start<=-INT_MAX || start>=INT_MAX)
                        throw std::runtime_error("The pasted selection must fit within each destination movie or shot.");
                    destinations.append({dest->id,dest->groupKey,parent,dest->kind,int(start),qRound(duration),
                                         qRound(offset),float(a.scale/ratio)});
                }
                auto after=AuxPaste::paste(before,b,destinations,step.to.selectedClips);
                step.to.selection=step.to.selectedClips.last();
                step.to.trackFocus=destinations.last().track;
                error=finishTrackStructure(step,before,after,copies,duplicate?qRound(at*s.fps/10000.):frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
