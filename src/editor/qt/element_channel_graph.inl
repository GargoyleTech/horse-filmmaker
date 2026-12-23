    struct ChannelSeries {
        QString name;
        int components=0;
        QVector<int> ticks;
        QVector<float> values;
        bool read(const QByteArray &id,bool dump){
            if(id.size()!=16 || !s.film)return false;
            return QtChannelSeries(s.film,id.constData(),dump,this,
                [](void *ctx,const char *name,int width,int count,const int *times,const float *data){
                    auto &output=*static_cast<ChannelSeries*>(ctx);
                    output.name=utf(name?name:"");output.components=width;
                    output.ticks.resize(count);output.values.resize(count*width);
                    if(count){
                        memcpy(output.ticks.data(),times,size_t(count)*sizeof(int));
                        memcpy(output.values.data(),data,size_t(count)*width*sizeof(float));
                    }
                });
        }
    };
    void showChannelGraph(const QByteArray &id){
        ChannelSeries data;
        if(!data.read(id,false)){
            statusBar()->showMessage(tr("This channel has no readable numeric animation log."),7500);return;
        }
        auto dialog=new QDialog(this,Qt::WindowTitleHint|Qt::WindowCloseButtonHint|Qt::WindowSystemMenuHint);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(data.name.isEmpty()?tr("Channel Graph"):data.name);
        auto layout=new QVBoxLayout(dialog);layout->setContentsMargins(0,0,0,0);
        auto graph=new ChannelGraph;layout->addWidget(graph);
        auto display=[graph](ChannelSeries &v){
            int first=v.ticks.isEmpty()?0:v.ticks.first(),last=v.ticks.isEmpty()?0:v.ticks.last();
            graph->setSeries(std::move(v.ticks),std::move(v.values),v.components,first,last);
        };
        display(data);
        graph->setPlayhead(QtChannelTime(s.film,id.constData()));
        auto timer=new QTimer(dialog);
        connect(timer,&QTimer::timeout,dialog,[this,graph,dialog,id,display,revision=s.revision,frame=s.frame]()mutable{
            if(!s.film || openRequested || movie || !dialog->isVisible() || dialog->isMinimized())return;
            if(frame!=s.frame){
                frame=s.frame;graph->setPlayhead(QtChannelTime(s.film,id.constData()));
            }
            if(revision!=s.revision && !running){
                ChannelSeries updated;
                if(!updated.read(id,false)){dialog->close();return;}
                revision=s.revision;display(updated);
                graph->setPlayhead(QtChannelTime(s.film,id.constData()));
            }
        });
        timer->start(50);
        dialog->resize(400,180);dialog->show();dialog->raise();dialog->activateWindow();
    }
    void dumpFloatLayers(const QList<QByteArray> &layers){
        int count=0,skipped=0;
        for(const auto &id:layers){
            ChannelSeries data;
            if(!data.read(id,true)){++skipped;continue;}
            if(layers.size()>1)console->append(QString("\n%1 [%2]\n").arg(data.name,QString::fromLatin1(id.toHex())),130,200,245);
            QString chunk;
            for(int i=0;i<data.ticks.size();++i){
                chunk+=QString::asprintf("%d %f %f\n",i,data.ticks[i]/10000.,double(data.values[i]));
                if(chunk.size()>32768){console->append(chunk,210,210,210);chunk.clear();}
            }
            if(!chunk.isEmpty())console->append(chunk,210,210,210);
            count+=int(data.ticks.size());
        }
        workspace->open(PanelWorkspace::Console);
        statusBar()->showMessage(tr("Wrote %1 float keys to the console. Skipped %2 unavailable layers.").arg(count).arg(skipped),7000);
    }
    void addChannelCommands(QMenu &menu,QTreeWidgetItem *item){
        if(!s.film)return;
        auto rows=item->isSelected()?elements->selectedItems():QList<QTreeWidgetItem*>{item};
        QList<QByteArray> layers;
        for(auto row:rows){
            auto id=QByteArray::fromHex(row->data(0,GuidRole).toString().toLatin1());
            FieldData info={};
            if(id.size()!=16 || !QtScriptValue(s.film,-1,id.constData(),nullptr,-1,info) || !info.owner)continue;
            if(rows.size()==1 && !strcmp(info.owner,"DmeChannel"))
                menu.addAction(tr("Show Channel Graph"),this,[this,id]{showChannelGraph(id);});
            // Retail 0x145c40 lists the action for a clicked channel at any
            // selection size, and 0x1456a0 ignores it unless one row is chosen.
            else if(row==item && !strcmp(info.owner,"DmeChannel"))
                menu.addAction(tr("Show Channel Graph"))->setEnabled(false);
            if(!strcmp(info.owner,"DmeFloatLogLayer") && !layers.contains(id))layers<<id;
        }
        if(!layers.isEmpty())menu.addSeparator();
        if(!layers.isEmpty())menu.addAction(tr("Dump float log to console"),this,[this,layers]{dumpFloatLayers(layers);});
    }
