        // The retail properties panel keeps its function browser and the
        // selected DME element visible at the same time.
        QSplitter *propertySplit=nullptr;
        QTreeWidget *values=nullptr;
        QLineEdit *valueFilter=nullptr;
        std::unique_ptr<dmx::Document> working;
        int valueNode=-1;
        QByteArray previewSystem;
        // Qt::UserRole+1 holds the "intchoice particlefield*" list and
        // Qt::UserRole+2 its stored value (attributewidgetfactory.cpp:131).
        struct PropertyDelegate final:QStyledItemDelegate {
            using QStyledItemDelegate::QStyledItemDelegate;
            QWidget *createEditor(QWidget *owner,const QStyleOptionViewItem &option,const QModelIndex &index)const override{
                if(index.column()!=1 || index.data(Qt::UserRole).toInt()==4)return nullptr;
                if(int choice=index.data(Qt::UserRole+1).toInt()){
                    auto box=new QComboBox(owner);
                    for(const auto &entry:Editor::particleFieldChoices(choice,index.data(Qt::UserRole+2).toInt()))box->addItem(entry.first,entry.second);
                    return box;
                }
                return QStyledItemDelegate::createEditor(owner,option,index);
            }
            void setEditorData(QWidget *widget,const QModelIndex &index)const override{
                if(auto box=qobject_cast<QComboBox*>(widget);box && index.data(Qt::UserRole+1).toInt()){
                    box->setCurrentIndex(qMax(0,box->findData(index.data(Qt::UserRole+2).toInt())));return;
                }
                QStyledItemDelegate::setEditorData(widget,index);
            }
            void setModelData(QWidget *widget,QAbstractItemModel *model,const QModelIndex &index)const override{
                if(auto box=qobject_cast<QComboBox*>(widget);box && index.data(Qt::UserRole+1).toInt()){
                    model->setData(index,box->currentData().toInt(),Qt::UserRole+2);return;
                }
                QStyledItemDelegate::setModelData(widget,model,index);
            }
        };
        FieldChange propertyField(int node,const QByteArray &key)const{
            FieldChange field;
            const auto attr=(*working)[node].find(key.constData());
            field.type=attr->kind;
            field.value=attr->kind==5?ParticleDefs::raw(attr->strings.at(0)):
                data.mid(int(attr->data),fieldWidth(attr->kind));
            return field;
        }
        void displayValue(QTreeWidgetItem *item,const FieldChange &field){
            QSignalBlocker quiet(values);
            auto text=fieldText(field);
            item->setData(1,Qt::UserRole,field.kind());
            item->setToolTip(1,text);
            if(field.kind()==4)item->setCheckState(1,field.value.at(0)?Qt::Checked:Qt::Unchecked);
            else if(int choice=item->data(1,Qt::UserRole+1).toInt()){
                item->setData(1,Qt::UserRole+2,text.toInt());
                item->setText(1,Editor::particleFieldLabel(choice,text.toInt()));item->setToolTip(1,item->text(1));
            }else item->setText(1,text);
            if(item->data(1,Qt::UserRole+3).toInt())
                item->setToolTip(1,tr("%1\nDouble-click to browse, or press F2 to edit the path.").arg(text));
            if(item->data(1,Qt::UserRole+4).toInt())
                item->setToolTip(1,tr("%1\nDouble-click to pick a sheet sequence, or press F2 to edit the number.").arg(text));
            if(field.kind()==8){
                auto v=reinterpret_cast<const unsigned char*>(field.value.constData());
                item->setData(1,Qt::DecorationRole,QColor(v[0],v[1],v[2],v[3]));
                item->setToolTip(1,tr("%1\nDouble-click to choose a color, or press F2 to edit RGBA.").arg(text));
            }
        }
        void filterValues(){
            for(int i=0;i<values->topLevelItemCount();++i){
                auto item=values->topLevelItem(i);
                item->setHidden(!item->text(0).contains(valueFilter->text().trimmed(),Qt::CaseInsensitive));
            }
        }
        void populateValues(){
            QSignalBlocker quiet(values);
            auto items=props->selectedItems();
            if(items.size()>1){values->setEnabled(false);return;}
            values->clear();valueNode=-1;
            if(items.isEmpty() || !working || !items.first()->data(0,Qt::UserRole).isValid())return;
            valueNode=items.first()->data(0,Qt::UserRole).toInt();
            values->setEnabled(true);
            const auto &owner=(*working)[valueNode];
            const bool system=owner.type=="DmeParticleSystemDefinition";
            auto function=ParticleDefs::raw(owner.str("functionName"));
            if(function.isEmpty())function=ParticleDefs::raw(owner.name);
            // pet_sort_attributes defaults to 1: CElementPropertiesTree lists
            // the attributes by case-insensitive name (Q_stricmp).
            QVector<const dmx::Attr*> order;
            for(const auto &attr:(*working)[valueNode].attrs)order<<&attr;
            std::stable_sort(order.begin(),order.end(),[](const dmx::Attr *a,const dmx::Attr *b){
                return ParticleDefs::raw(a->name).compare(ParticleDefs::raw(b->name),Qt::CaseInsensitive)<0;
            });
            for(const auto *field:order){
                const auto &attr=*field;
                auto key=ParticleDefs::raw(attr.name),lower=key.toLower();
                if(lower=="preventnamebasedlookup" || lower=="functionname" || lower=="name" ||
                   (attr.kind!=5 && !fieldWidth(attr.kind)))continue;
                auto item=new QTreeWidgetItem(values,{QString::fromUtf8(key)});
                item->setData(0,Qt::UserRole,key);item->setToolTip(0,item->text(0));
                item->setFlags(item->flags()|(attr.kind==4?Qt::ItemIsUserCheckable:Qt::ItemIsEditable));
                if(attr.kind==2 && !system)item->setData(1,Qt::UserRole+1,Editor::particleFieldChoice(function,key));
                if(attr.kind==5)item->setData(1,Qt::UserRole+3,Editor::particleAssetHint(system,function,key));
                if(attr.kind==2)item->setData(1,Qt::UserRole+4,Editor::particleSheetHint(system,function,key));
                displayValue(item,propertyField(valueNode,key));
            }
            filterValues();
        }
        // CAttributeSheetSequencePickerPanel::UpdateSheetPanel: the element's
        // own "material", or that of the definition listing it as an initializer.
        QString sheetMaterial()const{
            if(valueNode<0 || !working)return {};
            int owner=valueNode;
            if((*working)[owner].type!="DmeParticleSystemDefinition"){
                owner=-1;
                for(int i=0;i<int(working->nodes.size()) && owner<0;++i)
                    if((*working)[i].type=="DmeParticleSystemDefinition")
                        for(int r:(*working)[i].refs("initializers"))if(r==valueNode){owner=i;break;}
            }
            return owner<0?QString():QString::fromUtf8(ParticleDefs::raw((*working)[owner].str("material")));
        }
        void applyValue(const QByteArray &bytes,int node,const QByteArray &key){
            auto graph=std::make_unique<dmx::Document>(dmx::Bytes(bytes.begin(),bytes.end()));
            working=std::move(graph);data=bytes;
            if(node==valueNode)for(int i=0;i<values->topLevelItemCount();++i){
                auto item=values->topLevelItem(i);
                if(item->data(0,Qt::UserRole).toByteArray()==key)displayValue(item,propertyField(node,key));
            }
            status->setText(tr("Updated %1").arg(QString::fromUtf8(key)));
            if(showSnapshots->isChecked())
                for(int i=0;i<systems->count();++i){systems->item(i)->setIcon({});systems->item(i)->setData(Qt::UserRole+1,{});}
            refreshPreview(true);
        }
        struct PropertyChange final:QUndoCommand {
            PetTool *tool;QByteArray before,after,key;int node;
            PropertyChange(PetTool *t,int n,QByteArray field,QByteArray next):
                QUndoCommand(tr("Edit %1").arg(QString::fromUtf8(field))),tool(t),
                before(t->data),after(next),key(field),node(n){}
            void redo()override{tool->applyValue(after,node,key);}
            void undo()override{tool->applyValue(before,node,key);}
        };
        void changeValue(QTreeWidgetItem *item,int column){
            if(column!=1 || valueNode<0 || !working || !values->isEnabled())return;
            auto key=item->data(0,Qt::UserRole).toByteArray();
            auto original=propertyField(valueNode,key),field=original;
            auto text=field.kind()==4?(item->checkState(1)==Qt::Checked?QStringLiteral("true"):QStringLiteral("false")):
                      item->data(1,Qt::UserRole+1).toInt()?QString::number(item->data(1,Qt::UserRole+2).toInt()):item->text(1);
            if(text==fieldText(original))return;
            if(!editor->parseParticleValue(key,text,field)){
                displayValue(item,original);
                status->setText(tr("Invalid value for %1. Kept %2.").arg(item->text(0),fieldText(original)));
                return;
            }
            if(field.value==original.value){displayValue(item,original);return;}
            if(!attempt([&]{
                SessionFile::DmxWriter out;out.import(*working,data);
                out.replaceField(*working,valueNode,key.constData(),field.type,field.kind()==5?out.text(field.value):field.value);
                auto next=out.encode("pcf 2");
                dmx::Document check(dmx::Bytes(next.begin(),next.end()));PetFile::check(check);
                undo.push(new PropertyChange(this,valueNode,key,next));
            }))displayValue(item,original);
        }
        void setupPropertyPane(QVBoxLayout *layout){
            propertySplit=new QSplitter(Qt::Horizontal);layout->addWidget(propertySplit,1);
            propertySplit->addWidget(props);
            auto pane=new QWidget;auto column=new QVBoxLayout(pane);
            column->setContentsMargins(0,0,0,0);column->setSpacing(2);
            valueFilter=new QLineEdit;valueFilter->setPlaceholderText(tr("Filter properties"));valueFilter->setClearButtonEnabled(true);
            column->addWidget(valueFilter);
            values=new QTreeWidget;column->addWidget(values,1);
            values->setObjectName("ParticlePropertyValues");
            values->setHeaderLabels({tr("Property"),tr("Value")});
            values->setTextElideMode(Qt::ElideMiddle);values->setRootIsDecorated(false);values->setAlternatingRowColors(true);
            values->setItemDelegate(new PropertyDelegate(values));values->setColumnWidth(0,110);
            values->setEditTriggers(QAbstractItemView::EditKeyPressed);
            values->setMinimumWidth(120);props->setMinimumWidth(90);valueFilter->setMinimumWidth(0);
            propertySplit->addWidget(pane);
            connect(props,&QTreeWidget::itemSelectionChanged,this,[this]{populateValues();});
            connect(valueFilter,&QLineEdit::textChanged,this,[this]{filterValues();});
            connect(values,&QTreeWidget::itemChanged,this,[this](QTreeWidgetItem *item,int col){changeValue(item,col);});
            connect(values,&QTreeWidget::itemDoubleClicked,this,[this](QTreeWidgetItem *item,int column){
                if(column!=1)return;
                if(item->data(1,Qt::UserRole).toInt()==8){
                    auto initial=item->data(1,Qt::DecorationRole).value<QColor>();
                    auto color=QColorDialog::getColor(initial,this,tr("Particle Color"),
                        QColorDialog::ShowAlphaChannel|QColorDialog::DontUseNativeDialog);
                    if(color.isValid())item->setText(1,QString("%1 %2 %3 %4").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha()));
                }else if(int asset=item->data(1,Qt::UserRole+3).toInt()){
                    // CAttributeVmtPickerPanel / CAttributeMDLPickerPanel.
                    auto value=editor->pickParticleAsset(this,asset,item->text(1));
                    if(value.isEmpty())return;
                    const int node=valueNode;
                    item->setText(1,value);
                    // OnAssetSelected auto-sets the sheet sequences, each as
                    // its own undo step.
                    if(asset!=Editor::ParticleMaterialAsset || node!=valueNode || !working ||
                       (*working)[node].type!="DmeParticleSystemDefinition" ||
                       fieldText(propertyField(node,item->data(0,Qt::UserRole).toByteArray()))!=value || // rejected edit reverted the row
                       !Editor::particleMaterialHasSheet(value))return;
                    for(const char *key:{"sequence_number","sequence_number 1"})
                        for(int i=0;i<values->topLevelItemCount();++i){
                            auto row=values->topLevelItem(i);
                            if(row->data(0,Qt::UserRole).toByteArray()==key){row->setText(1,"0");break;}
                        }
                }else if(int sheet=item->data(1,Qt::UserRole+4).toInt()){
                    // CAttributeSheetSequencePickerPanel's sequence menu.
                    const auto box=values->visualItemRect(item);
                    const QPoint below(values->columnViewportPosition(1),box.bottom()+1);
                    const int picked=editor->pickParticleSheetSequence(this,values->viewport()->mapToGlobal(below),
                                                                       sheetMaterial(),sheet==Editor::ParticleSheetSecond);
                    if(picked>=0)item->setText(1,QString::number(picked));
                }else if(item->data(1,Qt::UserRole).toInt()!=4)values->editItem(item,1);
            });
        }
