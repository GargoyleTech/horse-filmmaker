// CQSFMController::OnLoadMap (sfm_controller_r1e.cpp:25-41) opens
// CQAssetPickerDialog("Select .BSP file","BSP Files","bsp","maps","bspName").
// CBaseAssetPicker (baseassetpicker.cpp:933-983) shows a Mod Filter with
// Rescan, a folder tree, the Mod / BSP Files / Times Used list, a read-only
// Full Path and a filter that must match every space-separated term.
// assetpicker.cpp:46-71 hides the picker's own Open/Cancel, Find Asset and the
// used-only check, so the dialog keeps its own buttons. The x64 message,
// installed-game tip, header details and validation loop stay.
class MapPickerFilter:public QSortFilterProxyModel {
    QString mod,prefix;
    QStringList terms;
    bool subfolders=true;
public:
    void select(const QString &modLabel,const QString &folder,bool recursive,const QString &text){
        mod=modLabel;prefix=folder;subfolders=recursive;
        QString typed=QDir::fromNativeSeparators(text.trimmed());
        if(typed.startsWith("maps/",Qt::CaseInsensitive))typed.remove(0,5);
        terms=typed.split(' ',Qt::SkipEmptyParts);
        invalidateFilter();
    }
    bool filterAcceptsRow(int row,const QModelIndex &parent)const override{
        if(!mod.isEmpty() && sourceModel()->index(row,0,parent).data().toString()!=mod)return false;
        const QString name=sourceModel()->index(row,1,parent).data(Qt::UserRole).toString();
        const QString label=sourceModel()->index(row,1,parent).data().toString();
        if(!name.startsWith(prefix,Qt::CaseInsensitive))return false;
        if(!subfolders && name.mid(prefix.size()).contains('/'))return false;
        for(const auto &term:terms)if(!label.contains(term,Qt::CaseInsensitive))return false;
        return true;
    }
};
namespace MapPicker {
struct Entry{QString name,mod,path;};
// Loose maps folders in search order: the active mod, the GAME roots the
// model host reported, then the game folders beside the working directory.
static QList<QPair<QString,QString>> roots(){
    QList<QPair<QString,QString>> out;QSet<QString> seen;
    auto add=[&](const QString &base){
        if(base.isEmpty())return;
        const QDir dir(base);
        if(!dir.exists("maps"))return;
        const QString maps=QDir::cleanPath(dir.absoluteFilePath("maps"));
        if(seen.contains(maps.toLower()))return;
        seen.insert(maps.toLower());out.append({dir.dirName(),maps});
    };
    add(activeModDirectory());
    for(const auto &models:modelRoots)add(QFileInfo(models).path());
    for(const auto &entry:QDir(".").entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot,QDir::Name))add(entry.absoluteFilePath());
    return out;
}
static QVector<Entry> scan(){
    const auto folders=roots();
    QVector<Entry> entries;
    for(const auto &name:SessionMaps::mounted()){
        Entry e{name,QString(),QString()};
        for(const auto &root:folders){
            const QFileInfo file(QDir(root.second).filePath(name+".bsp"));
            if(file.isFile()){e.mod=root.first;e.path=file.absoluteFilePath();break;}
        }
        const int slash=name.indexOf('/');
        const QString game=name.left(slash).toLower();
        if(e.path.isEmpty() && slash>0 && sourceGames().contains(game)){
            e.mod=game;
            for(const auto &dir:sourceMaps(game)){
                const QFileInfo file(QDir(dir).filePath(name.mid(slash+1)+".bsp"));
                if(file.isFile()){e.path=QDir::cleanPath(file.absoluteFilePath());break;}
            }
            if(e.path.isEmpty())e.path=sourceVpkMaps(game).value(name.mid(slash+1).toLower()).vpk;
        }
        if(e.mod.isEmpty())e.mod=QObject::tr("Packed");
        if(e.path.isEmpty())e.path="maps/"+name+".bsp";
        entries.append(e);
    }
    return entries;
}
}
static bool pickSessionMap(QWidget *parent,QSettings &prefs,QString &result,const QString &current){
    QDialog dialog(parent);
    dialog.setObjectName("BSPPickerDialog");
    const bool plain=!result.isEmpty() && result==current;
    dialog.setWindowTitle(plain?QObject::tr("Select .BSP file"):QObject::tr("Load Map"));
    if(!dialog.restoreGeometry(prefs.value("BSPPickerDialog/geometry").toByteArray()))dialog.resize(640,600);
    QVBoxLayout layout(&dialog);
    QLabel message;
    message.setWordWrap(true);message.setTextFormat(Qt::PlainText);
    if(result.isEmpty())message.setText(QObject::tr("This session does not specify a map. Select a replacement."));
    else if(result!=current)message.setText(QObject::tr("The map %1 is unavailable. Select a replacement.").arg(result));
    else message.setText(QObject::tr("Current map   %1").arg(current));
    layout.addWidget(&message);
    for(const auto &game:sourceGames())if(!sourceMaps(game).isEmpty()){
        auto tip=new QLabel(QObject::tr("Installed maps have a game prefix such as portal2/ or tf2/. The editor copies each selected BSP into this mod once."),&dialog);
        tip->setWordWrap(true);
        layout.addWidget(tip);break;
    }
    QHBoxLayout bar;
    bar.addWidget(new QLabel(QObject::tr("Mod Filter"),&dialog));
    QComboBox mods;mods.setObjectName("ModFilter");bar.addWidget(&mods,1);
    QPushButton rescan(QObject::tr("Rescan"));rescan.setObjectName("RescanButton");
    rescan.setAutoDefault(false);rescan.setFixedWidth(75);bar.addWidget(&rescan);
    layout.addLayout(&bar);
    QCheckBox subfolders(QObject::tr("Check subfolders for files?"));subfolders.setChecked(true);
    layout.addWidget(&subfolders);
    QSplitter files(Qt::Vertical);files.setChildrenCollapsible(false);
    QTreeWidget tree;tree.setHeaderHidden(true);tree.setUniformRowHeights(true);tree.setIndentation(14);
    tree.setMinimumHeight(60);
    QStandardItemModel source;
    MapPickerFilter proxy;
    proxy.setSourceModel(&source);proxy.setSortCaseSensitivity(Qt::CaseInsensitive);
    QTreeView list;list.setModel(&proxy);list.setRootIsDecorated(false);list.setUniformRowHeights(true);
    list.setEditTriggers(QAbstractItemView::NoEditTriggers);list.setSelectionBehavior(QAbstractItemView::SelectRows);
    list.setAlternatingRowColors(true);list.setMinimumHeight(120);
    files.addWidget(&tree);files.addWidget(&list);files.setSizes({120,320});
    layout.addWidget(&files,1);
    QFormLayout form;
    QLineEdit fullPath;fullPath.setReadOnly(true);fullPath.setObjectName("FullPath");
    form.addRow(QObject::tr("Full Path"),&fullPath);
    QLineEdit filter;filter.setObjectName("FilterList");
    filter.setPlaceholderText(QObject::tr("Filter mounted maps or type a map name"));
    form.addRow(QObject::tr("Filter"),&filter);
    layout.addLayout(&form);
    QLabel details;
    details.setTextFormat(Qt::PlainText);details.setWordWrap(true);
    details.setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout.addWidget(&details);
    QDialogButtonBox buttons(QDialogButtonBox::Open|QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Open)->setText(QObject::tr("Load Map"));
    buttons.button(QDialogButtonBox::Open)->setDefault(true);
    QObject::connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    QObject::connect(&list,&QTreeView::doubleClicked,&dialog,&QDialog::accept);
    layout.addWidget(&buttons);
    auto refilter=[&]{
        auto item=tree.currentItem();
        proxy.select(mods.currentIndex()>0?mods.currentText():QString(),
                     item?item->data(0,Qt::UserRole).toString():QString(),subfolders.isChecked(),filter.text());
    };
    auto fill=[&]{
        const QString keptMod=mods.currentIndex()>0?mods.currentText():QString();
        const auto entries=MapPicker::scan();
        source.clear();
        source.setHorizontalHeaderLabels({QObject::tr("Mod"),QObject::tr("BSP Files"),QObject::tr("Times Used")});
        QStringList labels;
        tree.clear();
        auto root=new QTreeWidgetItem(&tree,{QObject::tr("All Maps")});
        root->setData(0,Qt::UserRole,QString());
        QHash<QString,QTreeWidgetItem*> nodes;
        for(const auto &e:entries){
            auto mod=new QStandardItem(e.mod);
            auto file=new QStandardItem(e.name+".bsp");
            file->setData(e.name,Qt::UserRole);file->setData(e.path,Qt::UserRole+1);
            file->setToolTip(QDir::toNativeSeparators(e.path));
            auto used=new QStandardItem;used->setData(!current.isEmpty() && !e.name.compare(current,Qt::CaseInsensitive)?1:0,Qt::DisplayRole);
            source.appendRow({mod,file,used});
            if(!labels.contains(e.mod))labels<<e.mod;
            const auto parts=e.name.split('/');
            QTreeWidgetItem *parentItem=root;QString prefix;
            for(int i=0;i+1<parts.size();++i){
                prefix+=parts[i]+'/';
                auto &node=nodes[prefix.toLower()];
                if(!node){node=new QTreeWidgetItem(parentItem,{parts[i]});node->setData(0,Qt::UserRole,prefix);}
                parentItem=node;
            }
        }
        tree.sortItems(0,Qt::AscendingOrder);
        root->setExpanded(true);
        {
            QSignalBlocker block(&tree);
            tree.setCurrentItem(root);
        }
        labels.sort(Qt::CaseInsensitive);
        {
            QSignalBlocker block(&mods);
            mods.clear();mods.addItem(QObject::tr("All Mods"));mods.addItems(labels);
            const int kept=keptMod.isEmpty()?0:mods.findText(keptMod);
            mods.setCurrentIndex(kept>0?kept:0);
        }
        list.header()->setStretchLastSection(false);
        list.header()->setSectionResizeMode(1,QHeaderView::Stretch);
        list.setColumnWidth(0,90);list.setColumnWidth(2,80);
        refilter();
        list.sortByColumn(1,Qt::AscendingOrder);
    };
    list.setSortingEnabled(true);
    fill();
    QObject::connect(&filter,&QLineEdit::textChanged,&dialog,[&]{refilter();});
    QObject::connect(&mods,&QComboBox::currentIndexChanged,&dialog,[&]{refilter();});
    QObject::connect(&subfolders,&QCheckBox::toggled,&dialog,[&]{refilter();});
    QObject::connect(&tree,&QTreeWidget::currentItemChanged,&dialog,[&]{refilter();});
    QObject::connect(&rescan,&QPushButton::clicked,&dialog,[&]{fill();});
    QObject::connect(list.selectionModel(),&QItemSelectionModel::currentChanged,&dialog,[&](const QModelIndex &index){
        const auto file=index.isValid()?index.sibling(index.row(),1):QModelIndex();
        fullPath.setText(file.isValid()?QDir::toNativeSeparators(file.data(Qt::UserRole+1).toString()):QString());
        details.setText(file.isValid()?SessionMaps::details(file.data(Qt::UserRole).toString(),true):QString());
    });
    // Slot68/Slot69 pass GetMapName() as both the selection and the filter.
    // Typing in the filter drops that preselection so a typed name wins.
    if(plain){
        filter.setText(current);
        if(proxy.rowCount()==0)filter.clear();
    }
    bool preselected=false;
    if(!result.isEmpty()){
        for(int row=0;row<proxy.rowCount();++row){
            const auto index=proxy.index(row,1);
            if(index.data(Qt::UserRole).toString().compare(result,Qt::CaseInsensitive))continue;
            list.setCurrentIndex(index);
            list.scrollTo(index,QAbstractItemView::PositionAtCenter);
            preselected=true;break;
        }
    }
    QObject::connect(&filter,&QLineEdit::textEdited,&dialog,[&]{
        if(preselected){list.clearSelection();preselected=false;}
    });
    QObject::connect(&list,&QTreeView::pressed,&dialog,[&]{preselected=false;});
    filter.setFocus();
    filter.selectAll();
    bool accepted=false;
    while(dialog.exec()==QDialog::Accepted){
        const auto selected=list.currentIndex();
        QString chosen=QDir::fromNativeSeparators(filter.text().trimmed());
        if(chosen.startsWith("maps/",Qt::CaseInsensitive))chosen.remove(0,5);
        if(chosen.endsWith(".bsp",Qt::CaseInsensitive))chosen.chop(4);
        if(list.selectionModel()->hasSelection() && selected.isValid())chosen=selected.sibling(selected.row(),1).data(Qt::UserRole).toString();
        else if(proxy.rowCount()==1)chosen=proxy.index(0,1).data(Qt::UserRole).toString();
        if(SessionMaps::valid(chosen)){result=chosen;accepted=true;break;}
        message.setText(QObject::tr("Could not load %1.").arg(chosen));
        details.setText(SessionMaps::details(chosen));
        filter.selectAll();filter.setFocus();
    }
    prefs.setValue("BSPPickerDialog/geometry",dialog.saveGeometry());
    return accepted;
}
