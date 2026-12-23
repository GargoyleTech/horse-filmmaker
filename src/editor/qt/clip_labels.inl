    // The retail name dialog takes its prefix and suffix from the first
    // selected clip. Keep selection order even for disjoint timeline rows.
    static QString clipNamePrefix(QString name,int &first){
        int i=int(name.size());
        while(i && name[i-1]>='0' && name[i-1]<='9')--i;
        first=qMax(1,name.mid(i).toInt());
        return name.left(i);
    }
    static QString numberedClipName(const QString &prefix,int first,int step,int digits,int index){
        qint64 n=qint64(first)+qint64(step?step:1)*index;
        return prefix+QString("%1").arg(n,qMax(0,digits),10,QChar('0'));
    }
    bool chooseClipNames(const QString &seed,const QList<bool> &film,QStringList &names){
        const int count=film.size();
        QDialog dialog(this);
        dialog.setWindowTitle(tr("Edit Clip Name (%1 %2)").arg(count).arg(count==1?tr("clip"):tr("clips")));
        QFormLayout form(&dialog);
        int start=1;
        QLineEdit name(count>1?clipNamePrefix(seed,start):seed);
        name.setMinimumWidth(260);
        QCheckBox numbering(tr("Renumber clips"));numbering.setChecked(count>1);
        QSpinBox first,step,digits;
        first.setRange(-INT_MAX,INT_MAX);first.setValue(start);
        step.setRange(-INT_MAX,INT_MAX);step.setValue(1);
        digits.setRange(0,64);digits.setValue(3);
        form.addRow(tr("Clip name"),&name);form.addRow(&numbering);
        form.addRow(tr("First number"),&first);form.addRow(tr("Increment"),&step);
        form.addRow(tr("Number of digits"),&digits);
        QLabel preview;preview.setTextFormat(Qt::PlainText);form.addRow(tr("Preview"),&preview);
        QLabel warning;warning.setWordWrap(true);warning.setTextFormat(Qt::PlainText);form.addRow(&warning);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        form.addRow(&buttons);
        auto value=[&](int i){
            return numbering.isChecked()?numberedClipName(name.text(),first.value(),step.value(),digits.value(),i):name.text();
        };
        auto refresh=[&]{
            for(auto box:{&first,&step,&digits})box->setEnabled(numbering.isChecked());
            auto text=value(0);
            if(count>1 && numbering.isChecked())text+=QString::fromUtf8("  \xe2\x80\xa6  ")+value(count-1);
            preview.setText(preview.fontMetrics().elidedText(text,Qt::ElideMiddle,260));
            QSet<QString> seen;bool duplicate=false,slug=false;
            for(int i=0;i<count;++i){
                const auto next=value(i);
                if(seen.contains(next))duplicate=true;
                seen.insert(next);
                if(film[i] && next=="slug")slug=true;
            }
            QStringList warnings;
            if(duplicate)warnings<<tr("Some selected clips will have the same name.");
            if(slug)warnings<<tr("A shot named slug renders as black.");
            warning.setText(warnings.join("\n"));warning.setVisible(!warnings.isEmpty());
            buttons.button(QDialogButtonBox::Ok)->setEnabled(!value(0).trimmed().isEmpty());
        };
        connect(&name,&QLineEdit::textChanged,&dialog,refresh);
        for(auto box:{&first,&step,&digits})connect(box,&QSpinBox::valueChanged,&dialog,refresh);
        connect(&numbering,&QCheckBox::toggled,&dialog,refresh);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        refresh();name.selectAll();name.setFocus();
        if(dialog.exec()!=QDialog::Accepted)return false;
        for(int i=0;i<count;++i)names<<value(i);
        return true;
    }
    // Newly inserted sound clips acquire their persistent IDs on export.
    // Serialize the whole selection together in that case.
    QString writeNewClipLabels(const FieldMap &values,const QStringList &ids,const QString &label){
        using namespace SessionFile;
        ClipHistory::Change step;step.label=label;step.from.frame=s.frame;
        step.from.selection=step.to.selection=ids.last();
        step.from.selectedClips=step.to.selectedClips=ids;
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        QByteArray before;QMap<int,int> copies;
        QString error=renderBase(before,nullptr,copies);
        if(!error.isEmpty())return error;
        dmx::Document src(dmx::Bytes(before.begin(),before.end()));
        DmxWriter out;out.import(src,before);
        QMap<QByteArray,int> nodes;
        for(auto it=values.cbegin();it!=values.cend();++it)nodes[it.key().guid]=-2;
        for(int i=0;i<int(src.nodes.size());++i){
            auto guid=QByteArray(src[i].guid.data(),16);
            auto it=nodes.find(guid);
            if(it!=nodes.end())it.value()=it.value()==-2?i:-1;
        }
        for(auto it=values.cbegin();it!=values.cend();++it){
            const auto &key=it.key();
            int i=nodes.value(key.guid,-1);
            if(i<0)return tr("A selected clip has a missing or duplicated identifier.");
            if(key.name=="name")out.rename(i,it->value);
            else out.replaceField(src,i,key.name.constData(),it->type,it->type==5?out.text(it->value):it->value);
        }
        return finishTrackStructure(step,before,out.encode(),copies,s.frame);
    }
    // Film Track > Rename Active Movie (PopulateTrackMenu 0x1733a0).
    void renameActiveMovie(){
        if(movie || openRequested || take || inGame || !s.trackHost.filmId)return;
        pause();
        FieldKey key{QByteArray::fromHex(clipGuid(s.trackHost.filmId).toLatin1()),"name"};
        FieldChange v;v.type=5;
        // RenameCurrentMovie (rename_movie_r4): dialog "Rename Current Movie"
        // with the prompt "Name:", undo step "Rename Current Movie".
        const QString title=tr("Rename Current Movie");
        if(!fieldRead(-1,key,v)){QMessageBox::warning(this,title,tr("The active movie cannot be renamed."));return;}
        bool ok=false;
        auto name=QInputDialog::getText(this,title,tr("Name:"),QLineEdit::Normal,QString::fromUtf8(v.value),&ok).trimmed();
        if(!ok || name.isEmpty() || openRequested)return;
        FieldChange next=v;next.value=name.toUtf8();
        if(next.value==v.value || !validField(key,next))return;
        if(!applyField(key,next)){QMessageBox::warning(this,title,tr("The movie name could not be changed."));return;}
        auto renameStep=new FieldCommand(key,v,next);
        renameStep->setText(title);
        history.push(renameStep);
        timeline->update();
    }
    void editClipLabels(QStringList ids,QByteArray field){
        if(movie || openRequested || ids.isEmpty() || ids!=timeline->clipIds)return;
        pause();
        QMap<QString,Clip> selected;
        auto collect=[&](const Clip &c){if(timeline->hasClip(c.id))selected.insert(c.id,c);};
        for(const auto &c:s.clips)collect(c);
        for(const auto &lane:s.tracks)for(const auto &c:lane.elements)collect(c);
        if(selected.size()!=ids.size())return;
        const auto seed=selected.value(ids.first());
        QString label;QStringList names;QByteArray common;
        if(field=="name"){
            label=tr("Set Clip Name");
            QList<bool> film;for(const auto &id:ids)film<<!selected[id].lane;
            if(!chooseClipNames(seed.name,film,names))return;
        }else if(field=="color"){
            label=tr("Set Clip Color");
            QColor initial=seed.tint.isValid()?seed.tint:QColor(0,0,0);
            if(!initial.alpha())initial.setAlpha(255);
            auto color=ElementColors::choose(initial,this,tr("Select Background Color"));
            if(!color.isValid())return;
            for(int channel:{color.red(),color.green(),color.blue(),color.alpha()})common+=char(channel);
        }else if(field=="text"){
            label=tr("Set Clip Text");
            bool mixed=false,ok=false;
            for(const auto &c:selected)if(c.note!=seed.note)mixed=true;
            common=QInputDialog::getMultiLineText(this,tr("Edit Clip Text (%1 clips)").arg(ids.size()),
                mixed?tr("These clips have different text. Enter replacement text for all selected clips."):tr("Clip text"),
                mixed?QString():seed.note,&ok).toUtf8();
            if(!ok)return;
        }else return;
        if(openRequested || ids!=timeline->clipIds)return;
        FieldMap before,after;bool added=false;
        for(int i=0;i<ids.size();++i){
            const auto &c=selected[ids[i]];
            FieldKey key{QByteArray::fromHex(c.id.toLatin1()),field};
            FieldChange v;v.type=field=="color"?8:5;
            if(c.added){
                added=true;v.value=field=="color"?QByteArray(4,0):field=="name"?c.name.toUtf8():c.note.toUtf8();
            }else if(!fieldRead(-1,key,v)){
                QMessageBox::warning(this,label,tr("Cannot edit this property on %1.").arg(c.name));return;
            }
            FieldChange next=v;next.value=names.isEmpty()?common:names[i].toUtf8();
            if(next.value==v.value)continue;
            if(!validField(key,next)){QMessageBox::warning(this,label,tr("Invalid clip property."));return;}
            before[key]=v;after[key]=next;
        }
        if(after.isEmpty())return;
        if(added){
            QString error;
            try{error=writeNewClipLabels(after,ids,label);}catch(const std::exception &e){error=utf(e.what());}
            if(!error.isEmpty())QMessageBox::warning(this,label,error);
            return;
        }
        for(auto it=after.cbegin();it!=after.cend();++it){
            if(applyField(it.key(),it.value()))continue;
            while(it!=after.cbegin()){--it;applyField(it.key(),before.value(it.key()));}
            QMessageBox::warning(this,label,tr("The clip changes could not be applied."));return;
        }
        history.beginMacro(label);
        for(auto it=after.cbegin();it!=after.cend();++it)
            history.push(new FieldCommand(it.key(),before.value(it.key()),it.value()));
        history.endMacro();
        timeline->update();
    }
