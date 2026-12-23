    // Retail CQPropertyEditorWidget uses a second view over the same tree.
    // Keep the item owner on the left for inline rename and drag validation.
    class ElementValues final : public QTreeView {
        ElementTree *tree;
        void startDrag(Qt::DropActions actions)override{tree->startDrag(actions);}
        void dragEnterEvent(QDragEnterEvent *e)override{tree->dragEnterEvent(e);}
        void dragMoveEvent(QDragMoveEvent *e)override{tree->handleDrop(e,false,true);}
        void dragLeaveEvent(QDragLeaveEvent *e)override{tree->dragLeaveEvent(e);}
        void dropEvent(QDropEvent *e)override{tree->handleDrop(e,true,true);}
        void mousePressEvent(QMouseEvent *e)override{
            tree->cancelInlinePending();QTreeView::mousePressEvent(e);
        }
    public:
        explicit ElementValues(ElementTree *source):tree(source){
            setModel(tree->model());setSelectionModel(tree->selectionModel());
            setSelectionMode(ExtendedSelection);setSelectionBehavior(SelectRows);
            setEditTriggers(NoEditTriggers);setRootIsDecorated(false);setIndentation(0);
            setExpandsOnDoubleClick(false);setUniformRowHeights(true);setAlternatingRowColors(false);
            setColumnHidden(0,true);setDragEnabled(true);setDragDropMode(DragDrop);
            setContextMenuPolicy(Qt::CustomContextMenu);
        }
    };
    ElementValues *elementData=nullptr;
    QSplitter *elementSplit=nullptr;
    void sizeElementColumns(){
        auto header=elementData->header();
        bool single=elementData->isColumnHidden(2) && elementData->isColumnHidden(3);
        header->setStretchLastSection(!single);
        header->setSectionResizeMode(1,single?QHeaderView::ResizeToContents:QHeaderView::Interactive);
        header->setMinimumSectionSize(single?qMax(32,elementData->viewport()->width()-4):32);
        elements->header()->setMinimumSectionSize(qMax(32,elements->viewport()->width()-4));
    }
    void initElementSplit(){
        auto tree=static_cast<ElementTree*>(elements);
        elementData=new ElementValues(tree);
        elementSplit=new QSplitter(Qt::Horizontal);
        elementSplit->setChildrenCollapsible(false);
        for(auto view:{static_cast<QTreeView*>(tree),static_cast<QTreeView*>(elementData)}){
            view->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
            view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
            view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
            view->setMinimumWidth(62);view->header()->setSectionsMovable(false);
            view->header()->setResizeContentsPrecision(200);
            elementSplit->addWidget(view);
        }
        tree->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        elementData->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        for(int i=1;i<4;++i)tree->setColumnHidden(i,true);
        tree->header()->setStretchLastSection(false);
        tree->header()->setSectionResizeMode(0,QHeaderView::ResizeToContents);
        elementData->setColumnWidth(1,130);elementData->setColumnWidth(2,220);elementData->setColumnWidth(3,90);
        elementData->header()->restoreState(settings.value("ElementViewer/DataHeader").toByteArray());
        elementData->setColumnHidden(0,true);
        elementSplit->setSizes({160,220});
        elementSplit->restoreState(settings.value("ElementViewer/TreeSplitter").toByteArray());
        auto link=[this,tree](QTreeView *from,QTreeView *to){
            connect(from->verticalScrollBar(),&QScrollBar::valueChanged,to->verticalScrollBar(),&QScrollBar::setValue);
            auto expand=[tree,to](const QModelIndex &index,bool open){
                tree->cancelInlinePending();tree->finishInline(false);
                const auto row=index.siblingAtColumn(0);
                if(to->isExpanded(row)!=open)to->setExpanded(row,open);
            };
            connect(from,&QTreeView::expanded,to,[expand](const QModelIndex &i){expand(i,true);});
            connect(from,&QTreeView::collapsed,to,[expand](const QModelIndex &i){expand(i,false);});
        };
        link(tree,elementData);link(elementData,tree);
        connect(elementData,&QTreeView::doubleClicked,this,[this](const QModelIndex &index){
            if(auto item=elements->itemFromIndex(index))editInspected(item,index.column());
        });
        connect(elementData,&QWidget::customContextMenuRequested,this,&Editor::elementMenu);
        connect(elementSplit,&QSplitter::splitterMoved,this,[this]{
            settings.setValue("ElementViewer/TreeSplitter",elementSplit->saveState());
        });
    }
    void syncElementRow(QTreeWidgetItem *item){
        const auto index=elements->indexFromItem(item);
        if(!index.isValid())return;
        if(elementData->isRowHidden(index.row(),index.parent())!=item->isHidden())
            elementData->setRowHidden(index.row(),index.parent(),item->isHidden());
        if(elementData->isExpanded(index)!=item->isExpanded())
            elementData->setExpanded(index,item->isExpanded());
    }
