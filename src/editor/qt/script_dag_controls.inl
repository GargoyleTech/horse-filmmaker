    QString scriptShot()const{
        auto shot=s.uid(s.shotId);
        for(const auto &clip:s.clips)if(!clip.lane && clip.id==shot && clip.begin<=s.frame && s.frame<clip.end)return shot;
        return {};
    }
    QString scriptObject()const{
        if(scriptShot().isEmpty())return {};
        auto rows=sets->selectedItems();
        if(rows.isEmpty())return {};
        auto row=rows.contains(sets->currentItem())?sets->currentItem():rows.last();
        for(;row;row=row->parent())if(!objectId(row).isEmpty())return objectId(row);
        return {};
    }
    QStringList scriptDags()const{
        QStringList ids;
        if(scriptShot().isEmpty())return ids;
        QSet<QTreeWidgetItem*> visited;
        // Qt's selection order matters. The last selected DAG is constrained.
        std::function<void(QTreeWidgetItem*)> visit=[&](QTreeWidgetItem *row){
            if(!row || visited.contains(row) || row->isHidden() || controlSuppressed(row))return;
            visited.insert(row);
            auto key=dagForItem(row);
            auto it=transforms.constFind(key);
            if(it!=transforms.constEnd() && it->shot==s.shotId && it->ref.dag){
                FieldData data={};
                if(QtScriptDagElement(s.film,it->ref.dag,data)){
                    auto id=clipGuid(data.id);
                    if(!ids.contains(id))ids<<id;
                }
                return;
            }
            // A control group represents its transform descendants.
            for(int i=0;i<row->childCount();++i)visit(row->child(i));
        };
        for(auto row:sets->selectedItems())visit(row);
        return ids;
    }
    bool scriptEvaluated()const{return shown==s.frame && !scriptShot().isEmpty();}
    QString sampleScriptRigs(){
        for(auto &node:pendingScene){
            if(!scriptEvaluated() || node.shot!=scriptShot() || !QtScriptHandleLocal(scriptDag(node.id),node.local))
                return tr("Unable to sample new scene object '%1'.").arg(node.name);
        }
        for(auto &rig:pendingRigs){
            if(rig.shot!=scriptShot() || !scriptEvaluated())return tr("Wait for the active shot before running a rig script.");
            QVector<ScriptBakeHandle> inputs;
            bool sample=false;
            QMap<QString,int> ids;
            for(int i=0;i<rig.handles.size();++i)ids[rig.handles[i].id]=i;
            for(auto &h:rig.handles){
                h.bake.dag=scriptDag(h.id);
                if(!QtScriptHandleLocal(h.bake.dag,h.local))return tr("Rig '%1': handle '%2' is missing.").arg(rig.name,h.name);
                if(!h.parent.isEmpty()){
                    if(!ids.contains(h.parent))return tr("Cannot resolve the parent of %1.").arg(h.name);
                    h.bake.parent=ids.value(h.parent);
                }
                sample|=h.bake.pos || h.bake.rot;
                inputs<<h.bake;
            }
            int failed=-1;
            if(sample)if(const char *reason=QtScriptBakeHandles(s.film,cameraGroups.value(rig.shot).host.shot,s.fps,
                    inputs.constData(),inputs.size(),failed,&rig,[](void *ctx,int i,int part,const PoseKey &key){
                        auto &handle=static_cast<ScriptRig*>(ctx)->handles[i];
                        if(handle.attachmentParent.isEmpty())handle.samples[part]<<key;
                    })){
                const QString handle=failed>=0 && failed<rig.handles.size()?rig.handles[failed].name:tr("source channels");
                return tr("Rig '%1', %2: %3.").arg(rig.name,handle,utf(reason));
            }
        }
        return {};
    }
    QString commitScriptConstraints(){
        if(!scriptEvaluated() || movie || openRequested)return tr("Wait for the current shot before adding a constraint.");
        if(!pendingFlatten.isEmpty() && !motionOps.isEmpty())
            return tr("Run motion edits and layer flattening in separate script submissions.");
        ClipHistory::Change step;
        step.label=!pendingFlatten.isEmpty()?tr("Flatten Animation Layers"):!pendingScene.isEmpty()?tr("Create Scene Objects"):!motionOps.isEmpty()?tr("Edit Motion"):
            (!scriptOperators.isEmpty() || !pendingRigs.isEmpty() || !pendingGroups.isEmpty())?tr("Edit Rig"):
            pendingConstraints.first().kind<0?tr("Remove Constraints"):tr("Create Constraint");
        if(scriptShot().isEmpty())return tr("Place the playhead in the active shot.");
        restoreLayerSelection(step,{});
        QByteArray before;int count=0;
        auto error=renderSession(before,count);
        if(!error.isEmpty())return error;
        QByteArray after=before;
        if(!motionOps.isEmpty()){
            error=writeScriptMotion(after,scriptShot(),cameraGroups.value(scriptShot()).host.shot);
            if(!error.isEmpty())return error;
        }
        if(!pendingScene.isEmpty()){
            error=writeScriptScene(after,pendingScene);
            if(!error.isEmpty())return error;
        }
        if(!pendingGroups.isEmpty()){
            error=writeScriptGroups(after,pendingGroups,false);
            if(!error.isEmpty())return error;
        }
        for(const auto &rig:pendingRigs){
            error=writeScriptRig(after,rig);
            if(!error.isEmpty())return error;
        }
        if(!pendingGroups.isEmpty()){
            error=writeScriptGroups(after,pendingGroups,true);
            if(!error.isEmpty())return error;
        }
        for(const auto &c:pendingConstraints){
            if(c.shot!=step.from.selection)return tr("The active shot changed while creating the constraint.");
            if(c.kind<0)error=removeScriptConstraints(after,c.shot,c.dags);
            else if(c.kind==4)error=writeScriptIK(after,c);
            else error=writeScriptConstraint(after,c);
            if(!error.isEmpty())return error;
        }
        if(!scriptOperators.isEmpty()){
            error=writeScriptOperators(after,step.from.selection);
            if(!error.isEmpty())return error;
        }
        if(!pendingFlatten.isEmpty()){
            QMap<QString,QString> mapped;
            error=writeFlattenBatch(after,s.film,pendingFlatten,true,mapped);
            if(!error.isEmpty())return error;
        }
        if(after==before)return {};
        return finishStructure(step,before,after,s.frame);
    }
    QMap<QString,QString> attachedScriptRigs(const QString &target)const{
        // Match the same target fields used by Python beginSelection().
        auto belongs=[&](int set){
            FieldData object={};
            for(auto key:{"gameModel","light","camera","particleSystem","dag"})
                if(QtScriptValue(s.film,set,nullptr,key,-1,object) && object.id && clipGuid(object.id)==target)return true;
            return false;
        };
        QMap<QString,QString> found;
        FieldData rig={},link={},set={},name={},transform={};
        for(int i=0;QtScriptValue(s.film,s.shotId,nullptr,"rigs",i,rig);++i){
            if(!rig.id || !QtScriptValue(s.film,rig.handle,nullptr,"transform",-1,transform) || !transform.id)continue;
            for(int j=0;QtScriptValue(s.film,rig.handle,nullptr,"animSetList",j,link);++j){
                if(link.id && QtScriptValue(s.film,link.handle,nullptr,"animationSet",-1,set) && set.id &&
                   belongs(set.handle) &&
                   QtScriptValue(s.film,rig.handle,nullptr,"name",-1,name) && name.type==5){
                    found.insert(clipGuid(rig.id),utf(static_cast<const char*>(name.value)));
                    break;
                }
            }
        }
        return found;
    }
    enum class BakeScope { Cancel, Selection, Shot };
    BakeScope chooseConstraintBake(){
        const auto range=motionDefaults.selection;
        if(timeline->mode!=1 || (range.ticks[0]==-INT_MAX && range.ticks[3]==INT_MAX))return BakeScope::Shot;
        int bounds[6];
        bool overlaps=timeline->motionSelection(bounds);
        QMessageBox box(QMessageBox::Question,tr("Bake Constraints"),
            tr("Baking removes the constraints from the entire shot."),QMessageBox::Cancel,this);
        box.setObjectName("constraintBakeScope");
        box.setInformativeText(overlaps?
            tr("Bake Selection applies the current falloff and keeps the original motion outside the selection. Bake Entire Shot replaces motion throughout the shot."):
            tr("The time selection is outside this shot. Move it into the shot or bake the entire shot."));
        auto part=box.addButton(tr("Bake Selection"),QMessageBox::AcceptRole);
        part->setObjectName("bakeSelection");part->setEnabled(overlaps);
        auto all=box.addButton(tr("Bake Entire Shot"),QMessageBox::ActionRole);
        all->setObjectName("bakeEntireShot");
        box.setDefaultButton(QMessageBox::Cancel);box.setEscapeButton(QMessageBox::Cancel);
        box.exec();
        if(box.clickedButton()==part && overlaps)return BakeScope::Selection;
        return box.clickedButton()==all?BakeScope::Shot:BakeScope::Cancel;
    }
    QString bakeDagConstraints(const QStringList &ids,BakeScope scope){
        if(scope==BakeScope::Cancel)return {};
        if(ids.isEmpty() || !scriptEvaluated() || movie || openRequested || scriptRunning)
            return tr("Wait for the current shot before baking constraints.");
        ClipHistory::Change step;
        step.label=tr("Bake Constraints");
        if(scriptShot().isEmpty())return tr("Place the playhead in the active shot.");
        restoreLayerSelection(step,{});
        const auto &range=motionDefaults.selection;
        int edge[4]={-INT_MAX,-INT_MAX,INT_MAX,INT_MAX};
        bool partial=scope==BakeScope::Selection;
        if(partial){
            int bounds[6];
            if(!timeline->motionSelection(bounds))return tr("The time selection does not intersect this shot.");
            auto track=markTracks.constFind(step.from.selection);
            if(track==markTracks.cend() || !track->host.convert)return tr("Cannot resolve the shot clock.");
            qint64 head=range.relative?qRound64(s.frame*10000./s.fps):0;
            for(int i=0;i<4;++i){
                if(range.ticks[i]==-INT_MAX || range.ticks[i]==INT_MAX)continue;
                qint64 time=range.ticks[i]+head;
                if(time<=-INT_MAX || time>=INT_MAX)return tr("Selection outside the movie clock.");
                edge[i]=track->host.convert(track->host,int(time),false);
                if(i && edge[i]<edge[i-1])return tr("Invalid time selection.");
            }
        }
        QByteArray before;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        auto after=before;
        error=bakeScriptMotion(after,step.from.selection,{},cameraGroups.value(step.from.selection).host.shot,ids,partial?edge:nullptr);
        if(!error.isEmpty())return error;
        error=removeScriptConstraints(after,step.from.selection,ids);
        if(!error.isEmpty())return error;
        return finishStructure(step,before,after,s.frame);
    }
    QString detachScriptRigs(const QStringList &rigs,bool bake=false,bool all=false,const QString &nativeModel={},const QString &setObject={}){
        if(rigs.isEmpty())return {};
        if(!scriptEvaluated() || movie || openRequested || scriptRunning)return tr("Wait for the current shot before detaching a rig.");
        ClipHistory::Change step;
        // CQAnimationSetEditorController::DetachRig (0x94920) undo name.
        step.label=all?tr("Detach all rigs"):bake?tr("Bake Motion and Remove Rig"):tr("Detach Animation Rig");
        if(scriptShot().isEmpty())return tr("Place the playhead in the active shot.");
        restoreLayerSelection(step,{});
        // Retail SelectNode (0x94280) reselects the animation set's node
        // once the rig is gone; its handles no longer exist.
        if(!setObject.isEmpty()){
            step.to.selectedControls=QStringList{"set/"+setObject};
            step.to.object=setObject;
        }
        QByteArray before;int count=0;
        auto error=renderSession(before,count);
        if(!error.isEmpty())return error;
        QByteArray after=before;
        // Serialize the proposed native removal without touching the live
        // biped or its undo stack. Commit both kinds of rig in one reload.
        if(!nativeModel.isEmpty()){
            if(!Biped::known(nativeModel) || !Biped::freeHandles(Biped::current(nativeModel)))
                return tr("Unlock the rig and its dependent controls before removing it.");
            error=renderSession(after,count,nullptr,nativeModel);
            if(!error.isEmpty())return error;
        }
        if(bake){
            error=bakeScriptMotion(after,step.from.selection,rigs.first(),cameraGroups.value(step.from.selection).host.shot);
            if(!error.isEmpty())return error;
        }
        error=removeScriptRigs(after,step.from.selection,rigs);
        if(!error.isEmpty())return error;
        if(before==after)return {};
        return finishStructure(step,before,after,s.frame);
    }
    void executeMenuScript(const QString &path);
    bool deferForInsertedModels(const QString &path);
    void runDeferredScript();
    void loadRigScript(QString modelPath);
    void addAnimSetScripts(QMenu *menu);
    void addDagScripts(QMenu &menu);
