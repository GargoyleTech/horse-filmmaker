    // Both dialogs are preset operations in CQMotionEditorController
    // (0x1199d0 / 0x119c40). Retain value inputs only for replay, since the
    // dialog and the native bindings can be gone when the range changes.
    struct SampleFilterInput {
        QString id;
        int width,mask,seed;
        float gain;
    };
    struct SampleFilterRecipe {
        QVector<SampleFilterInput> inputs;
        bool jitter=false;
        int frames=1;
        float amount=1;
        bool render(MotionEdit::Plan &p,const int *bounds,int &budget)const{
            extern bool QtDialogFilterMotion(const QtLog&,const MotionFilter&,bool,int,int,
                                             void*,void (*)(void*,const PoseKey&));
            int absolute[4];
            if(!MotionEdit::absolute(Floating::selection(),absolute))return false;
            p.changed=false;
            for(const auto &input:inputs){
                MotionEdit::Channel c;
                if(!c.bind(input.id,bounds,false) || c.width!=input.width)return false;
                c.capture(p.before);
                if(amount<=0)continue;
                MotionFilter f={};int ignored;
                if(!QtMotionRangeTicks(c.log,absolute,f.edge,0,ignored) || !MotionEdit::separate(f.edge))return false;
                for(int i=0;i<2;++i)f.falloff[i]=motionDefaults.falloff[i];
                // Fallback key extents for a completely empty layer.
                f.frame=c.edge[0];f.interval=c.edge[3];
                f.iterations=frames;f.scale=amount*input.gain;f.seed=input.seed;
                Samples result;
                if(!QtDialogFilterMotion(c.log,f,jitter,c.width,input.mask,&result,
                        [](void *ctx,const PoseKey &k){static_cast<Samples*>(ctx)->append(k);}))return false;
                if(result.size()>budget)return false;
                budget-=int(result.size());
                if(!result.isEmpty() && !c.replace(p.before,p.after,result,p.changed))return false;
            }
            return true;
        }
    };
    struct FilterPreview {
        QPointer<QDialog> dialog;
        QPointer<QDoubleSpinBox> amount;
        QPointer<QSpinBox> frames;
        QPointer<QDialogButtonBox> buttons;
        QPointer<QLabel> notice;
        bool valid=false;
        SampleFilterRecipe recipe;
        MotionEdit::Plan plan;
    } sampleFilter;
    void filterSamplesDialog(bool jitter){
        if(movie || openRequested || timeline->mode!=1 || sampleFilter.dialog)return;
        int bounds[6];
        if(!timeline->motionSelection(bounds))return;
        pause();
        auto &ui=sampleFilter;
        ui=FilterPreview();
        ui.plan.shot=s.shotId;
        ui.recipe.jitter=jitter;
        const unsigned seed=unsigned(nextGesture())*2654435761u;
        for(const auto &id:motionTargets()){
            MotionEdit::Channel c;
            if(!c.bind(id,bounds,false) || (!jitter && c.keys.size()<2))continue;
            int mask=7;
            if(c.width>1){
                int parts=selectedParts.value(motions[id].target)&c.componentBits();
                mask=(parts>>(c.width==4?4:1))&7;
                if(!mask)continue;
            }else{
                c.gain=FaceBlend::sideGain(*curveFor(id),balance->value());
                if(c.gain<=0)continue;
            }
            ui.recipe.inputs.append(SampleFilterInput{id,c.width,mask,int((qHash(id)^seed)&0x7fffffffu),c.gain});
        }
        if(ui.recipe.inputs.isEmpty()){
            statusBar()->showMessage(tr("Select editable animation samples in the Motion Editor."),6000);return;
        }
        auto dialog=new QDialog(this);ui.dialog=dialog;
        dialog->setWindowTitle(jitter?tr("Jitter Samples"):tr("Smooth Samples"));
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        auto form=new QFormLayout(dialog);
        // CQtMultiInputDialog (0xfe490) fixes the dialog at its layout size.
        form->setSizeConstraint(QLayout::SetFixedSize);
        auto amount=new QDoubleSpinBox;ui.amount=amount;
        amount->setRange(0.,1.);amount->setSingleStep(.1);amount->setValue(1.);
        form->addRow(tr("Amount:"),amount);
        auto frames=new QSpinBox;ui.frames=frames;
        frames->setRange(1,99);frames->setValue(jitter?1:4);
        form->addRow(jitter?tr("Sampling (Frames):"):tr("Radius (Frames):"),frames);
        ui.notice=new QLabel;ui.notice->setWordWrap(true);form->addRow(ui.notice.data());
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);ui.buttons=buttons;
        form->addRow(buttons);
        connect(buttons,SIGNAL(accepted()),dialog,SLOT(accept()));
        connect(buttons,SIGNAL(rejected()),dialog,SLOT(reject()));
        connect(amount,SIGNAL(valueChanged(double)),this,SLOT(previewSampleFilter()));
        connect(frames,SIGNAL(valueChanged(int)),this,SLOT(previewSampleFilter()));
        connect(dialog,SIGNAL(finished(int)),this,SLOT(finishSampleFilter(int)));
        previewFilterSamples();
        dialog->setModal(true);dialog->show();
    }
    void previewFilterSamples(){
        auto &ui=sampleFilter;if(!ui.dialog)return;
        auto &p=ui.plan;
        // Restore the native data before each evaluation. Nothing enters
        // the floating layer or the undo stack while the dialog is open.
        p.restore();p.after=MotionEdit::Snapshot();
        ui.recipe.amount=float(ui.amount->value());ui.recipe.frames=ui.frames->value();
        int bounds[6],budget=2500000;
        ui.valid=p.shot==s.shotId && timeline->motionSelection(bounds) && ui.recipe.render(p,bounds,budget);
        ui.buttons->button(QDialogButtonBox::Ok)->setEnabled(ui.valid);
        ui.notice->setText(ui.valid?QString():tr("Cannot apply this filter to all selected channels."));
        ui.notice->setVisible(!ui.valid);
        if(ui.valid)p.preview();
        timeline->update();selectControl();
    }
    void endFilterSamples(int result){
        auto &ui=sampleFilter;if(!ui.dialog)return;
        auto &p=ui.plan;
        p.restore();
        if(result==QDialog::Accepted && ui.valid && p.changed && p.shot==s.shotId){
            const auto recipe=ui.recipe;
            const auto title=recipe.jitter?tr("Jitter Samples"):tr("Smooth Samples");
            QStringList ids;
            for(const auto &input:recipe.inputs)ids<<input.id;
            auto replay=[recipe](const int *bounds,int &budget){
                MotionEdit::Plan edit;
                if(!recipe.render(edit,bounds,budget))return false;
                if(edit.changed)edit.after.publish();
                return true;
            };
            if(!floatingPush(history,0,title,ids,replay))p.push(history,title);
        }
        ui=FilterPreview();timeline->update();selectControl();
    }

