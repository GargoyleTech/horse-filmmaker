// Native bounds are borrowed for one callback only. Perform the document
// edit in Qt's next event cycle, outside the engine render callback.
    QString removeFrustumObjects(const QString &shot,const QSet<QString> &ids){
        QByteArray after;
        QMap<int,int> copies;
        auto error=renderBase(after,nullptr,copies);
        if(error.isEmpty())error=writeExportSizes(after);
        if(!error.isEmpty())return error;
        int editorOnly=0;
        auto before=after;
        error=SessionFile::encodeOverrides(before,editorOnly,copies);
        if(!error.isEmpty())return error;
        QSet<QString> removed;
        error=deleteFrustumObjects(after,shot,ids,removed);
        if(!error.isEmpty())return error;
        if(removed.isEmpty())return tr("No detachable objects were found.");
        ClipDelete::OverrideScope saved;
        for(const auto &id:removed){
            const QString prefix=shot+"/"+id+"/";
            auto i=s.edits.lowerBound(prefix);
            while(i!=s.edits.end() && i.key().startsWith(prefix))i=s.edits.erase(i);
        }
        error=SessionFile::encodeOverrides(after,editorOnly,copies);
        if(!error.isEmpty())return error;
        ClipHistory::Change step;
        step.label=tr("Delete Objects Outside Frustum");
        step.from.frame=s.frame;
        step.from.selection=step.to.selection=shot;
        step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        return finishStructure(step,before,after,s.frame);
    }
public:
    void finishFrustumDelete(int kind,int shot,int frame,float nearZ,float farZ,
                             const FrustumObject *objects,int count,int skipped){
        auto panel=frustumView;frustumView=nullptr;
        if(!panel || shot!=s.shotId || shot!=frustumShot || frame!=s.frame || frame!=frustumFrame ||
           !panel->lightId.isEmpty() || panel->frame.isNull() || !panel->available())return;
        const auto pose=panel->currentPose();
        const float aspect=panel->cameraAspect();
        QSet<QString> ids;
        for(int i=0;i<count;++i)if(outsideCameraFrustum(objects[i],pose,aspect,nearZ,farZ))
            ids.insert(clipGuid(objects[i].guid));
        const auto shotId=s.uid(shot);
        const auto revision=s.revision;
        const auto camera=panel->useWork?tr("Work Camera"):tr("Scene Camera");
        QTimer::singleShot(0,this,[this,ids,shotId,revision,frame,kind,skipped,camera]{
            auto ready=[&]{return !closed && !openRequested && !movie && !running && !inGame && !take &&
                                  s.uid(s.shotId)==shotId && s.frame==frame && revision==s.revision;};
            if(!ready()){statusBar()->showMessage(tr("The scene changed. Check the frustum again."),4000);return;}
            QString missing=skipped?tr(" Skipped %n object(s) without live bounds.",nullptr,skipped):QString();
            if(ids.isEmpty()){
                statusBar()->showMessage(tr("No eligible objects are completely outside the %1 view.").arg(camera)+missing,6000);
                return;
            }
            const auto question=kind==1?tr("Remove %n model(s) from this shot?",nullptr,ids.size()):
                                        tr("Remove %n particle system(s) from this shot?",nullptr,ids.size());
            auto message=question+"\n\n"+tr("These objects are outside the %1 view at frame %2. They may be visible at other times. Objects with animation sets are kept.").arg(camera).arg(frame)+missing;
            const auto title=tr("Delete Objects Outside Frustum");
            if(QMessageBox::question(this,title,message,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            if(!ready()){statusBar()->showMessage(tr("The scene changed. Check the frustum again."),4000);return;}
            QApplication::setOverrideCursor(Qt::WaitCursor);
            QString error;
            try{error=removeFrustumObjects(shotId,ids);}
            catch(const std::exception &e){error=utf(e.what());}
            QApplication::restoreOverrideCursor();
            if(!error.isEmpty())QMessageBox::warning(this,title,error);
        });
    }
private:
