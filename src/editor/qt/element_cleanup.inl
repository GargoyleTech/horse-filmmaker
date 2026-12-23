    // Retail property delegate cleanup commands act on selected elements, not
    // the timeline selection. Keep those GUIDs as the explicit targets.
    void addCleanupCommands(QMenu &menu,QTreeWidgetItem *item){
        if(!s.film || !item)return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QStringList films,clips;
        for(auto row:rows){
            auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            FieldData info={};
            if(id.size()!=16 || !QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) || !info.owner)continue;
            auto guid=QString::fromLatin1(id.toHex());
            if(!strcmp(info.owner,"DmeFilmClip")){
                if(!films.contains(guid))films<<guid;
                if(!clips.contains(guid))clips<<guid;
            }else if(!strcmp(info.owner,"DmeChannelsClip") && !clips.contains(guid))clips<<guid;
        }
        // ExtendMenu 0x145c40 keys visibility on the clicked row: the film
        // block (Replace, Orphaned, Adapt, Trim) needs a DmeFilmClip and the
        // key reduction entry any DmeClip. The selection only supplies targets.
        // The separator before Replace in Timeline comes from the caller.
        FieldData clicked={};
        const auto clickedId=QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1());
        if(clickedId.size()!=16 || !QtScriptValue(s.film,-1,clickedId.constData(),nullptr,-1,clicked) ||
           !clicked.owner || !QtLinkAccepts("DmeClip",clicked.owner))return;
        auto film=s.film;
        if(!strcmp(clicked.owner,"DmeFilmClip") && !films.isEmpty()){
            // Retail order: Remove Orphaned Channel Clips, Adapt Orphaned
            // Scene Elements (inserted by addAdoptCommand), Trim Handles...
            menu.addAction(tr("Remove Orphaned Channel Clips"),this,[this,films,film]{
                if(s.film==film)cleanTimeline(films,"orphan");
            });
            menu.addAction(tr("Trim Handles..."),this,[this,films,film]{
                if(s.film==film)cleanTimeline(films,"trimFilms");
            });
        }
        menu.addAction(tr("Remove Redundant Keys in Logs"),this,[this,clips,film]{
            if(s.film!=film || movie || openRequested)return;
            // A clicked sound or effects clip has no logs to reduce.
            if(clips.isEmpty()){statusBar()->showMessage(tr("Nothing to clean up."),4500);return;}
            // The shared log writer visits the active movie's film hierarchy.
            // Refuse a mixed request if any selected clip would be skipped.
            QByteArray before;QMap<int,int> copies;
            auto error=renderBase(before,nullptr,copies);
            if(error.isEmpty())try{
                dmx::Document src(dmx::Bytes(before.begin(),before.end()));
                QSet<QString> reachable;QSet<int> visited;
                std::function<void(int)> visit=[&](int f){
                    if(f<0 || visited.contains(f) || src[f].type!="DmeFilmClip")return;
                    visited.insert(f);reachable.insert(clipGuid(src[f].guid.data()));
                    int picture=src[f].ref("subClipTrackGroup");
                    if(picture>=0)for(int t:src[picture].refs("tracks"))if(t>=0)
                        for(int c:src[t].refs("children"))if(c>=0)visit(c);
                    for(int g:src[f].refs("trackGroups"))if(g>=0 && g!=picture)
                        for(int t:src[g].refs("tracks"))if(t>=0 && src.num(t,"clipType")==0)
                            for(int c:src[t].refs("children"))if(c>=0 && src[c].type=="DmeChannelsClip")
                                reachable.insert(clipGuid(src[c].guid.data()));
                };
                visit(src[0].ref("activeClip"));
                for(const auto &id:clips)if(!reachable.contains(id)){
                    error=tr("Key reduction currently requires clips in the active movie hierarchy.");break;
                }
            }catch(const std::exception &e){error=utf(e.what());}
            if(!error.isEmpty()){
                QMessageBox::warning(this,tr("Remove Redundant Keys in Logs"),error);return;
            }
            cleanTimeline(clips,"reduce");
        });
        // No separator: retail 0x145c40 follows with Remove Constant Valued
        // Channels (addConstantCommand) under the same clip condition.
    }

