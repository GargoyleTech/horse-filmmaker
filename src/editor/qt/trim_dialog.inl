    // filmCount<0 counts the timeline's selected film clips; the Element
    // Viewer passes its own film targets and gets the fixed "(s)" title.
    bool chooseTrimHandles(QString scope,int &handleTicks,bool &removeEffects,int &logTicks,qsizetype filmCount=-1){
        QString title;
        if(scope=="shot"){
            const auto &ids=timeline->clipIds;
            const auto count=filmCount>=0?filmCount:std::count_if(s.clips.cbegin(),s.clips.cend(),[&](const Clip &clip){
                return !clip.lane && ids.contains(clip.id);
            });
            // The Element Viewer path (CQSFMPropertyEditorDelegate::OnShowTrimHandlesDialog,
            // shell_qt/propdelegate_trim_r14.cpp) uses a fixed "(s)" title.
            title=filmCount>=0?tr("Trim Handles in Film Clip(s)"):
                count>1?tr("Trim Handles in Film Clips"):tr("Trim Handles in Film Clip");
        }else if(scope=="track")title=tr("Trim Handles In Track");
        else if(scope=="group")title=tr("Trim Handles In TrackGroup");
        else return false;

        QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        dialog.setObjectName(QStringLiteral("TrimHandlesDialog"));
        dialog.setWindowTitle(title);
        auto *layout=new QGridLayout(&dialog);
        layout->setSizeConstraint(QLayout::SetFixedSize);
        const double maxSeconds=(INT_MAX-1)/10000.;
        auto secondsField=[&](const QString &text,int row,const char *name){
            auto *label=new QLabel(text,&dialog);
            auto *field=new QLineEdit(QStringLiteral("5.000000"),&dialog);
            auto *validator=new QDoubleValidator(0,maxSeconds,6,field);
            auto locale=QLocale::c();
            locale.setNumberOptions(QLocale::RejectGroupSeparator);
            validator->setLocale(locale);
            field->setObjectName(QLatin1String(name));
            field->setValidator(validator);
            label->setBuddy(field);
            layout->addWidget(label,row,0);
            layout->addWidget(field,row,1);
            return field;
        };
        auto *handles=secondsField(tr("Remove clips outside the parent film clip (in seconds):"),0,"leRemoveClipTime");
        auto *effects=new QCheckBox(tr("Remove Trimmed Effects and Particle Systems"),&dialog);
        auto *trimLogs=new QCheckBox(tr("Trim Log Data"),&dialog);
        effects->setObjectName(QStringLiteral("cbRemoveEffects"));
        trimLogs->setObjectName(QStringLiteral("cbTrimLogData"));
        layout->addWidget(effects,1,0,1,1);
        layout->addWidget(trimLogs,2,0,1,1);
        auto *logs=secondsField(tr("Remove log data outside any parent clips (in seconds):"),3,"leTrimLogTime");
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);
        layout->addWidget(buttons,4,0,1,2);

        auto updateValidity=[&]{
            logs->setEnabled(trimLogs->isChecked());
            buttons->button(QDialogButtonBox::Ok)->setEnabled(
                handles->hasAcceptableInput() && (!trimLogs->isChecked() || logs->hasAcceptableInput()));
        };
        connect(handles,&QLineEdit::textChanged,&dialog,updateValidity);
        connect(logs,&QLineEdit::textChanged,&dialog,updateValidity);
        connect(trimLogs,&QCheckBox::toggled,&dialog,updateValidity);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        updateValidity();
        handles->setFocus(Qt::OtherFocusReason);
        handles->selectAll();
        if(dialog.exec()!=QDialog::Accepted ||
           !handles->hasAcceptableInput() || (trimLogs->isChecked() && !logs->hasAcceptableInput()))
            return false;

        handleTicks=int(qRound64(handles->text().toDouble()*10000.));
        removeEffects=effects->isChecked();
        logTicks=trimLogs->isChecked()?int(qRound64(logs->text().toDouble()*10000.)):-1;
        return true;
    }
