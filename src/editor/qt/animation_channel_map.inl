    // ConfirmImportAnimation (0x1d7df0) shows source and destination side by side.
    // Keep the native channel indices throughout, including duplicate display names.
    bool chooseChannelMap(QWidget *parent,const AnimationFile::Rig &rig,const AnimationFile::Take &take,
                          QMap<int,int> &result,bool *align,bool partial){
        QDialog dlg(parent);dlg.setObjectName("AnimationChannelMap");
        dlg.setWindowTitle(tr("Import the Following Channels?"));dlg.resize(930,560);
        QVBoxLayout layout(&dlg);
        QLabel summary;summary.setTextFormat(Qt::PlainText);summary.setWordWrap(true);layout.addWidget(&summary);
        QLineEdit filter;filter.setClearButtonEnabled(true);
        auto palette=filter.palette();
        palette.setColor(QPalette::PlaceholderText,QColor("#aeaeae"));filter.setPalette(palette);
        filter.setPlaceholderText(tr("Filter by source, destination, group or status"));layout.addWidget(&filter);
        QTreeWidget list;list.setObjectName("AnimationChannels");
        list.setRootIsDecorated(false);list.setAlternatingRowColors(true);list.setUniformRowHeights(true);
        list.setHeaderLabels({tr("Source"),tr("Destination"),tr("Group"),tr("Keys"),tr("Status")});
        list.header()->setStretchLastSection(false);
        for(int i=0;i<5;++i)list.header()->setSectionResizeMode(i,i<2?QHeaderView::Stretch:QHeaderView::ResizeToContents);
        layout.addWidget(&list,1);
        QCheckBox playhead(tr("Align the first imported key to the playhead"));
        if(align){playhead.setChecked(*align);layout.addWidget(&playhead);}
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        auto accept=buttons.button(QDialogButtonBox::Ok);
        accept->setText(align?tr("Import"):tr("Continue"));
        auto action=[&](const QString &label){
            auto b=buttons.addButton(label,QDialogButtonBox::ActionRole);b->setAutoDefault(false);return b;
        };
        auto assign=action(tr("Choose Source...")),reset=action(tr("Reset Matches"));
        auto all=action(tr("Check Visible")),none=action(tr("Uncheck Visible"));
        layout.addWidget(&buttons);
        connect(&buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        QVector<int> defaults,mapping;
        QVector<QTreeWidgetItem*> targets,unused;
        for(const auto &b:rig.bindings){
            defaults<<b.find(take);
            auto item=new QTreeWidgetItem(&list,QStringList{QString(),b.title(),b.group});
            item->setToolTip(1,b.title());targets<<item;
        }
        auto sourceName=[&](int i){return tr("%1. %2").arg(i+1).arg(take.channels[i].title());};
        for(int i=0;i<take.channels.size();++i){
            const auto &c=take.channels[i];
            auto item=new QTreeWidgetItem(&list,QStringList{sourceName(i),tr("No destination control"),QString(),QString::number(c.data.size()),tr("Unused")});
            // 0x1d5370 tints the source and destination text (Qt::yellow here).
            for(int k:{0,1,4})item->setForeground(k,QColor("#ebcb70"));
            item->setToolTip(0,sourceName(i));unused<<item;
        }
        auto refresh=[&]{
            QSignalBlocker block(&list);
            auto query=filter.text().trimmed();
            auto visible=[&](QTreeWidgetItem *item){
                for(int k:{0,1,2,4})if(item->text(k).contains(query,Qt::CaseInsensitive))return true;
                return false;
            };
            QSet<int> used;
            int checked=0;
            for(int i=0;i<targets.size();++i){
                auto item=targets[i];
                if(mapping[i]>=0){
                    used.insert(mapping[i]);
                    if(item->checkState(0)==Qt::Checked)++checked;
                }
                item->setHidden(!visible(item));
            }
            for(int i=0;i<unused.size();++i)unused[i]->setHidden(used.contains(i) || !visible(unused[i]));
            summary.setText(tr("%1 / %2    Checked controls %3    Assigned sources %4 of %5").arg(rig.name,take.name)
                .arg(checked).arg(used.size()).arg(take.total)+
                (partial?tr("\nSelected controls only. An axis selects its entire position or rotation channel."):QString())+
                tr("\nChecked controls will have their animation replaced. Double-click a destination row to change its source."));
            accept->setEnabled(checked>0);
            auto current=list.currentItem();
            assign->setEnabled(current && !current->isHidden() && list.indexOfTopLevelItem(current)<targets.size());
        };
        auto bind=[&](int i,int src){
            QSignalBlocker block(&list);
            auto item=targets[i];mapping[i]=src;
            const bool found=src>=0;
            item->setText(0,found?sourceName(src):tr("No source channel"));
            item->setToolTip(0,found?tr("Channel %1 — %2").arg(src+1).arg(item->text(0)):tr("Choose a compatible source to enable this control."));
            item->setText(3,found?QString::number(take.channels[src].data.size()):QString());
            item->setText(4,!found?tr("Unmatched"):src==defaults[i]?tr("Matched"):tr("Manual"));
            // Retail rows are green when matched and red without a source.
            for(int k:{0,1,4})item->setForeground(k,QColor(found?"#86d79a":"#ff8888"));
            item->setFlags(item->flags().setFlag(Qt::ItemIsUserCheckable,found));
            item->setData(0,Qt::CheckStateRole,found?QVariant(int(Qt::Checked)):QVariant());
        };
        auto restore=[&]{
            mapping=defaults;
            for(int i=0;i<targets.size();++i)bind(i,defaults[i]);
            refresh();
        };
        auto choose=[&]{
            int i=list.indexOfTopLevelItem(list.currentItem());
            if(i<0 || i>=targets.size())return;
            const auto &b=rig.bindings[i];
            QStringList options{tr("No source channel")};QList<int> indices{-1};
            for(int j=0;j<take.channels.size();++j){
                const auto &c=take.channels[j];if(!b.accepts(c))continue;
                int uses=mapping.count(j)-(mapping[i]==j?1:0);
                QStringList values;
                for(int k=0;k<c.width;++k)values<<QString::number(c.data.first().v[k],'g',6);
                options<<tr("%1    First value (%2)    Keys %3    %4 to %5 s").arg(sourceName(j),values.join(", ")).arg(c.data.size())
                    .arg(c.data.first().tick/10000.,0,'f',4).arg(c.data.last().tick/10000.,0,'f',4)
                    +(uses?tr(" — already assigned (%1)").arg(uses):QString());
                indices<<j;
            }
            if(indices.size()==1){
                QMessageBox::information(&dlg,tr("Choose Source"),tr("No compatible %1 channel in this take.").arg(b.attr));return;
            }
            bool ok=false;
            auto value=QInputDialog::getItem(&dlg,tr("Choose Source"),b.title(),options,indices.indexOf(mapping[i]),false,&ok);
            if(!ok || !options.contains(value))return;
            bind(i,indices.at(options.indexOf(value)));refresh();
        };
        connect(assign,&QPushButton::clicked,&dlg,choose);
        connect(&list,&QTreeWidget::itemDoubleClicked,&dlg,choose);
        connect(reset,&QPushButton::clicked,&dlg,restore);
        for(auto button:{all,none})connect(button,&QPushButton::clicked,&dlg,[&,button]{
            QSignalBlocker block(&list);
            for(int i=0;i<targets.size();++i)if(!targets[i]->isHidden() && mapping[i]>=0)
                targets[i]->setCheckState(0,button==all?Qt::Checked:Qt::Unchecked);
            refresh();
        });
        connect(&filter,&QLineEdit::textChanged,&dlg,refresh);
        connect(&list,&QTreeWidget::itemChanged,&dlg,refresh);
        connect(&list,&QTreeWidget::currentItemChanged,&dlg,refresh);
        restore();
        if(!dlg.exec())return false;
        result.clear();
        for(int i=0;i<targets.size();++i)if(mapping[i]>=0 && targets[i]->checkState(0)==Qt::Checked)result[i]=mapping[i];
        if(align)*align=playhead.isChecked();
        return !result.isEmpty();
    }
