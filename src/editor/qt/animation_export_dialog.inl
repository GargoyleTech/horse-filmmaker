    // CQExportAnimDialog (0xebd50) and CQExportAnimOptsWidget (0xecee0).
    struct AnimationExport {
        QString path;
        bool ascii=false,trim=false,replace=false;
        int first=0,last=0;
    };
    bool chooseAnimationExport(const Clip &shot,const QString &name,QString initial,AnimationExport &out){
        const double fps=s.fps;
        if(!qIsFinite(fps) || fps<1 || fps>10000){
            QMessageBox::warning(this,tr("Error Exporting Animation"),tr("Cannot determine the session frame rate."));return false;
        }
        // AnimationFile::extract already maps keys into the shot's child clock.
        const double lo=double(shot.state.offset)*shot.ref.scale;
        const double hi=(double(shot.state.offset)+shot.state.duration)*shot.ref.scale;
        const bool valid=lo>INT_MIN && hi<INT_MAX && hi>lo;
        const qint64 start=valid?QtScriptFrame(int(std::floor(lo+.5)),float(fps),1):0;
        const qint64 stop=valid?QtScriptFrame(int(std::floor(hi+.5)),float(fps),2):0;
        const double ntsc=fps*1001./1000.;
        const bool fractional=qAbs(fps-qRound(fps))>=.001 && qAbs(ntsc-qRound(ntsc))<.001;
        const double ticks= fractional?10010./qRound(ntsc):10000./fps;
        QDialog dialog(this);dialog.setWindowTitle(tr("Export Animation"));dialog.setObjectName("ExportAnim");
        QVBoxLayout layout(&dialog);
        QGroupBox options(tr("Options"));QGridLayout grid(&options);layout.addWidget(&options);
        const QString key="TrimAnimWidget/ExportAnim/";
        QComboBox mode;mode.setObjectName("trimtype");
        mode.addItems({tr("No Trim"),tr("Trim To Shot"),tr("Trim To Shot With Handles")});
        // Item and label tooltips follow exportanimopts_ctor.cpp (0xecee0).
        mode.setItemData(0,tr("Export the animation as is"),Qt::ToolTipRole);
        mode.setItemData(1,tr("Export the animation for the duration of the shot only which is shown below"),Qt::ToolTipRole);
        mode.setItemData(2,tr("Export the animation for the duration of the shot but include user specified pre & post handles of user specified length"),Qt::ToolTipRole);
        mode.setCurrentIndex(qBound(0,settings.value(key+"trimtype_1",0).toInt(),2));
        auto trimLabel=new QLabel(tr("Trim Type:"));
        trimLabel->setToolTip(tr("Specify if the frame range of the animation data exported should be trimmed or not"));
        grid.addWidget(trimLabel,0,0);grid.addWidget(&mode,0,1);
        QSpinBox pre,post;
        pre.setObjectName("handleframespre");post.setObjectName("handleframespost");
        for(auto field:{&pre,&post}){
            field->setRange(0,INT_MAX);field->setValue(settings.value(key+field->objectName()+"_1",0).toInt());
        }
        auto pair=[&](int row,int col,QString text,QWidget *field,const QString &tip){
            auto label=new QLabel(text);label->setToolTip(tip);
            grid.addWidget(label,row,col);grid.addWidget(field,row,col+1);
        };
        QLabel rate(QString::number(fps,'g',8)),first(QString::number(start)),last(QString::number(stop-1)),from,to;
        from.setObjectName("ExportStartFrame");to.setObjectName("ExportEndFrame");
        pair(1,0,tr("Frame Rate:"),&rate,tr("The frame rate of this SFM session"));
        pair(2,0,tr("Shot Start Frame:"),&first,tr("The first frame of the shot"));
        pair(2,2,tr("Shot End Frame:"),&last,tr("The last frame of the shot"));
        pair(3,0,tr("Handle Frames Pre:"),&pre,tr("If \"Trim Type\" is \"Trim To Shot With Handles\", this value is subtracted from \"Shot Start Frame\" to determine the first frame of exported animation"));
        pair(3,2,tr("Handle Frames Post:"),&post,tr("If \"Trim Type\" is \"Trim To Shot With Handles\", this value is added to \"Shot End Frame\" to determine the last frame of exported animation"));
        pair(4,0,tr("Export Start Frame:"),&from,tr("The starting frame to export, computed from the above choices"));
        pair(4,2,tr("Export End Frame:"),&to,tr("The ending frame to export, computed from the above choices"));
        for(auto field:{&rate,&first,&last,&from,&to})field->setTextInteractionFlags(Qt::TextSelectableByMouse);
        QCheckBox ascii(tr("Ascii"));ascii.setObjectName("ascii");
        ascii.setToolTip(tr("Write out the exported animation in keyvalues2 format rather than binary"));
        ascii.setChecked(settings.value(key+"ascii_1",false).toBool());grid.addWidget(&ascii,5,0);
        QLabel warning;warning.setWordWrap(true);grid.addWidget(&warning,5,1,1,3);
        auto refresh=[&]{
            bool trim=mode.currentIndex()!=0,handles=mode.currentIndex()==2;
            for(int r=1;r<=4;++r)for(int c=0;c<4;++c)
                if(auto cell=grid.itemAtPosition(r,c))cell->widget()->setEnabled(r==3?handles:trim);
            const qint64 a=start-(handles?pre.value():0),b=stop+(handles?post.value():0);
            from.setText(QString::number(a));to.setText(QString::number(b-1));
            const double x=std::floor(a*ticks+.5),y=std::floor(b*ticks+.5);
            bool ok=!trim || (valid && stop>start && x>INT_MIN && y<INT_MAX && y>x && y-x<INT_MAX);
            warning.setText(ok?QString():tr("This range exceeds the animation time limits."));
            warning.setVisible(!ok);
            if(ok){
                out.trim=trim;out.first=trim?int(x):0;out.last=trim?int(y):0;out.ascii=ascii.isChecked();
            }
            return ok;
        };
        connect(&mode,&QComboBox::currentIndexChanged,&dialog,[&]{refresh();});
        for(auto field:{&pre,&post})connect(field,&QSpinBox::valueChanged,&dialog,[&]{refresh();});
        refresh();
        QFileDialog file(&dialog,dialog.windowTitle());
        file.setOption(QFileDialog::DontUseNativeDialog);file.setOption(QFileDialog::DontConfirmOverwrite);
        file.setWindowFlags(Qt::SubWindow);file.setSizeGripEnabled(false);
        file.setAcceptMode(QFileDialog::AcceptSave);file.setFileMode(QFileDialog::AnyFile);
        file.setNameFilter(tr("Animation Files (*.dmx);;All Files (*.*)"));file.setDefaultSuffix("dmx");
        const QString state="FileDialogs/ExportAnim/dialogstate_1",geometry="ExportAnimDialog/ExportAnim/windowgeometry_1";
        if(!file.restoreState(settings.value(state).toByteArray()))file.setDirectory(initial);
        QString leaf=name;for(auto &c:leaf)if(QString("<>:\"/\\|?*").contains(c))c='_';
        file.selectFile(leaf+".dmx");layout.addWidget(&file,1);
        connect(&file,&QDialog::finished,&dialog,[&](int result){
            if(result!=QDialog::Accepted){dialog.reject();return;}
            if(!refresh()){file.show();return;}
            auto path=file.selectedFiles().value(0);
            if(path.isEmpty()){file.show();return;}
            if(!path.endsWith(".dmx",Qt::CaseInsensitive))path+=".dmx";
            // Retail's AcceptSave chooser confirms an existing target and replaces it.
            // Folders and other non-file targets are still refused.
            out.replace=false;
            const QFileInfo target(path);
            if(target.exists()){
                if(!target.isFile()){
                    QMessageBox::warning(&dialog,dialog.windowTitle(),tr("Choose a new name. A folder or other item already exists there."));
                    file.show();return;
                }
                if(QMessageBox::warning(&dialog,dialog.windowTitle(),
                       tr("%1 already exists.\nDo you want to replace it?").arg(QDir::toNativeSeparators(path)),
                       QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes){
                    file.show();return;
                }
                out.replace=true;
            }
            out.path=path;dialog.accept();
        });
        dialog.resize(860,680);dialog.restoreGeometry(settings.value(geometry).toByteArray());
        if(dialog.exec()!=QDialog::Accepted || out.path.isEmpty())return false;
        settings.setValue(geometry,dialog.saveGeometry());settings.setValue(state,file.saveState());
        settings.setValue(key+"trimtype_1",mode.currentIndex());settings.setValue(key+"ascii_1",out.ascii);
        for(auto field:{&pre,&post})settings.setValue(key+field->objectName()+"_1",field->value());
        return true;
    }
