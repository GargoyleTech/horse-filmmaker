    class PetTool final:public QDialog {
    public:
        Editor *editor;
        QByteArray data,originalHash,clipboard;
        QMap<QByteArray,QVector<int>> functionNodes;
        QString path,legacy;
        QUndoStack undo;
        QLineEdit *filter;
        QListWidget *systems;
        QTreeWidget *props;
        PetPreview *preview;
        QSlider *time;
        QTimer clock;
        QPushButton *play;
        QSplitter *columns,*left,*right;
        QLabel *status;
        int totalSystems=0,propertySource=-1;
        QVector<int> clipboardRoots;
        QPushButton *renameButton=nullptr,*editButton=nullptr,*duplicateButton=nullptr,*deleteButton=nullptr;
        QVector<int> selectedSystems()const{
            QVector<int> ids;
            for(auto item:systems->selectedItems())ids<<item->data(Qt::UserRole).toInt();
            std::sort(ids.begin(),ids.end());
            return ids;
        }
        int selected()const{
            auto rows=systems->selectedItems();
            return rows.size()==1?rows.first()->data(Qt::UserRole).toInt():-1;
        }
        void title(){
            auto file=path.isEmpty()?legacy.isEmpty()?tr("Untitled"):QFileInfo(legacy).fileName()+tr(" (converted copy)"):QFileInfo(path).fileName();
            setWindowTitle(file+(undo.isClean()?"":" *")+tr(" - Particle Editor Tool"));
        }
        template<class F> bool attempt(F fn){
            try{fn();return true;}
            catch(const std::exception &e){QMessageBox::warning(this,tr("Particle Editor Tool"),utf(e.what()));return false;}
        }
        void stop(){clock.stop();play->setText(tr("Play"));}
#include "pet_controls.inl"
#include "pet_monitor.inl"
#include "pet_properties.inl"
#include "pet_refresh.inl"
#include "pet_relatives.inl"
#include "pet_grid.inl"
#include "pet_layout.inl"
        void simulate(){
            selectionTimer.stop();
            int id=previewTarget();
            if(preview->effect.bytes.isEmpty()){
                if(id<0)return;
                try{
                    const auto &src=*working;
                    previewSystem=ParticleDefs::raw(src[id].guid);
                    preview->effect=previewDefinition(id);preview->probe();controlRows();updateHelper();
                }catch(const std::exception &e){stop();preview->note=utf(e.what());preview->update();return;}
            }
            preview->sample(time->value());
            if(preview->count<0)stop();
        }
        void inspect(bool documentChanged=false){
            int count=systems->selectedItems().size();
            renameButton->setEnabled(count==1);editButton->setEnabled(count==1);
            duplicateButton->setEnabled(count>0);deleteButton->setEnabled(count>0);
            status->setText(tr("%1 selected    %2 of %3 systems").arg(count).arg(systems->count()).arg(totalSystems));
            valueNode=-1;values->clear();
            {QSignalBlocker quiet(props);props->clear();}
            preview->helper.clear();
            refreshPreview(documentChanged);
            int id=selected();if(id<0)return;
            const auto &src=*working;
            auto root=new QTreeWidgetItem(props,{PetFile::name(src[id])});
            root->setData(0,Qt::UserRole,id);
            for(auto group:PetFile::groups){
                auto refs=src[id].refs(group.toUtf8().constData());
                group[0]=group[0].toUpper();
                auto section=new QTreeWidgetItem(root,{group+QString(" (%1)").arg(refs.size())});
                section->setData(0,Qt::UserRole+3,group.toLower());
                for(int pos=0;pos<int(refs.size());++pos){
                    int node=refs[pos];if(node<0)continue;
                    auto name=PetFile::name(src[node]);
                    if(name.isEmpty())name=QString::fromUtf8(ParticleDefs::raw(src[node].str("functionName")));
                    auto item=new QTreeWidgetItem(section,{name});
                    item->setData(0,Qt::UserRole+2,pos);item->setData(0,Qt::UserRole,node);item->setData(0,Qt::UserRole+1,group.toLower());
                }
                section->setExpanded(true);
            }
            root->setExpanded(true);props->setCurrentItem(root);
        }
        void showData(const QByteArray &bytes,int focus=-1,QVector<int> selection={}){
            const bool changed=data!=bytes;
            auto graph=std::make_unique<dmx::Document>(dmx::Bytes(bytes.begin(),bytes.end()));
            PetFile::check(*graph);working=std::move(graph);
            const auto &src=*working;
            data=bytes;
            {QSignalBlocker block(systems);systems->clear();
                QListWidgetItem *chosen=nullptr;
                if(selection.isEmpty() && focus>=0)selection<<focus;
                QSet<int> wanted(selection.cbegin(),selection.cend());
                auto ids=src[0].refs(PetFile::listKey);
                for(int id:ids){
                    auto name=PetFile::name(src[id]);
                    if(!name.contains(filter->text(),Qt::CaseInsensitive))continue;
                    auto item=new QListWidgetItem(name,systems);item->setData(Qt::UserRole,id);
                    if(wanted.contains(id)){
                        item->setSelected(true);
                        if(!chosen || id==focus)chosen=item;
                    }
                }
                if(!chosen && systems->count()){
                    chosen=systems->item(0);chosen->setSelected(true);
                }
                systems->setCurrentItem(chosen,QItemSelectionModel::NoUpdate);
                totalSystems=int(ids.size());
            }
            mapRelatives();inspect(changed);title();
        }
        void publishCopies(SessionFile::DmxWriter &out,const dmx::Document &src,const dmx::Document &graph,
                           const QMap<int,int> &copied,const QVector<int> &published){
                QSet<QString> names;
                for(int i:src[0].refs(PetFile::listKey))names.insert(PetFile::name(src[i]).toCaseFolded());
                for(int i:published){
                    auto base=PetFile::name(graph[copied.key(i)]),label=base;
                    for(int n=1;names.contains(label.toCaseFolded());++n)label=base+"_copy"+QString::number(n);
                    PetFile::verifyName(src,label);names.insert(label.toCaseFolded());out.rename(i,label.toUtf8());
                }
                out.appendRefs(src,0,PetFile::listKey,published);
        }
#include "pet_functions.inl"
        struct Change:QUndoCommand {
            PetTool *tool;
            QByteArray before,after;
            int oldId,newId;
            QVector<int> oldSelection,newSelection;
            FunctionRows oldRows,newRows;
            Change(PetTool *t,QString label,QByteArray next,int id):QUndoCommand(label),tool(t),before(t->data),after(next),oldId(t->selected()),newId(id),oldSelection(t->selectedSystems()),oldRows(t->functionRows()){}
            void apply(QByteArray bytes,int id,const QVector<int> &selection){
                QSignalBlocker block(tool->filter);tool->filter->clear();tool->showData(bytes,id,selection);
            }
            void redo()override{apply(after,newId,newSelection);tool->selectFunctions(newRows);}
            void undo()override{apply(before,oldId,oldSelection);tool->selectFunctions(oldRows);}
        };
        void commit(QString label,QByteArray next,int id,QVector<int> selection={},FunctionRows rows={}){
            if(next==data)return;
            dmx::Document src(dmx::Bytes(next.begin(),next.end()));PetFile::check(src);
            auto change=new Change(this,label,next,id);change->newSelection=selection;change->newRows=rows;undo.push(change);
        }
        void edit(bool add=false,QByteArray group={}){
            int id=selected();if(id<0)return;
            bool resume=clock.isActive();stop();QByteArray next=data;
            auto item=props->currentItem();
            // Apply commits without closing, so the preview shows the edit.
            editor->editDefinition({},id,&next,item?item->data(0,Qt::UserRole).toInt():-1,this,add,group,[&](const QByteArray &bytes){
                bool ok=attempt([&]{commit(tr("Edit Properties"),bytes,id);});
                if(resume && !clock.isActive() && !selectionTimer.isActive())startPreview(true);
                return ok;
            });
            attempt([&]{commit(tr("Edit Properties"),next,id);});
            if(resume && !clock.isActive() && !selectionTimer.isActive())startPreview(true);
        }
        enum Operation {Create,Duplicate,Rename,Delete};
        void modify(Operation op,QString label={}){
            const auto ids=selectedSystems();
            int id=selected();
            if((op!=Create && ids.isEmpty()) || (op==Rename && id<0))return;
            bool batch=ids.size()>1;
            auto name=id<0?QString():systems->selectedItems().first()->text();
            if(op==Delete){
                auto question=batch?tr("Delete %1 selected systems?").arg(ids.size()):tr("Delete %1?").arg(name);
                if(QMessageBox::question(this,tr("Delete Systems"),question,QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            }else if(label.isEmpty()){
                // Titles, prompts and defaults follow CParticleSystemDefinitionBrowser::OnCommand.
                // A batch suffix defaults to "_copy", not a system name.
                const bool suffix=op==Duplicate && batch;
                label=QInputDialog::getText(this,
                    op==Create?tr("Enter Particle System Name"):suffix?tr("Enter Suffix for New Systems"):
                    op==Duplicate?tr("Enter Duplicate System Name"):tr("Rename Particle System"),
                    suffix?tr("Suffix for %1 copies:").arg(ids.size()):tr("Name:"),QLineEdit::Normal,
                    op==Create?QString():suffix?QString("_copy"):op==Duplicate?name+"_copy":name).trimmed();
                if(label.isEmpty())return;
            }
            // CParticleSystemDefinitionBrowser::OnInputCompleted rejects a
            // taken name for Create and single Duplicate with this box.
            if(working && (op==Create || (op==Duplicate && !batch))){
                const auto &src=*working;
                for(int other:src[0].refs(PetFile::listKey))if(!PetFile::name(src[other]).compare(label,Qt::CaseInsensitive)){
                    QMessageBox::warning(this,tr("Duplicate Particle System Name!"),tr("Particle System \"%1\" already exists!").arg(label));
                    return;
                }
            }
            attempt([&]{
                dmx::Document src(dmx::Bytes(data.begin(),data.end()));SessionFile::DmxWriter out;out.import(src,data);
                QVector<int> added;
                if(op==Delete){PetFile::remove(out,src,QSet<int>(ids.cbegin(),ids.cend()));id=-1;}
                else if(op==Rename){PetFile::verifyName(src,label,id);out.rename(id,label.toUtf8());}
                else if(op==Duplicate && batch){
                    QSet<QString> reserved;
                    for(int source:ids){
                        auto target=PetFile::name(src[source])+label;
                        if(reserved.contains(target.toCaseFolded()))throw std::runtime_error("Duplicate system names in this selection.");
                        reserved.insert(target.toCaseFolded());
                        added<<PetFile::create(out,src,target,source,false);
                    }
                    out.appendRefs(src,0,PetFile::listKey,added);id=added.first();
                }else id=PetFile::create(out,src,label,op==Duplicate?id:-1);
                // Undo names follow the retail CAppUndoScopeGuard labels (Rename is x64).
                const QString undoText=op==Create?tr("Add Particle System"):op==Rename?tr("Rename Particle System"):
                    op==Delete?tr("Delete Particle Systems"):batch?tr("Duplicate Multiple Particle Systems"):tr("Duplicate One Particle System");
                commit(undoText,out.encode("pcf 2"),id,added);
            });
        }
        void copySystem(){
            const auto ids=selectedSystems();if(ids.isEmpty())return;
            attempt([&]{
                dmx::Document src(dmx::Bytes(data.begin(),data.end()));
                SessionFile::DmxWriter out;QMap<int,int> copied;QVector<int> roots;
                for(int id:ids)roots<<ParticleDefs::copyNode(out,src,data,id,copied);
                clipboard=out.encode("dmx 1");clipboardRoots=roots;functionNodes.clear();propertySource=-1;
                status->setText(tr("Copied %1 systems").arg(ids.size()));
            });
        }
        void copyProperties(){
            const int id=selected();
            if(id<0){status->setText(tr("Select one system to copy its properties."));return;}
            // One immutable, implicitly shared snapshot also handles a later
            // Open or New without leaving a reference to the old document.
            clipboard=data;propertySource=id;clipboardRoots.clear();functionNodes.clear();
            status->setText(tr("Copied properties of %1").arg(systems->selectedItems().first()->text()));
        }
        void paste(){
            if(clipboard.isEmpty())return;
            attempt([&]{
                dmx::Document src(dmx::Bytes(data.begin(),data.end())),graph(dmx::Bytes(clipboard.begin(),clipboard.end()));
                SessionFile::DmxWriter out;out.import(src,data);
                QMap<int,int> copied;QVector<int> published;
                if(propertySource>=0){
                    auto targets=selectedSystems();if(targets.isEmpty())return;
                    for(int id:targets)PetFile::overrideProperties(out,src,id,graph[propertySource],clipboard);
                    commit(tr("Paste From Clipboard"),out.encode("pcf 2"),targets.first(),targets);
                    return;
                }
                if(!functionNodes.isEmpty()){pasteFunctions(out,src,graph);return;}
                QVector<int> roots;
                for(int source:clipboardRoots)
                    roots<<ParticleDefs::copyNode(out,graph,clipboard,source,copied,0,&published);
                if(roots.isEmpty())return;
                publishCopies(out,src,graph,copied,published);
                commit(tr("Paste From Clipboard"),out.encode("pcf 2"),roots.first(),roots);
            });
        }
        static QByteArray digest(QString file){return QCryptographicHash::hash(PetFile::readBytes(file),QCryptographicHash::Sha256);}
        bool save(bool as=false,QString target={}){
            if(target.isEmpty() && !as)target=path;
            if(target.isEmpty())target=QFileDialog::getSaveFileName(this,tr("Save Particle File"),legacy.isEmpty()?path:legacy.left(legacy.size()-4)+"_converted.pcf",tr("Particle files (*.pcf)"));
            if(target.isEmpty())return false;
            if(!target.endsWith(".pcf",Qt::CaseInsensitive))target+=".pcf";
            return attempt([&]{
                if(!legacy.isEmpty() && QFileInfo(target)==QFileInfo(legacy))
                    throw std::runtime_error("Choose another name for the upgraded PCF.");
                if(!path.isEmpty() && QFileInfo(target)==QFileInfo(path) && digest(target)!=originalHash)
                    throw std::runtime_error("File changed on disk. Use Save As to keep both versions.");
                QString error;
                if(!PetFile::write(target,data,error))throw std::runtime_error(error.toStdString());
                originalHash=digest(target);path=target;undo.setClean();title();status->setText(tr("Saved %1").arg(QFileInfo(path).fileName()));
                remember(path);
            });
        }
        // CPetTool keeps a CToolsRecentFileList (MAX_RECENT_FILES 20) updated
        // after every read and write; entries open only when chosen.
        QMenu *recentMenu=nullptr;
        void remember(QString file){
            if(file.isEmpty())return;
            file=QDir::cleanPath(QFileInfo(file).absoluteFilePath());
            auto &prefs=editor->settings;
            auto list=prefs.value("ParticleEditor/RecentFiles").toStringList();
            for(int i=list.size()-1;i>=0;--i)if(!list[i].compare(file,Qt::CaseInsensitive))list.removeAt(i);
            list.prepend(file);
            while(list.size()>20)list.removeLast();
            prefs.setValue("ParticleEditor/RecentFiles",list);
        }
        void fillRecent(){
            if(!recentMenu)return;
            recentMenu->clear();
            const auto list=editor->settings.value("ParticleEditor/RecentFiles").toStringList();
            recentMenu->menuAction()->setEnabled(!list.isEmpty());
            if(list.isEmpty())return;
            for(int i=0;i<list.size();++i){
                const QString file=list[i];
                auto action=recentMenu->addAction(QDir::toNativeSeparators(file).replace("&","&&"));
                action->setObjectName(QString("OnRecent%1").arg(i,2,10,QChar('0')));
                // Network paths are not probed while the menu opens.
                const bool remote=file.startsWith("\\\\") || file.startsWith("//");
                action->setEnabled(remote || QFileInfo(file).isFile());
                connect(action,&QAction::triggered,this,[this,file]{
                    // OpenSpecificFile ignores the file that is already open.
                    if(!path.isEmpty() && !QDir::cleanPath(QFileInfo(path).absoluteFilePath()).compare(file,Qt::CaseInsensitive))return;
                    loadFile(file);
                });
            }
            recentMenu->addSeparator();
            auto clear=recentMenu->addAction(tr("C&lear Recent"));clear->setObjectName("clearrecent");
            connect(clear,&QAction::triggered,this,[this]{
                editor->settings.remove("ParticleEditor/RecentFiles");
                // The menu owns the sender; rebuild after the signal returns.
                QTimer::singleShot(0,this,[this]{fillRecent();});
            });
        }
        void describeUndo(){
            // CPetTool::OnDescribeUndo prints the stack, newest first, to the
            // console, which is hidden while this tool is modal.
            QStringList lines;
            for(int i=undo.count()-1;i>=0;--i)
                lines<<(i>=undo.index()?tr("   +%1  (undone)"):tr("   +%1")).arg(undo.text(i));
            QMessageBox box(QMessageBox::Information,tr("Describe Undo History"),
                tr("%1 operations in stack").arg(undo.count()),QMessageBox::Ok,this);
            if(!lines.isEmpty())box.setDetailedText(lines.join('\n'));
            box.exec();
        }
        void wipeUndo(){
            if(!undo.count())return;
            if(QMessageBox::question(this,tr("Clear Undo History"),tr("Clear %1 undo steps? This cannot be undone.").arg(undo.count()),
                QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            // clear() marks the stack clean; keep unsaved edits marked dirty.
            const bool dirty=!undo.isClean();
            undo.clear();
            if(dirty)undo.resetClean();
            title();
        }
        bool confirm(){
            if(undo.isClean())return true;
            stop();
            auto choice=QMessageBox::question(this,tr("Particle Editor Tool"),tr("Save changes to the particle file?"),
                QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel);
            return choice==QMessageBox::Discard || (choice==QMessageBox::Save && save());
        }
        void reject()override{if(confirm())QDialog::reject();}
        void loadFile(QString file={}){
            if(!confirm())return;
            stop();
            attempt([&]{
                bool converted=false;
                auto bytes=file.isEmpty()?PetFile::empty():PetFile::load(file,converted);
                auto hash=file.isEmpty() || converted?QByteArray():QCryptographicHash::hash(bytes,QCryptographicHash::Sha256);
                path=converted?QString():file;legacy=converted?file:QString();originalHash=hash;
                {QSignalBlocker guard(lockPreview);lockPreview->setChecked(false);}
                clearPreview();previewCache.clear();undo.clear();QSignalBlocker block(filter);filter->clear();showData(bytes);
                remember(file);
            });
        }
        void defaults(){
            previewSplit->setSizes({188,470});propertySplit->setSizes({205,295});columns->setSizes({515,615});left->setSizes({350,450});right->setSizes({320,480});
        }
        explicit PetTool(Editor *ed):editor(ed){
            resize(1130,800);undo.setUndoLimit(32);
            auto layout=new QVBoxLayout(this);layout->setContentsMargins(4,4,4,4);
            auto bar=new QMenuBar(this);layout->setMenuBar(bar);
            auto file=bar->addMenu(tr("&File")),editMenu=bar->addMenu(tr("&Edit")),pet=bar->addMenu(tr("&Pet")),view=bar->addMenu(tr("&View"));
            auto tools=bar->addMenu(tr("&Tools"));
            columns=new QSplitter;layout->addWidget(columns,1);
            left=new QSplitter(Qt::Vertical,columns);right=new QSplitter(Qt::Vertical,columns);
            // View items are added afterwards in the retail CPetViewMenuButton
            // order; each keeps the retail menu item name as its objectName.
            QMap<QString,QAction*> paneActions;
            auto panel=[&](QSplitter *split,QString label,const char *id,QString menuText={}){
                auto group=new QGroupBox(label,split);
                auto action=new QAction(menuText.isEmpty()?label:menuText,this);action->setObjectName(id);
                action->setCheckable(true);action->setChecked(true);
                connect(action,&QAction::toggled,group,&QWidget::setVisible);
                paneActions.insert(id,action);
                return new QVBoxLayout(group);
            };
            auto browser=panel(left,tr("Particle System Browser"),"browser");
            browser->addWidget(new QLabel(tr("Particle System Definitions:")));
            filter=new QLineEdit;filter->setPlaceholderText(tr("Filter systems"));filter->setClearButtonEnabled(true);browser->addWidget(filter);
            systems=new QListWidget;systems->setSelectionMode(QAbstractItemView::ExtendedSelection);systems->setAlternatingRowColors(true);systems->setSortingEnabled(true);setupGrid(browser);
            // Retail CBoxSizer: the definition grid with the button column at its right.
            auto body=new QHBoxLayout;browser->addLayout(body,1);body->addWidget(systems,1);
            auto row=new QVBoxLayout;body->addLayout(row);
            auto button=[&](QLayout *line,QString label,auto fn){
                auto b=new QPushButton(label);b->setAutoDefault(false);line->addWidget(b);
                connect(b,&QPushButton::clicked,this,fn);return b;
            };
            // Retail button column: Create, Delete, Duplicate. Rename is x64.
            button(row,tr("Create"),[this]{modify(Create);})->setObjectName("CreateButton");
            deleteButton=button(row,tr("Delete"),[this]{modify(Delete);});deleteButton->setObjectName("DeleteButton");
            duplicateButton=button(row,tr("Duplicate"),[this]{modify(Duplicate);});duplicateButton->setObjectName("CopyButton");
            renameButton=button(row,tr("Rename"),[this]{modify(Rename);});
            row->addStretch();
            auto keyFor=[this](QKeySequence key,QPushButton *button){
                auto shortcut=new QShortcut(key,systems);
                shortcut->setContext(Qt::WidgetShortcut);shortcut->setAutoRepeat(false);
                connect(shortcut,&QShortcut::activated,button,&QPushButton::click);
            };
            keyFor(QKeySequence(Qt::Key_Delete),deleteButton);
            keyFor(QKeySequence(Qt::Key_F2),renameButton);
            keyFor(QKeySequence("Ctrl+D"),duplicateButton);
            auto properties=panel(left,tr("Properties"),"properties");
            props=new QTreeWidget;props->setHeaderHidden(true);setupFunctions();setupPropertyPane(properties);
            editButton=button(properties,tr("Edit Properties..."),[this]{edit();});
            filmPanel(panel(right,tr("Viewport"),"viewport"));
            auto sim=panel(right,tr("Preview"),"particlepreview",tr("Particle System Preview"));
            previewPanel(sim);
            auto controls=new QHBoxLayout;sim->addLayout(controls);
            play=button(controls,tr("Play"),[this]{
                if(clock.isActive()){stop();return;}
                if(time->value()==5000)time->setValue(0);
                if(selected()<0 && preview->effect.bytes.isEmpty())return;
                play->setText(tr("Pause"));clock.start(50);simulate();
            });
            auto restart=[this]{preview->stopAt=-1;QSignalBlocker guard(time);time->setValue(0);simulate();};
            button(controls,tr("Restart"),restart);
            time=new QSlider(Qt::Horizontal);time->setRange(0,5000);time->setValue(500);controls->addWidget(time);
            selectionTimer.setSingleShot(true);selectionTimer.setInterval(140);
            connect(&selectionTimer,&QTimer::timeout,this,[this]{startPreview();});
            connect(&clock,&QTimer::timeout,this,[this]{if(time->value()>=5000 && preview->stopAt>=0){stop();return;}
                time->setValue((time->value()+50)%5050);});
            connect(time,&QSlider::valueChanged,this,[this]{simulate();});
            status=new QLabel;layout->addWidget(status);
            auto test=[this]{
                if(save())attempt([&]{
                    bool converted=false;auto bytes=PetFile::load(path,converted);
                    {QSignalBlocker guard(lockPreview);lockPreview->setChecked(false);}
                    showData(bytes,selected(),selectedSystems());simulate();
                });
            };
            auto saves=new QHBoxLayout;browser->addLayout(saves);
            button(saves,tr("Save"),[this]{save();});button(saves,tr("Save and Test"),test);
            file->addAction(tr("&New"),QKeySequence::New,this,[this]{loadFile();});
            file->addAction(tr("&Open..."),QKeySequence::Open,this,[this]{
                auto name=QFileDialog::getOpenFileName(this,tr("Open Particle File"),path.isEmpty()?"tf/particles":path,tr("Particle files (*.pcf)"));
                if(!name.isEmpty())loadFile(name);
            });
            file->addAction(tr("&Save"),QKeySequence::Save,this,[this]{save();});
            file->addAction(tr("Save &As..."),QKeySequence::SaveAs,this,[this]{save(true);});
            // CToolFileMenuButton: Close, then the Recent cascade. Without a
            // document-less state, Close leaves an empty untitled document.
            file->addAction(tr("&Close"),this,[this]{loadFile();})->setObjectName("close");
            file->addSeparator();
            recentMenu=file->addMenu(tr("&Recent"));
            connect(file,&QMenu::aboutToShow,this,[this]{fillRecent();});
            fillRecent();
            file->addAction(tr("Save and Test"),this,test);
            file->addSeparator();file->addAction(tr("Return to Source Filmmaker"),this,[this]{reject();})->setObjectName("exit");
            auto back=undo.createUndoAction(this),forward=undo.createRedoAction(this);
            back->setShortcut(QKeySequence::Undo);forward->setShortcut(QKeySequence::Redo);
            back->setObjectName("undo");forward->setObjectName("redo");
            editMenu->addAction(back);editMenu->addAction(forward);
            // CToolEditMenuButton: Describe Undo History and Clear Undo History.
            editMenu->addSeparator();
            editMenu->addAction(tr("Describe Undo History"),this,[this]{describeUndo();})->setObjectName("describe");
            editMenu->addAction(tr("Clear Undo History"),this,[this]{wipeUndo();})->setObjectName("wipeundo");
            editMenu->addSeparator();
            editMenu->addAction(tr("Copy Systems"),this,[this]{copySystem();})->setObjectName("copySystem");
            // Let text fields keep their own clipboard actions.
            for(QWidget *pane:{static_cast<QWidget*>(systems),static_cast<QWidget*>(props)}){
                auto copyKey=new QShortcut(QKeySequence::Copy,pane);
                copyKey->setContext(Qt::WidgetShortcut);
                connect(copyKey,&QShortcut::activated,this,[this,pane]{
                    if(pane==systems)copySystem();
                    else if(props->selectedItems().size()==1 && props->currentItem()==props->topLevelItem(0))copyProperties();
                    else copyFunction();
                });
                auto pasteKey=new QShortcut(QKeySequence::Paste,pane);
                pasteKey->setContext(Qt::WidgetShortcut);pasteKey->setAutoRepeat(false);
                connect(pasteKey,&QShortcut::activated,this,[this]{paste();});
            }
            editMenu->addAction(tr("Copy Functions"),this,[this]{copyFunction();})->setObjectName("copyFunctions");
            editMenu->addAction(tr("Paste"),this,[this]{paste();})->setObjectName("paste");
            editMenu->addSeparator();
            editMenu->addAction(tr("Copy System Properties"),this,[this]{copyProperties();});
            pet->addAction(tr("Edit Properties..."),this,[this]{edit();});
            pet->addAction(tr("Restart Preview"),this,restart);
            auto follow=pet->addAction(tr("Play on Selection"));
            follow->setCheckable(true);
            follow->setChecked(editor->settings.value("ParticleEditor/PlayOnSelection",true).toBool());
            connect(follow,&QAction::toggled,this,[this](bool enabled){
                editor->settings.setValue("ParticleEditor/PlayOnSelection",enabled);
                if(enabled)startPreview();else stop();
            });
            for(auto id:{"properties","browser","particlepreview","viewport"})view->addAction(paneActions.value(id));
            view->addSeparator();view->addAction(tr("Default Layout"),this,[this,view]{
                for(auto a:view->actions())if(a->isCheckable())a->setChecked(true);
                defaults();
            })->setObjectName("defaultlayout");
            // CToolSwitchMenuButton lists the loaded tools, checking the
            // topmost one. Loading other tool modules is not offered.
            auto filmmaker=tools->addAction(tr("Source Filmmaker"));filmmaker->setCheckable(true);
            auto self=tools->addAction(tr("Particle Editor"));self->setCheckable(true);self->setChecked(true);
            connect(filmmaker,&QAction::triggered,this,[this,filmmaker]{filmmaker->setChecked(false);reject();});
            connect(self,&QAction::triggered,this,[self]{self->setChecked(true);});
            connect(&undo,&QUndoStack::cleanChanged,this,[this]{title();});
            connect(filter,&QLineEdit::textChanged,this,[this]{showData(data,selected(),selectedSystems());});
            connect(systems,&QListWidget::itemSelectionChanged,this,[this]{inspect();});
            connect(systems,&QListWidget::itemDoubleClicked,this,[this]{edit();});
            connect(props,&QTreeWidget::itemDoubleClicked,this,[this]{edit();});
            defaults();restorePetLayout(view);
            connect(this,&QDialog::finished,this,[this,view]{savePetLayout(view);});
            loadFile();
        }
    };
    PetTool *particleTool=nullptr;
    void openParticleTool(){
        if(particleTool || movie || take || openRequested || inGame || scriptRunning)return;
        pause();viewport->stopDrag();secondary->stopDrag();
        auto tool=particleTool=new PetTool(this);
        tool->setWindowModality(Qt::ApplicationModal);
        tool->setAttribute(Qt::WA_DeleteOnClose);
        QList<QPointer<QWidget>> visible;
        for(auto shell:workspace->floating.keys())if(shell && shell->isVisible())visible.append(shell);
        connect(tool,&QDialog::finished,this,[this,tool]{
            if(particleTool!=tool)return;
            tool->stop();pause();tool->monitor->stopDrag();
            particleTool=nullptr;petCamera=nullptr;
            editorFrame->show();
            // Retail Slot100_a5600 (sfm_controller_r4.cpp:95-105) uses
            // GetSecondaryWindows(false): every secondary window, hidden ones
            // included, is shown and raised, not only those hidden on entry.
            for(auto shell:workspace->floating.keys())if(shell){shell->show();shell->raise();}
            editorFrame->raise();editorFrame->activateWindow();
            ++s.revision;
        });
        petCamera=tool->monitor;
        for(auto shell:visible)if(shell)shell->hide();
        editorFrame->hide();
        // exec() would prevent QtPump returning a new frame to the host.
        tool->show();tool->raise();tool->activateWindow();++s.revision;
    }
