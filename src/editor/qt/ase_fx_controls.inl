    void addAseFx(int model,QString path,int side){
        pause();
        const auto title=tr("Add Fire Weapon Effects");
        auto warn=[&](QString message){QMessageBox::warning(this,title,message);};
        const QString shot=s.uid(s.shotId);
        auto host=cameraGroups.value(shot).host;
        if(movie || take || inGame || scriptRunning || openRequested || shown!=s.frame || !host.shot ||
           !particleCatalog || !(s.fps>0)){warn(tr("Wait for the shot and particle catalog to load."));return;}

        auto sample=[&](const char *name,const char *fallback,ModelPose &out){
            ModelPose p={};
            if(!QtModelAttachmentPose(model,name,&p) && !QtModelAttachmentPose(model,fallback,&p))return false;
            CameraPose v={p.x,p.y,p.z,p.pitch,p.yaw,p.roll,0,0};
            if(!host.local(host.shot,v))return false;
            out={v.x,v.y,v.z,v.pitch,v.yaw,v.roll,0,0};return true;
        };
        ModelPose flash={},shell={};
        bool haveFlash=sample(side<0?"muzzle_flash_l":side>0?"muzzle_flash_r":"muzzle_flash","muzzle",flash);
        bool haveShell=sample(side<0?"shell_l":side>0?"shell_r":"shell","eject_brass",shell);
        if(!haveFlash && !haveShell){warn(tr("The current pose has no usable effect attachments."));return;}
        auto preset=AseFx::lookup(path);
        QString sound,main,extra;
        if(preset){
            sound=utf(preset->sound);
            if(haveFlash)main=utf(preset->flash);
            if(haveShell)extra=utf(preset->shell);
        }
        auto loaded=[](const QString &name){return name.isEmpty() || particleCatalog->Load("",name.toUtf8());};
        bool tracer=haveFlash && loaded("weapon_tracers");
        int frame=s.frame;
        if(!preset || !loaded(main) || !loaded(extra) || (!main.isEmpty() && !tracer)){
            QDialog dialog(this);dialog.setWindowTitle(title);
            QFormLayout form(&dialog);
            form.addRow(new QLabel(tr("Choose mounted effects for %1. Blank fields are skipped.").arg(QFileInfo(path).fileName())));
            QStringList names;
            particleCatalog->List("",&names,[](void *ctx,const char *name){
                if(name && *name)static_cast<QStringList*>(ctx)->append(utf(name));
            });
            names.removeDuplicates();names.sort(Qt::CaseInsensitive);names.prepend(QString());
            QComboBox a,b;
            auto choice=[&](QString label,QComboBox &box,QString value){
                box.setEditable(true);box.addItems(names);box.setCurrentText(value);
                box.completer()->setCaseSensitivity(Qt::CaseInsensitive);box.completer()->setFilterMode(Qt::MatchContains);
                form.addRow(label,&box);
            };
            if(haveFlash)choice(tr("Flash"),a,main);
            if(haveShell)choice(tr("Casing"),b,extra);
            QCheckBox traces(tr("Include tracers with flash"));traces.setChecked(tracer);traces.setEnabled(tracer);
            if(haveFlash)form.addRow(&traces);
            QLineEdit audio(sound);audio.setPlaceholderText(tr("Relative to sound/"));form.addRow(tr("Sound"),&audio);
            QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
            connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
            connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);form.addRow(&buttons);
            if(dialog.exec()!=QDialog::Accepted)return;
            main=a.currentText().trimmed();extra=b.currentText().trimmed();
            tracer=traces.isChecked();sound=audio.text().trimmed();
            if(!loaded(main) || !loaded(extra)){warn(tr("A selected particle system could not be loaded."));return;}
        }
        if(frame!=s.frame || shot!=s.uid(s.shotId) || openRequested || movie)return;
        int duration=0;
        if(!sound.isEmpty()){
            // Script waves may carry any Source sound prefix, not only ')'.
            auto file=sound;
            while(!file.isEmpty() && QStringLiteral("*#@<>^)(}$~&?").contains(file.front()))file.remove(0,1);
            if(loadWave(1,file)){
                auto &pcm=waves[file];
                duration=qRound(10000.*pcm.count()/pcm.rate);
            }else if(QMessageBox::question(this,title,tr("Could not load %1. Add effects without sound?").arg(file))!=QMessageBox::Yes)return;
        }
        if(main.isEmpty() && extra.isEmpty() && duration<=0){warn(tr("No effects are available for this model."));return;}
        QtLog clock={};clock.film=s.film;clock.shot=host.shot;clock.fps=s.fps;
        int start;
        if(!particleShotTick(clock,frame,false,start) || !particleSpanFits(start,qint64(start)+duration)){
            warn(tr("The shot cannot represent this effect time."));return;
        }
        try{
            QVector<AseFx::Burst> bursts;
            auto add=[&](ModelPose pose,QString type,double seconds,bool line=false){
                int length;
                if(!particleShotTick(clock,s.fps*seconds,true,length) || length<=0 || !particleSpanFits(start,qint64(start)+length))
                    throw std::runtime_error("Effect lifetime exceeds the shot time range.");
                bursts.append(AseFx::Burst{pose,type,length,line});
            };
            if(!main.isEmpty()){
                if(tracer)add(flash,"weapon_tracers",1,true);
                add(flash,main,.5);
            }
            if(!extra.isEmpty())add(shell,extra,3);
            ClipHistory::Change step;step.label=title;step.from.frame=frame;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            QByteArray before;QMap<int,int> copies;
            auto error=renderBase(before,nullptr,copies);
            if(error.isEmpty()){
                auto after=AseFx::write(before,shot,start,bursts,main.isEmpty()?nullptr:&flash,haveFlash?flash:shell,sound,duration);
                error=finishTrackStructure(step,before,after,copies,frame);
            }
            if(!error.isEmpty())warn(error);
        }catch(const std::exception &e){warn(utf(e.what()));}
    }
