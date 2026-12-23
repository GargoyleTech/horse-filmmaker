        QCheckBox *lockPreview,*renderHelpers,*showPoints;
        void updateHelper(){
            preview->helper.clear();
            auto item=props->currentItem();
            if(renderHelpers->isChecked() && item && item->parent() && !preview->effect.bytes.isEmpty()
                && props->selectedItems().size()==1 && selected()>=0 &&
                ParticleDefs::raw((*working)[selected()].guid)==previewSystem){
                // extract() assigns private GUIDs. Match by group and original
                // position in its reference array, even for repeated functions.
                auto key=item->data(0,Qt::UserRole+1).toString().toUtf8();
                int row=item->data(0,Qt::UserRole+2).toInt();
                if(!key.isEmpty()){
                    auto &bytes=preview->effect.bytes;
                    dmx::Document isolated(dmx::Bytes(bytes.begin(),bytes.end()));
                    auto refs=isolated[0].refs(key.constData());
                    if(row>=0 && row<int(refs.size()) && refs[row]>=0)
                        preview->helper=ParticleDefs::raw(isolated[refs[row]].guid);
                }
            }
            preview->schedule();
        }
        QTabWidget *pages;
        QFormLayout *cpForm;
        QSplitter *previewSplit;
        void controlRows(){
            while(cpForm->rowCount())cpForm->removeRow(0);
            if(!preview->used){
                cpForm->addRow(new QLabel(preview->effect.bytes.isEmpty()?tr("Play to read control points."):tr("No control points.")));
                return;
            }
            for(int i=0;i<64;++i)if((preview->used>>i)&1){
                auto field=new QLineEdit;
                field->setObjectName(QString("PetCP%1").arg(i));
                field->setToolTip((preview->numeric>>i)&1?tr("Numeric value (three components)"):tr("World position (X Y Z)"));
                auto format=[this,i,field]{
                    auto v=preview->xyz+i*3;
                    field->setText(QString("%1 %2 %3").arg(v[0]).arg(v[1]).arg(v[2]));
                    field->setStyleSheet({});
                };
                format();
                connect(field,&QLineEdit::textChanged,this,[this,field,i](QString text){
                    auto values=text.replace(',',' ').simplified().split(' ');
                    bool valid=values.size()==3;
                    float next[3];
                    for(int j=0;valid && j<3;++j){
                        next[j]=values[j].toFloat(&valid);
                        valid=valid && std::isfinite(next[j]) && std::abs(next[j])<=1000000;
                    }
                    field->setStyleSheet(valid?"":"color:#ff937d");
                    if(valid){std::copy_n(next,3,preview->xyz+3*i);preview->schedule();}
                });
                connect(field,&QLineEdit::editingFinished,this,format);
                auto name=tr("CP %1").arg(i);
                if((preview->numeric>>i)&1)cpForm->addRow(name,field);
                else{
                    auto select=new QToolButton;
                    select->setText(name);
                    select->setToolTip(tr("Show and select this point for dragging in the preview, even when points overlap."));
                    connect(select,&QToolButton::clicked,this,[this,i]{
                        showPoints->setChecked(true);preview->choosePoint(i);
                    });
                    cpForm->addRow(select,field);
                }
            }
        }
        void previewPanel(QVBoxLayout *sim){
            previewSplit=new QSplitter;
            sim->addWidget(previewSplit,1);
            pages=new QTabWidget(previewSplit);
            preview=new PetPreview(previewSplit);
            auto render=new QScrollArea;
            render->setFrameShape(QFrame::NoFrame);render->setWidgetResizable(true);
            auto body=new QWidget;render->setWidget(body);
            auto options=new QVBoxLayout(body);options->setContentsMargins(4,4,4,4);
            pages->addTab(render,tr("Render"));
            auto cp=new QScrollArea;cp->setWidgetResizable(true);
            auto cpBody=new QWidget;cp->setWidget(cpBody);
            cpForm=new QFormLayout(cpBody);
            cpForm->setContentsMargins(4,4,4,4);
            pages->addTab(cp,tr("Ctrl Pts"));
            auto mode=new QComboBox;mode->addItems({tr("Particle materials"),tr("Simulation points")});options->addWidget(mode);
            connect(mode,&QComboBox::currentIndexChanged,this,[this](int i){preview->material=!i;preview->refresh();});
            auto flag=[&](QString text,int mask){
                auto box=new QCheckBox(text);options->addWidget(box);
                connect(box,&QCheckBox::toggled,this,[this,mask](bool on){
                    if(on)preview->flags|=mask;else preview->flags&=~mask;
                    preview->schedule();
                });
                return box;
            };
            auto bounds=flag(tr("Render Bounding Box"),2);
            showPoints=flag(tr("Render Control Points"),8);
            showPoints->setToolTip(tr("Drag a cyan point in the preview. Escape cancels. Select a CP on the Ctrl Pts tab to separate overlapping points."));
            preview->setToolTip(preview->toolTip()+tr("\nEnable Render Control Points to drag positions. Escape cancels."));
            preview->pointChanged=[cpBody,this](int i){
                auto field=cpBody->findChild<QLineEdit*>(QString("PetCP%1").arg(i));
                if(!field)return;
                auto v=preview->xyz+3*i;
                QSignalBlocker block(field);
                field->setText(QString("%1 %2 %3").arg(v[0]).arg(v[1]).arg(v[2]));
                field->setStyleSheet({});
            };
            auto cull=flag(tr("Render Culling Bounds"),4);
            renderHelpers=new QCheckBox(tr("Render Helpers"));options->addWidget(renderHelpers);
            renderHelpers->setToolTip(tr("Select a function in Properties to see its native helper, if available."));
            connect(renderHelpers,&QCheckBox::toggled,this,[this]{updateHelper();});
            connect(props,&QTreeWidget::currentItemChanged,this,[this]{updateHelper();});
            connect(props,&QTreeWidget::itemSelectionChanged,this,[this]{updateHelper();});
            auto grid=flag(tr("Render Grid"),1);
            connect(mode,&QComboBox::currentIndexChanged,this,[this,bounds,cull](int i){renderHelpers->setEnabled(!i);bounds->setEnabled(!i);cull->setEnabled(!i);});
            auto bg=new QPushButton(tr("Background Color..."));bg->setAutoDefault(false);options->addWidget(bg);
            // Retail shows a colour swatch beside the Background Color label.
            auto swatch=[bg](QColor color){
                QPixmap chip(14,14);chip.fill(color);
                {QPainter edge(&chip);edge.setPen(Qt::gray);edge.drawRect(0,0,13,13);}
                bg->setIcon(QIcon(chip));
            };
            swatch(preview->background);
            connect(bg,&QPushButton::clicked,this,[this,swatch]{
                const QColor original=preview->background;
                QColorDialog picker(original,this);
                picker.setWindowTitle(tr("Background Color"));
                picker.setOption(QColorDialog::DontUseNativeDialog);
                connect(&picker,&QColorDialog::currentColorChanged,this,[this](QColor color){
                    preview->background=color;preview->schedule();
                });
                preview->background=picker.exec()==QDialog::Accepted?picker.currentColor():original;
                swatch(preview->background);
                preview->refresh();
            });
            auto seed=new QSpinBox;seed->setPrefix(tr("Seed  "));seed->setRange(1,2147483647);options->addWidget(seed);
            connect(seed,&QSpinBox::valueChanged,this,[this](int value){preview->seed=value;preview->schedule();});
            lockPreview=new QCheckBox(tr("Lock Preview System"));options->addWidget(lockPreview);
            connect(lockPreview,&QCheckBox::toggled,this,[this](bool on){
                if(on && selected()<0){QSignalBlocker quiet(lockPreview);lockPreview->setChecked(false);return;}
                refreshPreview(false);
                if(selectionTimer.isActive())startPreview();
            });
            auto end=new QPushButton(tr("Stop Effect"));end->setAutoDefault(false);options->addWidget(end);
            connect(end,&QPushButton::clicked,this,[this]{
                if(preview->effect.bytes.isEmpty())return;
                preview->stopAt=time->value();play->setText(tr("Pause"));clock.start(50);simulate();
            });
            // Restack in the retail render page order
            // (particlesystempreviewpanel_renderpage.res, by ypos); the
            // renderer mode and seed are x64 additions and follow it.
            bounds->setObjectName("RenderBounds");cull->setObjectName("RenderCullBounds");
            bg->setObjectName("BackgroundColor");renderHelpers->setObjectName("RenderHelpers");
            showPoints->setObjectName("RenderControlPoints");grid->setObjectName("RenderGrid");
            lockPreview->setObjectName("LockPreview");end->setObjectName("StopEffect");
            for(QWidget *w:std::initializer_list<QWidget*>{bounds,cull,bg,renderHelpers,showPoints,grid,lockPreview,end,mode,seed}){
                options->removeWidget(w);options->addWidget(w);
            }
            options->addStretch();
            previewSplit->setSizes({188,470});previewSplit->setStretchFactor(1,1);
        }
