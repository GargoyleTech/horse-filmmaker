        // Stable within each undo image, including repeated links to the same node.
        using FunctionRows=QMap<QByteArray,QVector<int>>;
        FunctionRows functionRows()const{
            FunctionRows rows;
            for(auto item:props->selectedItems()){
                auto key=item->data(0,Qt::UserRole+1).toByteArray();
                if(!key.isEmpty())rows[key]<<item->data(0,Qt::UserRole+2).toInt();
            }
            for(auto &positions:rows)std::sort(positions.begin(),positions.end());
            return rows;
        }
        void selectFunctions(const FunctionRows &rows){
            if(rows.isEmpty())return;
            props->clearSelection();QTreeWidgetItem *first=nullptr;
            for(QTreeWidgetItemIterator it(props);*it;++it){
                auto item=*it;
                auto group=rows.constFind(item->data(0,Qt::UserRole+1).toByteArray());
                if(group==rows.cend() || !group->contains(item->data(0,Qt::UserRole+2).toInt()))continue;
                item->setSelected(true);if(!first)first=item;
            }
            if(first){props->setCurrentItem(first,0,QItemSelectionModel::NoUpdate);props->scrollToItem(first);}
        }
        void copyFunction(){
            auto rows=functionRows();
            if(selected()<0 || rows.isEmpty()){status->setText(tr("Select functions in Properties first."));return;}
            dmx::Document src(dmx::Bytes(data.begin(),data.end()));
            int count=0;
            for(auto it=rows.begin();it!=rows.end();++it){
                auto refs=src[selected()].refs(it.key().constData());
                for(int &pos:it.value()){pos=refs.at(pos);++count;}
            }
            clipboard=data;clipboardRoots.clear();propertySource=-1;functionNodes=rows;
            status->setText(tr("Copied %1 function(s)").arg(count));
        }
        void pasteFunctions(SessionFile::DmxWriter &out,const dmx::Document &src,const dmx::Document &graph){
            auto ids=selectedSystems();if(ids.isEmpty())return;
            // Match child systems by identity, never by a coincidental name.
            QMap<QByteArray,int> existing;
            for(int id:src[0].refs(PetFile::listKey))existing.insert(ParticleDefs::raw(src[id].guid),id);
            QMap<int,int> dependencies;
            QVector<int> published;
            for(int wrapper:functionNodes.value("children")){
                int child=graph[wrapper].ref("child");
                if(child<0)throw std::runtime_error("Missing child particle system.");
                int local=existing.value(ParticleDefs::raw(graph[child].guid),-1);
                if(local<0){
                    ParticleDefs::copyNode(out,graph,clipboard,child,dependencies,0,&published);
                    continue;
                }
                QSet<int> seen;QVector<int> todo{local};
                while(!todo.isEmpty()){
                    int node=todo.takeLast();if(node<0 || seen.contains(node))continue;
                    if(ids.contains(node))throw std::runtime_error("Pasting this child would create a cycle.");
                    seen.insert(node);
                    for(const auto &attr:src[node].attrs)for(int ref:attr.refs)todo<<ref;
                }
                dependencies[child]=local;
            }
            if(!published.isEmpty())publishCopies(out,src,graph,dependencies,published);
            FunctionRows added;
            for(int target:ids){
                for(auto it=functionNodes.cbegin();it!=functionNodes.cend();++it){
                    auto key=it.key();QVector<int> nodes;
                    int pos=int(src[target].refs(key.constData()).size());
                    for(int source:it.value()){
                        // Each destination owns its operator or child wrapper.
                        auto copied=dependencies;
                        nodes<<ParticleDefs::copyNode(out,graph,clipboard,source,copied,1);
                        if(ids.size()==1)added[key]<<pos++;
                    }
                    out.appendRefs(src,target,key.constData(),nodes);
                }
            }
            commit(tr("Paste From Clipboard"),out.encode("pcf 2"),ids.first(),ids,added);
        }
        enum FunctionOp {RemoveRows,MoveUp,MoveDown,RenameRow};
        void changeFunctions(FunctionOp op,QString name={}){
            auto rows=functionRows();int id=selected();
            if(id<0 || rows.isEmpty())return;
            if(op!=RemoveRows && (props->selectedItems().size()!=1 || rows.first().size()!=1))return;
            if(op==RenameRow && name.isEmpty()){
                name=QInputDialog::getText(this,tr("Rename Particle Function"),tr("Enter new name of particle function"),QLineEdit::Normal,
                    props->selectedItems().first()->text(0)).trimmed();
                if(name.isEmpty() || name.contains(QChar(0)))return;
            }
            attempt([&]{
                dmx::Document src(dmx::Bytes(data.begin(),data.end()));
                SessionFile::DmxWriter out;out.import(src,data);
                FunctionRows after;QSet<int> detached;
                for(auto it=rows.cbegin();it!=rows.cend();++it){
                    auto key=it.key();auto refs=src[id].refs(key.constData());
                    for(int ref:refs)if(ref<0)throw std::runtime_error("Cannot edit a group containing unresolved references.");
                    int pos=it.value().first();
                    if(op==RenameRow){out.rename(refs.at(pos),name.toUtf8());after=rows;continue;}
                    if(op==RemoveRows){
                        for(auto r=it.value().crbegin();r!=it.value().crend();++r){
                            detached.insert(refs.at(*r));refs.erase(refs.begin()+*r);
                        }
                        if(after.isEmpty() && !refs.empty())after[key]<<qMin(pos,int(refs.size())-1);
                    }else{
                        int dest=pos+(op==MoveUp?-1:1);if(dest<0 || dest>=int(refs.size()))return;
                        std::swap(refs.at(pos),refs.at(dest));after[key]<<dest;
                    }
                    QByteArray value=SessionFile::word(int(refs.size()));
                    for(int ref:refs)value+=SessionFile::word(ref);
                    out.replaceField(src,id,key.constData(),15,value);
                }
                auto next=out.encode("pcf 2");
                if(!detached.isEmpty()){
                    // Reparse before compacting. Preserve shared operators, child
                    // systems and unrelated nodes, including detached subgraphs.
                    dmx::Document updated(dmx::Bytes(next.begin(),next.end()));
                    for(const auto &node:updated.nodes)for(const auto &attr:node.attrs)
                        for(int ref:attr.refs)detached.remove(ref);
                    if(!detached.isEmpty()){
                        SessionFile::DmxWriter clean;clean.import(updated,next);clean.eraseElements(updated,detached);
                        next=clean.encode("pcf 2");
                        for(int ref:detached)if(ref<selected())--id;
                    }
                }
                // Retail CUndoScopeGuard labels from CParticleFunctionBrowser.
                commit(op==RemoveRows?tr("Remove Particle Function"):op==RenameRow?tr("Rename Particle Function"):
                    op==MoveUp?tr("Move Function Up"):tr("Move Function Down"),next,id,{},after);
            });
        }
        void setupFunctions(){
            props->setSelectionMode(QAbstractItemView::ExtendedSelection);
            auto bind=[this](QKeySequence seq,FunctionOp op){
                auto key=new QShortcut(seq,props);key->setContext(Qt::WidgetShortcut);key->setAutoRepeat(false);
                connect(key,&QShortcut::activated,this,[this,op]{changeFunctions(op);});
            };
            bind(QKeySequence(Qt::Key_Delete),RemoveRows);bind(QKeySequence(Qt::Key_F2),RenameRow);
            bind(QKeySequence("Alt+Up"),MoveUp);bind(QKeySequence("Alt+Down"),MoveDown);
            props->setContextMenuPolicy(Qt::CustomContextMenu);
            connect(props,&QWidget::customContextMenuRequested,this,[this](QPoint point){
                auto item=props->itemAt(point);if(!item || selected()<0)return;
                if(!item->isSelected())props->setCurrentItem(item,0,QItemSelectionModel::ClearAndSelect);
                // CParticleFunctionBrowser::OnOpenContextMenu order: Remove |
                // Copy Functions, Paste Functions | Add..., Rename... | Move Up,
                // Move Down. x64 items follow the retail block.
                QMenu menu(this);
                bool functions=!functionRows().isEmpty();
                const auto chosen=props->selectedItems();
                const bool root=chosen.contains(props->topLevelItem(0));
                menu.addAction(tr("Remove\tDel"),this,[this]{changeFunctions(RemoveRows);})->setEnabled(functions);
                menu.addSeparator();
                // The tool clipboard holds one kind at a time, so functions win
                // over the System Properties row when both are selected.
                menu.addAction(functions || !root?tr("Copy Functions\tCtrl+C"):tr("Copy System Properties\tCtrl+C"),this,[this,functions,root]{
                    if(functions)copyFunction();else if(root)copyProperties();
                })->setEnabled(functions || root);
                if(!functionNodes.isEmpty())menu.addAction(tr("Paste Functions\tCtrl+V"),this,[this]{paste();});
                if(chosen.size()==1){
                    menu.addSeparator();
                    auto group=item->data(0,Qt::UserRole+1).toByteArray();
                    if(group.isEmpty())group=item->data(0,Qt::UserRole+3).toByteArray();
                    menu.addAction(tr("Add..."),this,[this,group]{edit(true,group);});
                    if(functions){
                        menu.addAction(tr("Rename...\tF2"),this,[this]{changeFunctions(RenameRow);});
                        menu.addSeparator();
                        auto pos=item->parent()->indexOfChild(item);
                        menu.addAction(tr("Move Up\tAlt+Up"),this,[this]{changeFunctions(MoveUp);})->setEnabled(pos>0);
                        menu.addAction(tr("Move Down\tAlt+Down"),this,[this]{changeFunctions(MoveDown);})->setEnabled(pos+1<item->parent()->childCount());
                    }
                }
                // x64 extensions.
                const bool pasteProperties=functionNodes.isEmpty() && propertySource>=0;
                if(chosen.size()==1 || pasteProperties)menu.addSeparator();
                if(pasteProperties)menu.addAction(tr("Paste System Properties\tCtrl+V"),this,[this]{paste();});
                if(chosen.size()==1)menu.addAction(tr("Edit Properties..."),this,[this]{edit();});
                menu.exec(props->viewport()->mapToGlobal(point));
            });
        }
