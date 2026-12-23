    // CQSFMPropertyEditorDelegate::ShowLogGenerationDialog, 0x101403a0.
    void addRotationGenerator(QMenu &menu,QTreeWidgetItem *item){
        if(!item || !s.film)return;
        auto id=QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1());
        FieldData info={};
        if(id.size()!=16 || !QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) ||
           !info.owner || strcmp(info.owner,"DmeQuaternionLogLayer"))return;
        menu.addAction(tr("Generate Log..."),this,[this,id]{
            pause();
            auto film=s.film;auto shot=s.shotId;
            // Retail flags and fixed size; units and the hint row are x64 additions.
            QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
            dialog.setWindowTitle(tr("Log Generation"));
            QGridLayout layout(&dialog);
            layout.setSizeConstraint(QLayout::SetFixedSize);
            QLineEdit axis("0 0 1"),times[4],rates[4];
            axis.setToolTip(tr("Local X, Y and Z axis components, separated by spaces"));
            layout.addWidget(new QLabel(tr("Rotation Axis:")),0,0);layout.addWidget(&axis,0,1,1,2);
            layout.addWidget(new QLabel(tr("Time (seconds):")),1,0);
            layout.addWidget(new QLabel(tr("Rotation Speed (rev/s):")),2,0);
            QLabel hint;hint.setWordWrap(true);hint.setMinimumHeight(42);
            layout.addWidget(&hint,3,0,1,5);
            QDialogButtonBox buttons(QDialogButtonBox::Cancel);
            auto generate=buttons.addButton(tr("Generate"),QDialogButtonBox::AcceptRole);
            layout.addWidget(&buttons,4,0,1,5);
            QtRotationPlan plan{};
            auto validate=[&]{
                generate->setEnabled(false);
                auto fields=axis.text().simplified().split(' ');
                auto number=[](const QString &text,float &value){
                    bool ok=false;value=text.toFloat(&ok);return ok && qIsFinite(value);
                };
                hint.setText(tr("Enter a nonzero rotation axis as three numbers."));
                if(fields.size()!=3)return;
                for(int i=0;i<3;++i)if(!number(fields[i],plan.axis[i]))return;
                if(QVector3D(plan.axis[0],plan.axis[1],plan.axis[2]).lengthSquared()<1.e-16f)return;
                hint.setText(tr("Enter four increasing or equal times spanning a nonzero interval and four speeds."));
                for(int i=0;i<4;++i)
                    if(!number(times[i].text(),plan.seconds[i]) || !number(rates[i].text(),plan.speed[i]) ||
                       (i && plan.seconds[i]<plan.seconds[i-1]))return;
                if(plan.seconds[0]>=plan.seconds[3])return;
                int n=QtRotationSamples(plan);
                if(n<2){hint.setText(tr("Adjust the duration or speeds to fit between 2 and 2,500,000 samples."));return;}
                hint.setText(tr("%1 samples. Replaces keys from the first time onward, including keys past the end. All channels sharing this layer will change.").arg(n));
                generate->setEnabled(true);
            };
            for(int i=0;i<4;++i)for(auto field:{&times[i],&rates[i]}){
                field->setText("0");field->setFixedWidth(87);
                bool time=field==&times[i];
                field->setAccessibleName((time?tr("Time %1"):tr("Rotation speed %1")).arg(i+1));
                layout.addWidget(field,time?1:2,i+1);
                connect(field,&QLineEdit::textChanged,&dialog,validate);
            }
            for(int i=1;i<4;++i)QWidget::setTabOrder(&times[i-1],&times[i]);
            QWidget::setTabOrder(&times[3],&rates[0]);
            for(int i=1;i<4;++i)QWidget::setTabOrder(&rates[i-1],&rates[i]);
            connect(&axis,&QLineEdit::textChanged,&dialog,validate);
            connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
            connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            validate();
            if(dialog.exec()!=QDialog::Accepted || !generate->isEnabled() || s.film!=film || s.shotId!=shot)return;
            auto issue=filterElementLogs({id},&plan);
            if(!issue.isEmpty())QMessageBox::information(this,tr("Generate Log"),issue);
        });
    }
