    // Bake one stereo stem per clip. Keep disabled items editable, and avoid
    // depending on the receiving NLE having Source's mounted search paths.
    QString writeSoundXML(const QString &path,const QStringList &ids){
        if(!(s.fps>0) || !qIsFinite(s.fps))return tr("Invalid sequence frame rate.");
        QFileInfo info(path);
        QTemporaryDir media(info.absolutePath()+"/"+info.completeBaseName()+" Audio-XXXXXX");
        if(!media.isValid())return media.errorString();
        QVector<SoundXML::Entry> entries;
        for(const auto &c:s.clips){
            if(!c.lane)continue;
            auto lane=s.tracks.constFind(c.lane);
            const Clip *owner=soundOwner(c.ref);
            if(!ids.isEmpty() && !ids.contains(c.id) && !ids.contains(c.trackId) &&
               !(owner && ids.contains(owner->id)) && !(lane!=s.tracks.cend() && ids.contains(lane->groupKey)))continue;
            if(lane==s.tracks.cend() || (c.ref.ownerShot && !owner))return tr("Missing parent for %1.").arg(c.name);
            SoundXML::Entry item;
            item.trackId=c.trackId;item.trackName=lane->name;item.name=c.name.isEmpty()?c.wave:c.name;
            // Round outwards to retain subframe attacks. The mixer fills the
            // fractional frame before the attack with silence.
            auto bounds=PreviewMix::Envelope(c.ref,c.state);
            if(owner){
                auto cut=PreviewMix::Envelope(owner->ref,owner->state);
                bounds.begin=qMax(bounds.begin,cut.begin);bounds.end=qMin(bounds.end,cut.end);
            }
            bounds.begin=qMax<qint64>(0,bounds.begin);
            bounds.end=qMin(bounds.end,PreviewMix::frameSample(s.count));
            if(bounds.end<=bounds.begin)continue;
            item.start=qFloor(bounds.begin*s.fps/PreviewMix::Rate);
            item.end=qCeil(bounds.end*s.fps/PreviewMix::Rate);
            if(PreviewMix::frameSample(item.start+1)<=bounds.begin)++item.start;
            if(PreviewMix::frameSample(item.end-1)>=bounds.end)--item.end;
            item.duration=item.out=item.end-item.start;
            item.enabled=!(c.state.muted || c.state.trackMuted || s.inheritedMute(c) ||
                           (owner && (owner->state.muted || owner->state.trackMuted)));
            // CollectSounds_2e4cc0: only an explicit sound clip selection keeps
            // muted items (written disabled). Track, group, shot and sequence
            // scopes skip muted or soloed-out clips, tracks and groups.
            if(!ids.contains(c.id) && (!item.enabled || s.excludedBySolo(c)))continue;
            item.sampleRate=PreviewMix::Rate;item.channels=2;
            item.path=media.filePath(QString("clip-%1.wav").arg(entries.size()+1,4,10,QChar('0')));
            if(!waves.contains(c.wave) && !loadWave(c.lane,c.wave))return tr("Cannot decode %1.").arg(c.wave);
            const float gain=lane->binding.groupGain*lane->binding.trackGain*c.mix.gain;
            const double speed=double(c.ref.scale)*c.ref.pitch*c.ref.parentScale;
            if(!qIsFinite(gain) || gain<0 || !qIsFinite(speed) || speed<=0)return tr("Invalid playback parameters for %1.").arg(item.name);
            QSet<QString> only{c.id};
            auto error=writeSoundMix(item.path,item.start,item.end,nullptr,&only,gain);
            if(!error.isEmpty())return item.name+": "+error;
            entries<<item;
        }
        if(entries.isEmpty())return tr("No sound clips intersect the sequence in this selection.");
        auto data=SoundXML::encode(entries,QFileInfo(s.file).completeBaseName(),s.count,s.fps);
        QSaveFile xml(path);
        if(!xml.open(QIODevice::WriteOnly) || xml.write(data)!=data.size() || !xml.commit())return xml.errorString();
        media.setAutoRemove(false);
        return {};
    }
    void exportSoundXML(const QStringList &ids){
        pause();
        auto title=tr("Export Final Cut Pro XML and Per-Clip WAV Files");
        auto path=editorFilePicker(this,settings,title,QFileInfo(s.file).absolutePath()+"/"+QFileInfo(s.file).completeBaseName()+".xml",true,"ExportFinalCutProXML",tr("XML Files (*.xml);;All Files (*.*)"),"xml");
        if(path.isEmpty())return;
        if(!path.endsWith(".xml",Qt::CaseInsensitive)){
            path+=".xml";
            if(QFile::exists(path) && QMessageBox::question(this,title,tr("Replace %1?").arg(path))!=QMessageBox::Yes)return;
        }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        auto error=writeSoundXML(path,ids);
        QApplication::restoreOverrideCursor();
        if(!error.isEmpty())QMessageBox::warning(this,title,error);
        else statusBar()->showMessage(tr("Saved XML and companion WAV files beside %1").arg(path),8000);
    }
