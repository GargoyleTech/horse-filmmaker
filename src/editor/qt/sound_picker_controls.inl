QVector<SoundPicker::Entry> pickSounds(int &lane,int &frame,bool packedOnly,int replacing=0){
    using namespace SoundPicker;
    QDialog dlg(this);dlg.setObjectName("SoundPickerDialog");dlg.setWindowTitle(replacing?tr("Change Sound"):tr("Select Sound"));
    QVBoxLayout layout(&dlg);
    if(replacing){
        auto hint=new QLabel(tr("Replace audio in %n selected clip(s). Keep timing, fades, volume and pitch.",nullptr,replacing));
        hint->setWordWrap(true);layout.addWidget(hint);
    }
    // Retail keeps one CQSoundPickerDialog for Add Sound Clip and another
    // (GetInstance) for Change Sound, so filters, mod and folder survive
    // reopening until SFM exits. Nothing here is written to settings.
    struct Remembered {QString filters[2],mod,folder;};
    static Remembered remembered[2];
    auto &last=remembered[replacing?1:0];
    Catalog game,files;game.game=true;
    QtSoundCatalog(&game,Catalog::collect);
    QTabBar tabs;tabs.setExpanding(false);tabs.addTab(tr("Game Sounds"));tabs.addTab(tr("WAVs"));
    tabs.setCurrentIndex(1);layout.addWidget(&tabs);
    QLineEdit search;search.setPlaceholderText(tr("Filter by sound name, file or folder"));
    search.setAccessibleName(tr("Filter sounds"));
    auto colors=search.palette();colors.setColor(QPalette::PlaceholderText,QColor(160,160,160));search.setPalette(colors);
    search.setClearButtonEnabled(true);QComboBox mods;mods.addItem(tr("All Mods"));
    for(auto &path:game.roots){
        auto mod=QFileInfo(path).dir().dirName();
        if(mods.findText(mod)<0)mods.addItem(mod,mod);
    }
    auto packed=packedAssets(".wav")+packedAssets(".mp3");
    if(!packed.isEmpty() || packedOnly)mods.addItem(tr("Packed files"),tr("Packed files"));
    if(packedOnly)mods.setCurrentIndex(mods.count()-1);
    // Retail CBaseAssetPicker names: ModFilter combo with a 75 px Rescan
    // button beside it, FilterList text and the FolderFilter tree.
    mods.setObjectName("ModFilter");search.setObjectName("FilterList");
    QPushButton rescan(tr("Rescan"));rescan.setObjectName("RescanButton");rescan.setAutoDefault(false);
    rescan.setMinimumWidth(75);rescan.setToolTip(tr("Scan the mounted sound folders again"));
    QPushButton browse(tr("Browse..."));browse.setAutoDefault(false);
    auto filters=new QHBoxLayout;filters->addWidget(&mods);filters->addWidget(&rescan);
    filters->addWidget(&search,1);filters->addWidget(&browse);
    layout.addLayout(filters);
    QSplitter split(Qt::Horizontal);split.setChildrenCollapsible(false);
    QWidget pane;QVBoxLayout navigation(&pane);navigation.setContentsMargins(0,0,0,0);
    QTreeWidget folders;folders.setObjectName("FolderFilter");folders.setHeaderLabel(tr("Folders"));folders.setUniformRowHeights(true);
    folders.setMinimumWidth(125);folders.setIndentation(14);folders.setSortingEnabled(true);
    folders.sortItems(0,Qt::AscendingOrder);
    auto top=new QTreeWidgetItem(&folders,QStringList{tr("sound")});
    folders.setCurrentItem(top);top->setExpanded(true);
    QCheckBox recursive(tr("Check subfolders for files?"));recursive.setObjectName("SubDirCheck");
    recursive.setChecked(settings.value("SoundPickerDialog/subfolders",true).toBool());
    navigation.addWidget(&folders,1);navigation.addWidget(&recursive);split.addWidget(&pane);
    QHash<QString,QTreeWidgetItem*> pathsByName;
    QString pendingFolder;
    QHash<QTreeWidgetItem*,QSet<QString>> mounts;
    auto addFolders=[&](const QVector<Entry> &batch){
        const auto mod=mods.currentData().toString();
        for(const auto &entry:batch){
            auto parent=top;
            for(int start=0,end;(end=entry.file.indexOf('/',start))>=0;start=end+1){
                auto prefix=entry.file.left(end+1);
                auto &item=pathsByName[prefix.toLower()];
                if(!item){
                    item=new QTreeWidgetItem(parent,QStringList{entry.file.mid(start,end-start)});
                    item->setData(0,Qt::UserRole,prefix);item->setToolTip(0,"sound/"+prefix);
                }
                auto &sources=mounts[item];
                if(!sources.contains(entry.source)){
                    sources.insert(entry.source);
                    item->setHidden(!mod.isEmpty() && !sources.contains(mod));
                }
                if(!pendingFolder.isEmpty() && !item->isHidden() && folders.currentItem()==top
                   && !prefix.compare(pendingFolder,Qt::CaseInsensitive)){
                    pendingFolder.clear();folders.setCurrentItem(item);folders.scrollToItem(item);
                }
                parent=item;
            }
        }
    };
    Filter proxy;proxy.setSortCaseSensitivity(Qt::CaseInsensitive);
    // CIFMTool ChangeSound passes the sound shared by every selected clip to
    // SetInitialSound. The asset list selects it silently once scanned.
    QString initialSound;
    if(replacing){
        bool mixed=false;
        for(const auto &c:s.clips)if(c.lane && timeline->hasClip(c.id) && !mixed){
            if(initialSound.isEmpty())initialSound=c.wave;
            else if(initialSound.compare(c.wave,Qt::CaseInsensitive))mixed=true;
        }
        if(mixed)initialSound.clear();
    }
    proxy.pinned=initialSound;
    bool initialPending=!initialSound.isEmpty();
    QTreeView view;view.setModel(&proxy);view.setRootIsDecorated(false);view.setUniformRowHeights(true);
    view.setAccessibleName(tr("Sound results"));
    view.setAlternatingRowColors(true);view.setSelectionMode(replacing?QAbstractItemView::SingleSelection:QAbstractItemView::ExtendedSelection);
    view.setSelectionBehavior(QAbstractItemView::SelectRows);view.setSortingEnabled(true);
    view.setEditTriggers(QAbstractItemView::NoEditTriggers);split.addWidget(&view);
    split.setStretchFactor(0,0);split.setStretchFactor(1,1);split.setSizes({186,610});
    layout.addWidget(&split,1);
    // Retail FullPath shows <mod>\sound\<asset> for the last selected WAV.
    // It is read-only here rather than disabled so the path can be copied.
    QWidget fullPathRow;auto fullPathLayout=new QHBoxLayout(&fullPathRow);fullPathLayout->setContentsMargins(0,0,0,0);
    QLabel fullPathLabel(tr("Full Path"));QLineEdit fullPath;fullPath.setObjectName("FullPath");fullPath.setReadOnly(true);
    fullPathLabel.setBuddy(&fullPath);
    fullPathLayout->addWidget(&fullPathLabel);fullPathLayout->addWidget(&fullPath,1);layout.addWidget(&fullPathRow);
    QLabel count,detail;detail.setTextFormat(Qt::PlainText);detail.setTextInteractionFlags(Qt::TextSelectableByMouse);
    detail.setMinimumWidth(0);detail.setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    layout.addWidget(&count);layout.addWidget(&detail);
    QLabel orderLabel(tr("Placement order (drag to reorder)"));
    class PlacementList final:public QListWidget {
    public:
        std::function<void()> reordered;
    protected:
        void dropEvent(QDropEvent *event) override{
            QListWidget::dropEvent(event);
            if(event->isAccepted() && reordered)reordered();
        }
    } orderList;
    orderList.setAccessibleName(tr("Sound placement order"));
    orderList.setDragDropMode(QAbstractItemView::InternalMove);orderList.setDefaultDropAction(Qt::MoveAction);
    orderList.setMaximumHeight(100);orderList.setSelectionMode(QAbstractItemView::SingleSelection);
    orderLabel.hide();orderList.hide();layout.addWidget(&orderLabel);layout.addWidget(&orderList);
    Waveform wave;layout.addWidget(&wave);
    QPushButton play(tr("Play")),stop(tr("Stop"));play.setAutoDefault(false);stop.setAutoDefault(false);
    QCheckBox preview(tr("Auto-play"));bool audible=qgetenv("SFM_QT_SILENT").isEmpty();
    preview.setChecked(audible && settings.value("SoundPickerDialog/autoPlay",true).toBool());
    preview.setEnabled(audible);play.setEnabled(false);stop.setEnabled(audible);
    auto actions=new QHBoxLayout;actions->addWidget(&play);actions->addWidget(&stop);actions->addWidget(&preview);
    actions->addStretch();
    QComboBox tracks;
    for(auto it=s.tracks.cbegin();it!=s.tracks.cend();++it)if(it->kind==1)
        tracks.addItem(it->group+" / "+it->name,it.key());
    if(tracks.count())tracks.setCurrentIndex(qMax(0,tracks.findData(lane)));
    else tracks.addItem(tr("New sound track"),0);
    QSpinBox start;start.setRange(qMin(0,frame),qMax(frame,s.count-1));start.setValue(frame);
    if(!replacing){
        actions->addWidget(new QLabel(tr("Track")));actions->addWidget(&tracks);
        actions->addWidget(new QLabel(tr("Start frame")));actions->addWidget(&start);
    }
    layout.addLayout(actions);
    QDialogButtonBox buttons(QDialogButtonBox::Open|QDialogButtonBox::Cancel);
    layout.addWidget(&buttons);auto open=buttons.button(QDialogButtonBox::Open);open->setDefault(true);
    if(replacing)open->setText(tr("Replace"));
    QVector<Entry> result;
    QVector<QPersistentModelIndex> selectionOrder;
    QVector<QPersistentModelIndex> orderSources;
    auto showOrder=[&]{
        QSignalBlocker block(&orderList);
        orderList.clear();orderSources.clear();
        for(const auto &source:selectionOrder){
            if(!source.isValid())continue;
            const auto *catalog=static_cast<const Catalog*>(source.model());
            const auto &entry=catalog->rows[source.row()];
            auto item=new QListWidgetItem(&orderList);
            item->setData(Qt::UserRole,int(orderSources.size()));
            orderSources.append(source);
            item->setText(tr("%1. %2").arg(orderList.count()).arg(entry.alias.isEmpty()?entry.file:entry.alias));
            item->setToolTip(entry.file);
        }
        const bool visible=!replacing && orderList.count()>1;
        orderLabel.setVisible(visible);orderList.setVisible(visible);
    };
    orderList.reordered=[&]{
        selectionOrder.clear();
        for(int i=0;i<orderList.count();++i){
            auto item=orderList.item(i);
            const int id=item->data(Qt::UserRole).toInt();
            const auto source=orderSources.value(id);
            if(source.isValid()){
                selectionOrder.append(source);
                const auto *catalog=static_cast<const Catalog*>(source.model());
                const auto &entry=catalog->rows[source.row()];
                item->setText(tr("%1. %2").arg(i+1).arg(entry.alias.isEmpty()?entry.file:entry.alias));
            }
        }
    };
    QTimer scan,debounce,listen;debounce.setSingleShot(true);listen.setSingleShot(true);
    int root=-1;QSet<QString> seen;
    bool suppressSelectionPreview=false,autoPlaySelection=true,firstGameFilterFocus=true;
    QString tabFilters[2];
    int filterTab=1;
    QVector<QShortcut*> navigationShortcuts;
    std::unique_ptr<QDirIterator> iter;
    QString fullPathFor;
    auto showFullPath=[&]{
        const Entry *last=nullptr;
        if(tabs.currentIndex()==1)for(auto it=selectionOrder.crbegin();it!=selectionOrder.crend();++it)
            if(it->isValid() && it->model()==&files){last=&files.rows[it->row()];break;}
        const QString key=last?last->source+'\n'+last->file:QString();
        if(key==fullPathFor)return;
        fullPathFor=key;
        QString path;
        if(last){
            // The first mounted root of that mod holding the file wins, as
            // in the scan; packed entries have no loose path.
            for(const auto &root:game.roots)if(QFileInfo(root).dir().dirName()==last->source
                && QFileInfo::exists(root+'/'+last->file)){path=root+'/'+last->file;break;}
            if(path.isEmpty())path="sound/"+last->file;
        }
        fullPath.setText(QDir::toNativeSeparators(path));fullPath.setCursorPosition(0);
    };
    auto stats=[&]{
        showFullPath();
        int n=view.selectionModel()->selectedRows().size();
        const auto status=tr("%1 sounds, %2 selected%3").arg(proxy.rowCount()).arg(n)
            .arg(scan.isActive() && tabs.currentIndex()?tr(", scanning mounted folders"):QString());
        count.setText(status);
        // "Sound Files (matching/total)" with " ..." until the scan ends;
        // "Game Sound (matching/total)".
        if(tabs.currentIndex()==1)files.setTitle(tr("Sound Files (%1/%2)%3").arg(proxy.rowCount()).arg(files.rows.size())
            .arg(scan.isActive()?QStringLiteral(" ..."):QString()));
        else game.setTitle(tr("Game Sound (%1/%2)").arg(proxy.rowCount()).arg(game.rows.size()));
        search.setAccessibleDescription(status);
        view.setAccessibleDescription(status);
        open->setEnabled(n>0);
    };
    auto current=[&]()->Entry{
        auto i=proxy.mapToSource(view.currentIndex());
        return i.isValid()?static_cast<const Catalog*>(i.model())->rows[i.row()]:Entry{};
    };
    auto updateFilter=[&]{
        bool wav=tabs.currentIndex()==1;
        auto selected=folders.currentItem();
        suppressSelectionPreview=!wav;
        proxy.change(search.text(),wav?mods.currentData().toString():QString(),
            wav && selected?selected->data(0,Qt::UserRole).toString():QString(),!wav || recursive.isChecked());
        // RefreshAssetList selects the first match on both pages when nothing
        // is selected; OnNextSelectionIsDefault skips the audition for it.
        if(view.selectionModel()->selectedRows().isEmpty() && proxy.rowCount()){
            suppressSelectionPreview=true;
            view.selectionModel()->setCurrentIndex(proxy.index(0,0),QItemSelectionModel::ClearAndSelect|QItemSelectionModel::Rows);
        }
        suppressSelectionPreview=false;
        stats();
    };
    auto switchTab=[&]{
        stopAudition();listen.stop();wave.pcm={};wave.update();play.setEnabled(false);
        bool wav=tabs.currentIndex()==1;
        tabFilters[filterTab]=search.text();filterTab=tabs.currentIndex();
        debounce.stop();
        {QSignalBlocker block(&search);search.setText(tabFilters[filterTab]);}
        pane.setVisible(wav);mods.setVisible(wav);browse.setVisible(wav);
        rescan.setVisible(wav);fullPathRow.setVisible(wav);
        selectionOrder.clear();
        proxy.setSourceModel(wav?&files:&game);view.sortByColumn(wav?1:0,Qt::AscendingOrder);
        showOrder();
        view.setColumnWidth(0,wav?90:235);if(!wav)view.setColumnWidth(1,312);
        detail.setText(replacing?tr("Select one replacement sound. Shorter audio may leave silence at the end."):tr("Select one or more sounds to place them end to end."));
        updateFilter();
        search.setFocus();
        // Retail selects the existing filter on the first focus of Game Sounds.
        if(!wav && firstGameFilterFocus){search.selectAll();firstGameFilterFocus=false;}
    };
    connect(&tabs,&QTabBar::currentChanged,&dlg,switchTab);
    connect(&search,&QLineEdit::textChanged,&dlg,[&]{debounce.start(100);});
    connect(&debounce,&QTimer::timeout,&dlg,updateFilter);
    // The retail filter forwards navigation keys to the list on both pages
    // (CSoundPicker::OnKeyCodeTyped, CBaseAssetPicker::OnKeyCodeTyped) while
    // keeping focus in the filter, so typing can continue immediately.
    for(int key:{int(Qt::Key_Up),int(Qt::Key_Down),int(Qt::Key_PageUp),int(Qt::Key_PageDown)}){
        auto shortcut=new QShortcut(QKeySequence(key),&search);
        shortcut->setContext(Qt::WidgetShortcut);
        navigationShortcuts.append(shortcut);
        connect(shortcut,&QShortcut::activated,&dlg,[&,key]{
            if(debounce.isActive()){debounce.stop();updateFilter();}
            int count=proxy.rowCount();if(!count)return;
            int row=view.currentIndex().row();
            int step=(key==Qt::Key_PageUp || key==Qt::Key_PageDown)
                ?qMax(1,view.viewport()->height()/qMax(1,view.sizeHintForRow(0))):1;
            int next=qBound(0,(row<0?0:row)+(key==Qt::Key_Up || key==Qt::Key_PageUp?-step:step),count-1);
            auto index=proxy.index(next,0);
            view.selectionModel()->setCurrentIndex(index,QItemSelectionModel::ClearAndSelect|QItemSelectionModel::Rows);
            view.scrollTo(index);
        });
    }
    connect(&folders,&QTreeWidget::currentItemChanged,&dlg,updateFilter);
    connect(&recursive,&QCheckBox::toggled,&dlg,updateFilter);
    connect(&mods,&QComboBox::currentIndexChanged,&dlg,[&]{
        auto mod=mods.currentData().toString();
        auto selected=folders.currentItem();
        if(selected && selected!=top && !mod.isEmpty() && !mounts.value(selected).contains(mod))
            folders.setCurrentItem(top);
        for(auto it=mounts.cbegin();it!=mounts.cend();++it)
            it.key()->setHidden(!mod.isEmpty() && !it.value().contains(mod));
        updateFilter();
    });
    // The original picker returns multiple sounds in selection order.
    connect(view.selectionModel(),&QItemSelectionModel::selectionChanged,&dlg,
        [&](const QItemSelection &selected,const QItemSelection &deselected){
            QSet<QPersistentModelIndex> removed;
            for(const auto &index:deselected.indexes())if(index.column()==0)
                removed.insert(proxy.mapToSource(index));
            if(!removed.isEmpty())selectionOrder.removeIf([&](const QPersistentModelIndex &i){
                return !i.isValid() || removed.contains(i);
            });
            for(const auto &index:selected.indexes())if(index.column()==0){
                QPersistentModelIndex source(proxy.mapToSource(index));
                if(source.isValid() && !selectionOrder.contains(source))selectionOrder.append(source);
            }
            showOrder();
            stats();
        });
    connect(view.selectionModel(),&QItemSelectionModel::currentChanged,&dlg,[&]{
        stopAudition();listen.stop();wave.pcm={};wave.update();play.setEnabled(false);
        autoPlaySelection=!suppressSelectionPreview;
        auto r=current();detail.setText(r.file);
        if(!r.file.isEmpty())listen.start(170);
    });
    auto audition=[&]{
        auto r=current();
        if(!wave.pcm.bytes.isEmpty() && !playPickerWave(wave.pcm,r.gain,r.pitch/100.))
            detail.setText(tr("Could not open audio output."));
    };
    connect(&listen,&QTimer::timeout,&dlg,[&]{
        auto r=current();if(r.file.isEmpty())return;
        bool cached=waves.contains(r.file);
        if(!loadWave(1,r.file)){detail.setText(tr("Cannot read sound/%1").arg(r.file));return;}
        wave.pcm=cached?waves.value(r.file):waves.take(r.file);wave.update();
        detail.setText(tr("%1 s    %2 Hz    %3 ch    %4").arg(wave.pcm.count()*100./(wave.pcm.rate*r.pitch),0,'f',3)
            .arg(wave.pcm.rate).arg(wave.pcm.channels).arg(r.file));
        play.setEnabled(audible);
        if(preview.isChecked() && autoPlaySelection)audition();
    });
    connect(&play,&QPushButton::clicked,&dlg,audition);
    connect(&stop,&QPushButton::clicked,&dlg,[&]{listen.stop();stopAudition();});
    connect(&preview,&QCheckBox::toggled,&dlg,[&](bool on){if(!on)stopAudition();else audition();});
    connect(&buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
    connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
    connect(&view,&QTreeView::doubleClicked,&dlg,[&](QModelIndex i){if(i.isValid())dlg.accept();});
    connect(&browse,&QPushButton::clicked,&dlg,[&]{
        stopAudition();listen.stop();
        auto dir=settings.value("waveFolder",QDir("tf/sound").absolutePath()).toString();
        auto filter=tr("Audio files (*.wav *.mp3)");
        QStringList paths;
        if(replacing){
            auto path=QFileDialog::getOpenFileName(&dlg,tr("Choose replacement sound"),dir,filter);
            if(!path.isEmpty())paths<<path;
        }else paths=QFileDialog::getOpenFileNames(&dlg,tr("Add sound from a mounted sound folder"),dir,filter);
        if(paths.isEmpty())return;
        QVector<Entry> choices;
        for(auto path:paths){
            path=QDir::fromNativeSeparators(path);int at=path.lastIndexOf("/sound/",-1,Qt::CaseInsensitive);
            if(at<0){QMessageBox::warning(&dlg,tr("Select Sound"),tr("Choose files in a mounted sound folder."));return;}
            choices.append(Entry{path.mid(at+7)});
        }
        settings.setValue("waveFolder",QFileInfo(paths.first()).absolutePath());result=choices;dlg.accept();
    });
    connect(&scan,&QTimer::timeout,&dlg,[&]{
        QElapsedTimer timer;timer.start();QVector<Entry> batch;
        while(timer.elapsed()<10 && batch.size()<1500){
            QString file,mod;
            if(root<game.roots.size()){
                if(!iter || !iter->hasNext()){
                    if(++root>=game.roots.size())continue;
                    iter.reset(new QDirIterator(game.roots[root],{"*.wav","*.mp3"},QDir::Files,QDirIterator::Subdirectories));
                    continue;
                }
                file=iter->next().mid(game.roots[root].size()+1);
                mod=QFileInfo(game.roots[root]).dir().dirName();
            }else if(!packed.isEmpty()){
                file=QDir::fromNativeSeparators(packed.takeLast());
                if(!file.startsWith("sound/",Qt::CaseInsensitive))continue;
                file.remove(0,6);mod=tr("Packed files");
            }else{scan.stop();break;}
            auto key=file.toLower();if(seen.contains(key))continue;seen.insert(key);
            batch.append(Entry{file,{},mod});
        }
        const int before=int(files.rows.size());
        addFolders(batch);files.append(batch);
        for(int row=before;initialPending && row<files.rows.size();++row){
            if(files.rows[row].file.compare(initialSound,Qt::CaseInsensitive))continue;
            initialPending=false;
            auto index=proxy.mapFromSource(files.index(row,0));
            if(tabs.currentIndex()!=1 || !index.isValid() || !view.selectionModel()->selectedRows().isEmpty())break;
            suppressSelectionPreview=true;
            view.selectionModel()->setCurrentIndex(index,QItemSelectionModel::ClearAndSelect|QItemSelectionModel::Rows);
            suppressSelectionPreview=false;
            view.scrollTo(index);
        }
        // OnTick ends the scan with RefreshAssetList, which picks the first
        // match if nothing is selected.
        if(!scan.isActive() && tabs.currentIndex()==1)updateFilter();
        else stats();
    });
    // CBaseAssetPicker::RescanAssets: empty the list and folder tree, then
    // walk the mounted sound folders again. The open folder is reselected
    // when it reappears.
    connect(&rescan,&QPushButton::clicked,&dlg,[&]{
        stopAudition();listen.stop();wave.pcm={};wave.update();play.setEnabled(false);
        detail.setText(replacing?tr("Select one replacement sound. Shorter audio may leave silence at the end."):tr("Select one or more sounds to place them end to end."));
        auto selected=folders.currentItem();
        if(selected && selected!=top)pendingFolder=selected->data(0,Qt::UserRole).toString();
        {
            QSignalBlocker block(&folders);
            folders.setCurrentItem(top);
            qDeleteAll(top->takeChildren());
        }
        pathsByName.clear();mounts.clear();
        if(tabs.currentIndex()==1)selectionOrder.clear();
        files.clear();showOrder();
        seen.clear();root=-1;iter.reset();initialPending=false;
        packed=packedAssets(".wav")+packedAssets(".mp3");
        if(!packed.isEmpty() && mods.findData(tr("Packed files"))<0)mods.addItem(tr("Packed files"),tr("Packed files"));
        fullPathFor=QStringLiteral("\x01");
        updateFilter();scan.start(12);stats();
    });
    tabFilters[0]=last.filters[0];
    {QSignalBlocker block(&search);search.setText(last.filters[1]);}
    if(!packedOnly && !last.mod.isEmpty() && mods.findData(last.mod)>0)mods.setCurrentIndex(mods.findData(last.mod));
    pendingFolder=last.folder;
    scan.start(12);switchTab();dlg.resize(815,595);
    dlg.restoreGeometry(settings.value("SoundPickerDialog/geometry").toByteArray());
    split.restoreState(settings.value("SoundPickerDialog/split").toByteArray());
    search.setFocus();bool accepted=dlg.exec()==QDialog::Accepted;
    scan.stop();listen.stop();debounce.stop();stopAudition();
    tabFilters[filterTab]=search.text();
    last.filters[0]=tabFilters[0];last.filters[1]=tabFilters[1];
    if(!packedOnly)last.mod=mods.currentData().toString();
    // A folder still waiting to reappear after a rescan (or the first scan)
    // is kept rather than forgotten.
    if(!packedOnly)last.folder=folders.currentItem() && folders.currentItem()!=top?folders.currentItem()->data(0,Qt::UserRole).toString():pendingFolder;
    settings.setValue("SoundPickerDialog/geometry",dlg.saveGeometry());
    settings.setValue("SoundPickerDialog/subfolders",recursive.isChecked());
    if(tabs.currentIndex()==1)settings.setValue("SoundPickerDialog/split",split.saveState());
    if(audible)settings.setValue("SoundPickerDialog/autoPlay",preview.isChecked());
    if(!accepted)return {};
    if(result.isEmpty()){
        for(const auto &source:selectionOrder){
            auto row=proxy.mapFromSource(source);
            if(row.isValid() && view.selectionModel()->isRowSelected(row.row(),{}))
                result<<static_cast<const Catalog*>(proxy.sourceModel())->rows[source.row()];
        }
    }
    lane=tracks.currentData().toInt();frame=start.value();
    return result;
}
void insertPickedSounds(int lane,int frame,bool packedOnly=false){
    pause();
    auto entries=pickSounds(lane,frame,packedOnly);
    if(entries.isEmpty() || movie || openRequested || !s.trackHost.attach)return;
    bool create=lane==0;
    if(create)lane=s.lanes+1;
    auto track=create?Session::Lane{tr("Sound 1"),QUuid::createUuid().toRfc4122().toHex(),
                        s.trackHost.prototype,true,"Sound"}:s.tracks.value(lane);
    if(create){track.kind=1;track.synched=track.synchedOrig=true;}
    if(track.kind!=1 || !track.binding.base.tick || !track.binding.base.global)return;
    QVector<Clip> batch;QStringList ids;
    for(const auto &r:entries){
        if(!loadWave(lane,r.file)){
            QMessageBox::warning(this,tr("Add Sound Clip"),tr("Could not load sound/%1. No clips were added.").arg(r.file));return;
        }
        Clip c=soundClip(lane,r.file,frame,SoundSettings{r.gain,0,0},&track);
        if(!r.alias.isEmpty()){c.name=c.gameAlias=r.alias;c.gamePitch=r.pitch;c.gameLevel=r.level;}
        auto &pcm=waves[r.file];
        int limit=c.filmTime(s.count);
        if(auto owner=soundOwner(c.ref))limit=qMin(limit,c.filmTime(owner->end));
        if(!batch.isEmpty())c.state.start=batch.last().state.end();
        if(c.state.duration<=0 || c.state.start>=limit){
            QMessageBox::warning(this,tr("Add Sound Clip"),tr("There is no room for %1 at this point on the track. No clips were added.").arg(c.name));return;
        }
        auto duration=qMax(1,qRound(pcm.count()*10000./pcm.rate*100./r.pitch));
        c.state.duration=qMin(duration,limit-c.state.start);c.original=c.state;c.sync();
        ids<<c.id;batch<<c;
    }
    int first=int(s.clips.size());
    history.push(new SoundBatchEdit(batch,track,create));
    if(s.clips.size()!=first+batch.size()){
        QMessageBox::warning(this,tr("Add Sound Clip"),tr("The track rejected the selection."));return;
    }
    updateMonitor();clipMode();seek(frame);timeline->selectSound(s.clips[first]);timeline->setClipIds(ids);timeline->update();
}
