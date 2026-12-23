#include "preset_details.inl"
#include "preset_defaults.inl"
#include "preset_picker.inl"
#include "faceposer_export_controls.inl"
#include "preset_phoneme_group.inl"
    // Let the staged books own moves. Qt's default tree drag can delete the
    // source row after dropEvent has already rebuilt both views.
    class PresetTree final : public QTreeWidget {
        QFrame *marker=new QFrame(viewport());
    public:
        PresetTree(){
            setDragDropMode(DragDrop);setDragEnabled(true);setAcceptDrops(true);
            marker->setAttribute(Qt::WA_TransparentForMouseEvents);
            marker->setStyleSheet("background: palette(highlight);");marker->hide();
        }
        std::function<bool()> writable;
        std::function<bool(QObject*,QString)> accepts;
        std::function<void(QObject*,QString)> moveRow;
        void startDrag(Qt::DropActions) override {
            if(!currentItem() || !writable())return;
            QDrag drag(this);auto mime=new QMimeData;
            mime->setData("application/x-sfm-preset-row",currentItem()->text(0).toUtf8());
            drag.setMimeData(mime);drag.exec(Qt::MoveAction);
        }
        void dragEnterEvent(QDragEnterEvent *e) override {
            if(e->mimeData()->hasFormat("application/x-sfm-preset-row") && accepts(e->source(),{}))
                e->acceptProposedAction();
            else e->ignore();
        }
        void dragMoveEvent(QDragMoveEvent *e) override {
            marker->hide();auto pt=e->position().toPoint();
            auto bar=verticalScrollBar();
            if(pt.y()<12)bar->triggerAction(QAbstractSlider::SliderSingleStepSub);
            else if(pt.y()>viewport()->height()-12)bar->triggerAction(QAbstractSlider::SliderSingleStepAdd);
            auto row=itemAt(pt);
            if(!row || !accepts(e->source(),row->text(0))){e->ignore();return;}
            auto rect=visualItemRect(row);
            if(e->source()==this){
                int y=indexOfTopLevelItem(row)>indexOfTopLevelItem(currentItem())?rect.bottom()-1:rect.top();
                marker->setGeometry(0,y,viewport()->width(),2);
            }else marker->setGeometry(0,rect.top(),4,rect.height());
            marker->show();marker->raise();e->acceptProposedAction();
        }
        void dragLeaveEvent(QDragLeaveEvent *e) override {marker->hide();e->accept();}
        void dropEvent(QDropEvent *e) override {
            marker->hide();auto row=itemAt(e->position().toPoint());
            if(!row || !accepts(e->source(),row->text(0))){e->ignore();return;}
            e->acceptProposedAction();moveRow(e->source(),row->text(0));
        }
    };
    void managePresets(){
        using namespace UserPresets;
        pause();Floating::finish(history);
        QDialog dialog(this);dialog.setWindowTitle(tr("Manage Presets"));dialog.resize(900,550);
        auto layout=new QVBoxLayout(&dialog);
        auto scope=new QComboBox;scope->addItem(tr("All editable characters in this shot"),-1);
        QMap<int,Groups> books,external;
        QSet<int> dirty;
        QList<int> characters;
        for(auto actor:shotPresets.owners.keys()){
            bool scene=shotPresets.sceneNames.contains(actor);
            auto uid=shotPresets.ownerId(actor);
            if(!scene && (!models.contains(actor) || (!UserPresets::models.contains(uid) && !addedModels.contains(uid))))continue;
            scope->addItem(scene?shotPresets.sceneNames.value(actor):models[actor]->text(0),actor);
            if(!scene)characters<<actor;
            if(shotPresets.writable(actor))books[actor]=UserPresets::current(uid);
            // Hidden session groups have no slider tab. Keep their names
            // reserved and their flags visible independently of playback.
            external[actor]=UserPresets::protectedGroups.value(uid);
            const auto &lib=shotPresets.owners[actor];
            for(const auto &item:lib.mounted){
                if(UserPresets::find(books.value(actor),item.name)>=0 || UserPresets::find(external[actor],item.name)>=0)continue;
                const auto &resolved=item.visible?lib.groups:lib.hiddenGroups;
                int i=UserPresets::find(resolved,item.name);
                Group g=i>=0?lib.copyGroup(resolved[i]):Group{};
                g.name=item.name;g.readOnly=true;g.shared=true;g.visible=item.visible;
                // Keep headings even for poses without a compatible channel.
                for(const auto &label:item.names)if(UserPresets::find(g.poses,label)<0)g.poses.append(Pose{label});
                external[actor].append(g);
            }
            for(const auto &g:lib.groups)if(g.name.compare("Procedural",Qt::CaseInsensitive) &&
                    UserPresets::find(books.value(actor),g.name)<0 && UserPresets::find(external[actor],g.name)<0)
                external[actor]<<lib.copyGroup(g);
        }
        if(scope->count()==1){warnPreset(tr("This shot has no preset groups."));return;}
        if(characters.isEmpty())scope->removeItem(0);
        if(shotPresets.sceneIds.contains(faceModel))scope->setCurrentIndex(scope->findData(faceModel));
        layout->addWidget(scope);
        auto split=new QSplitter;layout->addWidget(split,1);
        auto pane=[&](QStringList headers,PresetTree *&tree){
            auto panel=new QWidget;split->addWidget(panel);
            auto column=new QVBoxLayout(panel);column->setContentsMargins(0,0,0,0);
            tree=new PresetTree;tree->setRootIsDecorated(false);tree->setAlternatingRowColors(true);
            tree->setHeaderLabels(headers);tree->setSelectionMode(QAbstractItemView::SingleSelection);
            tree->header()->setStretchLastSection(false);tree->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
            tree->header()->setSectionResizeMode(0,QHeaderView::Stretch);
            tree->setContextMenuPolicy(Qt::ActionsContextMenu);column->addWidget(tree);
            auto tools=new QToolBar;column->addWidget(tools);return tools;
        };
        PresetTree *groups,*poses;
        auto left=pane({tr("Preset Group Name"),tr("Visible"),tr("Shared"),tr("Read Only")},groups);
        auto right=pane({tr("Preset Name"),tr("Type"),tr("Sets")},poses);
        split->setSizes({500,400});
        auto action=[&](QTreeWidget *tree,QToolBar *tools,QString text){
            auto a=new QAction(text,tree);tree->addAction(a);if(tools)tools->addAction(a);return a;
        };
        // Menu text follows the #DmePresetGroupEditor_* strings in
        // vgui_english.txt. Toolbar buttons keep the shorter icon text.
        auto add=action(groups,left,tr("Add Preset Group...")),phoneme=action(groups,left,tr("Add Phoneme Preset Group"));
        auto renameGroup=action(groups,left,tr("Rename Preset Group...")),removeGroup=action(groups,left,tr("Remove Preset Group"));
        auto visible=action(groups,nullptr,tr("Toggle Group Visibility")),shared=action(groups,nullptr,tr("Toggle Group Sharing"));
        auto up=action(groups,left,tr("Move Up")),down=action(groups,left,tr("Move Down"));
        auto defaults=action(groups,nullptr,tr("Remove Default Controls"));
        auto importGroup=action(groups,nullptr,tr("Import Presets...")),exportBook=action(groups,nullptr,tr("Export Presets..."));
        auto txt=action(groups,nullptr,tr("Export Presets to .TXT..."));
        auto vfe=action(groups,nullptr,tr("Export Presets to .VFE..."));
        auto renamePose=action(poses,right,tr("Rename Preset...")),removePose=action(poses,right,tr("Remove Preset"));
        auto poseUp=action(poses,right,tr("Move Up")),poseDown=action(poses,right,tr("Move Down"));
        add->setIconText(tr("Add Group"));phoneme->setIconText(tr("Add Phoneme Group"));
        for(auto a:{renameGroup,renamePose})a->setIconText(tr("Rename"));
        for(auto a:{removeGroup,removePose})a->setIconText(tr("Remove"));
        // Retail KeyValues command names.
        for(auto [a,id]:std::initializer_list<std::pair<QAction*,const char*>>{
                {add,"AddGroup"},{phoneme,"AddPhonemeGroup"},{renameGroup,"RenameGroup"},{removeGroup,"RemoveGroup"},
                {visible,"ToggleGroupVisibility"},{shared,"ToggleGroupSharing"},{up,"MoveGroupUp"},{down,"MoveGroupDown"},
                {defaults,"RemoveDefaultControls"},{importGroup,"ImportPresetGroups"},{exportBook,"ExportPresetGroups"},
                {txt,"ExportPresetGroupsToTXT"},{vfe,"ExportPresetGroupsToVFE"},{renamePose,"RenamePreset"},
                {removePose,"RemovePreset"},{poseUp,"MovePresetUp"},{poseDown,"MovePresetDown"}})
            a->setObjectName(id);
        for(auto a:{renameGroup,renamePose}){
            a->setShortcutContext(Qt::WidgetShortcut);
            a->setShortcut(QKeySequence(Qt::Key_F2));
        }
        for(auto a:{removeGroup,removePose,up,down,poseUp,poseDown})a->setShortcutContext(Qt::WidgetShortcut);
        for(auto a:{removeGroup,removePose})a->setShortcuts({QKeySequence(Qt::Key_Delete),QKeySequence(Qt::Key_Backspace)});
        for(auto a:{up,poseUp})a->setShortcut(QKeySequence(Qt::SHIFT|Qt::Key_Up));
        for(auto a:{down,poseDown})a->setShortcut(QKeySequence(Qt::SHIFT|Qt::Key_Down));
        auto importPoses=action(poses,nullptr,tr("Import Presets...")),exportPose=action(poses,nullptr,tr("Export Presets..."));
        auto assign=action(poses,nullptr,tr("Assign Current Facial Pose"));
        auto details=action(poses,right,tr("Details..."));
        auto copyLocal=action(groups,nullptr,tr("Make Editable Copy..."));
        auto copyGroupTo=action(groups,nullptr,tr("Copy Presets to Animation Sets..."));
        auto copyPoseTo=action(poses,nullptr,tr("Copy to Animation Sets..."));
        copyGroupTo->setObjectName("CopyPresetGroupToSets");copyPoseTo->setObjectName("CopyPresetToSets");
        importPoses->setObjectName("ImportPresets");exportPose->setObjectName("ExportPresets");
        // Separators follow OnOpenContextMenu and OnOpenPresetContextMenu.
        // x64 additions follow a final separator.
        for(auto [tree,before]:std::initializer_list<std::pair<QWidget*,QAction*>>{
                {groups,visible},{groups,up},{groups,defaults},{groups,importGroup},{groups,copyLocal},
                {poses,poseUp},{poses,importPoses},{poses,assign}}){
            auto line=new QAction(tree);line->setSeparator(true);tree->insertAction(before,line);
        }
        auto help=new QLabel(tr("Right-click for import, export and cleanup. Double-click a group name or Visible to toggle visibility, or Shared to toggle sharing. Details compares sets. Choose one character to copy presets to other animation sets or export."));
        help->setWordWrap(true);layout->addWidget(help);
        auto editTools=new QToolBar;
        auto undo=editTools->addAction(tr("Undo")),redo=editTools->addAction(tr("Redo"));
        undo->setShortcut(QKeySequence::Undo);redo->setShortcuts(QKeySequence::Redo);
        for(auto a:{undo,redo}){a->setShortcutContext(Qt::WidgetWithChildrenShortcut);dialog.addAction(a);}
        layout->addWidget(editTools);
        struct StagedState {QMap<int,Groups> books;QSet<int> dirty;};
        QList<StagedState> undoStates,redoStates;
        auto snapshot=[&](){return StagedState{books,dirty};};
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Apply|QDialogButtonBox::Cancel);layout->addWidget(buttons);
        auto apply=buttons->button(QDialogButtonBox::Apply);apply->setEnabled(false);
        connect(apply,&QPushButton::clicked,&dialog,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        auto actors=[&](){int id=scope->currentData().toInt();return id==-1?characters:QList<int>{id};};
        auto selected=[](QTreeWidget *tree){auto row=tree->currentItem();return row?row->text(0):QString();};
        auto lookup=[&](int id,QString name)->const Group*{
            for(auto source:{&books,&external}){
                auto it=source->constFind(id);if(it==source->cend())continue;
                int i=UserPresets::find(it.value(),name);if(i>=0)return &it.value().at(i);
            }
            return nullptr;
        };
        auto editable=[&](QString name){
            if(name.isEmpty())return false;
            for(int id:actors())if(UserPresets::find(external.value(id),name)>=0)return false;
            return true;
        };
        auto mountedGroup=[](const Group &g){return g.id.isEmpty() && g.readOnly;};
        auto sync=[&]{
            auto name=selected(groups),pose=selected(poses);
            bool edit=editable(name),single=actors().size()==1;
            for(auto a:{renameGroup,removeGroup,visible,shared,up,down,defaults,importPoses})a->setEnabled(edit);
            for(auto a:{renamePose,removePose,poseUp,poseDown})a->setEnabled(edit && !pose.isEmpty());
            auto source=single?lookup(actors().first(),name):nullptr;
            bool limited=source && UserPresets::metadataOnly.contains(source->id);
            int local=limited && source->visible?shotPresets.owners[actors().first()].groupIndex(name):-1;
            bool available=source && (!limited || local>=0);
            if(available && mountedGroup(*source))
                available=std::any_of(source->poses.cbegin(),source->poses.cend(),[](const Pose &p){return !p.empty();});
            bool scene=shotPresets.sceneNames.contains(scope->currentData().toInt());
            bool writable=!scene || books.contains(scope->currentData().toInt());
            for(auto a:{add,importGroup})a->setEnabled(writable);
            phoneme->setEnabled(!scene);
            details->setEnabled(!pose.isEmpty());
            bool transfer=available && !limited && !scene && single && characters.size()>1;
            copyGroupTo->setEnabled(transfer && poses->topLevelItemCount());
            int copyIndex=transfer?UserPresets::find(source->poses,pose):-1;
            copyPoseTo->setEnabled(copyIndex>=0 && !source->poses[copyIndex].empty());
            copyLocal->setEnabled(writable && available && !limited && !edit);
            exportBook->setEnabled(available && poses->topLevelItemCount());
            txt->setEnabled(!scene && exportBook->isEnabled());vfe->setEnabled(!scene && exportBook->isEnabled());
            exportPose->setEnabled(available && !pose.isEmpty());
            assign->setEnabled(!scene && edit && !pose.isEmpty() && poses->currentItem()->text(1)==tr("Unassigned"));
            apply->setEnabled(!dirty.isEmpty());
            undo->setEnabled(!undoStates.isEmpty());redo->setEnabled(!redoStates.isEmpty());
        };
        auto fillPoses=[&](QString focus){
            QSignalBlocker guard(poses);poses->clear();
            QMap<QString,QTreeWidgetItem*> rows;
            for(int id:actors())if(auto g=lookup(id,selected(groups)))for(const auto &p:g->poses){
                auto type=mountedGroup(*g) && p.empty()?tr("Unresolved"):UserPresets::metadataOnly.contains(g->id)?tr("Unknown"):p.empty()?tr("Unassigned"):p.animated() && p.anchored()?tr("Animated anchored"):p.animated()?tr("Animated"):p.anchored()?tr("Anchored"):tr("Static");
                auto &row=rows[p.name.toLower()];
                if(!row)row=new QTreeWidgetItem(poses,{p.name,type,"0"});
                if(row->text(1)!=type)row->setText(1,tr("Mixed"));
                row->setText(2,QString::number(row->text(2).toInt()+1));
            }
            poses->setCurrentItem(rows.value(focus.toLower(),poses->topLevelItem(0)));sync();
        };
        auto refresh=[&](QString group,QString pose){
            QSignalBlocker guard(groups);groups->clear();QMap<QString,QTreeWidgetItem*> rows;
            for(int id:actors())for(auto source:{&books,&external})for(const auto &g:source->value(id)){
                QStringList cells{g.name,g.visible?tr("Yes"):tr("No"),source==&external && g.id.isEmpty() && !g.readOnly?QString(QChar(0x2014)):g.shared?tr("Yes"):tr("No"),source==&external?(g.id.isEmpty() || g.readOnly?tr("Yes"):tr("Protected")):tr("No")};
                auto &row=rows[g.name.toLower()];
                if(!row)row=new QTreeWidgetItem(groups,cells);
                else for(int col=1;col<4;++col)if(row->text(col)!=cells[col])row->setText(col,tr("Mixed"));
            }
            for(auto row:rows)if(row->text(3)!=tr("No")){
                auto hint=row->text(3)==tr("Protected")?
                    tr("Shared references or unsupported data prevent editing this group safely."):
                    tr("Read-only group. Choose a single character to inspect mixed groups.");
                for(int id:actors())if(auto g=lookup(id,row->text(0));g && UserPresets::metadataOnly.contains(g->id)){
                    hint=tr("Some preset data cannot be decoded. Only resolved controls can be exported.");break;
                }
                QStringList files;
                for(int id:actors())if(auto g=lookup(id,row->text(0));g && mountedGroup(*g)){
                    const auto &catalog=shotPresets.owners[id].mounted;
                    int i=UserPresets::find(catalog,g->name);
                    if(i>=0)files.append(catalog[i].files);
                }
                files.removeDuplicates();
                if(!files.isEmpty())hint+=tr("\nMounted files\n")+files.join('\n');
                for(int col=0;col<4;++col){
                    row->setForeground(col,QColor(240,107,100));row->setToolTip(col,hint);
                }
            }
            groups->setCurrentItem(rows.value(group.toLower(),groups->topLevelItem(0)));fillPoses(pose);
        };
        auto remember=[&](const StagedState &before){undoStates.append(before);redoStates.clear();};
        auto restore=[&](QList<StagedState> &from,QList<StagedState> &to){
            if(from.isEmpty())return;
            auto group=selected(groups),pose=selected(poses);
            to.append(snapshot());auto state=from.takeLast();
            books=state.books;dirty=state.dirty;refresh(group,pose);
            help->setText(tr("Pending edits on %1 animation set(s). Apply to commit together.").arg(dirty.size()));
        };
        connect(undo,&QAction::triggered,&dialog,[&]{restore(undoStates,redoStates);});
        connect(redo,&QAction::triggered,&dialog,[&]{restore(redoStates,undoStates);});
        groups->writable=[&]{return editable(selected(groups));};
        poses->writable=[&]{return groups->writable() && !selected(poses).isEmpty();};
        poses->accepts=[&](QObject *src,QString target){
            return src==poses && poses->writable() && target!=selected(poses);
        };
        groups->accepts=[&](QObject *src,QString target){
            return (src==groups || src==poses) && groups->writable() &&
                (target.isEmpty() || (editable(target) && target!=selected(groups)));
        };
        groups->setToolTip(tr("Drag groups to reorder. Drop a preset here to move it into a group."));
        poses->setToolTip(tr("Drag a preset to reorder it or move it to a writable group."));
        for(auto tree:{groups,poses})tree->moveRow=[&,tree](QObject *src,QString target){
            QString name=selected(groups),pose=selected(poses);
            bool transfer=src==poses && tree==groups;
            auto before=snapshot();
            QSet<int> changed;int conflicts=0;
            for(int id:actors()){
                auto &book=books[id];int i=UserPresets::find(book,name);
                if(i<0)continue;
                auto reorder=[&](auto &list,int from){
                    // Retail computes the destination index before removing the source.
                    int to=UserPresets::find(list,target);
                    if(to<0)to=int(list.size())-1;
                    if(from!=to){list.move(from,to);changed<<id;}
                };
                if(src==groups){reorder(book,i);continue;}
                int j=UserPresets::find(book[i].poses,pose);
                if(j<0)continue;
                if(!transfer){reorder(book[i].poses,j);continue;}
                int dest=UserPresets::find(book,target);
                if(dest<0){dest=int(book.size());Group g;g.name=target;book.append(g);}
                if(UserPresets::find(book[dest].poses,pose)>=0){++conflicts;continue;}
                auto moved=book[i].poses.takeAt(j);
                book[dest].poses.append(moved);changed<<id;
            }
            dirty.unite(changed);
            if(!changed.isEmpty()){remember(before);refresh(transfer?target:name,pose);}
            help->setText(tr("Moved on %1 character(s). Skipped %2 name conflicts. Apply to commit pending changes.")
                          .arg(changed.size()).arg(conflicts));
        };
        auto run=[&](QAction *a){
            QString name=selected(groups),pose=selected(poses),input;
            bool create=a==add || a==phoneme;
            bool groupOp=groups->actions().contains(a);
            if(a==details){
                QList<PresetDetailSource> sources;
                for(int id:actors()){
                    auto g=lookup(id,name);
                    int i=g?UserPresets::find(g->poses,pose):-1;
                    PresetDetailSource entry{id,models.value(id)?models.value(id)->text(0):shotPresets.sceneNames.value(id)};
                    if(!g)entry.reason=tr("Group absent");
                    else if(i<0)entry.reason=tr("Preset absent");
                    else if(UserPresets::metadataOnly.contains(g->id))entry.reason=tr("Unsupported data");
                    else if(g->poses[i].empty())entry.reason=mountedGroup(*g)?tr("Unresolved"):tr("Unassigned");
                    else entry.pose=g->poses[i];
                    sources.append(entry);
                }
                if(!sources.isEmpty())showPresetDetails(&dialog,sources,name,pose);
                return;
            }
            if(a==copyGroupTo || a==copyPoseTo){
                if(actors().size()!=1)return;
                int id=actors().first();auto source=lookup(id,name);
                if(!source || UserPresets::metadataOnly.contains(source->id))return;
                Group copy=*source;copy.id.clear();
                copy.poses.removeIf([](const Pose &p){return p.empty();});
                if(copy.poses.isEmpty()){warnPreset(tr("There are no resolved poses in this group."));return;}
                auto destinations=characters;destinations.removeAll(id);
                QString destination=name;
                auto before=snapshot();
                if(!stagePresetImport(&dialog,{},destinations,books,dirty,destination,false,&copy,
                    scope->currentText(),a==copyPoseTo?pose:QString()))return;
                remember(before);refresh(name,pose);
                help->setText(tr("Copies staged in %1. Choose a destination set to review, then Apply to commit.").arg(destination));
                return;
            }
            if(a==copyLocal){
                if(actors().size()!=1)return;
                int id=actors().first();auto g=lookup(id,name);
                if(!g || UserPresets::metadataOnly.contains(g->id))return;
                if(!books.contains(id))return;
                Group copy=*g;
                if(mountedGroup(copy))copy.poses.removeIf([](const Pose &p){return p.empty();});
                if(copy.poses.isEmpty()){warnPreset(tr("No compatible presets to copy."));return;}
                auto title=QInputDialog::getText(&dialog,tr("Make Editable Copy"),
                    mountedGroup(copy)?tr("Copy %1 resolved presets. Unavailable controls will be omitted. New group name").arg(copy.poses.size()):tr("New group name"),
                    QLineEdit::Normal,tr("%1 Copy").arg(name)).trimmed();
                if(title.isEmpty())return;
                if(!UserPresets::validName(title) || !title.compare("Procedural",Qt::CaseInsensitive) || lookup(id,title)){
                    warnPreset(tr("Choose a unique group name."));return;
                }
                copy.name=title;copy.id.clear();copy.shared=copy.readOnly=false;copy.visible=true;
                for(auto &p:copy.poses)p.id.clear();
                auto before=snapshot();
                books[id].append(copy);dirty<<id;remember(before);refresh(title,pose);
                help->setText(tr("Editable copy ready. Apply to save it in the session."));return;
            }
            if(a==exportBook || a==exportPose || a==txt || a==vfe){
                if(actors().size()!=1)return;
                int id=actors().first();
                auto g=lookup(id,name);if(!g)return;
                auto &lib=shotPresets.owners[id];
                Group copy=*g;
                if(mountedGroup(*g)){
                    copy.poses.removeIf([](const Pose &p){return p.empty();});
                    if(copy.poses.isEmpty())return;
                    if(QMessageBox::question(&dialog,tr("Export Model Presets"),
                        tr("Export the controls resolved for this model? Unresolved poses and controls will be omitted."),
                        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
                }
                if(UserPresets::metadataOnly.contains(g->id)){
                    int local=lib.groupIndex(name);
                    if(!g->visible || local<0)return;
                    copy=lib.copyGroup(lib.groups[local]);
                    if(copy.poses.isEmpty()){warnPreset(tr("No resolved poses to export."));return;}
                    if(QMessageBox::question(&dialog,tr("Export Presets"),
                        tr("This group contains unsupported data. Export only the poses and controls resolved for this character?"),
                        QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
                }
                if(a==txt || a==vfe){exportExpressions(&dialog,copy,lib,a==vfe);return;}
                if(a==exportPose){
                    QStringList names;QSet<QString> picked;
                    for(const auto &p:copy.poses)names<<p.name;
                    if(!pickPresetNames(&dialog,tr("Export Presets"),names,{pose.toLower()},picked))return;
                    copy.poses.removeIf([&](const Pose &p){return !picked.contains(p.name.toLower());});
                }
                exportGroup(copy);return;
            }
            if(!create && a!=importGroup && !editable(name))return;
            QByteArray data;
            if(a==importGroup || a==importPoses){
                auto path=editorFilePicker(&dialog,settings,tr("Import Preset File"),QFileInfo(s.file).absolutePath(),false,"PresetGroup",tr("Preset File (*.pre)"),"pre");
                if(path.isEmpty())return;
                QFile file(path);
                if(!file.open(QIODevice::ReadOnly) || file.size()>16*1024*1024 || (data=file.readAll()).size()!=file.size()){
                    warnPreset(tr("Choose a readable KeyValues2 or binary 5 preset file up to 16 MiB."));return;
                }
                auto before=snapshot();
                if(stagePresetImport(&dialog,data,actors(),books,dirty,name,a==importGroup)){
                    remember(before);refresh(name,pose);
                    help->setText(tr("Import staged. Apply to save the changes or Cancel to discard them."));
                }
                return;
            }
            if(create || a==renameGroup || a==renamePose){
                // OnAddGroup, OnAddPhonemeGroup, OnRenameGroup and OnRenamePreset
                // titles and prompts. Renames start from the current name (x64).
                auto initial=create?(a==phoneme?QString("phoneme"):QString()):groupOp?name:pose;
                auto title=a==add?tr("Add Preset Group"):a==phoneme?tr("Add Phoneme Preset Group"):
                    a==renameGroup?tr("Rename Preset Group"):tr("Rename Preset");
                auto prompt=create?tr("Enter name of new preset group"):groupOp?tr("Enter new name of preset group"):
                    tr("Enter new name of preset");
                input=QInputDialog::getText(&dialog,title,prompt,QLineEdit::Normal,initial).trimmed();
                if(input.isEmpty() || (!create && input==initial))return;
                if(!UserPresets::validName(input)){warnPreset(tr("Choose a valid name."));return;}
                // HasDuplicateGroupName also finds the procedural group.
                bool duplicate=groupOp && !input.compare("Procedural",Qt::CaseInsensitive);
                for(int id:actors())if(groupOp && lookup(id,input) && (create || input.compare(name,Qt::CaseInsensitive)))duplicate=true;
                if(duplicate){
                    QMessageBox::warning(&dialog,tr("Duplicate Preset Group Name Specified!"),
                        tr("Preset group names must be unique. Please enter a different group name."));
                    return;
                }
            }
            if(a==removeGroup && !name.compare("Procedural",Qt::CaseInsensitive)){
                QMessageBox::warning(&dialog,tr("Cannot Remove Preset Group!"),tr("The procedural preset group cannot be removed."));
                return;
            }
            if((a==removeGroup || a==removePose) && QMessageBox::question(&dialog,tr("Manage Presets"),
               tr("Remove %1 from the chosen character(s)?").arg(groupOp?name:pose),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
            auto next=books;QSet<int> changed;int removed=0;
            for(int id:actors()){
                auto &book=next[id];auto &lib=shotPresets.owners[id];
                int i=UserPresets::find(book,name);
                if(create){
                    Group g;
                    g.name=input;
                    if(a==phoneme){auto error=makePhonemeGroup(g,lib);if(!error.isEmpty()){warnPreset(error);return;}}
                    book.append(g);changed<<id;continue;
                }
                if(i<0)continue;
                auto &g=book[i];int j=UserPresets::find(g.poses,pose);
                if(a==renameGroup)g.name=input;
                else if(a==removeGroup)book.removeAt(i);
                else if(a==visible)g.visible=!g.visible;
                else if(a==shared)g.shared=!g.shared;
                else if(a==defaults){int count=removePresetDefaults(g,lib);if(!count)continue;removed+=count;}
                else if(a==up || a==down){int dest=i+(a==up?-1:1);if(dest<0 || dest>=book.size())continue;book.move(i,dest);}
                else if(j<0)continue;
                else if(a==removePose)g.poses.removeAt(j);
                else if(a==renamePose){
                    int other=UserPresets::find(g.poses,input);
                    g.poses[j].name=input;
                    if(other>=0 && other!=j){
                        QMessageBox::warning(&dialog,tr("Duplicate Preset Name Specified!"),
                            tr("Preset names must be unique. Please enter a different preset name."));
                        return;
                    }
                    if(!UserPresets::validPose(g.poses[j])){warnPreset(tr("Empty phoneme slots require the p_ prefix."));return;}
                }else if(a==assign && g.poses[j].empty()){
                    auto weights=lib.capture(g.poses[j].name).weights;if(weights.isEmpty())continue;
                    g.poses[j].weights=weights;
                }else if(a==poseUp || a==poseDown){
                    int dest=j+(a==poseUp?-1:1);if(dest<0 || dest>=g.poses.size())continue;g.poses.move(j,dest);
                }else continue;
                changed<<id;
            }
            if(changed.isEmpty()){help->setText(tr("No matching changes for the chosen characters."));return;}
            remember(snapshot());books=next;dirty.unite(changed);
            if(create || a==renameGroup)name=input;
            if(a==renamePose)pose=input;
            refresh(name,pose);
            help->setText(a==defaults?tr("Removed %1 default controls.").arg(removed):tr("Pending edits on %1 animation set(s). Apply to commit together.").arg(dirty.size()));
        };
        for(auto tree:{groups,poses})for(auto a:tree->actions())connect(a,&QAction::triggered,&dialog,[&,a]{run(a);});
        connect(groups,&QTreeWidget::itemDoubleClicked,&dialog,[&](QTreeWidgetItem*,int col){
            if(col==0 || col==1)visible->trigger();else if(col==2)shared->trigger();
        });
        connect(poses,&QTreeWidget::itemDoubleClicked,&dialog,[&]{if(renamePose->isEnabled())renamePose->trigger();else details->trigger();});
        connect(groups,&QTreeWidget::currentItemChanged,&dialog,[&]{fillPoses({});});
        connect(poses,&QTreeWidget::currentItemChanged,&dialog,sync);
        connect(scope,&QComboBox::currentIndexChanged,&dialog,[&]{refresh(selected(groups),selected(poses));});
        refresh(groupName(),{});
        if(dialog.exec()!=QDialog::Accepted || dirty.isEmpty())return;
        preferredGroup=selected(groups);
        history.beginMacro(tr("Manage Presets"));
        for(int actor:dirty)history.push(new UserPresets::Change(shotPresets.ownerId(actor),books.value(actor),tr("Manage Presets")));
        history.endMacro();selectControl();
    }
