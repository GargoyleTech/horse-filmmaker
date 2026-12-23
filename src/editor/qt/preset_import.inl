    // The retail group panel imports the complete group or replaces picked
    // presets by name. Resolve per set first, then edit only the staged books.
    bool stagePresetImport(QWidget *parent,const QByteArray &data,const QList<int> &actors,
                           QMap<int,UserPresets::Groups> &books,QSet<int> &dirty,
                           QString &destination,bool whole,const UserPresets::Group *copyFrom=nullptr,
                           QString sourceLabel={},QString initialPose={}){
        // Direct copies keep the typed payload, including dormant controls,
        // original stereo balance and full precision moving references.
        const bool copying=copyFrom!=nullptr;
        using namespace UserPresets;
        struct Entry {
            int owner;
            Group incoming;
            QString label,uid;
        };
        QList<Entry> entries;
        QString firstName;
        for(int id:actors){
            if(!books.contains(id) || !shotPresets.owners.contains(id))continue;
            auto imported=copying?*copyFrom:shotPresets.owners.value(id).importGroup(data);
            QSet<QString> seen;
            for(auto &p:imported.poses){
                auto key=p.name.toLower();
                if(seen.contains(key) || !validPose(p)){
                    warnPreset(tr("The file contains invalid or duplicate preset names."));return false;
                }
                seen.insert(key);p.id.clear();
            }
            if(firstName.isEmpty() && !imported.poses.isEmpty())firstName=imported.name;
            auto label=models.value(id)?models.value(id)->text(0):shotPresets.sceneNames.value(id);
            entries.append(Entry{id,imported,label,shotPresets.ownerId(id)});
        }
        if(firstName.isEmpty()){warnPreset(tr("No compatible presets for the selected sets."));return false;}
        QDialog dialog(parent);dialog.setObjectName(copying?"PresetCopyPreview":"PresetImportPreview");
        dialog.setWindowTitle(copying?tr("Copy Presets to Animation Sets"):whole?tr("Import Preset Group"):tr("Import Presets"));
        QVBoxLayout layout(&dialog);
        QFormLayout fields;
        QLineEdit group(whole?firstName:destination);group.setMaxLength(256);
        group.setObjectName("destinationGroup");group.setReadOnly(!whole && !copying);
        fields.addRow(tr("Destination group"),&group);layout.addLayout(&fields);
        QLabel hint(whole?tr("Replacing a group removes its previous presets, including those absent from this file. Enter another name to keep both groups."):
                          tr("Replacing a preset replaces all its values. Other presets in this group stay unchanged."));
        if(copying)hint.setText(tr("From %1 / %2. Choose destinations below. A new group is created where needed. Existing presets stay unchanged unless you select Replace.").arg(sourceLabel,firstName));
        hint.setWordWrap(true);layout.addWidget(&hint);
        QLineEdit filter;filter.setClearButtonEnabled(true);filter.setPlaceholderText(tr("Filter by preset or animation set"));
        auto filterPalette=filter.palette();
        filterPalette.setColor(QPalette::PlaceholderText,QColor(163,166,172));
        filter.setPalette(filterPalette);
        layout.addWidget(&filter);
        QTreeWidget tree;tree.setObjectName("presetImportRows");
        tree.setRootIsDecorated(false);tree.setAlternatingRowColors(true);
        tree.setHeaderLabels({whole?tr("Animation set"):tr("Preset"),whole?tr("Will remove"):tr("Animation set"),tr("Incoming"),tr("Current"),tr("Action")});
        if(copying){
            tree.setColumnCount(6);
            tree.headerItem()->setText(5,tr("Matched"));
            tree.headerItem()->setToolTip(5,tr("Matched channels out of the stored channels. Hover over a row for missing names."));
            tree.header()->setSectionResizeMode(5,QHeaderView::ResizeToContents);
        }
        tree.header()->setStretchLastSection(false);
        for(int col=0;col<5;++col)tree.header()->setSectionResizeMode(col,col<2?QHeaderView::Stretch:QHeaderView::ResizeToContents);
        layout.addWidget(&tree,1);
        QHBoxLayout controls;
        QPushButton all(tr("Select All")),none(tr("Select None"));
        for(auto b:{&all,&none}){b->setAutoDefault(false);controls.addWidget(b);}
        controls.addStretch();QLabel total;controls.addWidget(&total);layout.addLayout(&controls);
        QLabel caution(tr("Only compatible controls are imported. Replacements start unchecked."));
        if(copying)caution.setText(tr("Partial matches retain all stored values. Missing controls stay inactive. Anchored transforms must match in pairs. Apply in Manage Presets to commit."));
        caution.setWordWrap(true);layout.addWidget(&caution);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        auto ok=buttons.button(QDialogButtonBox::Ok);ok->setText(copying?tr("Copy"):tr("Import"));
        layout.addWidget(&buttons);
        struct Choice {QTreeWidgetItem *row;int entry,index;bool replace;};
        QList<Choice> choices;
        auto kind=[&](const Pose &p){return p.animated() && p.anchored()?tr("Animated anchored"):p.animated()?tr("Animated"):p.anchored()?tr("Anchored"):p.empty()?tr("Unassigned"):tr("Static");};
        auto update=[&]{
            int n=0,replace=0,hidden=0;
            for(auto c:choices)if(c.row->checkState(0)==Qt::Checked){
                ++n;if(c.replace)++replace;if(c.row->isHidden())++hidden;
            }
            total.setText(tr("Selected %1    Replacing %2    Hidden %3").arg(n).arg(replace).arg(hidden));
            ok->setEnabled(n>0);
        };
        auto search=[&]{
            auto text=filter.text().trimmed();
            for(int i=0;i<tree.topLevelItemCount();++i){
                auto r=tree.topLevelItem(i);
                r->setHidden(!(r->text(0)+" "+r->text(1)).contains(text,Qt::CaseInsensitive));
            }
            update();
        };
        // Editing a group name must not silently select other destinations.
        QMap<QPair<int,int>,bool> picked;
        auto refresh=[&]{
            if(copying)for(const auto &c:choices)
                if(!c.replace)picked[{c.entry,c.index}]=c.row->checkState(0)==Qt::Checked;
            QSignalBlocker block(&tree);tree.clear();choices.clear();
            auto name=group.text().trimmed();
            for(int k=0;k<entries.size();++k){
                const auto &entry=entries.at(k);
                const auto &lib=shotPresets.owners.constFind(entry.owner).value();
                const auto &book=books.constFind(entry.owner).value();
                int i=UserPresets::find(book,name);
                QString problem;
                if(!validName(name) || !name.compare("Procedural",Qt::CaseInsensitive))problem=tr("Invalid group name");
                else if(UserPresets::find(protectedGroups.value(entry.uid),name)>=0 ||
                        (i>=0 && book[i].readOnly) || (i<0 && (lib.hasMounted(name) || lib.groupIndex(name)>=0)))problem=tr("Read-only group");
                else if(i<0 && !whole && !copying)problem=tr("Group absent");
                else if(entry.incoming.poses.isEmpty())problem=tr("No compatible poses");
                if(!problem.isEmpty()){
                    auto row=new QTreeWidgetItem(&tree,{whole?entry.label:QString(),whole?QString():entry.label,QString(),QString(),problem});
                    row->setDisabled(true);continue;
                }
                auto add=[&](int j,QStringList cells,bool replace,QString tip){
                    auto row=new QTreeWidgetItem(&tree,cells);
                    row->setText(4,replace?tr("Replace"):tr("Add"));
                    row->setCheckState(0,replace?Qt::Unchecked:Qt::Checked);
                    if(replace)row->setForeground(4,QColor(255,188,102));
                    for(int col=0;col<5;++col)row->setToolTip(col,tip);
                    choices.append(Choice{row,k,j,replace});
                };
                if(whole){
                    QStringList names;for(auto &p:entry.incoming.poses)names<<p.name;
                    QStringList removed;
                    if(i>=0)for(const auto &p:book[i].poses)
                        if(!names.contains(p.name,Qt::CaseInsensitive))removed<<p.name;
                    auto tip=tr("Incoming presets\n%1").arg(names.mid(0,30).join("\n"));
                    if(!removed.isEmpty())tip+=tr("\nRemoved presets\n%1").arg(removed.join("\n"));
                    add(-1,{entry.label,removed.isEmpty()?tr("None"):removed.join(", "),QString::number(names.size()),
                        i<0?tr("None"):QString::number(book[i].poses.size())},i>=0,tip);
                }else{
                    for(int j=0;j<entry.incoming.poses.size();++j){
                        const auto &p=entry.incoming.poses[j];
                        int old=i<0?-1:UserPresets::find(book[i].poses,p.name);
                        if(copying){
                            QStringList missing;
                            int total=0;
                            auto check=[&](QString name,bool found){
                                ++total;if(!found)missing<<name;
                            };
                            for(auto v=p.weights.cbegin();v!=p.weights.cend();++v){
                                auto key=v.key().toLower();
                                if(p.balances.contains(v.key()) && !lib.channels.contains(key)){
                                    for(auto prefix:{"left_","right_"})check(prefix+key,lib.channels.contains(prefix+key));
                                }else check(v.key(),lib.channels.contains(key));
                            }
                            for(auto v=p.animation[0].cbegin();v!=p.animation[0].cend();++v)
                                check(v.key(),lib.channels.contains(v.key().toLower()));
                            bool brokenAnchor=p.anchored() && lib.pairId(p.anchor).isEmpty();
                            if(p.anchored() && !p.sharedAnchor()){
                                check(tr("%1 (anchor position)").arg(p.anchor),!lib.animatedId(1,p.anchor).isEmpty());
                                check(tr("%1 (anchor rotation)").arg(p.anchor),!lib.animatedId(2,p.anchor).isEmpty());
                            }
                            for(int r=0;r<2;++r){
                                const auto names=p.animated()?p.animation[r+1].keys():p.bones[r].keys();
                                for(const auto &name:names){
                                    check(name+(r?tr(" (rotation)"):tr(" (position)")),!lib.animatedId(r+1,name).isEmpty());
                                    if(p.anchored() && lib.pairId(name).isEmpty())brokenAnchor=true;
                                }
                            }
                            const int matched=total-int(missing.size());
                            auto issue=brokenAnchor?tr("Missing anchor or pair"):!matched?tr("No match"):QString();
                            auto row=new QTreeWidgetItem(&tree,{p.name,entry.label,kind(p),
                                old<0?tr("None"):kind(book[i].poses[old]),!issue.isEmpty()?issue:old<0?tr("Add"):tr("Replace"),
                                QString("%1 / %2").arg(matched).arg(total)});
                            QString tip=entry.label+" / "+p.name;
                            if(p.anchored())tip+=tr("\nAnchor  %1").arg(p.anchor);
                            if(!missing.isEmpty())tip+=tr("\nMissing channels\n%1").arg(missing.join("\n"));
                            for(int col=0;col<6;++col)row->setToolTip(col,tip);
                            if(!issue.isEmpty()){row->setDisabled(true);continue;}
                            if(old>=0 || !missing.isEmpty())row->setForeground(4,QColor(255,188,102));
                            bool initial=(initialPose.isEmpty() || !initialPose.compare(p.name,Qt::CaseInsensitive)) && missing.isEmpty();
                            row->setCheckState(0,old<0 && picked.value({k,j},initial)?Qt::Checked:Qt::Unchecked);
                            choices.append(Choice{row,k,j,old>=0});
                            continue;
                        }
                        add(j,{p.name,entry.label,kind(p),old<0?tr("None"):kind(book[i].poses[old])},old>=0,
                            tr("%1 / %2\nIncoming preset: %3").arg(entry.label,p.name,kind(p)));
                    }
                }
            }
            search();
        };
        connect(&group,&QLineEdit::textChanged,&dialog,refresh);
        connect(&filter,&QLineEdit::textChanged,&dialog,search);
        connect(&tree,&QTreeWidget::itemChanged,&dialog,update);
        auto visible=[&](Qt::CheckState state){
            QSignalBlocker block(&tree);
            for(auto c:choices)if(!c.row->isHidden())c.row->setCheckState(0,state);
            update();
        };
        connect(&all,&QPushButton::clicked,&dialog,[&]{visible(Qt::Checked);});
        connect(&none,&QPushButton::clicked,&dialog,[&]{visible(Qt::Unchecked);});
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        refresh();dialog.resize(copying?830:640,410);
        if(dialog.exec()!=QDialog::Accepted)return false;
        auto name=group.text().trimmed();
        auto next=books;QSet<int> changed;
        for(auto c:choices)if(c.row->checkState(0)==Qt::Checked){
            const auto &entry=entries.at(c.entry);
            if(shotPresets.ownerId(entry.owner)!=entry.uid || !shotPresets.writable(entry.owner))return false;
            auto &book=next[entry.owner];int i=UserPresets::find(book,name);
            if(i<0){i=book.size();book.append(Group{name,{},{}});}
            auto &g=book[i];
            auto imported=[&](Pose p){
                int old=UserPresets::find(g.poses,p.name);
                // Changing storage type or anchor requires a fresh DMX node.
                if(old>=0 && p.animated()==g.poses[old].animated() && p.anchor==g.poses[old].anchor &&
                   p.sharedAnchor()==g.poses[old].sharedAnchor())p.id=g.poses[old].id;
                return p;
            };
            if(whole){
                QVector<Pose> poses;
                for(const auto &p:entry.incoming.poses)poses.append(imported(p));
                g.poses=poses;
            }else{
                auto p=imported(entry.incoming.poses[c.index]);
                int j=UserPresets::find(g.poses,p.name);
                if(j<0)g.poses.append(p);else g.poses[j]=p;
            }
            changed.insert(entry.owner);
        }
        if(changed.isEmpty())return false;
        books=next;dirty.unite(changed);destination=name;return true;
    }
