    // The retail Filter Log command accepts a layer, log, channel or
    // channels clip. Enumerate only those direct relationships and deduplicate
    // layers when multiple selected channels share a log.
    QString filterElementLogs(const QList<QByteArray> &selection,const QtRotationPlan *spin=nullptr){
        using namespace SessionFile;
        pause();
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || !s.film)
            return tr("Wait for the current frame to finish loading.");
        auto film=s.film;const auto shot=s.shotId;
        QByteArray before,after;int privateCount=0;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            QSet<int> targets,visited;
            int unsupportedRoots=0;
            auto gather=[&](auto &&self,int id)->void{
                if(id<0 || id>=int(src.nodes.size()) || visited.contains(id))return;
                visited.insert(id);
                const auto &e=src[id];
                if(e.type=="DmeFloatLogLayer" || e.type=="DmeVector3LogLayer" || e.type=="DmeQuaternionLogLayer"){
                    targets.insert(id);return;
                }
                if(e.type=="DmeFloatLog" || e.type=="DmeVector3Log" || e.type=="DmeQuaternionLog"){
                    auto list=e.find("layers");
                    if(!list || list->kind!=15){++unsupportedRoots;return;}
                    for(int child:list->refs)self(self,child);
                    return;
                }
                if(e.type=="DmeChannel"){
                    auto field=e.find("log");
                    if(!field || field->kind!=1 || e.ref("log")<0){++unsupportedRoots;return;}
                    self(self,e.ref("log"));return;
                }
                if(e.type=="DmeChannelsClip"){
                    auto list=e.find("channels");
                    if(!list || list->kind!=15){++unsupportedRoots;return;}
                    for(int child:list->refs)self(self,child);
                    return;
                }
                ++unsupportedRoots;
            };
            for(const auto &guid:selection){
                int id=Transfer::find(src,clipGuid(guid.constData()));
                if(id<0 || id>=int(src.nodes.size())){++unsupportedRoots;continue;}
                gather(gather,id);
            }
            if(targets.isEmpty())return tr("No supported float, position or rotation log layers were found.");
            float fps=0;int width=0;
            if(spin){
                if(targets.size()!=1 || src[*targets.begin()].type!="DmeQuaternionLogLayer")
                    return tr("Select one quaternion layer.");
            }else{
            QDialog dialog(this);dialog.setWindowTitle(tr("Filter Log"));
            QGridLayout form(&dialog);
            QCheckBox resample(tr("Resample")),smooth(tr("Smooth"));
            QDoubleSpinBox rate;rate.setRange(1.0,10000.0);rate.setDecimals(3);rate.setValue(30.0);
            rate.setToolTip(tr("Whole frame rates and common NTSC rates such as 23.976, 29.97 and 59.94 are supported."));
            QSpinBox radius;radius.setRange(1,1000);radius.setValue(1);
            rate.setEnabled(false);radius.setEnabled(false);
            connect(&resample,&QCheckBox::toggled,&rate,&QWidget::setEnabled);
            connect(&smooth,&QCheckBox::toggled,&radius,&QWidget::setEnabled);
            form.addWidget(&resample,0,0);form.addWidget(new QLabel(tr("Resampled Framerate")),0,1);form.addWidget(&rate,0,2);
            form.addWidget(&smooth,1,0);form.addWidget(new QLabel(tr("Filter Width")),1,1);form.addWidget(&radius,1,2);
            QLabel hint(tr("Processing applies to the selected layers and every channel that shares them. Resampling replaces key times and may reset interpolation types."));
            hint.setWordWrap(true);form.addWidget(&hint,2,0,1,3);
            QDialogButtonBox buttons(QDialogButtonBox::Cancel);
            auto apply=buttons.addButton(tr("Filter"),QDialogButtonBox::AcceptRole);apply->setEnabled(false);
            auto enabled=[&]{apply->setEnabled(resample.isChecked() || smooth.isChecked());};
            connect(&resample,&QCheckBox::toggled,&dialog,enabled);
            connect(&smooth,&QCheckBox::toggled,&dialog,enabled);
            connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
            connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            form.addWidget(&buttons,3,0,1,3);
            if(dialog.exec()!=QDialog::Accepted)return {};
            fps=resample.isChecked()?float(rate.value()):0.0f;
            width=smooth.isChecked()?radius.value():0;
            }
            DmxWriter out;out.import(src,before);
            int changed=0,skipped=unsupportedRoots,unchanged=0;
            qint64 previousKeys=0,newKeys=0;
            QStringList failures;
            QList<int> ordered=targets.values();std::sort(ordered.begin(),ordered.end());
            for(int id:ordered){
                const auto &e=src[id];
                int components=e.type=="DmeFloatLogLayer"?1:e.type=="DmeVector3LogLayer"?3:4;
                int kind=components==1?17:components==3?24:27;
                auto times=e.find("times"),values=e.find("values"),packed=e.find("compressed"),curves=e.find("curvetypes");
                auto fail=[&]{++skipped;if(failures.size()<12)failures<<QString::fromUtf8(e.name.data(),qsizetype(e.name.size()));};
                if(!times || times->kind!=21 || !values || values->kind!=kind || !curves || curves->kind!=16 ||
                   (packed && packed->kind!=6) || times->count>size_t(INT_MAX/16)) {fail();continue;}
                if(!times->count){++unchanged;continue;}
                auto bytes=packed?src.binary(*packed):dmx::View{};
                if((bytes.empty() && values->count!=times->count) || (!bytes.empty() && values->count)){fail();continue;}
                struct Conversion {
                    const char *times,*source,*sourceWords;
                    int count,size,components,sourceWordCount;
                    bool rotation,compressed;
                    QByteArray ticks,values,words;
                    int resultCount=0;
                    bool gotWords=false,received=false;
                } job{before.constData()+times->data,bytes.empty()?before.constData()+values->data:bytes.data(),before.constData()+curves->data,
                      int(times->count),bytes.empty()?int(values->count*components*4):int(bytes.size()),components,int(curves->count),
                      components==4 && bytes.empty(),!bytes.empty()};
                int result=QtFilterLayer(film,e.guid.data(),fps,width,spin,&job,
                    [](void *context,int count,const int *ticks,const void *values,const int *words){
                        auto &j=*static_cast<Conversion*>(context);
                        if(count<=0 || count>INT_MAX/(j.components*4) || !ticks || !values)return;
                        j.resultCount=count;j.ticks=QByteArray(reinterpret_cast<const char*>(ticks),count*4);
                        j.values=QByteArray(static_cast<const char*>(values),count*j.components*4);
                        j.gotWords=words!=nullptr;
                        if(words)j.words=QByteArray(reinterpret_cast<const char*>(words),count*4);
                        j.received=true;
                    },[](void *context,int count,const void *ticks,const void *data,int size,const int *words){
                        const auto &j=*static_cast<Conversion*>(context);
                        if(j.count!=count || size!=j.size || !ticks || !data || memcmp(ticks,j.times,size_t(count)*4))return false;
                        if((words && (j.sourceWordCount!=count || memcmp(j.sourceWords,words,size_t(count)*4))) ||
                           (!words && j.sourceWordCount))return false;
                        if(!memcmp(j.source,data,size))return true;
                        if(!j.rotation)return false;
                        for(int k=0;k<size;k+=4){
                            float a,b;memcpy(&a,j.source+k,4);memcpy(&b,static_cast<const char*>(data)+k,4);
                            if(!qIsFinite(a) || !qIsFinite(b) || qAbs(a-b)>1.e-6f)return false;
                        }
                        return true;
                    });
                if(result<0){fail();continue;}
                if(!result){++unchanged;continue;}
                if(result!=kind || !job.received || (job.gotWords && job.words.size()!=job.resultCount*4)){
                    fail();continue;
                }
                out.replaceField(src,id,"times",21,word(job.resultCount)+job.ticks);
                out.replaceField(src,id,"values",kind,word(job.resultCount)+job.values);
                out.replaceField(src,id,"curvetypes",16,word(job.gotWords?job.resultCount:0)+job.words);
                if(packed)out.replaceField(src,id,"compressed",6,word(0));
                previousKeys+=job.count;newKeys+=job.resultCount;++changed;
            }
            if(!changed){
                if(spin)return skipped?tr("The rotation layer cannot be edited or differs from the live session."):tr("The rotation layer is empty or unchanged.");
                if(skipped)return tr("No supported layers were changed. %1 layers or selections were unsupported or differ from the live session.").arg(skipped);
                return tr("No animation layers needed changing.");
            }
            after=out.encode();
            if(!spin){
            QString summary=tr("%1 layers, %2 keys before and %3 after.").arg(changed).arg(previousKeys).arg(newKeys);
            if(unchanged)summary+=tr("\n%1 unchanged layers will be skipped.").arg(unchanged);
            if(skipped)summary+=tr("\n%1 unsupported or changed layers and selections will be skipped.").arg(skipped);
            if(!failures.isEmpty())summary+="\n"+failures.join("\n");
            if(fps>0)summary+=tr("\nResampling replaces key times and resets interpolation on resampled curves.");
            summary+=tr("\nShared layers change for every channel that uses them.");
            QMessageBox confirm(QMessageBox::Question,tr("Filter Log"),tr("Apply these animation changes?"),QMessageBox::Yes|QMessageBox::Cancel,this);
            confirm.setInformativeText(summary);confirm.setDefaultButton(QMessageBox::Cancel);
            if(confirm.exec()!=QMessageBox::Yes)return {};
            }
            if(movie || openRequested || film!=s.film || shot!=s.shotId)return tr("The active session changed.");
            ClipHistory::Change step;step.label=spin?tr("Generate Log"):tr("Filter Log");
            restoreLayerSelection(step,{});
            return finishStructure(step,before,after,s.frame);
        }catch(const std::exception &e){return utf(e.what());}
    }
    void addLogFilterCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!item || !s.film)return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QList<QByteArray> roots;
        for(auto row:rows){
            QByteArray id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            if(id.size()!=16 || roots.contains(id))continue;
            FieldData info={};
            if(!QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) || !info.owner)continue;
            QByteArray type(info.owner);
            if(type=="DmeChannel" || type=="DmeChannelsClip" || type=="DmeFloatLog" || type=="DmeVector3Log" ||
               type=="DmeQuaternionLog" || type=="DmeFloatLogLayer" || type=="DmeVector3LogLayer" || type=="DmeQuaternionLogLayer")roots<<id;
        }
        if(roots.isEmpty())return;
        menu.addAction(tr("Filter Log"),this,[this,roots]{
            auto issue=filterElementLogs(roots);
            if(!issue.isEmpty())QMessageBox::information(this,tr("Filter Log"),issue);
        });
    }
