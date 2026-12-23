    // Shared channels can have different clocks and target elements. Keep
    // them outside the graph's one-layer-ID to one-control binding.
    QString manageSharedAnimation(){
        pause();
        if(movie || openRequested || shown!=s.frame || !s.film)return tr("Wait for the current frame.");
        const auto shot=s.shotId;auto film=s.film;
        QByteArray after;QMap<int,int> copies;int count=0;
        QString error=renderBase(after,nullptr,copies);
        if(!error.isEmpty())return error;
        QByteArray before=after;
        error=SessionFile::encodeOverrides(before,count,copies);
        if(!error.isEmpty())return error;
        bool separate=false;
        try{
            dmx::Document src(dmx::Bytes(after.begin(),after.end()));
            QMap<int,QList<int>> users;
            QHash<int,QStringList> clips;
            auto text=[](dmx::View v){return QString::fromUtf8(v.data(),qsizetype(v.size()));};
            for(int i=0;i<int(src.nodes.size());++i){
                const auto &e=src[i];
                if(e.type=="DmeChannel" && e.ref("log")>=0)users[e.ref("log")]<<i;
                if(e.type=="DmeChannelsClip")for(int ch:e.refs("channels"))
                    if(ch>=0)clips[ch]<<text(e.name);
            }
            QDialog dialog(this);dialog.setWindowTitle(tr("Shared Animation Logs"));
            QVBoxLayout layout(&dialog);
            QLabel note(tr("Select a channel to give it a private copy, or edit the keys for all channels in its group."));
            note.setWordWrap(true);layout.addWidget(&note);
            QLineEdit filter;filter.setClearButtonEnabled(true);
            filter.setPlaceholderText(tr("Filter by channel, target, clip or log type"));layout.addWidget(&filter);
            QTreeWidget tree;layout.addWidget(&tree,1);
            tree.setHeaderLabels({tr("Log / Channel"),tr("Target"),tr("Attribute"),tr("Clip"),tr("Layers")});
            tree.setRootIsDecorated(true);tree.setAlternatingRowColors(true);
            tree.setColumnWidth(0,245);tree.setColumnWidth(1,190);tree.setColumnWidth(2,130);tree.setColumnWidth(3,180);
            for(auto it=users.cbegin();it!=users.cend();++it){
                if(it->size()<2)continue;
                const auto &log=src[it.key()];
                int width=log.type=="DmeFloatLog"?1:log.type=="DmeVector3Log"?3:log.type=="DmeQuaternionLog"?4:0;
                if(!width)continue;
                auto group=new QTreeWidgetItem(&tree);
                group->setText(0,tr("%1   (%2 channels)").arg(text(log.type)).arg(it->size()));
                group->setText(1,text(log.name));group->setText(4,QString::number(log.refs("layers").size()));
                group->setData(0,Qt::UserRole,it.key());group->setData(1,Qt::UserRole,width);
                group->setToolTip(0,Transfer::guid(src,it.key()));
                for(int ch:*it){
                    const auto &c=src[ch];int target=c.ref("toElement");
                    auto row=new QTreeWidgetItem(group);
                    row->setText(0,text(c.name).isEmpty()?tr("Channel %1").arg(ch):text(c.name));
                    row->setData(0,Qt::UserRole,ch);row->setToolTip(0,Transfer::guid(src,ch));
                    if(target>=0){
                        row->setText(1,text(src[target].name).isEmpty()?text(src[target].type):text(src[target].name));
                        row->setToolTip(1,text(src[target].type)+" "+Transfer::guid(src,target));
                    }
                    row->setText(2,text(c.str("toAttribute")));row->setText(3,clips.value(ch).join(", "));
                }
                group->setExpanded(true);
            }
            QDialogButtonBox buttons(QDialogButtonBox::Close);layout.addWidget(&buttons);
            auto edit=buttons.addButton(tr("Edit Shared Keys..."),QDialogButtonBox::ActionRole);
            auto detach=buttons.addButton(tr("Make Independent..."),QDialogButtonBox::ActionRole);
            for(auto b:buttons.buttons())if(auto p=qobject_cast<QPushButton*>(b))p->setAutoDefault(false);
            if(!tree.topLevelItemCount())note.setText(tr("This session has no shared float, position or rotation logs."));
            auto selection=[&]{
                auto row=tree.currentItem();
                edit->setEnabled(row && row->isSelected());
                detach->setEnabled(edit->isEnabled() && row->parent());
            };
            connect(&tree,&QTreeWidget::itemSelectionChanged,&dialog,selection);
            connect(&filter,&QLineEdit::textChanged,&dialog,[&](QString query){
                tree.clearSelection();
                for(int i=0;i<tree.topLevelItemCount();++i){
                    auto group=tree.topLevelItem(i);
                    bool match=false;
                    for(int j=-1;j<group->childCount();++j){
                        auto row=j<0?group:group->child(j);
                        for(int col=0;col<4;++col)match|=row->text(col).contains(query,Qt::CaseInsensitive);
                    }
                    group->setHidden(!match);
                }
            });
            connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            connect(edit,&QPushButton::clicked,&dialog,&QDialog::accept);
            connect(&tree,&QTreeWidget::itemDoubleClicked,&dialog,[&](QTreeWidgetItem *row,int){
                if(row && row->parent() && row->isSelected())dialog.accept();
            });
            connect(detach,&QPushButton::clicked,&dialog,[&]{separate=true;dialog.accept();});
            selection();dialog.resize(885,470);
            if(dialog.exec()!=QDialog::Accepted || !tree.currentItem())return {};
            auto row=tree.currentItem();auto group=row->parent()?row->parent():row;
            int log=group->data(0,Qt::UserRole).toInt();
            if(separate){
                if(!row->parent())return {};
                const int others=group->childCount()-1;
                QMessageBox confirm(QMessageBox::Question,tr("Make Independent"),
                    others==1?tr("Copy the animation for %1 (%2) and leave the other channel on the original log?")
                        .arg(row->text(0),row->text(1)):
                        tr("Copy the animation for %1 (%2) and leave the other %3 channels on the original log?")
                        .arg(row->text(0),row->text(1),QString::number(others)),QMessageBox::Yes|QMessageBox::Cancel,this);
                confirm.setTextFormat(Qt::PlainText);confirm.setDefaultButton(QMessageBox::Cancel);
                if(confirm.exec()!=QMessageBox::Yes)return {};
                error=SharedLogs::detach(src,after,row->data(0,Qt::UserRole).toInt());
            }else{
                auto &layers=src[log].refs("layers");
                if(layers.empty() || layers.back()<0)return tr("This log has no editable layers.");
                LayerStack::Track track;
                if(s.film!=film || openRequested)return tr("The active session changed.");
                error=track.read(src,film,Transfer::guid(src,layers.back()),group->data(1,Qt::UserRole).toInt(),group->childCount());
                if(!error.isEmpty())return error;
                if(!chooseLayerKeys(track,QtLog{},nullptr,group->text(0),group))return {};
                error=track.write(src,after);
            }
        }catch(const std::exception &e){return utf(e.what());}
        if(!error.isEmpty())return error;
        if(movie || openRequested || shot!=s.shotId || film!=s.film)return tr("The active session changed.");
        error=SessionFile::encodeOverrides(after,count,copies);
        if(!error.isEmpty())return error;
        ClipHistory::Change step;step.label=separate?tr("Make Channel Independent"):tr("Edit Shared Animation");
        restoreLayerSelection(step,{});
        return finishStructure(step,before,after,s.frame);
    }
