    // Retail PreviewSelectedSoundClips_175800 schedules the selection from
    // its earliest start. Stream it independently of playhead and transport.
    PreviewMix selectionAudio;
    void previewSelectedSounds(){
        QSet<QString> ids;
        qint64 first=LLONG_MAX,last=LLONG_MIN;
        QString endClip;
        int missing=0,selected=0;
        for(const auto &c:s.clips)if(c.lane && timeline->hasClip(c.id)){
            ++selected;
            if(!loadWave(c.lane,c.wave)){++missing;continue;}
            PreviewMix::Envelope span(c.ref,c.state);
            if(span.end<=span.begin)continue;
            first=qMin(first,span.begin);
            if(span.end>last){last=span.end;endClip=c.id;}
            ids.insert(c.id);
        }
        // Retail first stops a running preview (Timer32c active) and returns,
        // whatever is selected. Otherwise it checks the latest-ending selected
        // clip against both the pending and playing clips, and stops sounds
        // (and may return) only when sound clips are selected.
        if(selectionAudio.device){stopAudition();return;}
        if(selected){
            bool cancel=selectionAudio.device && selectionAudio.auditionIds.contains(endClip);
            stopAudition();
            if(cancel)return;
        }
        if(missing)statusBar()->showMessage(tr("Could not load %n selected sound(s).",nullptr,missing),5000);
        // Lines 126-146: then trigger the DmeGameTempEnt targets of the
        // selected channels clips, with or without selected sounds.
        QVector<void*> channelClips;
        for(const auto &t:s.tracks)for(const auto &c:t.elements)
            if(c.ref.clip && c.clipType==QLatin1String("DmeChannelsClip") && timeline->hasClip(c.id))channelClips<<c.ref.clip;
        if(!channelClips.isEmpty()){
            QtPreviewTempEnts(channelClips.constData(),int(channelClips.size()));
            ++s.revision; // Apply the scene again so the queued effects fire.
        }
        if(ids.isEmpty())return;
        pause();
        if(!selectionAudio.play(-1,0,false,ids,first,last))
            statusBar()->showMessage(tr("Could not open audio output."),5000);
    }
    // CMovieDoc::SoundThink (0x2a05c0): while paused, any head move (drag,
    // frame step, seek) plays the mix under the new head. Retail's engine
    // keeps it until the next think resets it; one frame or 100 ms,
    // whichever is longer, is the x64 slice. Session mute silences it and
    // a running selection preview keeps the device.
    int scrubSoundFrame=-1,scrubSoundClips=-1;
    bool scrubSoundPaused=false;
    void scrubSoundTick(){
        const int last=scrubSoundFrame;
        const bool reloaded=scrubSoundClips!=s.clipRevision,wasPaused=scrubSoundPaused;
        scrubSoundFrame=s.frame;scrubSoundClips=s.clipRevision;
        // The first paused tick only records the head, so stopping the
        // transport (or a review return) is not heard as a scrub.
        scrubSoundPaused=!running && !movie && !take && !inGame && !openRequested;
        if(!scrubSoundPaused || !wasPaused || reloaded || last<0 || last==s.frame)return;
        if(mute->isChecked() || selectionAudio.device || waves.isEmpty() || s.fps<=0)return;
        const qint64 count=qMax<qint64>(PreviewMix::frameSample(s.frame+1)-PreviewMix::frameSample(s.frame),PreviewMix::Rate/10);
        audio.scrub(s.frame,count);
    }
    QByteArray auditionBuffer;
    void stopAudition(){
        selectionAudio.stop();
        if(auditionBuffer.isEmpty())return;
        PlaySoundW(nullptr,nullptr,0);
        auditionBuffer.clear();
    }
    void auditionSound(int index,bool explorer){
        if(index<0 || index>=s.clips.size() || !s.clips[index].lane)return;
        const auto clip=s.clips[index];
        if(explorer){
            char path[4096]={};
            if(QtLooseSoundPath(clip.wave.toUtf8().constData(),path,sizeof(path)))selectAssetInExplorer(path);
            else statusBar()->showMessage(tr("No loose sound file for %1. It may be in a mounted archive.").arg(clip.wave),6000);
            return;
        }
        if(!loadWave(clip.lane,clip.wave)){
            QMessageBox::warning(this,tr("Play Sound"),tr("Could not load sound/%1.").arg(clip.wave));return;
        }
        const auto &wave=waves[clip.wave];
        if(wave.rate<=0 || wave.channels<1 || wave.channels>2 || wave.bytes.isEmpty())return;
        const auto &binding=s.tracks[clip.lane].binding;
        double gain=clip.ref.gameSound?double(clip.mix.gain)*binding.trackGain*binding.auditionParentGain:1.;
        if(!playPickerWave(wave,gain,1.))QMessageBox::warning(this,tr("Play Sound"),tr("Could not open audio output."));
    }
    bool playPickerWave(const Pcm &wave,double gain,double pitch){
        if(wave.rate<=0 || wave.channels<1 || wave.channels>2 || wave.bytes.isEmpty())return false;
        // PlaySound keeps the supplied RIFF memory until asynchronous playback
        // ends. Retain it across calls and stop the previous audition first.
        stopAudition();
        auto &riff=auditionBuffer;
        int rate=qMax(1,qRound(wave.rate*pitch));
        QDataStream data(&riff,QIODevice::WriteOnly);data.setByteOrder(QDataStream::LittleEndian);
        data.writeRawData("RIFF",4);data<<quint32(36+wave.bytes.size());
        data.writeRawData("WAVEfmt ",8);data<<quint32(16)<<quint16(1)<<quint16(wave.channels);
        data<<quint32(rate)<<quint32(rate*wave.channels*2)<<quint16(wave.channels*2)<<quint16(16);
        data.writeRawData("data",4);data<<quint32(wave.bytes.size());data.writeRawData(wave.bytes.constData(),wave.bytes.size());
        if(data.status()==QDataStream::Ok && qIsFinite(gain) && gain!=1.){
            auto samples=reinterpret_cast<qint16*>(riff.data()+44);
            for(qsizetype i=0;i<wave.bytes.size()/2;++i)
                samples[i]=qint16(qRound(qBound(-32768.,samples[i]*gain,32767.)));
        }
        return data.status()==QDataStream::Ok && PlaySoundW(reinterpret_cast<LPCWSTR>(riff.constData()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
    }
