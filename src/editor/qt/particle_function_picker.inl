    // CParticleFunctionPickerFrame and CParticleChildrenPickerFrame in
    // vgui2/dme_controls/particlesystempropertiespanel.cpp.
    struct FunctionCatalog {
        struct Entry {QString name;int id;unsigned mask;};
        QMap<int,QString> filters;
        QVector<Entry> entries;
        using CatalogFn=bool(*)(int,void*,void(*)(void*,int,const char*),
                               void(*)(void*,const char*,int,unsigned));
        void load(int type){
            auto query=reinterpret_cast<CatalogFn>(GetProcAddress(GetModuleHandleW(L"client.dll"),"SFMPetFunctionCatalog"));
            if(query && query(type,this,[](void *ptr,int bit,const char *name){
                if(bit>=0 && bit<32 && name)static_cast<FunctionCatalog*>(ptr)->filters.insert(bit,utf(name));
            },[](void *ptr,const char *name,int id,unsigned mask){
                if(name && *name)static_cast<FunctionCatalog*>(ptr)->entries.append(Entry{utf(name),id,mask});
            }))return;
            // Older clients still supply the original name-only interface.
            ParticleDefs::factories->List(type,this,[](void *ptr,const char *name){
                if(name && *name)static_cast<FunctionCatalog*>(ptr)->entries.append(Entry{utf(name),-2,0});
            });
        }
    };
    // Children entries carry the candidate element in id. Retail lists every
    // known definition, so duplicate or blank names stay separate rows.
    QString pickParticleFunction(QWidget *owner,FunctionCatalog catalog,const QString &category,
                                 const QSet<QString> &used={},bool children=false,int *pickedId=nullptr){
        QDialog picker(owner);
        // Frame names and titles from the retail constructors and their
        // particlefunctionpicker.res / particlechildrenpicker.res layouts.
        picker.setObjectName(children?"ParticleChildrenPickerFrame":"ParticleFunctionPickerFrame");
        picker.setWindowTitle(children?tr("Select Child Particle Systems"):tr("Select Particle Function"));
        picker.setAccessibleDescription(category);
        picker.resize(480,510);
        QVBoxLayout layout(&picker);
        auto filterLabel=new QLabel(tr("Filter"));
        auto filters=new QComboBox;filters->setObjectName("FilterByOperatorType");filterLabel->setBuddy(filters);
        auto search=new QLineEdit;search->setClearButtonEnabled(true);
        search->setPlaceholderText(children?tr("Filter particle systems"):tr("Filter %1 functions").arg(category.toLower()));
        auto line=new QHBoxLayout;line->addWidget(filterLabel);line->addWidget(filters);line->addWidget(search,1);layout.addLayout(line);
        auto tree=new QTreeWidget;tree->setRootIsDecorated(false);tree->setAlternatingRowColors(true);
        tree->setUniformRowHeights(true);tree->setSelectionMode(QAbstractItemView::SingleSelection);
        tree->setObjectName(children?"ParticleChildrenList":"ParticleFunctionList");
        tree->setHeaderLabels({children?tr("Particle System Name"):tr("Particle Function Name")});
        layout.addWidget(tree,1);
        auto status=new QLabel;status->setWordWrap(true);layout.addWidget(status);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        auto accept=buttons.button(QDialogButtonBox::Ok);accept->setDefault(true);layout.addWidget(&buttons);
        // The .res labelText replaces the constructor's #MessageBox_OK.
        accept->setText(tr("Open"));accept->setObjectName("OkButton");
        buttons.button(QDialogButtonBox::Cancel)->setObjectName("CancelButton");
        unsigned masks=0;
        QMap<int,QString> occupied;
        for(const auto &entry:catalog.entries){
            masks|=entry.mask;
            if(entry.id>=0 && used.contains(entry.name.toCaseFolded()))occupied.insert(entry.id,entry.name);
        }
        filters->addItem(catalog.filters.value(0,tr("All")),0u);
        for(auto it=catalog.filters.cbegin();it!=catalog.filters.cend();++it)
            if(it.key()>0 && (masks & (1u<<it.key())))filters->addItem(it.value(),1u<<it.key());
        // Retail always shows the function filter, even with only row 0;
        // the children frame has none.
        filters->setVisible(!children);filterLabel->setVisible(!children);
        std::stable_sort(catalog.entries.begin(),catalog.entries.end(),[](const auto &a,const auto &b){
            return a.name.compare(b.name,Qt::CaseInsensitive)<0;
        });
        QSet<QString> seen;
        for(const auto &entry:catalog.entries){
            const auto name=entry.name.toCaseFolded();
            if(!children){
                if(seen.contains(name))continue;
                seen.insert(name);
            }
            auto item=new QTreeWidgetItem(tree,{entry.name});item->setData(0,Qt::UserRole,entry.mask);
            item->setData(0,Qt::UserRole+1,entry.id);
            if(children)continue;
            QString conflict;
            if(entry.id==-1 && used.contains(name))conflict=entry.name;
            if(entry.id>=0)conflict=occupied.value(entry.id);
            if(!conflict.isEmpty()){
                item->setDisabled(true);
                item->setToolTip(0,tr("Remove %1 first. Only one function of this kind is allowed.").arg(conflict));
            }
        }
        auto refresh=[&]{
            const unsigned mask=filters->currentData().toUInt();
            const auto text=search->text().trimmed();
            int total=0,available=0;
            QTreeWidgetItem *first=nullptr;
            auto current=tree->currentItem();
            for(int i=0;i<tree->topLevelItemCount();++i){
                auto item=tree->topLevelItem(i);
                bool show=(!mask || (item->data(0,Qt::UserRole).toUInt()&mask)) &&
                          item->text(0).contains(text,Qt::CaseInsensitive);
                item->setHidden(!show);
                if(!show)continue;
                ++total;
                if(item->isDisabled())continue;
                ++available;
                if(!first || item==current)first=item;
            }
            tree->setCurrentItem(first);
            if(first)tree->scrollToItem(first);
            accept->setEnabled(first!=nullptr);
            // Retail SetEmptyListText strings when nothing is listed at all.
            status->setText(!tree->topLevelItemCount()?(children?tr("No particle systems"):tr("No particle functions")):
                !total?(children?tr("No matching particle systems"):tr("No matching particle functions")):
                total==available?tr("%1 available").arg(available):
                tr("%1 available. %2 conflict with existing functions.").arg(available).arg(total-available));
        };
        auto choose=[&]{
            auto item=tree->currentItem();
            if(item && !item->isDisabled() && !item->isHidden())picker.accept();
        };
        connect(search,&QLineEdit::textChanged,&picker,refresh);
        connect(filters,&QComboBox::currentIndexChanged,&picker,refresh);
        connect(tree,&QTreeWidget::itemDoubleClicked,&picker,choose);
        connect(&buttons,&QDialogButtonBox::accepted,&picker,choose);
        connect(&buttons,&QDialogButtonBox::rejected,&picker,&QDialog::reject);
        refresh();search->setFocus();
        if(picker.exec()!=QDialog::Accepted || !tree->currentItem())return {};
        if(pickedId)*pickedId=tree->currentItem()->data(0,Qt::UserRole+1).toInt();
        return tree->currentItem()->text(0);
    }
