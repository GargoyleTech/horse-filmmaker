    void editClipEffects(QStringList ids,QByteArray op){
        using namespace SessionFile;
        if(movie || openRequested || ids.isEmpty() || timeline->clipIds!=ids)return;
        pause();
        bool fades=op=="fade",opacity=op=="alpha";
        QString label=fades?tr("Set Fade Times"):opacity?tr("Set Clip Overlay Alpha"):tr("Change Overlays");
        QStringList targets;
        for(const auto &c:s.clips)if(ids.contains(c.id) && (!c.lane || (fades && s.tracks.value(c.lane).kind==1)))
            targets<<c.id;
        if(targets.isEmpty())return;
        QByteArray before,after;QMap<int,int> copies;
        QString error=renderBase(before,nullptr,copies);
        if(!error.isEmpty()){QMessageBox::warning(this,label,error);return;}
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            QList<int> nodes;
            QString current;
            int alpha=0,in=0,out=0;
            for(int i=0;i<int(src.nodes.size());++i){
                auto &node=src[i];
                if(node.type!="DmeFilmClip" && node.type!="DmeSoundClip")continue;
                if(!targets.contains(clipGuid(node.guid.data())))continue;
                int fx=node.ref("materialOverlay");
                if(fades){
                    auto fields=drivenFields.value(QByteArray((const char*)node.guid.data(),16));
                    if(fields.contains("fadein") || fields.contains("fadeout"))
                        throw std::runtime_error("A selected fade is channel driven.");
                    int a=int(src.num(i,"fadeIn")),b=int(src.num(i,"fadeOut"));
                    in=nodes.isEmpty() || a==in?a:0;
                    out=nodes.isEmpty() || b==out?b:0;
                }else{
                    int a=0;
                    if(fx>=0){
                        auto fields=drivenFields.value(QByteArray((const char*)src[fx].guid.data(),16));
                        if(fields.contains(opacity?"overlaycolor":"material"))
                            throw std::runtime_error("A selected overlay field is channel driven.");
                        a=unsigned(int(src.num(fx,"overlaycolor",-1)))>>24;
                        auto path=src[fx].str("material");
                        if(current.isEmpty())current=QString::fromUtf8(path.data(),path.size());
                    }
                    alpha=nodes.isEmpty() || alpha==a?a:255;
                }
                nodes<<i;
            }
            if(nodes.size()!=targets.size())throw std::runtime_error("Selected clips could not be found.");
            QStringList materials,created;
            if(fades){
                QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
                dialog.setObjectName("EditFadeTimesDialog");
                dialog.setWindowTitle(tr("Edit Fade Times (%1 clips)").arg(nodes.size()));
                QFormLayout form(&dialog);
                QDoubleSpinBox a,b;
                for(auto box:{&a,&b}){
                    box->setDecimals(6);box->setRange(0,(INT_MAX-1)/10000.);
                    box->setSingleStep(.1);box->setSuffix(tr(" s"));
                }
                a.setValue(in/10000.);b.setValue(out/10000.);
                // Ui_EditFadeTimesDialog labels; CQtEditFadeTimesDialog focuses
                // and selects the fade in field.
                form.addRow(tr("Fade In:"),&a);form.addRow(tr("Fade out:"),&b);
                QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
                form.addRow(&buttons);
                connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
                connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
                a.setFocus(Qt::OtherFocusReason);a.selectAll();
                if(dialog.exec()!=QDialog::Accepted)return;
                in=qRound(a.value()*10000.);out=qRound(b.value()*10000.);
                DmxWriter doc;doc.import(src,before);
                bool changed=false;
                for(int id:nodes){
                    if(src.num(id,"fadeIn")!=in){doc.replaceField(src,id,"fadeIn",7,word(in));changed=true;}
                    if(src.num(id,"fadeOut")!=out){doc.replaceField(src,id,"fadeOut",7,word(out));changed=true;}
                }
                if(!changed)return;
                after=doc.encode();
            }else if(opacity){
                bool ok=false;
                double value=QInputDialog::getDouble(this,tr("Edit Overlay Alpha (%1 clips)").arg(nodes.size()),
                    tr("Enter clip overlay alpha"),alpha/255.,0.,1.,4,&ok);
                if(!ok)return;
                alpha=int(float(value)*255);
            }else{
                GoboPicker picker(this,current,true,int(nodes.size()));
                // vmthelper.cpp SetOverlayInClips titles the picker this way.
                picker.setWindowTitle(tr("Change overlay material(s)"));
                if(picker.exec()!=QDialog::Accepted)return;
                materials=picker.overlayValues();if(materials.isEmpty())return;
            }
            if(movie || openRequested || timeline->clipIds!=ids)return;
            if(!fades)after=setShotOverlays(before,targets,materials,opacity?alpha:-1,created);
            if(after==before)return;
            ClipHistory::Change step;step.label=label;step.from.frame=s.frame;
            step.from.selection=step.to.selection=ids.last();
            step.from.selectedClips=step.to.selectedClips=ids;
            step.to.selectedClips+=created;
            if(!created.isEmpty())step.to.selection=created.last();
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            error=finishTrackStructure(step,before,after,copies,s.frame);
        }catch(const std::exception &e){error=utf(e.what());}
        if(!error.isEmpty())QMessageBox::warning(this,label,error);
    }
