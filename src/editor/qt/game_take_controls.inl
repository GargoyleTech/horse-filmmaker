public:
    NarrationInput gameVoiceInput;
    QString gameVoicePath,gameVoiceName,gameVoiceError;
    bool gameVoiceArmed=false,gameVoiceRunning=false;
    int gameVoiceDevice=0;
    void stopGameVoice(){
        gameVoiceArmed=false;
        if(!gameVoiceRunning)return;
        gameVoiceRunning=false;
        auto error=gameVoiceInput.stop();
        if(gameVoiceError.isEmpty())gameVoiceError=error;
    }
    void tickGameVoice(int frames){
        if(gameVoiceArmed && frames>0){
            gameVoiceArmed=false;
            gameVoiceError=gameVoiceInput.start(gameVoiceDevice);
            gameVoiceRunning=gameVoiceError.isEmpty();
        }
        if(!gameVoiceRunning)return;
        gameVoiceError=gameVoiceInput.poll();
        if(!gameVoiceError.isEmpty() || (recordSettings.count && frames>=recordSettings.count))stopGameVoice();
    }
private:
    void finishGameVoice(bool keep){
        stopGameVoice();
        if(keep && !gameVoicePath.isEmpty() && !gameSamples.isEmpty()){
            auto &input=gameVoiceInput;
            auto limit=qRound64(gameSamples.size()*double(input.rate)/recordSettings.fps);
            if(input.pcm.size()/2>limit)input.pcm.truncate(int(2*limit));
            if(!input.pcm.isEmpty()){
                auto problem=publishNarration(gameVoicePath,input.pcm,input.rate);
                if(problem.isEmpty()){
                    GameSoundEvent voice;
                    voice.name=gameVoiceName.toStdString();voice.narration=true;
                    voice.duration=float(input.pcm.size()/2)/input.rate;
                    gameTracks.sounds.append(voice);
                }else gameVoiceError=problem;
            }else if(gameVoiceError.isEmpty())gameVoiceError=tr("No microphone samples arrived during the take.");
            if(!gameVoiceError.isEmpty())editorWarning("capture",tr("Narration for %1: %2").arg(takeName,gameVoiceError));
        }
        gameVoiceInput.pcm.clear();gameVoicePath.clear();
    }
    void beginGameTake(){
        // ShowRecordGameDialog finishes an active narration take first.
        if(take && !inGame && !movie){finishNarration(true);return;}
        if(inGame || movie || take || scriptRunning || openRequested || QApplication::activeModalWidget())return;
        if(!SessionMaps::levelLoaded){
            QMessageBox::warning(this,tr("Recording Game..."),tr("A map needs to be loaded for recording..."),
                QMessageBox::Cancel,QMessageBox::Cancel);
            return;
        }
        pause();
        if(shown!=s.frame){statusBar()->showMessage(tr("Wait for the viewport to finish updating."),4000);return;}
        recordShot=s.uid(s.shotId);
        QSet<QString> shots,cameras;
        int first=0,end=0;
        for(auto &c:s.clips)if(!c.lane){
            shots<<c.name.toLower();
            if(c.id==recordShot){first=qMax(0,c.begin);end=qMin(s.count,c.end);}
        }
        auto group=cameraGroups.constFind(recordShot);
        bool existing=end>first && group!=cameraGroups.constEnd() && group->host.shot && viewport->available();
        if(existing){
            cameras=group->groups;
            for(auto &c:group->cameras)cameras<<c.name.toLower();
        }
        // CreateRecordingSceneAndTracks numbers takes with V_GenerateUniqueNameIndex:
        // one past the highest "take" suffix (case-insensitive prefix, atoi suffix,
        // bare "take" counts as 1), never reusing a gap. Shot names keep append
        // takes unique because the x64 appended shot carries the take name.
        auto nextTake=[](const QSet<QString> &names){
            qint64 freeIndex=0;
            for(const auto &entry:names){
                if(!entry.startsWith(QLatin1String("take"),Qt::CaseInsensitive))continue;
                auto rest=QStringView(entry).mid(4).trimmed();
                qint64 index=1;
                if(!rest.isEmpty()){
                    bool negative=rest.front()==QLatin1Char('-');
                    if(negative || rest.front()==QLatin1Char('+'))rest=rest.mid(1);
                    index=0;
                    for(auto c:rest){
                        if(c.unicode()<u'0' || c.unicode()>u'9' || index>=1000000)break;
                        index=index*10+(c.unicode()-'0');
                    }
                    if(negative)index=-index;
                }
                if(index>=freeIndex)freeIndex=index+1;
            }
            return QString("take%1").arg(qMax<qint64>(freeIndex,1));
        };
        const QString currentTake=nextTake(cameras),appendTake=nextTake(shots);

        // Retail CQRecordGameDialog uses Qt::Dialog | WindowTitleHint | CustomizeWindowHint: no close box.
        QDialog dialog(this,Qt::Dialog | Qt::WindowTitleHint | Qt::CustomizeWindowHint);
        dialog.setObjectName("RecordGameDialog");dialog.setWindowTitle(tr("Record Game"));
        QFormLayout layout(&dialog);
        layout.setSizeConstraint(QLayout::SetFixedSize);
        QComboBox target;
        if(existing)target.addItem(tr("Current shot %1  (%2 frames)").arg(s.shot).arg(end-first),false);
        target.addItem(tr("Append new shot"),true);
        QLineEdit demo;demo.setObjectName("demoFileLineEdit");
        demo.setPlaceholderText(tr("Leave blank for a live game"));
        auto palette=demo.palette();palette.setColor(QPalette::PlaceholderText,QColor(166,166,166));demo.setPalette(palette);
        demo.setMinimumWidth(demo.fontMetrics().horizontalAdvance(demo.placeholderText())+40);
        QPushButton browse(tr("Browse...")),clearDemo(tr("Clear"));
        // The dialog opens with Browse focused; Enter still records (the default button).
        browse.setAutoDefault(false);clearDemo.setAutoDefault(false);
        auto demoRow=new QHBoxLayout;demoRow->addWidget(&demo);demoRow->addWidget(&browse);demoRow->addWidget(&clearDemo);
        connect(&browse,SIGNAL(clicked()),this,SLOT(browseGameDemo()));
        connect(&clearDemo,SIGNAL(clicked()),&demo,SLOT(clear()));
        layout.addRow(tr("Choose Dem:"),demoRow);
        auto demoHint=new QLabel(tr("Use trusted demos only. Playback runs recorded console commands.\nSet pre-roll to 0 to capture from the start."));
        layout.addRow(demoHint);
        QLineEdit name(existing?currentTake:appendTake);name.setMaxLength(128);name.setObjectName("takeNameLineEdit");
        // Follow the target with the default name until the user types one.
        connect(&target,&QComboBox::currentIndexChanged,&name,[&]{
            if(name.text()==currentTake || name.text()==appendTake)
                name.setText(target.currentData().toBool()?appendTake:currentTake);
        });
        // Retail recordGroupBox and cameraOptionsGroupBox (setupUi 0x102e90,
        // retranslateUi 0x101e40). The heap boxes belong to the dialog and are
        // destroyed after the stack widgets they hold.
        QCheckBox position(tr("Camera Position")),rotation(tr("Camera Angles")),fov(tr("Camera FOV"));
        QCheckBox players(tr("Players")),combat(tr("Combat Characters")),props(tr("Props")),
                  brushes(tr("Brush Models")),misc(tr("Misc. Ents")),stationary(tr("Skip Stationary Ents"));
        QCheckBox sprites(tr("Sprites")),particleSystems(tr("Particles")),events(tr("Effects")),sounds(tr("Sounds"));
        QCheckBox narration(tr("Narration")),fromStart(tr("From Start of Sequence"));
        auto recordGroup=new QGroupBox(tr("Record"),&dialog);recordGroup->setObjectName("recordGroupBox");
        auto groups=new QGridLayout(recordGroup);
        const struct {QCheckBox *box;int row,column;} cells[]={
            {&position,0,0},{&rotation,0,1},{&fov,0,2},{&players,1,0},{&combat,1,1},
            {&props,2,0},{&misc,2,1},{&brushes,2,2},{&events,3,0},{&particleSystems,3,1},{&sprites,3,2},
            {&sounds,4,0},{&narration,4,1},{&fromStart,4,2},{&stationary,5,0}};
        for(const auto &cell:cells){
            cell.box->setChecked(cell.box!=&stationary && cell.box!=&narration && cell.box!=&fromStart);
            groups->addWidget(cell.box,cell.row,cell.column);
        }
        layout.addRow(recordGroup);
        for(auto box:{&position,&rotation,&fov})box->setToolTip(tr("Unchecked components follow the shot camera, or the viewport pose for a new shot."));
        QRadioButton firstPerson(tr("First Person Camera")),thirdPerson(tr("Third Person Camera"));
        QCheckBox viewPlayer(tr("View From Player")),snap(tr("Snap Player to Tool Camera")),noclip(tr("Enable Noclip"));
        snap.setToolTip(tr("Teleport the player to the viewport camera before recording."));
        auto cameraGroup=new QGroupBox(tr("Camera Options"),&dialog);cameraGroup->setObjectName("cameraOptionsGroupBox");
        auto views=new QGridLayout(cameraGroup);
        views->addWidget(&thirdPerson,0,0);views->addWidget(&firstPerson,0,1);
        views->addWidget(&viewPlayer,1,0);views->addWidget(&snap,1,1);views->addWidget(&noclip,1,2);
        layout.addRow(cameraGroup);
        // x64 additions follow the retail groups.
        layout.addRow(tr("Record to"),&target);
        layout.addRow(tr("Take name"),&name);
        auto presets=new QHBoxLayout;
        QPushButton all(tr("All")),cameraOnly(tr("Camera only")),entitiesOnly(tr("Entities only")),clearAll(tr("Clear"));
        for(auto b:{&all,&cameraOnly,&entitiesOnly,&clearAll}){b->setAutoDefault(false);presets->addWidget(b);}
        layout.addRow(tr("Game channels"),presets);
        if(!qgetenv("SFM_QT_SILENT").isEmpty()){
            sounds.setChecked(false);sounds.setEnabled(false);
            sounds.setToolTip(tr("Launch without --silent to record game sounds."));
        }
        auto preset=[&](QPushButton *button,bool camera,bool entities){
            connect(button,&QPushButton::clicked,&dialog,[&,camera,entities]{
                for(auto box:{&position,&rotation,&fov})box->setChecked(camera);
                for(auto box:{&players,&combat,&props,&brushes,&misc,&sprites,&particleSystems,&events,&sounds})
                    if(box->isEnabled())box->setChecked(entities);
            });
        };
        preset(&all,true,true);preset(&cameraOnly,true,false);preset(&entitiesOnly,false,true);preset(&clearAll,false,false);
        clearAll.setToolTip(tr("Clear game and camera channels. Narration stays as selected."));
        QCheckBox waitForStart(tr("Wait for F8")),cues(tr("Countdown sounds"));
        waitForStart.setToolTip(tr("Join a team and set up the player before starting pre-roll. F11 or Escape cancels while waiting."));
        cues.setToolTip(tr("Play the original five-second pre-roll and post-roll cues. Short rolls trim the cues."));
        auto timing=new QHBoxLayout;timing->addWidget(&waitForStart);timing->addWidget(&cues);
        layout.addRow(tr("Countdown"),timing);
        QComboBox mic;mic.addItems(NarrationInput::devices());
        const QString savedMic=OptionsStore::open().value("Audio/DefaultMicrophone",settings.value("Narration/Input")).toString();
        mic.setCurrentIndex(qMax(0,mic.findText(savedMic)));
        layout.addRow(tr("Microphone"),&mic);
        QSpinBox lead,tail;
        for(auto box:{&lead,&tail}){box->setRange(0,30);box->setSuffix(tr(" seconds"));box->setValue(5);}
        layout.addRow(tr("Pre-roll"),&lead);
        if(existing)layout.addRow(tr("Post-roll"),&tail);
        layout.addRow(new QLabel(tr("F11 or Escape stops recording and keeps the captured frames.\n"
            "Clear all camera boxes to keep the existing shot camera.")));
        QDialogButtonBox buttons(QDialogButtonBox::Cancel);
        auto start=buttons.addButton(tr("Record"),QDialogButtonBox::AcceptRole);
        auto voice=buttons.addButton(tr("Record Narration..."),QDialogButtonBox::ActionRole);
        voice->setCheckable(true);
        connect(voice,SIGNAL(clicked()),&dialog,SLOT(accept()));
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
        connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        layout.addRow(&buttons);
        // Only once the box is in the dialog: QDialog then keeps Record as its default (Enter).
        // Set before, no dialog took it, and showing the dialog made Cancel the default instead.
        start->setDefault(true);
        #include "game_record_options.inl"
        connect(&narration,&QCheckBox::toggled,voice,&QPushButton::setHidden);
        if(!dialog.exec())return;
        if(voice->isChecked()){beginNarration(-1);return;}
        if(openRequested || shown!=s.frame || recordShot!=s.uid(s.shotId))return;
        if(narration.isChecked() && !hasGame()){
            remember();beginNarration(-1,fromStart.isChecked());return;
        }
        GameRecordSettings options;
        options.append=target.itemData(target.currentIndex()).toBool();
        options.parts=(position.isChecked()?GameRecordSettings::Position:0) |
            (rotation.isChecked()?GameRecordSettings::Rotation:0) | (fov.isChecked()?GameRecordSettings::Fov:0);
        options.entities=(players.isChecked()?GameRecordSettings::Players:0) |
            (combat.isChecked()?GameRecordSettings::Combat:0) | (props.isChecked()?GameRecordSettings::Props:0) |
            (brushes.isChecked()?GameRecordSettings::Brushes:0) | (misc.isChecked()?GameRecordSettings::Misc:0) |
            (sprites.isChecked()?GameRecordSettings::Sprites:0) |
            (particleSystems.isChecked()?GameRecordSettings::Particles:0) | (events.isChecked()?GameRecordSettings::Effects:0);
        auto path=QDir::fromNativeSeparators(demo.text().trimmed());
        if(!path.isEmpty()){
            if(QFileInfo(path).suffix().isEmpty())path+=".dem";
            auto bytes=path.toLocal8Bit();
            if(QString::fromLocal8Bit(bytes)!=path || path.contains(QChar(0))){
                QMessageBox::warning(this,tr("Record Game"),tr("Choose a demo path the Source engine can read."));return;
            }
            if(auto reason=QtCheckDemo(bytes.constData(),options)){
                editorWarning("demo",tr("'%1': %2").arg(path,utf(reason)));
                QMessageBox::warning(this,tr("Record Game"),utf(reason));return;
            }
        }
        options.sounds=sounds.isChecked();
        options.skipStationary=stationary.isChecked() && stationary.isEnabled();
        options.waitForStart=waitForStart.isEnabled() && waitForStart.isChecked();
        options.statusSounds=cues.isEnabled() && cues.isChecked();
        options.playerView=viewPlayer.isChecked();options.thirdPerson=thirdPerson.isChecked();
        options.noclip=noclip.isEnabled() && noclip.isChecked();
        takeName=name.text().trimmed();
        if(takeName.isEmpty() || takeName.contains(QChar(0)) || (options.append?shots:cameras).contains(takeName.toLower())){
            QMessageBox::warning(this,tr("Record Game"),tr("Choose a unique name for the take."));return;
        }
        if((!options.parts && !options.entities && !options.sounds) || (!viewport->available() && options.parts!=7)){
            QMessageBox::warning(this,tr("Record Game"),tr("Select camera components, game entities or sounds to record. All three are required without a source camera."));return;
        }
        options.first=options.append?0:first;options.count=options.append?0:end-first;
        options.fps=s.fps;options.snap=!options.demo[0] && snap.isChecked();options.lead=lead.value();options.tail=options.append?0:tail.value();
        gameVoiceArmed=narration.isChecked();
        gameVoiceDevice=mic.currentIndex();gameVoiceError.clear();gameVoicePath.clear();gameVoiceName.clear();
        gameVoiceInput.pcm.clear();
        if(gameVoiceArmed){
            auto error=nextNarration(gameVoiceName,gameVoicePath);
            if(!error.isEmpty()){gameVoiceArmed=false;QMessageBox::warning(this,tr("Record Game"),error);return;}
        }
        remember();
        recordSettings=options;gameSamples.clear();gameTracks={};
        gamePose=viewport->available()?viewport->currentPose():CameraPose{0,0,0,0,0,0,90,128};
        viewport->stopDrag();secondary->stopDrag();gameCommand=RecordGameCamera;
    }
    QString storeRecordedShot(GameTakeCounts &counts){
        ClipHistory::Change step;step.label=tr("Record Game");
        step.from.frame=s.frame;step.from.selection=recordShot;
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        QByteArray after;QMap<int,int> copies;int count=0,first=0;
        auto error=renderBase(after,nullptr,copies);
        if(!error.isEmpty())return error;
        QByteArray before=after;
        error=SessionFile::encodeOverrides(before,count,copies);
        if(!error.isEmpty())return error;
        QVector<int> ticks;ticks.reserve(gameSamples.size());
        if(recordSettings.append){
            QVector<CameraPose> frames;frames.reserve(gameSamples.size());
            for(auto &f:gameSamples)frames.append(f.pose);
            error=appendGameTake(after,takeName,frames,step.to.selection,step.to.object,first,ticks);
            if(!error.isEmpty())return error;
        }else{
            first=recordSettings.first;step.to.selection=recordShot;
            for(auto &f:gameSamples)ticks.append(f.tick);
            if(recordSettings.parts){
                // Serialize the new camera together with its game models.
                // The structural history owns the entire take, including Undo.
                GameTakeEdit edit(recordShot,takeName);
                if(!edit.install(first,gameSamples))return tr("Cannot create a camera in this shot.");
                step.to.object=edit.cameraId();
                copies.clear();error=renderBase(after,nullptr,copies);edit.undo();
                if(!error.isEmpty())return error;
            }
        }
        error=writeGameTracks(after,step.to.selection,takeName,gameTracks,ticks,first,recordSettings.skipStationary,
            counts,recordSettings.parts==7 && !gameSamples.first().thirdPerson?step.to.object:QString());
        if(!error.isEmpty())return error;
        if(!counts.total() && !recordSettings.parts)return tr("No game objects, effects or sounds matched these recording options.");
        if(recordSettings.demoMap[0]){
            error=SessionMaps::write(after,QString::fromLocal8Bit(recordSettings.demoMap));
            if(!error.isEmpty())return error;
        }
        // The movie's level may not be the one recorded on: a new shot, or a
        // shot with its own level that played a demo, has to name it.
        QString recorded;
        if(recordSettings.demoMap[0]){
            for(const auto &c:s.clips)if(!c.lane && c.id==step.to.selection && !c.level.isEmpty())
                recorded=QString::fromLocal8Bit(recordSettings.demoMap);
        }else if(recordSettings.append)recorded=SessionMaps::autoLevel;
        if(!recorded.isEmpty()){
            error=SessionMaps::writeShot(after,step.to.selection,recorded);
            if(!error.isEmpty())return error;
        }
        int old=s.playEnd;
        if(old==s.count)s.playEnd=ClipHistory::length(after);
        error=SessionFile::encodeOverrides(after,count,copies);
        s.playEnd=old;
        if(!error.isEmpty())return error;
        error=finishStructure(step,before,after,first);
        if(error.isEmpty() && (recordSettings.parts || recordSettings.append))ClipHistory::journal.pending.usingWork=false;
        return error;
    }
