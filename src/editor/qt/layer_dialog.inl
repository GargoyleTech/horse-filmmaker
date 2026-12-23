    bool chooseLayerKeys(LayerStack::Track &track,const QtLog &clock,Curve *scalar,QString label,const QTreeWidgetItem *group=nullptr){
        QDialog dialog(this);dialog.setWindowTitle(track.sharedChannels?tr("Edit Shared Animation — %1").arg(label):tr("Edit Lower Layers \u2014 %1").arg(label));
        dialog.resize(900,560);
        auto layout=new QVBoxLayout(&dialog);
        if(track.sharedChannels){
            auto notice=new QLabel(tr("Changes affect all %1 channels. Times are local to the shared log.").arg(track.sharedChannels));
            auto summary=new QHBoxLayout;layout->addLayout(summary);
            notice->setWordWrap(true);summary->addWidget(notice,1);
            if(group){
                auto show=new QCheckBox(tr("Affected Channels"));

                summary->addWidget(show);
                auto targets=new QTreeWidget;targets->setRootIsDecorated(false);targets->setAlternatingRowColors(true);
                targets->setHeaderLabels({tr("Channel"),tr("Target"),tr("Attribute"),tr("Clip")});
                targets->setColumnWidth(0,220);targets->setColumnWidth(1,190);targets->setColumnWidth(2,130);
                targets->setMaximumHeight(130);targets->setMinimumHeight(80);targets->hide();
                targets->setAccessibleName(show->text());targets->setSelectionMode(QAbstractItemView::NoSelection);
                for(int i=0;i<group->childCount();++i){
                    auto row=group->child(i)->clone();
                    targets->addTopLevelItem(row);
                    for(int j=0;j<4;++j)if(row->toolTip(j).isEmpty())row->setToolTip(j,row->text(j));
                }
                layout->addWidget(targets);
                connect(show,&QCheckBox::toggled,targets,&QWidget::setVisible);
            }
        }
        auto bar=new QHBoxLayout;layout->addLayout(bar);
        auto layer=new QComboBox,reference=new QComboBox,axis=new QComboBox;
        reference->addItem(tr("None"));
        int top=int(track.keys.size())-1;
        QStringList names;
        for(int i=0;i<=top;++i){
            QString name=i==0?tr("1 (base)"):i==top?tr("%1 (top)").arg(i+1):tr("Layer %1").arg(i+1);
            if(track.packedBytes.value(i))name+=tr(" (compressed)");
            names<<name;
            if(i<top || track.sharedChannels)layer->addItem(name);
            reference->addItem(name);
        }
        layer->setCurrentIndex(track.sharedChannels?top:top-1);reference->setCurrentIndex(track.sharedChannels?top:top+1);
        for(int i=0;i<track.width;++i)axis->addItem(track.width==1?tr("Value"):QString("XYZW").mid(i,1));
        bar->addWidget(new QLabel(tr("Editing")));bar->addWidget(layer);
        bar->addWidget(new QLabel(tr("Compare")));bar->addWidget(reference);
        bar->addWidget(new QLabel(tr("Component")));bar->addWidget(axis);bar->addStretch();
        auto focusKey=new QPushButton(tr("Frame Key"));bar->addWidget(focusKey);
        focusKey->setToolTip(tr("Center the selected key and nearby keys in time."));
        auto frame=new QPushButton(tr("Frame All"));bar->addWidget(frame);
        auto plot=new LayerKeyPlot;layout->addWidget(plot,1);
        connect(focusKey,&QPushButton::clicked,plot,&LayerKeyPlot::frameKey);
        auto sampleNative=[&,film=s.film](const Samples &keys,const QVector<int> &ticks,Samples &out){
            if(film!=s.film || track.logId.size()!=16 || keys.isEmpty() || ticks.isEmpty())return false;
            out.resize(ticks.size());
            return QtSampleLayerDraft(film,track.logId.constData(),track.width,int(keys.size()),keys.constData(),
                                      int(ticks.size()),ticks.constData(),out.data());
        };
        auto hint=new QLabel(tr("Scroll to zoom time, middle-drag to pan. Drag a key or double-click to insert. Dashed lines show the comparison layer. Curves use native interpolation. Straight guides appear during a drag or when sampling fails."));
        hint->setWordWrap(true);layout->addWidget(hint);
        auto form=new QHBoxLayout;layout->addLayout(form);
        auto index=new QSpinBox;auto tick=new QSpinBox;tick->setRange(-INT_MAX,INT_MAX-1);
        auto time=new QLabel;
        auto sessionFrame=new QSpinBox;sessionFrame->setRange(0,qMax(0,s.count-1));
        sessionFrame->setAccessibleName(tr("Session frame"));
        sessionFrame->setToolTip(tr("Enter a whole session frame to set the local tick. The readout shows the actual frame after time conversion."));
        sessionFrame->setKeyboardTracking(false);
        auto snap=new QPushButton(tr("Snap to Frame"));snap->setAutoDefault(false);
        connect(snap,&QPushButton::clicked,&dialog,[&]{tick->setValue(clock.tick(clock,sessionFrame->value()));});
        auto playhead=new QPushButton(tr("Use Playhead"));playhead->setAutoDefault(false);
        auto syncTime=[&](int t){
            if(track.sharedChannels){time->setText(tr("%1 seconds").arg(t/10000.,0,'f',4));return;}
            const double f=clock.frame(clock,t);
            time->setText(tr("Actual frame %1").arg(f,0,'f',3));
            QSignalBlocker guard(sessionFrame);
            sessionFrame->setValue(qRound(qBound(0.,f,double(sessionFrame->maximum()))));
        };
        connect(tick,&QSpinBox::valueChanged,&dialog,syncTime);
        connect(sessionFrame,&QSpinBox::valueChanged,&dialog,[&](int f){tick->setValue(clock.tick(clock,f));});
        connect(playhead,&QPushButton::clicked,&dialog,[&]{tick->setValue(clock.tick(clock,s.frame));});
        form->addWidget(new QLabel(tr("Key")));form->addWidget(index);
        form->addWidget(new QLabel(tr("Local tick")));form->addWidget(tick);
        auto frameLabel=new QLabel(tr("Session frame"));form->addWidget(frameLabel);form->addWidget(sessionFrame);
        form->addWidget(snap);form->addWidget(playhead);form->addSpacing(8);form->addWidget(time);form->addStretch();
        if(track.sharedChannels){frameLabel->hide();sessionFrame->hide();snap->hide();playhead->hide();}
        auto values=new QHBoxLayout;layout->addLayout(values);
        QVector<QLineEdit*> fields;
        QVector<QLabel*> captions;
        QCheckBox *degrees=nullptr;
        if(track.width==4){
            degrees=new QCheckBox(tr("Angles"));values->addWidget(degrees);
            degrees->setToolTip(tr("Enter pitch, yaw and roll in degrees. The plot follows the selected rotation format."));
        }
        for(int i=0;i<track.width;++i){
            auto edit=new QLineEdit;fields<<edit;
            captions<<new QLabel(axis->itemText(i));
            values->addWidget(captions.last());values->addWidget(edit);
        }
        auto incoming=new QComboBox,outgoing=new QComboBox;
        if(track.curved){
            auto shapes=new QHBoxLayout;layout->addLayout(shapes);
            for(auto box:{incoming,outgoing}){
                shapes->addWidget(new QLabel(box==incoming?tr("Incoming"):tr("Outgoing")));shapes->addWidget(box);
                for(int i=0;i<16;++i)if(i!=14 || track.width==1)
                    box->addItem(i?timeline->layerInterpolationName(i,track.width):tr("Default"),i);
            }
        }else{delete incoming;delete outgoing;incoming=outgoing=nullptr;}
        auto commands=new QHBoxLayout;layout->addLayout(commands);
        auto button=[&](QString text){auto b=new QPushButton(text);b->setAutoDefault(false);commands->addWidget(b);return b;};
        auto update=button(tr("Update Key")),insert=button(tr("Insert Key")),remove=button(tr("Delete Key"));
        auto revert=button(tr("Revert Layer"));
        revert->setToolTip(tr("Restore this layer to its state when the dialog opened. Other edits are kept."));
        commands->addStretch();
        auto undo=button(tr("Undo")),redo=button(tr("Redo"));
        auto storage=new QLabel;storage->setWordWrap(true);layout->addWidget(storage);
        auto status=new QLabel;status->setWordWrap(true);layout->addWidget(status);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);
        auto save=buttons->button(QDialogButtonBox::Save);save->setText(tr("Apply Layers"));save->setAutoDefault(false);
        layout->addWidget(buttons);
        for(auto b:dialog.findChildren<QPushButton*>())b->setAutoDefault(false);
        struct Edit{int layer,before,after;Samples from,to;};
        QVector<Edit> edits;int cursor=0;
        auto current=[&]()->Samples&{return track.keys[layer->currentIndex()];};
        Samples projected[2];
        auto usingAngles=[&](){return degrees && degrees->isChecked();};
        auto projectAngles=[](PoseKey &key,const PoseKey *anchor){
            float a[3];TransformGraph::angles(key,a);
            for(int i=0;i<3;++i){
                double v=a[i];
                if(anchor)v+=360.*std::round((anchor->v[i]-v)/360.);
                key.v[i]=float(v);
            }
            key.v[3]=0;
        };
        auto setTracks=[&](){
            auto bind=[&](int slot,int index)->const Samples*{
                if(index<0)return nullptr;
                const auto &source=track.keys.at(index);
                if(!usingAngles())return &source;
                auto &view=projected[slot];view=source;
                // Keep the visible turn stable when the first key crosses
                // +/-180. Undo and redo use the same original anchor.
                PoseKey anchor={};
                const PoseKey *previous=nullptr;
                if(slot && !projected[0].isEmpty())previous=&projected[0].first();
                else if(!track.original.at(index).isEmpty()){
                    anchor=track.original.at(index).first();
                    projectAngles(anchor,nullptr);previous=&anchor;
                }
                for(auto &k:view){projectAngles(k,previous);previous=&k;}
                return &view;
            };
            plot->keys=bind(0,layer->currentIndex());
            plot->reference=bind(1,reference->currentIndex()-1);
            plot->component=axis->currentIndex();
        };
        plot->sample=[&](const Samples &view,const QVector<int> &ticks,Samples &out){
            if(!usingAngles())return sampleNative(view,ticks,out);
            int index=(&view==&projected[0])?layer->currentIndex():reference->currentIndex()-1;
            if(index<0 || view.isEmpty() || !sampleNative(track.keys.at(index),ticks,out))return false;
            // Anchor to authored keys, even if zooming cuts the previous
            // turn out of the sampled interval.
            int j=0;
            for(int n=0;n<out.size();++n){
                while(j+1<view.size() && view[j+1].tick<=ticks.at(n))++j;
                projectAngles(out[n],&view.at(j));
            }
            return true;
        };
        float shownDegrees[3]={};
        auto displayValues=[&](const PoseKey &k){
            const bool angles=degrees && degrees->isChecked();
            float a[3]={};
            if(angles && plot->selected>=0){
                auto &key=projected[0].at(plot->selected);
                for(int i=0;i<3;++i)a[i]=key.v[i];
            }
            const QStringList names={tr("Pitch"),tr("Yaw"),tr("Roll")};
            for(int j=0;j<fields.size();++j){
                bool show=!angles || j<3;
                fields[j]->setVisible(show);captions[j]->setVisible(show);
                if(!show)continue;
                auto name=angles?names.at(j):axis->itemText(j);
                captions[j]->setText(name);captions[j]->setMinimumWidth(captions[j]->sizeHint().width());
                fields[j]->setAccessibleName(name);
                if(angles){
                    const auto text=QString::number(a[j],'f',4);
                    shownDegrees[j]=text.toFloat();
                    fields[j]->setText(shownDegrees[j]==0?QStringLiteral("0.0000"):text);
                }else fields[j]->setText(QString::number(k.v[j],'g',9));
            }
        };
        if(degrees)connect(degrees,&QCheckBox::toggled,&dialog,[&](bool on){
            for(auto field:fields)if(field->isModified()){
                QSignalBlocker guard(degrees);degrees->setChecked(!on);
                status->setText(tr("Update or insert the pending values before changing rotation format."));return;
            }
            PoseKey key={};key.v[3]=1;
            if(plot->selected>=0 && plot->selected<current().size())key=current().at(plot->selected);
            {
                QSignalBlocker block(axis);
                int old=axis->currentIndex();axis->clear();
                if(on)axis->addItems({tr("Pitch"),tr("Yaw"),tr("Roll")});
                else axis->addItems({"X","Y","Z","W"});
                axis->setCurrentIndex(qBound(0,old,axis->count()-1));
            }
            setTracks();plot->invalidateSamples();plot->frameAll();
            displayValues(key);
            status->setText(on?tr("Angles are in degrees. The plot follows the nearest turn across 180 degrees."):tr("Quaternions use XYZW order. Edited rotations are normalized."));
        });
        auto refresh=[&](int row,bool fit){
            const QSignalBlocker blocker(index);
            auto &keys=current();int count=int(keys.size());
            row=count?qBound(0,row,count-1):-1;
            index->setRange(count?1:0,count);index->setValue(row+1);index->setSuffix(tr(" of %1").arg(count));
            index->setEnabled(count>0);focusKey->setEnabled(count>0);
            plot->selected=row;setTracks();
            if(fit)plot->frameAll();else plot->update();
            PoseKey k={};k.v[3]=1;
            if(row>=0)k=keys.at(row);else if(!track.sharedChannels)k.tick=clock.tick(clock,s.frame);
            tick->setValue(k.tick);syncTime(k.tick);
            displayValues(k);
            if(track.curved){
                incoming->setCurrentIndex(incoming->findData(k.curve>>8));
                outgoing->setCurrentIndex(outgoing->findData(k.curve&255));
            }
            update->setEnabled(count>0);remove->setEnabled(count>1 || (count && layer->currentIndex()>0));
            undo->setEnabled(cursor>0);redo->setEnabled(cursor<edits.size());
            bool changed=false;
            QStringList expanded;
            qint64 delta=0;
            for(int i=0;i<layer->count();++i){
                const bool dirty=track.keys.at(i)!=track.original.at(i);
                const QString name=names.at(i)+(dirty?QStringLiteral(" *"):QString());
                if(layer->itemText(i)!=name){
                    layer->setItemText(i,name);
                    reference->setItemText(i+1,name);
                }
                if(i==layer->currentIndex())revert->setEnabled(dirty);
                changed|=dirty;
                if(!dirty || !track.packedBytes.value(i))continue;
                expanded<<QString::number(i+1);
                delta+=qint64(track.keys.at(i).size())*track.width*4-track.packedBytes.at(i)
                      +(track.keys.at(i).size()-track.original.at(i).size())*(track.curved?8:4);
            }
            save->setEnabled(changed);
            storage->setVisible(!expanded.isEmpty());
            if(!expanded.isEmpty()){
                auto size=QLocale().formattedDataSize(qAbs(delta));
                storage->setText(tr("Apply saves edited layers uncompressed (%1). Estimated size change %2%3.")
                    .arg(expanded.join(", "),delta<0?QStringLiteral("-"):QStringLiteral("+"),size));
            }
            status->setText(degrees && degrees->isChecked()?tr("Angles are in degrees. The plot follows the nearest turn across 180 degrees."):track.width==4?tr("Quaternions use XYZW order. Edited rotations are normalized."):tr("One tick is 0.0001 seconds in channel time. Update Key commits numeric changes to this dialog."));
        };
        auto replaceKeys=[&](const Samples &next,int dest,bool fit){
            auto &keys=current();
            if(keys==next){refresh(dest,false);return;}
            edits.resize(cursor);edits.append(Edit{layer->currentIndex(),plot->selected,dest,keys,next});
            if(edits.size()>32)edits.removeFirst();
            cursor=int(edits.size());keys=next;refresh(dest,fit);
        };
        connect(revert,&QPushButton::clicked,&dialog,[&]{
            replaceKeys(track.original.at(layer->currentIndex()),plot->selected,true);
        });
        auto commit=[&](int row,PoseKey k,bool erase){
            auto &keys=current();
            Samples next=keys;
            if(row>=0)next.removeAt(row);
            int dest=row;
            if(!erase){
                if(k.tick==INT_MIN || k.tick==INT_MAX){status->setText(tr("Invalid key time."));plot->update();return;}
                for(int i=0;i<track.width;++i)if(!qIsFinite(k.v[i])){status->setText(tr("Invalid value."));return;}
                if(track.sharedChannels && track.width==1)for(const auto &field:track.destinations)
                    if(!validLensSample(nullptr,field,k.v[0])){status->setText(tr("Invalid value for a linked camera channel."));return;}
                if(scalar && !validLensSample(scalar,scalar->attribute,k.v[0])){status->setText(tr("Invalid lens value."));return;}
                if(track.width==4 && (row<0 || memcmp(keys.at(row).v,k.v,16))){
                    auto q=TransformGraph::rotation(k);
                    if(!qIsFinite(q.lengthSquared()) || q.lengthSquared()<1.e-8f){status->setText(tr("Enter a nonzero quaternion."));return;}
                    TransformGraph::store(k,q.normalized());
                }
                dest=int(std::lower_bound(next.cbegin(),next.cend(),k.tick,[](const PoseKey &a,int t){return a.tick<t;})-next.cbegin());
                if(dest<next.size() && next.at(dest).tick==k.tick){status->setText(tr("There is already a key at this time."));plot->update();return;}
                next.insert(dest,k);
            }
            replaceKeys(next,dest,false);
        };
        auto numeric=[&](bool add){
            PoseKey k={};k.tick=tick->value();
            bool angles=degrees && degrees->isChecked(),modified=false;
            for(int j=0;j<(angles?3:fields.size());++j){
                bool ok=false;k.v[j]=fields[j]->text().toFloat(&ok);
                if(!ok || !qIsFinite(k.v[j])){status->setText(tr("Enter a number for each value."));return;}
            }
            if(angles){
                PoseKey base={};base.v[3]=1;
                if(plot->selected>=0 && plot->selected<current().size())base=current().at(plot->selected);
                // Display rounding must not nudge the other axes or re-encode
                // a packed layer just because the user retyped the same value.
                float a[3];TransformGraph::angles(base,a);
                for(int j=0;j<3;++j)if(k.v[j]!=shownDegrees[j]){a[j]=k.v[j];modified=true;}
                if(modified)TransformGraph::storeAngles(k,a,base);
                else for(int j=0;j<4;++j)k.v[j]=base.v[j];
            }
            if(track.curved)k.curve=(incoming->currentData().toInt()<<8)|outgoing->currentData().toInt();
            commit(add?-1:plot->selected,k,false);
        };
        auto replay=[&](bool forward){
            const auto &e=edits.at(forward?cursor++:--cursor);
            QSignalBlocker blocker(layer);layer->setCurrentIndex(e.layer);current()=forward?e.to:e.from;
            refresh(forward?e.after:e.before,true);
        };
        plot->pick=[&](int row){refresh(row,false);};
        auto assignComponent=[&](PoseKey &key,float v){
            if(!usingAngles()){key.v[plot->component]=v;return;}
            float a[3];TransformGraph::angles(key,a);
            a[plot->component]=v;
            TransformGraph::storeAngles(key,a,key);
        };
        plot->moveKey=[&](int row,int t,float v){
            auto key=current().at(row);key.tick=t;
            if(v!=plot->keys->at(row).v[plot->component])assignComponent(key,v);
            commit(row,key,false);
        };
        plot->insertKey=[&](int t,float v){
            PoseKey key={};key.v[3]=1;
            auto &keys=current();
            if(!keys.isEmpty()){
                auto it=std::lower_bound(keys.cbegin(),keys.cend(),t,[](const PoseKey &a,int x){return a.tick<x;});
                key=it==keys.cend()?keys.last():*it;
                if(it!=keys.cbegin() && it!=keys.cend()){
                    if(track.width>1){
                        Samples values;
                        if(!sampleNative(keys,QVector<int>{t},values)){
                            status->setText(tr("Cannot sample the other components at this time. Use the numeric fields to insert a key."));
                            return;
                        }
                        for(int i=0;i<track.width;++i)key.v[i]=values.first().v[i];
                    }
                }
            }
            key.tick=t;assignComponent(key,v);commit(-1,key,false);
        };
        connect(index,&QSpinBox::valueChanged,&dialog,[&](int n){refresh(n-1,false);});
        connect(layer,&QComboBox::currentIndexChanged,&dialog,[&]{refresh(0,true);});
        for(auto box:{reference,axis})connect(box,&QComboBox::currentIndexChanged,&dialog,[&]{
            // Changing the view must not overwrite pending numeric edits.
            setTracks();plot->invalidateSamples();
            plot->frameAll();
        });
        connect(frame,&QPushButton::clicked,plot,&LayerKeyPlot::frameAll);
        connect(update,&QPushButton::clicked,&dialog,[&]{numeric(false);});
        connect(insert,&QPushButton::clicked,&dialog,[&]{numeric(true);});
        connect(remove,&QPushButton::clicked,&dialog,[&]{commit(plot->selected,PoseKey{},true);});
        connect(undo,&QPushButton::clicked,&dialog,[&]{replay(false);});
        connect(redo,&QPushButton::clicked,&dialog,[&]{replay(true);});
        connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        refresh(0,true);
        return dialog.exec()==QDialog::Accepted && track.changed();
    }

    QString editLowerLayerKeys(const QString &id){
        pause();
        if(movie || openRequested || shown!=s.frame)return tr("Wait for the current frame.");
        auto c=curveFor(id);auto m=motions.constFind(id);
        if(c?c->generated:(m==motions.cend() || !m->animated || m->generated))return tr("Select a recorded channel.");
        const QtLog clock=c?c->b:m->log;
        if(!clock.tick || !clock.frame || clock.layerCount<2)return tr("No editable lower layers.");
        auto label=c?c->name:transforms.value(m->target).name+(m->rotation?tr(" / Rotation"):tr(" / Position"));
        int width=c?1:m->rotation?4:3;
        QByteArray after;QMap<int,int> copies;int count=0;
        auto error=renderBase(after,nullptr,copies);
        if(!error.isEmpty())return error;
        const auto shot=s.shotId;auto film=s.film;
        QByteArray before=after;
        error=SessionFile::encodeOverrides(before,count,copies);
        if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(after.begin(),after.end()));
            LayerStack::Track track;
            error=track.read(src,film,id,width);
            if(!error.isEmpty())return error;
            if(!chooseLayerKeys(track,clock,c,label))return {};
            if(movie || openRequested || shot!=s.shotId || film!=s.film)return tr("The active session changed.");
            error=track.write(src,after);
            if(!error.isEmpty())return error;
        }catch(const std::exception &e){return utf(e.what());}
        error=SessionFile::encodeOverrides(after,count,copies);
        if(!error.isEmpty())return error;
        ClipHistory::Change step;step.label=tr("Edit Lower Layers");
        restoreLayerSelection(step,{});
        return finishStructure(step,before,after,s.frame);
    }
