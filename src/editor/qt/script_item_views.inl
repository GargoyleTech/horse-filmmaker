    // PySide QListWidget, QTreeWidget and QTableWidget (retail embeds full
    // PySide: shell_qt/script_init_r17.cpp). Python allocates a positive
    // token per item and stores it in the item; Python never sees pointers.
    static constexpr int ScriptItemToken=Qt::UserRole+0x5c17;
    template<class Item> static constexpr bool treeItemType=std::is_same_v<Item,QTreeWidgetItem>;
    template<class Item> static QVariant itemData(Item *item,int col,int role){
        if constexpr(treeItemType<Item>)return item->data(col,role);
        else return item->data(role);
    }
    template<class Item> static void setItemData(Item *item,int col,int role,const QVariant &value){
        if constexpr(treeItemType<Item>)item->setData(col,role,value);
        else item->setData(role,value);
    }
    template<class Item> static int itemToken(Item *item){return item?itemData(item,0,ScriptItemToken).toInt():0;}
    static QListWidgetItem *listItem(QListWidget *w,int token){
        if(token>0)for(int i=0;i<w->count();++i)if(itemToken(w->item(i))==token)return w->item(i);
        return nullptr;
    }
    static QTreeWidgetItem *treeItem(QTreeWidget *w,int token){
        if(token>0)for(QTreeWidgetItemIterator it(w);*it;++it)if(itemToken(*it)==token)return *it;
        return nullptr;
    }
    static QTableWidgetItem *tableItem(QTableWidget *w,int token){
        if(token>0)for(int r=0;r<w->rowCount();++r)for(int c=0;c<w->columnCount();++c)
            if(auto item=w->item(r,c);item && itemToken(item)==token)return item;
        return nullptr;
    }
    static int itemRole(const QString &field){
        if(field=="text")return Qt::DisplayRole;
        if(field=="toolTip")return Qt::ToolTipRole;
        if(field=="statusTip")return Qt::StatusTipRole;
        if(field=="whatsThis")return Qt::WhatsThisRole;
        if(field=="textAlignment")return Qt::TextAlignmentRole;
        return -1;
    }
    // One field of one item: (field, column[, value]). Without a value it reads.
    template<class Item> static ScriptResult itemField(Item *item,const QString &field,int col,const QVariant *value,QString &error){
        if(col<0 || col>=4096 || (!treeItemType<Item> && col)){error="Invalid item column";return {};}
        if(int role=itemRole(field);role>=0){
            const bool number=role==Qt::TextAlignmentRole;
            if(!value){auto v=itemData(item,col,role);return number?ScriptResult(v.toInt()):ScriptResult(v.toString());}
            setItemData(item,col,role,number?QVariant(value->toInt()):QVariant(value->toString()));
            return {};
        }
        if(field=="checkState"){
            if(!value){auto v=itemData(item,col,Qt::CheckStateRole);return v.isValid()?v.toInt():-1;}
            int s=value->toInt();
            if(s<0 || s>2){error="Invalid check state";return {};}
            if constexpr(treeItemType<Item>)item->setCheckState(col,Qt::CheckState(s));
            else item->setCheckState(Qt::CheckState(s));
            return {};
        }
        if(field=="flags"){
            if(!value)return int(item->flags());
            item->setFlags(Qt::ItemFlags::fromInt(value->toInt()&0x1ff));return {};
        }
        if(field=="selected"){if(!value)return item->isSelected();item->setSelected(value->toInt()!=0);return {};}
        if constexpr(!std::is_same_v<Item,QTableWidgetItem>)
            if(field=="hidden"){if(!value)return item->isHidden();item->setHidden(value->toInt()!=0);return {};}
        if constexpr(treeItemType<Item>){
            if(field=="expanded"){if(!value)return item->isExpanded();item->setExpanded(value->toInt()!=0);return {};}
            if(field=="columnCount" && !value)return item->columnCount();
        }
        error="Unknown item field: "+field;return {};
    }
    // Triples (field, column, value) from index `from`. Selection, visibility
    // and expansion need a view, so they are applied after insertion.
    template<class Item> static bool applyItemFields(Item *item,const QVariantList &args,int from,bool placed,QString &error){
        if((args.size()-from)%3){error="Expected item field triples";return false;}
        for(int i=from;i+2<args.size();i+=3){
            const QString field=args.at(i).toString();
            const bool late=field=="selected" || field=="hidden" || field=="expanded";
            if(late!=placed)continue;
            itemField(item,field,args.at(i+1).toInt(),&args.at(i+2),error);
            if(!error.isEmpty())return false;
        }
        return true;
    }
    // [token, [field, column, value]..., [child snapshots]] before deletion.
    template<class Item> static ScriptResult itemSnapshot(Item *item){
        auto fields=ScriptResult::array(),children=ScriptResult::array();
        int columns=1;
        if constexpr(treeItemType<Item>)columns=std::max(1,item->columnCount());
        static const char *names[]={"text","toolTip","statusTip","textAlignment","checkState"};
        QString ignored;
        for(int c=0;c<columns;++c)for(auto name:names){
            const QString field=QString::fromLatin1(name);
            const int role=field=="checkState"?int(Qt::CheckStateRole):itemRole(field);
            if(!itemData(item,c,role).isValid())continue;
            fields<<(ScriptResult::array()<<field<<c<<itemField(item,field,c,nullptr,ignored));
        }
        fields<<(ScriptResult::array()<<"flags"<<0<<int(item->flags()));
        if constexpr(treeItemType<Item>){
            fields<<(ScriptResult::array()<<"expanded"<<0<<item->isExpanded());
            for(int i=0;i<item->childCount();++i)children<<itemSnapshot(item->child(i));
        }
        return ScriptResult::array()<<itemToken(item)<<fields<<children;
    }
    template<class Item> static ScriptResult itemTokens(const QList<Item*> &items){
        auto list=ScriptResult::array();
        for(auto item:items)if(int t=itemToken(item))list<<t;
        return list;
    }
    ScriptResult itemViewCall(QWidget *w,const QString &op,const QVariantList &args,QString &error,bool &handled){
        handled=true;
        auto n=[&](int i){return args.value(i).toInt();};
        auto fail=[&](const QString &why){error=why;return ScriptResult();};
        auto field=[&](auto *item)->ScriptResult{
            if(!item)return fail("This item is no longer in the view");
            return itemField(item,args.value(1).toString(),n(2),args.size()>3?&args.at(3):nullptr,error);
        };
        auto findFlags=[&](int i){return Qt::MatchFlags::fromInt(args.size()>i?n(i):(Qt::MatchExactly|Qt::MatchCaseSensitive).toInt());};
        if(auto view=qobject_cast<QAbstractItemView*>(w);view && (qobject_cast<QListWidget*>(w) || qobject_cast<QTreeWidget*>(w) || qobject_cast<QTableWidget*>(w))){
            if(op=="selectionMode")return int(view->selectionMode());
            if(op=="setSelectionMode"){
                if(n(0)<0 || n(0)>4)return fail("Invalid selection mode");
                view->setSelectionMode(QAbstractItemView::SelectionMode(n(0)));return {};
            }
            if(op=="selectionBehavior")return int(view->selectionBehavior());
            if(op=="setSelectionBehavior"){
                if(n(0)<0 || n(0)>2)return fail("Invalid selection behavior");
                view->setSelectionBehavior(QAbstractItemView::SelectionBehavior(n(0)));return {};
            }
            if(op=="setEditTriggers"){view->setEditTriggers(QAbstractItemView::EditTriggers::fromInt(n(0)&0x7f));return {};}
            if(op=="alternatingRowColors")return view->alternatingRowColors();
            if(op=="setAlternatingRowColors"){view->setAlternatingRowColors(n(0)!=0);return {};}
            if(op=="clearSelection"){view->clearSelection();return {};}
            if(op=="selectAll"){view->selectAll();return {};}
        }
        if(auto *list=qobject_cast<QListWidget*>(w)){
            if(op=="count")return list->count();
            if(op=="currentRow")return list->currentRow();
            if(op=="setCurrentRow"){list->setCurrentRow(n(0));return {};}
            if(op=="item")return itemToken(list->item(n(0)));
            if(op=="row"){auto item=listItem(list,n(0));return item?list->row(item):-1;}
            if(op=="currentItem")return itemToken(list->currentItem());
            if(op=="setCurrentItem"){list->setCurrentItem(listItem(list,n(0)));return {};}
            if(op=="selectedItems")return itemTokens(list->selectedItems());
            if(op=="findItems")return itemTokens(list->findItems(args.value(0).toString(),findFlags(1)));
            if(op=="isSortingEnabled")return list->isSortingEnabled();
            if(op=="setSortingEnabled"){list->setSortingEnabled(n(0)!=0);return {};}
            if(op=="sortItems"){list->sortItems(n(0)?Qt::DescendingOrder:Qt::AscendingOrder);return {};}
            if(op=="scrollToItem"){if(auto item=listItem(list,n(0)))list->scrollToItem(item);return {};}
            if(op=="clear"){list->clear();return {};}
            if(op=="itemField")return field(listItem(list,n(0)));
            if(op=="insertItem"){
                int token=n(1);
                if(token<=0 || listItem(list,token))return fail("Invalid or duplicate list item");
                auto item=new QListWidgetItem;
                item->setData(ScriptItemToken,token);
                if(!applyItemFields(item,args,2,false,error)){delete item;return {};}
                list->insertItem(std::clamp(n(0),0,list->count()),item);
                applyItemFields(item,args,2,true,error);
                return {};
            }
            if(op=="takeItem"){
                if(n(0)<0 || n(0)>=list->count())return {};
                auto item=list->takeItem(n(0));
                auto snapshot=itemSnapshot(item);
                delete item;
                return snapshot;
            }
        }
        if(auto *tree=qobject_cast<QTreeWidget*>(w)){
            if(op=="columnCount")return tree->columnCount();
            if(op=="setColumnCount"){tree->setColumnCount(std::clamp(n(0),0,4096));return {};}
            if(op=="setHeaderLabels"){
                QStringList labels;for(const auto &v:args)labels<<v.toString();
                if(labels.size()>4096)return fail("Too many columns");
                tree->setHeaderLabels(labels);return {};
            }
            if(op=="isHeaderHidden")return tree->isHeaderHidden();
            if(op=="setHeaderHidden"){tree->setHeaderHidden(n(0)!=0);return {};}
            if(op=="rootIsDecorated")return tree->rootIsDecorated();
            if(op=="setRootIsDecorated"){tree->setRootIsDecorated(n(0)!=0);return {};}
            if(op=="topLevelItemCount")return tree->topLevelItemCount();
            if(op=="topLevelItem")return itemToken(tree->topLevelItem(n(0)));
            if(op=="indexOfTopLevelItem"){auto item=treeItem(tree,n(0));return item?tree->indexOfTopLevelItem(item):-1;}
            if(op=="childCount"){auto item=treeItem(tree,n(0));return item?item->childCount():0;}
            if(op=="child"){auto item=treeItem(tree,n(0));return item?itemToken(item->child(n(1))):0;}
            if(op=="indexOfChild"){
                auto item=treeItem(tree,n(0)),child=treeItem(tree,n(1));
                return item && child?item->indexOfChild(child):-1;
            }
            if(op=="parentItem"){auto item=treeItem(tree,n(0));return item?itemToken(item->parent()):0;}
            if(op=="currentItem")return itemToken(tree->currentItem());
            if(op=="currentColumn")return tree->currentColumn();
            if(op=="setCurrentItem"){tree->setCurrentItem(treeItem(tree,n(0)),std::max(0,n(1)));return {};}
            if(op=="selectedItems")return itemTokens(tree->selectedItems());
            if(op=="findItems")return itemTokens(tree->findItems(args.value(0).toString(),findFlags(1),std::max(0,n(2))));
            if(op=="expandAll"){tree->expandAll();return {};}
            if(op=="collapseAll"){tree->collapseAll();return {};}
            if(op=="expandItem"){if(auto item=treeItem(tree,n(0)))tree->expandItem(item);return {};}
            if(op=="collapseItem"){if(auto item=treeItem(tree,n(0)))tree->collapseItem(item);return {};}
            if(op=="scrollToItem"){if(auto item=treeItem(tree,n(0)))tree->scrollToItem(item);return {};}
            if(op=="isSortingEnabled")return tree->isSortingEnabled();
            if(op=="setSortingEnabled"){tree->setSortingEnabled(n(0)!=0);return {};}
            if(op=="sortItems"){tree->sortItems(std::max(0,n(0)),n(1)?Qt::DescendingOrder:Qt::AscendingOrder);return {};}
            if(op=="columnWidth")return tree->columnWidth(n(0));
            if(op=="setColumnWidth"){tree->setColumnWidth(n(0),std::max(0,n(1)));return {};}
            if(op=="resizeColumnToContents"){tree->resizeColumnToContents(n(0));return {};}
            if(op=="clear"){tree->clear();return {};}
            if(op=="itemField")return field(treeItem(tree,n(0)));
            if(op=="insertItem"){
                // (parentToken or 0, index, token, triples...)
                int token=n(2);
                QTreeWidgetItem *parent=n(0)?treeItem(tree,n(0)):nullptr;
                if(token<=0 || treeItem(tree,token) || (n(0) && !parent))return fail("Invalid or duplicate tree item");
                auto item=new QTreeWidgetItem;
                item->setData(0,ScriptItemToken,token);
                if(!applyItemFields(item,args,3,false,error)){delete item;return {};}
                if(parent)parent->insertChild(std::clamp(n(1),0,parent->childCount()),item);
                else tree->insertTopLevelItem(std::clamp(n(1),0,tree->topLevelItemCount()),item);
                applyItemFields(item,args,3,true,error);
                return {};
            }
            if(op=="takeItem"){
                QTreeWidgetItem *parent=n(0)?treeItem(tree,n(0)):nullptr;
                if(n(0) && !parent)return {};
                const int count=parent?parent->childCount():tree->topLevelItemCount();
                if(n(1)<0 || n(1)>=count)return {};
                auto item=parent?parent->takeChild(n(1)):tree->takeTopLevelItem(n(1));
                auto snapshot=itemSnapshot(item);
                delete item;
                return snapshot;
            }
        }
        if(auto *table=qobject_cast<QTableWidget*>(w)){
            // Removing rows or columns deletes items: report their tokens.
            auto doomed=[&](int r0,int r1,int c0,int c1){
                auto list=ScriptResult::array();
                for(int r=std::max(0,r0);r<std::min(r1,table->rowCount());++r)
                    for(int c=std::max(0,c0);c<std::min(c1,table->columnCount());++c)
                        if(int t=itemToken(table->item(r,c)))list<<t;
                return list;
            };
            if(op=="rowCount")return table->rowCount();
            if(op=="columnCount")return table->columnCount();
            if(op=="setRowCount"){
                int count=std::clamp(n(0),0,1000000);
                auto gone=doomed(count,INT_MAX,0,INT_MAX);table->setRowCount(count);return gone;
            }
            if(op=="setColumnCount"){
                int count=std::clamp(n(0),0,4096);
                auto gone=doomed(0,INT_MAX,count,INT_MAX);table->setColumnCount(count);return gone;
            }
            if(op=="insertRow"){table->insertRow(std::clamp(n(0),0,table->rowCount()));return {};}
            if(op=="insertColumn"){table->insertColumn(std::clamp(n(0),0,table->columnCount()));return {};}
            if(op=="removeRow"){auto gone=doomed(n(0),n(0)+1,0,INT_MAX);table->removeRow(n(0));return gone;}
            if(op=="removeColumn"){auto gone=doomed(0,INT_MAX,n(0),n(0)+1);table->removeColumn(n(0));return gone;}
            if(op=="clear" || op=="clearContents"){
                auto gone=doomed(0,INT_MAX,0,INT_MAX);
                if(op=="clear")table->clear();else table->clearContents();
                return gone;
            }
            if(op=="setHorizontalHeaderLabels" || op=="setVerticalHeaderLabels"){
                QStringList labels;for(const auto &v:args)labels<<v.toString();
                if(op=="setHorizontalHeaderLabels")table->setHorizontalHeaderLabels(labels);
                else table->setVerticalHeaderLabels(labels);
                return {};
            }
            if(op=="header"){
                // (vertical, method[, value]) on horizontalHeader()/verticalHeader().
                auto header=n(0)?table->verticalHeader():table->horizontalHeader();
                const QString method=args.value(1).toString();
                const int value=n(2);
                if(method=="setStretchLastSection")header->setStretchLastSection(value!=0);
                else if(method=="stretchLastSection")return header->stretchLastSection();
                else if(method=="setVisible")header->setVisible(value!=0);
                else if(method=="isVisible")return header->isVisible();
                else if(method=="setSectionResizeMode"){
                    if(value<0 || value>3)return fail("Invalid resize mode");
                    header->setSectionResizeMode(QHeaderView::ResizeMode(value));
                }else if(method=="setDefaultSectionSize")header->setDefaultSectionSize(std::max(0,value));
                else return fail("Unknown header method: "+method);
                return {};
            }
            if(op=="item")return itemToken(table->item(n(0),n(1)));
            if(op=="row"){auto item=tableItem(table,n(0));return item?table->row(item):-1;}
            if(op=="column"){auto item=tableItem(table,n(0));return item?table->column(item):-1;}
            if(op=="currentRow")return table->currentRow();
            if(op=="currentColumn")return table->currentColumn();
            if(op=="setCurrentCell"){table->setCurrentCell(n(0),n(1));return {};}
            if(op=="currentItem")return itemToken(table->currentItem());
            if(op=="setCurrentItem"){table->setCurrentItem(tableItem(table,n(0)));return {};}
            if(op=="selectedItems")return itemTokens(table->selectedItems());
            if(op=="findItems")return itemTokens(table->findItems(args.value(0).toString(),findFlags(1)));
            if(op=="isSortingEnabled")return table->isSortingEnabled();
            if(op=="setSortingEnabled"){table->setSortingEnabled(n(0)!=0);return {};}
            if(op=="sortItems"){table->sortItems(std::max(0,n(0)),n(1)?Qt::DescendingOrder:Qt::AscendingOrder);return {};}
            if(op=="scrollToItem"){if(auto item=tableItem(table,n(0)))table->scrollToItem(item);return {};}
            if(op=="columnWidth")return table->columnWidth(n(0));
            if(op=="setColumnWidth"){table->setColumnWidth(n(0),std::max(0,n(1)));return {};}
            if(op=="rowHeight")return table->rowHeight(n(0));
            if(op=="setRowHeight"){table->setRowHeight(n(0),std::max(0,n(1)));return {};}
            if(op=="resizeColumnsToContents"){table->resizeColumnsToContents();return {};}
            if(op=="resizeRowsToContents"){table->resizeRowsToContents();return {};}
            if(op=="itemField")return field(tableItem(table,n(0)));
            if(op=="setItem"){
                // (row, column, token, triples...) -> replaced token or 0
                int token=n(2);
                if(n(0)<0 || n(0)>=table->rowCount() || n(1)<0 || n(1)>=table->columnCount())return fail("Cell is outside the table");
                if(token<=0 || tableItem(table,token))return fail("Invalid or duplicate table item");
                auto item=new QTableWidgetItem;
                item->setData(ScriptItemToken,token);
                if(!applyItemFields(item,args,3,false,error)){delete item;return {};}
                int replaced=itemToken(table->item(n(0),n(1)));
                table->setItem(n(0),n(1),item);
                applyItemFields(item,args,3,true,error);
                return replaced;
            }
            if(op=="takeItem"){
                auto item=table->takeItem(n(0),n(1));
                if(!item)return {};
                auto snapshot=itemSnapshot(item);
                delete item;
                return snapshot;
            }
        }
        handled=false;
        return {};
    }
    void wireItemViews(int id,QObject *object){
        auto items=[this,id,object](auto sender,auto signal,const char *event){
            QObject::connect(sender,signal,object,[this,id,event](auto *item){fire(id,event,{itemToken(item)});});
        };
        auto selection=[this,id,object](auto sender,auto signal){
            QObject::connect(sender,signal,object,[this,id]{fire(id,"itemSelectionChanged");});
        };
        if(auto *w=qobject_cast<QListWidget*>(object)){
            selection(w,&QListWidget::itemSelectionChanged);
            items(w,&QListWidget::itemClicked,"itemClicked");
            items(w,&QListWidget::itemDoubleClicked,"itemDoubleClicked");
            items(w,&QListWidget::itemActivated,"itemActivated");
            items(w,&QListWidget::itemPressed,"itemPressed");
            items(w,&QListWidget::itemChanged,"itemChanged");
            QObject::connect(w,&QListWidget::currentRowChanged,object,[this,id](int row){fire(id,"currentRowChanged",{row});});
            QObject::connect(w,&QListWidget::currentTextChanged,object,[this,id](const QString &text){fire(id,"currentTextChanged",{text});});
            QObject::connect(w,&QListWidget::currentItemChanged,object,[this,id](QListWidgetItem *a,QListWidgetItem *b){
                fire(id,"currentItemChanged",{itemToken(a),itemToken(b)});});
        }else if(auto *w=qobject_cast<QTreeWidget*>(object)){
            selection(w,&QTreeWidget::itemSelectionChanged);
            auto column=[this,id,w,object](auto signal,const char *event){
                QObject::connect(w,signal,object,[this,id,event](QTreeWidgetItem *item,int col){fire(id,event,{itemToken(item),col});});
            };
            column(&QTreeWidget::itemClicked,"itemClicked");
            column(&QTreeWidget::itemDoubleClicked,"itemDoubleClicked");
            column(&QTreeWidget::itemActivated,"itemActivated");
            column(&QTreeWidget::itemPressed,"itemPressed");
            column(&QTreeWidget::itemChanged,"itemChanged");
            items(w,&QTreeWidget::itemExpanded,"itemExpanded");
            items(w,&QTreeWidget::itemCollapsed,"itemCollapsed");
            QObject::connect(w,&QTreeWidget::currentItemChanged,object,[this,id](QTreeWidgetItem *a,QTreeWidgetItem *b){
                fire(id,"currentItemChanged",{itemToken(a),itemToken(b)});});
        }else if(auto *w=qobject_cast<QTableWidget*>(object)){
            selection(w,&QTableWidget::itemSelectionChanged);
            items(w,&QTableWidget::itemClicked,"itemClicked");
            items(w,&QTableWidget::itemDoubleClicked,"itemDoubleClicked");
            items(w,&QTableWidget::itemActivated,"itemActivated");
            items(w,&QTableWidget::itemPressed,"itemPressed");
            items(w,&QTableWidget::itemChanged,"itemChanged");
            auto cell=[this,id,w,object](auto signal,const char *event){
                QObject::connect(w,signal,object,[this,id,event](int r,int c){fire(id,event,{r,c});});
            };
            cell(&QTableWidget::cellClicked,"cellClicked");
            cell(&QTableWidget::cellDoubleClicked,"cellDoubleClicked");
            cell(&QTableWidget::cellActivated,"cellActivated");
            cell(&QTableWidget::cellPressed,"cellPressed");
            cell(&QTableWidget::cellChanged,"cellChanged");
            QObject::connect(w,&QTableWidget::currentCellChanged,object,[this,id](int r,int c,int pr,int pc){
                fire(id,"currentCellChanged",{r,c,pr,pc});});
            QObject::connect(w,&QTableWidget::currentItemChanged,object,[this,id](QTableWidgetItem *a,QTableWidgetItem *b){
                fire(id,"currentItemChanged",{itemToken(a),itemToken(b)});});
        }
    }
