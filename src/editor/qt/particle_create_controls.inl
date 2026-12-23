    // CQParticleSystemPickerDialog (0xff2b0..0x100090). The same
    // definition controls serve the add-child picker without shot timing.
    class ParticlePicker : public QDialog {
        QSettings &prefs;
        QLineEdit file;
        // Consume Return here so opening a path cannot also invoke the
        // dialog's default OK button and insert the first effect in the PCF.
        bool eventFilter(QObject *watched,QEvent *event)override{
            if(watched==&file && event->type()==QEvent::KeyPress){
                int key=static_cast<QKeyEvent*>(event)->key();
                if(key==Qt::Key_Return || key==Qt::Key_Enter){
                    loadPath(file.text());return true;
                }
            }
            return QDialog::eventFilter(watched,event);
        }
        QPushButton browse,packed,all,inspect;
        QLabel points,skippedDefinitions;
        QString path;
    public:
        QFormLayout form;
        QComboBox system;
        QLabel message;
        QDialogButtonBox buttons;
        ParticlePicker(QWidget *owner,QSettings &settings):QDialog(owner),prefs(settings),
            buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel){
            buildPreview();
            setObjectName("ParticleSystemPickerDialog");
            auto colors=palette();
            colors.setColor(QPalette::PlaceholderText,QColor(159,159,159));
            setPalette(colors);
            setWindowTitle(tr("Choose Particle System"));setMinimumWidth(520);
            file.setObjectName("particleDefinitionFileLineEdit");file.setClearButtonEnabled(true);
            connect(&file,&QLineEdit::textEdited,this,[this]{
                resetPreview();points.clear();system.setEnabled(false);inspect.setEnabled(false);
                skippedDefinitions.clear();
                message.setText(tr("Press Enter to open this particle file."));
            });
            file.installEventFilter(this);
            file.setMinimumWidth(200);file.setPlaceholderText(tr("All loaded systems"));
            browse.setObjectName("browseParticleFileButton");browse.setText(tr("Browse..."));
            packed.setText(tr("Source VPKs..."));all.setText(tr("All Loaded"));
            for(auto button:{&browse,&packed,&all})button->setAutoDefault(false);
            auto files=new QHBoxLayout;files->addWidget(&file,1);files->addWidget(&browse);
            form.addRow(tr("Particle System Definition File"),files);
            auto openPath=new QPushButton(tr("Open Path"));openPath->setAutoDefault(false);
            connect(openPath,&QPushButton::clicked,this,[this]{loadPath(file.text());});
            files->addWidget(openPath);
            auto sources=new QHBoxLayout;sources->addWidget(&packed);sources->addWidget(&all);sources->addStretch();
            form.addRow(QString(),sources);
            system.setObjectName("particleDefinitionComboBox");system.setEditable(true);
            system.setInsertPolicy(QComboBox::NoInsert);system.setMaxVisibleItems(18);
            system.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            system.setMinimumContentsLength(22);
            system.completer()->setCaseSensitivity(Qt::CaseInsensitive);
            system.completer()->setCompletionMode(QCompleter::PopupCompletion);
            system.completer()->setFilterMode(Qt::MatchContains);
            form.addRow(tr("Particle System Definition"),&system);
            skippedDefinitions.setWordWrap(true);
            skippedDefinitions.setAccessibleName(tr("Skipped particle definitions"));
            form.addRow(&skippedDefinitions);
            inspect.setText(tr("Inspect Control Points"));inspect.setAutoDefault(false);
            inspect.setToolTip(tr("Load the selected definition and list its spatial and numeric inputs."));
            points.setTextFormat(Qt::PlainText);points.setWordWrap(true);
            points.setTextInteractionFlags(Qt::TextSelectableByMouse);
            form.addRow(&inspect,&points);
            connect(&system,&QComboBox::currentTextChanged,this,[this](const QString &text){
                resetPreview();points.clear();message.clear();
                inspect.setEnabled(system.findText(text,Qt::MatchFixedString)>=0);
            });
            connect(&inspect,&QPushButton::clicked,this,[this]{
                NewParticle info;
                if(!read(info))return;
                QStringList spatial,numeric,lines;
                for(int i=0;i<64;++i)if(info.mask&(1ULL<<i))
                    ((info.numeric&(1ULL<<i))?numeric:spatial)<<QString::number(i);
                if(!spatial.isEmpty())lines<<tr("Position: %1").arg(spatial.join(", "));
                if(!numeric.isEmpty())lines<<tr("Numeric: %1").arg(numeric.join(", "));
                points.setText(lines.join("\n"));message.clear();
            });
            message.setTextFormat(Qt::PlainText);message.setWordWrap(true);
            connect(&browse,&QPushButton::clicked,this,[this]{
                auto last=prefs.value("LastParticleDefinitionFile").toString();
                auto start=QFileInfo(last).isFile()?QFileInfo(last).absolutePath():particleRoots.value(0);
                auto selected=editorFilePicker(this,prefs,tr("Choose Particle Definition File"),start,false,
                                               "LastParticleDefinitionFile",tr("*.pcf"),QString());
                if(selected.isEmpty())return;
                loadPath(selected);
            });
            connect(&packed,&QPushButton::clicked,this,[this]{
                auto selected=pickPackedAsset(this,tr("Packed particle definitions"),packedAssets(".pcf"));
                if(!selected.isEmpty())populate(selected);
            });
            connect(&all,&QPushButton::clicked,this,[this]{populate({});});
            connect(&buttons,&QDialogButtonBox::accepted,this,[this]{
                if(!system.isEnabled() || file.text()!=path){loadPath(file.text());return;}
                NewParticle check;if(read(check))accept();
            });
            connect(&buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
            populate({});
        }
#include "particle_picker_source.inl"
#include "particle_picker_preview.inl"
        void finish(){
            previewOptions();
            form.addRow(&message);form.addRow(&buttons);
            buttons.button(QDialogButtonBox::Ok)->setDefault(true);
            system.setFocus();
        }
    };
    bool pickEffect(NewParticle &n,ParticleDefs::Definition &selected){
        ParticlePicker dialog(this,settings);dialog.finish();
        while(dialog.exec())if(dialog.read(n)){selected=dialog.selectedDefinition;return true;}
        return false;
    }
    void createEffect(){
        pause();NewParticle n;n.shot=s.uid(s.shotId);n.id=QUuid::createUuid().toRfc4122().toHex();
        const Clip *clip=nullptr;
        for(auto &c:s.clips)if(!c.lane && c.id==n.shot){clip=&c;break;}
        auto host=cameraGroups.value(n.shot).host;
        if(!particleCatalog || !clip || clip->begin>=clip->end || !host.shot || !modelHosts.contains(n.shot) ||
            !viewport->available() || s.frame!=shown){
            statusBar()->showMessage(tr("Select a shot with a camera and a particle client."),5000);return;
        }
        int low=clip->begin,high=clip->end-1;
        if(!(s.fps>0) || !qIsFinite(s.fps))return;
        ParticlePicker dialog(this,settings);
        auto &form=dialog.form;
        auto &message=dialog.message;
        const double first=qBound(low,s.frame,high);
        const double last=first+5*s.fps;
        ParticleTimeFields timing(form,s.fps,first,last,last);
        timing.lifetimeName=tr("Particle System Lifetime");timing.displayTimes();
        auto hint=new QLabel(tr("Times can extend past a cut. Playback stays in this shot."));
        hint->setWordWrap(true);form.addRow(hint);
        // GenerateUniqueNameIndex (0x225240) checks every animation set in the shot.
        QSet<QString> names;for(auto &p:particles)if(p.shot==s.shotId)names.insert(p.name.toLower());
        for(auto it=hierarchy.nodes.cbegin();it!=hierarchy.nodes.cend();++it)if(it->set!=-1)names.insert(it->label.toLower());
        QLineEdit name;name.setMaxLength(128);name.setPlaceholderText(tr("Automatic name"));
        form.addRow(tr("Animation set"),&name);
        QSpinBox seed;QDoubleSpinBox distance,scale;
        distance.setRange(0,100000);distance.setValue(60);form.addRow(tr("Distance from camera"),&distance);
        seed.setRange(1,INT_MAX);seed.setValue(QUuid::createUuid().data1&INT_MAX);form.addRow(tr("Random seed"),&seed);
        scale.setRange(0,100);scale.setDecimals(4);scale.setSingleStep(.05);scale.setValue(1);form.addRow(tr("Simulation time scale"),&scale);
        dialog.randomSeed=&seed;dialog.rate=&scale;dialog.timing=&timing;
        dialog.finish();
        while(dialog.exec()){
            n.name=name.text().trimmed();
            if(names.contains(n.name.toLower())){message.setText(tr("Enter a unique name."));continue;}
            timing.readTimes();
            if(timing.first>timing.lastEmission || timing.lastEmission>timing.lastVisible){
                message.setText(tr("Emission must end between start and lifetime end."));continue;
            }
            // Retail converts each duration independently of the absolute
            // start, including through fractional film and shot time scales.
            QtLog clock={};clock.film=s.film;clock.shot=host.shot;clock.fps=s.fps;
            int a,emission,lifetime;
            if(!particleShotTick(clock,timing.first,false,a) ||
               !particleShotTick(clock,timing.lastEmission-timing.first,true,emission) ||
               !particleShotTick(clock,timing.lastVisible-timing.first,true,lifetime) ||
               emission<0 || lifetime<emission || !particleSpanFits(a,qint64(a)+lifetime)){
                message.setText(tr("The shot cannot represent these particle times."));continue;
            }
            int b=a+emission,c=a+lifetime;
            if(!dialog.read(n))continue;
            if(n.name.isEmpty()){
                const auto prefix=n.type.left(116);int index=1;
                while(names.contains(prefix.toLower()+QString::number(index)))++index;
                n.name=prefix+QString::number(index);
            }
            n.times<<a<<c<<a<<b<<a<<c;
            n.seed=seed.value();n.scale=scale.value();
            auto cam=viewport->currentPose();
            QVector3D f,r,u;cameraBasis(cam,f,r,u);f*=distance.value();
            cam.x+=f.x();cam.y+=f.y();cam.z+=f.z();cam.pitch=cam.yaw=cam.roll=0;
            if(!host.local(host.shot,cam)){statusBar()->showMessage(tr("Cannot place a particle in this scene."),5000);return;}
            n.poses<<ModelPose{cam.x,cam.y,cam.z,cam.pitch,cam.yaw,cam.roll,0,0};
            for(auto bits=n.mask;bits;bits>>=1)n.poses<<ModelPose{};
            filter->clear();showSets();pickModel=n.id;
            bool embed=!dialog.selectedDefinition.bytes.isEmpty();
            if(embed)history.beginMacro(tr("Create AnimationSet And ParticleSystem"));
            history.push(new CreateParticleEdit(n));
            if(embed){
                if(createdParticles.contains(n.id))history.push(new ParticleDefs::Change(n.id,dialog.selectedDefinition));
                history.endMacro();
            }
            if(!createdParticles.contains(n.id))QMessageBox::warning(this,tr("Particle System"),tr("Could not create the particle channels."));
            return;
        }
    }
    QString selectedParticleId(){
        auto item=sets->currentItem();
        while(item && !item->data(0,Qt::UserRole+12).isValid())item=item->parent();
        return item?item->data(0,Qt::UserRole+12).toString():QString();
    }
    void removeEffect(){
        QString id=selectedParticleId();
        if(!particles.contains(id)){statusBar()->showMessage(tr("Select a particle system."),5000);return;}
        if(!createdParticles.contains(id)){runSetCommand(id,false);return;}
        if(allowRemoval(createdParticles.value(id).live)){pause();history.push(new CreateParticleEdit(snapshotParticle(id),true));}
    }
