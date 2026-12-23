    void populateParticles(){
        QTreeWidgetItem *group=nullptr;
        // The virtual folder bypasses arrangeObjects' top-level ordering.
        // Follow the shot's authored order before unbound and pending effects.
        QStringList ordered;
        QSet<QString> seen;
        for(const auto &id:TreeGroups::shotOrder.value(s.uid(s.shotId))){
            auto it=particles.constFind(id);
            if(it==particles.cend() || it->shot!=s.shotId || seen.contains(id))continue;
            seen.insert(id);ordered<<id;
        }
        for(auto it=particles.cbegin();it!=particles.cend();++it)
            if(it->shot==s.shotId && !seen.contains(it.key()))ordered<<it.key();
        for(const auto &id:ordered){
            const auto &p=particles[id];
            if(!group)group=new QTreeWidgetItem(sets,QStringList()<<tr("Particle Systems"));
            auto row=new QTreeWidgetItem(group,QStringList()<<p.name);
            group->setData(0,Qt::UserRole+22,true);putObject(row,p.id);
            row->setIcon(0,icon("particle_item"));
            row->setData(0,Qt::UserRole+12,p.id);
            auto points=particlePoints.value(p.id);
            auto effect=ParticleDefs::get(p.id);
            quint64 numeric=0;
            if(p.added)numeric=createdParticles.value(p.id).numeric;
            else if(particleCatalog && effect.bytes.isEmpty() && !p.type.isEmpty() && !points.isEmpty()){
                // Embedded definitions may differ from the catalog entry of
                // the same name. Only query named effects, once per session.
                if(!numericParticlePoints.contains(p.type)){
                    quint64 used=0,mask=0;
                    if(particleCatalog->Controls(p.type.toUtf8(),used,mask))
                        numericParticlePoints.insert(p.type,mask);
                }
                numeric=numericParticlePoints.value(p.type);
            }
            for(auto it=points.constBegin();it!=points.constEnd();++it){
                auto key=it.key();
                auto label=key<0?tr("Transform"):tr("Control point %1").arg(key);
                bool dataPoint=key>=0 && key<64 && (numeric&(1ULL<<key));
                if(dataPoint)label+=tr(" (numeric)");
                auto child=new QTreeWidgetItem(row,QStringList()<<label);
                child->setData(0,Qt::UserRole+8,it.value());
                if(dataPoint){
                    child->setData(0,Qt::UserRole+18,true);
                    child->setToolTip(0,tr("X, Y and Z supply values to this effect in local space. This point is not a world position."));
                }
            }
            if(pickModel==p.id){
                group->setExpanded(true);row->setExpanded(true);
                restoreSelection=row->childCount()?row->child(0):row;pickModel.clear();
            }
            row->setToolTip(0,tr("%1\nDouble-click to edit particle times").arg(effect.bytes.isEmpty()?p.type:effect.name+tr(" (instance)")));
        }
    }
    void editParticle(ParticleTrack &p){
        if(!p.valid(p.current)){
            pinElement(p.handle,p.name);
            statusBar()->showMessage(tr("This effect has missing, layered, or multiple timing intervals. Showing it in the Element Viewer."),6000);return;
        }
        pause();
        // Retail CQEditParticleSystemTimesDialog (0xeba4e ctor) title, including its plural "Systems".
        QDialog dialog(this);dialog.setWindowTitle(tr("Edit Particle Systems Times"));dialog.setMinimumWidth(360);
        QFormLayout form(&dialog);
        QLabel name(p.name);name.setTextFormat(Qt::PlainText);
        auto &v=p.current;auto &sim=p.gate[0];auto &emission=p.gate[1];auto &vis=p.gate[v.size()==6?2:0];
        double low=qMax(sim.frame(sim.low),qMax(emission.frame(emission.low),vis.frame(vis.low)));
        double high=qMin(sim.frame(sim.high),vis.frame(vis.high));
        if(high<low){statusBar()->showMessage(tr("Particle channels do not share a time range."),5000);return;}
        const double a=vis.frame(v.size()==6?v[4]:v[0]),b=emission.frame(v[3]),c=vis.frame(v.size()==6?v[5]:v[1]);
        if(!(s.fps>0) || !qIsFinite(s.fps))return;
        ParticleTimeFields timing(form,s.fps,a,b,c);
        // Retail rows are Start Time, Emission Duration, Lifetime, Time Scale
        // (AddRow_eb7f0 rows 0-3). Move the x64 time format row after them.
        auto formatRow=form.takeRow(0);
        QDoubleSpinBox scale;
        QCheckBox hold(tr("Freeze at frame"));
        QDoubleSpinBox freeze;
        if(v.size()==6){
            hold.setChecked(p.held());
            freeze.setRange(-1.e12,1.e12);freeze.setDecimals(4);
            freeze.setValue(p.held()?sim.frame(v[1]+1):double(s.frame));
            freeze.setEnabled(hold.isChecked());
            connect(&hold,SIGNAL(toggled(bool)),&freeze,SLOT(setEnabled(bool)));
        }
        double oldFreeze=freeze.value();
        FieldKey key={{},"simulationTimeScale"};FieldChange field;
        bool editable=p.added || (fieldRead(p.handle,key,field) && field.type==3);
        scale.setDecimals(4);scale.setRange(0.,100.);scale.setSingleStep(.05);
        scale.setValue(p.added?createdParticles.value(p.id).scale:editable?fieldText(field).toDouble():1.);scale.setEnabled(editable);
        double oldScale=scale.value();
        form.addRow(tr("Time Scale"),&scale);
        if(formatRow.labelItem && formatRow.fieldItem)
            form.addRow(formatRow.labelItem->widget(),formatRow.fieldItem->widget());
        delete formatRow.labelItem;delete formatRow.fieldItem; // wrappers only; widgets stay
        if(v.size()==6)form.addRow(&hold,&freeze);
        form.addRow(tr("Particle system"),&name);
        QLabel note(p.dedicated()?tr("End frames are inclusive. Timing can extend past a cut. Playback stays in this shot."):
            tr("End frames are inclusive. The original channel clip limits playback. Editing its keys does not move the clip."));
        note.setWordWrap(true);form.addRow(&note);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
        connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));form.addRow(&buttons);
        while(dialog.exec()){
            auto next=v;
            timing.readTimes();
            const double first=timing.first,lastEmission=timing.lastEmission,lastVisible=timing.lastVisible;
            if(a!=first || b!=lastEmission || c!=lastVisible){
                if(first>lastEmission || lastEmission>lastVisible){
                    note.setText(tr("Emission must end between start and lifetime end."));continue;
                }
                for(int i=0;i<v.size()/2;++i){
                    auto &g=p.gate[i];
                    if(first!=a)next[2*i]=g.time(first);
                    if(i==1?b!=lastEmission:c!=lastVisible)next[2*i+1]=g.time(i==1?lastEmission:lastVisible);
                }
            }
            if(v.size()==6 && (next!=v || hold.isChecked()!=p.held() || oldFreeze!=freeze.value())){
                if(hold.isChecked()){
                    int t=p.held() && oldFreeze==freeze.value()?v[1]+1:sim.time(freeze.value());
                    if(t<=next[0] || freeze.value()>lastVisible+.0001){
                        note.setText(tr("Freeze after the start and no later than the lifetime end."));continue;
                    }
                    next[1]=t-1;
                }else if(p.held() || c!=lastVisible)next[1]=sim.time(lastVisible);
            }
            if(!p.valid(next)){note.setText(tr("The recording cannot represent this interval."));continue;}
            if(next==v && oldScale==scale.value())return;
            history.beginMacro(tr("Modify Particle System Times"));
            if(p.added && oldScale!=scale.value())history.push(new ParticleRate(p.id,scale.value()));
            bool ok=p.added || oldScale==scale.value() || submitField(key,QString::number(scale.value(),'g',9));
            if(ok && next!=v)history.push(new ParticleTimesEdit(p,next));
            history.endMacro();return;
        }
    }
    void chooseParticle(){
        pause();
        QDialog dialog(this);dialog.setWindowTitle(tr("Particle Systems - %1").arg(s.shot));dialog.resize(690,450);
        QVBoxLayout layout(&dialog);
        QLineEdit filter;
        QFormLayout search;
        search.addRow(tr("Filter systems and effects"),&filter);layout.addLayout(&search);
        QLabel help(tr("Gold names are active at frame %1. Double-click a row to edit its timing.").arg(s.frame));
        layout.addWidget(&help);
        QStandardItemModel model;model.setHorizontalHeaderLabels(QStringList()<<tr("System")<<tr("Effect")<<tr("Start")<<tr("Emit until")<<tr("End")<<tr("Freeze"));
        for(auto &p:particles)if(p.shot==s.shotId){
            QList<QStandardItem*> row;
            auto item=new QStandardItem(p.name);item->setData(p.id,Qt::UserRole);item->setData(p.name,Qt::UserRole+1);row<<item<<new QStandardItem(p.type);row.last()->setData(p.type,Qt::UserRole+1);
            auto effect=ParticleDefs::get(p.id);
            if(!effect.bytes.isEmpty())row[1]->setText(effect.name+tr(" (instance)"));
            if(p.valid(p.current)){
                auto &v=p.current;
                for(int i:{0,3,v.size()==6?5:1}){
                    double f=p.gate[i/2].frame(v[i]);
                    auto cell=new QStandardItem(QString::number(f,'f',2));cell->setData(f,Qt::UserRole+1);row<<cell;
                }
                if(p.held()){
                    double f=p.gate[0].frame(v[1]+1);
                    auto cell=new QStandardItem(QString::number(f,'f',2));cell->setData(f,Qt::UserRole+1);row<<cell;
                }
                int k=v.size()==6?2:0;
                int t=p.gate[k].clock.tick(p.gate[k].clock,s.frame);
                if(t>=v[2*k] && t<=v[2*k+1])item->setForeground(QColor(239,196,109));
            }
            model.appendRow(row);
        }
        if(!model.rowCount()){statusBar()->showMessage(tr("No recorded particle systems in this shot."),5000);return;}
        QSortFilterProxyModel proxy;proxy.setSourceModel(&model);proxy.setFilterKeyColumn(-1);proxy.setFilterCaseSensitivity(Qt::CaseInsensitive);
        proxy.setSortRole(Qt::UserRole+1);
        connect(&filter,SIGNAL(textChanged(QString)),&proxy,SLOT(setFilterFixedString(QString)));
        QTreeView table;table.setModel(&proxy);table.setRootIsDecorated(false);table.setAlternatingRowColors(true);
        table.setEditTriggers(QAbstractItemView::NoEditTriggers);table.setSortingEnabled(true);table.sortByColumn(2,Qt::AscendingOrder);
        table.setColumnWidth(0,170);table.setColumnWidth(1,165);table.setColumnWidth(2,83);table.setColumnWidth(3,83);
        layout.addWidget(&table);
        QDialogButtonBox buttons(QDialogButtonBox::Cancel);layout.addWidget(&buttons);
        auto edit=buttons.addButton(tr("Edit Times..."),QDialogButtonBox::AcceptRole);
        auto jump=buttons.addButton(tr("Go to Start"),QDialogButtonBox::ActionRole);
        auto inspect=buttons.addButton(tr("Element Viewer"),QDialogButtonBox::ActionRole);
        connect(&table,SIGNAL(doubleClicked(QModelIndex)),&dialog,SLOT(accept()));
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        QSignalMapper actions;
        actions.setMapping(jump,2);actions.setMapping(inspect,3);
        for(auto action:{jump,inspect})connect(action,SIGNAL(clicked()),&actions,SLOT(map()));
        connect(&actions,SIGNAL(mappedInt(int)),&dialog,SLOT(done(int)));
        table.setCurrentIndex(proxy.index(0,0));edit->setDefault(true);
        int result=dialog.exec();if(!result)return;
        auto index=proxy.index(qMax(0,table.currentIndex().row()),0);
        auto p=particles.find(index.data(Qt::UserRole).toString());if(p==particles.end())return;
        if(result==1)editParticle(p.value());
        else if(result==2 && p->valid(p->current))seek(p->firstFrame());
        else pinElement(p->handle,p->name);
    }
