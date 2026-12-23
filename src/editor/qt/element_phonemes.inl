    // RestoreDefaultPhonemeMap replaces every mapping, whereas the mapping
    // editor keeps existing names, weights, IDs and extra attributes.
    QString editPhonemeMappings(const QByteArray &id,bool reset){
        using namespace SessionFile;
        pause();
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || !s.film)
            return tr("Wait for the current frame to finish loading.");
        auto film=s.film;const auto shot=s.shotId;
        QByteArray before,after;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        QString title=reset?tr("Reset Phoneme Mappings"):tr("Edit Phoneme Mappings");
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int set=Transfer::find(src,clipGuid(id.constData()));
            if(set<0 || src[set].type!="DmeAnimationSet")return tr("Animation set is no longer available.");
            auto attr=src[set].find("phonememap");
            if(attr && (attr->kind!=15 || !attr->strings.empty()))return tr("External phoneme mappings cannot be edited here.");
            QList<QByteArray> defaults;
            QtPhonemeDefaults(&defaults,[](void *p,const char *name){static_cast<QList<QByteArray>*>(p)->append(name);});
            if(defaults.isEmpty())return tr("The phoneme table is unavailable.");
            QSet<int> old;
            auto bytes=[](dmx::View v){return QByteArray(v.data(),qsizetype(v.size()));};
            for(int ref:src[set].refs("phonememap")){
                if(ref<0 || src[ref].type!="DmePhonemeMapping" || old.contains(ref))
                    return tr("This set has invalid phoneme references.");
                old.insert(ref);
            }
            QSet<int> shared;
            if(!old.isEmpty())for(int i=0;i<int(src.nodes.size());++i)for(const auto &a:src[i].attrs){
                if(i==set && a.name=="phonememap")continue;
                for(int ref:a.refs)if(old.contains(ref))shared.insert(ref);
            }
            DmxWriter out;out.import(src,before);
            QVector<int> links;
            // OnResetPhonemeMappings 0x144e40 resets without a prompt inside one undo step.
            if(!reset)for(int ref:src[set].refs("phonememap"))links<<ref;
            QList<QByteArray> names,targets;
            for(int ref:links){
                auto field=src[ref].find("preset");
                if(field && field->kind!=5)return tr("Invalid phoneme preset field.");
                names<<bytes(src[ref].name);targets<<bytes(src[ref].str("preset"));
            }
            int existing=int(links.size());
            if(!existing)for(const auto &raw:defaults){names<<raw;targets<<("p_"+raw);}
            if(!reset){
                QDialog dialog(this);dialog.setWindowTitle(title);dialog.resize(485,525);
                QVBoxLayout layout(&dialog);
                QLabel info(existing?tr("Edit the preset names used during phoneme extraction. Shared mappings are copied only when edited."):
                    tr("This set uses implicit defaults. Apply to store an explicit mapping table."));
                info.setWordWrap(true);layout.addWidget(&info);
                QLineEdit search;search.setPlaceholderText(tr("Filter phonemes or presets"));search.setClearButtonEnabled(true);layout.addWidget(&search);
                QTableWidget grid(names.size(),2);grid.setHorizontalHeaderLabels({tr("Phoneme"),tr("Preset")});
                grid.horizontalHeader()->setStretchLastSection(true);grid.verticalHeader()->hide();
                for(int i=0;i<names.size();++i){
                    auto raw=new QTableWidgetItem(QString::fromUtf8(names[i]));raw->setFlags(raw->flags() & ~Qt::ItemIsEditable);
                    grid.setItem(i,0,raw);grid.setItem(i,1,new QTableWidgetItem(QString::fromUtf8(targets[i])));
                }
                layout.addWidget(&grid);
                connect(&search,&QLineEdit::textChanged,&dialog,[&](QString q){
                    for(int i=0;i<grid.rowCount();++i)grid.setRowHidden(i,!grid.item(i,0)->text().contains(q,Qt::CaseInsensitive) &&
                        !grid.item(i,1)->text().contains(q,Qt::CaseInsensitive));
                });
                QDialogButtonBox buttons(QDialogButtonBox::Save|QDialogButtonBox::Cancel);layout.addWidget(&buttons);
                auto restore=buttons.addButton(tr("Default for Row"),QDialogButtonBox::ActionRole);
                connect(restore,&QPushButton::clicked,&dialog,[&]{
                    int i=grid.currentRow();if(i>=0)grid.item(i,1)->setText("p_"+grid.item(i,0)->text());
                });
                connect(&buttons,&QDialogButtonBox::accepted,&dialog,[&]{
                    grid.clearFocus();
                    for(int i=0;i<names.size();++i){
                        auto name=grid.item(i,1)->text().toUtf8();
                        if(name==targets[i])continue;
                        if(name.trimmed().isEmpty() || name.size()>255 || name.contains('\0')){
                            search.clear();grid.setCurrentCell(i,1);info.setText(tr("Enter a preset name of 1 to 255 UTF-8 bytes."));return;
                        }
                    }
                    dialog.accept();
                });
                connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
                if(dialog.exec()!=QDialog::Accepted)return {};
                for(int i=0;i<names.size();++i)targets[i]=grid.item(i,1)->text().toUtf8();
            }
            bool changed=false;
            for(int i=0;i<names.size();++i){
                if(i>=existing){
                    int ref=out.add("DmePhonemeMapping",names[i]);
                    out.set(ref,"preset",5,out.text(targets[i]));out.set(ref,"weight",3,real(1.f));
                    links<<ref;changed=true;
                }else{
                    int source=links[i];
                    if(bytes(src[source].str("preset"))==targets[i])continue;
                    if(shared.contains(source))links[i]=out.duplicateNode(source);
                    out.replaceFieldFrom(src,source,links[i],"preset",5,out.text(targets[i]));
                    changed=true;
                }
            }
            if(!changed)return {};
            QByteArray list=word(int(links.size()));for(int link:links)list+=word(link);
            out.replaceField(src,set,"phonememap",15,list);
            after=out.encode();
            if(reset && !old.isEmpty()){
                old.subtract(shared);
                dmx::Document replaced(dmx::Bytes(after.begin(),after.end()));
                DmxWriter compact;compact.import(replaced,after);
                compact.eraseElements(replaced,old);after=compact.encode();
            }
        }catch(const std::exception &e){return utf(e.what());}
        if(movie || openRequested || s.film!=film || s.shotId!=shot)return tr("The active session changed.");
        ClipHistory::Change step;step.label=title;restoreLayerSelection(step,{});
        return finishStructure(step,before,after,s.frame);
    }
    void addPhonemeCommands(QMenu &menu,QTreeWidgetItem *item){
        auto id=QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1());
        FieldData set={};
        if(id.size()!=16 || !QtScriptValue(s.film,-1,id.constData(),nullptr,-1,set) ||
           !set.owner || strcmp(set.owner,"DmeAnimationSet"))return;
        // Retail 0x145c40: separator, Reset Phoneme Mappings, then the HL2
        // import for any single animation set. The x64 mapping editor follows.
        menu.addSeparator();
        auto mappings=[this,&menu,id](bool reset){
            auto title=reset?tr("Reset Phoneme Mappings"):tr("Edit Phoneme Mappings");
            menu.addAction(reset?title:tr("Edit Phoneme Mappings..."),this,[this,title,id,reset]{
                auto error=editPhonemeMappings(id,reset);
                if(!error.isEmpty())QMessageBox::warning(this,title,error);
            });
        };
        mappings(true);
        FieldData model={};
        bool hasModel=QtScriptValue(s.film,set.handle,nullptr,"gameModel",-1,model) && model.id;
        {
            auto a=menu.addAction(tr("Creates phoneme presets based on HL2 FACS controls"),this,[this,id]{
                FieldData set={},model={};
                if(!QtScriptValue(s.film,-1,id.constData(),nullptr,-1,set) ||
                   !QtScriptValue(s.film,set.handle,nullptr,"gameModel",-1,model) || !model.id)return;
                FieldData entry={};
                for(int i=0;QtScriptValue(s.film,s.shotId,nullptr,"animationSets",i,entry);++i){
                    if(entry.id && entry.handle==set.handle){importFaceposer(model.handle,true,true);return;}
                }
                warnPreset(tr("Move the playhead to the shot containing this animation set."));
            });
            a->setToolTip(hasModel?tr("Import expressions/phonemes.txt from mounted game content."):
                tr("This animation set has no game model with facial controllers."));
            a->setEnabled(hasModel);
        }
        mappings(false);
    }
