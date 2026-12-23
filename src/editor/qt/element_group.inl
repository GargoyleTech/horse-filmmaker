    // CQPropertyEditorTreeView::Slot101_1342c0 keeps only top-level rows.
    QVector<SessionFile::GroupEdge> elementGroupSelection(QTreeWidgetItem *clicked=nullptr){
        auto rows=elements->selectedItems();
        if(clicked && !rows.contains(clicked))rows={clicked};
        QSet<QTreeWidgetItem*> selected(rows.cbegin(),rows.cend());
        QVector<SessionFile::GroupEdge> edges;
        bool destination=false;
        for(auto row:rows){
            auto parent=row->parent();
            if(!parent)return {};
            bool covered=false;
            for(auto p=parent;p;p=p->parent())if(selected.contains(p)){covered=true;break;}
            if(covered)continue;
            auto child=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            if(child.size()!=16 || !QtLinkAccepts("DmeDag",rowClass(row).toUtf8().constData()))return {};
            auto header=row;
            int index=-1;
            if(parent->data(0,ArrayRole).isValid()){
                header=parent->data(0,StartRole).isValid()?parent->parent():parent;
                auto text=rowLabel(row);bool ok=false;
                index=text.mid(1,text.size()-2).toInt(&ok);
                if(!ok || index<0 || !header)return {};
            }
            auto owner=header->parent();
            if(!owner || !owner->data(0,HandleRole).isValid())return {};
            auto id=QByteArray::fromHex(owner->data(0,GuidRole).toString().toLatin1());
            auto name=rowLabel(header).toUtf8();
            if(id.size()!=16)return {};
            destination=QtLinkAccepts("DmeDag",rowClass(owner).toUtf8().constData());
            if(name=="children" && destination && index>=0){
                // The ordinary paste path excludes DAG children. The group
                // writer validates the complete move and checks ancestry.
                FieldData info={};
                if(!fieldSchema || !fieldSchema(s.film,owner->data(0,HandleRole).toInt(),nullptr,
                    "children",0,CheckField,info) || info.type!=15 || !info.id ||
                    QByteArray(static_cast<const char*>(info.id),16)!=id)return {};
            }else{
                LinkTarget target;
                if(!linkTarget(row,target) || !target.nullable || target.current!=child ||
                   target.key.guid!=id || target.key.index!=index || target.key.name!=name)return {};
                destination=destination && QtLinkAccepts(target.expected.constData(),"DmeDag");
            }
            edges.append(SessionFile::GroupEdge{id,name,child,index});
        }
        if(!destination)edges.clear();
        return edges;
    }
    void groupElementRows(QTreeWidgetItem *clicked=nullptr){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)return;
        pause();
        auto edges=elementGroupSelection(clicked);
        if(edges.isEmpty()){
            statusBar()->showMessage(tr("Select scene objects under an editable scene node."),5000);return;
        }
        // Retail Group_1326d0 (group_1326d0.cpp:24-110) never asks, even
        // for mixed parents: the group joins the last item's parent
        // attribute and the step is undoable.
        const auto &last=edges.last();
        QByteArray before;int count=0;
        auto error=renderSession(before,count);
        if(error.isEmpty())try{
            int group=-1,index=-1;
            auto after=SessionFile::groupElements(before,edges,group,&index);
            error=commitArray(FieldKey{last.owner,last.name,last.index},index,tr("Group"),before,after);
        }catch(const std::exception &ex){error=QString::fromLocal8Bit(ex.what());}
        if(!error.isEmpty())QMessageBox::warning(this,tr("Group"),error);
    }
