    enum {HandleRole=Qt::UserRole+20,GuidRole,ArrayRole,SizeRole,StartRole,ReadRole,FieldRole,IndexRole,
          LabelRole,ClassRole,NameRole,ValueRole};
    // The retail column text (addField) is not the row's identity: LabelRole
    // keeps the attribute name or "[i]" used by paths, links and restores,
    // ClassRole the linked element's class and NameRole its name. ValueRole
    // holds the real value of a row whose Data column shows a placeholder.
    static QString rowLabel(const QTreeWidgetItem *item){
        const auto v=item->data(0,LabelRole);return v.isValid()?v.toString():item->text(0);
    }
    static QString rowClass(const QTreeWidgetItem *item){
        const auto v=item->data(0,ClassRole);return v.isValid()?v.toString():item->text(3);
    }
    static QString rowName(const QTreeWidgetItem *item){
        const auto value=item->data(0,ValueRole);if(value.isValid())return value.toString();
        const auto v=item->data(0,NameRole);return v.isValid()?v.toString():item->text(1);
    }
    // CDataModel::GetAttributeNameForType for AT_ELEMENT..AT_VMATRIX_ARRAY.
    static QString attributeTypeName(int type){
        static const char *const names[]={"unknown","element","int","float","bool","string","binary","time",
            "color","vector2","vector3","vector4","qangle","quaternion","matrix"};
        if(type<1 || type>28)return {};
        return type<=14?QString::fromLatin1(names[type]):QString::fromLatin1(names[type-14])+QLatin1String("_array");
    }
    QLineEdit *fieldFilter;
    QComboBox *inspectSource;
    QLineEdit *inspectedValue;
