    // The viewport that Image to Clipboard and Export Image sample.
    Viewport *imagePanel(){
        pause();
        auto focus=QApplication::focusWidget();
        auto panel=secondary->isVisible() && (secondary->hasFocus() || (focus && secondary->isAncestorOf(focus)))?secondary:viewport;
        if(panel->frame.isNull() || (!panel->available() && s.shotId!=-1 && s.shot!="slug" && !s.attachedOverlays.contains(s.uid(s.shotId)))){
            statusBar()->showMessage(tr("No viewport image is available."),5000);return nullptr;
        }
        return panel;
    }
    // ExportViewportImage (exportviewportimage_a1af0.cpp:55-57, 89-99) saves
    // the camera's frame at the session movie's width and height, for Image to
    // Clipboard too. Retail stretches the displayed sample to that size
    // (ReadPixelsAndStretch); x64 renders it there.
    void captureViewportImage(std::function<void(const QImage &)> done){
        auto panel=imagePanel();
        if(!panel)return;
        const QSize movieSize=exportSize(false),target=movieSize.isValid()?movieSize:artworkSize();
        if(shown!=s.frame){
            // Pausing a shot review moves the playhead back to its start. Save
            // the frame that was on screen, not the one that replaces it.
            done(panel->gateImage().scaled(target,Qt::IgnoreAspectRatio,Qt::SmoothTransformation));
            return;
        }
        captureStill(panel,target,[done=std::move(done)](const QImage &image){if(!image.isNull())done(image);});
    }
    void copyViewportFrame(){
        captureViewportImage([this](const QImage &frame){
            QApplication::clipboard()->setImage(frame);
            statusBar()->showMessage(tr("Copied viewport image to clipboard."),4000);
        });
    }
    struct ExportDialog:QDialog {
        bool poster;
        bool validRange=true,validSize=true,cancelClicked=false;
        QSize pixels;
        double ratio;
        QSignalMapper changes;
        QComboBox type,preset,aspect,units,stereo;
        QDoubleSpinBox horizontal,vertical;
        QSpinBox dpi;
        QCheckBox lock;
        QLabel readout;
        // posterlayoff_ui.cpp:117-133: the read-only Pixel Dimensions row.
        QLineEdit pixelWidth,pixelHeight;
        QDialogButtonBox buttons;
        enum {Preset=2,Aspect,Lock,Width,Height,Units,Resolution,Type,Stereo};
        // The selected movie codec's size rules (MovieCodec align and limit).
        // Retail has no parity rule (plain QIntValidators); rawvideo takes odd
        // sizes, YUV codecs need even ones and Cinepak multiples of 4.
        int align=2,limit=16384;
        // Half width stereo squeezes each eye to w/2 columns, so the stereo
        // writer refuses odd widths there even for rawvideo (align 1).
        int sizeMultiple()const{
            return !poster && type.currentIndex()==0?qMax(stereoLayout()==3?2:1,align):1;
        }
        QString alignNote()const{
            const int m=sizeMultiple();
            return m==2?tr("Movie export requires even dimensions."):
                tr("This codec requires dimensions that are multiples of %1.").arg(m);
        }
        bool fits()const{
            const int m=sizeMultiple();
            return !(pixels.width()%m || pixels.height()%m);
        }
        int stereoLayout()const{return poster?0:stereo.currentIndex();}
        QString halfWidthText()const{return tr("Side by side, half width (movies only)");}
        ExportDialog(Editor *editor,bool still):
            QDialog(editor),poster(still),pixels(editor->exportSize(still)),
            lock(tr("Constrain Proportions")),buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel){
            // CQMovieLayoffSettingsDialog and CQPosterLayoffSettingsDialog ctors
            // (moviesettings.cpp:35-48, posterlayoff.cpp:199-206): fixed-size
            // title-only chrome with no close box, at least 600 wide. The x64
            // rows can need more, so the retail 600 maximum is not applied.
            setWindowFlags(Qt::Dialog|Qt::MSWindowsFixedSizeDialogHint|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
            setObjectName(still?"QPosterLayoffSettingsDialog":"QMovieLayoffSettingsDialog");
            setWindowTitle(still?tr("Export Poster..."):tr("Export Movie..."));
            setMinimumWidth(600);
            type.addItem(tr("Movie"));type.addItem(tr("Image Sequence"));
            if(!poster){
                type.addItem(tr("Sound"));type.setObjectName("ExportType");
                stereo.addItem(tr("Mono"));
                stereo.addItem(tr("Separate left and right files"));
                stereo.addItem(tr("Side by side, full width"));
                stereo.addItem(halfWidthText());
                stereo.setCurrentIndex(editor->exportStereoLayout());
            }
            preset.addItem(tr("Custom"));
            auto size=[&](const QString &name,int w,int h){
                preset.addItem(name,QSize(w,h));
                preset.setItemData(preset.count()-1,tr("%1 x %2 pixels").arg(w).arg(h),Qt::ToolTipRole);
            };
            // g_MovieDimensionOptions_Soft (moviesettings3.cpp:7-10) names and
            // order, then the x64 1440p preset. Retail lists only presets that
            // fit GetRenderResolution_2bc400; the x64 canvas renders larger
            // sizes in tiles, so every preset stays (see QT_PARITY.md).
            size("360p",640,360);size("480p",720,480);size("720p",1280,720);
            size("1080p",1920,1080);size("2160p",3840,2160);
            size("NTSC",640,480);size("PAL",768,576);size("1440p",2560,1440);
            aspect.addItem(tr("Current ratio"));
            for(QSize a:{QSize(16,9),QSize(16,10),QSize(4,3),QSize(3,2),QSize(1,1),QSize(9,16),QSize(2,3),QSize(3,4)})
                aspect.addItem(QString("%1:%2").arg(a.width()).arg(a.height()),a);
            aspect.addItem("2.39:1",QSize(239,100));
            lock.setChecked(!still || editor->posterLock);
            units.addItem(tr("Pixels"));units.addItem(tr("Inches"));
            dpi.setRange(1,65535);dpi.setValue(still?editor->exportDpi():300);dpi.setSuffix(tr(" dpi"));
            if(still && !editor->posterPixels)units.setCurrentIndex(1);
            horizontal.setKeyboardTracking(false);vertical.setKeyboardTracking(false);dpi.setKeyboardTracking(false);
            // UpdateUnits (posterlayoff.cpp:134) enables Resolution only in inches.
            dpi.setToolTip(tr("Print resolution. Choose Inches to change it; in inches it sets the pixel count."));
            for(auto field:{&pixelWidth,&pixelHeight}){field->setFixedWidth(120);field->setEnabled(false);}
            pixelWidth.setObjectName("PosterPixelWidth");pixelHeight.setObjectName("PosterPixelHeight");
            pixels=pixels.expandedTo(QSize(16,16)).boundedTo(poster?QSize(QtPosterMaxWidth,QtPosterMaxHeight):QSize(16384,16384));
            useRatio(pixels);
            // Retail Constrain Proportions always holds 16:9 (UpdateWidth and
            // UpdateHeight). The ratio list is x64; an unlisted size starts at 16:9.
            if(poster && !aspect.currentIndex())useRatio(QSize(16,9));
            // The retail accept button reads "Export Movie" or "Export Poster"
            // (moviesettings_createui.cpp:179), for Sound too.
            buttons.button(QDialogButtonBox::Ok)->setText(still?tr("Export Poster"):tr("Export Movie"));
            connect(&buttons,SIGNAL(accepted()),this,SLOT(accept()));
            connect(&buttons,SIGNAL(rejected()),this,SLOT(reject()));
            // Retail wires OnCancel to the Cancel button; Escape and the
            // close box reject without saving.
            QObject::connect(buttons.button(QDialogButtonBox::Cancel),&QAbstractButton::clicked,this,[this]{cancelClicked=true;});
            auto watch=[&](QObject *control,const char *signal,int code){
                changes.setMapping(control,code);connect(control,signal,&changes,SLOT(map()));
            };
            watch(&preset,SIGNAL(currentIndexChanged(int)),Preset);
            watch(&aspect,SIGNAL(currentIndexChanged(int)),Aspect);
            watch(&lock,SIGNAL(toggled(bool)),Lock);
            watch(&horizontal,SIGNAL(valueChanged(double)),Width);
            watch(&vertical,SIGNAL(valueChanged(double)),Height);
            watch(&units,SIGNAL(currentIndexChanged(int)),Units);
            watch(&dpi,SIGNAL(valueChanged(int)),Resolution);
            watch(&type,SIGNAL(currentIndexChanged(int)),Type);
            if(!poster)watch(&stereo,SIGNAL(currentIndexChanged(int)),Stereo);
            connect(&changes,SIGNAL(mappedInt(int)),this,SLOT(done(int)));
            done(Type);
        }
        void addSizeControls(QFormLayout &layout){
            if(!poster)layout.addRow(tr("Stereo"),&stereo);
            layout.addRow(tr("Resolution"),&preset);
            if(poster){
                auto print=new QHBoxLayout;
                print->addWidget(&units);print->addWidget(&dpi);
                layout.addRow(tr("Units"),print);
            }
            auto dimensions=new QHBoxLayout;
            dimensions->addWidget(&horizontal);dimensions->addWidget(new QLabel("x"));dimensions->addWidget(&vertical);
            layout.addRow(tr("Width x height"),dimensions);
            if(poster){
                auto counts=new QHBoxLayout;
                counts->addWidget(&pixelWidth);counts->addWidget(&pixelHeight);counts->addStretch(1);
                layout.addRow(tr("Pixel Dimensions"),counts);
            }
            auto proportions=new QHBoxLayout;
            proportions->addWidget(&lock);proportions->addWidget(&aspect);
            layout.addRow(tr("Aspect ratio"),proportions);
            layout.addRow(tr("Output"),&readout);
            layout.addRow(new QLabel(tr("Large outputs use tiled rendering. Screen-space effects may show seams.")));
        }
        void useRatio(QSize a){
            ratio=double(a.width())/a.height();
            int index=0;
            for(int i=1;i<aspect.count();++i){
                QSize r=aspect.itemData(i).toSize();
                if(r.width()*a.height()==a.width()*r.height()){index=i;break;}
            }
            aspect.setCurrentIndex(index);
        }
        // Qt 4's virtual dialog slot receives the size-control IDs from
        // the mapper. Only Accept and Reject close the dialog.
        void done(int code)override{
            if(code==Accepted || code==Rejected){QDialog::done(code);return;}
            changes.blockSignals(true);
            bool movie=!poster && type.currentIndex()==0;
            if(!poster && code==Type && type.currentIndex()!=2){
                if(!movie && stereo.count()==4){
                    if(stereo.currentIndex()==3)stereo.setCurrentIndex(2);
                    stereo.removeItem(3);
                }else if(movie && stereo.count()==3)stereo.addItem(halfWidthText());
            }
            const int mode=stereoLayout();
            // Width and height snap to this multiple for movies.
            const int multiple=sizeMultiple();
            const int codecLimit=movie?limit:16384;
            // Side by side full width doubles the encoded width.
            const int maxWidth=poster?QtPosterMaxWidth:mode==2?qMin(8192,codecLimit/2/multiple*multiple):qMin(16384,codecLimit);
            const int maxHeight=poster?QtPosterMaxHeight:qMin(16384,codecLimit);
            bool inches=poster && units.currentIndex()==1;
            double scale=inches?dpi.value():1;
            auto dimension=[](double v,int bound){return qRound(qBound(16.,v,double(bound)));};
            if(code==Preset && preset.currentIndex()>0){
                pixels=preset.itemData(preset.currentIndex()).toSize();
                useRatio(pixels);
            }
            if(code==Lock){
                useRatio(pixels);
                if(poster && !aspect.currentIndex())useRatio(QSize(16,9));
            }
            if(code==Aspect){
                if(aspect.currentIndex())useRatio(aspect.itemData(aspect.currentIndex()).toSize());
                else ratio=double(pixels.width())/pixels.height();
            }
            if(code==Width || (code==Resolution && inches))pixels.setWidth(dimension(horizontal.value()*scale,maxWidth));
            if(code==Height || (code==Resolution && inches))pixels.setHeight(dimension(vertical.value()*scale,maxHeight));
            if(lock.isChecked() && (code==Width || code==Height || code==Aspect || (code==Resolution && inches))){
                bool byHeight=code==Height;
                double k=byHeight?ratio:1./ratio;
                int major=byHeight?pixels.height():pixels.width();
                int minorLimit=byHeight?maxWidth:maxHeight;
                int minor=dimension(major*k,minorLimit);
                if(major*k<16 || major*k>minorLimit)major=dimension(minor/k,byHeight?maxHeight:maxWidth);
                if(multiple>1)minor=dimension(multiple*qRound(major*k/multiple),minorLimit);
                pixels=byHeight?QSize(minor,major):QSize(major,minor);
            }
            if(pixels.width()>maxWidth){
                pixels.setWidth(maxWidth);
                if(lock.isChecked()){
                    int h=dimension(maxWidth/ratio,maxHeight);
                    if(multiple>1)h=dimension(multiple*qRound(maxWidth/(multiple*ratio)),maxHeight);
                    pixels.setHeight(h);
                }
            }
            // A codec with a smaller frame limit (MPEG4) also bounds the height.
            if(!poster && pixels.height()>maxHeight)pixels.setHeight(maxHeight);
            if(!lock.isChecked())useRatio(pixels);
            aspect.setEnabled(lock.isChecked());
            // A Custom size edited onto a preset size stays Custom; otherwise
            // the lock below would disable the field being edited.
            const bool editing=!poster && (code==Width || code==Height || code==Aspect || code==Lock);
            if(code!=Preset && !(editing && preset.currentIndex()==0)){
                int i=preset.findData(pixels);
                preset.setCurrentIndex(qMax(0,i));
            }
            for(auto field:{&horizontal,&vertical}){
                int extent=field==&horizontal?pixels.width():pixels.height();
                field->setDecimals(inches?5:0);
                field->setRange(16./scale,(field==&horizontal?maxWidth:maxHeight)/scale);
                field->setSingleStep(inches?.1:multiple>1 && !(extent%multiple)?multiple:1);
                field->setSuffix(inches?tr(" in"):tr(" px"));
                field->setValue(extent/scale);
                // UpdateUIState (moviesettings3.cpp:21-36): the width and
                // height edits are enabled only while Resolution is Custom.
                if(!poster)field->setEnabled(preset.currentIndex()==0);
            }
            dpi.setEnabled(!poster || inches);
            pixelWidth.setText(QString::number(pixels.width()));pixelHeight.setText(QString::number(pixels.height()));
            bool valid=fits();
            QString label=tr("%1 x %2 pixels").arg(pixels.width()).arg(pixels.height());
            if(poster)label+=tr("    %1 x %2 inches at %3 dpi").arg(double(pixels.width())/dpi.value(),0,'f',2)
                .arg(double(pixels.height())/dpi.value(),0,'f',2).arg(dpi.value());
            if(mode){
                int w=pixels.width(),h=pixels.height();
                label=tr("%1 x %2 per eye").arg(w).arg(h);
                if(mode==1){
                    label+=tr("    Two outputs, %1 x %2 each").arg(w).arg(h);
                    label+=tr("\nThe same filename is used in left/ and right/.");
                    if(!movie)label+=tr("\nA single WAV goes in the selected folder if enabled.");
                }else{
                    label+=tr("    Final size %1 x %2").arg(mode==2?w*2:w).arg(h);
                    if(mode==3)label+=tr("\nEach eye is squeezed to %1 pixels wide.").arg(w/2);
                    label+=movie?tr("\nMovie order is left / right."):
                        tr("\nPNG, JPEG and PFM use left / right.\nTGA uses right / left (cross-eyed).");
                }
            }
            if(!valid)label+="\n"+alignNote();
            readout.setText(label);
            validSize=valid;buttons.button(QDialogButtonBox::Ok)->setEnabled(valid && validRange);
            changes.blockSignals(false);
        }
    };
    double sessionSettingValue(int owner,const QByteArray &name,double fallback=0.){
        FieldKey key={{},name};FieldChange f;
        if(owner==-1 || !fieldRead(owner,key,f))return fallback;
        if(f.type==4)return f.value[0]?1.:0.;
        return fieldText(f).toDouble();
    }
    bool writeSessionSetting(int owner,const QByteArray &name,int type,double value){
        if(owner==-1)return false;
        FieldKey key={{},name};FieldChange f;
        const bool exists=fieldRead(owner,key,f);
        if(exists)type=f.type;
        const QString text=type==4?(value?"true":"false"):QString::number(value,'g',9);
        // moviesettings_todoc.cpp:139-164 writes through SetSessionSetting,
        // which records no undo step (setSessionField, refinement_controls.inl).
        FieldChange before;
        return setSessionField(owner,name,type,text,key,before);
    }
    // CMovieDoc::SetSessionFramerate (moviedoc.cpp 1667): renderSettings
    // frameRate. The loaded film reads its rate once, so the session is
    // rewritten and reopened at the new rate, keeping the playhead time.
    QString setSessionFramerate(double rate){
        if(!(rate>0) || !qIsFinite(rate))return tr("Enter a positive frame rate.");
        if(movie || openRequested || take || inGame || scriptRunning || !s.film)return tr("Finish the current operation first.");
        QByteArray before,after;int privateCount=0;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            const int settings=src[0].ref("settings");
            const int render=settings<0?-1:src[settings].ref("renderSettings");
            if(render<0)return tr("This session has no render settings.");
            auto f=src[render].find("frameRate");
            if(f && f->kind!=3)return tr("This session stores its frame rate in an unsupported format.");
            SessionFile::DmxWriter out;out.import(src,before);
            const auto data=SessionFile::real(float(rate));
            if(f)out.replaceField(src,render,"frameRate",3,data);else out.set(render,"frameRate",3,data);
            after=out.encode();
        }catch(const std::exception &e){return QString::fromLocal8Bit(e.what());}
        ClipHistory::Change step;
        step.label=tr("Set Framerate");
        step.from.frame=s.frame;
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        return finishStructure(step,before,after,qRound(s.frame*rate/(s.fps>0?s.fps:rate)));
    }
    // CMovieDoc::RunRenderCommand_2a28d0, called from EndLayoff_2b5190. The
    // post render command runs first and is waited on for up to 30 seconds,
    // then the show after render command starts detached. Arguments are split
    // before substitution so paths with spaces stay one argument.
    void runPendingRenderCommands(const QString &moviePath){
        RenderCommand commands[2]={pendingRenderCommands[0],pendingRenderCommands[1]};
        pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
        const QFileInfo movieFile(moviePath);
        const QString dir=QDir::toNativeSeparators(movieFile.absolutePath());
        const QString file=QDir::toNativeSeparators(movieFile.absoluteFilePath());
        QString programs[2];QStringList arguments[2];
        for(int i=0;i<2;++i){
            if(!commands[i].use)continue;
            programs[i]=commands[i].command.trimmed();
            arguments[i]=QProcess::splitCommand(commands[i].arguments);
            for(auto &argument:arguments[i]){
                argument.replace("<CURRENT_DIRECTORY>",dir);
                argument.replace("<FULL_MOVIE_PATH>",file);
                argument.replace("<QTL_PATH>",QString());
            }
        }
        const QString afterProgram=programs[1];const QStringList afterArguments=arguments[1];
        auto launchAfter=[this,afterProgram,afterArguments,dir]{
            if(afterProgram.isEmpty())return;
            if(!QProcess::startDetached(afterProgram,afterArguments,dir))
                statusBar()->showMessage(tr("Could not start the show after render command."),8000);
        };
        if(programs[0].isEmpty()){launchAfter();return;}
        auto process=new QProcess(this);
        process->setWorkingDirectory(dir);
        process->setStandardOutputFile(QProcess::nullDevice());
        process->setStandardErrorFile(QProcess::nullDevice());
        auto next=[process,launchAfter]{
            if(process->property("renderCommandDone").toBool())return;
            process->setProperty("renderCommandDone",true);
            launchAfter();
        };
        connect(process,&QProcess::finished,this,[process,next]{next();process->deleteLater();});
        connect(process,&QProcess::errorOccurred,this,[this,process,next](QProcess::ProcessError error){
            if(error!=QProcess::FailedToStart)return;
            statusBar()->showMessage(tr("Could not start the post render command."),8000);
            next();process->deleteLater();
        });
        QTimer::singleShot(30000,process,next);
        process->start(programs[0],arguments[0]);
    }
    ExportCuts selectedMovieShots()const{
        QVector<QPair<int,int>> ranges;
        for(const auto &c:s.clips)
            if(!c.lane && !c.id.isEmpty() && timeline->clipSet.contains(c.id))
                ranges.append(qMakePair(qMax(0,c.begin),qMin(s.count,c.end)));
        std::sort(ranges.begin(),ranges.end());
        ExportCuts cuts;
        for(auto r:ranges)cuts.append(r.first,r.second);
        return cuts;
    }
    // sfm_controller_r4.cpp OnExportMovie/OnExportPoster: a dirty document
    // gets Prompt_9ab50 first. Cancel aborts; Save aborts if saving fails.
    // Unattended runs (SFM_QT_MOVIE, SFM_QT_SILENT, HDR workers) never prompt,
    // like retail -sfm_autolayoff.
    bool exportSavePrompt(){
        if(cleanProject() || !qEnvironmentVariableIsEmpty("SFM_QT_MOVIE") ||
           !qEnvironmentVariableIsEmpty("SFM_QT_SILENT") || HdrExport::worker())return true;
        const int answer=documentPrompt(false);
        if(answer==1)return false;
        if(answer==0){saveCurrent();return cleanProject();}
        return true;
    }
    void movieExportDialog(){if(exportSavePrompt())outputDialog(false);}
    void posterExportDialog(){if(exportSavePrompt())outputDialog(true);}
    void outputDialog(bool poster,bool soundOnly=false){
        pause();
        ExportDialog dialog(this,poster);
        QFormLayout layout(&dialog);
        auto &type=dialog.type;
        QLineEdit destination;destination.setObjectName("ExportFilename");
        destination.setMinimumWidth(260);
        destination.setPlaceholderText(tr("Choose a destination on export"));
        // UpdateUIFromDocument (moviesettings_fromdoc.cpp:89-104): the saved
        // filename, then the session path without its extension, then
        // elements/renders/untitled. The poster dialog (posterlayoff_load.cpp
        // 38-48) defaults to elements/renders/poster.
        auto defaultBase=[&]{
            const QDir mod(s.modPath.isEmpty()?QString("usermod"):s.modPath);
            if(poster)return mod.absoluteFilePath("elements/renders/poster");
            if(!s.file.isEmpty()){
                const QFileInfo session(s.file);
                return session.absoluteDir().filePath(session.completeBaseName());
            }
            return mod.absoluteFilePath("elements/renders/untitled");
        };
        const auto previous=poster?posterFileBase:exportFileBase;
        destination.setText(previous.trimmed().isEmpty()?QDir::toNativeSeparators(defaultBase()):previous);
        destination.setToolTip(poster?tr("Output path without an extension. Additional files use the same base name."):
            tr("Output path without an extension. Image sequences append the source frame number."));
        // CreateUI 0x154790 and posterlayoff_ui.cpp: "Output Path" or
        // "Output File" with a 26 pixel "..." button, then the Export type.
        QPushButton browse("...");browse.setAutoDefault(false);browse.setFixedWidth(26);
        browse.setToolTip(tr("Choose Output File"));
        auto fileBar=new QHBoxLayout;fileBar->addWidget(&destination,1);fileBar->addWidget(&browse);
        layout.addRow(poster?tr("Output File"):tr("Output Path"),fileBar);
        if(!poster)layout.addRow(tr("Export"),&type);
        int imageRows=layout.rowCount();
        QStackedWidget formats;
        QWidget sequencePage;
        QVBoxLayout options(&sequencePage);
        options.setContentsMargins(0,0,0,0);
        QComboBox format;
        // Hidden for OpenEXR, which stores Depth.Z itself.
        QCheckBox depthOption(tr("Write PFM depth file"));
        QWidget video;
        QVBoxLayout videoOptions(&video);videoOptions.setContentsMargins(0,0,0,0);
        QComboBox codec,videoHDR,chroma;
        codec.setObjectName("MovieCodec");
        videoHDR.setObjectName("MovieHDR");
        chroma.setObjectName("MovieChroma");
        videoHDR.addItem(tr("SDR"),8);
        videoHDR.addItem(tr("HDR10"),10);
        videoHDR.addItem(tr("HDR12"),12);
        videoHDR.setToolTip(tr("HDR uses the floating-point HDR 3 renderer and BT.2020 PQ video at 10 or 12 bits. Reference white is 203 nits."));
        chroma.addItem("4:2:0","420");chroma.addItem("4:2:2","422");
        chroma.addItem("4:4:4","444");chroma.addItem("RGB","rgb");
        chroma.setToolTip(tr("4:2:0 saves space. 4:2:2 preserves vertical color detail. 4:4:4 preserves full color resolution."));
        QStackedWidget quality;
        QList<QSpinBox*> crfs;
        videoOptions.addWidget(&codec);
        auto colorRow=new QHBoxLayout;
        colorRow->addWidget(new QLabel(tr("HDR")));colorRow->addWidget(&videoHDR,1);
        colorRow->addWidget(new QLabel(tr("Chroma")));colorRow->addWidget(&chroma,1);
        videoOptions.addLayout(colorRow);videoOptions.addWidget(&quality);
        QLabel floatNotice(tr("HDR video, EXR, PFM and depth use a separate HDR 3 renderer. Your editor stays in its current mode."));
        floatNotice.setWordWrap(true);
        // Retail order: posters list TGA, PNG, JPEG (posterlayoff_ui.cpp)
        // and image sequences PNG, JPEG, TGA, PFM (moviesettings3.cpp).
        if(poster){format.addItem(tr("TGA"),"tga");format.addItem(tr("PNG"),"png");format.addItem(tr("JPEG"),"jpeg");}
        else{format.addItem(tr("PNG"),"png");format.addItem(tr("JPEG"),"jpeg");format.addItem(tr("TGA"),"tga");}
        format.addItem(tr("PFM (HDR)"),"pfm");
        format.addItem(tr("OpenEXR (HDR)"),"exr");
        format.setObjectName("ImageFormat");
        depthOption.setObjectName("IncludeDepth");
        depthOption.setChecked(poster?posterDepth:exportWriteDepth);
        depthOption.setToolTip(tr("OpenEXR stores Depth.Z. Other formats write a separate _depth.pfm file."));
        QCheckBox keepTga(tr("Also save the original TGA"));
        keepTga.setObjectName("KeepPosterTga");keepTga.setChecked(posterTga);
        options.addWidget(&format);options.addWidget(&depthOption);
        QToolButton passButton;
        passButton.setObjectName("ExrPasses");
        passButton.setPopupMode(QToolButton::InstantPopup);
        passButton.setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        options.addWidget(&passButton);
        QMenu passMenu;
        passButton.setMenu(&passMenu);
        auto checkbox=[&](const QString &name,bool checked,const QString &tip){
            // QWidgetAction keeps the menu open for multiple selections.
            auto row=new QWidgetAction(&passMenu);
            auto box=new QCheckBox(name);
            box->setContentsMargins(9,3,12,3);
            box->setChecked(checked);
            box->setToolTip(tip);
            row->setDefaultWidget(box);
            passMenu.addAction(row);
            return box;
        };
        checkbox(tr("Beauty (RGB)"),true,tr("The usual SFM color image is always included."))->setEnabled(false);
        auto depthBox=checkbox(tr("Depth (SFM)"),depthOption.isChecked(),tr("Original accumulated shader depth in Depth.Z."));
        connect(depthBox,&QCheckBox::toggled,&depthOption,&QCheckBox::setChecked);
        connect(&depthOption,&QCheckBox::toggled,depthBox,&QCheckBox::setChecked);
        passMenu.addSeparator();
        const QStringList labels={tr("Linear beauty"),tr("Pre-bloom"),tr("Bloom"),tr("Ambient occlusion"),
            tr("World normals"),tr("Linear depth"),tr("Film overlays"),tr("Albedo")};
        const QStringList help={tr("Linear RGB after exposure and bloom, before overlays."),
            tr("Accumulated linear RGB before bloom."),tr("Add to PreBloom to reconstruct Linear."),
            tr("Visibility mask. White is unoccluded."),tr("Signed world-space XYZ."),
            tr("Forward camera distance in Source units. Empty pixels are zero."),
            tr("Premultiplied display-space RGBA, including fades."),tr("Unlit surface color for supported materials.")};
        const unsigned savedPasses=settings.value("movie/exrPasses",0).toUInt();
        QList<QCheckBox*> passes;
        for(int i=0;i<Exr::Count;++i){
            const auto note=(Exr::geometry&Exr::bit(i))?tr(" Uses a sharp mid-shutter sample."):QString();
            auto box=checkbox(labels[i],(savedPasses&Exr::bit(i))!=0,help[i]+note);
            box->setObjectName("Exr_"+QString::fromLatin1(Exr::layers[i].key));
            passes<<box;
        }
        auto passMask=[&](){
            unsigned mask=0;
            if(format.currentData()=="exr")
                for(int i=0;i<passes.size();++i)if(passes[i]->isChecked())mask|=Exr::bit(i);
            return mask;
        };
        QSpinBox pngLevel;
        pngLevel.setRange(0,9);pngLevel.setPrefix(tr("PNG compression  "));
        pngLevel.setValue(settings.value("movie/pngCompression",1).toInt());
        pngLevel.setToolTip(tr("0 stores uncompressed pixels. 1 is fast. 9 favors smaller files. All levels are lossless."));
        options.addWidget(&pngLevel);
        QComboBox precision,compression;
        precision.addItems({tr("32-bit float"),tr("16-bit half float")});
        precision.setToolTip(tr("Half precision limits values to ±65504. Depth channels always use 32-bit floats."));
        compression.addItems({tr("Uncompressed"),tr("ZIP (lossless)")});
        precision.setCurrentIndex(int(settings.value("movie/exrHalf",false).toBool()));
        compression.setCurrentIndex(int(settings.value("movie/exrZip",false).toBool()));
        QHBoxLayout exrOptions;exrOptions.addWidget(&precision);exrOptions.addWidget(&compression);
        options.addLayout(&exrOptions);
        auto refreshPasses=[&]{
            bool exr=format.currentData()=="exr";
            depthOption.setVisible(!exr);
            passButton.setVisible(exr);
            precision.setVisible(exr);compression.setVisible(exr);
            pngLevel.setVisible(!poster && format.currentData()=="png");
            int n=1+int(depthOption.isChecked());
            for(auto box:passes)n+=int(box->isChecked());
            passButton.setText(tr("EXR passes (%1)").arg(n));
        };
        connect(&format,&QComboBox::currentIndexChanged,&dialog,refreshPasses);
        connect(&depthOption,&QCheckBox::toggled,&dialog,refreshPasses);
        for(auto box:passes)connect(box,&QCheckBox::toggled,&dialog,refreshPasses);
        refreshPasses();
        if(poster)options.addWidget(&keepTga);
        auto videoEncoding=[&]{
            const int i=codec.currentIndex();
            return MovieEncoding{&movieCodecs[i],crfs[i]?crfs[i]->value():-1,false,
                                 videoHDR.currentData().toInt(),chroma.currentData().toString()};
        };
        auto updateFormats=[&]{
            QSignalBlocker a(videoHDR),b(chroma);
            auto selected=videoEncoding();
            auto supports=[&](int h,int c){
                auto trial=selected;
                trial.bits=videoHDR.itemData(h).toInt();
                trial.chroma=chroma.itemData(c).toString();
                return trial.supported();
            };
            int h=videoHDR.currentIndex(),c=chroma.currentIndex();
            // On a codec change, retain the selected chroma where possible
            // and prefer the closest supported HDR depth over an SDR reset.
            if(!supports(h,c)){
                // Prefer the chosen depth, then HDR10 for an HDR12 source,
                // then the codec's SDR default.
                for(int i:{h,h==2?1:0,0}){
                    if(supports(i,c)){h=i;break;}
                    const int defaultIndex=chroma.findData(selected.codec->defaultChroma());
                    if(supports(i,defaultIndex)){h=i;c=defaultIndex;break;}
                }
                videoHDR.setCurrentIndex(h);chroma.setCurrentIndex(c);
            }
            auto enable=[&](QComboBox &box,int i,bool ok){
                if(auto model=qobject_cast<QStandardItemModel*>(box.model())){
                    auto item=model->item(i);
                    item->setEnabled(ok);
                    item->setToolTip(ok?QString():tr("Unavailable with this codec, color format or installed FFmpeg build."));
                }
            };
            for(int i=0;i<videoHDR.count();++i)enable(videoHDR,i,supports(i,c));
            for(int i=0;i<chroma.count();++i)enable(chroma,i,supports(h,i));
        };
        if(poster){
            const auto saved=posterFormat=="JPEG" || posterFormat=="JPG"?QString("jpeg"):posterFormat.toLower();
            int index=format.findData(saved);
            format.setCurrentIndex(index<0?format.findData("tga"):index);
            layout.addRow(tr("Format"),&sequencePage);
        }else{
            QString saved=exportVideoTarget==2?"tga":exportVideoTarget==3?"pfm":
                exportVideoTarget==8?"jpeg":exportVideoTarget==100?"exr":"png";
            format.setCurrentIndex(format.findData(saved));
            for(const auto &profile:movieCodecs){
                codec.addItem(profile.label,profile.id);
                if(profile.maximum<0){
                    const QString note=profile.raw()?tr("Uncompressed, large files. CRF does not apply."):
                        profile.x264rgb()?tr("MP4 cannot hold uncompressed video, so this is lossless H.264 RGB. Some players cannot open it."):
                        tr("Cinepak uses its own quality. Width and height must be multiples of 4.");
                    auto label=new QLabel(note);label->setWordWrap(true);
                    quality.addWidget(label);
                    crfs<<nullptr;continue;
                }
                auto row=new QWidget;auto bar=new QHBoxLayout(row);bar->setContentsMargins(0,0,0,0);
                // MPEG-4 Part 2 uses a 1-31 quantizer (-q:v) instead of CRF.
                const int lowest=profile.qscale?1:0;
                auto box=new QSpinBox;box->setRange(lowest,profile.maximum);
                box->setValue(settings.value(QString("movie/crf/")+profile.id,profile.initial).toInt());
                bar->addWidget(new QLabel(profile.qscale?tr("Quantizer"):tr("CRF")));bar->addWidget(box);
                bar->addWidget(new QLabel(tr("%1-%2   Lower gives higher quality").arg(lowest).arg(profile.maximum)));
                bar->addStretch();quality.addWidget(row);crfs<<box;
            }
            connect(&codec,SIGNAL(currentIndexChanged(int)),&quality,SLOT(setCurrentIndex(int)));
            // UpdateUIFromDocument (moviesettings_fromdoc.cpp:117-124) restores
            // the session videoTarget and MovieCodec; the editor-wide choice is
            // the x64 fallback for sessions that never saved one.
            QString wanted=settings.value("movie/codec","h264").toString();
            auto codecFor=[](const QString &id)->const MovieCodec*{
                for(const auto &c:movieCodecs)if(id==c.id)return &c;
                return nullptr;
            };
            const bool sessionMovie=exportVideoTarget==1 || exportVideoTarget==7 ||
                (exportVideoTarget==6 && (exportMovieCodec>=0 || !exportCodecId.isEmpty()));
            if(sessionMovie){
                auto fits=[&](const MovieCodec *c){return c && c->videoTarget()==exportVideoTarget;};
                // x64MovieCodec names the exact profile while it still agrees
                // with MovieCodec; a session retail edited since then keeps
                // its retail id. Otherwise the first profile with the session
                // container and retail id (MPEG4 1, H.264 4, Cinepak 8,
                // Uncompressed 9) is chosen, as findData(GetMovieCodec()) does.
                const MovieCodec *exact=codecFor(exportCodecId);
                const MovieCodec *retail=nullptr;
                if(exportMovieCodec>=0)for(const auto &c:movieCodecs)
                    if(fits(&c) && c.retailCodec()==exportMovieCodec){retail=&c;break;}
                if(fits(exact) && (exportMovieCodec<0 || exact->retailCodec()==exportMovieCodec))wanted=exportCodecId;
                else if(retail)wanted=QString::fromLatin1(retail->id);
                else if(!fits(codecFor(wanted))){
                    wanted=exportVideoTarget==1?"avi":exportVideoTarget==7?"h264mov":"h264";
                }
            }
            codec.setCurrentIndex(qMax(0,codec.findData(wanted)));
            // The codec's frame size rules drive the size controls.
            auto codecSize=[&]{
                const MovieCodec &profile=movieCodecs[qMax(0,codec.currentIndex())];
                dialog.align=profile.align;dialog.limit=profile.limit;
                dialog.done(ExportDialog::Stereo);
            };
            connect(&codec,&QComboBox::currentIndexChanged,&dialog,codecSize);
            codecSize();
            videoHDR.setCurrentIndex(qMax(0,videoHDR.findData(settings.value("movie/bits",8).toInt())));
            chroma.setCurrentIndex(qMax(0,chroma.findData(settings.value("movie/chroma","420").toString())));
            for(auto field:{&codec,&videoHDR,&chroma})
                connect(field,&QComboBox::currentIndexChanged,&dialog,updateFormats);
            updateFormats();
            formats.addWidget(&video);formats.addWidget(&sequencePage);
            layout.addRow(tr("Format"),&formats);
            connect(&type,SIGNAL(currentIndexChanged(int)),&formats,SLOT(setCurrentIndex(int)));
        }
        if(!QtFloatOutputAvailable())layout.addRow(&floatNotice);
        dialog.addSizeControls(layout);
        const int imageEnd=layout.rowCount();
        auto extension=[&]()->QString{
            if(poster || type.currentIndex()==1)return format.currentData().toString();
            if(type.currentIndex()==2)return "wav";
            return QString::fromLatin1(movieCodecs[qMax(0,codec.currentIndex())].suffix);
        };
        // Length of the output extension on a name. JPEG writes .jpeg like
        // retail, but a saved or typed .jpg name is kept as is.
        auto suffixOf=[](const QString &name,const QString &ext)->int{
            if(name.endsWith("."+ext,Qt::CaseInsensitive))return int(ext.size())+1;
            if(ext=="jpeg" && name.endsWith(".jpg",Qt::CaseInsensitive))return 4;
            return 0;
        };
        // UpdateDocumentFromUI (moviesettings_todoc.cpp:81-85) runs
        // V_StripExtension on the typed name, and the layoff appends the
        // format's extension: shot.avi with MP4 selected becomes shot.mp4.
        // The output extension, and a typed .jpg for JPEG, are kept.
        auto withExtension=[&](QString name,const QString &ext)->QString{
            if(suffixOf(name,ext))return name;
            const int slash=int(qMax(name.lastIndexOf('/'),name.lastIndexOf('\\')));
            const int dot=int(name.lastIndexOf('.'));
            if(dot>slash+1)name.truncate(dot);
            return name+"."+ext;
        };
        // The filled-in path exports directly, as retail OnExport does. A
        // cleared or relative path still asks for a destination.
        bool chosen=true;
        connect(&destination,&QLineEdit::textEdited,&dialog,[&]{chosen=true;});
        // OnBrowse (moviesettings4.cpp:4-33) and OnShowSaveFileDialog
        // (posterlayoff.cpp:164-190): "Choose Output File" with the retail
        // filters, its own remembered folder (LayoffMovieExtended or
        // LayoffPoster), no overwrite prompt, and the chosen name without its
        // extension. A .tga name loses a trailing 4-digit frame number; the
        // x64 six-digit sequence number is also stripped for sequence images.
        connect(&browse,&QPushButton::clicked,&dialog,[&]{
            auto ext=extension();
            auto base=QDir::fromNativeSeparators(destination.text().trimmed());
            if(base.isEmpty())base=defaultBase();
            base=withExtension(base,ext);
            auto file=editorFilePicker(&dialog,settings,tr("Choose Output File"),base,true,
                poster?"LayoffPoster":"LayoffMovieExtended",
                poster?tr("Image Files (*.tga *.png *.jpg *.jpeg *.pfm *.exr);;All Files (*.*)"):tr("All Files (*.*)"),
                QString(),true);
            if(file.isEmpty())return;
            const QString picked=QFileInfo(file).suffix().toLower();
            const QString name=QFileInfo(file).fileName();
            if(!picked.isEmpty() && name.size()>picked.size()+1)file.chop(picked.size()+1);
            auto digits=[&](int n){
                const QString leaf=QFileInfo(file).fileName();
                if(leaf.size()<=n)return false;
                for(int i=1;i<=n;++i){const ushort c=leaf.at(leaf.size()-i).unicode();if(c<'0' || c>'9')return false;}
                return true;
            };
            const bool sequenceImage=!poster && QStringList{"png","jpeg","jpg","tga","pfm","exr"}.contains(picked);
            if(sequenceImage && digits(6))file.chop(6);
            else if(picked=="tga" && digits(4))file.chop(4);
            destination.setText(QDir::toNativeSeparators(file));chosen=true;
        });
        QStackedWidget fromTime,toTime;
        QSpinBox from,to;
        from.setRange(0,s.count-1);from.setValue(s.playIn);to.setRange(0,s.count-1);to.setValue(s.playEnd-1);
        QComboBox timeUnits;
        // CreateUI lists Seconds then Frames. The index is TimeRangeFormat.
        timeUnits.addItem(tr("Seconds"));timeUnits.addItem(tr("Frames"));
        QDoubleSpinBox fromSeconds,toSeconds;
        const double fps=s.fps>0?s.fps:1;
        for(auto field:{&fromSeconds,&toSeconds}){
            field->setDecimals(3);field->setRange(0,(s.count-1)/fps);
            field->setSingleStep(1/fps);field->setKeyboardTracking(false);
            field->setSuffix(tr(" s"));
        }
        fromSeconds.setValue(from.value()/fps);toSeconds.setValue(to.value()/fps);
        fromTime.addWidget(&fromSeconds);fromTime.addWidget(&from);
        toTime.addWidget(&toSeconds);toTime.addWidget(&to);
        connect(&timeUnits,&QComboBox::currentIndexChanged,&fromTime,&QStackedWidget::setCurrentIndex);
        connect(&timeUnits,&QComboBox::currentIndexChanged,&toTime,&QStackedWidget::setCurrentIndex);
        auto syncSeconds=[&](QSpinBox &frame,QDoubleSpinBox &seconds){
            connect(&frame,&QSpinBox::valueChanged,&dialog,[&,this](int value){
                seconds.blockSignals(true);seconds.setValue(value/fps);seconds.blockSignals(false);
            });
            connect(&seconds,&QDoubleSpinBox::valueChanged,&dialog,[&,this](double value){
                frame.setValue(qRound(qBound(0.,value*fps,double(s.count-1))));
                QSignalBlocker block(seconds);seconds.setValue(frame.value()/fps);
            });
        };
        syncSeconds(from,fromSeconds);syncSeconds(to,toSeconds);
        QComboBox duration;
        duration.setObjectName("ExportDuration");timeUnits.setObjectName("ExportTimeUnits");
        from.setObjectName("ExportFirst");to.setObjectName("ExportLast");
        duration.addItems({tr("Sequence"),tr("Selected Shots"),tr("Custom"),tr("Current Shot")});
        const ExportCuts selected=poster?ExportCuts():selectedMovieShots();
        ExportCuts cuts;
        int customFirst=from.value(),customLast=to.value();
        if(customSeconds.first>=0 && customSeconds.second>=customSeconds.first){
            auto index=[&](double t){return qRound(qBound(0.,t*fps,double(s.count-1)));};
            customFirst=index(customSeconds.first);customLast=index(customSeconds.second);
        }
        timeUnits.setCurrentIndex(exportTimeUnits==1?1:0);
        fromTime.setCurrentIndex(timeUnits.currentIndex());toTime.setCurrentIndex(timeUnits.currentIndex());
        duration.setCurrentIndex(exportDuration);
        QLabel rangeNote;rangeNote.setWordWrap(true);
        auto refreshRange=[&]{
            const int mode=duration.currentIndex();
            cuts=mode==1?selected:ExportCuts();
            int a=0,b=s.count;
            if(mode==1){
                a=cuts.spans.isEmpty()?0:cuts.spans.first().start;
                b=cuts.spans.isEmpty()?0:cuts.spans.last().end;
            }else if(mode==2){a=customFirst;b=customLast+1;}
            else if(mode==3){
                b=0;
                for(const auto &c:s.clips)if(!c.lane && s.frame>=c.begin && s.frame<c.end){
                    a=qMax(0,c.begin);b=qMin(s.count,c.end);break;
                }
            }
            fromTime.setEnabled(mode==2);toTime.setEnabled(mode==2);
            from.setValue(a);to.setValue(qMax(0,b-1));
        };
        int priorMode=duration.currentIndex();
        connect(&duration,&QComboBox::currentIndexChanged,&dialog,[&](int mode){
            if(priorMode==2){customFirst=from.value();customLast=to.value();}
            priorMode=mode;refreshRange();
        });
        // CreateUI: "Audio" for movies, "Separate WAV file" for sequences.
        // moviesettings_fromdoc.cpp:131-134 checks it from audioTarget and
        // UpdateUIState (moviesettings3.cpp:21-55) never disables it. With no
        // loadable clip the export simply carries no audio.
        QCheckBox mix(tr("Audio"));mix.setObjectName("ExportAudio");mix.setChecked(exportAudioTarget!=0);
        QStackedWidget notes;
        QLabel videoNote(tr("Audio is included in the movie when enabled."));
        QLabel sequenceNote(tr("Frame numbers use six digits, for example shot000024.png.\nAudio is saved as a separate WAV. Cancelling keeps completed frames."));
        QLabel audioNote(tr("Stereo WAV   /   44.1 kHz   /   16-bit PCM"));
        QLabel diskEstimate;diskEstimate.setWordWrap(true);
        auto range=[&](){
            if(poster)return qMakePair(s.frame,s.frame+1);
            if(duration.currentIndex()==1)return qMakePair(from.value(),cuts.stop());
            if(duration.currentIndex()==3){
                for(const auto &c:s.clips)if(!c.lane && s.frame>=c.begin && s.frame<c.end)
                    return qMakePair(qMax(0,c.begin),qMin(s.count,c.end));
                return qMakePair(0,0);
            }
            return qMakePair(from.value(),to.value()+1);
        };
        if(poster){
            layout.addRow(new QLabel(tr("Frame %1   /   Scene camera").arg(s.frame)));
            layout.addRow(tr("Files"),&diskEstimate);
            auto estimate=[&]{
                const auto ext=extension();
                const bool extra=ext=="png" || ext=="jpeg";
                keepTga.setVisible(extra);
                auto size=dialog.pixels;
                qint64 bytes=minimumExportFrameBytes(size.width(),size.height(),ext,depthOption.isChecked(),passMask(),precision.currentIndex()==1,compression.currentIndex()==1);
                QStringList files{"."+ext};
                if(extra && keepTga.isChecked()){files<<".tga";bytes+=qint64(size.width())*size.height()*3+18;}
                if(depthOption.isChecked() && ext!="exr")files<<"_depth.pfm";
                QString info=files.join("  +  ");
                if(bytes)info+=tr("    At least %1").arg(QLocale().formattedDataSize(bytes));
                const qint64 buffers=posterBufferBytes(size.width(),size.height(),ext,depthOption.isChecked(),passMask());
                info+=tr("\nImage buffers need %1 plus rendering and encoding memory.").arg(QLocale().formattedDataSize(buffers));
                diskEstimate.setText(info);
            };
            for(auto box:{&format,&precision,&compression,&dialog.preset,&dialog.aspect,&dialog.units})
                connect(box,&QComboBox::currentIndexChanged,&dialog,estimate);
            for(auto box:{&keepTga,&depthOption,&dialog.lock})connect(box,&QCheckBox::toggled,&dialog,estimate);
            for(auto box:passes)connect(box,&QCheckBox::toggled,&dialog,estimate);
            for(auto field:{&dialog.horizontal,&dialog.vertical})connect(field,&QDoubleSpinBox::valueChanged,&dialog,estimate);
            connect(&dialog.dpi,&QSpinBox::valueChanged,&dialog,estimate);
            estimate();
        }
        else{
            auto timeBar=new QHBoxLayout;
            timeBar->addWidget(&duration,1);timeBar->addWidget(&timeUnits);
            layout.addRow(tr("Duration"),timeBar);
            layout.addRow(tr("Start"),&fromTime);layout.addRow(tr("End (inclusive)"),&toTime);
            layout.addRow(&rangeNote);layout.addRow(&mix);
            refreshRange();
            int missing=0;
            for(const auto &clip:s.clips)if(clip.lane && !clip.wave.isEmpty() && !waves.contains(clip.wave))++missing;
            if(missing)layout.addRow(new QLabel(tr("Missing or unsupported audio clips in session: %1").arg(missing)));
            notes.addWidget(&videoNote);notes.addWidget(&sequenceNote);notes.addWidget(&audioNote);layout.addRow(&notes);
            connect(&type,SIGNAL(currentIndexChanged(int)),&notes,SLOT(setCurrentIndex(int)));
            layout.addRow(tr("Disk space"),&diskEstimate);
            auto changeType=[&](int target){
                bool sound=target==2;
                for(int row=imageRows;row<imageEnd;++row)layout.setRowVisible(row,!sound);
                layout.setRowVisible(&mix,!sound);
                mix.setText(target==1?tr("Separate WAV file"):tr("Audio"));
                // Retail keeps "Export Movie..." and the "Export Movie" button
                // for every export type, Sound included.
                dialog.adjustSize();
            };
            connect(&type,&QComboBox::currentIndexChanged,&dialog,changeType);
            auto showEstimate=[&]{
                const bool sequence=type.currentIndex()==1;
                const MovieCodec &profile=movieCodecs[qMax(0,codec.currentIndex())];
                // Only rawvideo has a known size ("avi" sizes 3 bytes a pixel);
                // AVI movies, Cinepak included, carry PCM audio.
                const QString suffix=sequence?format.currentData().toString():profile.raw()?QString("avi"):QString();
                const bool pcmAudio=!sequence && QString(profile.suffix)=="avi";
                auto [first,stop]=range();
                const int frames=qMax(0,stop-first);
                const bool sound=type.currentIndex()==2;
                QString summary;
                if(!frames)summary=duration.currentIndex()==1?tr("Select shots in the Clip Editor before exporting."):tr("No frames in range.");
                else if(sound){
                    summary=tr("%1 s   /   %2 frames").arg(frames/fps,0,'f',3).arg(frames);
                    if(cuts.spans.size()>1)summary+=tr("   /   Gaps skipped");
                }else{
                    summary=tr("%1 frames at %2 fps   /   Scene camera").arg(frames).arg(fps);
                    if(cuts.spans.size()>1)summary+=sequence?
                        tr("\nGaps are skipped. Image filenames keep source numbers."):tr("\nGaps are skipped.");
                }
                rangeNote.setText(summary);
                const auto pcmBytes=4*(PreviewMix::frameSample(stop)-PreviewMix::frameSample(first));
                dialog.validRange=frames>0 && (!sound || (!waves.isEmpty() && pcmBytes<=0xffffffffLL-36));
                dialog.buttons.button(QDialogButtonBox::Ok)->setEnabled(dialog.validSize && dialog.validRange);
                if(!frames){diskEstimate.setText(tr("Choose a frame range."));return;}
                if(sound){
                    diskEstimate.setText(waves.isEmpty()?tr("No audio clips could be loaded."):
                        !dialog.validRange?tr("Shorten the range to fit a 4 GiB WAV."):
                        tr("%1   /   Track and clip mutes apply. Preview mute is ignored.").arg(QLocale().formattedDataSize(44+pcmBytes)));
                    return;
                }
                const int stereo=dialog.stereoLayout();
                const int w=dialog.pixels.width(),h=dialog.pixels.height();
                const qint64 payload=minimumExportFrameBytes(w,h,suffix,sequence && depthOption.isChecked(),sequence?passMask():0,precision.currentIndex()==1,compression.currentIndex()==1)*
                    frames*(stereo==1 || stereo==2?2:1);
                const qint64 audio=mix.isChecked() && !waves.isEmpty()?4*(PreviewMix::frameSample(stop)-PreviewMix::frameSample(first)):0;
                const qint64 output=payload+(sequence?audio:pcmAudio?audio*(stereo==1?2:1):0);
                diskEstimate.setText(output?
                    tr("At least %1 in the output folder.").arg(QLocale().formattedDataSize(output)):
                    tr("Compressed output size depends on the scene and quality."));
            };
            for(auto box:{&duration,&type,&format,&precision,&compression,&codec,&dialog.stereo,&dialog.preset,&dialog.aspect})
                connect(box,&QComboBox::currentIndexChanged,&dialog,showEstimate);
            for(auto box:{&mix,&depthOption,&dialog.lock})connect(box,&QCheckBox::toggled,&dialog,showEstimate);
            for(auto box:passes)connect(box,&QCheckBox::toggled,&dialog,showEstimate);
            for(auto field:{&from,&to})connect(field,&QSpinBox::valueChanged,&dialog,showEstimate);
            for(auto field:{&dialog.horizontal,&dialog.vertical})
                connect(field,&QDoubleSpinBox::valueChanged,&dialog,showEstimate);
            bool images=exportVideoTarget==2 || exportVideoTarget==3 || exportVideoTarget==5 || exportVideoTarget==8 || exportVideoTarget==100;
            type.setCurrentIndex(soundOnly || (exportVideoTarget==0 && exportAudioTarget==2)?2:images?1:0);
            showEstimate();
        }
        // CQMovieLayoffSettingsDialog::CreateUI 0x154790: "More Options >>>"
        // reveals the Render Settings, Draw Entities, Layoff Settings and
        // Post-Render Commands tabs. The widgets belong to the dialog.
        QPushButton *moreButton=nullptr;
        QTabWidget *more=nullptr;
        QCheckBox *refine=nullptr,*refineDof=nullptr,*refineBlur=nullptr,*refineAa=nullptr;
        QCheckBox *occlusion=nullptr,*occlusionShow=nullptr,*shotOverlay=nullptr,*overrideShutter=nullptr,*clearDecals=nullptr,*overrideRate=nullptr;
        // The overlay box's opening state; an untouched box is not saved on Cancel.
        bool initialShotOverlay=false,cancelling=false;
            QLineEdit *rateEdit=nullptr;
        QComboBox *dofSamples=nullptr,*blurSamples=nullptr,*occlusionMode=nullptr;
        QLineEdit *shutterEdit=nullptr;
        QString initialShutter;
        QList<QPair<QCheckBox*,int>> gameFlags,toolFlags;
        QCheckBox *useCommand[2]={};
        QLineEdit *commandEdit[2]={},*argumentEdit[2]={};
        if(!poster){
            readExportSizes();
            more=new QTabWidget(&dialog);more->setDocumentMode(true);more->setObjectName("MoreOptionsTabs");
            auto separator=[](QGridLayout *grid,int row,int span){
                auto line=new QFrame;line->setFrameShape(QFrame::HLine);line->setFrameShadow(QFrame::Sunken);
                grid->addWidget(line,row,0,1,span);
            };
            auto page=[](QGridLayout *&grid){
                auto widget=new QWidget;grid=new QGridLayout(widget);
                grid->setContentsMargins(6,6,6,6);grid->setAlignment(Qt::AlignTop);
                return widget;
            };
            // CreateQualityPanel_150fe0
            QGridLayout *qualityGrid;auto qualityPage=page(qualityGrid);
            refine=new QCheckBox(tr("Progressive Refinement"));
            refine->setChecked(sessionSettingValue(progressiveHandle,"on")!=0);
            qualityGrid->addWidget(refine,0,0);
            QList<QWidget*> refineWidgets;
            auto samples=[&](int row,const QString &label,const QByteArray &key,int levels,QCheckBox *&box,QComboBox *&combo){
                // UpdateUIFromDocument 0x156920: Motion Blur and both
                // overrides read through IsSessionMotionBlurEnabled and
                // SessionOverride*Quality, which also require "on".
                const bool on=sessionSettingValue(progressiveHandle,"on")!=0;
                box=new QCheckBox(label);
                box->setChecked((on || key!="MotionBlur") && sessionSettingValue(progressiveHandle,"use"+key)!=0);
                auto count=new QLabel(tr("# Samples"));
                combo=new QComboBox;combo->addItem(tr("Use Camera Settings"));
                for(int i=0;i<levels;++i)combo->addItem(tr("%1 (override)").arg(8<<i));
                const QByteArray prop="override"+key+"Quality";
                if(on && sessionSettingValue(progressiveHandle,prop)!=0)
                    combo->setCurrentIndex(1+qBound(0,int(sessionSettingValue(progressiveHandle,prop+"Value")),levels-1));
                qualityGrid->addWidget(box,row,1);qualityGrid->addWidget(count,row,2);qualityGrid->addWidget(combo,row,3);
                refineWidgets<<box<<count<<combo;
            };
            samples(0,tr("Depth Of Field"),"DepthOfField",8,refineDof,dofSamples);
            samples(1,tr("Motion Blur"),"MotionBlur",6,refineBlur,blurSamples);
            refineAa=new QCheckBox(tr("Subpixel Jitter Antialiasing"));
            refineAa->setChecked(sessionSettingValue(progressiveHandle,"useAntialiasing")!=0);
            qualityGrid->addWidget(refineAa,2,1,1,3);refineWidgets<<refineAa;
            separator(qualityGrid,3,5);
            occlusion=new QCheckBox(tr("Ambient Occlusion"));
            qualityGrid->addWidget(occlusion,4,0);
            auto occlusionRow=new QHBoxLayout;
            occlusionShow=new QCheckBox(tr("Show"));
            occlusionMode=new QComboBox;occlusionMode->setMinimumWidth(100);
            occlusionMode->addItem(tr("AO Only"),1);occlusionMode->addItem(tr("Outline Only"),2);occlusionMode->addItem(tr("AO & Outline"),3);
            occlusionRow->addWidget(occlusionShow);occlusionRow->addWidget(occlusionMode);occlusionRow->addStretch(1);
            qualityGrid->addLayout(occlusionRow,4,1,1,3);
            qualityGrid->setColumnStretch(4,1);
            const int occlusionValue=int(sessionSettingValue(renderHandle,"ambientOcclusionMode",1));
            occlusion->setChecked(occlusionValue!=0);
            occlusionShow->setChecked(sessionSettingValue(renderHandle,"showAmbientOcclusion")!=0);
            occlusionMode->setCurrentIndex(occlusionValue==0?1:qMax(0,occlusionMode->findData(occlusionValue)));
            // UpdateUIState: the progressive and occlusion checks gate their rows.
            auto qualityState=[=]{
                for(auto widget:refineWidgets)widget->setEnabled(refine->isChecked());
                occlusionShow->setEnabled(occlusion->isChecked());occlusionMode->setEnabled(occlusion->isChecked());
            };
            connect(refine,&QCheckBox::toggled,&dialog,qualityState);
            connect(occlusion,&QCheckBox::toggled,&dialog,qualityState);
            qualityState();
            for(QWidget *widget:std::initializer_list<QWidget*>{refine,refineDof,refineBlur,refineAa,dofSamples,blurSamples})
                if(progressiveHandle==-1)widget->setEnabled(false);
            // Retail moviesettings_qualityui.cpp / moviesettings3.cpp:46-47 gate the
            // AO rows only on the AO check; float HDR is a render-time test.
            if(renderHandle==-1)
                for(QWidget *widget:std::initializer_list<QWidget*>{occlusion,occlusionShow,occlusionMode})widget->setEnabled(false);
            else if(!occlusionSupported)
                occlusion->setToolTip(tr("Saved with the session. The renderer draws ambient occlusion only with floating-point HDR (start the Qt editor with --hdr 3)."));
            // CreateRenderFlagsPanel_151ff0
            QGridLayout *flagGrid;auto flags=page(flagGrid);
            const int gameMask=int(sessionSettingValue(renderHandle,"drawGameRenderablesMask",0xd8));
            const int toolMask=int(sessionSettingValue(renderHandle,"drawToolRenderablesMask",15));
            flagGrid->addWidget(new QLabel(tr("Draw Game Entities")),0,0);
            const QPair<QString,int> gameItems[]={{tr("Players"),1},{tr("NPCs"),2},{tr("World Static Props"),0x80},
                {tr("World Brush Models"),0x40},{tr("Ropes"),8},{tr("Beams"),0x10},{tr("Particles"),0x20},{tr("Other Entities"),4}};
            int row=0;
            for(const auto &item:gameItems){
                auto box=new QCheckBox(item.first);box->setChecked((gameMask&item.second)!=0);
                flagGrid->addWidget(box,row++,1);gameFlags<<qMakePair(box,item.second);
            }
            flagGrid->addWidget(new QLabel(tr("Draw Recorded Elements")),0,2);
            const QPair<QString,int> toolItems[]={{tr("Models"),1},{tr("Effects"),2},{tr("Particles"),4},{tr("Lights"),8}};
            row=0;
            for(const auto &item:toolItems){
                auto box=new QCheckBox(item.first);box->setChecked((toolMask&item.second)!=0);
                flagGrid->addWidget(box,row++,3);toolFlags<<qMakePair(box,item.second);
            }
            flagGrid->setColumnStretch(4,1);
            flags->setEnabled(renderHandle!=-1);
            // CreateAdvancedPanel_1528b0
            QGridLayout *layoffGrid;auto layoff=page(layoffGrid);
            // moviesettings_fromdoc.cpp:209 reads renderSettings showShotIDOverlay.
            // The viewport toggle is not saved yet, so either one checks it.
            shotOverlay=new QCheckBox(tr("Show Shot ID Overlay"));
            shotOverlay->setChecked(showShotIdOverlay || sessionSettingValue(renderHandle,"showShotIDOverlay")!=0);
            initialShotOverlay=shotOverlay->isChecked();
            layoffGrid->addWidget(shotOverlay,0,1);
            separator(layoffGrid,1,5);
            // StartLayoff sends r_cleardecals when SessionMovieClearDecals is set.
            clearDecals=new QCheckBox(tr("Clear Decals At Start Of Layoff"));
            clearDecals->setChecked(exportClearDecals);
            clearDecals->setToolTip(tr("A movie that several processes export together always starts without decals."));
            layoffGrid->addWidget(clearDecals,2,1);
            separator(layoffGrid,3,5);
            layoffGrid->addWidget(new QLabel(tr("Framerate")),4,0);
            auto rateRow=new QHBoxLayout;
            // CQLayoffMovieDialog::accept: a positive override becomes the
            // session frame rate (SetSessionFramerate) before the layoff.
            overrideRate=new QCheckBox(tr("Override Frame Rate"));overrideRate->setMinimumWidth(140);
            rateEdit=new QLineEdit(QString::number(s.fps,'f',3));
            rateEdit->setValidator(new QDoubleValidator(1,1000,3,rateEdit));
            rateEdit->setEnabled(false);
            connect(overrideRate,&QCheckBox::toggled,rateEdit,&QWidget::setEnabled);
            if(renderHandle==-1)overrideRate->setEnabled(false);
            rateRow->addWidget(overrideRate);rateRow->addWidget(rateEdit);rateRow->addStretch(1);
            layoffGrid->addLayout(rateRow,4,1);
            auto shutterRow=new QHBoxLayout;
            overrideShutter=new QCheckBox(tr("Override Shutter Speed"));overrideShutter->setMinimumWidth(140);
            overrideShutter->setChecked(sessionSettingValue(progressiveHandle,"overrideShutterSpeed")!=0);
            // SessionOverrideShutterSpeedValue defaults to half a frame.
            initialShutter=QString::number(sessionSettingValue(progressiveHandle,"overrideShutterSpeedValue",.5/fps),'f',3);
            shutterEdit=new QLineEdit(initialShutter);
            shutterEdit->setValidator(new QDoubleValidator(0,100,6,shutterEdit));
            shutterEdit->setEnabled(overrideShutter->isChecked());
            connect(overrideShutter,&QCheckBox::toggled,shutterEdit,&QWidget::setEnabled);
            overrideShutter->setEnabled(progressiveHandle!=-1);
            if(progressiveHandle==-1)shutterEdit->setEnabled(false);
            shutterRow->addWidget(overrideShutter);shutterRow->addWidget(shutterEdit);shutterRow->addStretch(1);
            layoffGrid->addLayout(shutterRow,5,1);
            // The retail stereoscopic flags (rows 6-9). They edit the x64
            // Stereo layout combo, which holds the stereoscopic,
            // stereoSingleFile and stereoSquashed state for the export.
            separator(layoffGrid,6,5);
            layoffGrid->addWidget(new QLabel(tr("Stereoscopic")),7,0);
            auto renderStereo=new QCheckBox(tr("Render Stereoscopic"));
            auto singleFile=new QCheckBox(tr("Single File (side by side)"));
            auto halfWidth=new QCheckBox(tr("Half Width (Movie only)"));
            renderStereo->setObjectName("RenderStereoscopic");singleFile->setObjectName("StereoSingleFile");
            halfWidth->setObjectName("StereoHalfWidth");
            layoffGrid->addWidget(renderStereo,7,1);layoffGrid->addWidget(singleFile,8,1);layoffGrid->addWidget(halfWidth,9,1);
            auto &stereoCombo=dialog.stereo;
            const int layout0=stereoCombo.currentIndex();
            renderStereo->setChecked(layout0>0);singleFile->setChecked(layout0>=2);halfWidth->setChecked(layout0==3);
            auto fromLayout=[=,&stereoCombo,&dialog]{
                const int i=stereoCombo.currentIndex();
                QSignalBlocker a(renderStereo),b(singleFile),c(halfWidth);
                renderStereo->setChecked(i>0);
                // Keep the other flags when stereo is off, and the half
                // width flag for sequences, like the separate retail checks.
                // done(Type) drops index 3 to 2 while the type already reads
                // Image Sequence and the combo still has 4 items: skip that.
                if(i>0)singleFile->setChecked(i>=2);
                if(i>=2 && stereoCombo.count()==4 && dialog.type.currentIndex()!=1)halfWidth->setChecked(i==3);
            };
            auto toLayout=[=,&stereoCombo]{
                const int i=!renderStereo->isChecked()?0:!singleFile->isChecked()?1:
                    halfWidth->isChecked() && stereoCombo.count()==4?3:2;
                if(stereoCombo.currentIndex()!=i)stereoCombo.setCurrentIndex(i);
                else fromLayout();
            };
            connect(&stereoCombo,&QComboBox::currentIndexChanged,&dialog,fromLayout);
            for(auto box:{renderStereo,singleFile,halfWidth})connect(box,&QCheckBox::toggled,&dialog,toLayout);
            // Returning to Movie restores the half width layout.
            connect(&dialog.type,&QComboBox::currentIndexChanged,&dialog,toLayout);
            layoffGrid->setColumnStretch(4,1);
            // CreatePostRenderPanel_1505c0. The obsolete QuickTime QTL row is omitted.
            QGridLayout *postGrid;auto post=page(postGrid);
            for(int i=0;i<2;++i){
                const int line=i*3;
                if(i)separator(postGrid,line-1,3);
                useCommand[i]=new QCheckBox;useCommand[i]->setChecked(renderCommands[i].use);
                commandEdit[i]=new QLineEdit(renderCommands[i].command);
                argumentEdit[i]=new QLineEdit(renderCommands[i].arguments);
                postGrid->addWidget(useCommand[i],line,0);
                postGrid->addWidget(new QLabel(i?tr("Show After Render Command"):tr("Post Render Command")),line,1);
                postGrid->addWidget(commandEdit[i],line,2);
                postGrid->addWidget(new QLabel(i?tr("Show After Render Arguments"):tr("Post Render Arguments")),line+1,1);
                postGrid->addWidget(argumentEdit[i],line+1,2);
                commandEdit[i]->setEnabled(useCommand[i]->isChecked());argumentEdit[i]->setEnabled(useCommand[i]->isChecked());
                connect(useCommand[i],&QCheckBox::toggled,commandEdit[i],&QWidget::setEnabled);
                connect(useCommand[i],&QCheckBox::toggled,argumentEdit[i],&QWidget::setEnabled);
            }
            auto postNote=new QLabel(tr("Arguments may use <CURRENT_DIRECTORY> and <FULL_MOVIE_PATH>. "
                "Commands run only after an export you start here finishes, and you confirm them before rendering."));
            postNote->setTextFormat(Qt::PlainText);postNote->setWordWrap(true);
            postGrid->addWidget(postNote,6,0,1,3);
            postGrid->setColumnStretch(2,1);
            more->addTab(qualityPage,tr("Render Settings"));
            more->addTab(flags,tr("Draw Entities"));
            more->addTab(layoff,tr("Layoff Settings"));
            more->addTab(post,tr("Post-Render Commands"));
            more->setMinimumSize(250,200);
            layout.addRow(more);
            layout.setRowVisible(more,false);
            moreButton=new QPushButton(tr("More Options >>>"));
            moreButton->setObjectName("MoreOptions");moreButton->setAutoDefault(false);
            connect(moreButton,&QPushButton::clicked,&dialog,[&]{
                // OnMoreOptions
                const bool show=!more->isVisible();
                layout.setRowVisible(more,show);
                moreButton->setText(show?tr("Less Options <<<"):tr("More Options >>>"));
                dialog.adjustSize();
            });
            auto lower=new QHBoxLayout;
            lower->addWidget(moreButton);lower->addStretch(1);lower->addWidget(&dialog.buttons);
            layout.addRow(lower);
        }else layout.addRow(&dialog.buttons);
        // UpdateDocumentFromUI for the More Options tabs, with no undo step
        // (SetSessionSetting's CDisableUndoScopeGuard); a changed setting
        // still marks the document modified. Export and Cancel both run it;
        // the frame-rate override is reported back and the post-render
        // commands are only armed by Export.
        auto keepMoreOptions=[&](bool &rateChanged,double &newRate){
            if(!more)return;
            bool ok=true;
            auto set=[&](int owner,const QByteArray &name,int type,double value,double fallback){
                if(owner==-1 || value==sessionSettingValue(owner,name,fallback))return;
                ok=writeSessionSetting(owner,name,type,value) && ok;
            };
            if(progressiveHandle!=-1){
                set(progressiveHandle,"on",4,refine->isChecked(),0);
                auto samples=[&](const QByteArray &key,QCheckBox *box,QComboBox *combo){
                    set(progressiveHandle,"use"+key,4,box->isChecked(),0);
                    const QByteArray prop="override"+key+"Quality";
                    const int choice=combo->currentIndex();
                    set(progressiveHandle,prop,4,choice>0,0);
                    if(choice>0)set(progressiveHandle,prop+"Value",2,choice-1,0);
                };
                samples("DepthOfField",refineDof,dofSamples);
                samples("MotionBlur",refineBlur,blurSamples);
                set(progressiveHandle,"useAntialiasing",4,refineAa->isChecked(),0);
                set(progressiveHandle,"overrideShutterSpeed",4,overrideShutter->isChecked(),0);
                if(overrideShutter->isChecked() && (shutterEdit->text()!=initialShutter || sessionSettingValue(progressiveHandle,"overrideShutterSpeedValue",-1)<0)){
                    bool valid=false;
                    double value=shutterEdit->text().toDouble(&valid);
                    if(!valid)value=QLocale().toDouble(shutterEdit->text(),&valid);
                    if(valid && value>0 && qIsFinite(value))set(progressiveHandle,"overrideShutterSpeedValue",3,value,-1);
                }
            }
            if(renderHandle!=-1){
                set(renderHandle,"ambientOcclusionMode",2,occlusion->isChecked()?occlusionMode->currentData().toInt():0,1);
                set(renderHandle,"showAmbientOcclusion",2,occlusionShow->isChecked(),0);
                int game=0,tool=0;
                for(const auto &flag:gameFlags)if(flag.first->isChecked())game|=flag.second;
                for(const auto &flag:toolFlags)if(flag.first->isChecked())tool|=flag.second;
                set(renderHandle,"drawGameRenderablesMask",2,game,0xd8);
                set(renderHandle,"drawToolRenderablesMask",2,tool,15);
                // moviesettings_todoc.cpp:153 SetSessionShowShotIDOverlay.
                if(!cancelling || shotOverlay->isChecked()!=initialShotOverlay)
                    set(renderHandle,"showShotIDOverlay",4,shotOverlay->isChecked(),0);
                if(overrideRate->isChecked()){
                    bool valid=false;
                    double rate=rateEdit->text().toDouble(&valid);
                    if(!valid)rate=QLocale().toDouble(rateEdit->text(),&valid);
                    if(valid && rate>0 && qIsFinite(rate) && qAbs(rate-s.fps)>1e-4){newRate=rate;rateChanged=true;}
                }
            }
            exportClearDecals=clearDecals->isChecked();
            if(!ok)statusBar()->showMessage(tr("Some movie settings could not be changed."),6000);
            if((!cancelling || shotOverlay->isChecked()!=initialShotOverlay) &&
               shotIdAction->isChecked()!=shotOverlay->isChecked())shotIdAction->setChecked(shotOverlay->isChecked());
            for(int i=0;i<2;++i){
                RenderCommand next{useCommand[i]->isChecked(),commandEdit[i]->text().trimmed(),argumentEdit[i]->text()};
                if(next.use!=renderCommands[i].use || next.command!=renderCommands[i].command || next.arguments!=renderCommands[i].arguments)
                    renderCommandsChosen=true;
                renderCommands[i]=next;
            }
        };
        // The output choices kept for the next session save.
        auto keepChoices=[&](const QString &base,const QString &ext,bool audioOnly,bool depth){
            if(poster){
                posterFileBase=base;posterFormat=ext=="jpeg"?"JPEG":ext.toUpper();
                posterDepth=depth;posterTga=keepTga.isChecked();
                posterLock=dialog.lock.isChecked();posterPixels=dialog.units.currentIndex()==0;
                posterOptionsChosen=true;
            }else{
                exportFileBase=base;
                exportAudioTarget=audioOnly?2:!mix.isChecked()?0:ext=="avi"?1:2;
                exportDuration=duration.currentIndex();
                exportTimeUnits=timeUnits.currentIndex()==1?1:0;
                if(exportDuration>=2){
                    customSeconds=qMakePair(from.value()/fps,to.value()/fps);
                    customRangeChosen=true;
                }
                exportRangeChosen=true;
            }
        };
        // OnCancel (moviesettings.cpp:29-33, posterlayoff.cpp:14-18) saves
        // the dialog to the session without rendering or changing the rate.
        auto keepCancelled=[&]{
            const bool audioOnly=!poster && type.currentIndex()==2;
            const bool sequence=!poster && type.currentIndex()==1;
            const bool depth=(sequence || poster) && depthOption.isChecked();
            const QString ext=extension();
            const QString typed=QDir::fromNativeSeparators(destination.text().trimmed());
            const QString named=typed.isEmpty()?typed:withExtension(typed,ext);
            const QString base=typed.isEmpty()?(poster?posterFileBase:exportFileBase):
                QDir::toNativeSeparators(named.left(named.size()-suffixOf(named,ext)));
            bool rateChanged=false;double newRate=0;
            cancelling=true;
            keepMoreOptions(rateChanged,newRate);
            const MovieCodec &profile=movieCodecs[qMax(0,codec.currentIndex())];
            const int target=poster || audioOnly?0:!sequence?profile.videoTarget():
                ext=="tga"?2:ext=="pfm"?3:ext=="exr"?100:ext=="jpeg" || ext=="jpg"?8:5;
            rememberExportSize(poster,dialog.pixels.width(),dialog.pixels.height(),poster?dialog.dpi.value():0,
                               dialog.stereoLayout(),target,depth);
            if(!poster && !sequence && !audioOnly){
                exportCodecId=QString::fromLatin1(profile.id);exportMovieCodec=profile.retailCodec();
            }
            keepChoices(base,ext,audioOnly,depth);
        };
        int first,stop;
        for(;;){
            dialog.cancelClicked=false;
            if(dialog.exec()!=QDialog::Accepted){
                if(dialog.cancelClicked)keepCancelled();
                return;
            }
            if(!dialog.fits()){
                QMessageBox::warning(this,dialog.windowTitle(),dialog.alignNote());continue;
            }
            if(!poster && type.currentIndex()==0 && !videoEncoding().supported()){
                QMessageBox::warning(this,dialog.windowTitle(),tr("The selected codec and color format are unavailable in FFmpeg."));continue;
            }
            const auto span=range();first=span.first;stop=span.second;
            if(stop>first)break;
            QMessageBox::warning(this,dialog.windowTitle(),tr("Select a nonempty frame range."));
        }
        const bool audioOnly=!poster && type.currentIndex()==2;
        const bool sequence=!poster && type.currentIndex()==1;
        const bool depth=(sequence || poster) && depthOption.isChecked();
        // The session keeps audioTarget from the box; nothing loaded, no audio.
        const bool withAudio=mix.isChecked() && !waves.isEmpty();
        MovieEncoding encoding;
        encoding.keepTga=poster && keepTga.isChecked();
        if(!sequence && !poster && !audioOnly){
            encoding=videoEncoding();
        }
        const QString ext=extension();
        if(ext=="exr"){
            encoding.exrPasses=passMask();
            encoding.exrHalf=precision.currentIndex()==1;
            encoding.exrZip=compression.currentIndex()==1;
        }
        if(sequence && ext=="png")encoding.pngCompression=pngLevel.value();
        const QString pattern=ext=="jpeg"?QString("jpeg *.jpg"):ext;
        const QString filter=audioOnly?tr("Wave audio (*.wav)"):poster?tr("%1 image (*.%2)").arg(format.currentText(),pattern):
            sequence?tr("%1 sequence (*.%2)").arg(format.currentText(),pattern):tr("%1 (*.%2)").arg(codec.currentText(),ext);
        QString path=QDir::fromNativeSeparators(destination.text().trimmed());
        bool ask=!chosen || !QDir::isAbsolutePath(path);
        if(path.isEmpty())path=defaultBase();
        path=withExtension(path,ext);
        // The retail default creates elements/renders (CreateDirHierarchy).
        const QString renders=QFileInfo(defaultBase()).absolutePath();
        // Without a mod, the usermod default would resolve against the
        // working directory, so that destination is asked for instead.
        if(s.modPath.isEmpty() && (poster || s.file.isEmpty()) &&
           QFileInfo(path).absolutePath().compare(renders,Qt::CaseInsensitive)==0)ask=true;
        if(!ask && QFileInfo(path).absolutePath().compare(renders,Qt::CaseInsensitive)==0)QDir().mkpath(renders);
        QStringList replace;
        for(;;){
            if(ask)path=QFileDialog::getSaveFileName(this,sequence?tr("Choose Image Sequence Base Name"):dialog.windowTitle(),
                path,filter,0,QFileDialog::DontConfirmOverwrite);
            ask=true;
            if(path.isEmpty())return;
            path=withExtension(path,ext);
            // OnExport (moviesettings_export.cpp:107-109, poster onexport.cpp:52-54)
            // creates the output folder hierarchy before the layoff starts.
            if(QDir::isAbsolutePath(path))QDir().mkpath(QFileInfo(path).absolutePath());
            // LayoffMovie 0x2b3100 (layoffposter.cpp:307): existing outputs
            // get one File Exists question. No abandons the export; Yes
            // lets the writer replace each one as its new file is written.
            auto confirm=[&]{
                return QMessageBox::question(this,tr("File Exists"),tr("This will overwrite an existing layoff. Continue?"),
                                             QMessageBox::Yes|QMessageBox::No)==QMessageBox::Yes;
            };
            replace.clear();
            if(audioOnly){
                if(!QFile::exists(path))break;
                if(!confirm())return;
                replace<<path;
                break;
            }
            QString error;
            QStringList existing;
            auto check=[&](const QString &file,bool audio)->QString{
                if(sequence || poster)return ImageSequence(file,poster,0,encoding.keepTga).check(first,stop,!poster && audio,depth,cuts,&existing);
                if(QFile::exists(file))existing<<file;
                return {};
            };
            if(dialog.stereoLayout()==1){
                // The root filename is a template only. No movie or frames
                // are written there, and new eye folders are made by the writer.
                QFileInfo base(path);
                for(const char *eye:{"left","right"}){
                    QFileInfo folder(base.absoluteDir().filePath(eye));
                    if(!folder.exists() && !folder.isSymLink())continue;
                    if(!folder.isDir())error=tr("An eye folder is blocked by a file.\n%1").arg(folder.filePath());
                    else error=check(QDir(folder.filePath()).filePath(base.fileName()),false);
                    if(!error.isEmpty())break;
                }
                if(error.isEmpty() && sequence && withAudio){
                    QString wav=ImageSequence(path,false,0).sound();
                    if(QFile::exists(wav))existing<<wav;
                }
            }else error=check(path,withAudio);
            if(error.isEmpty() && existing.isEmpty())break;
            if(error.isEmpty()){
                // Poster OnExport (onexport.cpp:30-62) and LayoffPoster_2b3910
                // replace existing files without asking; only LayoffMovie asks.
                if(!poster && !confirm())return;
                existing.removeDuplicates();
                replace=existing;
                break;
            }
            QMessageBox::warning(this,dialog.windowTitle(),error);
        }
        if(!sequence && !poster && !audioOnly){
            settings.setValue("movie/codec",encoding.codec->id);
            settings.setValue("movie/bits",encoding.bits);
            settings.setValue("movie/chroma",encoding.chroma);
            if(encoding.crf>=0)settings.setValue(QString("movie/crf/")+encoding.codec->id,encoding.crf);
        }
        if(ext=="exr"){
            settings.setValue("movie/exrPasses",encoding.exrPasses);
            settings.setValue("movie/exrHalf",encoding.exrHalf);
            settings.setValue("movie/exrZip",encoding.exrZip);
        }
        if(sequence && ext=="png")settings.setValue("movie/pngCompression",encoding.pngCompression);
        pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
        if(more){
            // OnExport: UpdateDocumentFromUI writes the More Options values,
            // then the shutter override is applied before LayoffMovie.
            bool rateChanged=false;double newRate=0;
            keepMoreOptions(rateChanged,newRate);
            QStringList lines;
            for(const auto &next:renderCommands)
                if(next.use && !next.command.isEmpty())lines<<(next.command+" "+next.arguments).trimmed();
            // The commands can come from a session file, so each export
            // asks before arming them. Nothing runs for batch renders.
            if(!lines.isEmpty() && QMessageBox::question(this,dialog.windowTitle(),
                tr("Run these commands after the export finishes?\n\n%1").arg(lines.join("\n")),
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes){
                for(int i=0;i<2;++i)if(renderCommands[i].use && !renderCommands[i].command.isEmpty())
                    pendingRenderCommands[i]=renderCommands[i];
            }
            // The frame range above was chosen in frames of the old rate.
            // The session rebuilds at the new rate, so this export stops here.
            if(rateChanged){
                pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
                auto error=setSessionFramerate(newRate);
                if(!error.isEmpty())QMessageBox::warning(this,dialog.windowTitle(),error);
                else QMessageBox::information(this,dialog.windowTitle(),
                    tr("The session frame rate is now %1 fps.\nExport again to render at the new rate.").arg(newRate));
                return;
            }
        }
        if(audioOnly){
            // The confirmed WAV is set aside and comes back if the new mix
            // is declined, cancelled or fails.
            QString aside;
            if(!replace.isEmpty() && QFile::exists(path)){
                for(int i=0;aside.isEmpty() || QFileInfo::exists(aside);++i)aside=path+QString(".replaced%1").arg(i);
                if(!QFile::rename(path,aside)){
                    QMessageBox::warning(this,dialog.windowTitle(),tr("Cannot overwrite %1.").arg(QDir::toNativeSeparators(path)));
                    pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
                    return;
                }
            }
            const bool exported=exportSoundRange(path,first,stop,cuts);
            if(!aside.isEmpty()){
                if(exported || QFile::exists(path))QFile::remove(aside);
                else QFile::rename(aside,path);
            }
            if(!exported){
                pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
                return;
            }
        }
        keepChoices(QDir::toNativeSeparators(path.left(path.size()-suffixOf(path,ext))),ext,audioOnly,depth);
        if(audioOnly){
            exportChosen[0]=true;exportVideoTarget=0;exportWriteDepth=false;
            runPendingRenderCommands(path);
            return;
        }
        // OnLayoffFirstFrame 0x102a7700: blur steps are 2^(value+3) and
        // DoF samples s_DoFQualityToSamples[value] (8<<value) when the
        // session overrides them, -1 for camera settings, 1 when off.
        auto journalSamples=[&](const QByteArray &key){
            if(sessionSettingValue(progressiveHandle,"on")==0 || sessionSettingValue(progressiveHandle,"use"+key)==0)return 1;
            const QByteArray prop="override"+key+"Quality";
            if(sessionSettingValue(progressiveHandle,prop)==0)return -1;
            return 8<<qBound(0,int(sessionSettingValue(progressiveHandle,prop+"Value")),7);
        };
        layoffJournalBlur=journalSamples("MotionBlur");
        layoffJournalDof=journalSamples("DepthOfField");
        layoffJournalArmed=!poster;
        // beginMovie leaves the remembered export alone when it refuses to start.
        const bool remembers=!movie && SessionMaps::levelLoaded;
        // The HDR 3 fallback renders in a worker that cannot see the confirmed
        // list, and runs synchronously inside beginMovie. Its targets are moved
        // aside just as that export starts; afterwards each one whose new file
        // was written is deleted and the rest are put back, so a failed or
        // cancelled export keeps the originals it did not replace.
        QList<QPair<QString,QString>> asides;
        if(remembers && !replace.isEmpty() && !HdrExport::worker() && !QtFloatOutputAvailable() &&
           (depth || ext=="pfm" || ext=="exr" || encoding.hdr())){
            for(const auto &file:replace){
                if(!QFile::exists(file))continue;
                QString aside=file+".sfmold";
                for(int n=1;QFile::exists(aside);++n)aside=file+QString(".sfmold%1").arg(n);
                if(!QFile::rename(file,aside)){
                    for(const auto &moved:asides)QFile::rename(moved.second,moved.first);
                    layoffJournalArmed=false;
                    pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
                    QMessageBox::warning(this,dialog.windowTitle(),tr("Cannot overwrite %1.").arg(QDir::toNativeSeparators(file)));
                    return;
                }
                asides<<qMakePair(file,aside);
            }
            replace.clear();
        }
        layoffOverwrite=replace;
        layoffShotOverlay=shotOverlay?int(shotOverlay->isChecked()):-1;
        beginMovie(path,first,stop,!poster && withAudio,false,
            dialog.pixels.width(),dialog.pixels.height(),poster,poster?dialog.dpi.value():0,dialog.stereoLayout(),depth,encoding,cuts);
        layoffShotOverlay=-1;
        layoffOverwrite.clear();
        for(const auto &moved:asides){
            if(QFile::exists(moved.first))QFile::remove(moved.second);
            else QFile::rename(moved.second,moved.first);
        }
        layoffJournalArmed=false;
        // BeginPosterLayoff_2aeb10: the tile preview starts from the
        // interactive frame of the poster time.
        if(movie && poster && movie->isPoster())movie->showPreview(viewport->gateImage());
        // beginMovie remembers videoTarget from the suffix and only knows
        // .jpg as JPEG (8); keep the JPEG choice for the .jpeg default.
        if(remembers && sequence && (ext=="jpeg" || ext=="jpg")){exportVideoTarget=8;exportWriteDepth=depth;}
        // It also stores 6 for every movie; keep the retail AVI 1 and MOV 7
        // targets and the codec (SetSessionMovieVideoTarget, SetSessionMovieCodec).
        if(remembers && !poster && !sequence && encoding.codec){
            exportVideoTarget=encoding.codec->videoTarget();
            exportCodecId=QString::fromLatin1(encoding.codec->id);
            exportMovieCodec=encoding.codec->retailCodec();
        }
        // A finished or refused start has already consumed or dropped them.
        if(!movie)pendingRenderCommands[0]=pendingRenderCommands[1]=RenderCommand();
    }
