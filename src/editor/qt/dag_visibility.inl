    // Retail GetDag_8d220 resolves a single-child parent named after the
    // animation set before consulting its target. A particle visibility
    // channel owns timing, so use a separate parent switch for it.
    struct DagEye {
        QString owner;
        bool shown=true,wrap=false;
    };
    QMap<QString,DagEye> dagEyes;
    void refreshDagEyes(){
        dagEyes.clear();
        for(auto it=sceneRows.cbegin();it!=sceneRows.cend();++it){
            const auto &id=it.key();
            auto node=hierarchy.nodes.value(id);
            auto parent=hierarchy.nodes.value(node.parent);
            bool wrapper=node.set>=0 && node.parent!=hierarchy.root && parent.folder &&
                parent.children.size()==1 && parent.children.first()==id && parent.label==node.label;
            bool particle=particles.contains(id);
            if(!node.folder && !wrapper && !particle)continue;
            DagEye eye{wrapper?node.parent:id};
            auto owner=hierarchy.nodes.value(eye.owner);
            if(!wrapper && particle && (node.set>=0 || createdParticles.contains(id)) &&
               !node.parent.isEmpty() && (createdParticles.contains(id) || particles.value(id).current.size()==6 ||
               drivenFields.value(QByteArray::fromHex(id.toLatin1())).contains("visible"))){
                eye.wrap=true;
            }else if(!owner.created){
                FieldKey key{QByteArray::fromHex(eye.owner.toLatin1()),"visible"};
                FieldChange value;value.type=4;
                if(!fieldRead(-1,key,value) || value.value.size()!=1 || !originalOwner(key.guid))continue;
                eye.shown=value.value[0]!=0;
            }
            dagEyes.insert(id,eye);
            it.value()->setCheckState(0,eye.shown?Qt::Checked:Qt::Unchecked);
        }
        // Resolve the scene chain even in flat view, where no ancestor
        // items exist. Keep the displayed state separate from CheckStateRole.
        QMap<QString,bool> hidden;
        for(auto it=sceneRows.cbegin();it!=sceneRows.cend();++it){
            auto row=it.value();
            if(!row->data(0,Qt::CheckStateRole).isValid())continue;
            auto eye=dagEyes.value(it.key());
            QString tip=eye.wrap?tr("Toggle visibility without changing particle timing"):
                eye.owner.isEmpty()?tr("Toggle Visibility"):
                eye.owner!=it.key()?tr("Toggle animation set parent visibility"):tr("Toggle visibility of this branch");
            auto parent=hierarchy.nodes.value(it.key()).parent;
            bool blocked=false;
            for(int depth=0;!parent.isEmpty() && depth<hierarchy.nodes.size();++depth){
                auto node=hierarchy.nodes.constFind(parent);
                if(node==hierarchy.nodes.cend())break;
                if(parent!=eye.owner && !node->created && node->folder){
                    if(!hidden.contains(parent)){
                        auto group=dagEyes.constFind(parent);
                        if(group!=dagEyes.cend() && group->owner==parent)hidden[parent]=!group->shown;
                        else{
                            FieldKey key{QByteArray::fromHex(parent.toLatin1()),"visible"};
                            FieldChange value;value.type=4;
                            hidden[parent]=fieldRead(-1,key,value) && value.value.size()==1 && !value.value[0];
                        }
                    }
                    if(hidden.value(parent)){
                        blocked=true;
                        tip+=tr("\nHidden by %1").arg(node->label.isEmpty()?tr("parent group"):node->label);
                        break;
                    }
                }
                parent=node->parent;
            }
            row->setData(2,Qt::UserRole,blocked);
            row->setToolTip(2,tip);
        }
    }
    QString writeDagEye(const QString &id,const DagEye &eye,bool shown){
        if(movie || openRequested || take || inGame || scriptRunning || this->shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        pause();
        auto owner=hierarchy.nodes.value(eye.owner);
        // 0x1d5ee0 names the undo step after the DAG it edits.
        auto label=tr("Set Dag '%1' %2").arg(owner.label,shown?tr("Visible"):tr("Not Visible"));
        if(!eye.wrap && !owner.created && !hierarchy.dirty.contains(eye.owner)){
            FieldKey key{QByteArray::fromHex(eye.owner.toLatin1()),"visible"};
            FieldChange before;
            if(!fieldRead(-1,key,before) || before.type!=4 || before.value.size()!=1 || !originalOwner(key.guid))
                return tr("Cannot edit this visibility flag.");
            auto next=before;next.value=QByteArray(1,shown?1:0);
            if(next.value==before.value)return {};
            if(!applyField(key,next)){applyField(key,before);return tr("Cannot edit this visibility flag.");}
            auto command=new FieldCommand(key,before,next);
            command->setText(label);history.push(command);
            return {};
        }
        // Pending hierarchy edits have no native parent yet. Materialize
        // the hierarchy and visibility together in the structural journal.
        QByteArray before,after;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        try{
            using namespace SessionFile;
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int index=Transfer::find(src,eye.owner);
            DmxWriter out;out.import(src,before);
            if(eye.wrap){
                if(src[index].type!="DmeGameParticleSystem" || shown)return tr("Invalid particle target.");
                int parent=Transfer::find(src,owner.parent);
                auto children=src[parent].find("children");
                if(!children || children->kind!=15 || !children->strings.empty() ||
                   std::count(children->refs.begin(),children->refs.end(),index)!=1)
                    return tr("The particle parent has changed.");
                int group=out.add("DmeDag",owner.label.toUtf8());
                int transform=out.add("DmeTransform","unnamed");
                auto zero=real(0)+real(0)+real(0);
                out.set(transform,"position",10,zero);out.set(transform,"orientation",13,zero+real(1));
                out.set(group,"transform",1,word(transform));out.set(group,"shape",1,word(-1));
                out.set(group,"children",15,refs({index}));out.set(group,"visible",4,flag(false));
                QVector<int> links;
                for(int child:children->refs)links.append(child==index?group:child);
                out.replaceField(src,parent,"children",15,indexList(links));
            }else{
                if(src[index].type!="DmeDag" || channelUsesField(src,index,"visible"))
                    return tr("This group has an animated visibility flag.");
                out.replaceField(src,index,"visible",4,flag(shown));
            }
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
        ClipHistory::Change step;
        step.from.selection=step.to.selection=s.uid(s.shotId);
        step.from.object=step.to.object=id;
        step.from.frame=s.frame;
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        step.label=label;
        return finishStructure(step,before,after,s.frame);
    }
