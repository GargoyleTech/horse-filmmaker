    // Retail registers ChangeSound (0x107) but only displays a stub.
    // Work on the rendered session so unsaved tracks, clips and mix edits
    // participate in the same transaction as existing placements.
    QString replaceSelectedSound(const QStringList &ids,const SoundPicker::Entry &entry){
        using namespace SessionFile;
        if(ids.isEmpty() || openRequested || movie || take || inGame || scriptRunning)return tr("Cannot change sound now.");
        if(!loadWave(1,entry.file))return tr("Could not load sound/%1. No clips were changed.").arg(entry.file);
        try{
            QByteArray before;QMap<int,int> copies;
            auto error=renderBase(before,nullptr,copies);
            if(error.isEmpty())error=writeExportSizes(before);
            if(!error.isEmpty())return error;
            dmx::Document doc(dmx::Bytes(before.begin(),before.end()));
            DmxWriter out;out.import(doc,before);
            QMap<int,QList<int>> groups;
            for(const auto &id:ids){
                int clip=Transfer::find(doc,id);
                if(clip<=0 || doc[clip].type!="DmeSoundClip")return tr("A selected sound clip is no longer available.");
                int sound=doc[clip].ref("sound");
                if(sound<=0 || (doc[sound].type!="DmeGameSound" && doc[sound].type!="DmeSound"))
                    return tr("A selected clip has a missing or unsupported sound source.");
                groups[sound]<<clip;
            }
            QHash<int,int> refs;
            for(const auto &node:doc.nodes)for(const auto &field:node.attrs)
                for(int ref:field.refs)if(groups.contains(ref))++refs[ref];
            bool changed=false;
            for(auto it=groups.cbegin();it!=groups.cend();++it){
                int source=it.key();
                auto &sound=doc[source];
                auto read=[&](const char *key){
                    auto value=sound.str(key);return QString::fromUtf8(value.data(),int(value.size()));
                };
                QString old=read("soundname"),alias=read("gameSoundName");
                if(entry.file==old && entry.alias==alias)continue;
                changed=true;
                // Fork just the shared source. Selected placements that
                // shared a mix before this edit still share it afterwards.
                bool shared=refs.value(source)>it.value().size();
                int target=shared?out.duplicateNode(source):source;
                out.replaceFieldFrom(doc,source,target,"soundname",5,out.text(entry.file.toUtf8()));
                if(sound.type=="DmeGameSound" || sound.find("gameSoundName") || !entry.alias.isEmpty())
                    out.replaceFieldFrom(doc,source,target,"gameSoundName",5,out.text(entry.alias.toUtf8()));
                auto title=entry.alias.isEmpty()?entry.file:entry.alias;
                auto automatic=[&](int index){
                    QString name=ClipPaste::name(doc[index]);
                    return name.isEmpty() || name==old || (!alias.isEmpty() && name==alias);
                };
                if(automatic(source))out.rename(target,title.toUtf8());
                for(int clip:it.value()){
                    if(shared)out.replaceField(doc,clip,"sound",1,word(target));
                    if(automatic(clip))out.rename(clip,title.toUtf8());
                }
            }
            if(!changed)return {};
            auto after=out.encode();
            int count=0;
            error=encodeOverrides(before,count,copies);
            if(error.isEmpty())error=encodeOverrides(after,count,copies);
            if(!error.isEmpty())return error;
            ClipHistory::Change step;step.label=tr("Change Sound");step.from.frame=s.frame;
            step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            return finishStructure(step,before,after,s.frame);
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
    }
    // Volume lives on DmeGameSound, fades on individual DmeSoundClips.
    void editSoundLevels(QMap<int,SoundSettings> changes,const QString &title){
        QMap<const void*,float> shared;
        for(auto it=changes.cbegin();it!=changes.cend();++it){
            const auto &c=s.clips[it.key()];
            if(c.ref.soundSource && it->gain!=c.mix.gain)shared[c.ref.soundSource]=it->gain;
        }
        for(int i=0;i<s.clips.size();++i){
            const auto &c=s.clips[i];
            if(!c.lane || !shared.contains(c.ref.soundSource))continue;
            auto mix=changes.value(i,c.mix);mix.gain=shared.value(c.ref.soundSource);changes[i]=mix;
        }
        bool started=false;
        for(auto it=changes.cbegin();it!=changes.cend();++it)if(!(it.value()==s.clips[it.key()].mix)){
            if(!started){history.beginMacro(title);started=true;}
            history.push(new MixEdit(it.key(),it.value()));
        }
        if(started)history.endMacro();
    }
    void selectedSoundCommand(int index,const QString &op){
        if(openRequested || movie || index<0 || index>=s.clips.size() || !s.clips[index].lane)return;
        if(op=="preview"){previewSelectedSounds();return;}
        if(op=="explorer" || op=="play"){auditionSound(index,op=="explorer");return;}
        QVector<int> selected;
        for(int i=0;i<s.clips.size();++i)if(s.clips[i].lane && timeline->hasClip(s.clips[i].id))selected<<i;
        if(selected.isEmpty())return;
        if(op=="change"){
            if(take || inGame || scriptRunning)return;
            pause();
            const auto selection=timeline->clipIds;
            int lane=s.clips[index].lane,frame=s.frame;
            QStringList ids;
            for(int i:selected)ids<<s.clips[i].id;
            auto entries=pickSounds(lane,frame,false,ids.size());
            if(entries.size()!=1 || selection!=timeline->clipIds || movie || openRequested || take || inGame || scriptRunning)return;
            auto error=replaceSelectedSound(ids,entries.first());
            if(!error.isEmpty())QMessageBox::warning(this,tr("Change Sound"),error);
            return;
        }
        if(op=="show" || op=="hide"){
            const bool on=op=="show";
            QVector<int> changed;
            for(int i:selected)if(s.clips[i].showWave!=on)changed<<i;
            if(!changed.isEmpty()){
                // ShowSelectedClipWaveforms names its undo with the plural.
                auto edit=new WaveVisibilityEdit(changed,on);
                edit->setText(on?tr("Show Waveforms"):tr("Hide Waveforms"));
                history.push(edit);
            }
        }else if(op=="recalculate"){
            pause();
            QSet<QString> paths;
            for(int i:selected)if(!s.clips[i].wave.isEmpty())paths.insert(s.clips[i].wave);
            int refreshed=0;
            QApplication::setOverrideCursor(Qt::WaitCursor);
            for(const auto &path:paths){
                if(!s.trackHost.prototype.load)continue;
                // ReadWave only publishes a new PCM buffer on successful decode.
                auto previous=waves.value(path).bytes;
                s.trackHost.prototype.load(path.toUtf8());
                auto pcm=waves.constFind(path);
                if(pcm!=waves.cend() && pcm->bytes.constData()!=previous.constData())++refreshed;
            }
            QApplication::restoreOverrideCursor();
            if(refreshed){++s.audioRevision;updateMonitor();}
            statusBar()->showMessage(tr("Recalculated %1 of %2 sound sources.").arg(refreshed).arg(paths.size()),5000);
        }else if(op=="volume"){
            pause();
            QMap<int,SoundSettings> levels;
            float initial=1;
            for(int i:selected){
                const auto &c=s.clips[i];if(!c.ref.gameSound)continue;
                initial=levels.isEmpty()?c.mix.gain:initial==c.mix.gain?initial:1.f;
                levels[i]=c.mix;
            }
            if(levels.isEmpty()){statusBar()->showMessage(tr("Select a game sound to change its volume."),5000);return;}
            bool ok=false;
            auto ids=timeline->clipIds;
            QSet<const void*> sources;
            for(auto it=levels.cbegin();it!=levels.cend();++it)
                if(s.clips[it.key()].ref.soundSource)sources.insert(s.clips[it.key()].ref.soundSource);
            int affected=0,outside=0;
            for(int i=0;i<s.clips.size();++i){
                const auto &clip=s.clips[i];
                if(!clip.lane || (!levels.contains(i) && !sources.contains(clip.ref.soundSource)))continue;
                ++affected;if(!levels.contains(i))++outside;
            }
            const auto prompt=outside?
                tr("Enter volume. This affects %1 sound clips, including %2 outside the selection that share a sound source.").arg(affected).arg(outside):
                tr("Enter volume. This affects %n selected sound clip(s).",nullptr,affected);
            double value=QInputDialog::getDouble(this,tr("Edit Volume"),prompt,qBound(0.f,initial,1.f),0,1,4,&ok);
            if(!ok || openRequested || timeline->clipIds!=ids)return;
            for(auto &level:levels)level.gain=float(value);
            editSoundLevels(levels,tr("Set Clip Volume"));
        }
        timeline->update();
    }
    bool createSoundTrack(QString group="Sound"){
        pause();
        QString name=QInputDialog::getText(this,tr("New sound track"),tr("Name"),QLineEdit::Normal,
            tr("Sound %1").arg(s.lanes+1)).trimmed();
        if(name.isEmpty())return false;
        int count=0;
        for(const auto &t:s.tracks)if(t.kind==1){
            if(t.added)++count;
            if(t.name.compare(name,Qt::CaseInsensitive)==0){QMessageBox::warning(this,tr("Sound track"),tr("Choose a unique name."));return false;}
        }
        if(count>=256 || name.size()>128 || name.contains(QChar(0)))return false;
        int n=s.lanes;
        history.push(new SoundTrackEdit(name,group));
        if(s.lanes==n)return false;
        clipMode();timeline->showLastTrack();return true;
    }
    void updateMonitor(){
        bool any=false;
        for(const auto &c:s.clips)if(c.lane && waves.contains(c.wave)){any=true;break;}
        if(any && !mute->property("hadWaves").toBool())mute->setChecked(!qgetenv("SFM_QT_SILENT").isEmpty());
        mute->setProperty("hadWaves",any);
        if(!any){mute->setChecked(true);audio.stop();}
    }
    void soundDialog(int lane,int frame,QString path,int index=-1,bool packed=false){
        pause();
        if(index<0 && path.isEmpty()){insertPickedSounds(lane,frame,packed);return;}
        bool hasSoundTrack=false;
        for(const auto &t:s.tracks)if(t.kind==1){hasSoundTrack=true;break;}
        if(!hasSoundTrack && !createSoundTrack())return;
        bool adding=index<0;
        SoundSettings initial;
        if(adding && packed){
            if(!path.startsWith("sound/"))return;
            path.remove(0,6);
        }else if(adding){
            path=QDir::fromNativeSeparators(path);
            int pos=path.lastIndexOf("/sound/",-1,Qt::CaseInsensitive);
            if(pos<0){
                QMessageBox::warning(this,tr("Add sound"),tr("Choose a WAV or MP3 inside a mounted mod's sound folder."));return;
            }
            settings.setValue("waveFolder",QFileInfo(path).absolutePath());
            path=path.mid(pos+7);
        }else{
            if(index>=s.clips.size() || !s.clips[index].lane)return;
            const auto &clip=s.clips[index];
            lane=clip.lane;path=clip.wave;initial=clip.mix;frame=clip.begin;
        }
        QDialog dlg(this);dlg.setWindowTitle(adding?tr("Add Sound Clip"):tr("Sound Properties"));
        QFormLayout fields(&dlg);
        QLineEdit name(path);name.setReadOnly(true);name.setMinimumWidth(295);fields.addRow(tr("Sound"),&name);
        if(!adding && s.clips[index].ref.gameSound){
            const auto &source=s.clips[index].ref;
            if(!s.clips[index].gameAlias.isEmpty()){
                auto script=new QLineEdit(s.clips[index].gameAlias,&dlg);script->setReadOnly(true);
                fields.addRow(tr("Script name"),script);
            }
            fields.addRow(tr("Pitch"),new QLabel(tr("%1 %").arg(qRound(source.pitch*100)),&dlg));
            auto vectorText=[](const float *v){
                return QString("(%1, %2, %3)").arg(v[0],0,'g',6).arg(v[1],0,'g',6).arg(v[2],0,'g',6);
            };
            auto details=new QLabel(tr("Level %1, channel %2, flags %3\nOrigin %4, direction %5\n%6")
                .arg(source.soundLevel).arg(source.soundChannel).arg(source.soundFlags)
                .arg(vectorText(source.soundOrigin),vectorText(source.soundDirection))
                .arg(source.soundStatic?tr("Static source"):tr("Dynamic source")),&dlg);
            details->setWordWrap(true);details->setTextInteractionFlags(Qt::TextSelectableByMouse);
            fields.addRow(tr("Game sound"),details);
            CameraPose listener={};
            if(audioListenerAt(PreviewMix::frameSample(s.frame),listener,nullptr)){
                float point[]={listener.x,listener.y,listener.z};
                auto position=new QLabel(vectorText(point),&dlg);
                position->setTextInteractionFlags(Qt::TextSelectableByMouse);
                fields.addRow(tr("Scene listener"),position);
            }
            auto notice=new QLabel(tr("Mono game sounds use dry spatial mixing when the scene listener is supported. Occlusion and DSP are not yet applied."),&dlg);
            notice->setWordWrap(true);fields.addRow(QString(),notice);
        }
        QComboBox tracks;
        for(auto it=s.tracks.constBegin();it!=s.tracks.constEnd();++it)
            if(it->kind==1)tracks.addItem(it->name,it.key());
        tracks.setCurrentIndex(qMax(0,tracks.findData(lane)));tracks.setEnabled(adding);
        fields.addRow(tr("Track"),&tracks);
        QSpinBox start;start.setRange(qMin(0,frame),qMax(frame,s.count-1));start.setValue(frame);start.setEnabled(adding);
        fields.addRow(tr("Start frame"),&start);
        QDoubleSpinBox gain,fadeIn,fadeOut;
        gain.setRange(0,1600);gain.setDecimals(3);gain.setValue(100.*initial.gain);gain.setSuffix(" %");
        fields.addRow(tr("Volume"),&gain);
        for(auto *fade:{&fadeIn,&fadeOut}){
            fade->setDecimals(1);fade->setRange(0,214748364.);fade->setSingleStep(10.);fade->setSuffix(tr(" ms"));
        }
        fadeIn.setValue(initial.fadeIn/10.);fadeOut.setValue(initial.fadeOut/10.);
        fields.addRow(tr("Fade in"),&fadeIn);fields.addRow(tr("Fade out"),&fadeOut);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        connect(&buttons,SIGNAL(accepted()),&dlg,SLOT(accept()));connect(&buttons,SIGNAL(rejected()),&dlg,SLOT(reject()));
        fields.addRow(&buttons);
        if(dlg.exec()!=QDialog::Accepted)return;
        SoundSettings level{float(gain.value()/100.),qRound(10*fadeIn.value()),qRound(10*fadeOut.value())};
        if(!adding){
            if(gain.value()==qRound64(initial.gain*100000.)/1000.)level.gain=initial.gain;
            if(!(level==initial))editSoundLevels({{index,level}},tr("Sound properties"));
        }else{
            lane=tracks.itemData(tracks.currentIndex()).toInt();
            if(!loadWave(lane,path)){
                QMessageBox::warning(this,tr("Add sound"),tr("Cannot read sound/%1 through Source. Choose a mounted WAV or MP3 up to 128 MiB. Compressed and multichannel audio requires FFmpeg.").arg(path));return;
            }
            Clip clip=soundClip(lane,path,start.value(),level);
            if(clip.state.duration<=0){
                auto owner=soundOwner(clip.ref);
                if(owner)QMessageBox::warning(this,tr("Add sound"),
                    tr("Choose a start frame inside %1 or select a different track.").arg(owner->name));
                return;
            }
            int old=s.clips.size();
            history.push(new SoundEdit(clip,old));
            if(old==s.clips.size()){QMessageBox::warning(this,tr("Add sound"),tr("The track rejected the clip."));return;}
            updateMonitor();clipMode();seek(start.value());timeline->selectSound(s.clips[old]);
        }
        timeline->update();
    }

    void soundExportDialog(){outputDialog(false,true);}
    bool exportSoundRange(const QString &path,int first,int stop,const ExportCuts &cuts){
        if(waves.isEmpty() || stop<=first)return false;
        const int sourceEnd=cuts.source(stop-1)+1;
        int missing=0;
        for(const auto &c:s.clips)if(c.lane && !s.excludedBySolo(c) && !c.state.muted && !c.state.trackMuted &&
            c.ref.volume>0 && !waves.contains(c.wave)){
            int lo=qMax(first,c.begin),hi=qMin(sourceEnd,c.end);
            if(auto shot=soundOwner(c.ref)){
                if(s.pictureGroupMuted || shot->state.muted || shot->state.trackMuted)continue;
                lo=qMax(lo,shot->begin);hi=qMin(hi,shot->end);
            }
            if(lo<hi && (cuts.spans.isEmpty() || std::any_of(cuts.spans.cbegin(),cuts.spans.cend(),
                [=](const ExportCuts::Cut &span){return lo<span.end && hi>span.start;})))++missing;
        }
        if(missing && QMessageBox::question(this,tr("Export Sound"),
            tr("%1 missing or unsupported clips will be silent. Continue?").arg(missing),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return false;
        if(missing)warnOmittedAudio(first,stop,cuts);
        QProgressDialog progress(tr("Mixing session audio..."),tr("Cancel"),0,100,this);
        progress.setWindowModality(Qt::WindowModal);progress.setAutoReset(false);
        QString error=writeSoundMix(path,first,stop,&progress,nullptr,-1,&cuts);
        bool canceled=progress.wasCanceled();progress.close();
        if(!error.isEmpty()){
            editorWarning("audio",tr("Export '%1', frames %2-%3: %4").arg(path).arg(first).arg(sourceEnd-1).arg(error));
            QMessageBox::warning(this,tr("Export Sound"),error);
        }
        else if(!canceled)statusBar()->showMessage(tr("Exported %1").arg(QDir::toNativeSeparators(path)),10000);
        return !canceled && error.isEmpty();
    }
