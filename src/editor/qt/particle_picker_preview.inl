        PetPreview *preview=nullptr;
        QLabel *sourceNote=nullptr;
        QPushButton *play=nullptr;
        QWidget *panel=nullptr;
        QSlider *scrub=nullptr;
        QTimer clock;
        QPointer<QDoubleSpinBox> rate;
        QPointer<QSpinBox> randomSeed;
        ParticleTimeFields *timing=nullptr;
        void pausePreview(){clock.stop();play->setText(tr("Play"));}
        void resetPreview(){
            pausePreview();preview->resetEffect();selectedDefinition={};
            QSignalBlocker guard(scrub);scrub->setMaximum(5000);scrub->setValue(500);
        }
        void sample(){
            if(!panel->isVisible())return;
            NewParticle n;
            if(preview->effect.bytes.isEmpty() && (!read(n) || !prepare(n.type))){pausePreview();return;}
            double factor=rate?rate->value():1.;
            preview->seed=randomSeed?randomSeed->value():1;
            preview->stopAt=-1;
            int limit=5000;
            if(timing){
                timing->readTimes();
                double duration=(timing->lastVisible-timing->first)/timing->fps;
                double emission=(timing->lastEmission-timing->first)/timing->fps;
                if(emission<0 || emission>duration){
                    message.setText(tr("Check the emission duration and lifetime."));pausePreview();return;
                }
                limit=qRound(qBound(0.,duration,5.)*1000.);
                if(emission*factor<=5.)preview->stopAt=qRound(emission*factor*1000.);
            }
            if(factor>1)limit=qMin(limit,int(5000/factor));
            {QSignalBlocker guard(scrub);scrub->setMaximum(limit);}
            message.clear();
            preview->sample(qRound(scrub->value()*factor));
            if(preview->count<0 || !limit || !factor)pausePreview();
        }
        void buildPreview(){
            auto outer=new QHBoxLayout(this);
            outer->addLayout(&form,1);
            panel=new QWidget;auto box=new QVBoxLayout(panel);
            box->setContentsMargins(0,0,0,0);
            auto title=new QLabel(tr("Effect Preview"));box->addWidget(title);
            preview=new PetPreview(panel);preview->setMinimumSize(320,230);box->addWidget(preview,1);
            auto row=new QHBoxLayout;box->addLayout(row);
            play=new QPushButton(tr("Play"));play->setAutoDefault(false);row->addWidget(play);
            scrub=new QSlider(Qt::Horizontal);scrub->setRange(0,5000);scrub->setValue(500);row->addWidget(scrub,1);
            auto grid=new QCheckBox(tr("Grid"));row->addWidget(grid);
            auto note=new QLabel(tr("First five seconds at the origin. Drag to orbit and scroll to zoom."));
            note->setWordWrap(true);box->addWidget(note);
            outer->addWidget(panel,1);panel->hide();
            connect(grid,&QCheckBox::toggled,this,[this](bool on){preview->flags=on?1:0;preview->refresh();});
            connect(play,&QPushButton::clicked,this,[this]{
                if(clock.isActive()){pausePreview();return;}
                clock.start(50);play->setText(tr("Pause"));sample();
            });
            connect(&clock,&QTimer::timeout,this,[this]{
                if(!isVisible()){pausePreview();return;}
                scrub->setValue(scrub->value()>=scrub->maximum()?0:scrub->value()+50);
            });
            connect(scrub,&QSlider::valueChanged,this,[this]{sample();});
            connect(this,&QDialog::finished,this,[this]{pausePreview();});
            sourceNote=new QLabel;sourceNote->setWordWrap(true);
        }
        void previewOptions(){
            if(timing && path.isEmpty())sourceNote->setText(tr("Uses the mounted effect by name."));
            auto reveal=new QCheckBox(tr("Show Preview"));
            form.addRow(reveal,sourceNote);
            connect(reveal,&QCheckBox::toggled,this,[this](bool on){
                panel->setVisible(on);
                if(!on)pausePreview();
                else if(system.currentIndex()>=0)sample();
                adjustSize();
            });
            connect(&system,&QComboBox::activated,this,[this]{sample();});
            if(randomSeed)connect(randomSeed.data(),&QSpinBox::valueChanged,this,[this]{sample();});
            if(rate)connect(rate.data(),&QDoubleSpinBox::valueChanged,this,[this]{sample();});
            if(timing)for(auto box:{&timing->start,&timing->stop,&timing->end})
                connect(box,&QDoubleSpinBox::editingFinished,this,[this]{sample();});
        }
