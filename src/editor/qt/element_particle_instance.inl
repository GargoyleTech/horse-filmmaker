    // OnCreateParticleSystemInstance and CDmeGameParticleSystem::CreateInstance.
    // Render first so an existing instance includes uncommitted operator edits.
    // An object created this session may have different preview and saved IDs.
    QString makeParticleInstance(const QByteArray &guid){
        using namespace SessionFile;
        pause();
        if(!s.film || movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        if(guid.size()!=16)return tr("Select a particle system.");
        QByteArray before,after;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int index=Transfer::find(src,clipGuid(guid.constData()));
            if(index<0 || src[index].type!="DmeGameParticleSystem")
                return tr("The particle system is no longer available.");
            const auto &system=src[index];
            auto field=system.find("particleSystemDefinition");
            if(field && (field->kind!=1 || !field->strings.empty()))
                return tr("The particle definition is external or invalid.");
            auto type=system.find("particleSystemType");
            if(type && type->kind!=5)return tr("Invalid particle system name.");
            DmxWriter out;out.import(src,before);
            int root=system.ref("particleSystemDefinition"),next=-1;
            QMap<int,int> copied;
            if(root>=0){
                // Retail re-instancing copies the entire graph, including
                // child definitions, even if it is already private.
                next=ParticleDefs::copyNode(out,src,before,root,copied);
            }else{
                auto name=ParticleDefs::raw(system.str("particleSystemType"));
                auto file=ParticleDefs::raw(system.str("particleSystemFile"));
                if(name.isEmpty())return tr("This system has no effect name or definition.");
                if(!ParticleDefs::client)return tr("The particle client is unavailable.");
                // Unlike the active shot, an unplayed shot may never have
                // registered its PCF. Load only through the mounted catalog.
                if(particleCatalog && !particleCatalog->Load(file.constData(),name.constData()))
                    return tr("Could not load the particle effect %1.").arg(QString::fromUtf8(name));
                next=ParticleDefs::write(out,ParticleDefs::snapshot(QString::fromUtf8(name)));
            }
            if(next<0)return tr("The particle definition could not be copied.");
            out.replaceField(src,index,"particleSystemDefinition",1,word(next));
            out.replaceField(src,index,"particleSystemType",5,out.text(""));
            after=out.encode();
            if(!copied.isEmpty()){
                // Reclaim only nodes that have lost their last outside
                // reference. Preserve shared roots and their full subgraphs.
                QSet<int> drop;
                for(auto it=copied.cbegin();it!=copied.cend();++it)drop.insert(it.key());
                QList<int> keep;
                for(int i=0;i<int(src.nodes.size());++i)if(!copied.contains(i))
                    for(const auto &a:src[i].attrs){
                        if(i==index && a.name=="particleSystemDefinition")continue;
                        for(int ref:a.refs)if(drop.remove(ref))keep<<ref;
                    }
                while(!keep.isEmpty()){
                    int i=keep.takeLast();
                    for(const auto &a:src[i].attrs)
                        for(int ref:a.refs)if(drop.remove(ref))keep<<ref;
                }
                if(!drop.isEmpty()){
                    dmx::Document replaced(dmx::Bytes(after.begin(),after.end()));
                    DmxWriter compact;compact.import(replaced,after);
                    compact.eraseElements(replaced,drop);after=compact.encode();
                }
            }
        }catch(const std::exception &e){return utf(e.what());}
        return commitArray(FieldKey{guid,"particleSystemDefinition",-1},-1,tr("Instance Particle System"),before,after);
    }
    void addInstanceCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!s.film || !item || (item->isSelected() && elements->selectedItems().size()!=1))return;
        auto guid=QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1());
        FieldData info={};
        if(guid.size()!=16 || !QtScriptValue(s.film,-1,guid.constData(),nullptr,-1,info) ||
           !info.owner || strcmp(info.owner,"DmeGameParticleSystem"))return;
        for(const auto &p:particles)if(p.added && p.handle==info.handle){
            guid=QByteArray::fromHex(p.id.toLatin1());break;
        }
        auto key=clipGuid(guid.constData());
        auto film=s.film;
        // Retail 0x145c40 adds a separator before this action.
        menu.addSeparator();
        auto action=menu.addAction(tr("Instance Particle System"),this,[this,guid,film]{
            if(film!=s.film)return;
            auto error=makeParticleInstance(guid);
            if(!error.isEmpty())QMessageBox::warning(this,tr("Instance Particle System"),error);
        });
        auto def=ParticleDefs::get(key);
        action->setToolTip(def.bytes.isEmpty()?tr("Embed a private copy of the effect in the session."):
            tr("Make a fresh private copy including all current edits and child effects."));
        if(def.bytes.isEmpty())return;
        try{
            dmx::Document graph(dmx::Bytes(def.bytes.begin(),def.bytes.end()));
            auto submenu=menu.addMenu(tr("Edit Particle System Definition"));
            for(int i=0;i<int(graph.nodes.size());++i)if(graph[i].type=="DmeParticleSystemDefinition"){
                auto name=QString::fromUtf8(ParticleDefs::raw(graph[i].name));
                if(name.isEmpty())name=tr("Unnamed effect %1").arg(i);
                submenu->addAction(name.replace("&","&&"),this,[this,key,i,film,uid=def.uid]{
                    if(film==s.film && !openRequested && ParticleDefs::get(key).uid==uid)editDefinition(key,i);
                });
            }
        }catch(const std::exception &e){action->setToolTip(utf(e.what()));}
    }
