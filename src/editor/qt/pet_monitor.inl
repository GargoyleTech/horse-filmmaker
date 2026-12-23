        // The host publishes into this viewport only while the tool is open.
        // The film and PCF have separate playheads, cameras and frame buffers.
        Viewport *monitor;
        QSlider *filmTime;
        QLabel *filmPosition;
        QToolButton *filmPlay;
        void filmTransport(){
            QSignalBlocker guard(filmTime);
            filmTime->setRange(0,qMax(0,s.count-1));
            if(!filmTime->isSliderDown())filmTime->setValue(s.frame);
            filmPosition->setText(QString::number(s.frame));
            filmPosition->setToolTip(s.shot+"   "+QString::number(s.fps,'f',2)+" fps");
            if(filmPlay->isChecked()!=editor->running){
                filmPlay->setChecked(editor->running);
                filmPlay->setIcon(icon(editor->running?"cp_pause":"cp_play"));
            }
        }
        void filmPanel(QVBoxLayout *mini){
            monitor=new Viewport;
            monitor->monitorOnly=true;monitor->setAcceptDrops(false);
            monitor->setImage(editor->viewport->frame,editor->viewport->framing);
            monitor->useWork=editor->viewport->useWork;
            monitor->lightId=editor->viewport->lightId;
            monitor->refresh();
            mini->addWidget(monitor,1);
            auto bar=new QHBoxLayout;bar->setSpacing(3);mini->addLayout(bar);
            auto transport=[&](QStyle::StandardPixmap image,QString tip,auto fn){
                auto button=new QToolButton;
                button->setIcon(style()->standardIcon(image));button->setToolTip(tip);
                button->setAutoRaise(true);button->setFixedSize(28,26);
                connect(button,&QToolButton::clicked,this,fn);bar->addWidget(button);
                return button;
            };
            transport(QStyle::SP_MediaSkipBackward,tr("Previous film frame"),[this]{editor->back();filmTransport();});
            filmPlay=transport(QStyle::SP_MediaPlay,tr("Play or pause the film"),[this]{editor->toggle();filmTransport();});
            filmPlay->setCheckable(true);filmPlay->setIcon(icon("cp_play"));
            connect(filmPlay,&QToolButton::toggled,this,[this](bool on){filmPlay->setIcon(icon(on?"cp_pause":"cp_play"));});
            transport(QStyle::SP_MediaSkipForward,tr("Next film frame"),[this]{editor->forward();filmTransport();});
            filmTime=new QSlider(Qt::Horizontal);filmTime->setToolTip(tr("Film playhead"));bar->addWidget(filmTime,1);
            filmPosition=new QLabel;filmPosition->setAlignment(Qt::AlignCenter);filmPosition->setMinimumWidth(48);
            bar->addWidget(filmPosition);bar->addWidget(monitor->camera);
            connect(filmTime,&QSlider::sliderPressed,this,[this]{editor->pause();});
            connect(filmTime,&QSlider::valueChanged,this,[this](int value){editor->seek(value);filmTransport();});
            filmTransport();
        }
