    // Y uses Sound/Dialog. Record Narration in the transport dialog uses the narration-only
    // branch of Record Game. A track's context menu retains that exact track.
    void beginNarration(int requested,bool sequenceStart=false){
        if(movie || take || scriptRunning || openRequested || !s.trackHost.attach)return;
        bool wasPlaying=running;pause();
        if(requested>0 && (!s.tracks.contains(requested) || s.tracks[requested].kind!=1))return;
        QString group=requested<0?"Narration":"Sound",name=requested<0?"Narration":"Dialog";
        int lane=qMax(0,requested),created=0;
        for(auto it=s.tracks.constBegin();it!=s.tracks.constEnd();++it){
            if(it->kind!=1)continue;
            if(it->added)++created;
            if(!lane && it->group==group && !it->name.compare(name,Qt::CaseInsensitive))lane=it.key();
        }
        if(lane){name=s.tracks[lane].name;group=s.tracks[lane].group;}
        else if(created>=256){
            QMessageBox::warning(this,tr("Record Narration"),tr("Cannot add another sound track."));return;
        }
        if(s.modPath.isEmpty()){
            QMessageBox::warning(this,tr("Record Narration"),tr("The active mod has no writable sound folder."));return;
        }
        QDialog dialog(this);dialog.setWindowTitle(tr("Record Narration"));
        QFormLayout fields(&dialog);
        QComboBox device;device.addItems(NarrationInput::devices());
        const QString savedMic=OptionsStore::open().value("Audio/DefaultMicrophone",settings.value("Narration/Input")).toString();
        device.setCurrentIndex(qMax(0,device.findText(savedMic)));
        fields.addRow(tr("Microphone"),&device);
        fields.addRow(tr("Track"),new QLabel(group+" / "+name+(lane?QString():tr(" (new)"))));
        QCheckBox fromStart(tr("From start of sequence"));fromStart.setChecked(sequenceStart);
        QCheckBox playback(tr("Play timeline while recording"));
        playback.setChecked(requested!=0 || wasPlaying);
        if(requested<0)fields.addRow(&fromStart);
        else fields.addRow(&playback);
        auto hint=new QLabel(tr("Press Stop, Y or Esc to keep the take. Discard drops it.\nRecordings go to sound/sfm_scratch in the active mod."));
        fields.addRow(hint);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Cancel);
        buttons->addButton(tr("Record"),QDialogButtonBox::AcceptRole)->setIcon(icon("cp_record"));
        fields.addRow(buttons);
        connect(buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
        connect(buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        if(dialog.exec()!=QDialog::Accepted)return;
        auto t=new NarrationTake(this);
        t->lane=lane;t->group=group;t->name=name;t->reset=s.frame;
        t->first=fromStart.isChecked()?0:s.frame;t->playback=playback.isChecked();
        t->end=(!fromStart.isChecked() && t->first>=s.playIn && t->first<s.playEnd)?s.playEnd:s.count;
        auto error=nextNarration(t->relative,t->path);
        if(error.isEmpty()){
            QTemporaryFile check(t->path+".XXXXXX");
            if(!check.open())error=tr("Cannot write to the narration folder. %1").arg(check.errorString());
        }
        if(error.isEmpty())error=t->input.start(device.currentIndex());
        if(!error.isEmpty()){delete t;QMessageBox::warning(this,tr("Record Narration"),error);return;}
        take=t;t->clock.start();
        settings.setValue("Narration/Input",device.currentText());
        {QSettings opts=OptionsStore::open();opts.setValue("Audio/DefaultMicrophone",device.currentText());}
        s.frame=t->first;timeline->reveal();running=t->playback;
        if(running){
            play->setIcon(icon("cp_pause"));
            if(!mute->isChecked() && !audio.play(t->end))statusBar()->showMessage(tr("Preview audio unavailable."),5000);
        }
        connect(t,SIGNAL(finished(int)),this,SLOT(narrationDone(int)));
        t->refresh();t->show();
        // Leave the picture visible while the engine continues to pump frames.
        auto screen=this->screen()->availableGeometry();
        QPoint pos=mapToGlobal(QPoint(12,height()-t->height()-40));
        t->move(qBound(screen.left(),pos.x(),qMax(screen.left(),screen.right()-t->width())),
                qBound(screen.top(),pos.y(),qMax(screen.top(),screen.bottom()-t->height())));
    }
    void tickNarration(){
        auto t=take;
        auto error=t->input.poll();
        auto ms=t->clock.elapsed();
        if(t->received!=t->input.pcm.size()){
            t->received=t->input.pcm.size();t->lastData=ms;t->refresh();
        }else if(ms-t->lastData>5000 && error.isEmpty())error=tr("The microphone stopped supplying samples.");
        if(!error.isEmpty()){finishNarration(true,error);return;}
        // The editor may drop video frames. Never drop samples to match them.
        int n=t->first+int(ms*s.fps/1000.);
        if(n>=t->end){finishNarration(true);return;}
        if(t->playback){s.frame=n;audio.pump();}
    }
    QString insertNarration(NarrationTake &t){
        bool create=!t.lane;
        int lane=create?s.lanes+1:t.lane;
        if(!create && (!s.tracks.contains(lane) || s.tracks[lane].kind!=1))
            return tr("The selected track is no longer a sound track.");
        if(!loadWave(lane,t.relative))return tr("Source could not load the recorded file.");
        auto &source=waves[t.relative];
        if(source.rate!=t.input.rate || source.channels!=1 || source.bytes!=t.input.pcm){
            waves.remove(t.relative);
            return tr("A different sound with this name was found on the search path.");
        }
        Session::Lane target=create?Session::Lane{t.name,QUuid::createUuid().toRfc4122().toHex(),
            s.trackHost.prototype,true,t.group}:s.tracks[lane];
        if(create)target.kind=1;
        Clip clip=soundClip(lane,t.relative,t.first,SoundSettings(),&target);
        if(clip.state.duration<=0)return tr("No time remains for a clip here.");
        auto command=new NarrationEdit(clip,target,create);
        if(!command->install()){delete command;return tr("The sound track did not accept this take.");}
        history.push(command);updateMonitor();clipMode();timeline->selectSound(clip);
        return {};
    }
    void finishNarration(bool keep,QString error=QString()){
        auto t=take;if(!t)return;
        take=nullptr;
        t->hide();t->deleteLater();
        auto stopped=t->input.stop();
        if(error.isEmpty())error=stopped;
        pause();s.frame=t->reset;timeline->reveal();
        if(!keep){statusBar()->showMessage(tr("Narration discarded."),3000);return;}
        // The GUI can run past the out point between ticks. Trim only the tail.
        auto samples=qRound64(double(t->end-t->first)*t->input.rate/s.fps);
        if(samples<t->input.pcm.size()/2)t->input.pcm.truncate(2*int(samples));
        auto problem=publishNarration(t->path,t->input.pcm,t->input.rate);
        if(problem.isEmpty()){
            problem=insertNarration(*t);
            if(problem.isEmpty())statusBar()->showMessage(tr("Recorded %1").arg(t->relative),8000);
            else problem+=tr("\nRecording saved to %1").arg(QDir::toNativeSeparators(t->path));
        }
        if(!error.isEmpty() && problem.isEmpty())problem=tr("The available audio was kept.");
        if(!problem.isEmpty())QMessageBox::warning(this,tr("Record Narration"),error.isEmpty()?problem:error+"\n"+problem);
    }