public:
    void finishGameTake(bool keep,const char *failure){
        QString error=utf(failure);
        finishGameVoice(keep && error.isEmpty());
        GameTakeCounts counts;
        if(keep && error.isEmpty()){
            if(gameSamples.isEmpty())error=tr("Recording stopped before the first frame.");
            else if(recordSettings.append || recordSettings.demo[0] || !gameTracks.empty() || !recordSettings.parts)error=storeRecordedShot(counts);
            else if(!cameraGroups.contains(recordShot))error=tr("The recorded shot is unavailable.");
            else{
                auto edit=new GameTakeEdit(recordShot,takeName);
                if(edit->install(recordSettings.first,gameSamples)){
                    history.push(edit);seek(recordSettings.first);viewport->showScene();
                }else{delete edit;error=tr("Could not create camera keys for this shot. Check the shot timing.");}
            }
            if(error.isEmpty())statusBar()->showMessage(tr("Recorded %1 frames, %2 models, %3 sprites, %4 particle systems, %5 effects and %6 sounds to %7.")
                .arg(gameSamples.size()).arg(counts.models).arg(counts.sprites).arg(counts.particles).arg(counts.events).arg(counts.sounds).arg(takeName),6500);
        }
        if(!error.isEmpty())
            editorWarning("capture",tr("Take '%1', map '%2', %3 captured frames: %4")
                .arg(takeName,s.map).arg(gameSamples.size()).arg(error));
        if(counts.missingCamera || counts.stationary)
            editorWarning("capture",tr("Take '%1': %2 first-person tracks lacked a camera (first '%3'). Stationary filter skipped %4 tracks.")
                .arg(takeName).arg(counts.missingCamera).arg(counts.firstMissingCamera).arg(counts.stationary));
        if(keep && error.isEmpty() && !gameVoiceError.isEmpty())error=tr("Game take saved. Microphone: %1").arg(gameVoiceError);
        gameSamples.clear();gameSamples.squeeze();gameTracks={};
        if(!error.isEmpty())statusBar()->showMessage(error,9000);
    }
private:
