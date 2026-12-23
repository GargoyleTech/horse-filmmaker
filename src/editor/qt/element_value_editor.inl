    // CQPropertyEditorDelegate 0x12b1c0 / 0x129fb0. A passive hover
    // widget leaves row selection, dragging and context clicks to the view.
    struct PropertyRows final : QStyledItemDelegate {
        using QStyledItemDelegate::QStyledItemDelegate;
        QSize sizeHint(const QStyleOptionViewItem &opt,const QModelIndex &idx)const override{
            auto size=QStyledItemDelegate::sizeHint(opt,idx);
            size.setHeight(qMax(18,opt.fontMetrics.height()+2));return size;
        }
    };
    // Retail CreateColorEditor: a 100 px swatch cell that takes keyboard
    // focus (Tab rotation) and opens the colour editor on click/Space/Enter.
    struct ColorSwatchCell final : QWidget {
        QColor color;QString text;std::function<void()> open;
        explicit ColorSwatchCell(QWidget *parent):QWidget(parent){setAutoFillBackground(true);}
        QRect swatch()const{return QRect(2,2,qMax(1,qMin(100,width())-4),qMax(1,height()-4));}
        void paintEvent(QPaintEvent*)override{
            QPainter p(this);
            auto box=swatch();
            p.drawPixmap(box.topLeft(),ElementColors::sample(color,box.width(),box.height()));
            p.setPen(palette().color(QPalette::Text));
            p.drawText(QRect(box.right()+6,0,qMax(0,width()-box.right()-8),height()),
                       Qt::AlignVCenter|Qt::AlignLeft,text);
            if(hasFocus()){p.setPen(QColor(0x77,0x84,0x93));p.setBrush(Qt::NoBrush);p.drawRect(rect().adjusted(0,0,-1,-1));}
        }
        void mousePressEvent(QMouseEvent *e)override{
            if(e->button()==Qt::LeftButton && open){e->accept();open();return;}
            QWidget::mousePressEvent(e);
        }
        void focusInEvent(QFocusEvent *e)override{QWidget::focusInEvent(e);update();}
        void focusOutEvent(QFocusEvent *e)override{QWidget::focusOutEvent(e);update();}
    };
    // Close the swatch before the modal dialog and reopen it afterwards so
    // keyboard focus (and Tab rotation) resumes on the edited colour.
    void openColorSwatch(){
        QPersistentModelIndex target(cellIndex);
        closeCell();
        QTimer::singleShot(0,this,[this,target]{
            if(!target.isValid())return;
            auto item=elements->itemFromIndex(target);if(!item)return;
            editFieldDialog(item);
            elementData->setFocus();
            auto again=elements->indexFromItem(elements->currentItem(),1);
            FieldKey key;FieldChange value;
            if(again.isValid() && editableCell(again,key,value) && value.kind()==8)openCell(again,true);
        });
    }
    QPointer<QWidget> cellWidget;
    QPersistentModelIndex cellIndex;
    FieldKey cellKey;
    FieldChange cellOriginal;
    bool cellActive=false;
    bool editableCell(const QModelIndex &index,FieldKey &key,FieldChange &value){
        auto item=elements->itemFromIndex(index);
        if(!fieldFor(item,key,value))return false;
        int k=value.kind();
        return (k==2 || k==3 || k==4 || k==5 || k==7 || k==8 || (k>=9 && k<=13)) &&
            !(k==5 && (value.value.contains('\n') || value.value.contains('\r')));
    }
    void placeCell(){
        if(!cellWidget || !cellIndex.isValid())return;
        auto box=elementData->visualRect(cellIndex).intersected(elementData->viewport()->rect());
        cellWidget->setGeometry(box);
        cellWidget->setVisible(!box.isEmpty());
    }
    void closeCell(){
        auto widget=cellWidget.data();
        cellWidget=nullptr;cellActive=false;cellIndex=QPersistentModelIndex();
        if(widget){widget->hide();widget->deleteLater();}
    }
    bool finishCell(bool commit){
        auto line=cellLine();
        const bool changed=commit && cellActive && line && line->isModified() && cellIndex.isValid();
        const QString text=changed?line->text():QString();
        auto key=cellKey;auto before=cellOriginal;
        closeCell();
        if(!changed)return true;
        FieldChange current;
        if(!fieldRead(-1,key,current) || current.type!=before.type || current.value!=before.value){
            statusBar()->showMessage(tr("This value changed while editing. Reopen it to make your change."),5000);
            return false;
        }
        return submitField(key,text);
    }
    void openCell(QModelIndex index,bool activate,bool toggle=false){
        if(cellActive && !activate)return;
        if(!index.isValid() || index.column()!=1){if(!cellActive)closeCell();return;}
        if(!activate && cellWidget && cellIndex==index)return;
        QPersistentModelIndex target(index);
        if(cellActive && !finishCell(true))return;
        closeCell();if(!target.isValid())return;
        FieldKey key;FieldChange value;
        if(!editableCell(target,key,value)){openButtonCell(target,activate);return;}
        if(activate){
            elementData->selectionModel()->setCurrentIndex(target,QItemSelectionModel::ClearAndSelect|QItemSelectionModel::Rows);
            if(!target.isValid())return;
            if(value.kind()==4 && toggle){
                submitField(key,value.value.at(0)?"false":"true");return;
            }
        }
        cellIndex=target;cellKey=key;cellOriginal=value;cellActive=activate;
        if(value.kind()==4){
            auto check=new QCheckBox(elementData->viewport());
            check->setChecked(value.value.at(0)!=0);check->setAutoFillBackground(true);
            connect(check,&QCheckBox::clicked,this,[this,key](bool on){
                closeCell();elementData->setFocus();submitField(key,on?"true":"false");
            });
            cellWidget=check;
        }else if(value.kind()==8){
            auto cell=new ColorSwatchCell(elementData->viewport());
            auto v=(const unsigned char*)value.value.constData();
            cell->color=QColor(v[0],v[1],v[2],v[3]);cell->text=fieldText(value);
            cell->open=[this]{openColorSwatch();};
            cellWidget=cell;
        }else{
            // Typed asset rows get the retail "..." browse button beside the line.
            const auto asset=value.kind()==5?assetEditorFor(elements->itemFromIndex(target)):AssetEditor::None;
            auto line=new QLineEdit(asset!=AssetEditor::None?nullptr:elementData->viewport());
            line->setMaxLength(1048576);line->setText(fieldText(value));line->setCursorPosition(0);
            line->setFrame(false);line->setContentsMargins(0,0,0,0);
            line->setStyleSheet("QLineEdit { padding: 0px 2px; margin: 0; border: 1px solid #778493; }");
            if(asset!=AssetEditor::None)cellWidget=assetCell(line,asset,key,activate);
            else cellWidget=line;
        }
        cellWidget->setAttribute(Qt::WA_TransparentForMouseEvents,!activate);
        cellWidget->setFocusPolicy(activate?Qt::StrongFocus:Qt::NoFocus);
        placeCell();
        if(activate && cellWidget){
            cellWidget->setFocus(Qt::OtherFocusReason);
            if(auto line=cellLine())line->selectAll();
        }
    }
    void stepCell(bool forward){
        // A successful submit can rebuild the entire tree synchronously.
        // Resume from its restored current row, never a pre-submit item.
        if(!finishCell(true))return;
        elementData->setFocus();
        auto start=elements->indexFromItem(elements->currentItem());
        if(!start.isValid())return;
        auto row=start;
        do{
            row=forward?elements->indexBelow(row):elements->indexAbove(row);
            if(!row.isValid()){
                row=elements->model()->index(0,0);
                if(!row.isValid() || elements->isRowHidden(0,{}))return;
                if(!forward)while(true){
                    auto next=elements->indexBelow(row);if(!next.isValid())break;row=next;
                }
            }
            FieldKey key;FieldChange value;
            if(editableCell(row,key,value)){
                elements->scrollTo(row);
                openCell(row.siblingAtColumn(1),true);return;
            }
        }while(row!=start);
    }
    // Retail CreateCheckBoxEditor 0x129790 is an empty-text QCheckBox, so
    // only its click rect toggles. A click elsewhere in the cell selects the
    // row and focuses the box without changing the value.
    bool checkHit(const QModelIndex &idx){
        FieldKey key;FieldChange value;
        if(idx.column()!=1 || !editableCell(idx,key,value) || value.kind()!=4)return true;
        auto pos=elementData->viewport()->mapFromGlobal(QCursor::pos());
        auto check=qobject_cast<QCheckBox*>(cellWidget.data());
        QStyleOptionButton opt;
        if(check && cellIndex==idx){
            opt.initFrom(check);opt.rect=check->geometry();
        }else{
            opt.initFrom(elementData->viewport());
            opt.rect=elementData->visualRect(idx).intersected(elementData->viewport()->rect());
            check=nullptr;
        }
        auto style=check?check->style():elementData->style();
        return style->subElementRect(QStyle::SE_CheckBoxClickRect,&opt,check).contains(pos);
    }
    bool valueCellEvent(QObject *watched,QEvent *event){
        if(!cellWidget)return false;
        if(watched==elementData->viewport() && !cellActive && event->type()==QEvent::Leave)closeCell();
        if(!cellActive || !cellOwns(watched))return false;
        if(event->type()==QEvent::FocusOut){
            if(static_cast<QFocusEvent*>(event)->reason()!=Qt::PopupFocusReason)finishCell(true);
            return false;
        }
        if(event->type()!=QEvent::ShortcutOverride && event->type()!=QEvent::KeyPress)return false;
        auto key=static_cast<QKeyEvent*>(event);int code=key->key();
        if(dynamic_cast<ColorSwatchCell*>(cellWidget.data()) &&
           (key->modifiers()&~Qt::KeypadModifier)==Qt::NoModifier &&
           (code==Qt::Key_Space || code==Qt::Key_Return || code==Qt::Key_Enter)){
            key->accept();
            if(event->type()==QEvent::KeyPress && !key->isAutoRepeat())openColorSwatch();
            return true;
        }
        // Label cells (binary data, element picker) open their dialog like
        // the swatch; line cells keep Return for committing the text.
        if(cellWidget->property("browseCell").toBool() && !cellLine() &&
           (key->modifiers()&~Qt::KeypadModifier)==Qt::NoModifier &&
           (code==Qt::Key_Space || code==Qt::Key_Return || code==Qt::Key_Enter)){
            key->accept();
            if(event->type()==QEvent::KeyPress && !key->isAutoRepeat())
                if(auto button=cellWidget->findChild<QPushButton*>())button->click();
            return true;
        }
        // A window-wide Space action otherwise starts playback before
        // QAbstractButton sees the key. Let the checkbox handle press/release.
        if(code==Qt::Key_Space && event->type()==QEvent::ShortcutOverride &&
           key->modifiers()==Qt::NoModifier){
            key->accept();return true;
        }
        if(code!=Qt::Key_Tab && code!=Qt::Key_Backtab && code!=Qt::Key_Escape &&
           code!=Qt::Key_Return && code!=Qt::Key_Enter)return false;
        key->accept();if(event->type()==QEvent::ShortcutOverride)return true;
        if(code==Qt::Key_Tab || code==Qt::Key_Backtab)
            stepCell(code==Qt::Key_Tab && !(key->modifiers()&Qt::ShiftModifier));
        else if(finishCell(code!=Qt::Key_Escape))elementData->setFocus();
        return true;
    }
    void initValueCells(){
        elements->setItemDelegate(new PropertyRows(elements));
        elementData->setItemDelegate(new PropertyRows(elementData));
        elementData->setMouseTracking(true);
        elementData->setIconSize(QSize(36,14));
        connect(elementData,&QTreeView::entered,this,[this](const QModelIndex &idx){
            if(!QApplication::mouseButtons())openCell(idx,false);
        });
        connect(elementData,&QTreeView::viewportEntered,this,[this]{if(!cellActive)closeCell();});
        connect(elementData,&QTreeView::clicked,this,[this](const QModelIndex &idx){
            if(QApplication::keyboardModifiers()!=Qt::NoModifier || elements->selectedItems().size()!=1)return;
            if(idx.column()==1 && idx.data(Qt::DecorationRole).isValid()){
                auto pos=elementData->viewport()->mapFromGlobal(QCursor::pos());
                // The colour swatch cell is 100 px wide (CreateColorEditor).
                if(pos.x()<elementData->visualRect(idx).left()+100){
                    if(auto item=elements->itemFromIndex(idx))editFieldDialog(item);
                    return;
                }
            }
            openCell(idx,true,checkHit(idx));
        });
        connect(elements->model(),&QAbstractItemModel::modelAboutToBeReset,this,[this]{closeCell();});
        for(auto bar:{elementData->verticalScrollBar(),elementData->horizontalScrollBar()})
            connect(bar,&QScrollBar::valueChanged,this,[this]{if(cellActive)placeCell();else closeCell();});
        connect(elementData->header(),&QHeaderView::geometriesChanged,this,[this]{placeCell();});
        for(auto view:{static_cast<QTreeView*>(elements),static_cast<QTreeView*>(elementData)}){
            auto key=new QShortcut(QKeySequence(Qt::Key_Return),view);
            key->setContext(Qt::WidgetShortcut);
            connect(key,&QShortcut::activated,this,[this]{
                auto item=elements->currentItem();if(!item)return;
                auto index=elements->indexFromItem(item,1);
                FieldKey key;FieldChange value;
                if(editableCell(index,key,value) && value.kind()!=8)openCell(index,true);
                else editFieldDialog(item);
            });
        }
    }
