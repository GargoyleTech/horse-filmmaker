#include "preset_samples.inl"
    struct PresetDetailSource {int id;QString actor,reason;UserPresets::Pose pose;};
    void showPresetDetails(QWidget *parent,const QList<PresetDetailSource> &sources,const QString &group,const QString &label){
        QDialog dialog(parent);dialog.setWindowTitle(tr("Preset Details"));dialog.resize(1050,580);
        QVBoxLayout layout(&dialog);
        QLabel heading(group+"  /  "+label);heading.setTextFormat(Qt::PlainText);
        heading.setTextInteractionFlags(Qt::TextSelectableByMouse);layout.addWidget(&heading);
        QHBoxLayout tools;
        QComboBox scope;scope.setObjectName("detailScope");scope.addItem(tr("All animation sets"),-1);
        QLineEdit search;search.setPlaceholderText(tr("Filter by set, control, type or binding"));search.setClearButtonEnabled(true);
        QCheckBox issues(tr("Only unavailable"));
        tools.addWidget(&scope);tools.addWidget(&search,1);tools.addWidget(&issues);layout.addLayout(&tools);
        QTreeWidget tree;tree.setObjectName("PresetDetailsTable");
        tree.setHeaderLabels({tr("Control"),tr("Type"),tr("Stored"),tr("Resolved"),tr("Binding"),tr("Animation set")});
        tree.header()->moveSection(5,0);tree.header()->setStretchLastSection(false);
        for(int i=0;i<6;++i)tree.header()->setSectionResizeMode(i,(i==2 || i==3)?QHeaderView::Stretch:QHeaderView::ResizeToContents);
        tree.setRootIsDecorated(false);tree.setAlternatingRowColors(true);
        tree.setSelectionMode(QAbstractItemView::ExtendedSelection);
        layout.addWidget(&tree,3);
        struct Track {int part;Samples keys;QString scene;};
        QMap<QTreeWidgetItem*,Track> tracks;
        auto number=[](float f){return QString::number(f,'g',7);};
        auto components=[&](const float *v,int n){
            QStringList values;for(int i=0;i<n;++i)values<<number(v[i]);return values.join(", ");
        };
        auto unpack=[&](const QByteArray &data,int n){
            if(data.size()!=int(sizeof(float))*n)return tr("Invalid data");
            float v[4];memcpy(v,data.constData(),data.size());return components(v,n);
        };
        for(const auto &source:sources){
            const auto &pose=source.pose;
            const auto &lib=shotPresets.owners.constFind(source.id).value();
            scope.addItem(source.actor,source.id);
            auto add=[&](QString name,QString type,QString stored,QString resolved,QString error){
                auto row=new QTreeWidgetItem(&tree,{name,type,stored,resolved,error.isEmpty()?tr("Available"):error,source.actor});
                row->setData(0,Qt::UserRole,source.id);row->setData(4,Qt::UserRole,!error.isEmpty());
                for(int i=0;i<6;++i)row->setToolTip(i,row->text(i));
                if(!error.isEmpty())row->setForeground(4,QColor(243,184,107));
                return row;
            };
            if(!source.reason.isEmpty()){add(label,tr("Preset"),{}, {},source.reason);continue;}
            FacePose local;
            bool anchored=pose.anchored();
            QString anchorError;
            if(anchored){
                lib.fillBones(local,pose);
                if(local.anchors.isEmpty())anchorError=tr("Missing anchor");
                else if(!resolveAnchors(local,true))anchorError=tr("Anchor unavailable");
            }
            auto transformError=[&](const QString &id,int r)->QString{
                if(!anchorError.isEmpty())return anchorError;
                auto t=transforms.constFind(id);
                if(t==transforms.cend() || t->shot!=s.shotId)return tr("Missing");
                if(currentLink(id).flags)return tr("Locked");
                auto m=t->part(r);if(!m || !m->animated)return tr("No animation channel");
                return {};
            };
            const auto values=lib.resolvedWeights(pose);
            for(auto it=values.cbegin();it!=values.cend();++it){
                auto raw=pose.weights.constFind(it.key());bool direct=raw!=pose.weights.cend();
                auto c=curveFor(lib.channels.value(it.key().toLower()));
                if(!c && pose.balances.contains(it.key())){
                    add(it.key(),tr("Legacy value"),number(it.value()),tr("Used for stereo sides"),anchorError);continue;
                }
                bool scene=c && c->model==-1;
                float v=it.value();QString error=anchorError;
                if(!c || c->shot!=s.shotId)error=tr("Missing");
                else if(scene && !scenePresetValue(*c,v,v))error=tr("Cannot convert");
                add(it.key(),scene?tr("Scene control"):direct?tr("Facial control"):tr("Calculated side"),
                    direct?number(raw.value()):tr("Value and balance"),error.isEmpty()?number(v):tr("Unavailable"),error);
            }
            for(auto it=pose.balances.cbegin();it!=pose.balances.cend();++it){
                bool l=curveFor(lib.channels.value("left_"+it.key().toLower()))!=nullptr;
                bool r=curveFor(lib.channels.value("right_"+it.key().toLower()))!=nullptr;
                add(it.key(),tr("Legacy balance"),number(it.value()),l&&r?tr("Left and right"):l?tr("Left only"):r?tr("Right only"):tr("No sides"),
                    l&&r?anchorError:tr("Missing side"));
            }
            for(int r=0;r<2;++r){
                if(anchored && pose.animated()){
                    const auto &keys=pose.anchorSamples[r];
                    auto row=add(pose.anchor,r?tr("Anchor rotation"):tr("Anchor position"),
                        tr("%1 samples").arg(keys.size()),tr("Moving world reference"),anchorError);
                    tracks.insert(row,Track{r+1,keys,{}});
                }else if(anchored)add(pose.anchor,r?tr("Anchor rotation"):tr("Anchor position"),
                    unpack(r?pose.anchorOrientation:pose.anchorPosition,r?4:3),tr("World reference"),anchorError);
                for(auto it=pose.bones[r].cbegin();it!=pose.bones[r].cend();++it){
                    auto id=anchored?lib.pairId(it.key()):lib.animatedId(r+1,it.key());
                    auto error=transformError(id,r);
                    QString result=tr("Local transform");
                    if(anchored){
                        if(!local.bones[r].contains(id) && error.isEmpty())error=tr("Missing pair");
                        result=error.isEmpty()?components(local.bones[r].value(id).v,r?4:3):tr("Unavailable");
                    }
                    add(it.key(),anchored?(r?tr("World rotation"):tr("World position")):(r?tr("Rotation"):tr("Position")),
                        unpack(it.value(),r?4:3),result,error);
                }
            }
            for(int part=0;part<3;++part)for(auto it=pose.animation[part].cbegin();it!=pose.animation[part].cend();++it){
                const auto &keys=it.value();
                auto id=lib.animatedId(part,it.key());QString error,scene;
                if(part)error=transformError(id,part-1);
                else if(auto c=curveFor(id);c && c->shot==s.shotId){
                    if(c->model==-1){
                        scene=id;
                        for(auto &k:keys){float value;if(!scenePresetValue(*c,k.v[0],value)){error=tr("Cannot convert");break;}}
                    }
                }else error=tr("Missing");
                auto span=keys.isEmpty()?tr("No samples"):tr("%1 to %2 s").arg(keys.first().tick/10000.,0,'f',4).arg(keys.last().tick/10000.,0,'f',4);
                auto row=add(it.key(),part==0?tr("Animated control"):anchored?(part==1?tr("World position"):tr("World rotation")):part==1?tr("Animated position"):tr("Animated rotation"),
                    tr("%1 samples").arg(keys.size()),span,error);
                tracks.insert(row,Track{part,keys,scene});
            }
        }
        scope.setVisible(sources.size()>1);
        tree.sortItems(0,Qt::AscendingOrder);tree.setSortingEnabled(true);
        PresetSampleModel model;
        QWidget panel;QVBoxLayout info(&panel);info.setContentsMargins(0,0,0,0);
        QLabel caption;caption.setTextFormat(Qt::PlainText);info.addWidget(&caption);
        QSplitter split;info.addWidget(&split);
        QTableView table;table.setModel(&model);table.setObjectName("presetSampleTable");
        table.setSelectionBehavior(QAbstractItemView::SelectRows);table.setSelectionMode(QAbstractItemView::SingleSelection);
        table.horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);table.verticalHeader()->setDefaultSectionSize(20);
        table.setAlternatingRowColors(true);
        PresetPlot plot(&model,&table);plot.setObjectName("presetSamplePlot");
        split.addWidget(&plot);split.addWidget(&table);split.setSizes({350,650});
        layout.addWidget(&panel,2);
        QLabel summary;layout.addWidget(&summary);
        auto inspect=[&]{
            auto row=tree.currentItem();
            bool show=row && !row->isHidden() && tracks.contains(row);
            panel.setVisible(show);if(!show)return;
            auto t=tracks.value(row);
            caption.setText(tr("%1  /  %2     Stored samples relative to the playhead in shot time").arg(row->text(5),row->text(0)));
            model.load(t.part,t.keys,t.scene);plot.base=QPixmap();plot.update();
            if(!t.keys.isEmpty())table.selectRow(0);
        };
        connect(table.selectionModel(),&QItemSelectionModel::currentRowChanged,&dialog,[&]{plot.update();});
        connect(&tree,&QTreeWidget::currentItemChanged,&dialog,inspect);
        auto update=[&]{
            auto terms=search.text().simplified().split(' ',Qt::SkipEmptyParts);
            int visible=0,missing=0;QTreeWidgetItem *first=nullptr;
            for(int i=0;i<tree.topLevelItemCount();++i){
                auto row=tree.topLevelItem(i);bool problem=row->data(4,Qt::UserRole).toBool();
                bool show=(!issues.isChecked() || problem) && (scope.currentIndex()==0 || scope.currentData()==row->data(0,Qt::UserRole));
                QString text;for(int j=0;j<6;++j)text+=row->text(j)+" ";
                for(auto term:terms)if(!text.contains(term,Qt::CaseInsensitive))show=false;
                row->setHidden(!show);
                if(show){++visible;if(problem)++missing;if(!first)first=row;}
            }
            if(!tree.currentItem() || tree.currentItem()->isHidden())tree.setCurrentItem(first);
            inspect();
            summary.setText(tr("%1 shown    %2 unavailable    Binding reflects the current shot. Playback also depends on mode and selection.").arg(visible).arg(missing));
        };
        connect(&scope,&QComboBox::currentIndexChanged,&dialog,update);
        connect(&search,&QLineEdit::textChanged,&dialog,update);
        connect(&issues,&QCheckBox::toggled,&dialog,update);
        QDialogButtonBox buttons(QDialogButtonBox::Close);layout.addWidget(&buttons);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        update();dialog.exec();
    }
