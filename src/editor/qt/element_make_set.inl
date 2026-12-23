    // CQSFMPropertyEditorDelegate::OnCreateAnimationSetForElement, 0x147480.
    // Stop at the nearest film on each incoming path, just like
    // FindAncestorsOfElement<CDmeFilmClip>(...,false).
    QByteArray makeSetFilm(const QByteArray &id,bool &dag){
        FieldData element={};
        if(id.size()!=16 || !s.film || !inspectRead || !fieldAccess ||
           !QtScriptValue(s.film,-1,id.constData(),nullptr,-1,element) || !element.owner)return {};
        dag=QtLinkAccepts("DmeDag",element.owner);
        if(!dag){
            QList<QByteArray> attrs;
            inspectRead(element.handle,nullptr,0,[](void *p,const char *name,const char *type,const char*,int,const void*,int n){
                if(n<0 && type && !qstricmp(type,"float"))static_cast<QList<QByteArray>*>(p)->append(name);
            },&attrs);
            bool found=false;
            for(const auto &name:attrs){
                FieldData out={};
                if(fieldAccess(s.film,element.handle,nullptr,name.constData(),-1,out,3,nullptr)){found=true;break;}
            }
            if(!found)return {};
        }
        struct Parents {QSet<int> visited;QList<int> queue;QByteArray shot;bool direct=true,invalid=false;} graph;
        graph.queue<<element.handle;
        while(!graph.queue.isEmpty()){
            int current=graph.queue.takeLast();
            if(graph.visited.contains(current))continue;
            graph.visited.insert(current);
            graph.direct=current==element.handle;
            if(!QtElementReferrers(s.film,current,[](void *p,const char*,const char *type,const char*,int owner,const void *uid,int){
                auto &g=*static_cast<Parents*>(p);
                if(g.direct && !strcmp(type,"DmeAnimationSet"))g.invalid=true;
                if(!strcmp(type,"DmeFilmClip")){
                    QByteArray film(static_cast<const char*>(uid),16);
                    if(!g.shot.isEmpty() && g.shot!=film)g.invalid=true;
                    g.shot=film;
                }else if(!g.visited.contains(owner))g.queue<<owner;
            },&graph) || graph.invalid)return {};
        }
        return graph.shot;
    }

    struct ElementFloatRange {QByteArray name;float value,low=0,high=1;};
    // CQtAttributeRangeInputDialog (0xe3790): title-only frame, a grid
    // headed by an expanding spacer, "Min" and "Max", one label and two
    // 80 pixel "%.2f" line edits per float, then OK/Cancel at fixed size.
    // x64: the current value is the label's tooltip, the note and range
    // check follow the grid, and long lists scroll instead of growing.
    bool elementRangeDialog(QVector<ElementFloatRange> &ranges){
        QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        dialog.setWindowTitle(tr("Set Attribute Control Ranges"));
        dialog.setObjectName("CQtAttributeRangeInputDialog");
        auto layout=new QVBoxLayout(&dialog);
        auto grid=new QGridLayout;
        grid->addItem(new QSpacerItem(40,20,QSizePolicy::Expanding,QSizePolicy::Minimum),0,0,1,1);
        grid->addWidget(new QLabel(tr("Min")),0,1);grid->addWidget(new QLabel(tr("Max")),0,2);
        grid->setHorizontalSpacing(20);
        QVector<QLineEdit*> edits[2];
        for(int i=0;i<ranges.size();++i){
            const auto &r=ranges[i];
            auto name=new QLabel(QString::fromUtf8(r.name));
            name->setToolTip(tr("Current value: %1").arg(QString::number(r.value,'g',8)));
            grid->addWidget(name,i+1,0);
            for(int j=0;j<2;++j){
                auto edit=new QLineEdit(QString::number(j?1.0:0.0,'f',2));
                edit->setMinimumSize(80,0);edit->setMaximumSize(80,QWIDGETSIZE_MAX);
                grid->addWidget(edit,i+1,j+1);edits[j]<<edit;
            }
        }
        const bool scroll=ranges.size()>16;
        if(scroll){
            auto area=new QScrollArea;area->setWidgetResizable(true);area->setFrameShape(QFrame::NoFrame);
            auto page=new QWidget;page->setLayout(grid);area->setWidget(page);
            area->setMinimumHeight(16*30);
            area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            layout->addWidget(area,1);
        }else{
            layout->setSizeConstraint(QLayout::SetFixedSize);
            layout->addLayout(grid);
            layout->addItem(new QSpacerItem(1,1,QSizePolicy::Minimum,QSizePolicy::Expanding));
        }
        auto note=new QLabel(tr("Each range expands to include the current value."));note->setWordWrap(true);
        layout->addWidget(note);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,Qt::Horizontal);
        layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{
            for(int i=0;i<ranges.size();++i){
                bool a=false,b=false;
                auto &r=ranges[i];
                float lo=edits[0][i]->text().toFloat(&a),hi=edits[1][i]->text().toFloat(&b);
                r.low=qMin(lo,r.value);r.high=qMax(hi,r.value);
                if(!a || !b || !qIsFinite(lo) || !qIsFinite(hi) || lo>=hi || !qIsFinite(r.high-r.low)){
                    note->setText(tr("Enter finite numbers with Min smaller than Max."));
                    auto edit=edits[!a || !qIsFinite(lo) || lo>=hi?0:1][i];
                    edit->setFocus();edit->selectAll();return;
                }
            }
            dialog.accept();
        });
        if(scroll)dialog.resize(dialog.sizeHint().width()+24,qMin(565,dialog.sizeHint().height()));
        return dialog.exec()==QDialog::Accepted;
    }

    QString makeElementSet(const QByteArray &id){
        using namespace SessionFile;
        pause();
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || !s.film)
            return tr("Wait for the current frame to finish loading.");
        bool dag=false;
        auto owner=makeSetFilm(id,dag);
        if(owner.isEmpty())return tr("Select an uncontrolled element belonging to exactly one film clip.");
        auto film=s.film;const int frame=s.frame;
        QString uid=clipGuid(id.constData()),shot=clipGuid(owner.constData());
        QByteArray before,after;int count=0;
        auto error=renderSession(before,count);if(!error.isEmpty())return error;
        after=before;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int target=Transfer::find(src,uid),clip=Transfer::find(src,shot);
            if(target<0 || clip<0 || src[clip].type!="DmeFilmClip")return tr("The target or its shot is no longer available.");
            ExistingSet::Candidates available(src,clip);
            if(available.owned.contains(target))return tr("This element already has an animation set.");
            if(dag && ExistingSet::kind(src[target])!=ExistingSet::Other){
                available.objects[uid]=target;
                ExistingSet::attach(after,src,clip,available,QStringList{uid});
            }else{
                int tf=src[clip].ref("timeFrame");
                if(tf<0)return tr("The film clip has no time frame.");
                double scale=src.num(tf,"scale",1),offset=src.num(tf,"offset"),duration=src.num(tf,"duration");
                double lo=(offset-50000)*scale,hi=(offset+duration+50000)*scale;
                if(!(duration>0 && scale>0 && lo>INT_MIN && hi<INT_MAX &&
                     qRound64(hi)>qRound64(lo) && qRound64(hi)-qRound64(lo)<INT_MAX))return tr("Unsupported shot timing.");
                const int start=int(qRound64(lo)),length=int(qRound64(hi)-qRound64(lo));
                QString base=SceneTree::name(src[target]);
                if(base.isEmpty())base=dag?"dag":"element";
                QString name;
                if(dag)name=ClipPaste::distinctName(base,available.names);
                else{
                    int suffix=1;
                    do{name=base+QString::number(suffix++);}while(available.names.contains(name.toLower()));
                }
                DmxWriter doc;doc.import(src,before);
                int set=doc.add("DmeAnimationSet",name.toUtf8());
                ChannelWriter writer(doc,name.toUtf8());
                ExistingSet::Binding binding(src,before,clip,available.owned);
                if(dag){
                    doc.rename(target,name.toUtf8());
                    doc.set(set,"dag",1,word(target));
                    binding.transform(writer,src[target].ref("transform"),"transform");
                }else{
                    QVector<ElementFloatRange> ranges;
                    for(const auto &a:src[target].attrs)if(a.kind==3){
                        QByteArray key(a.name.data(),int(a.name.size()));
                        FieldData field={};
                        if(!fieldAccess(film,-1,id.constData(),key.constData(),-1,field,3,nullptr))continue;
                        float value=float(src.number(a));
                        if(!qIsFinite(value))return tr("A float attribute has a nonfinite value.");
                        ranges.append(ElementFloatRange{key,value});
                    }
                    if(ranges.isEmpty())return tr("No writable float attributes were found.");
                    if(!elementRangeDialog(ranges))return {};
                    if(film!=s.film || frame!=s.frame || openRequested || movie)return tr("The session changed.");
                    doc.set(set,"target",1,word(target));
                    for(const auto &r:ranges){
                        auto key=r.name;
                        float weight=(r.value-r.low)/(r.high-r.low);
                        auto previous=binding.inputs.value(target).value(key.toLower());
                        const int channel=previous.value(0,-1);
                        int output=target;QByteArray attribute=key;
                        if(r.low!=0 || r.high!=1){
                            if(channel>=0)return tr("The existing animation on %1 needs its original 0 to 1 range.").arg(QString::fromUtf8(key));
                            output=doc.add("DmeExpressionOperator",key+"_rescale");
                            writer.operators<<output;
                            doc.set(output,"expr",5,doc.text("lerp(value, lo, hi)"));
                            doc.set(output,"value",3,real(weight));doc.set(output,"result",3,real(r.value));
                            doc.set(output,"lo",3,real(r.low));doc.set(output,"hi",3,real(r.high));
                            attribute="value";
                        }
                        if(channel<0)writer.scalar(output,attribute,key,0,weight);
                        else{
                            // Keep the recorded clip's time basis and layer stack intact.
                            int log=src[channel].ref("log"),from=src[channel].ref("fromElement");
                            if(previous.size()!=1 || !binding.local.contains(channel) || src.num(channel,"mode")!=3 ||
                               log<0 || src[log].type!="DmeFloatLog" || available.owned.contains(from) ||
                               (from>=0 && src[from].type!="DmElement"))
                                return tr("Attribute %1 already has a shared or incompatible driver.").arg(QString::fromUtf8(key));
                            int ctl=doc.add("DmElement",key);writer.controls<<ctl;
                            doc.set(ctl,"channel",1,word(channel));doc.set(ctl,"value",3,real(weight));
                            doc.set(ctl,"defaultValue",3,real(0));
                            doc.replaceField(src,channel,"fromElement",1,word(ctl));
                            doc.replaceField(src,channel,"fromAttribute",5,doc.text("value"));
                            doc.replaceField(src,channel,"fromIndex",2,word(0));
                        }
                        if(output!=target){
                            int pass=doc.add("DmeChannel","scaled_"+key+"_channel");writer.channels<<pass;
                            doc.set(pass,"fromElement",1,word(output));doc.set(pass,"fromAttribute",5,doc.text("result"));
                            doc.set(pass,"toElement",1,word(target));doc.set(pass,"toAttribute",5,doc.text(key));
                            doc.set(pass,"fromIndex",2,word(0));doc.set(pass,"toIndex",2,word(0));doc.set(pass,"mode",2,word(1));
                        }
                    }
                }
                int channelClip=writer.finish(set,start,length,start);
                doc.appendRefs(src,clip,"trackGroups",QVector<int>{channelTrack(doc,QVector<int>{channelClip})});
                doc.appendRefs(src,clip,"animationSets",QVector<int>{set});
                after=doc.encode();
            }
        }catch(const std::exception &ex){return utf(ex.what());}
        ClipHistory::Change step;step.label=tr("CreateAnimationSet");
        restoreLayerSelection(step,{});
        return finishStructure(step,before,after,frame);
    }
    void addMakeSetCommand(QMenu &menu,QTreeWidgetItem *item){
        if(!item || (item->isSelected() && elements->selectedItems().size()!=1))return;
        auto id=QByteArray::fromHex(item->data(0,GuidRole).toString().toLatin1());
        bool dag=false;
        if(makeSetFilm(id,dag).isEmpty())return;
        menu.addAction(tr("Create AnimationSet for Element"),this,[this,id]{
            auto error=makeElementSet(id);
            if(!error.isEmpty())QMessageBox::warning(this,tr("Create Animation Set"),error);
        });
    }
