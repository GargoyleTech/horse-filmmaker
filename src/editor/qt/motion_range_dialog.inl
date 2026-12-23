    // Keep the draft in absolute movie ticks. Changing units or attaching
    // the selection must never quantize any unedited edge to a frame.
    void editTimeSelection(){
        if(!(s.fps>0) || !qIsFinite(s.fps) || first>last || shotTicks.first>shotTicks.second)return;
        emit editing();
        const auto original=motionDefaults.selection;
        const qint64 head=motionTick(s.frame),begin=shotTicks.first,end=shotTicks.second;
        qint64 times[4];
        for(int i=0;i<4;++i)times[i]=motionInfinite(original.ticks[i])?(i<2?begin:end):
            original.ticks[i]+(original.relative?head:0);

        QDialog dlg(this);dlg.setWindowTitle(tr("Edit Time Selection"));
        QVBoxLayout layout(&dlg);
        QHBoxLayout tools;
        tools.addWidget(new QLabel(tr("Show times in")));
        QComboBox units;units.setObjectName("selectionUnits");
        units.addItems({tr("Movie frames"),tr("Frames from shot start"),tr("Frames from playhead"),tr("Movie seconds"),tr("Movie ticks")});
        tools.addWidget(&units);tools.addStretch();
        QCheckBox attached(tr("Attach to playhead"));attached.setObjectName("attachSelection");
        attached.setChecked(original.relative);tools.addWidget(&attached);
        layout.addLayout(&tools);
#include "motion_range_plot.inl"
        preview.setObjectName("selectionPlot");preview.setMouseTracking(true);preview.setFocusPolicy(Qt::ClickFocus);
        preview.setMinimumSize(480,104);preview.head=head;preview.cutIn=begin;preview.cutOut=end;
        preview.setToolTip(tr("Drag a handle to adjust timing. Shift moves its ramp, Ctrl moves the selection. Esc cancels a drag. The dashed line shows the original selection and gold marks the playhead."));
        preview.setToolTip(preview.toolTip()+tr("\nWheel zooms at the pointer. Middle drag pans. F fits the selection. Click a handle and use Left or Right to move it one tick."));
        layout.addWidget(&preview);
        QHBoxLayout zoom;
        QLabel readout;readout.setObjectName("selectionWeight");readout.setMinimumWidth(156);
        preview.status=[&](QString text){readout.setText(text.isEmpty()?tr("Wheel to zoom"):text);};
        preview.status({});
        QPushButton *focusPart[3]={};
        for(int i=-1;i<3;++i){
            auto button=new QPushButton(i<0?tr("Fit all"):i==0?tr("Ramp in"):i==1?tr("Hold"):tr("Ramp out"));
            button->setAutoDefault(false);button->setObjectName(QString("selectionZoom%1").arg(i));
            if(i>=0)focusPart[i]=button;
            connect(button,&QPushButton::clicked,&dlg,[&,i]{preview.framePart(i);preview.setFocus();});
            zoom.addWidget(button);
        }
        zoom.addStretch();zoom.addWidget(&readout);layout.addLayout(&zoom);
        QGridLayout grid;
        QDoubleSpinBox *field[4];QCheckBox *extend[2];QComboBox *shape[2];QPushButton *here[4];
        for(int side=0;side<2;++side){
            int col=side*4;
            if(side)grid.setColumnMinimumWidth(3,12);
            auto open=extend[side]=new QCheckBox(side?tr("Extend to end"):tr("Extend to beginning"));
            open->setChecked(motionInfinite(original.ticks[side*2]));
            grid.addWidget(open,0,col,1,3);
            for(int j=0;j<2;++j){
                int i=side*2+(side?1-j:j);
                auto n=field[i]=new QDoubleSpinBox;
                n->setObjectName(MotionRange::field(i));n->setKeyboardTracking(false);
                n->setRange(-1e12,1e12);n->setMinimumWidth(119);
                auto label=new QLabel(j?tr("Hold"):tr("Falloff"));label->setBuddy(n);
                n->setAccessibleName((side?tr("Right "):tr("Left "))+label->text());
                grid.addWidget(label,j+1,col);grid.addWidget(n,j+1,col+1);
                here[i]=new QPushButton(tr("Head"));here[i]->setAutoDefault(false);
                here[i]->setToolTip(tr("Place this edge at the playhead"));
                grid.addWidget(here[i],j+1,col+2);
            }
            auto box=shape[side]=new QComboBox;
            box->setObjectName(side?"rightInterpolation":"leftInterpolation");
            for(int type:{6,2,3,4,15,0,1,11,12,13,5,10,7,8,9,14})box->addItem(motionFalloffName(type),type);
            box->setCurrentIndex(box->findData(motionDefaults.falloff[side]));
            grid.addWidget(new QLabel(tr("Curve")),3,col);grid.addWidget(box,3,col+1,1,2);
        }
        layout.addLayout(&grid);
        QLabel summary;summary.setWordWrap(true);layout.addWidget(&summary);
        QLabel warning;warning.setObjectName("selectionCutWarning");
        warning.setStyleSheet("color:#ffbf73");layout.addWidget(&warning);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel|QDialogButtonBox::Reset);
        auto shot=buttons.addButton(tr("Current Shot"),QDialogButtonBox::ActionRole);
        shot->setToolTip(tr("Select every tick of this shot, up to the last tick before the cut."));
        auto trim=buttons.addButton(tr("Trim to Shot"),QDialogButtonBox::ActionRole);
        trim->setObjectName("trimSelectionToShot");
        trim->setToolTip(tr("Keep the part of this selection inside the current shot. Open ends become finite."));
        layout.addWidget(&buttons);
        auto origin=[&]()->qint64{return units.currentIndex()==1?begin:units.currentIndex()==2?head:0;};
        auto factor=[&]{return units.currentIndex()==4?1.:units.currentIndex()==3?.0001:s.fps/10000.;};
        MotionRange draft=original;
        auto refresh=[&]{
            draft.relative=attached.isChecked();
            bool valid=true;
            for(int i=0;i<4;++i){
                int side=i/2;bool open=extend[side]->isChecked();
                preview.infinite[side]=open;preview.type[side]=shape[side]->currentData().toInt();
                shape[side]->setEnabled(!open);field[i]->setEnabled(!open);here[i]->setEnabled(!open);
                qint64 t=times[i]-(draft.relative?head:0);
                if(open)draft.ticks[i]=side?INT_MAX:-INT_MAX;
                else if(t<=-INT_MAX || t>=INT_MAX)valid=false;
                else draft.ticks[i]=int(t);
                preview.edge[i]=times[i];
            }
            valid=valid && draft.valid();
            if(preview.infinite[0])preview.edge[0]=preview.edge[1]=qMin(begin,preview.infinite[1]?end:times[2]);
            if(preview.infinite[1])preview.edge[2]=preview.edge[3]=qMax(end,preview.edge[1]);
            preview.baseTick=draft.relative?head:0;preview.valid=valid;preview.fit();preview.update();
            for(int i=0;i<3;++i)focusPart[i]->setEnabled(valid && !preview.infinite[i/2] && !preview.infinite[(i+1)/2]);
            preview.describe();
            buttons.button(QDialogButtonBox::Ok)->setEnabled(valid);
            const bool before=!preview.infinite[1] && times[3]<begin;
            const bool after=!preview.infinite[0] && times[0]>end;
            const bool outside=before || after;
            const bool crosses=(!preview.infinite[0] && times[0]<begin) || (!preview.infinite[1] && times[3]>end);
            trim->setEnabled(valid && !outside && (crosses || preview.infinite[0] || preview.infinite[1]));
            warning.setVisible(valid && (outside || crosses));
            warning.setText(outside?tr("Selection outside this shot. Motion edits here will have no effect."):
                tr("The shaded portion is outside this shot."));
            if(!valid)summary.setText(tr("Keep the edges in time order and within the DMX time range."));
            else if(preview.infinite[0] || preview.infinite[1])summary.setText(tr("Open ends extend beyond the shot. The preview shows the shot boundary."));
            else summary.setText(tr("Ramp in %1 s     Hold %2 s     Ramp out %3 s     Total %4 s")
                .arg((times[1]-times[0])/10000.,0,'f',4).arg((times[2]-times[1])/10000.,0,'f',4)
                .arg((times[3]-times[2])/10000.,0,'f',4).arg((times[3]-times[0])/10000.,0,'f',4));
        };
        auto display=[&]{
            for(int i=0;i<4;++i){
                QSignalBlocker block(field[i]);
                field[i]->setDecimals(units.currentIndex()==4?0:units.currentIndex()==3?4:6);
                field[i]->setSingleStep(units.currentIndex()==3?.1:1.);
                field[i]->setValue((times[i]-origin())*factor());
            }
            refresh();
        };
        preview.change=[&](int a,int b,const qint64 *start,qint64 delta){
            for(int i=a;i<=b;++i)times[i]=start[i]+delta;
            display();
        };
        for(int i=0;i<4;++i){
            connect(field[i],&QDoubleSpinBox::valueChanged,&dlg,[&,i](double value){
                times[i]=origin()+qRound64(value/factor());refresh();
            });
            connect(here[i],&QPushButton::clicked,&dlg,[&,i]{times[i]=head;display();});
        }
        for(auto box:shape)connect(box,&QComboBox::currentIndexChanged,&dlg,refresh);
        for(auto open:extend)connect(open,&QCheckBox::toggled,&dlg,refresh);
        connect(&units,&QComboBox::currentIndexChanged,&dlg,display);
        connect(&attached,&QCheckBox::toggled,&dlg,refresh);
        connect(trim,&QPushButton::clicked,&dlg,[&]{
            for(int i=0;i<4;++i)times[i]=qBound(begin,preview.edge[i],end);
            preview.manual=false;
            for(auto open:extend)open->setChecked(false);
            display();
        });
        connect(shot,&QPushButton::clicked,&dlg,[&]{
            preview.manual=false;for(auto open:extend)open->setChecked(false);
            times[0]=times[1]=begin;times[2]=times[3]=end;display();
        });
        connect(buttons.button(QDialogButtonBox::Reset),&QPushButton::clicked,&dlg,[&]{
            preview.manual=false;
            for(int i=0;i<4;++i)times[i]=motionInfinite(original.ticks[i])?(i<2?begin:end):
                original.ticks[i]+(original.relative?head:0);
            for(int i=0;i<2;++i){
                extend[i]->setChecked(motionInfinite(original.ticks[i*2]));
                shape[i]->setCurrentIndex(shape[i]->findData(motionDefaults.falloff[i]));
            }
            attached.setChecked(original.relative);display();
        });
        connect(&buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
        display();
        if(dlg.exec()==QDialog::Accepted && preview.valid)
            commitTimeSelection(draft,tr("Edit Time Selection"),-1,false,0,preview.type[0],preview.type[1]);
    }
