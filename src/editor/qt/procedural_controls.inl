    Procedural::Gesture motionGesture;
    QVector<Procedural::Copy> motionCopy;
    QScrollArea *motionPanel=nullptr;
    QCheckBox *positions,*rotations,*scalars;
    QVector<CQSlider*> proceduralBars;
    QWidget *motionOptions=nullptr;
    CQPresetSlider *defaultPose=nullptr;
    void initProcedural(){
        motionPanel=new QScrollArea;stylePresetPage(motionPanel);
        auto container=new QWidget;motionPanel->setWidget(container);
        auto stack=new QVBoxLayout(container);stack->setSpacing(2);stack->setContentsMargins(0,0,0,0);
        defaultPose=new CQPresetSlider("0",tr("Default"));
        presetSeparator(stack);stack->addWidget(defaultPose);
        connect(defaultPose,SIGNAL(sliderPressed()),this,SLOT(beginPreset()));
        connect(defaultPose,SIGNAL(valueChanged(int)),this,SLOT(blendPreset(int)));
        connect(defaultPose,SIGNAL(sliderReleased()),this,SLOT(endPreset()));
        motionOptions=new QWidget;
        auto row=new QGridLayout(motionOptions);row->setContentsMargins(0,0,0,0);row->setSpacing(2);
        positions=new QCheckBox(tr("Pos"));rotations=new QCheckBox(tr("Rot"));scalars=new QCheckBox(tr("Values"));
        int n=0;
        for(auto part:{positions,rotations,scalars}){
            part->setChecked(true);row->addWidget(part,n/2,n%2);++n;connect(part,SIGNAL(clicked()),this,SLOT(faceTabChanged()));
        }
        auto copy=new QToolButton;copy->setText(tr("Copy"));row->addWidget(copy,1,1);
        copy->setToolTip(tr("Copy selected motion. Drag Paste to align the left falloff with another selection."));
        connect(copy,SIGNAL(clicked()),this,SLOT(copyMotion()));
        for(int i=Procedural::Default;i<=Procedural::Round;++i){
            auto bar=new CQPresetSlider(QString::number(i),tr(Procedural::names[i]));
            bar->setToolTip(tr(Procedural::help[i]));
            connect(bar,SIGNAL(sliderPressed()),this,SLOT(beginProcedure()));
            // Retail keeps procedural sliders enabled and ignores a press
            // that has nothing to edit (no fill, no undo step).
            connect(bar,&QAbstractSlider::sliderPressed,this,[this,bar]{
                if(motionGesture.id && !procedureInputs.isEmpty())return;
                bar->finishDrag();
                if(timeline->mode!=1)statusBar()->showMessage(tr("Procedural presets apply in the Motion Editor."),5000);
            });
            connect(bar,SIGNAL(valueChanged(int)),this,SLOT(blendProcedure(int)));
            connect(bar,SIGNAL(sliderReleased()),this,SLOT(endProcedure()));
            if(i>Procedural::Default){
                bool gap=i==Procedural::Playhead || i==Procedural::Paste || i==Procedural::Jitter || i==Procedural::Stagger || i==Procedural::Ramp;
                presetSeparator(stack,gap);
            }
            stack->addWidget(bar);proceduralBars.append(bar);
        }
        presetSeparator(stack);stack->addStretch();stack->addWidget(motionOptions);
        faceGroup->addTab(motionPanel,tr("Procedural"));
        faceGroup->setTabToolTip(0,tr("Use the Motion Editor (F3) to blend procedural presets."));
        connect(faceGroup,SIGNAL(currentChanged(int)),this,SLOT(presetCategory()));
    }
    // The control bank resolves nested and overlapping selections, stereo
    // controls and component rows. Do not expand them back to whole DAGs.
    QStringList motionTargets()const{
        QSet<QString> ids;
        if(scalars->isChecked())ids=selectedScalars;
        for(auto it=selectedParts.constBegin();it!=selectedParts.constEnd();++it){
            auto t=transforms.constFind(it.key());
            if(t==transforms.constEnd() || t->shot!=s.shotId)continue;
            for(int i=0;i<2;++i){
                if(!(it.value()&(i?0x70:0x0e)) || !(i?rotations:positions)->isChecked())continue;
                auto m=t->part(i);if(m && m->animated)ids.insert(m->id);
            }
        }
        auto list=ids.values();std::sort(list.begin(),list.end());return list;
    }
    void syncProcedural(){
        bool available=timeline->mode==1;
        bool rest=!available && std::any_of(faceOwners.cbegin(),faceOwners.cend(),[&](int id){return !shotPresets.sceneIds.contains(id);});
        defaultPose->setVisible(rest);
        defaultPose->setEnabled(rest && (timeline->mode==2 || !presetScalars.isEmpty()));
        proceduralBars.first()->setVisible(!rest);
        motionOptions->setVisible(available);
        auto ids=available?motionTargets():QStringList();
        if(available)timeline->setMotionRows(ids,selectedParts);
        bool floats=false;
        for(auto id:ids)if(curves.contains(id)){floats=true;break;}
        for(auto bar:proceduralBars){
            int op=bar->id.toInt();
            bool ok=!ids.isEmpty();
            if(op>=Procedural::Half && op<=Procedural::One)ok&=floats;
            if(op==Procedural::Paste)ok&=!motionCopy.isEmpty();
            if(op==Procedural::Drop)ok&=Floating::active();
            // Retail never greys these out. Explain an inapplicable slider instead.
            bar->setEnabled(true);
            const QString help=tr(Procedural::help[op]);
            bar->setToolTip(ok?help:help+"\n\n"+tr("Nothing to apply: select animated controls in the Motion Editor."));
        }
    }
    struct ProcedureInput {
        QString id;
        int parts,seed;
        PoseKey neutral;
        float gain;
    };
    QVector<ProcedureInput> procedureInputs;
    int procedureHead=0;
    bool procedureSingle=false;
    void applyProcedure(float amount){
        using namespace Procedural;
        auto &g=motionGesture;
        if(!g.id || g.shot!=s.shotId || procedureInputs.isEmpty())return;
        const int op=g.type,head=procedureHead;
        const auto inputs=procedureInputs;
        const bool single=procedureSingle;
        const auto clipboard=op==Paste?motionCopy:QVector<Copy>();
        const auto drop=op==Drop?Floating::current.base.data:State();
        const auto recipe=motionDefaults;
        QStringList ids;
        for(auto &input:inputs)ids<<input.id;
        auto replay=[inputs,op,amount,single,head,clipboard,drop,recipe](const int *bounds,int &budget){
            if(amount<=0)return true;
            auto cfg=recipe;
            for(int i=0;i<2;++i)cfg.falloff[i]=motionDefaults.falloff[i];
            State out;
            for(const auto &input:inputs){
                Channel c;
                if(!c.bindSelection(input.id,bounds,op==Zero))return false;
                c.parts=input.parts;c.neutral=input.neutral;
                if(!c.prepare(op,input.seed,single,clipboard,drop,cfg,budget,head))return false;
                c.save(out);
                float strength=amount*input.gain;
                bool invalid=false;
                c.render(out,strength,&invalid);
                if(invalid)return false;
            }
            out.publish();return true;
        };
        if(!floatingPush(history,g.id,tr("Apply '%1' Preset").arg(names[op]),ids,replay))
            g.update(history,amount);
    }
    void prepareMotion(int op){
        procedureInputs.clear();procedureHead=s.frame;
        using namespace Procedural;
        pause();motionGesture=Gesture();
        int bounds[6];if(!timeline->motionSelection(bounds))return;
        auto ids=motionTargets();
        auto &g=motionGesture;g.id=nextGesture();g.shot=s.shotId;g.type=op;
        int budget=2500000;
        State drop;
        if(op==Drop && Floating::active())drop=Floating::current.base.data;
        bool singleTarget=ids.size()==1;
        if(ids.size()==2 && motions.contains(ids[0]) && motions.contains(ids[1]))
            singleTarget=motions[ids[0]].target==motions[ids[1]].target;
        QMap<int,AddedModel> defaults;
        for(auto &id:ids){
            Channel c;
            if(!c.bindSelection(id,bounds,op==Zero))continue;
            if(c.width!=1){
                c.parts=selectedParts.value(motions[id].target)&c.componentBits();
                if(!c.parts)continue;
            }
            if(op==None){
                Copy copy;
                if(!c.clipboard(copy,budget)){
                    motionCopy.clear();
                    statusBar()->showMessage(tr("Choose a smaller time range or fewer channels."),6000);
                    return;
                }
                if(!copy.keys.isEmpty()){Transfer::buffer.bookmarks.clear();motionCopy.append(copy);}
                continue;
            }
            if(auto flex=curveFor(id)){
                c.gain=FaceBlend::sideGain(*flex,balance->value());
                if(c.gain<=0)continue;
            }
            if(op==Default && c.width>1){
                auto &t=transforms[motions[id].target];
                controlDefault(t,c.width==4,c.neutral,defaults);
            }
            int seed=int((qHash(id)^unsigned(g.id)*2654435761u)&0x7fffffff);
            if(!c.prepare(op,seed,singleTarget,motionCopy,drop,motionDefaults,budget)){
                if(budget<0){g=Gesture();statusBar()->showMessage(tr("Choose a smaller time range or fewer channels."),6000);return;}
                continue;
            }
            procedureSingle=singleTarget;
            procedureInputs.append(ProcedureInput{c.id,c.parts,seed,c.neutral,c.gain});
            c.save(g.base);g.channels.append(c);
        }
        if(op!=None && g.channels.isEmpty()){
            QString error=tr("Select an editable animated control or group.");
            if(op==Spline)error=tr("Place at least two shot bookmarks inside the time selection.");
            if(op==Hold || op==Release || op==Stagger)error=tr("Separate the outer and inner time handles to create falloff.");
            if(op==Paste)error=tr("Copy matching controls before pasting.");
            if(op==Drop)error=tr("Apply Drop to controls in the floating modification layer.");
            statusBar()->showMessage(error,6000);
        }
    }
