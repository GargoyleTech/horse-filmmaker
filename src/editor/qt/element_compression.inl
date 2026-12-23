    // CQPropertyEditorDelegate 0x146aa0 and 0x146d00. Collect once per
    // selected subtree and deduplicate layers reached through shared channels.
    QString changeLayerStorage(const QList<QByteArray> &roots,bool compress,bool toggle){
        using namespace SessionFile;
        pause();
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame || !s.film)
            return tr("Wait for the current frame to finish loading.");
        auto film=s.film;const auto shot=s.shotId;
        QMap<QByteArray,bool> found;
        for(const auto &root:roots){
            if(toggle){
                int flags=QtLayerStorage(film,root.constData());
                if(flags&4)found[root]=bool(flags&2);
            }else QtGatherLayerIds(film,root.constData(),&found,[](void *context,const void *guid,bool packed){
                (*static_cast<QMap<QByteArray,bool>*>(context))[QByteArray(static_cast<const char*>(guid),16)]=packed;
            });
        }
        if(found.isEmpty())return tr("No position or rotation layers found.");
        QByteArray before,after;int privateCount=0;
        auto error=renderSession(before,privateCount);
        if(!error.isEmpty())return error;
        qint64 oldSize=0,newSize=0;
        int converted=0,skipped=0,unavailable=0;
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            DmxWriter out;out.import(src,before);
            for(int i=0;i<int(src.nodes.size());++i){
                const auto &element=src[i];
                QByteArray guid(element.guid.data(),16);
                auto it=found.constFind(guid);
                if(it==found.cend() || it.value()==compress)continue;
                auto times=element.find("times"),values=element.find("values"),packed=element.find("compressed");
                int width=element.type=="DmeQuaternionLogLayer"?4:element.type=="DmeVector3LogLayer"?3:0;
                if(!width || !times || times->kind!=21 || !values || values->kind!=(width==4?27:24) ||
                   (packed && packed->kind!=6))return tr("Invalid transform layer attributes.");
                if(!times->count){++skipped;continue;}
                auto bytes=packed?src.binary(*packed):dmx::View{};
                if((compress && (bytes.size() || values->count!=times->count)) ||
                   (!compress && (bytes.empty() || values->count)))return tr("The layer encoding changed. Save and reopen the session.");
                struct Conversion {
                    const char *times,*source;
                    int count,size;
                    bool rotation;
                    QByteArray output;
                } job{before.constData()+times->data,compress?before.constData()+values->data:bytes.data(),
                      int(times->count),compress?int(values->count*width*4):int(bytes.size()),compress && width==4,{}};
                int result=QtConvertLayer(film,guid.constData(),compress,&job,
                    [](void *context,const void *data,int size){
                        static_cast<Conversion*>(context)->output=QByteArray(static_cast<const char*>(data),size);
                    },[](void *context,int count,const void *ticks,const void *data,int size){
                        const auto &j=*static_cast<Conversion*>(context);
                        if(j.count!=count || size!=j.size || !ticks || !data || memcmp(ticks,j.times,size_t(count)*4))return false;
                        if(!memcmp(j.source,data,size))return true;
                        if(!j.rotation)return false;
                        // The native loader may normalize authored quaternions.
                        for(int k=0;k<size;k+=4){
                            float a,b;memcpy(&a,j.source+k,4);memcpy(&b,static_cast<const char*>(data)+k,4);
                            if(!qIsFinite(a) || !qIsFinite(b) || qAbs(a-b)>1.e-6f)return false;
                        }
                        return true;
                    });
                if(result<0){++unavailable;continue;}
                if(!result){++skipped;continue;}
                if(job.output.isEmpty() || (!compress && job.output.size()!=qint64(job.count)*width*4))
                    return tr("The transform codec returned an unexpected data size.");
                out.replaceField(src,i,"compressed",6,compress?word(int(job.output.size()))+job.output:word(0));
                out.replaceField(src,i,"values",width==4?27:24,compress?word(0):word(job.count)+job.output);
                oldSize+=job.size;newSize+=job.output.size();++converted;
            }
            if(converted)after=out.encode();
        }catch(const std::exception &e){return utf(e.what());}
        // Retail OnToggleLayerCompression (propdelegate_r9c.cpp:84) records
        // "Toggle Layer Compression" in both directions.
        QString label=toggle?tr("Toggle Layer Compression"):compress?tr("Compress Logs"):tr("Decompress Logs");
        if(!converted){
            if(unavailable)return tr("The selected data is unsupported or differs from the live animation. Save and reopen the session to retry.");
            return compress?tr("No layers could be compressed. The native codec skips short tracks and excessive value ranges."):
                            tr("No compressed layers found.");
        }
        QString summary=tr("%1 layers    %2 to %3 of sample data").arg(converted)
            .arg(QLocale().formattedDataSize(oldSize),QLocale().formattedDataSize(newSize));
        if(skipped)summary+=tr("\n%1 empty or uncompressible layers will be skipped.").arg(skipped);
        if(unavailable)summary+=tr("\n%1 unsupported or changed layers will be skipped.").arg(unavailable);
        if(compress)summary+=tr("\n\nCompression rounds animation values. Decompressing later will not restore their original precision.");
        summary+=tr("\nShared layers change for every channel that uses them.");
        QMessageBox confirm(QMessageBox::Question,label,
            compress?tr("Compress the selected animation data?"):tr("Decompress the selected animation data?"),
            QMessageBox::Yes|QMessageBox::Cancel,this);
        confirm.setInformativeText(summary);confirm.setDefaultButton(QMessageBox::Cancel);
        if(confirm.exec()!=QMessageBox::Yes)return {};
        if(openRequested || film!=s.film || shot!=s.shotId)return tr("The active session changed.");
        ClipHistory::Change step;step.label=label;
        restoreLayerSelection(step,{});
        return finishStructure(step,before,after,s.frame);
    }
    void addCompressionCommands(QMenu &menu,QTreeWidgetItem *item){
        if(!s.film)return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QList<QByteArray> roots;
        int flags=0;
        for(auto row:rows){
            auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            if(id.size()!=16 || roots.contains(id))continue;
            roots<<id;
            flags|=QtLayerStorage(s.film,id.constData());
        }
        if(!(flags&3))return;
        menu.addSeparator();
        auto add=[&](QMenu *target,QString title,bool compress,bool toggle=false){
            target->addAction(title,this,[this,roots,compress,toggle,title]{
                auto issue=changeLayerStorage(roots,compress,toggle);
                if(!issue.isEmpty())QMessageBox::information(this,title,issue);
            });
        };
        // Retail (extendmenu_145c40.cpp:~150-175): a single vector or
        // quaternion layer gets one state-dependent action; anything else
        // gets a Log Compression submenu with Decompress first.
        if(roots.size()==1 && (flags&4)){
            const bool packed=flags&2;
            add(&menu,packed?tr("Decompress log layer"):tr("Compress log layer"),!packed,true);
            menu.addSeparator();
            return;
        }
        auto sub=menu.addMenu(tr("Log Compression"));
        auto decompress=tr("Decompress log layers"),compress=tr("Compress log layers");
        add(sub,decompress,false);
        add(sub,compress,true);
        sub->actions().at(0)->setEnabled((flags&2)!=0);
        sub->actions().at(1)->setEnabled((flags&1)!=0);
        menu.addSeparator();
    }
