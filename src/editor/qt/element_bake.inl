    // Retail property delegate bakes each selected DAG recursively in one undo scope.
    void addBakeCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!s.film || !item)return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QList<QByteArray> dags;
        for(auto row:rows){
            auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            if(id.size()==16 && !dags.contains(id) && QtScriptDagById(s.film,id.constData()))
                dags.append(id);
        }
        // Retail 0x145c40 shows the action only when the clicked row is a DAG.
        if(!dags.contains(QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1())))return;
        auto film=s.film;
        menu.addAction(tr("Bake static transforms"),this,[this,dags,film]{
            pause();
            if(s.film!=film || movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || !s.film){
                QMessageBox::information(this,tr("Bake Static Transforms"),tr("Wait for the current frame to finish loading."));return;
            }
            QByteArray before,after;int privateCount=0;
            auto error=renderSession(before,privateCount);
            if(error.isEmpty())try{
                after=before;
                // Each selected DAG is a separate recursive operation, as in retail.
                // Reparse between roots so overlapping selections see earlier edits.
                for(const auto &id:dags){
                    dmx::Document src(dmx::Bytes(after.begin(),after.end()));
                    const QString guid=clipGuid(id.constData());
                    int index=Transfer::find(src,guid);
                    if(index<0 || !QtScriptDagById(s.film,id.constData()))
                        throw std::runtime_error("A selected DAG is no longer available.");
                    after=SessionFile::StaticBake::Writer(src,after).applyDags({guid});
                }
                if(after==before){
                    statusBar()->showMessage(tr("No static transforms to bake."),4500);return;
                }
                ClipHistory::Change step;step.label=tr("Bake Static Transforms");
                restoreLayerSelection(step,{});
                error=finishStructure(step,before,after,s.frame);
            }catch(const std::exception &e){error=utf(e.what());}
            if(!error.isEmpty())QMessageBox::warning(this,tr("Bake Static Transforms"),error);
        });
    }
