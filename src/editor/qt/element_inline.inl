        QPersistentModelIndex inlineCandidate,inlineIndex;
        QPointer<QLineEdit> inlineEdit;
        QPoint inlinePress;
        unsigned inlineGeneration=0;
        bool inlineMoved=false;
        void cancelInlinePending(){++inlineGeneration;inlineCandidate=QPersistentModelIndex();}
        void finishInline(bool commit){
            if(!inlineEdit)return;
            auto field=inlineEdit.data();auto index=inlineIndex;
            QString value=field->text();
            inlineEdit=nullptr;inlineIndex=QPersistentModelIndex();
            field->removeEventFilter(this);field->hide();field->deleteLater();
            if(commit && index.isValid()){
                auto item=itemFromIndex(index);
                if(item && !editor->inlineElementName(item).isNull())editor->commitElementName(item,value);
            }
        }
        bool eventFilter(QObject *object,QEvent *event)override{
            if(inlineEdit && object==inlineEdit){
                if(event->type()==QEvent::ShortcutOverride){
                    auto key=static_cast<QKeyEvent*>(event)->key();
                    if(key==Qt::Key_Escape || key==Qt::Key_Return || key==Qt::Key_Enter){event->accept();return true;}
                }
                if(event->type()==QEvent::KeyPress){
                    auto key=static_cast<QKeyEvent*>(event)->key();
                    if(key==Qt::Key_Escape){finishInline(false);setFocus();return true;}
                    if(key==Qt::Key_Return || key==Qt::Key_Enter){finishInline(true);setFocus();return true;}
                }
                if(event->type()==QEvent::FocusOut){finishInline(true);return false;}
            }
            return QTreeWidget::eventFilter(object,event);
        }
        void mousePressEvent(QMouseEvent *event)override{
            cancelInlinePending();
            inlineMoved=false;inlinePress=event->position().toPoint();
            QModelIndex candidate=indexAt(inlinePress);
            bool selected=event->button()==Qt::LeftButton && event->modifiers()==Qt::NoModifier &&
                candidate.isValid() && candidate.column()==0 && visualRect(candidate).contains(inlinePress) && selectedItems().size()==1 &&
                itemFromIndex(candidate)==selectedItems().first();
            QTreeWidget::mousePressEvent(event);
            if(selected && !inlineEdit && candidate==indexAt(inlinePress)){
                auto item=itemFromIndex(candidate);
                if(item && !editor->inlineElementName(item).isNull())inlineCandidate=candidate;
            }
        }
        void mouseMoveEvent(QMouseEvent *event)override{
            if((event->position().toPoint()-inlinePress).manhattanLength()>=QApplication::startDragDistance()){
                inlineMoved=true;cancelInlinePending();
            }
            QTreeWidget::mouseMoveEvent(event);
        }
        void mouseReleaseEvent(QMouseEvent *event)override{
            auto candidate=inlineCandidate;unsigned generation=inlineGeneration;
            QTreeWidget::mouseReleaseEvent(event);
            if(event->button()!=Qt::LeftButton || inlineMoved || !candidate.isValid() || indexAt(event->position().toPoint())!=candidate){cancelInlinePending();return;}
            QTimer::singleShot(200,this,[this,candidate,generation]{
                if(generation!=inlineGeneration || !hasFocus() || inlineEdit || !candidate.isValid() || currentIndex()!=candidate || selectedItems().size()!=1)return;
                auto item=itemFromIndex(candidate);cancelInlinePending();if(item)beginInlineRename(item);
            });
        }
        void mouseDoubleClickEvent(QMouseEvent *event)override{
            cancelInlinePending();finishInline(false);QTreeWidget::mouseDoubleClickEvent(event);
        }
        void placeInline(){
            if(!inlineEdit)return;
            if(!inlineIndex.isValid())finishInline(false);
            else inlineEdit->setGeometry(visualRect(inlineIndex));
        }
        void scrollContentsBy(int dx,int dy)override{
            cancelInlinePending();
            QTreeWidget::scrollContentsBy(dx,dy);
            placeInline();
        }
        // Stock 0x101301f0 commits the inline editor (bEscape=false) on any
        // selection change. Queued so a rename refresh never runs inside the
        // selection model's own notification.
        void selectionChanged(const QItemSelection &selected,const QItemSelection &deselected)override{
            QTreeWidget::selectionChanged(selected,deselected);
            if(inlineEdit)QTimer::singleShot(0,this,[this,field=inlineEdit]{
                if(field && inlineEdit.data()==field.data())finishInline(true);
            });
        }
    public:
        void beginInlineRename(QTreeWidgetItem *item){
            cancelInlinePending();
            if(inlineEdit || !item || item->treeWidget()!=this)return;
            auto index=indexFromItem(item,0);if(!index.isValid())return;
            QString name=editor->inlineElementName(item);if(name.isNull())return;
            scrollToItem(item);QRect rect=visualRect(index);if(!rect.isValid())return;
            inlineIndex=index;inlineEdit=new QLineEdit(viewport());
            inlineEdit->setGeometry(rect);inlineEdit->setText(name);inlineEdit->installEventFilter(this);
            // Retail parents the editor with setIndexWidget, so it follows row
            // insertion and removal; a removed row drops the edit.
            const auto place=[this]{QTimer::singleShot(0,this,[this]{placeInline();});};
            connect(model(),&QAbstractItemModel::rowsInserted,inlineEdit.data(),place);
            connect(model(),&QAbstractItemModel::rowsRemoved,inlineEdit.data(),place);
            connect(model(),&QAbstractItemModel::layoutChanged,inlineEdit.data(),place);
            inlineEdit->show();inlineEdit->setFocus();inlineEdit->selectAll();
        }
