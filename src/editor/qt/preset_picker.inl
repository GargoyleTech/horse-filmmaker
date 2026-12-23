    bool pickPresetNames(QWidget *parent,const QString &title,const QStringList &names,const QSet<QString> &initial,QSet<QString> &result){
        QDialog dialog(parent);dialog.setWindowTitle(title);
        auto layout=new QVBoxLayout(&dialog);
        auto filter=new QLineEdit(&dialog);filter->setPlaceholderText(tr("Filter presets"));layout->addWidget(filter);
        // CPresetPickerFrame (presetpicker.cpp, resource/presetpicker.res):
        // a "PresetList" ListPanel with one sortable "Preset Name" column,
        // empty text "No presets" and "<no name>" for unnamed presets.
        auto list=new QTreeWidget(&dialog);list->setObjectName("PresetList");
        list->setHeaderLabels({tr("Preset Name")});list->setRootIsDecorated(false);
        list->setUniformRowHeights(true);list->header()->setSectionsClickable(true);
        layout->addWidget(list,1);
        // Retail's PresetNameSortFunc orders names case-insensitively.
        class PresetNameItem final : public QTreeWidgetItem {
        public:
            using QTreeWidgetItem::QTreeWidgetItem;
            bool operator<(const QTreeWidgetItem &other) const override {
                int order=QString::compare(text(0),other.text(0),Qt::CaseInsensitive);
                return order ? order<0 : text(0)<other.text(0);
            }
        };
        QList<QTreeWidgetItem*> items;
        QSet<QString> seen;
        for(const auto &name:names){
            const QString key=name.toLower();
            if(seen.contains(key))continue;
            seen.insert(key);
            auto item=new PresetNameItem(list,{name.isEmpty()?tr("<no name>"):name});item->setData(0,Qt::UserRole,key);
            item->setFlags(item->flags()|Qt::ItemIsUserCheckable);
            item->setCheckState(0,initial.contains(key)?Qt::Checked:Qt::Unchecked);
            items.append(item);
        }
        if(items.isEmpty()){
            auto empty=new QTreeWidgetItem(list,{tr("No presets")});
            empty->setFlags(Qt::NoItemFlags);
        }
        bool ascending=settings.value("PresetPicker/ascending",true).toBool();
        list->setSortingEnabled(true);
        list->sortByColumn(0,ascending?Qt::AscendingOrder:Qt::DescendingOrder);
        auto controls=new QHBoxLayout;layout->addLayout(controls);
        auto all=new QPushButton(tr("Select All"),&dialog),none=new QPushButton(tr("Select None"),&dialog);
        auto sort=new QPushButton(ascending?tr("Name: A to Z"):tr("Name: Z to A"),&dialog);
        sort->setToolTip(tr("Reverse the preset name order"));
        auto count=new QLabel(&dialog);controls->addWidget(all);controls->addWidget(none);controls->addWidget(sort);controls->addStretch();controls->addWidget(count);
        // The header click and the x64 button share one persisted order.
        connect(list->header(),&QHeaderView::sortIndicatorChanged,&dialog,[&](int,Qt::SortOrder order) {
            ascending=order==Qt::AscendingOrder;
            sort->setText(ascending?tr("Name: A to Z"):tr("Name: Z to A"));
            settings.setValue("PresetPicker/ascending",ascending);
        });
        connect(sort,&QPushButton::clicked,&dialog,[&] {
            list->sortByColumn(0,ascending?Qt::DescendingOrder:Qt::AscendingOrder);
        });
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);
        for(auto b:{all,none,sort})b->setAutoDefault(false);
        auto refresh=[&]{
            int selected=0;for(auto item:items)if(item->checkState(0)==Qt::Checked)++selected;
            count->setText(tr("%1 of %2 selected").arg(selected).arg(items.size()));
            buttons->button(QDialogButtonBox::Ok)->setEnabled(selected>0);
            all->setEnabled(!items.isEmpty());none->setEnabled(!items.isEmpty());sort->setEnabled(items.size()>1);
        };
        connect(list,&QTreeWidget::itemChanged,&dialog,[&](QTreeWidgetItem*,int){refresh();});
        connect(filter,&QLineEdit::textChanged,&dialog,[&](const QString &text){
            for(auto item:items)item->setHidden(!item->text(0).contains(text,Qt::CaseInsensitive));
        });
        auto setVisible=[&](Qt::CheckState state){
            {
                QSignalBlocker block(list);
                for(auto item:items)if(!item->isHidden())item->setCheckState(0,state);
            }
            refresh();
        };
        connect(all,&QPushButton::clicked,&dialog,[&]{setVisible(Qt::Checked);});
        connect(none,&QPushButton::clicked,&dialog,[&]{setVisible(Qt::Unchecked);});
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{
            QSet<QString> picked;
            for(auto item:items)if(item->checkState(0)==Qt::Checked)picked.insert(item->data(0,Qt::UserRole).toString());
            if(picked.isEmpty())return;
            result=picked;dialog.accept();
        });
        refresh();dialog.resize(420,500);
        return dialog.exec()==QDialog::Accepted;
    }
