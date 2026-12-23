    GraphChannel graphChannel(const Curve *c)const{
        GraphChannel out;
        out.kind=rowKind(c);
        out.axis=out.kind?c->componentIndex%3:0;
        char name[1024]={},attr[512]={},guid[16]={};
        if(QtGraphChannelNames(c->b,guid,name,sizeof name,attr,sizeof attr)){
            out.identity=clipGuid(guid);
            out.name=utf(name).toCaseFolded();
            out.attribute=utf(attr).toCaseFolded();
        }else out.identity="layer/"+rowLayer(c->id);
        out.label=c->name;
        if(!out.name.isEmpty() && out.name.compare(out.label,Qt::CaseInsensitive))
            out.label+=QStringLiteral("  ·  ")+out.name;
        return out;
    }

    // CQGraphEditorManipulation::PasteCurves 0xc67a0 chooses a single
    // matching rule for the entire operation. In particular an exact hit
    // suppresses a simultaneous broadcast onto unrelated active channels.
    // The rule indexes MODE_UNDO_NAMES: component, channel, name, type.
    GraphBlocks graphPasteTargets(QMap<QString,QString> *mapping=nullptr,int *rule=nullptr){
        const auto &copy=graphClipboard;
        if(rule)*rule=0;
        GraphBlocks result;
        if(!curve || copy.blocks.isEmpty())return result;
        if(!multi() && copy.blocks.size()==1){
            // The clipboard carries the displayed component, so a single
            // destination can receive it even on another axis or log type.
            auto b=copy.blocks.first();
            b.componentOnly=true;
            b.kind=keyType();
            if(compatibleClipboard(b)){
                result.insert(curve->id,b);
                if(mapping)mapping->insert(curve->id,copy.blocks.firstKey());
            }
            return result;
        }
        struct Index {
            QMap<QString,QMap<int,QString>> source;
            QMap<QString,QSet<QString>> owners;
            void add(const QString &key,const GraphChannel &channel,const QString &row){
                if(key.isEmpty())return;
                owners[key].insert(channel.identity);
                source[key].insert(channel.axis,row);
            }
            bool has(const QString &key)const{return !key.isEmpty() && source.contains(key);}
            QString match(const QString &key,int axis)const{
                if(owners.value(key).size()!=1)return {};
                return source.value(key).value(axis);
            }
        } identity,name,attribute;
        for(auto i=copy.channels.cbegin();i!=copy.channels.cend();++i){
            identity.add(i->identity,*i,i.key());
            name.add(i->name,*i,i.key());
            attribute.add(i->attribute,*i,i.key());
        }
        QMap<QString,GraphChannel> targets;
        QMap<QString,QSet<QString>> destinations;
        bool exact=false,named=false;
        for(const auto &id:multi()?rows:QStringList{curve->id}){
            auto c=multi()?rowCurve(id):curve;if(!c)return {};
            auto ch=graphChannel(c);
            exact|=identity.has(ch.identity);
            named|=name.has(ch.name);
            destinations[ch.name].insert(ch.identity);
            targets.insert(id,ch);
        }
        if(rule)*rule=copy.blocks.size()==1 && targets.size()==1?0:exact?1:named?2:3;
        for(auto i=targets.cbegin();i!=targets.cend();++i){
            QString from;
            if(exact)from=identity.match(i->identity,i->axis);
            else if(named){
                if(destinations.value(i->name).size()==1)from=name.match(i->name,i->axis);
            }else from=attribute.match(i->attribute,i->axis);
            if(from.isEmpty())continue;
            auto b=copy.blocks.constFind(from);
            if(b==copy.blocks.cend() || b->kind!=i->kind)continue;
            if(multi()){
                ScopedLog use(*this,rowCurve(i.key()));
                if(!compatibleClipboard(*b))return {};
            }else if(!compatibleClipboard(*b))return {};
            result.insert(i.key(),*b);
            if(mapping)mapping->insert(i.key(),from);
        }
        return result;
    }
    bool graphPasteable(){return !graphPasteTargets().isEmpty();}
    void pasteGraphKeys(double frame){
        int rule=0;
        const auto targets=graphPasteTargets(nullptr,&rule);
        if(targets.isEmpty()){
            graphNotice(tr("Select compatible channels or isolate one source and one destination component."));return;
        }
        Changes edits;
        if(!prepareGraphPaste(targets,frame,edits)){
            graphNotice(tr("Cannot paste within the shot, key order or control range."));return;
        }
        static const char *names[]={QT_TR_NOOP("Paste keys by component"),QT_TR_NOOP("Paste keys by channel"),
                                    QT_TR_NOOP("Paste keys by channel name"),QT_TR_NOOP("Paste keys by type")};
        commitGraphPaste(edits,tr(names[qBound(0,rule,3)]));
    }
    bool prepareGraphPaste(const GraphBlocks &targets,double frame,Changes &edits){
        for(auto i=targets.cbegin();i!=targets.cend();++i){
            auto prepareOne=[&]{
                if(!compatibleClipboard(*i))return false;
                if(graphClipboard.sampled){
                    if(!inShot(frame) || i->data.size()!=1)return false;
                    int tick=graphTick(frame);
                    if(tick==INT_MIN || tick==INT_MAX)return false;
                    return prepareKeyInsertion(edits[i.key()],tick,&i->data.first().value);
                }
                return prepare(edits[i.key()],*i,PasteKeys,frame,0,graphClipboard.range);
            };
            if(multi()){
                auto c=rowCurve(i.key());if(!c || !rows.contains(i.key()))return false;
                ScopedLog use(*this,c);
                if(!prepareOne())return false;
            }else if(!curve || curve->id!=i.key() || !prepareOne())return false;
        }
        return !edits.isEmpty();
    }
    void commitGraphPaste(const Changes &edits,const QString &label=QString()){
        if(multi())applyRows(edits,label.isEmpty()?tr("Paste graph keys"):label);
        else applyKeys(edits.first());
    }
    // Manual routing is local to this paste. Use one shared list model
    // so a whole animation set does not allocate N copies of every label.
    void graphPasteDialog(){
        if(!curve || graphClipboard.blocks.isEmpty())return;
        emit editing();
        const auto destinations=[&]()->QStringList{return multi()?rows:QStringList{curve->id};};
        const auto ids=destinations();
        QMap<QString,QString> mapping;
        graphPasteTargets(&mapping);
        QDialog dialog(this);dialog.setWindowTitle(tr("Paste Graph Keys"));
        dialog.resize(1080,440);
        QVBoxLayout form(&dialog);
        auto clipboardSummary=new QLabel(graphClipboard.sampled?
            tr("Clipboard: sampled values from %1 visible components at frame %2.")
                .arg(graphClipboard.blocks.size()).arg(graphClipboard.sourceFrame):
            tr("Clipboard: selected keys from %1 visible components; copied at frame %2.")
                .arg(graphClipboard.blocks.size()).arg(graphClipboard.sourceFrame));
        clipboardSummary->setWordWrap(true);form.addWidget(clipboardSummary);
        auto help=new QLabel(graphClipboard.sampled?
            tr("Sampled at frame %1. Choose a source for each destination. Skipped curves keep their keys.").arg(graphClipboard.range[0],0,'f',0):
            tr("Copied keys from frames %1 to %2. Values show the first mapped key on each curve.")
                .arg(graphClipboard.range[0],0,'f',2).arg(graphClipboard.range[1],0,'f',2));
        help->setWordWrap(true);form.addWidget(help);
        QHBoxLayout controls;
        QSpinBox start;start.setRange(first,last);start.setValue(s.frame);
        controls.addWidget(new QLabel(tr("Start frame")));controls.addWidget(&start);
        QComboBox operation;operation.addItems({tr("Merge"),tr("Insert"),tr("Overwrite")});
        operation.setCurrentIndex(pasteMode);controls.addWidget(&operation);
        QCheckBox connectValues(tr("Paste Connect"));connectValues.setChecked(pasteConnect);
        controls.addWidget(&connectValues);
        QCheckBox keepDetail(tr("Offset Mode"));keepDetail.setChecked(graphOffset);
        keepDetail.setToolTip(tr("Keep the destination motion around the pasted curve for this paste only. Insert shifts the old motion to make room."));
        controls.addWidget(&keepDetail);controls.addStretch();
        QPushButton reset(tr("Auto Match"));reset.setAutoDefault(false);controls.addWidget(&reset);
        form.addLayout(&controls);
        QStandardItemModel sources;
        sources.appendRow(new QStandardItem(tr("Skip")));
        QMap<QString,int> sourceRows;
        QMap<QString,int> counts;
        for(auto &c:graphClipboard.channels)++counts[c.label];
        for(auto i=graphClipboard.channels.cbegin();i!=graphClipboard.channels.cend();++i){
            QString label=i->label;
            if(counts.value(label)>1)label+=" ["+i.key().left(8)+"]";
            auto item=new QStandardItem(label);
            item->setData(i.key(),Qt::UserRole);item->setToolTip(label);
            sourceRows[i.key()]=sources.rowCount();sources.appendRow(item);
        }
        QTableWidget table(ids.size(),7);table.setObjectName("GraphPastePreview");
        table.setHorizontalHeaderLabels({tr("Destination"),tr("Copy from"),tr("Keys"),tr("Frames"),tr("Before"),tr("Paste value"),tr("Effect")});
        table.horizontalHeaderItem(4)->setToolTip(tr("Current value at the first destination key time"));
        table.horizontalHeaderItem(5)->setToolTip(tr("First incoming value after Paste Connect"));
        table.horizontalHeaderItem(6)->setToolTip(tr("Insert shifts existing keys by the clipboard duration. Overwrite clears that duration from each row's first mapped key."));
        table.verticalHeader()->hide();table.setSelectionBehavior(QAbstractItemView::SelectRows);
        table.setEditTriggers(QAbstractItemView::NoEditTriggers);table.setAlternatingRowColors(true);
        for(int i=0;i<table.columnCount();++i)table.horizontalHeader()->setSectionResizeMode(i,i<2?QHeaderView::Stretch:QHeaderView::ResizeToContents);
        form.addWidget(&table);
        QLabel summary;summary.setWordWrap(true);form.addWidget(&summary);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        auto apply=buttons.button(QDialogButtonBox::Ok);apply->setText(tr("Paste"));
        form.addWidget(&buttons);
        QVector<QComboBox*> choices;
        auto refresh=[&]{
            keepDetail.setEnabled(graphClipboard.sampled || operation.currentIndex()!=1);
            int active=0,invalid=0;
            for(int i=0;i<choices.size();++i){
                auto it=graphClipboard.blocks.constFind(choices[i]->currentData().toString());
                QString keys,frames,before,after,effect;
                if(it!=graphClipboard.blocks.cend()){
                    ++active;keys=QString::number(it->data.size());
                    auto pos=[&](double f){return start.value()+(f-graphClipboard.range[0])*s.fps/it->fps;};
                    double lo=pos(it->data.first().frame),hi=pos(it->data.last().frame);
                    frames=QString::number(lo,'f',2);
                    if(it->data.size()>1)frames+=" – "+QString::number(hi,'f',2);
                    auto c=multi()?rowCurve(ids[i]):curve;
                    bool valid=c && c->id==ids[i] && inShot(lo) && inShot(hi);
                    if(valid){
                        const int tick=graphTickFor(c,lo);
                        valid=tick!=INT_MIN && tick!=INT_MAX;
                        if(valid){
                            double span=(graphClipboard.range[1]-graphClipboard.range[0])*s.fps/it->fps;
                            if(graphClipboard.sampled){
                                bool existing=c->keys.contains(tick) && !(multi()?rowMask(ids[i]):sampleMask()).contains(tick);
                                effect=connectValues.isChecked() && existing?tr("Keep anchor"):
                                    newKeyMode==3?tr("Stepped"):newKeyMode==1?tr("Linear"):tr("Spline");
                            }else if(operation.currentIndex()==2){
                                effect=tr("Clear to %1").arg(lo+span,0,'f',2);
                            }else if(operation.currentIndex()==1 && span>0){
                                effect=tr("Shift %1 f").arg(span,0,'f',2);
                                if(!c->keys.isEmpty() && c->keys.lastKey()>=tick){
                                    const double end=lo+span;
                                    valid=qIsFinite(end) && end<INT_MAX && end>INT_MIN;
                                    if(valid){
                                        const int edge=graphTickFor(c,end);
                                        qint64 moved=qint64(c->keys.lastKey())+edge-tick;
                                        valid=edge>=tick && edge<INT_MAX && moved<INT_MAX && inShot(c->frame(int(moved)));
                                    }
                                    if(!valid)effect=tr("Shift exceeds shot");
                                }
                            }else effect=tr("Merge");
                            float current=evaluatedGraphValue(c,tick),incoming=it->data.first().value;
                            before=QString::number(current,'g',7);
                            after=QString::number(connectValues.isChecked()?current:incoming,'g',7);
                        }
                    }
                    if(!valid){++invalid;after=tr("Out of range");}
                }
                table.item(i,2)->setText(keys);table.item(i,3)->setText(frames);
                table.item(i,6)->setText(effect);
                table.item(i,4)->setText(before);table.item(i,5)->setText(after);
            }
            QString message=tr("%1 of %2 destination curves selected.").arg(active).arg(ids.size());
            if(invalid)message+=tr(" Choose a start frame that fits the shot.");
            else if(active && connectValues.isChecked())message+=graphClipboard.sampled?
                tr(" Paste Connect keeps the existing value at each sampled key. Turn it off to transfer the copied pose."):
                tr(" Paste Connect aligns each curve's first key with its existing value.");
            if(active && !invalid && keepDetail.isEnabled() && keepDetail.isChecked())
                message+=tr(" Offset Mode keeps the destination variation between keys.");
            summary.setText(message);
            apply->setEnabled(active>0 && !invalid);
        };
        for(int i=0;i<ids.size();++i){
            auto c=multi()?rowCurve(ids[i]):curve;if(!c)return;
            auto label=graphChannel(c).label;
            auto item=new QTableWidgetItem(label);item->setToolTip(label+" ["+ids[i].left(8)+"]");
            table.setItem(i,0,item);
            auto choice=new QComboBox;choice->setModel(&sources);choices<<choice;
            choice->setMinimumContentsLength(8);choice->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            table.setCellWidget(i,1,choice);
            for(int col=2;col<table.columnCount();++col){
                auto cell=new QTableWidgetItem;
                cell->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
                table.setItem(i,col,cell);
            }
            connect(choice,&QComboBox::currentIndexChanged,&dialog,refresh);
        }
        auto resetChoices=[&]{
            for(int i=0;i<ids.size();++i){
                QSignalBlocker block(choices[i]);
                choices[i]->setCurrentIndex(sourceRows.value(mapping.value(ids[i])));
            }
            refresh();
        };
        resetChoices();
        connect(&reset,&QPushButton::clicked,&dialog,resetChoices);
        connect(&start,&QSpinBox::valueChanged,&dialog,refresh);
        connect(&operation,&QComboBox::currentIndexChanged,&dialog,refresh);
        connect(&connectValues,&QCheckBox::toggled,&dialog,refresh);
        connect(&keepDetail,&QCheckBox::toggled,&dialog,refresh);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        Changes edits;
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,[&]{
            if(mode!=2 || !curve || ids!=destinations()){dialog.reject();return;}
            GraphBlocks targets;
            for(int i=0;i<ids.size();++i){
                auto from=choices[i]->currentData().toString();
                if(from.isEmpty())continue;
                auto c=multi()?rowCurve(ids[i]):curve;if(!c){dialog.reject();return;}
                auto b=graphClipboard.blocks.value(from);
                const auto meta=graphClipboard.channels.value(from);
                // A playhead sample has an angle but no stored quaternion.
                // Matching the same axis cannot recreate that missing pose.
                b.componentOnly=b.componentOnly || meta.kind!=rowKind(c) || meta.axis!=(rowKind(c)?c->componentIndex%3:0);
                b.kind=rowKind(c);
                targets.insert(ids[i],b);
            }
            QScopedValueRollback<int> op(pasteMode,operation.currentIndex());
            QScopedValueRollback<bool> offset(pasteConnect,connectValues.isChecked());
            QScopedValueRollback<bool> detail(graphOffset,keepDetail.isEnabled() && keepDetail.isChecked());
            edits.clear();
            if(!prepareGraphPaste(targets,start.value(),edits)){
                summary.setText(tr("Cannot paste these keys. Check the shot bounds, control ranges and interpolation types."));return;
            }
            dialog.accept();
        });
        if(dialog.exec()==QDialog::Accepted)commitGraphPaste(edits);
    }
