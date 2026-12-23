#include "element_mute.inl"
    // Resolve array pages directly through the same reader as inspectBranch.
    // This also covers children whose rows have never been expanded.
    void toggleElementVisibility(QTreeWidgetItem *clicked=nullptr,int show=-1){
        if(!inspectRead || !fieldSchema || openRequested || movie)return;
        pause();
        auto rows=elements->selectedItems();
        if(clicked && !rows.contains(clicked))rows={clicked};
        // Stock OnToggleVisibility (0x10135b60) passes bTopOnly to
        // Slot101_1342c0: rows under a selected ancestor are not toggled.
        {
            const QSet<QTreeWidgetItem*> selected(rows.cbegin(),rows.cend());
            rows.erase(std::remove_if(rows.begin(),rows.end(),[&selected](QTreeWidgetItem *row){
                for(auto p=row->parent();p;p=p->parent())if(selected.contains(p))return true;
                return false;
            }),rows.end());
        }
        QSet<QByteArray> targets;
        for(auto item:rows){
            if(item->data(0,ArrayRole).isValid()){
                auto name=item->data(0,ArrayRole).toString().toUtf8();
                int owner=item->data(0,HandleRole).toInt();
                FieldData array={};
                if(!fieldSchema(s.film,owner,nullptr,name.constData(),0,CheckField,array) || array.type!=15)continue;
                bool page=item->data(0,StartRole).isValid();
                int start=page?item->data(0,StartRole).toInt():0;
                int end=page?start+128:item->data(0,SizeRole).toInt();
                for(int offset=start;offset<end;offset+=128)
                    inspectRead(owner,name.constData(),offset,[](void *ctx,const char*,const char*,const char*,int,const void *id,int){
                        if(id)static_cast<QSet<QByteArray>*>(ctx)->insert(QByteArray(static_cast<const char*>(id),16));
                    },&targets);
            }else if(item->data(0,GuidRole).isValid()){
                targets.insert(QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1()));
            }
        }
        struct Change {
            QString id;
            bool shown;
            enum Kind {Light,Muted,Field} kind;
            FieldKey key;
        };
        QVector<Change> changes;
        bool anyShown=false;
        for(const auto &id:targets){
            if(id.size()!=16)continue;
            auto guid=clipGuid(id.constData());
            auto light=lights.constFind(guid);
            if(light!=lights.cend()){
                if(light->driven&DriveVisibility)continue;
                changes.append(Change{guid,light->state.visible,Change::Light});
            }else{
                FieldData info={};
                if(!fieldSchema(s.film,-1,id.constData(),"visible",0,CheckField,info))continue;
                bool inverse=info.type==0;
                bool muted=false;
                if(inverse && elementMute(guid,muted)){
                    changes.append(Change{guid,!muted,Change::Muted});
                }else{
                    FieldKey key{id,inverse?"mute":"visible"};
                    FieldChange state;state.type=4;
                    if(!fieldRead(-1,key,state) || state.type!=4 || state.value.size()!=1 ||
                       (!materialOwners.contains(id) && !originalOwner(id)))continue;
                    changes.append(Change{guid,(state.value[0]!=0)!=inverse,Change::Field,key});
                }
            }
            anyShown|=changes.last().shown;
        }
        if(changes.isEmpty()){
            statusBar()->showMessage(tr("Select elements with editable visibility or mute settings."),4000);return;
        }
        // Stock 0x101354e0 toggles the whole selection in one direction.
        // Explicit Show/Hide use the same resolver and undo grouping.
        const bool makeShown=show<0?!anyShown:show!=0;
        if(std::none_of(changes.cbegin(),changes.cend(),[makeShown](const Change &entry){return entry.shown!=makeShown;})){
            statusBar()->showMessage(tr("The editable elements already have the requested visibility."),4000);return;
        }
        history.beginMacro(show<0?tr("Toggle Visibility"):makeShown?tr("Show Elements"):tr("Hide Elements"));
        int changed=0,failed=0;
        for(const auto &entry:changes){
            if(entry.shown==makeShown)continue;
            if(entry.kind==Change::Light){
                auto l=lights.value(entry.id);l.state.visible=makeShown;
                history.push(new LightChange(l));
            }else if(entry.kind==Change::Muted){
                bool muted=!makeShown;
                if(!elementMute(entry.id,muted,true)){++failed;continue;}
            }else{
                bool value=entry.key.name=="mute"?!makeShown:makeShown;
                if(!submitField(entry.key,value?"1":"0")){++failed;continue;}
            }
            ++changed;
        }
        history.endMacro();
        refreshElements();
        statusBar()->showMessage(tr("Changed visibility on %1 element(s). Skipped %2 unavailable or protected element(s).")
            .arg(changed).arg(targets.size()-changes.size()+failed),4000);
    }
