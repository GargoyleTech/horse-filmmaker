// CQEditParticleSystemTimesDialog::GetTimes_eb6e0 uses seconds relative
// to the start for both durations. Share the conversion with creation
// (PickAndCreateParticleSystem_1d57d0) and retain absolute frame entry.
struct ParticleTimeFields {
    QComboBox units;
    QLabel startLabel,stopLabel,endLabel;
    QDoubleSpinBox start,stop,end;
    const double fps;
    double first,lastEmission,lastVisible;
    double shownStart=0,shownStop=0,shownEnd=0;
    bool seconds=true;
    // The picker says "Particle System Lifetime:" (dialogs_qt/particlepicker.cpp);
    // the edit-times dialog says "Lifetime:" (GetTimes_eb6e0).
    QString lifetimeName=tr("Lifetime");
    static QString tr(const char *text){return QCoreApplication::translate("Editor",text);}
    ParticleTimeFields(QFormLayout &form,double rate,double a,double b,double c)
        :fps(rate),first(a),lastEmission(b),lastVisible(c){
        units.addItems({tr("Seconds and durations"),tr("Absolute frames")});
        form.addRow(tr("Time format"),&units);
        form.addRow(&startLabel,&start);form.addRow(&stopLabel,&stop);form.addRow(&endLabel,&end);
        displayTimes();
        QObject::connect(&units,&QComboBox::currentIndexChanged,&units,[this](int){readTimes();displayTimes();});
    }
    void readTimes(){
        // Ignore display rounding when switching units or just editing scale.
        const double delta=seconds && start.value()!=shownStart?start.value()*fps-first:0.;
        if(start.value()!=shownStart)first=seconds?start.value()*fps:start.value();
        if(stop.value()!=shownStop)lastEmission=seconds?first+stop.value()*fps:stop.value();
        else lastEmission+=delta;
        if(end.value()!=shownEnd)lastVisible=seconds?first+end.value()*fps:end.value();
        else lastVisible+=delta;
        shownStart=start.value();shownStop=stop.value();shownEnd=end.value();
    }
    void displayTimes(){
        seconds=units.currentIndex()==0;
        startLabel.setText(seconds?tr("Start Time"):tr("Start"));
        stopLabel.setText(seconds?tr("Emission Duration"):tr("Emission end"));
        endLabel.setText(seconds?lifetimeName:tr("Lifetime end"));
        for(auto box:{&start,&stop,&end}){
            box->setDecimals(seconds?6:4);
            box->setSingleStep(seconds?.1:1.);
            box->setSuffix(seconds?tr(" s"):tr(" frames"));
            // Allow an invalid intermediate value so switching units
            // never silently clamps a time the user still needs to fix.
            box->setRange(-1.e12,1.e12);
        }
        start.setValue(seconds?first/fps:first);
        stop.setValue(seconds?(lastEmission-first)/fps:lastEmission);
        end.setValue(seconds?(lastVisible-first)/fps:lastVisible);
        shownStart=start.value();shownStop=stop.value();shownEnd=end.value();
    }
};
