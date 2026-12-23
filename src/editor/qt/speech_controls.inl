    // CQExtractPhonemesDialog (0xfaff0, Ui_ExtractPhonemesDialog): Play Sound,
    // filter and wipe combos, Sample Rate/Filter Size, bookmarks, then
    // Extract, Reapply and Cancel. Character, timing source, strength and the
    // clip checkboxes are x64 additions and follow the retail controls.
    // Retail keeps the transcript, duration and results on each game sound
    // (FindOrAddPhonemeExtractionSettings), so they are saved with the
    // session and Reapply survives a reopen. The phoneme keys are already
    // live; fold them and the settings into one structural step.
    struct ExtractionWrite {QString clip,text;float duration;Phones results;};
    // `after` is the session rendered with the new keys, before the macro is undone.
    QString persistExtraction(const QByteArray &before,QByteArray after,const QVector<ExtractionWrite> &items,const QString &label,QSet<QString> &saved){
        using namespace SessionFile;
        if(items.isEmpty())return tr("No saved sound clips were extracted.");
        QSet<QString> done;
        try{
            dmx::Document src(dmx::Bytes(after.begin(),after.end()));
            DmxWriter out;out.import(src,after);
            QSet<int> old;
            int written=0;
            // Clips can share one game sound or settings element. Write each
            // once, from the last checked clip, as sequential writes would leave.
            QSet<int> sounds,sets;
            for(int n=int(items.size())-1;n>=0;--n){
                const auto &item=items[n];
                int clip=-1;
                for(int i=0;i<int(src.nodes.size());++i)if(clipGuid(src[i].guid.data())==item.clip){clip=i;break;}
                if(clip<0 || src[clip].type!="DmeSoundClip")continue;
                int sound=src[clip].ref("sound");
                if(sound<0 || src[sound].type!="DmeGameSound")continue;
                auto link=src[sound].find("PhonemeExtractionSettings");
                if(link && link->kind!=1)continue;
                int set=link?src[sound].ref("PhonemeExtractionSettings"):-1;
                if(set>=0 && src[set].type!="DmElement")continue;
                if(sounds.contains(sound) || (set>=0 && sets.contains(set)))continue;
                sounds.insert(sound);if(set>=0)sets.insert(set);
                done.insert(item.clip);
                QByteArray list=word(int(item.results.size()));
                for(const auto &phone:item.results){
                    int tag=out.add("DmElement",phone.name.toUtf8());
                    out.set(tag,"start",3,real(phone.start/10000.f));out.set(tag,"end",3,real(phone.end/10000.f));
                    list+=word(tag);
                }
                const auto text=item.text.left(65535).toUtf8();
                if(set<0){
                    set=out.add("DmElement","PhonemeExtractionSettings");
                    out.set(set,"text",5,out.text(text));out.set(set,"duration",3,real(item.duration));
                    out.set(set,"results",15,list);
                    out.replaceField(src,sound,"PhonemeExtractionSettings",1,word(set));
                }else{
                    for(int ref:src[set].refs("results"))if(ref>=0)old.insert(ref);
                    out.replaceField(src,set,"text",5,out.text(text));
                    out.replaceField(src,set,"duration",3,real(item.duration));
                    out.replaceField(src,set,"results",15,list);
                }
                ++written;
            }
            if(!written)return tr("The extracted sound clips are not game sounds in the saved session.");
            after=out.encode();
            // Drop the replaced result tags unless something else uses them.
            if(!old.isEmpty())for(int i=0;i<int(src.nodes.size());++i)for(const auto &a:src[i].attrs){
                if(a.name=="results" && src[i].name=="PhonemeExtractionSettings")continue;
                for(int ref:a.refs)old.remove(ref);
            }
            if(!old.isEmpty()){
                dmx::Document replaced(dmx::Bytes(after.begin(),after.end()));
                DmxWriter compact;compact.import(replaced,after);
                compact.eraseElements(replaced,old);after=compact.encode();
            }
        }catch(const std::exception &e){return utf(e.what());}
        ClipHistory::Change step;step.label=label;restoreLayerSelection(step,{});
        auto error=finishStructure(step,before,after,s.frame);
        if(error.isEmpty())saved=done;
        return error;
    }
    // fromSet: the Animation Set Editor context menu. Retail
    // extractphonemes_962b0.cpp:56-111 needs selected non-transform controls
    // of the clicked set and selected, unmuted sound clips on unmuted tracks,
    // and lists only those clips.
    void extractDialog(int selectedClip,bool fromSet=false,int set=-1){
        pause();
        auto shot=speechShot();
        if(!shot){statusBar()->showMessage(tr("Place the playhead in a shot."),6000);return;}
        if(fromSet){
            bool controlled=false;
            for(const auto &id:std::as_const(selectedScalars)){
                auto c=curveFor(id);
                if(c && c->shot==s.shotId && (!models.contains(set) || c->model==set)){controlled=true;break;}
            }
            if(!controlled){
                QMessageBox::warning(this,tr("Extract Phonemes"),tr("Facial controls need to be selected to extract phonemes."));return;
            }
            bool sounded=false;
            for(const auto &clip:s.clips)if(!clip.wave.isEmpty() && !clip.state.muted && !clip.state.trackMuted &&
                timeline->hasClip(clip.id)){sounded=true;break;}
            if(!sounded){
                QMessageBox::warning(this,tr("Extract Phonemes"),tr("At least one sound clip must be selected to extract phonemes."));return;
            }
        }
        QDialog dlg(this);dlg.setWindowTitle(tr("Extract Phonemes"));dlg.resize(760,520);
        QVBoxLayout lay(&dlg);
        QComboBox actor;
        QSet<int> eligible;
        for(const auto &c:curves)if(c.shot==s.shotId && c.model!=-1)eligible.insert(c.model);
        for(auto it=models.constBegin();it!=models.constEnd();++it)if(eligible.contains(it.key()))
            actor.addItem(it.value()->text(0),it.key());
        if(!actor.count()){QMessageBox::information(this,dlg.windowTitle(),tr("This shot has no editable character flexes."));return;}
        int current=actor.findData(fromSet && models.contains(set)?set:selectedCharacter());if(current>=0)actor.setCurrentIndex(current);
        auto top=new QFormLayout;lay.addLayout(top);top->addRow(tr("Character"),&actor);
        QTableWidget clips(0,4);clips.setHorizontalHeaderLabels(QStringList()<<tr("Sound clip")<<tr("Start")<<tr("WAV tags")<<tr("Transcript (optional)"));
        clips.verticalHeader()->hide();clips.horizontalHeader()->setStretchLastSection(true);
        clips.setColumnWidth(0,255);clips.setColumnWidth(1,88);clips.setColumnWidth(2,70);
        clips.setSelectionBehavior(QAbstractItemView::SelectRows);clips.setAlternatingRowColors(true);
        QVector<SpeechSpan> spans;
        QVector<StoredExtraction> stored;
        for(int i=0;i<s.clips.size();++i){
            if(fromSet && i!=selectedClip && !timeline->hasClip(s.clips[i].id))continue;
            SpeechSpan span;if(!span.bind(i,*shot))continue;
            int row=spans.size();clips.insertRow(row);
            auto &clip=s.clips[i];QString text;
            span.phones=wavePhones(waves[clip.wave],&text);
            // ctor_view.cpp:115-131: the stored transcript wins over the WAV sentence.
            stored.append(readExtraction(clip));
            if(!stored.last().text.isEmpty())text=stored.last().text;
            auto name=new QTableWidgetItem(QFileInfo(clip.wave).fileName());
            name->setToolTip(clip.track+"\n"+clip.wave);
            // Retail 0x962b0 passes every selected, unmuted sound clip.
            bool picked=i==selectedClip || timeline->hasClip(clip.id);
            name->setCheckState(picked?Qt::Checked:Qt::Unchecked);clips.setItem(row,0,name);
            clips.setItem(row,1,new QTableWidgetItem(s.time(clip.begin)));
            clips.setItem(row,2,new QTableWidgetItem(QString::number(span.phones.size())));
            clips.setItem(row,3,new QTableWidgetItem(text));
            for(int k=0;k<3;++k)clips.item(row,k)->setFlags(clips.item(row,k)->flags() & ~Qt::ItemIsEditable);
            spans.append(span);
        }
        if(spans.isEmpty() || (selectedClip>=0 && ![&](){for(auto &span:spans)if(span.clip==selectedClip)return true;return false;}())){
            QMessageBox::information(this,dlg.windowTitle(),tr("Choose an audible sound clip that overlaps the shot at the playhead. Check clip and track mutes."));return;
        }
        if(spans.size()==1)clips.item(0,0)->setCheckState(Qt::Checked);
        for(int row=0;row<spans.size();++row)if(clips.item(row,0)->checkState()==Qt::Checked){clips.setCurrentCell(row,0);break;}
        lay.addWidget(&clips);
        auto playRow=new QHBoxLayout;lay.addLayout(playRow);
        QPushButton playSound(tr("Play Sound"));playSound.setObjectName("playSoundButton");
        playRow->addWidget(&playSound);playRow->addStretch(1);
        lay.addSpacing(10);
        // Item data is the Qt SpeechBake filter: 0 fixed width, 1 linear, 2 hold.
        QComboBox filterMode;filterMode.setObjectName("filterComboBox");
        filterMode.addItem(tr("Hold values between keys"),2);
        filterMode.addItem(tr("Linearly interpolate values between keys"),1);
        filterMode.addItem(tr("Hold values and linearly falloff before and after"),0);
        filterMode.setCurrentIndex(2);lay.addWidget(&filterMode);
        // Item data is the Qt wipe: 0 under each sound, 1 first through last, 2 shot.
        QComboBox replace;replace.setObjectName("wipeComboBox");
        replace.addItem(tr("Clear facial logs between first and last selected clips"),1);
        replace.addItem(tr("Clear facial logs for entire clip"),2);
        replace.addItem(tr("Only clear facial logs within each selected clip"),0);
        replace.setCurrentIndex(0);lay.addWidget(&replace);
        auto grid=new QGridLayout;lay.addLayout(grid);
        QLabel rateLabel(tr("Sample Rate:")),sizeLabel(tr("Filter Size:"));
        QLineEdit rate(QStringLiteral("20")),filterSize(QStringLiteral("0.08"));
        rate.setObjectName("sampleRateLineEdit");filterSize.setObjectName("filterSizeLineEdit");
        for(auto edit:{&rate,&filterSize}){
            edit->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);edit->setMaximumWidth(50);
            auto check=new QDoubleValidator(0,100000,6,edit);check->setLocale(QLocale::c());
            check->setNotation(QDoubleValidator::StandardNotation);edit->setValidator(check);
        }
        rate.setToolTip(tr("Samples per second"));filterSize.setToolTip(tr("Seconds"));
        grid->addWidget(&rateLabel,0,0);grid->addWidget(&rate,0,1);
        grid->addWidget(&sizeLabel,1,0);grid->addWidget(&filterSize,1,1);grid->setColumnStretch(2,1);
        QCheckBox bookmarks(tr("Create bookmarks at phoneme start times"));bookmarks.setObjectName("createBookmarksCheckBox");
        bookmarks.setEnabled(markTracks.contains(s.uid(s.shotId)));lay.addWidget(&bookmarks);
        auto options=new QFormLayout;lay.addLayout(options);
        QComboBox method;
        method.addItems(QStringList()<<tr("Prefer WAV phonemes, otherwise analyze speech")<<tr("Use WAV phonemes only")<<tr("Analyze English speech offline"));
        method.setToolTip(tr("The transcript guides offline analysis. Leave it blank to detect phones from sound alone."));
        options->addRow(tr("Timing"),&method);
        QSpinBox strength;strength.setRange(1,200);strength.setValue(100);strength.setSuffix(tr("%"));
        options->addRow(tr("Strength"),&strength);
        QLabel note(tr("Check the dialogue clips for this character. Extraction replaces keys on the selected facial controls, or on every phoneme control when none are selected, and clears their shot overrides. The transcript and timing are saved with each game sound, so Reapply reuses them after the session is reopened. Ctrl+Z undoes the operation."));
        note.setWordWrap(true);lay.addWidget(&note);
        lay.addSpacing(10);
        auto buttons=new QHBoxLayout;lay.addLayout(buttons);buttons->addStretch(1);
        QPushButton extract(tr("Extract")),reapply(tr("Reapply")),cancel(tr("Cancel"));
        extract.setObjectName("extractButton");reapply.setObjectName("reapplyButton");cancel.setObjectName("cancelButton");
        extract.setDefault(true);
        buttons->addWidget(&extract);buttons->addWidget(&reapply);buttons->addWidget(&cancel);
        connect(&extract,&QPushButton::clicked,&dlg,[&dlg]{dlg.done(1);});
        connect(&reapply,&QPushButton::clicked,&dlg,[&dlg]{dlg.done(2);});
        connect(&cancel,&QPushButton::clicked,&dlg,&QDialog::reject);
        connect(&playSound,&QPushButton::clicked,&dlg,[&]{
            int row=clips.currentRow();
            if(row>=0 && row<spans.size())auditionSound(spans[row].clip,false);
        });
        // CQExtractPhonemesDialog::OnUpdateUI: rate and size follow the
        // falloff filter, the wipe needs several clips and Reapply needs
        // results for every clip.
        auto updateUi=[&]{
            int checked=0;bool cached=true;
            for(int row=0;row<spans.size();++row)if(clips.item(row,0)->checkState()==Qt::Checked){
                ++checked;
                if(stored[row].results.isEmpty() && speechUnsaved.value(s.clips[spans[row].clip].id).isEmpty() && speechResults.value(s.clips[spans[row].clip].wave).isEmpty())cached=false;
            }
            bool fixed=filterMode.currentData().toInt()==0;
            rateLabel.setEnabled(fixed);rate.setEnabled(fixed);sizeLabel.setEnabled(fixed);filterSize.setEnabled(fixed);
            replace.setEnabled(checked>1);
            reapply.setEnabled(checked>0 && cached);
            playSound.setEnabled(clips.currentRow()>=0);
        };
        // Destroyed before the widgets, so teardown signals cannot reach them.
        QObject hook;
        connect(&filterMode,&QComboBox::currentIndexChanged,&hook,updateUi);
        connect(&clips,&QTableWidget::itemChanged,&hook,updateUi);
        connect(&clips,&QTableWidget::currentCellChanged,&hook,updateUi);
        updateUi();
        int result;
        while((result=dlg.exec())!=0){
            bool again=result==2;
            SpeechOptions opt;
            // OnExtract replaces a zero rate or size with 20 Hz and 0.08 s.
            bool ok=false;double hz=rate.text().toDouble(&ok);
            if(!ok || !(hz>0))hz=20;
            double seconds=filterSize.text().toDouble(&ok);
            if(!ok || !(seconds>0))seconds=.08;
            opt.rate=qBound(.01,hz,1000.);opt.width=qBound(1,qRound(qMin(seconds,10.)*10000),100000);
            opt.filter=filterMode.currentData().toInt();
            opt.intensity=strength.value()/100.f;opt.wipe=replace.currentData().toInt();
            opt.bookmarks=bookmarks.isEnabled() && bookmarks.isChecked();
            int handle=actor.itemData(actor.currentIndex()).toInt();
            FaceLibrary library;library.load(handle);SpeechBake bake;
            if(!bake.bind(library)){QMessageBox::warning(this,dlg.windowTitle(),tr("This character has no matching phoneme presets."));continue;}
            // Retail 0x962b0 extracts onto the selected non-transform controls.
            QSet<QString> chosen;
            for(const auto &id:std::as_const(selectedScalars))if(bake.controls.contains(id))chosen.insert(id);
            if(!chosen.isEmpty())bake.controls=chosen;
            QProgressDialog progress(again?tr("Reapplying phonemes..."):tr("Extracting phonemes..."),tr("Cancel"),0,spans.size()+1,this);
            progress.setWindowModality(Qt::ApplicationModal);progress.setMinimumDuration(250);
            QString error;
            QHash<QString,Phones> used,usedClips;
            QVector<ExtractionWrite> writes;
            for(int row=0;row<spans.size();++row){
                if(clips.item(row,0)->checkState()!=Qt::Checked)continue;
                auto span=spans[row];auto name=s.clips[span.clip].wave;
                progress.setLabelText(tr("Analyzing %1").arg(name));progress.setValue(row);
                if(progress.wasCanceled())return;
                if(again){
                    // OnReapply rebuilds the tags from the stored "results".
                    // Newer unsaved timing wins over the stored results.
                    span.phones=speechUnsaved.value(s.clips[span.clip].id);
                    if(span.phones.isEmpty())span.phones=stored[row].results.isEmpty()?speechResults.value(name):stored[row].results;
                    if(span.phones.isEmpty())error=tr("Previous results missing or invalid.  You must extract phonemes successfully at least once before you can reapply them.");
                }else if(method.currentIndex()==2 || (!method.currentIndex() && span.phones.isEmpty())){
                    span.phones.clear();
                    error=analyzeSpeech(waves[name],clips.item(row,3)->text(),span.phones,&progress);
                    if(progress.wasCanceled())return;
                }
                if(error.isEmpty() && span.phones.isEmpty())error=tr("No WAV phonemes found in %1. Choose offline analysis.").arg(name);
                if(error.isEmpty())error=bake.render(span,opt);
                if(!error.isEmpty())break;
                used[name]=span.phones;usedClips[s.clips[span.clip].id]=span.phones;
                const auto &wave=waves[name];
                if(!s.clips[span.clip].added)writes.append({s.clips[span.clip].id,clips.item(row,3)->text().simplified(),
                    wave.rate>0?float(wave.count()/double(wave.rate)):0.f,span.phones});
            }
            progress.hide();
            if(error.isEmpty() && bake.regions.isEmpty())error=tr("Check at least one dialogue clip.");
            // Snapshot before the keys change so one step covers keys and settings.
            QByteArray before;int beforeCount=0;
            const bool persist=error.isEmpty() && !writes.isEmpty() && !movie && !openRequested && !take && !inGame &&
                !scriptRunning && s.film && shown==s.frame && renderSession(before,beforeCount).isEmpty();
            if(error.isEmpty())error=bake.apply(history,opt,actor.currentText(),again);
            if(!error.isEmpty()){QMessageBox::warning(this,dlg.windowTitle(),error);updateUi();continue;}
            for(auto it=used.constBegin();it!=used.constEnd();++it)speechResults[it.key()]=it.value();
            QSet<QString> saved;
            if(persist){
                const auto step=history.index()>0?history.command(history.index()-1)->text():dlg.windowTitle();
                // Render the new keys first, return the live keys to the
                // snapshot, then load both edits as one step.
                QByteArray after;int afterCount=0;
                auto why=renderSession(after,afterCount);
                if(why.isEmpty()){
                    history.undo();
                    why=persistExtraction(before,after,writes,step,saved);
                    if(!why.isEmpty())history.redo();
                }
                if(!why.isEmpty())editorWarning("phonemes",tr("The extraction settings were not saved with the session: %1").arg(why));
            }
            for(auto it=usedClips.constBegin();it!=usedClips.constEnd();++it){
                if(saved.contains(it.key()))speechUnsaved.remove(it.key());
                else speechUnsaved[it.key()]=it.value();
            }
            timeline->update();selectControl();
            statusBar()->showMessage(tr("%1 phonemes applied to %2 controls on %3. %4 unmatched.").arg(bake.mapped).arg(bake.controls.size()).arg(actor.currentText()).arg(bake.unmapped),10000);
            break;
        }
    }
