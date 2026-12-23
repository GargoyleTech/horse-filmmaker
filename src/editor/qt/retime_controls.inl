    bool chooseTimeScale(const QVector<Clip> &clips,float &scale,int &anchor,bool &duration){
        // Ui_TimeScaleInputDialog::setupUi 0x10b530 and the 0x10bcf0 window
        // flags: a fixed grid with Scale, a framed Scale Center group and
        // Change Duration below it. The x64 field stays blank when mixed.
        QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        dialog.setObjectName("TimeScaleInputDialog");
        dialog.setWindowTitle(tr("Edit Time Scale (%1 clips)").arg(clips.size()));
        QGridLayout layout(&dialog);layout.setSizeConstraint(QLayout::SetFixedSize);
        bool common=true,hasFilm=false;
        for(const auto &c:clips){
            if(c.ref.scale!=clips.front().ref.scale)common=false;
            if(!c.lane)hasFilm=true;
        }
        layout.setObjectName("gridLayout");
        QLabel scaleLabel(tr("Scale:"));scaleLabel.setObjectName("lbScale");scaleLabel.setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        QLineEdit value;value.setObjectName("lineEdit");value.setPlaceholderText(tr("Mixed scales"));
        auto validator=new QDoubleValidator(&value);validator->setLocale(QLocale::c());value.setValidator(validator);
        if(common)value.setText(QString::number(clips.front().ref.scale,'f',6));
        layout.addWidget(&scaleLabel,0,0);layout.addWidget(&value,0,1);
        QLabel centerLabel(tr("Scale Center:"));centerLabel.setObjectName("label_2");centerLabel.setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignTop);
        QFrame pivot;pivot.setObjectName("frame");pivot.setFrameShape(QFrame::StyledPanel);pivot.setFrameShadow(QFrame::Raised);
        QVBoxLayout choices(&pivot);
        QRadioButton start(tr("Start")),end(tr("End")),head(tr("Head"));
        start.setObjectName("rbStart");end.setObjectName("rbEnd");head.setObjectName("rbHead");
        choices.addWidget(&start);choices.addWidget(&end);choices.addWidget(&head);
        start.setChecked(true);
        layout.addWidget(&centerLabel,1,0);layout.addWidget(&pivot,1,1);
        QCheckBox resize(tr("Change Duration"));resize.setObjectName("cbChangeDur");resize.setEnabled(hasFilm);
        layout.addWidget(&resize,2,1);
        // DurationChanged 0x10b450 forces Start and disables the three radios.
        connect(&resize,&QCheckBox::toggled,&dialog,[&](bool on){
            if(on)start.setChecked(true);
            start.setEnabled(!on);end.setEnabled(!on);head.setEnabled(!on);
        });
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);buttons.setObjectName("buttonBox");
        layout.addWidget(&buttons,3,0,1,2);
        auto validate=[&]{
            bool ok=false;scale=value.text().toFloat(&ok);
            buttons.button(QDialogButtonBox::Ok)->setEnabled(ok && qIsFinite(scale) && scale>0);
        };
        connect(&value,&QLineEdit::textChanged,&dialog,validate);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        validate();value.selectAll();value.setFocus();
        if(dialog.exec()!=QDialog::Accepted)return false;
        anchor=start.isChecked()?0:end.isChecked()?1:2;duration=resize.isChecked();
        return scale>0 && qIsFinite(scale);
    }
    bool chooseTimeOffset(const QVector<Clip> &clips,int &offsetTicks){
        QDialog dialog(this);dialog.setWindowTitle(tr("Reset Time Offset"));
        QFormLayout form(&dialog);
        int common=clips.front().state.offset;
        for(const auto &c:clips)if(c.state.offset!=common){common=0;break;}
        // 0x1837c0 asks in frames for Total Frames and Timecode:Frames and
        // in seconds otherwise. The x64 unit picker replaces the fixed label.
        QComboBox units;units.addItems({tr("frames:"),tr("seconds:")});
        const int format=TimeDisplay::globalMode;
        units.setCurrentIndex(format==TimeDisplay::Frames || format==TimeDisplay::Timecode?0:1);
        QDoubleSpinBox value;value.setDecimals(4);value.setRange(-999999,999999);
        value.setValue(common*(units.currentIndex()?1.:s.fps)/10000.);
        connect(&units,&QComboBox::currentIndexChanged,&dialog,[&](int seconds){
            value.setValue(seconds?value.value()/s.fps:value.value()*s.fps);
        });
        form.addRow(&units,&value);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        form.addRow(&buttons);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        value.selectAll();value.setFocus();
        if(dialog.exec()!=QDialog::Accepted)return false;
        const bool seconds=units.currentIndex()==1;
        const float n=float(value.value());
        const double ticks=seconds?std::floor(n*10000.f+.5f):std::floor(n*10000./s.fps+.5);
        if(!(ticks>-INT_MAX && ticks<INT_MAX)){
            QMessageBox::warning(this,dialog.windowTitle(),tr("The offset exceeds the session time limit."));return false;
        }
        offsetTicks=int(ticks);return true;
    }
    void editClipTiming(QStringList ids,QByteArray op){
        using namespace SessionFile;
        if(movie || openRequested || ids.isEmpty() || timeline->clipIds!=ids)return;
        pause();
        QVector<Clip> items;
        for(const auto &id:ids){
            int i=timeline->clipIndexOf(id);
            if(i>=0)items<<s.clips[i];
            else if(auto c=timeline->auxById(id))items<<*c;
            else return;
        }
        float scale=0;int anchor=0,offset=0;bool duration=false;
        QString label;
        if(op=="scale"){
            label=tr("Set Time Scale");
            if(!chooseTimeScale(items,scale,anchor,duration))return;
        }else if(op=="offset"){
            label=tr("Set Time Offset");
            if(!chooseTimeOffset(items,offset))return;
        }else if(op=="bakeOffset")label=tr("Bake Time Offset");
        // 0x183aa0 names the recursive undo step "Bake Time Scale (Recursively)";
        // only the menu action is "Bake Time Scale Recursively".
        else if(op=="bake" || op=="recursive")label=op=="bake"?tr("Bake Time Scale"):tr("Bake Time Scale (Recursively)");
        else return;
        if(movie || openRequested || timeline->clipIds!=ids)return;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        try{
            ClipHistory::Change step;step.label=label;step.from.frame=s.frame;
            step.from.selection=step.to.selection=ids.last();
            step.from.selectedClips=step.to.selectedClips=ids;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before,after;QMap<int,int> copies;
            error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                if(op=="bake" || op=="recursive")after=bakeClipScales(before,items,op=="recursive");
                else if(op=="bakeOffset"){
                    after=before;
                    for(const auto &c:items){
                        if(!c.state.offset || (c.lane && s.tracks.value(c.lane).kind==1))continue;
                        error=bakeSplit(after,c,{});if(!error.isEmpty())break;
                    }
                }else after=retimeClips(before,items,scale,anchor,duration,offset,s.frame);
                if(error.isEmpty())error=finishTrackStructure(step,before,after,copies,s.frame);
            }
        }catch(const std::exception &e){error=utf(e.what());}
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
