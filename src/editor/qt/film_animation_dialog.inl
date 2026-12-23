    // Resolve all take choices before the first undo command. A canceled
    // picker leaves the assignment dialog intact and no partial import.
    bool prepareFilmImports(QDialog &dialog,QVector<FilmAnimationRow> &rows,bool askAll,bool review=false){
        QMap<QString,QList<int>> files;
        for(int i=0;i<rows.size();++i){
            auto &row=rows[i];
            row.status.clear();row.take={};row.takeName.clear();row.matches.clear();
            if(row.checked)files[row.path.toCaseFolded()]<<i;
        }
        for(const auto &indices:files){
            QVector<AnimationFile::Take> takes;
            QString error;
            try{error=AnimationFile::read(rows[indices.first()].path,takes);}
            catch(const std::exception &e){error=utf(e.what());}
            for(int i:indices){
                auto &row=rows[i];
                if(!error.isEmpty()){row.status=error;continue;}
                int chosen=0;
                if(takes.size()>1){
                    int exact=0;
                    for(int j=0;j<takes.size();++j)if(!takes[j].name.compare(row.name,Qt::CaseInsensitive)){
                        ++exact;chosen=j;
                    }
                    if(askAll || exact!=1){
                        QStringList choices;int best=-1;
                        for(int j=0;j<takes.size();++j){
                            int n=0;
                            for(const auto &binding:row.rig.bindings)if(binding.find(takes[j])>=0)++n;
                            choices<<tr("%1. %2 (%3 of %4 channels match)").arg(j+1).arg(takes[j].name).arg(n).arg(row.rig.bindings.size());
                            if(exact!=1 && n>best){best=n;chosen=j;}
                        }
                        bool ok=false;
                        auto picked=QInputDialog::getItem(&dialog,tr("Select Animation To Import"),
                            tr("%1 / %2\n%3").arg(row.shot,row.name,QFileInfo(row.path).fileName()),choices,chosen,false,&ok);
                        chosen=choices.indexOf(picked);
                        if(!ok || chosen<0)return false;
                    }
                }
                const auto &source=takes.at(chosen);
                row.take.name=source.name;row.take.total=source.total;
                if(takes.size()>1)row.takeName=source.name;
                // Keep only matched data alive across files. Channel arrays
                // share storage when several rows use the same take.
                QMap<int,int> selected,copied;
                if(review){
                    if(!chooseChannelMap(&dialog,row.rig,source,selected,nullptr,false))return false;
                }else for(int j=0;j<row.rig.bindings.size();++j){
                    int src=row.rig.bindings[j].find(source);
                    if(src>=0)selected[j]=src;
                }
                for(auto it=selected.cbegin();it!=selected.cend();++it){
                    int j=it.key(),src=it.value();
                    if(!copied.contains(src)){
                        copied[src]=row.take.channels.size();
                        row.take.channels.append(source.channels.at(src));
                    }
                    row.matches[j]=copied.value(src);
                }
                if(row.matches.isEmpty())row.status=tr("No matching channels.");
            }
        }
        return true;
    }
    bool chooseFilmAnimations(QVector<FilmAnimationRow> &rows,bool exporting,int locked,int unsupported,const QStringList &skipped,QString modDir,bool &trim,bool &ascii,bool partial){
        QDialog dialog(this);
        dialog.setWindowTitle(exporting?tr("Export Animations"):tr("Import Animations"));
        auto layout=new QVBoxLayout(&dialog);
        const QString key=exporting?"TimelineExportAnims":"TimeLineImportAnims";
        QCheckBox *trimBox=nullptr,*asciiBox=nullptr;
        if(exporting){
            auto options=new QGroupBox(tr("Options"),&dialog);
            auto box=new QVBoxLayout(options);
            trimBox=new QCheckBox(tr("Trim To Shot"),options);trimBox->setObjectName("trimtoshot");
            trimBox->setToolTip(tr("Only export the animation active during the shot"));
            // SaveSettings_fbfb0 keys are "<name>/<objectName>_1"; read the earlier x64 keys as fallback.
            trimBox->setChecked(settings.value(key+"/trimtoshot_1",settings.value(key+"/trimtoshot",false)).toBool());
            asciiBox=new QCheckBox(tr("Ascii"),options);asciiBox->setObjectName("ascii");
            asciiBox->setToolTip(tr("Write out the exported animation in keyvalues2 format rather than binary"));
            asciiBox->setChecked(settings.value(key+"/ascii_1",settings.value(key+"/ascii",false)).toBool());
            box->addWidget(trimBox);box->addWidget(asciiBox);layout->addWidget(options);
        }
        QCheckBox askAll(tr("Choose a take even when the animation set name matches"));
        QCheckBox review(tr("Review channel assignments for each checked animation set"));
        auto scroll=new QScrollArea(&dialog);scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto container=new QWidget(scroll);auto contents=new QVBoxLayout(container);
        auto grid=new QGridLayout;grid->setHorizontalSpacing(20);
        grid->addWidget(new QLabel(tr("Film Clip")),0,0);
        grid->addWidget(new QLabel(tr("AnimationSet")),0,1);
        grid->addWidget(new QLabel(exporting?tr("Export"):tr("Import")),0,2);
        grid->addWidget(new QLabel(tr("Filename")),0,3);
        QVector<QCheckBox*> checks;QVector<QLineEdit*> edits;
        for(int i=0;i<rows.size();++i){
            const auto &row=rows[i];
            grid->addWidget(new QLabel(row.shot),i+1,0);grid->addWidget(new QLabel(tr("%1 (%2 channels)").arg(row.name).arg(row.rig.bindings.size())),i+1,1);
            auto check=new QCheckBox;check->setChecked(row.checked || !row.path.isEmpty());checks.push_back(check);
            grid->addWidget(check,i+1,2);
            auto pathWidget=new QWidget;auto pathLayout=new QHBoxLayout(pathWidget);pathLayout->setContentsMargins(0,0,0,0);
            auto edit=new QLineEdit(row.path);edits.push_back(edit);pathLayout->addWidget(edit);
            auto browse=new QPushButton(tr("Browse..."));pathLayout->addWidget(browse);grid->addWidget(pathWidget,i+1,3);
            connect(browse,&QPushButton::clicked,&dialog,[&,i,check,edit]{
                QString caption=(exporting?tr("Exporting '%1' in '%2'"):tr("Importing '%1' in '%2'")).arg(rows[i].name,rows[i].shot);
                // CQFileBrowsableLineEdit::ShowFileBrowser uses the shared tabbed chooser
                // under "LastDMXFile". A row's own path wins over the remembered folder.
                const QString text=edit->text().trimmed();
                QString initial;
                if(!text.isEmpty()){
                    const QString full=QDir::cleanPath(QDir(modDir).absoluteFilePath(text));
                    initial=exporting?full:QFileInfo(full).absolutePath();
                }
                // Export replacements are confirmed together when OK is pressed.
                QString path=editorFilePicker(&dialog,settings,caption,initial,exporting,"LastDMXFile",
                    tr("Animation Files (*.dmx);;All Files (*.*)"),"dmx",exporting,!text.isEmpty());
                if(!path.isEmpty()){edit->setText(path);check->setChecked(true);}
            });
        }
        contents->addLayout(grid);contents->addStretch();scroll->setWidget(container);layout->addWidget(scroll);
        // SetMessage_fc920 places the retail skip note between the rows and the buttons.
        if(locked>0)layout->addWidget(new QLabel(tr("(%1 animationsets skipped due to having locked transform controls)").arg(locked)));
        // x64 extensions follow the retail widgets.
        if(unsupported>0)layout->addWidget(new QLabel(tr("(%1 unsupported animationsets skipped)").arg(unsupported)));
        if(!skipped.isEmpty()){
            auto details=new QPushButton(tr("Show skipped sets (%1)").arg(skipped.size()));
            details->setAutoDefault(false);layout->addWidget(details);
            connect(details,&QPushButton::clicked,&dialog,[&]{
                QDialog list(&dialog);list.setWindowTitle(tr("Skipped Animation Sets"));
                QVBoxLayout box(&list);QPlainTextEdit text;
                text.setReadOnly(true);text.setPlainText(skipped.join("\n"));box.addWidget(&text);
                QDialogButtonBox close(QDialogButtonBox::Close);
                connect(&close,&QDialogButtonBox::rejected,&list,&QDialog::reject);
                box.addWidget(&close);list.resize(650,300);list.exec();
            });
        }
        if(partial)layout->addWidget(new QLabel(tr("Selected controls only. An axis selects its entire position or rotation channel.")));
        if(!exporting){layout->addWidget(&askAll);layout->addWidget(&review);}
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);
        if(exporting){
            auto automatic=buttons->addButton(tr("Auto-generate Filenames"),QDialogButtonBox::ResetRole);
            connect(automatic,&QPushButton::clicked,&dialog,[&]{
                QString content=QDir::fromNativeSeparators(modDir);
                content.replace("/game/","/content/",Qt::CaseInsensitive);
                QString dir=QFileDialog::getExistingDirectory(&dialog,tr("Choose Target Directory"),QDir(content).filePath("models"));
                if(dir.isEmpty())return;
                QSet<QString> used;
                auto safe=[](QString name){
                    const QString invalid="<>:\"/\\|?*";
                    for(int j=0;j<name.size();++j)if(name.at(j).unicode()<32 || invalid.contains(name.at(j)))name[j]='_';
                    while(name.endsWith('.') || name.endsWith(' '))name.chop(1);
                    return name.isEmpty()?QString("animation"):name;
                };
                for(int i=0;i<rows.size();++i){
                    QString stem=safe(rows[i].shot)+"_"+safe(rows[i].name),name=stem+".dmx";
                    int suffix=2;while(used.contains(name.toCaseFolded()))name=stem+"_"+QString::number(suffix++)+".dmx";
                    used.insert(name.toCaseFolded());checks[i]->setChecked(true);edits[i]->setText(QDir(dir).filePath(name));
                }
            });
        }
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{
            if(std::none_of(checks.cbegin(),checks.cend(),[](QCheckBox *check){return check->isChecked();})){
                QMessageBox::information(&dialog,dialog.windowTitle(),tr("Select at least one animation set."));return;
            }
            QSet<QString> paths;int existing=0;
            for(int i=0;i<rows.size();++i){
                if(!checks[i]->isChecked())continue;
                QString path=edits[i]->text().trimmed();
                if(path.isEmpty()){QMessageBox::warning(&dialog,dialog.windowTitle(),tr("Enter a filename for each checked row."));return;}
                path=QDir::cleanPath(QDir(modDir).absoluteFilePath(path));
                if(exporting){
                    QString normalized=path.toCaseFolded();
                    if(paths.contains(normalized)){QMessageBox::warning(&dialog,dialog.windowTitle(),tr("Each export must have a different destination."));return;}
                    paths.insert(normalized);if(QFileInfo::exists(path))++existing;
                }
            }
            if(exporting && existing && QMessageBox::question(&dialog,dialog.windowTitle(),tr("Overwrite %1 existing file(s)?").arg(existing),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            for(int i=0;i<rows.size();++i){rows[i].checked=checks[i]->isChecked();if(rows[i].checked)rows[i].path=QDir::cleanPath(QDir(modDir).absoluteFilePath(edits[i]->text().trimmed()));}
            if(!exporting && !prepareFilmImports(dialog,rows,askAll.isChecked(),review.isChecked()))return;
            if(exporting){trim=trimBox->isChecked();ascii=asciiBox->isChecked();settings.setValue(key+"/trimtoshot_1",trim);settings.setValue(key+"/ascii_1",ascii);}
            settings.setValue(key+"/windowgeometry_1",dialog.saveGeometry());dialog.accept();
        });
        dialog.resize(900,400);dialog.restoreGeometry(settings.value(key+"/windowgeometry_1",settings.value(key+"/windowgeometry")).toByteArray());
        return dialog.exec()==QDialog::Accepted;
    }
    void filmAnimationStatus(const QVector<FilmAnimationRow> &rows){
        QDialog dialog(this);dialog.setWindowTitle(tr("Import Animations Status"));
        auto layout=new QVBoxLayout(&dialog);
        auto view=new QTreeWidget(&dialog);
        view->setRootIsDecorated(false);view->setAlternatingRowColors(true);
        view->setHeaderLabels({tr("Film Clip"),tr("Animation Set"),tr("Filename"),tr("Status")});
        view->setTextElideMode(Qt::ElideMiddle);
        for(const auto &row:rows)if(row.checked){
            auto item=new QTreeWidgetItem(view,QStringList{row.shot,row.name,row.path,row.status});
            for(int c=0;c<4;++c)item->setToolTip(c,item->text(c));
        }
        view->header()->setStretchLastSection(false);
        view->header()->setSectionResizeMode(2,QHeaderView::Stretch);
        for(int c:{0,1,3}){
            view->resizeColumnToContents(c);
            view->setColumnWidth(c,qMin(c==3?300:160,view->columnWidth(c)+12));
        }
        view->setSortingEnabled(true);view->sortItems(0,Qt::AscendingOrder);
        layout->addWidget(view);dialog.resize(900,qBound(160,120+view->topLevelItemCount()*22,520));
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok,&dialog);layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);dialog.exec();
    }
