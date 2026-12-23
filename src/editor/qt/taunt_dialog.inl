    // Layout, tooltips, More/Less Options toggles, path status column, Custom QC
    // and the Can Compile readout follow CQExportTauntDialog 0xf6340,
    // PresetChanged 0xf4290 and UpdateExportDirectory 0xf35b0.
    bool chooseTaunt(TauntExport &t){
        QDialog dialog(this);dialog.setWindowTitle(tr("Export Taunt Animation"));
        auto layout=new QVBoxLayout(&dialog);auto details=new QGridLayout;layout->addLayout(details);
        details->addWidget(new QLabel(tr("MDL:")),0,0);details->addWidget(new QLabel(t.model),0,1,1,3);
        details->addWidget(new QLabel(tr("Frame Rate:")),1,0);details->addWidget(new QLabel(QString::number(t.fps)),1,1);
        auto frame=[&](int value){auto spin=new QSpinBox(&dialog);spin->setRange(-10000000,10000000);spin->setValue(value);return spin;};
        // Retail shows the last exported frame (CurrentFrame ROUND_UP - 1) and adds one on read.
        auto first=frame(t.first),end=frame(t.end-1);
        details->addWidget(new QLabel(tr("Start Frame:")),2,0);details->addWidget(first,2,1);
        details->addWidget(new QLabel(tr("End Frame:")),2,2);details->addWidget(end,2,3);
        auto options=new QGroupBox(tr("Options"),&dialog);auto opt=new QVBoxLayout(options);layout->addWidget(options);
        auto toggleRow=[&](QCheckBox *check,QGroupBox *group,bool shown){
            auto row=new QHBoxLayout;row->addWidget(check);
            auto more=new QPushButton(&dialog);more->setMinimumWidth(100);more->setAutoDefault(false);more->setDefault(false);
            row->addWidget(more);row->addStretch(1);opt->addLayout(row);opt->addWidget(group);
            auto apply=[more,group](bool show){more->setText(show?QStringLiteral("Less Options <<<"):QStringLiteral("More Options >>>"));group->setVisible(show);};
            apply(shown);
            connect(more,&QPushButton::clicked,&dialog,[group,apply]{apply(group->isHidden());});
        };
        auto qci=new QCheckBox(tr("Generate QCI"));qci->setChecked(settings.value("ExportTaunt/qci",t.qci).toBool());
        qci->setToolTip(tr("Output a basic QCI file for studiomdl to compile the taunt animation.  Normally this should be on, but it will overwrite the QCI.  If the QCI needs to be hand tweaked, generate it once, turn this off and then modify as necessary"));
        auto qciOptions=new QGroupBox(tr("QCI Options"));auto qciGrid=new QGridLayout(qciOptions);
        toggleRow(qci,qciOptions,settings.value("ExportTaunt/qciVisible",true).toBool());
        auto blendIn=frame(settings.value("ExportTaunt/blendIn",t.blendIn).toInt());blendIn->setRange(1,10000000);
        auto blendOut=frame(settings.value("ExportTaunt/blendOut",t.blendOut).toInt());blendOut->setRange(1,10000000);
        auto blendInLabel=new QLabel(tr("Blend In Frames:")),blendOutLabel=new QLabel(tr("Blend Out Frames:"));
        blendInLabel->setToolTip(tr("The number of frames over which the model animation is blended to the taunt animation when the taunt is initiated"));
        blendOutLabel->setToolTip(tr("The number of frames over which the taunt animation is blended back to the animation that was on the model before the taunt was initiated"));
        qciGrid->addWidget(blendInLabel,0,0);qciGrid->addWidget(blendIn,0,1);
        qciGrid->addWidget(blendOutLabel,0,2);qciGrid->addWidget(blendOut,0,3);
        auto hide=new QCheckBox(tr("Hide Weapon"));hide->setChecked(settings.value("ExportTaunt/hide",t.hide).toBool());qciGrid->addWidget(hide,1,0);
        hide->setToolTip(tr("Specify if the player's weapon should be hidden while playing this animation."));
        auto hideStart=frame(t.hideStart),hideEnd=frame(t.hideEnd);
        auto hideLabel=new QLabel(tr("Weapon Hide Frame:")),unhideLabel=new QLabel(tr("Weapon Unhide Frame:"));
        hideLabel->setToolTip(tr("The frame when the weapon should be hidden"));unhideLabel->setToolTip(tr("The frame when the weapon should be unhidden"));
        qciGrid->addWidget(hideLabel,2,0);qciGrid->addWidget(hideStart,2,1);
        qciGrid->addWidget(unhideLabel,2,2);qciGrid->addWidget(hideEnd,2,3);
        qciOptions->setEnabled(qci->isChecked());connect(qci,&QCheckBox::toggled,qciOptions,&QWidget::setEnabled);
        for(QWidget *w:{static_cast<QWidget*>(hideLabel),static_cast<QWidget*>(hideStart),static_cast<QWidget*>(unhideLabel),static_cast<QWidget*>(hideEnd)}){
            w->setEnabled(hide->isChecked());connect(hide,&QCheckBox::toggled,w,&QWidget::setEnabled);
        }
        auto compile=new QCheckBox(tr("Compile QC"));compile->setChecked(settings.value("ExportTaunt/compile",t.compile).toBool());
        compile->setToolTip(tr("Compile the <model>_user_animations.qc for the specific animation set"));
        auto compileOptions=new QGroupBox(tr("Compile QC Options"));auto paths=new QGridLayout(compileOptions);
        toggleRow(compile,compileOptions,settings.value("ExportTaunt/qcVisible",true).toBool());
        auto presets=new QComboBox;auto addPreset=new QPushButton(tr("New Preset"));auto deletePreset=new QPushButton(tr("Delete Preset"));
        for(auto b:{addPreset,deletePreset}){b->setAutoDefault(false);b->setDefault(false);}
        paths->addWidget(new QLabel(tr("Path Preset:")),0,0);paths->addWidget(presets,0,1);paths->addWidget(addPreset,0,2);paths->addWidget(deletePreset,0,3);
        auto game=new QLineEdit(t.game),content=new QLineEdit(t.mod),compiler=new QLineEdit(t.compiler),qc=new QLineEdit(t.qc);
        bool qcAutomatic=t.qc.isEmpty() || QDir::cleanPath(t.qc)==QDir::cleanPath(tauntDefaultQc(t.mod,t.model));
        bool applyingPreset=false;
        QLabel *status[4]={};QPushButton *browseButtons[4]={};
        auto pathRow=[&](int row,const QString &label,const QString &tip,QLineEdit *edit,bool directory,const QString &filter,
                         const QString &caption,const QString &key){
            auto text=new QLabel(label);text->setToolTip(tip);
            auto state=new QLabel;state->setTextFormat(Qt::RichText);status[row-1]=state;
            auto browse=new QPushButton(tr("..."));browse->setFixedWidth(26);browse->setAutoDefault(false);browse->setDefault(false);browseButtons[row-1]=browse;
            paths->addWidget(text,row,0);paths->addWidget(edit,row,1);paths->addWidget(state,row,2);paths->addWidget(browse,row,3);
            // exporttaunt5.cpp: each Browse opens a CQTabbedFileDialog with a
            // "Browse For ..." caption whose state persists per field under
            // FileDialogs/<key>/dialogstate_1, saved only when accepted.
            // The field's current path still seeds the folder (x64).
            connect(browse,&QPushButton::clicked,&dialog,[&,edit,directory,filter,caption,key]{
                // Native Windows chooser; only the last folder is remembered per field.
                const QString dirKey="FileDialogs/"+key+"/directory_1";
                const QFileInfo current(edit->text().trimmed());
                QString start=settings.value(dirKey).toString();
                if(!edit->text().trimmed().isEmpty()){
                    if(directory && current.isDir())start=current.absoluteFilePath();
                    else if(!directory && current.absoluteDir().exists())start=current.isFile()?current.absoluteFilePath():current.absolutePath();
                }
                const QString value=directory?QFileDialog::getExistingDirectory(&dialog,caption,start,QFileDialog::ShowDirsOnly)
                                              :QFileDialog::getOpenFileName(&dialog,caption,start,filter);
                if(value.isEmpty())return;
                settings.setValue(dirKey,directory?value:QFileInfo(value).absolutePath());
                if(!value.isEmpty()){if(edit==qc)qcAutomatic=false;edit->setText(value);}
            });
        };
        pathRow(1,tr("Game Tree:"),tr("The root directory of the game tree"),game,true,{},
                tr("Browse For Game Directory Root"),QStringLiteral("exportTauntGameDir"));
        // Retail BrowseForContent restores exportTauntContentDir but saves into
        // exportTauntGameDir; x64 saves to the key it restores.
        pathRow(2,tr("Content Tree:"),tr("The root directory of the content tree"),content,true,{},
                tr("Browse For Content Directory Root"),QStringLiteral("exportTauntContentDir"));
        pathRow(3,tr("Studiomdl:"),tr("The studiomdl.exe which should be used to compile MDLs for the specified game tree"),compiler,false,tr("studiomdl.exe (studiomdl.exe);;Executables (*.exe);;All Files (*.*)"),
                tr("Browse For studiomdl.exe"),QStringLiteral("exportTauntStudiomdl"));
        pathRow(4,tr("QC:"),tr("If Custom QC is checked, then compile this specific QC for this present, otherwise compile user_animations.qc"),qc,false,tr("QC Files (*.qc);;All Files (*.*)"),
                tr("Browse For Custom QC"),QStringLiteral("exportTauntQcDir"));
        auto custom=new QCheckBox(tr("Custom QC"));custom->setChecked(!qcAutomatic);paths->addWidget(custom,5,1);
        custom->setToolTip(tr("If this is checked then the custom QC path specified will be compiled, otherwise the QC to be compiled it computed"));
        auto canCompile=new QLineEdit;canCompile->setFrame(false);canCompile->setReadOnly(true);
        paths->addWidget(new QLabel(tr("Can Compile: ")),7,0);paths->addWidget(canCompile,7,1,1,2);
        auto zup=new QCheckBox(tr("ZUp"));zup->setChecked(settings.value("ExportTaunt/zup",t.zUp).toBool());
        zup->setToolTip(tr("Export the data in ZUp space, for tf this should generally be false, for csgo, this should generally be true"));
        // Z-up affects the DMX even when QC compilation is disabled.
        compileOptions->setEnabled(compile->isChecked());connect(compile,&QCheckBox::toggled,compileOptions,&QWidget::setEnabled);
        opt->addWidget(zup);
        struct Preset{QString game,content,compiler,qc;bool qcAutomatic,zUp;};QMap<QString,Preset> values;
        settings.beginGroup("ExportTaunt/presets");
        for(const auto &name:settings.childGroups()){
            settings.beginGroup(name);
            const auto presetContent=settings.value("content").toString(),presetQc=settings.value("qc").toString();
            const bool legacyAutomatic=presetQc.isEmpty() || QDir::cleanPath(presetQc)==QDir::cleanPath(tauntDefaultQc(presetContent,t.model));
            values.insert(name,{settings.value("game").toString(),presetContent,settings.value("compiler").toString(),presetQc,
                                settings.value("qcAutomatic",legacyAutomatic).toBool(),settings.value("zup",zup->isChecked()).toBool()});
            settings.endGroup();
        }
        settings.endGroup();
        presets->addItem(tr("Current"));for(auto i=values.cbegin();i!=values.cend();++i)presets->addItem(i.key());
        // Path validity per row and the compile readout, recomputed on every edit.
        auto refresh=[&]{
            if(!applyingPreset && presets->currentIndex()>0){
                auto &p=values[presets->currentText()];
                p={game->text(),content->text(),compiler->text(),qc->text(),qcAutomatic,zup->isChecked()};
            }
            const bool isCustom=custom->isChecked();
            const QString texts[4]={game->text(),content->text(),compiler->text(),qc->text()};
            bool valid[4]={!texts[0].isEmpty() && QDir(texts[0]).exists(),!texts[1].isEmpty() && QDir(texts[1]).exists(),
                           !texts[2].isEmpty() && QFileInfo::exists(texts[2]),!isCustom || (!texts[3].isEmpty() && QFileInfo::exists(texts[3]))};
            QLineEdit *edits[4]={game,content,compiler,qc};
            for(int i=0;i<4;++i){
                const auto tip=valid[i]?QString():tr("Path %1 doesn't exist").arg(texts[i]);
                status[i]->setText(valid[i]?tr("Ok"):tr("<b>Error</b>"));status[i]->setToolTip(tip);edits[i]->setToolTip(tip);
                status[i]->setStyleSheet(valid[i]?QString():QStringLiteral("color:#e04848;"));
            }
            qc->setEnabled(isCustom);browseButtons[3]->setEnabled(isCustom);
            QString message;bool ok=false;
            if(!valid[0])message=tr("Error! Invalid Game path: %1").arg(texts[0]);
            else if(!valid[1])message=tr("Error! Invalid Content path: %1").arg(texts[1]);
            else if(!valid[2])message=tr("Error! Invalid Studiomdl path: %1").arg(texts[2]);
            else if(isCustom){
                // Retail formats the studiomdl path here; the QC path is the one checked.
                ok=valid[3];message=ok?tr("Ok!: %1").arg(texts[3]):tr("Error! Invalid QC path: %1").arg(texts[3]);
            }else{
                QFileInfo modelInfo(QDir::fromNativeSeparators(t.model));
                const QString base=modelInfo.baseName();
                QString modelPath=modelInfo.path();
                if(QFileInfo(modelPath).fileName().compare("hwm",Qt::CaseInsensitive)==0)modelPath=QFileInfo(modelPath).path();
                QDir dir(texts[1]);
                if(!dir.exists())message=tr("Error! Directory: %1 doesn't exist").arg(dir.path());
                else if(!dir.cd(modelPath))message=tr("Error! Subdirectory: %1 doesn't exist under content directory: %2").arg(modelPath,dir.path());
                else if(!dir.cd(base))message=tr("Error! Subdirectory: %1 doesn't exist under content directory: %2").arg(base,dir.path());
                else if(!QFileInfo(dir,base+"_user_animations.qc").exists())
                    message=tr("Error! No %1_user_animations.qc exists in model content directory: %2").arg(base,dir.path());
                else if(!QDir(dir.filePath("user_animations")).exists())
                    message=tr("Error! No user_animations subdirectory under model content directory: %1").arg(dir.path());
                else{ok=true;message=tr("Ok!");}
            }
            canCompile->setText(message);canCompile->setToolTip(message);canCompile->setCursorPosition(0);
            canCompile->setStyleSheet(ok?QString():QStringLiteral("color:#e04848;"));
        };
        connect(qc,&QLineEdit::textEdited,&dialog,[&](const QString &){qcAutomatic=false;});
        connect(content,&QLineEdit::textChanged,&dialog,[&](const QString &value){
            if(!applyingPreset && qcAutomatic)qc->setText(tauntDefaultQc(value,t.model));
        });
        for(auto edit:{game,content,compiler,qc})connect(edit,&QLineEdit::textChanged,&dialog,[&](const QString &){refresh();});
        connect(custom,&QCheckBox::toggled,&dialog,[&](bool on){
            qcAutomatic=!on;
            if(!on){const bool nested=applyingPreset;applyingPreset=true;qc->setText(tauntDefaultQc(content->text(),t.model));applyingPreset=nested;}
            refresh();
        });
        connect(zup,&QCheckBox::toggled,&dialog,[&](bool){refresh();});
        connect(presets,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,[&](int index){
            if(index<=0){refresh();return;}auto p=values.value(presets->currentText());
            applyingPreset=true;game->setText(p.game);content->setText(p.content);compiler->setText(p.compiler);qc->setText(p.qc);
            qcAutomatic=p.qcAutomatic;
            if(qcAutomatic)qc->setText(tauntDefaultQc(p.content,t.model));
            custom->setChecked(!qcAutomatic);zup->setChecked(p.zUp);applyingPreset=false;
            refresh();
        });
        connect(addPreset,&QPushButton::clicked,&dialog,[&]{
            bool ok=false;QString name=QInputDialog::getText(&dialog,tr("New Preset"),tr("Preset Name:"),QLineEdit::Normal,{},&ok).trimmed();
            if(!ok || name.isEmpty())return;
            if(name.contains('/') || name.contains('\\')){QMessageBox::warning(&dialog,dialog.windowTitle(),tr("Preset names cannot contain slashes."));return;}
            values[name]={game->text(),content->text(),compiler->text(),qc->text(),qcAutomatic,zup->isChecked()};
            int index=presets->findText(name);if(index<0){presets->addItem(name);index=presets->count()-1;}presets->setCurrentIndex(index);
        });
        connect(deletePreset,&QPushButton::clicked,&dialog,[&]{int index=presets->currentIndex();if(index>0){values.remove(presets->currentText());presets->removeItem(index);}});
        {
            const int saved=presets->findText(settings.value("ExportTaunt/presetName").toString());
            if(saved>0)presets->setCurrentIndex(saved);
        }
        refresh();
        auto output=new QHBoxLayout;layout->addLayout(output);output->addWidget(new QLabel(tr("Filename:")));
        auto file=new QLineEdit(t.file);output->addWidget(file);auto browse=new QPushButton(tr("Browse..."));output->addWidget(browse);
        auto resolved=new QLabel(&dialog);resolved->setWordWrap(true);
        resolved->setAccessibleName(tr("Resolved output filenames"));layout->addWidget(resolved);
        auto updateOutput=[&]{
            QString destination=file->text().trimmed();
            if(destination.isEmpty()){resolved->setText(tr("Enter a filename to preview the output paths."));return;}
            if(QFileInfo(destination).suffix().compare("dmx",Qt::CaseInsensitive))destination+=".dmx";
            destination=QDir::cleanPath(QDir(content->text().isEmpty()?QDir::currentPath():content->text()).absoluteFilePath(destination));
            QString result=tr("Animation: %1").arg(QDir::toNativeSeparators(destination));
            if(qci->isChecked()){
                const auto qciPath=QFileInfo(destination).dir().filePath(QFileInfo(destination).completeBaseName()+".qci");
                result+=tr("\nQCI: %1").arg(QDir::toNativeSeparators(qciPath));
            }
            resolved->setText(result);
        };
        connect(file,&QLineEdit::textChanged,&dialog,updateOutput);
        connect(content,&QLineEdit::textChanged,&dialog,updateOutput);
        connect(qci,&QCheckBox::toggled,&dialog,updateOutput);
        updateOutput();
        connect(browse,&QPushButton::clicked,&dialog,[&]{
            QString initial=file->text();
            if(initial.isEmpty()){
                QDir modelDir(tauntModelContentDir(content->text(),t.model));
                if(modelDir.exists())initial=modelDir.exists("user_animations")?modelDir.filePath("user_animations"):modelDir.path();
                else initial=QDir(content->text()).filePath("models");
            }
            QString name=QFileDialog::getSaveFileName(&dialog,dialog.windowTitle(),initial,tr("Animation Files (*.dmx);;All Files (*.*)"),nullptr,QFileDialog::DontConfirmOverwrite);
            if(!name.isEmpty())file->setText(name);
        });
        // Retail WritePresetSettings_f1940 runs on both accept and reject.
        auto savePresets=[&]{
            settings.setValue("ExportTaunt/presetName",presets->currentIndex()>0?presets->currentText():QString());
            settings.remove("ExportTaunt/presets");settings.beginGroup("ExportTaunt/presets");
            for(auto i=values.cbegin();i!=values.cend();++i){
                settings.beginGroup(i.key());settings.setValue("game",i->game);settings.setValue("content",i->content);settings.setValue("compiler",i->compiler);
                settings.setValue("qc",i->qc);settings.setValue("qcAutomatic",i->qcAutomatic);settings.setValue("zup",i->zUp);settings.endGroup();
            }
            settings.endGroup();
            settings.setValue("ExportTaunt/qciVisible",!qciOptions->isHidden());settings.setValue("ExportTaunt/qcVisible",!compileOptions->isHidden());
        };
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{
            QString destination=file->text().trimmed();
            if(destination.isEmpty()){QMessageBox::warning(&dialog,dialog.windowTitle(),tr("Enter an output filename."));return;}
            if(end->value()<first->value()){QMessageBox::warning(&dialog,dialog.windowTitle(),tr("End Frame must not be before Start Frame."));return;}
            if(QFileInfo(destination).suffix().compare("dmx",Qt::CaseInsensitive))destination+=".dmx";
            destination=QDir(content->text().isEmpty()?QDir::currentPath():content->text()).absoluteFilePath(destination);
            if(compile->isChecked() && (game->text().trimmed().isEmpty() || QFileInfo(compiler->text()).fileName().compare("studiomdl.exe",Qt::CaseInsensitive) || !QFileInfo(qc->text()).isFile() || !QDir(game->text()).exists() || !QFileInfo(compiler->text()).isFile())){
                QMessageBox::warning(&dialog,dialog.windowTitle(),tr("Choose an existing QC file, game directory and studiomdl executable to compile."));return;
            }
            QString qciPath=QFileInfo(destination).dir().filePath(QFileInfo(destination).completeBaseName()+".qci");
            QStringList existing;if(QFileInfo::exists(destination))existing<<destination;if(qci->isChecked() && QFileInfo::exists(qciPath))existing<<qciPath;
            if(!existing.isEmpty() && QMessageBox::question(&dialog,dialog.windowTitle(),tr("Overwrite these files?\n%1").arg(existing.join("\n")),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            t.file=QDir::cleanPath(destination);t.mod=content->text().trimmed();t.game=game->text().trimmed();t.compiler=compiler->text().trimmed();t.qc=qc->text().trimmed();
            t.first=first->value();t.end=end->value()+1;t.blendIn=blendIn->value();t.blendOut=blendOut->value();t.hideStart=hideStart->value();t.hideEnd=hideEnd->value();
            t.qci=qci->isChecked();t.compile=compile->isChecked();t.hide=hide->isChecked();t.zUp=zup->isChecked();
            settings.setValue("ExportTaunt/qci",t.qci);settings.setValue("ExportTaunt/compile",t.compile);settings.setValue("ExportTaunt/hide",t.hide);settings.setValue("ExportTaunt/zup",t.zUp);
            settings.setValue("ExportTaunt/blendIn",t.blendIn);settings.setValue("ExportTaunt/blendOut",t.blendOut);settings.setValue("ExportTaunt/geometry",dialog.saveGeometry());
            savePresets();
            dialog.accept();
        });
        dialog.resize(700,650);dialog.restoreGeometry(settings.value("ExportTaunt/geometry").toByteArray());
        if(dialog.exec()==QDialog::Accepted)return true;
        savePresets();
        return false;
    }
