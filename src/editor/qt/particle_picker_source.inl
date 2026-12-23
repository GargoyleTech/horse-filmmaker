        // A file choice is a snapshot, including its child systems. Resolving
        // by name again could bind a different file already in the client.
        QByteArray sourceData;
        QHash<QString,int> roots;
        QHash<QString,ParticleDefs::Definition> cache;
        ParticleDefs::Definition selectedDefinition;
        bool loadPath(QString source){
            source=QDir::fromNativeSeparators(source.trimmed());
            if(source.isEmpty())return populate({});
            try{
                if(!source.endsWith(".pcf",Qt::CaseInsensitive))throw std::runtime_error("Choose a .pcf file.");
                bool converted=false;
                QByteArray bytes;
                if(QDir::isAbsolutePath(source)){
                    bytes=PetFile::load(source,converted);
                }else{
                    using Read=int(*)(const char*,void*,void(*)(void*,const void*,int));
                    auto fn=reinterpret_cast<Read>(GetProcAddress(GetModuleHandleW(L"client.dll"),"SFMPetReadFile"));
                    if(!fn || !fn(source.toUtf8(),&bytes,[](void *ctx,const void *p,int n){
                        *static_cast<QByteArray*>(ctx)=QByteArray(static_cast<const char*>(p),n);
                    }))throw std::runtime_error("Cannot read this mounted PCF. Use particles/... or browse for a file.");
                    bytes=PetFile::decode(bytes,converted);
                }
                dmx::Document doc(dmx::Bytes(bytes.begin(),bytes.end()));
                QHash<QString,int> lookup;
                QStringList names;
                int skipped=0,duplicates=0;
                for(int id:doc[0].refs(PetFile::listKey)){
                    // PCFs can contain null definition slots; retail skips them.
                    if(id<0){++skipped;continue;}
                    auto label=PetFile::name(doc[id]);
                    if(label.trimmed().isEmpty()){++skipped;continue;}
                    auto key=label.toCaseFolded();
                    // Retail PopulateParticleSystems_100090 lists every named
                    // slot. The combo resolves by name, so keep the first.
                    if(lookup.contains(key)){++duplicates;continue;}
                    names<<label;lookup[key]=id;
                }
                if(names.isEmpty()){
                    message.setText(skipped?tr("No named particle definitions found; %n empty or unnamed slot(s) skipped.",nullptr,skipped):
                        tr("No particle definitions found in this file."));
                    file.setFocus();return false;
                }
                roots=lookup;sourceData=bytes;cache.clear();setChoices(source,names);
                QStringList notes;
                if(skipped)notes<<tr("Skipped %n empty or unnamed definition slot(s).",nullptr,skipped);
                if(duplicates)notes<<tr("Skipped %n later definition(s) repeating an earlier name.",nullptr,duplicates);
                skippedDefinitions.setText(notes.join(' '));
                if(QDir::isAbsolutePath(source))prefs.setValue("LastParticleDefinitionFile",source);
                return true;
            }catch(const std::exception &e){
                message.setText(utf(e.what()));file.setFocus();return false;
            }
        }
        void setChoices(QString source,const QStringList &names){
            skippedDefinitions.clear();
            system.setEnabled(true);path=source;file.setText(path);file.setToolTip(path);file.setCursorPosition(path.size());
            resetPreview();points.clear();inspect.setEnabled(false);
            system.clear();system.addItems(names);
            if(source.isEmpty())system.setCurrentIndex(-1);
            system.lineEdit()->setPlaceholderText(tr("Filter %1 effects").arg(names.size()));
            message.setText(names.isEmpty()?tr("No effects found. Choose another file."):QString());
            sourceNote->setText(!timing?tr("Child effects are embedded in the parent."):source.isEmpty()?tr("Uses the mounted effect by name."):
                tr("Embeds a private copy from this file, including its child effects."));
            buttons.button(QDialogButtonBox::Ok)->setEnabled(!names.isEmpty());
            system.setFocus();system.lineEdit()->selectAll();
        }
        bool populate(const QString &source){
            if(!source.isEmpty())return loadPath(source);
            QStringList effects;
            particleCatalog->List("",&effects,[](void *ctx,const char *effect){
                if(effect && *effect)static_cast<QStringList*>(ctx)->append(utf(effect));
            });
            effects.removeDuplicates();effects.sort(Qt::CaseInsensitive);
            roots.clear();sourceData.clear();cache.clear();setChoices({},effects);
            return !effects.isEmpty();
        }
        bool prepare(const QString &name){
            if(!preview->effect.bytes.isEmpty() && preview->effect.name==name)return true;
            try{
                if(!cache.contains(name)){
                    if(sourceData.isEmpty()){
                        if(!particleCatalog->Load("",name.toUtf8()))throw std::runtime_error("Cannot load the mounted definition.");
                        cache.insert(name,ParticleDefs::snapshot(name));
                    }else{
                        dmx::Document doc(dmx::Bytes(sourceData.begin(),sourceData.end()));
                        cache.insert(name,ParticleDefs::extract(doc,sourceData,roots.value(name.toCaseFolded(),-1)));
                    }
                }
                preview->effect=cache.value(name);
                if(!preview->probe()){
                    preview->resetEffect();
                    throw std::runtime_error("The client could not inspect this definition.");
                }
                return true;
            }catch(const std::exception &e){message.setText(utf(e.what()));return false;}
        }
        bool read(NewParticle &n){
            if(!system.isEnabled() || file.text()!=path){loadPath(file.text());return false;}
            int index=system.findText(system.currentText(),Qt::MatchFixedString);
            if(index<0){
                message.setText(tr("Choose an effect from the list."));system.setFocus();return false;
            }
            auto effect=system.itemText(index);
            quint64 mask=0,numeric=0;
            selectedDefinition={};
            if(!sourceData.isEmpty()){
                if(!prepare(effect))return false;
                mask=preview->used;numeric=preview->numeric;selectedDefinition=preview->effect;
            }else if(!particleCatalog->Load("",effect.toUtf8()) || !particleCatalog->Controls(effect.toUtf8(),mask,numeric)){
                message.setText(tr("The client could not load %1.").arg(effect));return false;
            }
            n.file.clear();n.type=effect;n.mask=mask|1;n.numeric=numeric;
            return true;
        }
