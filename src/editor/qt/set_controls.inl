    // DeleteAnimationSets (0x8e570) aborts its undo scope and refuses when
    // a selected set targets the film clip's current camera. The message
    // box is shown here, so callers return an empty error afterwards.
    bool refuseCameraDelete(const QStringList &objects){
        const auto current=cameraGroups.value(s.uid(s.shotId)).selected;
        if(current.isEmpty() || !objects.contains(current))return false;
        // transferSets holds a wait cursor around the edit.
        QApplication::setOverrideCursor(Qt::ArrowCursor);
        QMessageBox::warning(this,tr("Invalid Operation"),tr("Can't delete the animationset for the current camera!"));
        QApplication::restoreOverrideCursor();
        return true;
    }
    void runSetCommand(QString object,bool duplicate){
        auto error=editSet(object,duplicate);
        if(!error.isEmpty())QMessageBox::warning(this,tr("Animation Set Editor"),error);
    }
    QString editSet(QString object,bool duplicate){
        // Native handles can have their high bit set. Only -1 is invalid.
        if(movie || openRequested || shown!=s.frame || s.shotId==-1 || object.isEmpty() ||
           !hierarchy.nodes.contains(object) || hierarchy.nodes.value(object).groupOnly())
            return tr("Select a single animation set on the current frame.");
        pause();
        if(!duplicate && refuseCameraDelete({object}))return {};
        if(hierarchy.nodes.value(object).dagSet)
            return duplicate?duplicateSelection({object}):copyToBuffer(-1,false,{object},true);
        if(Biped::active.contains(object))return tr("Remove the biped rig before editing this set.");
        auto shot=s.uid(s.shotId);
        ClipHistory::Change step;
        step.label=duplicate?tr("Duplicate Animation Set"):tr("Delete AnimationSets");
        step.from.frame=s.frame;step.from.object=object;
        step.from.selection=step.to.selection=shot;
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        int privateCount=0;
        QMap<int,int> copies;
        QByteArray after;
        auto error=renderBase(after,nullptr,copies);
        if(!error.isEmpty())return error;
        QByteArray before=after;
        error=SessionFile::encodeOverrides(before,privateCount,copies);
        if(!error.isEmpty())return error;
        if(duplicate){
            error=duplicateSetData(after,shot,object,copies);
            if(!error.isEmpty())return error;
            // A generated animation set gets a new GUID on export. The
            // corresponding model GUID remains stable across serialization.
            try{
                dmx::Document doc(dmx::Bytes(after.begin(),after.end()));
                for(auto i=copies.constBegin();i!=copies.constEnd();++i)
                    if(SceneTree::guid(doc,i.key())==object)step.to.object=SceneTree::guid(doc,i.value());
            }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
            if(step.to.object.isEmpty())return tr("Could not locate the duplicate model.");
            error=SessionFile::encodeOverrides(after,privateCount,copies);
        }else{
            after=before;
            error=deleteSetData(after,shot,object);
        }
        if(!error.isEmpty())return error;
        return finishStructure(step,before,after,s.frame);
    }
