    // CQSFMPropertyEditorDelegate::OnAdoptOrphanedSceneElements (0x141420).
    // CMovieDoc 0x28e050 / 0x28df10 / 0x28dd40. A film starts a new
    // scene scope. Tracks in the same group share the "adopted" DAG.
    QString adoptSceneElements(const QList<QByteArray> &films){
        using namespace SessionFile;
        pause();
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || !s.film)
            return tr("Wait for the current frame to finish loading.");
        QByteArray before,after;int privateCount=0;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        int adopted=0;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            DmxWriter out;out.import(src,before);
            FrustumDelete::Cuts unchanged(before);
            auto dag=[&](int i){
                return i>=0 && QtLinkAccepts("DmeDag",QByteArray(src[i].type.data(),int(src[i].type.size())).constData());
            };
            auto makeDag=[&](const char *name){
                int id=out.add("DmeDag",name),tf=out.add("DmeTransform","unnamed");
                out.set(id,"transform",1,word(tf));out.set(id,"visible",4,flag(true));
                out.set(id,"shape",1,word(-1));
                out.set(tf,"position",10,real(0)+real(0)+real(0));
                out.set(tf,"orientation",13,real(0)+real(0)+real(0)+real(1));
                return id;
            };
            struct Visit {int clip,scene,group;};
            QList<Visit> work;
            for(const auto &id:films){
                int clip=Transfer::find(src,clipGuid(id.constData()));
                if(clip<0 || src[clip].type!="DmeFilmClip")return tr("A selected film clip is no longer available.");
                work.append(Visit{clip,-1,-1});
            }
            QSet<QPair<int,int>> visited;
            QHash<int,QSet<int>> members;
            QMap<int,QVector<int>> additions;
            const int original=int(src.nodes.size());
            auto wouldCycle=[&](int target,int scene){
                QList<int> pending{target};QSet<int> seen;
                while(!pending.isEmpty()){
                    int i=pending.takeLast();
                    if(i==scene)return true;
                    if(i<0 || seen.contains(i))continue;
                    seen.insert(i);
                    if(i<original)for(int child:src[i].refs("children"))pending.append(child);
                    pending.append(additions.value(i));
                }
                return false;
            };
            while(!work.isEmpty()){
                auto task=work.takeFirst();
                int clip=task.clip,scene=task.scene;
                bool film=src[clip].type=="DmeFilmClip";
                QPair<int,int> key(clip,film?-1:scene);
                if(visited.contains(key))continue;
                visited.insert(key);
                QVector<int> groups;
                if(film){
                    const auto *a=src[clip].find("scene");
                    if(a && (a->kind!=1 || !a->strings.empty()))
                        return tr("Cannot adopt objects into an external or invalid scene.");
                    scene=src[clip].ref("scene");
                    if(scene<0){
                        scene=makeDag("scene");
                        additions.insert(scene,QVector<int>{});
                        out.replaceField(src,clip,"scene",1,word(scene));
                    }else if(!dag(scene))return tr("The film clip's scene is not a DAG.");
                    task.group=-1;
                    groups.append(src[clip].ref("subClipTrackGroup"));
                    if(!members.contains(scene) && scene<original)
                        members.insert(scene,FrustumDelete::sceneElements(src,unchanged,scene));
                }
                auto &present=members[scene];
                for(int g:src[clip].refs("trackGroups"))groups.append(g);
                for(int g:groups){
                    if(g<0 || src[g].type!="DmeTrackGroup")continue;
                    int parent=task.group;
                    QVector<int> nested;
                    for(int t:src[g].refs("tracks")){
                        if(t<0 || src[t].type!="DmeTrack")continue;
                        for(int child:src[t].refs("children")){
                            if(child<0)continue;
                            nested.append(child);
                            if(src[child].type!="DmeChannelsClip" || src.num(t,"clipType")!=0)continue;
                            for(int ch:src[child].refs("channels")){
                                if(ch<0 || src[ch].type!="DmeChannel")continue;
                                int target=src[ch].ref("toElement");
                                // The retail cast is to CDmeDag directly. Transform
                                // and flex targets must not generate empty groups.
                                if(present.contains(target) || !dag(target))continue;
                                if(wouldCycle(target,scene))return tr("Adopting this scene element would create a cycle.");
                                if(parent<0){
                                    parent=makeDag("adopted");
                                    additions[scene].append(parent);
                                }
                                additions[parent].append(target);
                                present.unite(FrustumDelete::sceneElements(src,unchanged,target));
                                ++adopted;
                            }
                        }
                    }
                    for(int child:nested)work.append(Visit{child,scene,parent});
                }
            }
            if(additions.isEmpty()){
                statusBar()->showMessage(tr("No orphaned scene elements found."),5000);
                return {};
            }
            for(auto it=additions.cbegin();it!=additions.cend();++it){
                if(it.key()<original)out.appendRefs(src,it.key(),"children",it.value());
                else out.set(it.key(),"children",15,indexList(it.value()));
            }
            after=out.encode();
        }catch(const std::exception &e){return utf(e.what());}
        ClipHistory::Change step;step.label=tr("Adopt Orphaned Scene Elements");
        restoreLayerSelection(step,{});
        error=finishStructure(step,before,after,s.frame);
        if(error.isEmpty())statusBar()->showMessage(tr("Adopted %n scene element(s).",nullptr,adopted),5000);
        return error;
    }
    void addAdoptCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!item || !s.film)return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QList<QByteArray> films;
        for(auto row:rows){
            auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            FieldData info={};
            if(id.size()==16 && !films.contains(id) &&
               QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) &&
               info.owner && !strcmp(info.owner,"DmeFilmClip"))films.append(id);
        }
        // Retail 0x145c40 keys visibility on the clicked element, then acts
        // on every selected film clip.
        if(!films.contains(QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1())))return;
        // Retail menu text (0x1441c0) reads "Adapt"; the undo label says "Adopt".
        auto action=new QAction(tr("Adapt Orphaned Scene Elements"),&menu);
        connect(action,&QAction::triggered,this,[this,films]{
            auto error=adoptSceneElements(films);
            if(!error.isEmpty())QMessageBox::warning(this,tr("Adopt Orphaned Scene Elements"),error);
        });
        action->setToolTip(tr("Restore missing channel targets under an adopted group in each film clip's scene."));
        // Retail order: Remove Orphaned Channel Clips, Adapt..., Trim Handles...
        const auto present=menu.actions();
        for(int i=0;i+1<present.size();++i)if(present[i]->text()==tr("Remove Orphaned Channel Clips")){
            menu.insertAction(present[i+1],action);
            return;
        }
        menu.addAction(action);
    }