#include "element_navigation.inl"
#include "element_visibility.inl"
#include "element_arrays.inl"
#include "element_links.inl"
#include "element_group.inl"
#include "element_names.inl"
#include "element_delete.inl"
#include "element_clipboard.inl"
#include "element_split.inl"
#include "element_value_editor.inl"
#include "element_asset_editors.inl"
#include "element_restore.inl"
#include "element_compression.inl"
#include "element_explorer.inl"
#include "element_channel_graph.inl"
#include "element_log_filter.inl"
#include "element_illumination.inl"
#include "element_phonemes.inl"
#include "element_camera_parent.inl"
#include "element_generate.inl"
#include "element_cleanup.inl"
#include "element_adopt.inl"
#include "element_replace.inl"
#include "element_bake.inl"
#include "element_constant.inl"
#include "element_make_set.inl"
#include "element_particle_export.inl"
#include "element_particle_instance.inl"
    void initElements(){
        QWidget *page=new QWidget;auto layout=new QVBoxLayout(page);
        layout->setContentsMargins(3,3,3,3);layout->setSpacing(3);
        elements=new ElementTree(this);
        elements->setSelectionMode(QAbstractItemView::ExtendedSelection);
        elements->setHeaderLabels({tr("Tree"),tr("Data"),tr("Unique Id"),tr("Type")});
        elements->setColumnWidth(0,140);elements->setColumnWidth(1,130);
        elements->setColumnWidth(2,220);elements->setColumnWidth(3,90);
        elements->setIndentation(12);
        elements->setDragEnabled(true);elements->setDragDropMode(QAbstractItemView::DragDrop);
        elements->setDefaultDropAction(Qt::CopyAction);
        initElementSplit();
        initValueCells();
        initElementBar(layout);
        sizeElementColumns();
        initElementKeys();
        inspectSource=new QComboBox;inspectSource->addItems(QStringList()<<tr("Current shot")<<tr("Scene camera")<<tr("Movie")<<tr("Session"));
        auto row=new QHBoxLayout;layout->addLayout(row);row->addWidget(inspectSource,1);
        auto reload=new QToolButton;reload->setText(tr("Refresh"));row->addWidget(reload);
        auto searchRow=new QHBoxLayout;layout->addLayout(searchRow);
        fieldFilter=new QLineEdit;fieldFilter->setPlaceholderText(tr("Filter loaded fields"));
        fieldFilter->setToolTip(tr("Searches fields in branches opened since the last refresh."));
        fieldFilter->setClearButtonEnabled(true);searchRow->addWidget(fieldFilter,1);
        auto previous=new QToolButton;previous->setText(tr("Previous"));
        previous->setToolTip(tr("Previous loaded match (Ctrl+Shift+G)"));searchRow->addWidget(previous);
        auto next=new QToolButton;next->setText(tr("Next"));
        next->setToolTip(tr("Next loaded match (Ctrl+G)"));searchRow->addWidget(next);
        connect(previous,&QToolButton::clicked,this,[this]{stepElementMatch(-1);});
        connect(next,&QToolButton::clicked,this,[this]{stepElementMatch(1);});
        connect(fieldFilter,&QLineEdit::returnPressed,this,[this]{stepElementMatch(1);});
        auto searchKey=[this,page](const QKeySequence &key,auto callback){
            auto shortcut=new QShortcut(key,page);shortcut->setContext(Qt::WidgetWithChildrenShortcut);
            connect(shortcut,&QShortcut::activated,this,callback);
        };
        searchKey(QKeySequence::Find,[this]{fieldFilter->setFocus();fieldFilter->selectAll();});
        searchKey(QKeySequence(Qt::CTRL | Qt::Key_G),[this]{stepElementMatch(1);});
        searchKey(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_G),[this]{stepElementMatch(-1);});
        elements->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
        // Retail propeditor_ctor_r15.cpp:41 turns row striping off.
        elements->setUniformRowHeights(true);elements->setAlternatingRowColors(false);
        elements->setContextMenuPolicy(Qt::CustomContextMenu);
        layout->addWidget(elementSplit,1);inspectedValue=new QLineEdit;inspectedValue->setReadOnly(true);
        inspectedValue->setPlaceholderText(tr("Select an attribute"));
        auto editRow=new QHBoxLayout;layout->addLayout(editRow);editRow->addWidget(inspectedValue,1);
        inspectedValue->setMaxLength(1048576);
        fieldApply=new QToolButton;fieldApply->setText(tr("Apply"));fieldApply->setEnabled(false);editRow->addWidget(fieldApply);
        fieldRevert=new QToolButton;fieldRevert->setText(tr("Reset"));fieldRevert->setEnabled(false);editRow->addWidget(fieldRevert);
        connect(inspectedValue,SIGNAL(returnPressed()),this,SLOT(applyInspected()));
        connect(fieldApply,SIGNAL(clicked()),this,SLOT(applyInspected()));
        connect(fieldRevert,SIGNAL(clicked()),this,SLOT(revertInspected()));
        connect(elements,SIGNAL(itemDoubleClicked(QTreeWidgetItem*,int)),this,SLOT(editInspected(QTreeWidgetItem*,int)));
        workspace->registerPage(PanelWorkspace::Elements,page);
        connect(elements,SIGNAL(itemExpanded(QTreeWidgetItem*)),this,SLOT(inspectChildren(QTreeWidgetItem*)));
        connect(elements,SIGNAL(itemSelectionChanged()),this,SLOT(inspectValue()));
        connect(elements,SIGNAL(customContextMenuRequested(QPoint)),this,SLOT(elementMenu(QPoint)));
        connect(inspectSource,SIGNAL(currentIndexChanged(int)),this,SLOT(refreshElements()));
        connect(reload,SIGNAL(clicked()),this,SLOT(refreshElements()));
        connect(fieldFilter,SIGNAL(textChanged(QString)),this,SLOT(filterFields()));
        sets->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(sets,SIGNAL(customContextMenuRequested(QPoint)),this,SLOT(setMenu(QPoint)));
    }
    // Retail CQPropertyEditorItem::GetColor_12c8b0 colours the Tree column
    // (shared/qt_c31.cpp): green for the root and element array items, yellow
    // for renamable whole attributes, grey otherwise. Alpha 128 marks a linked
    // element whose visible is false or whose mute is true.
    static void colorElementRow(QTreeWidgetItem *item,bool element,bool renamable,int target){
        bool muted=false;
        if(target!=-1 && fieldAccess)for(const char *field:{"visible","mute"}){
            FieldData data={};
            if(fieldAccess(s.film,target,nullptr,field,-1,data,4,nullptr) && data.value &&
               (*static_cast<const unsigned char*>(data.value)!=0)==(field[0]=='m')){muted=true;break;}
        }
        QColor color=element?QColor(64,197,64):renamable?QColor(191,191,105):QColor(160,160,160);
        if(muted)color.setAlpha(128);
        item->setForeground(0,color);
    }
    static void addField(void *ctx,const char *name,const char *type,const char *value,int handle,const void *guid,int count){
        auto parent=static_cast<QTreeWidgetItem*>(ctx);
        QString title=utf(name),kind=utf(type),data=count<0?utf(value):(count==1?tr("%1 item"):tr("%1 items")).arg(count);
        const bool cell=parent->data(0,ArrayRole).isValid() && count<0;
        const bool linked=guid || (handle!=-1 && count<0) || (cell && kind==QLatin1String("element"));
        // Retail GetAttributeType_12dea0 reports an array item by its value type.
        if(cell && !linked && kind.endsWith(QLatin1String("_array")))kind.chop(6);
        // Retail columns (slot44_12e8b0, getname_12c9d0, slot46_12dfb0): an
        // element row shows its class in Data and "element" in Type, an
        // element array item is named after its element (or "<null>") and a
        // value array item reads "attr [i]".
        const QString label=title;
        const bool elementRow=count<0 && (linked || kind==QLatin1String("element"));
        QString elementClass,elementName;
        if(elementRow){
            if(guid){elementClass=kind;elementName=utf(value);}
            kind=QStringLiteral("element");data=elementClass;
            if(cell)title=guid?elementName:QStringLiteral("<null>");
        }else if(cell)title=QStringLiteral("%1 %2").arg(parent->data(0,ArrayRole).toString(),label);
        // Retail Slot44_12e8b0 shows "4x4 matrix"; inspect and copy keep the numbers.
        const QString realValue=data;
        const bool matrixRow=!cell && count<0 && !elementRow && kind==QLatin1String("matrix");
        if(matrixRow)data=QStringLiteral("4x4 matrix");
        auto item=new QTreeWidgetItem(parent,QStringList()<<title<<data<<(guid?displayUniqueId(guid):QString())<<kind);
        item->setData(0,LabelRole,label);
        if(matrixRow)item->setData(0,ValueRole,realValue);
        if(elementRow){
            item->setData(0,ClassRole,elementClass);
            item->setData(0,NameRole,guid?elementName:QStringLiteral("<null>"));
        }
        colorElementRow(item,cell && linked,!cell && parent->data(0,HandleRole).isValid() &&
                        QtLinkRemovable(s.film,parent->data(0,HandleRole).toInt(),name),guid?handle:-1);
        item->setToolTip(0,title+"  /  "+(guid?elementClass:kind));
        item->setToolTip(1,guid?tr("%1 (%2)").arg(elementName,elementClass):(matrixRow?realValue:data).left(1024));
        if(guid)item->setData(0,GuidRole,clipGuid(guid));
        else item->setFlags(item->flags() & ~Qt::ItemIsDragEnabled);
        if(count<0 && handle==-1){
            bool array=parent->data(0,ArrayRole).isValid();
            item->setData(0,FieldRole,array?parent->data(0,ArrayRole).toString().toUtf8():QByteArray(name));
            item->setData(0,IndexRole,array?label.mid(1,label.size()-2).toInt():-1);
            FieldKey key;key.name=item->data(0,FieldRole).toByteArray();key.index=item->data(0,IndexRole).toInt();
            FieldChange change;
            if(fieldRead(parent->data(0,HandleRole).toInt(),key,change)){
                item->setFlags(item->flags() | Qt::ItemIsDragEnabled);
                item->setToolTip(0,tr("%1  /  %2    Double-click to edit").arg(title,kind));
                if(fieldEdits.contains(key))item->setForeground(1,QColor(242,192,115));
                if(change.kind()==8){
                    auto color=ElementColors::decode(change.value);
                    item->setIcon(1,QIcon(ElementColors::sample(color)));
                    item->setToolTip(1,tr("Opaque / with alpha. Click to edit. Right-click for Paste Special.\n%1").arg(ElementColors::bytes(color)));
                }
            }
        }
        if(count>=0){
            if(count)item->setFlags(item->flags() | Qt::ItemIsDragEnabled);
            item->setData(0,ArrayRole,title);item->setData(0,SizeRole,count);
            handle=parent->data(0,HandleRole).toInt();
        }
        if(handle==-1 || !count)return;
        item->setData(0,HandleRole,handle);
        if(guid)for(auto p=parent;p;p=p->parent()){
            if(!p->data(0,ArrayRole).isValid() && p->data(0,HandleRole).toInt()==handle){
                item->setToolTip(0,tr("Reference to an ancestor. Right-click to inspect separately."));return;
            }
        }
        item->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);
    }
    void inspectBranch(QTreeWidgetItem *item){
        if(item && !item->parent())colorElementRow(item,true,false,-1);
        if(!inspectRead || !item || item->data(0,ReadRole).toBool() || !item->data(0,HandleRole).isValid())return;
        item->setData(0,ReadRole,true);
        int handle=item->data(0,HandleRole).toInt(),offset=item->data(0,StartRole).toInt(),count=item->data(0,SizeRole).toInt();
        QByteArray key=item->data(0,ArrayRole).toString().toUtf8();
        if(count>128 && !item->data(0,StartRole).isValid()){
            for(int i=0;i<count;i+=128){
                auto page=new QTreeWidgetItem(item,QStringList()<<QString("[%1 - %2]").arg(i).arg(qMin(i+127,count-1)));
                page->setData(0,HandleRole,handle);page->setData(0,ArrayRole,QString::fromUtf8(key));
                page->setData(0,StartRole,i);colorElementRow(page,false,false,-1);page->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);
            }
        }else inspectRead(handle,key.isEmpty()?nullptr:key.constData(),offset,addField,item);
        item->setChildIndicatorPolicy(QTreeWidgetItem::DontShowIndicatorWhenChildless);
    }
    void pinElement(int id,const QString &title){
        ElementPlace place;
        if(id==-1 || !lookupElement(place,id))return;
        elementPinned=place.id;
        inspectSource->blockSignals(true);
        if(inspectSource->count()>4)inspectSource->removeItem(4);
        inspectSource->addItem(title.isEmpty()?place.label():title);inspectSource->setCurrentIndex(4);inspectSource->blockSignals(false);
        fieldFilter->clear();showElements();refreshElements();
    }
    bool elementMatches(QTreeWidgetItem *item,const QString &text)const{
        for(int i=0;i<elements->columnCount();++i)
            if(item->text(i).contains(text,Qt::CaseInsensitive))return true;
        // A single element attribute shows only its class; match its name too.
        return item->data(0,NameRole).toString().contains(text,Qt::CaseInsensitive);
    }
    void stepElementMatch(int direction){
        const QString text=fieldFilter->text();
        if(text.isEmpty()){fieldFilter->setFocus();return;}
        QVector<QTreeWidgetItem*> matches;
        for(QTreeWidgetItemIterator it(elements);*it;++it)
            if(elementMatches(*it,text))matches.append(*it);
        if(matches.isEmpty()){
            statusBar()->showMessage(tr("No matches in loaded fields."),4000);return;
        }
        int index=matches.indexOf(elements->currentItem());
        index=index<0?(direction>0?0:int(matches.size())-1):
              (index+direction+int(matches.size()))%int(matches.size());
        auto item=matches[index];
        // Expanding ancestors makes an already loaded match visible without
        // recursively scanning the rest of the potentially cyclic DMX graph.
        for(auto parent=item->parent();parent;parent=parent->parent())parent->setExpanded(true);
        elements->setCurrentItem(item,0,QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        elements->scrollToItem(item,QAbstractItemView::PositionAtCenter);
        statusBar()->showMessage(tr("Loaded match %1 of %2").arg(index+1).arg(matches.size()),3000);
    }
    bool filterField(QTreeWidgetItem *item,const QString &text){
        bool found=elementMatches(item,text);
        for(int i=0;i<item->childCount();++i)found=filterField(item->child(i),text) || found;
        item->setHidden(!found);syncElementRow(item);return found;
    }
    void selectElementControl(const QString &id){
        for(QTreeWidgetItemIterator it(sets);*it;++it){
            auto item=*it;
            if(item->data(0,Qt::UserRole+8).toString()==id || item->data(0,Qt::UserRole+9).toString()==id ||
               item->data(0,Qt::UserRole+2).toString()==id || item->data(0,StereoPeerRole).toString()==id ||
               (item->data(0,Qt::UserRole).isValid() && s.uid(item->data(0,Qt::UserRole).toInt())==id)){
                filter->clear();showSets();sets->setCurrentItem(item);sets->scrollToItem(item);
                if(curveRows.value(id)==item){bankId=id;selectControl();revealActiveSlider();}
                return;
            }
        }
        statusBar()->showMessage(tr("No matching control in the current shot."),5000);
    }
    int viewedRevision=0;
    QToolButton *fieldApply,*fieldRevert;
    bool fieldFor(QTreeWidgetItem *item,FieldKey &key,FieldChange &field){
        if(!item || !item->parent() || !item->data(0,FieldRole).isValid())return false;
        key.name=item->data(0,FieldRole).toByteArray();
        key.index=item->data(0,IndexRole).toInt();
        return fieldRead(item->parent()->data(0,HandleRole).toInt(),key,field);
    }
    bool submitField(FieldKey key,const QString &text,bool restore=false){
        pause();FieldChange before;
        if(!fieldRead(-1,key,before))return false;
        auto next=before;
        if(restore){if(before.added)next=FieldChange();else next.value=before.base;}
        else if(!parseField(text,next) || !validField(key,next)){
            statusBar()->showMessage(tr("Invalid value for %1. Check the type, range and number of components.").arg(QString::fromUtf8(key.name)),6000);
            inspectedValue->setFocus();inspectedValue->selectAll();return false;
        }
        if(next.type && next.value==before.value)return true;
        if(!materialOwners.contains(key.guid) && !originalOwner(key.guid)){
            statusBar()->showMessage(tr("This element must be saved to DMX and reopened before editing its fields."),6000);
            return false;
        }
        if(!applyField(key,next)){
            applyField(key,before);
            statusBar()->showMessage(tr("The data model did not accept the value."),6000);return false;
        }
        // A rejected or unchanged script assignment must preserve the redo stack.
        if(scriptRunning && !scriptMacro){history.beginMacro(tr("Execute Script"));scriptMacro=true;}
        history.push(new FieldCommand(key,before,next));return true;
    }
    void specializedValueDialog(FieldKey key,const FieldChange &field,const QString &title){
        int kind=field.kind();
        if(kind==2){
            int v=0;memcpy(&v,field.value.constData(),4);
            QDialog dlg(this);dlg.setWindowTitle(title);
            auto form=new QVBoxLayout(&dlg);
            auto box=new PropertyNumbers::Integer;box->setMinimum(-2147483647);box->setMaximum(2147483647);box->setValue(v);
            form->addWidget(box);
            auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
            form->addWidget(buttons);
            connect(buttons,SIGNAL(accepted()),&dlg,SLOT(accept()));
            connect(buttons,SIGNAL(rejected()),&dlg,SLOT(reject()));
            if(dlg.exec()==QDialog::Accepted)submitField(key,QString::number(box->value()));
            return;
        }
        if(kind==7){
            int v=0;memcpy(&v,field.value.constData(),4);
            QDialog dlg(this);dlg.setWindowTitle(title);
            auto form=new QVBoxLayout(&dlg);
            form->addWidget(new QLabel(tr("Duration (seconds)")));
            auto box=new PropertyNumbers::Decimal;box->setRange(-1000000,1000000);box->setDecimals(4);box->setValue(v/10000.0);box->setSuffix(tr(" s"));
            form->addWidget(box);
            auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
            form->addWidget(buttons);
            connect(buttons,SIGNAL(accepted()),&dlg,SLOT(accept()));
            connect(buttons,SIGNAL(rejected()),&dlg,SLOT(reject()));
            if(dlg.exec()==QDialog::Accepted)submitField(key,QString::number(box->value(),'f',4));
            return;
        }
        int count=fieldWidth(kind)/4;
        if(count<=0 || count>16)return;
        QStringList labels;
        if(kind==9)labels<<tr("X")<<tr("Y");
        else if(kind==10)labels<<tr("X")<<tr("Y")<<tr("Z");
        else if(kind==11||kind==13)labels<<tr("X")<<tr("Y")<<tr("Z")<<tr("W");
        else if(kind==12)labels<<tr("P")<<tr("Y")<<tr("R");
        else if(kind==3)labels<<tr("Value");
        else if(kind==14){for(int i=0;i<16;++i)labels<<QString::number(i);}
        else return;
        QDialog dlg(this);dlg.setWindowTitle(title);
        auto form=new QVBoxLayout(&dlg);
        auto grid=new QGridLayout;
        QList<QDoubleSpinBox*>boxes;
        for(int i=0;i<count;++i){
            auto box=new PropertyNumbers::Decimal;box->setRange(-1000000000,1000000000);box->setDecimals(9);box->setButtonSymbols(QAbstractSpinBox::NoButtons);
            float v=0;memcpy(&v,field.value.constData()+i*4,4);box->setValue(v);
            boxes<<box;
            if(kind==14){grid->addWidget(box,i/4,i%4);continue;}
            grid->addWidget(new QLabel(labels.at(i)),0,2*i,Qt::AlignRight|Qt::AlignVCenter);
            grid->addWidget(box,0,2*i+1);
        }
        if(kind==13){auto n=new QLabel(tr("The values are normalized to a unit length when applied."));n->setWordWrap(true);form->addWidget(n);}
        form->addLayout(grid);
        if(kind==10){
            auto hdr=new QPushButton(tr("Edit as HDR Color..."));
            hdr->setAutoDefault(false);form->addWidget(hdr);
            auto available=[=]{
                bool valid=true;
                for(auto b:boxes)valid&=b->value()>=0;
                hdr->setEnabled(valid);
                hdr->setToolTip(valid?tr("Treat X, Y and Z as red, green and blue."):tr("HDR color components must be nonnegative."));
            };
            available();
            for(auto b:boxes)connect(b,&QDoubleSpinBox::valueChanged,&dlg,available);
            connect(hdr,&QPushButton::clicked,&dlg,[&]{
                double k=1;
                for(auto b:boxes)k=qMax(k,b->value());
                auto base=QColor::fromRgbF(boxes[0]->value()/k,boxes[1]->value()/k,boxes[2]->value()/k);
                ElementColors::ColorEditor picker(&dlg,base,tr("HDR Color"),false,k,boxes[0]->maximum());
                if(picker.exec()!=QDialog::Accepted)return;
                auto c=picker.baseColor();
                const double out[]={c.redF(),c.greenF(),c.blueF()},in[]={base.redF(),base.greenF(),base.blueF()};
                for(int i=0;i<3;++i){
                    double v=boxes[i]->value();
                    if(in[i]!=out[i])boxes[i]->setValue(out[i]*picker.resultPower());
                    else if(k!=picker.resultPower())boxes[i]->setValue(v/k*picker.resultPower());
                }
            });
        }
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        form->addWidget(buttons);
        connect(buttons,SIGNAL(accepted()),&dlg,SLOT(accept()));
        connect(buttons,SIGNAL(rejected()),&dlg,SLOT(reject()));
        if(dlg.exec()==QDialog::Accepted){
            QStringList parts;for(auto b:boxes)parts<<QString::number(b->value(),'g',9);
            submitField(key,parts.join(" "));
        }
    }

#include "element_color_rows.inl"
    void editFieldDialog(QTreeWidgetItem *item){
        FieldKey key;FieldChange current;
        // Binary data and the DmeFilmClip camera/scene picker have no
        // text value; they open their retail dialogs instead.
        if(!fieldFor(item,key,current)){openSpecialEditor(item);return;}
        pause();
        QString title=QString::fromUtf8(key.name);
        if(key.index>=0)title+=QString("[%1]").arg(key.index);
        if(current.kind()==4){submitField(key,current.value[0]?"false":"true");return;}
        if(current.kind()==8){
            auto rows=colorRows(item);
            if(rows.colors.size()>1){editColorRows(rows);return;}
            auto v=(const unsigned char*)current.value.constData();
            auto color=ElementColors::choose(QColor(v[0],v[1],v[2],v[3]),this,tr("Select Color - %1").arg(title));
            if(color.isValid())submitField(key,QString("%1 %2 %3 %4").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha()));
            return;
        }
        if(current.kind()==5){
            QDialog dlg(this);dlg.setWindowTitle(title);dlg.resize(430,215);
            QVBoxLayout form(&dlg);
            QPlainTextEdit text(fieldText(current));form.addWidget(&text);
            QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
            connect(&buttons,SIGNAL(accepted()),&dlg,SLOT(accept()));
            connect(&buttons,SIGNAL(rejected()),&dlg,SLOT(reject()));form.addWidget(&buttons);
            if(dlg.exec())submitField(key,text.toPlainText());
            return;
        }
        if(current.kind()==14){editMatrixField(item);return;}
        {int k=current.kind();
        if(k==2||k==3||k==7||k>=9){specializedValueDialog(key,current,title);return;}}
        elements->setCurrentItem(item);inspectValue();inspectedValue->setFocus();inspectedValue->selectAll();
    }

    bool createField(int owner,QByteArray name,int type,QString text){
        FieldKey key={{},name.trimmed(),-1};FieldChange value;value.type=type;value.added=true;
        if(!checkNewField(owner,key,type) || !parseField(text,value) || !validField(key,value) || !applyField(key,value))return false;
        history.push(new FieldCommand(key,FieldChange(),value));
        return true;
    }
    // Retail Add Attribute selects and scrolls to the created attribute.
    // Element and array attributes get this through arrayFocus/restoreArray;
    // primitive fields refresh the viewer and locate the row by owner+name.
    void selectCreatedField(int owner,const QByteArray &name){
        QTimer::singleShot(0,this,[this,owner,name]{
            refreshElements();
            for(QTreeWidgetItemIterator it(elements);*it;++it){
                auto row=*it;
                if(!row->data(0,HandleRole).isValid() || row->data(0,ArrayRole).isValid() ||
                   row->data(0,HandleRole).toInt()!=owner)continue;
                inspectBranch(row);
                for(int i=0;i<row->childCount();++i){
                    auto child=row->child(i);
                    if(rowLabel(child).toUtf8()!=name)continue;
                    if(child->isHidden())fieldFilter->clear();
                    for(auto p=child->parent();p;p=p->parent())p->setExpanded(true);
                    elements->setCurrentItem(child,0,QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
                    elements->scrollToItem(child,QAbstractItemView::PositionAtCenter);
                    return;
                }
                return;
            }
        });
    }
    // Retail AddAttribute accepts AT_VOID and AT_VOID_ARRAY. count<0 adds
    // one empty blob, otherwise an array of count empty blobs; both go
    // through the structural journal like createLink.
    QString createBinaryField(int owner,const QByteArray &name,int count){
        if(movie || openRequested || take || inGame || scriptRunning || shown!=s.frame)
            return tr("Wait for the current frame to finish loading.");
        FieldKey key={{},name.trimmed(),-1};
        // checkNewField has no binary schema: the int probe checks the name
        // and the owner, as createLink does for element attributes.
        if(!checkNewField(owner,key,2) || !originalOwner(key.guid))
            return tr("Enter an unused attribute name on an existing document element.");
        QByteArray before,after;int privateCount=0;
        auto error=renderSession(before,privateCount);if(!error.isEmpty())return error;
        if(before.size()+qint64(qMax(count,1))*4+key.name.size()+16>INT_MAX)
            return tr("The resulting session would be too large.");
        try{
            dmx::Document src(dmx::Bytes(before.begin(),before.end()));
            int id=Transfer::find(src,clipGuid(key.guid.constData()));
            if(src[id].find(key.name.constData()))return tr("This attribute already exists.");
            SessionFile::DmxWriter out;out.import(src,before);
            if(count<0)out.set(id,key.name,6,SessionFile::word(0));
            else out.set(id,key.name,20,SessionFile::word(count)+SessionFile::word(0).repeated(count));
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
        return commitArray(key,-1,tr("Add Attribute"),before,after);
    }
    // Retail OnAddAttribute (propeditor_addattr_r16.cpp:40-127): a
    // CQTabbedPopUpDialog (a Qt::Popup) under the selected row with the
    // "Add Attribute:" label, a combo of every attribute type (1..28) and
    // the name, which defaults to a unique newAttribute, newAttribute2, ...
    // x64 adds the initial value and array size fields below the retail rows.
    void addFieldDialog(int owner,int preset=-1,QPoint at={}){
        pause();
        QDialog dlg(this,at.isNull()?Qt::WindowFlags():Qt::WindowFlags(Qt::Popup));
        dlg.setWindowTitle(tr("Add Attribute"));
        QGridLayout grid(&dlg);grid.setColumnMinimumWidth(0,300);
        QLabel heading(tr("Add Attribute:"));grid.addWidget(&heading,0,0);
        QComboBox type;type.setEditable(false);
        for(int i=1;i<=28;++i)type.addItem(attributeTypeName(i),i);
        type.setMaxVisibleItems(type.count());
        type.setCurrentIndex(qMax(0,type.findData(preset>0?preset:1)));
        grid.addWidget(&type,1,0);
        QLineEdit name;grid.addWidget(&name,2,0);
        for(int i=1;i<10000;++i){
            QByteArray candidate=i==1?QByteArray("newAttribute"):"newAttribute"+QByteArray::number(i);
            FieldData existing={};
            if(!s.film || !QtScriptValue(s.film,owner,nullptr,candidate.constData(),-1,existing)){
                name.setText(QString::fromLatin1(candidate));break;
            }
        }
        name.selectAll();
        auto extras=new QFormLayout;grid.addLayout(extras,3,0);
        QLineEdit value;extras->addRow(tr("Initial value"),&value);
        QSpinBox size;size.setRange(0,1000000);size.setSuffix(tr(" items"));extras->addRow(tr("Array size"),&size);
        auto base=[&]{const int t=type.currentData().toInt();return t>14?t-14:t;};
        auto defaultValue=[](int kind)->QString{
            switch(kind){
            case 2:case 3:case 7:return QStringLiteral("0");
            case 4:return QStringLiteral("false");
            case 8:return QStringLiteral("255 255 255 255");
            case 9:return QStringLiteral("0 0");
            case 10:case 12:return QStringLiteral("0 0 0");
            case 11:return QStringLiteral("0 0 0 0");
            case 13:return QStringLiteral("0 0 0 1");
            case 14:return QStringLiteral("1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1");
            }
            return {};
        };
        auto enableValue=[&]{
            const bool array=type.currentData().toInt()>14;const int kind=base();
            size.setEnabled(array && kind!=1);
            value.setEnabled(kind!=1 && kind!=6 && (!array || size.value()>0));
            value.setPlaceholderText(kind==7?tr("Seconds"):kind==8?tr("Red green blue alpha, 0 to 255"):
                                     tr("Optional. Separate components with spaces."));
        };
        connect(&type,&QComboBox::currentIndexChanged,&dlg,enableValue);
        connect(&size,&QSpinBox::valueChanged,&dlg,enableValue);
        enableValue();
        QLabel error;error.setWordWrap(true);grid.addWidget(&error,4,0);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
        buttons.setOrientation(Qt::Horizontal);grid.addWidget(&buttons,5,0);
        connect(&buttons,SIGNAL(accepted()),&dlg,SLOT(accept()));
        connect(&buttons,SIGNAL(rejected()),&dlg,SLOT(reject()));
        name.setFocus();
        if(!at.isNull()){dlg.adjustSize();dlg.move(at);}
        while(dlg.exec()){
            const bool array=type.currentData().toInt()>14;const int kind=base();
            const QByteArray bytes=name.text().toUtf8();
            const QString initial=value.text().isEmpty()?defaultValue(kind):value.text();
            QString message;
            if(kind==1)message=createLink(owner,bytes,array);
            else if(kind==6)message=createBinaryField(owner,bytes,array?size.value():-1);
            else if(array)message=createArray(owner,bytes,kind,size.value(),initial);
            else if(createField(owner,bytes,kind,initial)){selectCreatedField(owner,bytes.trimmed());return;}
            else message=tr("Check the attribute name and initial value. New fields require an existing element in the original DMX.");
            if(message.isEmpty())return;
            error.setText(message);
        }
    }
