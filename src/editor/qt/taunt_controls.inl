    QString tauntModelContentDir(const QString &content,const QString &model){
        QFileInfo modelInfo(QDir::fromNativeSeparators(model));
        QFileInfo modelDir(modelInfo.path());
        if(modelDir.fileName().compare("hwm",Qt::CaseInsensitive)==0)modelDir=QFileInfo(modelDir.path());
        return QDir(content).filePath(QDir(modelDir.filePath()).filePath(modelInfo.baseName()));
    }
    QString tauntDefaultQc(const QString &content,const QString &model){
        return QDir(tauntModelContentDir(content,model)).filePath(QFileInfo(QDir::fromNativeSeparators(model)).baseName()+"_user_animations.qc");
    }
#include "taunt_dialog.inl"
    void exportTaunt(int handle){
        if(movie || openRequested || s.shotId==-1 || !models.contains(handle) || !(s.fps>0))return;
        pause();
        const auto title=tr("Export Taunt Animation");
        auto warn=[&](QString message){QMessageBox::warning(this,title,message);};
        AnimationFile::Rig rig;
        if(!animationRig(rig,handle,false,s.shotId,models[handle]->text(0)))return warn(tr("Cannot load the selected skeleton and animation."));
        TauntExport t;t.fps=s.fps;t.game=s.modPath;t.model=rig.model.path;t.map=s.map;t.session=s.file;
        t.mod=QDir::fromNativeSeparators(t.game).replace("/game/","/content/",Qt::CaseInsensitive);
        t.compiler=QDir::cleanPath(QDir(t.game).absoluteFilePath("../bin/studiomdl.exe"));
        t.qc=tauntDefaultQc(t.mod,t.model);
        const Clip *shot=nullptr;
        for(auto &clip:s.clips)if(!clip.lane && clip.id==s.uid(s.shotId)){shot=&clip;break;}
        const bool leaf=!shot && s.trackHost.filmId && clipGuid(s.trackHost.filmId)==s.uid(s.shotId);
        const auto &clock=s.trackHost.prototype.base;
        if((!shot && !leaf) || (shot && !(shot->ref.scale>0)) ||
           (leaf && (!clock.tick || !clock.film || !(clock.parentScale>0) || s.count<=0)))
            return warn(tr("No active shot with a valid clock."));
        t.shot=shot?shot->name:s.shot;t.note=shot?shot->note:QString();
        if(shot){
            double factor=shot->ref.scale*t.fps/10000.;
            t.hideStart=t.first=qFloor((shot->state.offset+0.5)*factor);
            t.end=qMax(t.first+1,qCeil((double(shot->state.offset)+shot->state.duration-0.5)*factor));
        }else{
            const double factor=t.fps/10000.;
            t.hideStart=t.first=qFloor((clock.tick(clock.film,0)+0.5)*factor);
            t.end=qMax(t.first+1,qCeil((clock.tick(clock.film,qRound(s.count*10000./t.fps))-0.5)*factor));
        }
        t.hideEnd=t.end-1;
        if(!chooseTaunt(t))return;
        if(QFileInfo(t.file)==QFileInfo(s.file) || QFileInfo(t.file)==QFileInfo(s.basePath))return warn(tr("Choose a different file from the current session."));
        if(t.zUp && !QtAnimationAxes(t.model.toUtf8(),rig.axes.size(),rig.axes.data(),true))return warn(tr("Cannot convert model axes."));
        QVector<TauntSound> sounds;
        for(auto &c:s.clips){
            // Retail CollectClipSounds_2e4990(...,false,false) skips muted clips,
            // tracks (IsMute(true) also honours solo) and muted track groups.
            if(!c.lane || c.wave.isEmpty() || c.state.muted || c.state.trackMuted ||
               s.excludedBySolo(c))continue;
            if(auto lane=s.tracks.constFind(c.lane);lane!=s.tracks.cend() && lane->binding.groupMuted)continue;
            if(c.ref.ownerShot && soundOwner(c.ref)!=shot)continue;
            auto seconds=[&](double tick){return (leaf || c.ref.ownerShot?tick:(tick-shot->state.start+shot->state.offset)*shot->ref.scale)/10000.;};
            double begin=seconds(c.state.start);
            if(begin<t.end/t.fps && seconds(double(c.state.start)+c.state.duration)>t.first/t.fps)sounds.append(TauntSound{c.wave,begin});
        }
        QByteArray data;
        auto error=TauntWriter::write(data,t,rig,sounds);if(!error.isEmpty())return warn(error);
        t.hideStart-=t.first;t.hideEnd-=t.first;
        auto include=t.qci?tauntQci(t,sounds):QByteArray{};
        if(t.qci && include.isEmpty())return warn(tr("Invalid sequence name or frame range."));
        QString sidecar=QFileInfo(t.file).dir().filePath(QFileInfo(t.file).completeBaseName()+".qci");
        auto save=[&](QString path,const QByteArray &bytes){
            QSaveFile f(path);
            if(f.open(QIODevice::WriteOnly) && f.write(bytes)==bytes.size() && f.commit())return true;
            warn(path+"\n"+f.errorString());return false;
        };
        if(!save(t.file,data) || (t.qci && !save(sidecar,include)))return;
        if(!t.compile)return;
        runCompileQc(QFileInfo(t.compiler).absoluteFilePath(),{"-nop4","-game",QDir(t.game).absolutePath(),QFileInfo(t.qc).absoluteFilePath()},
                     QFileInfo(t.qc).absolutePath());
    }
    // Retail CQRunCommandWithOutput (ctor 0xf2860, Run 0xf2b10): modeless
    // "Compile QC Output" window streaming stdout, stderr in firebrick, a
    // read-only Command line, Ok enabled on finish and Cancel terminating.
    void runCompileQc(const QString &program,const QStringList &arguments,const QString &directory){
        auto dialog=new QDialog(this);dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(tr("Compile QC Output"));
        // First child, so it is destroyed before the widgets its signals update.
        auto process=new QProcess(dialog);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,dialog);
        buttons->button(QDialogButtonBox::Ok)->setEnabled(false);
        auto output=new QTextEdit(dialog);output->setReadOnly(true);
        auto command=new QLineEdit(program+" "+arguments.join(" "),dialog);command->setReadOnly(true);
        auto layout=new QVBoxLayout(dialog);layout->addWidget(output,1);
        auto row=new QHBoxLayout;row->addWidget(new QLabel(tr("Command:"),dialog));row->addWidget(command,1);
        layout->addLayout(row);layout->addWidget(buttons);
        const QString geometryKey="CQRunCommandWithOutput_ver_1/windowgeometry";
        dialog->restoreGeometry(settings.value(geometryKey).toByteArray());
        // done() runs before WA_DeleteOnClose destroys the widgets: detach and
        // stop the process here so its teardown cannot reach deleted children.
        connect(dialog,&QDialog::finished,this,[this,dialog,process,geometryKey]{
            settings.setValue(geometryKey,dialog->saveGeometry());
            process->disconnect();
            // terminate() only posts WM_CLOSE, which console studiomdl ignores.
            if(process->state()!=QProcess::NotRunning)process->kill();
        });
        process->setWorkingDirectory(directory);
        auto append=[output](const QByteArray &bytes,bool error){
            // Insert raw chunks: pipe reads can split lines, and append() would
            // start a paragraph per chunk, drop indentation and sniff rich text.
            QTextCharFormat format;if(error)format.setForeground(QColor(178,34,34));
            output->moveCursor(QTextCursor::End);
            output->textCursor().insertText(QString::fromLocal8Bit(bytes),format);
            output->ensureCursorVisible();
        };
        connect(process,&QProcess::readyReadStandardOutput,dialog,[process,append]{append(process->readAllStandardOutput(),false);});
        connect(process,&QProcess::readyReadStandardError,dialog,[process,append]{append(process->readAllStandardError(),true);});
        connect(process,&QProcess::finished,dialog,[this,buttons,append](int code,QProcess::ExitStatus status){
            buttons->button(QDialogButtonBox::Ok)->setEnabled(true);
            // x64: retail adds no summary line; report a failed compile.
            if(code!=0 || status!=QProcess::NormalExit)append(("\n"+tr("QC compilation failed. Exit code %1.").arg(code)+"\n").toLocal8Bit(),true);
        });
        connect(process,&QProcess::errorOccurred,dialog,[process,buttons,append](QProcess::ProcessError e){
            if(e!=QProcess::FailedToStart)return;
            append((process->errorString()+"\n").toLocal8Bit(),true);
            buttons->button(QDialogButtonBox::Ok)->setEnabled(true);
        });
        connect(buttons,&QDialogButtonBox::accepted,dialog,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::reject);
        dialog->show();
        process->start(program,arguments,QIODevice::ReadWrite);
    }
