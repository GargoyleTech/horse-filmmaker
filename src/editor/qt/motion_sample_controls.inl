    MotionEdit::Plan retiming;
    bool retimeInvalid=false;
    void sampleError(const MotionEdit::Plan &p){
        statusBar()->showMessage(p.error.isEmpty()?tr("Unable to apply this time range to the selected tracks."):p.error,6000);
    }
    void removeSamples(bool cut){
        if(movie || openRequested || timeline->mode!=1)return;
        pause();
        int bounds[6];if(!timeline->motionSelection(bounds))return;
        auto ids=motionTargets();
        if(ids.isEmpty()){statusBar()->showMessage(tr("Select animation controls first."),4000);return;}
        MotionEdit::Plan p;
        if(!p.prepare(ids,bounds,motionDefaults.selection,false,timeline->addDeleteEdges,nullptr) || !p.render(nullptr,0)){
            sampleError(p);return;
        }
        if(cut){
            // Delete only after the complete matching clipboard is ready.
            QVector<Procedural::Copy> clipboard;
            int budget=2500000;
            for(const auto &channel:p.channels){
                Procedural::Copy copy;
                if(!channel.clipboard(copy,budget)){
                    statusBar()->showMessage(tr("Unable to copy all samples. Choose a smaller range."),6000);
                    return;
                }
                if(!copy.keys.isEmpty())clipboard.append(copy);
            }
            Transfer::buffer.bookmarks.clear();motionCopy=clipboard;syncProcedural();
        }
        if(p.changed){
            p.push(history,cut?tr("Cut Samples"):tr("Delete Samples"));
            timeline->update();selectControl();
        }
    }
    void handleTimeDrag(int stage){
        // Reuse press-time samples across previews. Do not append commands
        // until release, and never include the preview in the undo snapshot.
        auto &p=retiming;
        if(stage==1){
            MotionRange from,to;int shift,bounds[6];
            timeline->retimeRanges(from,to,shift,bounds);
            if(p.shot<0){
                retimeInvalid=!p.prepare(motionTargets(),bounds,from,true,true,
                    timeline->attachMotionMarks?timeline->currentMarks():nullptr);
            }
            if(retimeInvalid || !p.render(&to,shift)){
                p.restore();sampleError(p);timeline->timePreview(false,nullptr);
                if(!retimeInvalid)p=MotionEdit::Plan();
                return;
            }
            p.preview();timeline->timePreview(true,p.track?&p.edited:nullptr);return;
        }
        p.restore();
        if(stage==2 && !retimeInvalid && p.shot==s.shotId){
            auto title=tr("Retime Time Selection");
            bool samples=p.any();
            if(samples)history.beginMacro(title);
            timeline->acceptRetime();
            if(samples){p.push(history,title);history.endMacro();}
        }
        retimeInvalid=false;p=MotionEdit::Plan();
        timeline->update();
    }
    // Sample-rate changes and key reduction use the entire editable layer.
    // At Bookmarks maps shot ticks through both time frames without first
    // rounding them to display frames. Make all channels one undo entry.
    void processSamples(int option){
        if(openRequested || movie || timeline->mode!=1 || option< -1 || option>6)return;
        pause();
        const auto ids=motionTargets();
        if(ids.isEmpty()){statusBar()->showMessage(tr("Select animation controls first."),4500);return;}
        QVector<int> movieMarks;
        if(option==0){
            if(auto track=timeline->currentMarks())for(auto &m:track->marks()){
                int t=track->host.convert(track->host,m.tick,true);
                if(t<=-INT_MAX || t>=INT_MAX)return;
                movieMarks.append(t);
            }
            if(movieMarks.isEmpty()){statusBar()->showMessage(tr("Add shot bookmarks before resampling."),5000);return;}
        }
        MotionEdit::Snapshot before,after;
        QVector<MotionEdit::Channel> channels;
        int bounds[]={s.frame,s.frame,s.frame,s.frame,s.frame,s.frame};
        auto fail=[&](){statusBar()->showMessage(tr("Unable to process all selected channels. No samples changed."),6000);};
        for(const auto &id:ids){
            MotionEdit::Channel c;
            if(!c.bind(id,bounds,false)){fail();return;}
            if(c.keys.isEmpty())continue;
            c.capture(before);channels.append(c);
        }
        bool changed=false;
        after=before;
        for(auto &c:channels){
            QVector<int> local;
            for(int t:movieMarks){
                int times[]={t,t,t,t},out[4],ignored;
                if(!QtMotionRangeTicks(c.log,times,out,0,ignored)){fail();return;}
                if(local.isEmpty() || local.last()!=out[0])local.append(out[0]);
            }
            Samples result;
            auto append=[](void *ctx,const PoseKey &k){static_cast<Samples*>(ctx)->append(k);};
            int whole[]={-INT_MAX,-INT_MAX,INT_MAX,INT_MAX};
            bool ok=option<0?QtMotionReduce(c.log,c.width,whole,&result,append):
                QtMotionResample(c.log,c.width,option,whole,local.constData(),local.size(),&result,append);
            if(!ok || result.isEmpty() || !c.replace(before,after,result,changed)){fail();return;}
        }
        if(!changed){statusBar()->showMessage(tr("No samples changed."),3000);return;}
        history.push(new MotionEdit::Command(before,after,option<0?tr("Remove Redundant Keys"):
            option==0?tr("Resample At Bookmarks"):tr("Resample")));
        timeline->update();selectControl();
    }
