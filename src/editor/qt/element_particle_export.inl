    // Retail CollectParticleSystemDefinitions (0x13e110) and export
    // (0x1400e0). Build a separate document so names and lookup flags
    // never change on the running session or on mounted effects.
    struct ParticleExport {
        SessionFile::DmxWriter doc;
        QVector<int> definitions;
        QStringList names;
        int skipped=0;
        void gather(const QByteArray &data,const QList<QByteArray> &ids){
            using namespace SessionFile;
            dmx::Document src(dmx::Bytes(data.begin(),data.end()));
            int root=doc.add("DmElement","particles");
            doc.set(root,"editorType",5,doc.text("particleSystemDefinitionList"));
            QMap<int,int> copied;
            QSet<int> seen;
            QList<int> pending;
            for(auto &id:ids){
                int index=Transfer::find(src,clipGuid(id.constData()));
                if(index<0)throw std::runtime_error("A selected element is no longer available.");
                pending<<index;
            }
            while(!pending.isEmpty()){
                int index=pending.takeFirst();
                if(index<0 || seen.contains(index))continue;
                seen.insert(index);
                auto &node=src[index];
                if(node.type=="DmeParticleSystemDefinition"){
                    ParticleDefs::copyNode(doc,src,data,index,copied,0,&definitions);
                }else if(node.type=="DmeGameParticleSystem"){
                    int definition=node.ref("particleSystemDefinition");
                    if(definition>=0){
                        if(src[definition].type!="DmeParticleSystemDefinition")
                            throw std::runtime_error("Invalid particle definition reference.");
                        pending.prepend(definition);
                    }else if(ids.size()==1 && clipGuid(node.guid.data())==clipGuid(ids.first().constData())){
                        // Allow a named, uninstanced system to be exported
                        // directly without committing an instance to the film.
                        auto effect=QString::fromUtf8(ParticleDefs::raw(node.str("particleSystemType")));
                        if(effect.isEmpty())throw std::runtime_error("This system has no effect or instance.");
                        auto file=ParticleDefs::raw(node.str("particleSystemFile"));
                        if(particleCatalog && !particleCatalog->Load(file.constData(),effect.toUtf8().constData()))
                            throw std::runtime_error("Could not load this particle effect from mounted content.");
                        auto value=ParticleDefs::snapshot(effect);
                        dmx::Document graph(dmx::Bytes(value.bytes.begin(),value.bytes.end()));
                        QMap<int,int> local;
                        ParticleDefs::copyNode(doc,graph,value.bytes,0,local,0,&definitions);
                    }else ++skipped;
                }else{
                    auto children=node.refs("children");
                    for(auto it=children.rbegin();it!=children.rend();++it)if(*it>=0)pending.prepend(*it);
                }
            }
            if(definitions.isEmpty())throw std::runtime_error("No particle definitions found. Instance a particle system first, or export a single named particle system directly.");
            QByteArray refs=word(int(definitions.size()));
            for(int i:definitions)refs+=word(i);
            doc.set(root,"particleSystemDefinitions",15,refs);
            auto encoded=doc.encode("pcf 2");
            dmx::Document check(dmx::Bytes(encoded.begin(),encoded.end()));
            for(int i:definitions)names<<QString::fromUtf8(ParticleDefs::raw(check[i].name));
        }
        QString save(const QString &path){
            if(path.isEmpty() || QFileInfo(path)==QFileInfo(s.file) || QFileInfo(path)==QFileInfo(s.basePath))
                return QObject::tr("Choose a separate particle file.");
            doc.rename(0,QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath()).toUtf8());
            QSet<QString> used;
            for(int i=0;i<names.size();++i){
                auto name=names[i].trimmed();
                if(name.isEmpty() || name.contains(QChar(0)) || used.contains(name.toCaseFolded()))
                    return QObject::tr("Each particle definition needs a unique name.");
                used.insert(name.toCaseFolded());
                doc.rename(definitions[i],name.toUtf8());
            }
            const auto bytes=doc.encode("pcf 2");
            QSaveFile output(path);
            if(!output.open(QIODevice::WriteOnly) || output.write(bytes)!=bytes.size() || !output.commit())
                return output.errorString();
            return {};
        }
    };
    void exportParticleDefinitions(const QList<QByteArray> &ids){
        const auto title=tr("Export Particle System Definition");
        if(ids.isEmpty() || movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || !s.film)return;
        pause();
        QByteArray data;int privateCount=0;
        auto issue=renderSession(data,privateCount);
        if(!issue.isEmpty()){QMessageBox::warning(this,title,issue);return;}
        try{
            ParticleExport job;job.gather(data,ids);
            QDialog preview(this);preview.setWindowTitle(title);preview.resize(540,320);
            QVBoxLayout layout(&preview);
            QLabel info(tr("Names in the PCF are independent of the session. Use distinct names to avoid replacing mounted effects."));
            info.setWordWrap(true);layout.addWidget(&info);
            QTableWidget names(job.names.size(),2);
            names.setHorizontalHeaderLabels({tr("Definition"),tr("Export as")});
            names.horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
            names.verticalHeader()->hide();
            QSet<QString> used;
            for(int i=0;i<job.names.size();++i){
                auto original=new QTableWidgetItem(job.names[i]);
                original->setFlags(original->flags() & ~Qt::ItemIsEditable);names.setItem(i,0,original);
                QString base=job.names[i].trimmed();if(base.isEmpty())base="particle";
                QString next=base;
                for(int k=2;used.contains(next.toCaseFolded());++k)next=base+"_"+QString::number(k);
                used.insert(next.toCaseFolded());
                names.setItem(i,1,new QTableWidgetItem(next));
            }
            layout.addWidget(&names);
            QLabel note;note.setWordWrap(true);layout.addWidget(&note);
            QDialogButtonBox buttons(QDialogButtonBox::Cancel);
            auto save=buttons.addButton(tr("Save As..."),QDialogButtonBox::AcceptRole);
            auto validate=[&]{
                used.clear();
                for(int i=0;i<job.names.size();++i){
                    auto name=names.item(i,1)->text().trimmed();
                    if(name.isEmpty() || used.contains(name.toCaseFolded()) || name.contains(QChar(0))){
                        note.setText(tr("Enter a unique name for row %1.").arg(i+1));save->setEnabled(false);return;
                    }
                    used.insert(name.toCaseFolded());job.names[i]=name;
                }
                save->setEnabled(true);
                note.setText(job.skipped?tr("%1 definitions. Skipping %2 systems without an instance.").arg(job.names.size()).arg(job.skipped):
                    tr("%n definition(s), including child effects.",nullptr,int(job.names.size())));
            };
            connect(&names,&QTableWidget::itemChanged,&preview,validate);validate();
            layout.addWidget(&buttons);
            connect(&buttons,&QDialogButtonBox::accepted,&preview,[&]{names.clearFocus();validate();if(save->isEnabled())preview.accept();});
            connect(&buttons,&QDialogButtonBox::rejected,&preview,&QDialog::reject);
            if(preview.exec()!=QDialog::Accepted)return;
            auto path=editorFilePicker(this,settings,tr("Choose Particle File"),QString(),true,"ParticleFile",
                                       tr("Particle Config File (*.pcf);;All Files (*.*)"),"pcf");
            if(path.isEmpty())return;
            issue=job.save(path);
            if(!issue.isEmpty()){QMessageBox::warning(this,title,issue);return;}
            statusBar()->showMessage(tr("Exported %1 definitions to %2").arg(job.names.size()).arg(path),7000);
        }catch(const std::exception &e){QMessageBox::warning(this,title,utf(e.what()));}
    }
    void addParticleExportCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!s.film || !item)return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QList<QByteArray> ids;
        for(auto row:rows){
            auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            FieldData info={};
            if(id.size()!=16 || !QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) || !info.owner)continue;
            if(strcmp(info.owner,"DmeParticleSystemDefinition") && !QtScriptDagById(s.film,id.constData()))continue;
            if(!strcmp(info.owner,"DmeGameParticleSystem"))for(const auto &p:particles)
                if(p.added && p.handle==info.handle){id=QByteArray::fromHex(p.id.toLatin1());break;}
            if(!ids.contains(id))ids<<id;
        }
        if(ids.isEmpty())return;
        // Retail 0x145c40 opens this group with a separator.
        menu.addSeparator();
        menu.addAction(tr("Export Particle System Definition"),this,[this,ids]{exportParticleDefinitions(ids);});
    }
