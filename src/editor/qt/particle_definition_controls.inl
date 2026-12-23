    static bool parseParticleValue(const QByteArray &name,const QString &text,FieldChange &field){
        FieldKey key={{},name};
        if(!parseField(text,field) || !validField(key,field))return false;
        if(name=="max_particles")return text.toInt()>0 && text.toInt()<=5000;
        if(name=="initial_particles")return text.toInt()>=0 && text.toInt()<=5000;
        return field.kind()!=5 || field.value.size()<=1023;
    }
#include "particle_function_picker.inl"
#include "particle_field_choices.inl"
    // CParticleSystemPropertiesPanel::OnCopy keeps functions or System
    // Properties on one clipboard. Shared by every definition dialog.
    struct ParticleFunctionClip {QByteArray group,bytes;QString title;QMap<QByteArray,QString> values;};
    QVector<ParticleFunctionClip> particleFunctionClipboard;
    QMap<QByteArray,QString> particleSystemClipboard;
    void instanceParticle(const QString &id){
        auto p=particles.value(id);
        if(p.shot!=s.shotId || !ParticleDefs::get(id).bytes.isEmpty())return;
        try{
            auto value=ParticleDefs::snapshot(p.type);
            history.push(new ParticleDefs::Change(id,value));
            statusBar()->showMessage(tr("Instanced %1. Right-click the set to edit its definition.").arg(value.name),5000);
        }catch(const std::exception &ex){QMessageBox::warning(this,tr("Instance Particle System"),utf(ex.what()));}
    }
    // Ignores wheel events on an unfocused combo so they scroll the page.
    struct ParticleComboWheelGuard:QObject{
        using QObject::QObject;
        bool eventFilter(QObject *watched,QEvent *event) override{
            if(event->type()==QEvent::Wheel){
                auto widget=qobject_cast<QWidget*>(watched);
                if(widget && !widget->hasFocus()){event->ignore();return true;}
            }
            return QObject::eventFilter(watched,event);
        }
    };
    void editDefinition(const QString &id,int root,QByteArray *pcf=nullptr,int selectedNode=-1,QWidget *owner=nullptr,bool addNow=false,QByteArray addGroup={},
                        std::function<bool(const QByteArray&)> onApply={}){
        using namespace ParticleDefs;
        auto value=ParticleDefs::get(id);
        if(pcf)value.bytes=*pcf;
        if(value.bytes.isEmpty())return;
        pause();
        try{
            dmx::Document src(dmx::Bytes(value.bytes.begin(),value.bytes.end()));
            auto &definition=src[root];
            if(definition.type!="DmeParticleSystemDefinition")return;
            QDialog dialog(owner?owner:this);
            dialog.setWindowTitle(tr("Edit Particle System Definition - %1").arg(QString::fromUtf8(raw(definition.name))));
            dialog.resize(850,720);
            QVBoxLayout layout(&dialog);
            // CParticleSystemDmePanel (particlesystempropertiespanel.cpp:1283-1307)
            // puts the live preview above the properties. It follows edits
            // after a short pause, and Apply.
            QSplitter outer(Qt::Vertical);
            auto previewPane=new QWidget(&outer);
            auto previewBox=new QVBoxLayout(previewPane);
            previewBox->setContentsMargins(0,0,0,0);previewBox->setSpacing(2);
            auto preview=new PetPreview(previewPane);
            preview->setMinimumSize(200,120);previewBox->addWidget(preview,1);
            auto previewRow=new QHBoxLayout;previewBox->addLayout(previewRow);
            auto previewPlay=new QPushButton(tr("Pause"),previewPane);
            previewPlay->setAutoDefault(false);previewRow->addWidget(previewPlay);
            auto previewScrub=new QSlider(Qt::Horizontal,previewPane);
            previewScrub->setRange(0,5000);previewScrub->setToolTip(tr("Simulation time, first five seconds"));
            previewRow->addWidget(previewScrub,1);
            auto previewGrid=new QCheckBox(tr("Grid"),previewPane);previewRow->addWidget(previewGrid);
            QTimer previewClock,previewDelay;
            previewDelay.setSingleShot(true);previewDelay.setInterval(350);
            QSplitter split;
            auto list=new QListWidget(&split);
            list->setAlternatingRowColors(true);
            auto pages=new QStackedWidget(&split);
            split.setStretchFactor(1,1);split.setSizes(QList<int>()<<290<<540);
            outer.addWidget(previewPane);outer.addWidget(&split);
            outer.setStretchFactor(1,1);outer.setSizes(QList<int>()<<250<<420);
            layout.addWidget(&outer);
            connect(list,&QListWidget::currentRowChanged,&dialog,[=](int row){
                auto item=list->item(row);
                if(item)pages->setCurrentIndex(item->data(Qt::UserRole).toInt());
            });
            struct Input{
                int node,page,templateIndex;
                QByteArray key;
                FieldChange field;
                QLineEdit *line;
                QCheckBox *check;
                QScrollArea *scroll;
                QComboBox *combo;
            };
            QVector<Input> fields;
            auto textOf=[](const Input &input)->QString{
                if(input.combo)return QString::number(input.combo->currentData().toInt());
                if(input.line)return input.line->text();
                return input.check->isChecked()?"true":"false";
            };
            auto setTextOf=[](const Input &input,const QString &text){
                if(input.combo){
                    int at=input.combo->findData(text.toInt());
                    if(at>=0)input.combo->setCurrentIndex(at);
                }else if(input.line)input.line->setText(text);
                else input.check->setChecked(text=="true");
            };
            std::vector<QByteArray> templateBytes;
            QMap<int,int> localChildren;
            std::vector<std::unique_ptr<dmx::Document>> templates;
            auto page=[&](int index,const QString &title,const QByteArray &group,int templateIndex=-1){
                const auto &source=templateIndex<0?src:*templates.at(templateIndex);
                const auto &data=templateIndex<0?value.bytes:templateBytes.at(templateIndex);
                const auto &node=source[index];
                auto item=new QListWidgetItem(title,list);
                item->setToolTip(title);
                auto scroll=new QScrollArea;
                scroll->setWidgetResizable(true);
                int number=pages->addWidget(scroll);
                item->setData(Qt::UserRole,number);
                item->setData(Qt::UserRole+1,group);
                item->setData(Qt::UserRole+2,index);
                item->setData(Qt::UserRole+4,templateIndex);
                auto body=new QWidget;
                auto form=new QFormLayout(body);
                form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
                form->setRowWrapPolicy(QFormLayout::WrapLongRows);
                const bool system=group.isEmpty();
                auto function=raw(node.str("functionName"));
                if(function.isEmpty())function=raw(node.name);
                for(const auto &a:node.attrs){
                    auto key=raw(a.name);
                    if(key.toLower()=="preventnamebasedlookup" || key.toLower()=="functionname" ||
                       (a.kind!=5 && !fieldWidth(a.kind)))continue;
                    Input input={index,number,templateIndex,key,{},nullptr,nullptr,scroll,nullptr};
                    auto &field=input.field;field.type=a.kind;
                    field.value=a.kind==5?raw(a.strings.at(0)):data.mid(int(a.data),fieldWidth(a.kind));
                    auto label=new QLabel(QString::fromUtf8(key));label->setTextFormat(Qt::PlainText);
                    const int choice=a.kind==2 && !system?particleFieldChoice(function,key):NoFieldChoice;
                    const int asset=a.kind==5?particleAssetHint(system,function,key):NoParticleAsset;
                    const int sheetView=a.kind==2?particleSheetHint(system,function,key):NoParticleSheet;
                    if(a.kind==4){
                        input.check=new QCheckBox;
                        input.check->setChecked(field.value.at(0)!=0);
                        connect(input.check,&QCheckBox::toggled,&previewDelay,[&previewDelay]{previewDelay.start();});
                        form->addRow(label,input.check);
                    }else if(choice!=NoFieldChoice){
                        // attributewidgetfactory.cpp:131 "intchoice" combo.
                        input.combo=new QComboBox;
                        const int current=fieldText(field).toInt();
                        for(const auto &entry:particleFieldChoices(choice,current))input.combo->addItem(entry.first,entry.second);
                        input.combo->setCurrentIndex(qMax(0,input.combo->findData(current)));
                        input.combo->setMinimumWidth(145);
                        // The page scrolls; a passing wheel must not change the field.
                        input.combo->setFocusPolicy(Qt::StrongFocus);
                        input.combo->installEventFilter(new ParticleComboWheelGuard(input.combo));
                        connect(input.combo,&QComboBox::currentIndexChanged,&previewDelay,[&previewDelay]{previewDelay.start();});
                        form->addRow(label,input.combo);
                    }else{
                        input.line=new QLineEdit(fieldText(field));
                        input.line->setMinimumWidth(145);
                        connect(input.line,&QLineEdit::textChanged,&previewDelay,[&previewDelay]{previewDelay.start();});
                        if(a.kind==10)input.line->setToolTip(tr("Three space-separated components"));
                        if(a.kind==8 || asset!=NoParticleAsset || sheetView!=NoParticleSheet){
                            auto cell=new QWidget;auto row=new QHBoxLayout(cell);
                            row->setContentsMargins(0,0,0,0);row->setSpacing(2);row->addWidget(input.line,1);
                            auto button=new QToolButton;row->addWidget(button);
                            auto line=input.line;
                            if(a.kind==8){
                                // CAttributeColorPickerPanel (attributewidgetfactory.cpp:170).
                                line->setToolTip(tr("Red green blue alpha, each from 0 to 255"));
                                button->setToolTip(tr("Choose a color"));
                                auto swatch=[line,button]{
                                    auto parts=line->text().split(QRegularExpression("[,\\s]+"),Qt::SkipEmptyParts);
                                    QPixmap pixmap(14,14);pixmap.fill(Qt::transparent);
                                    if(parts.size()==4)pixmap.fill(QColor(parts.at(0).toInt(),parts.at(1).toInt(),parts.at(2).toInt()));
                                    button->setIcon(QIcon(pixmap));
                                };
                                swatch();
                                connect(line,&QLineEdit::textChanged,button,swatch);
                                connect(button,&QToolButton::clicked,button,[this,line,button]{
                                    auto parts=line->text().split(QRegularExpression("[,\\s]+"),Qt::SkipEmptyParts);
                                    QColor initial(255,255,255,255);
                                    if(parts.size()==4)initial=QColor(qBound(0,parts.at(0).toInt(),255),qBound(0,parts.at(1).toInt(),255),
                                                                      qBound(0,parts.at(2).toInt(),255),qBound(0,parts.at(3).toInt(),255));
                                    auto color=QColorDialog::getColor(initial,button->window(),tr("Particle Color"),
                                        QColorDialog::ShowAlphaChannel|QColorDialog::DontUseNativeDialog);
                                    if(color.isValid())line->setText(QString("%1 %2 %3 %4").arg(color.red()).arg(color.green()).arg(color.blue()).arg(color.alpha()));
                                });
                            }else if(sheetView!=NoParticleSheet){
                                // CAttributeSheetSequencePickerPanel: a "seq" (or
                                // "sq2") menu button showing the sheet of the
                                // definition's material (UpdateSheetPanel).
                                button->setObjectName("SequenceSelection");
                                button->setText(sheetView==ParticleSheetSecond?QStringLiteral("sq2"):QStringLiteral("seq"));
                                button->setToolTip(tr("Select a sheet sequence"));
                                connect(button,&QToolButton::clicked,button,[this,line,button,sheetView,root,&fields,textOf]{
                                    QString material;
                                    for(const auto &other:fields)
                                        if(other.templateIndex<0 && other.node==root && other.key=="material"){material=textOf(other);break;}
                                    const int picked=pickParticleSheetSequence(button,button->mapToGlobal(QPoint(0,button->height())),
                                                                               material,sheetView==ParticleSheetSecond);
                                    if(picked>=0)line->setText(QString::number(picked));
                                });
                            }else{
                                button->setText("...");
                                button->setToolTip(asset==ParticleMaterialAsset?tr("Select .VMT file"):tr("Select .MDL file"));
                                connect(button,&QToolButton::clicked,button,[this,line,button,asset,system,number,&fields,setTextOf]{
                                    auto value=pickParticleAsset(button->window(),asset,line->text());
                                    if(value.isEmpty())return;
                                    line->setText(value);
                                    // OnAssetSelected auto-sets the sheet sequences.
                                    if(asset==ParticleMaterialAsset && system && particleMaterialHasSheet(value))
                                        for(const auto &other:fields)
                                            if(other.page==number && (other.key=="sequence_number" || other.key=="sequence_number 1"))setTextOf(other,"0");
                                });
                            }
                            form->addRow(label,cell);
                        }else form->addRow(label,input.line);
                    }
                    fields.append(input);
                }
                if(!form->rowCount())form->addRow(new QLabel(tr("This operator has no editable values.")));
                scroll->setWidget(body);
                return item;
            };
            QMap<QByteArray,QVector<int>> originalOrder;
            QSet<QByteArray> lockedGroups;
            page(root,tr("System Properties"),{});
            for(const char *group:{"renderers","operators","initializers","emitters","forces","constraints","children"}){
                originalOrder[group];
                QString section=utf(group);
                section[0]=section.at(0).toUpper();
                for(int index:definition.refs(group)){
                    originalOrder[group]<<index;
                    if(index<0){lockedGroups.insert(group);continue;}
                    auto &op=src[index];
                    QString name=QString::fromUtf8(raw(op.name));
                    if(name.isEmpty())name=QString::fromUtf8(raw(op.str("functionName")));
                    page(index,section+" / "+name,group);
                }
            }
            list->setCurrentRow(0);
            for(int i=1;i<list->count();++i)if(list->item(i)->data(Qt::UserRole+2).toInt()==selectedNode)list->setCurrentRow(i);
            QHBoxLayout orderButtons;
            QPushButton add(tr("Add...")),up(tr("Move Up")),down(tr("Move Down")),duplicate(tr("Duplicate")),remove(tr("Remove"));
            orderButtons.addWidget(&add);orderButtons.addWidget(&up);orderButtons.addWidget(&down);orderButtons.addWidget(&duplicate);orderButtons.addWidget(&remove);
            orderButtons.addStretch();layout.addLayout(&orderButtons);
            const QByteArray groups[]={"renderers","operators","initializers","emitters","forces","constraints","children"};
            const int types[]={0,1,2,3,5,6,-1};
            const QStringList labels={tr("Renderer"),tr("Operator"),tr("Initializer"),tr("Emitter"),tr("Force"),tr("Constraint"),tr("Child Effect")};
            // New rows go after the last row of their group.
            auto placeItem=[&](QListWidgetItem *item,int kind){
                int row=list->count()-1;
                for(int i=1;i<list->count()-1;++i){
                    auto other=list->item(i)->data(Qt::UserRole+1).toByteArray();
                    int otherOrder=7;
                    for(int j=0;j<7;++j)if(other==groups[j]){otherOrder=j;break;}
                    if(otherOrder>kind){row=i;break;}
                }
                list->takeItem(list->row(item));list->insertItem(row,item);list->setCurrentItem(item);
            };
            connect(&add,&QPushButton::clicked,&dialog,[&]{
                bool ok=false;
                QString category;
                for(int i=0;i<labels.size();++i)if(addGroup==groups[i]){category=labels[i];ok=true;break;}
                addGroup.clear();
                if(!ok)category=QInputDialog::getItem(&dialog,tr("Add Particle Operator"),tr("Category"),labels,0,false,&ok);
                if(!ok)return;
                int kind=labels.indexOf(category);if(kind<0 || lockedGroups.contains(groups[kind]))return;
                QString chosen;
                QByteArray data;
                if(types[kind]<0 && pcf){
                    // A PCF child links to an existing public system in this
                    // document. Never embed a session-private snapshot here.
                    // CParticleChildrenPickerFrame::RefreshChildrenList keeps
                    // each element, naming blank ones "<no name>".
                    QVector<QPair<QString,int>> candidates;
                    for(int candidate:src[0].refs(PetFile::listKey)){
                        if(candidate<0)continue;
                        QVector<int> todo{candidate};QSet<int> seen;
                        while(!todo.isEmpty()){
                            int n=todo.takeLast();
                            if(n<0 || seen.contains(n))continue;
                            seen.insert(n);
                            for(auto &a:src[n].attrs)for(int r:a.refs)todo.append(r);
                        }
                        if(!seen.contains(root))candidates.append(qMakePair(PetFile::name(src[candidate]),candidate));
                    }
                    if(candidates.isEmpty()){
                        QMessageBox::information(&dialog,tr("Add Child Effect"),tr("Create another system in this file first. Child links cannot form cycles."));return;
                    }
                    FunctionCatalog catalog;
                    for(int i=0;i<candidates.size();++i){
                        auto label=candidates.at(i).first;
                        if(label.isEmpty())label=tr("<no name>");
                        catalog.entries.append(FunctionCatalog::Entry{label,i,0});
                    }
                    int pickedIndex=-1;
                    chosen=pickParticleFunction(&dialog,std::move(catalog),category,{},true,&pickedIndex);
                    if(chosen.isEmpty() || pickedIndex<0 || pickedIndex>=candidates.size())return;
                    const auto target=candidates.at(pickedIndex);
                    chosen=target.first;
                    DmxWriter wrapper;int ref=wrapper.add("DmeParticleChild",chosen.toUtf8());
                    wrapper.set(ref,"child",1,word(-1));wrapper.set(ref,"delay",3,real(0.f));wrapper.set(ref,"end cap effect",4,flag(false));
                    data=wrapper.encode("dmx 1");
                    localChildren.insert(int(templates.size()),target.second);
                }else if(types[kind]<0){
                    if(!particleCatalog || !client){QMessageBox::warning(&dialog,tr("Add Child Effect"),tr("The particle catalog is unavailable."));return;}
                    NewParticle selected;
                    ParticleDefs::Definition picked;
                    if(!pickEffect(selected,picked))return;
                    chosen=selected.type;
                    try{
                        auto child=picked.bytes.isEmpty()?ParticleDefs::snapshot(chosen):picked;
                        dmx::Document source(dmx::Bytes(child.bytes.begin(),child.bytes.end()));
                        DmxWriter wrapper;int ref=wrapper.add("DmeParticleChild",chosen.toUtf8());
                        int target=ParticleDefs::append(wrapper,source,child.bytes,0);
                        wrapper.set(ref,"name",5,wrapper.text(chosen.toUtf8()));
                        wrapper.set(ref,"child",1,word(target));
                        wrapper.set(ref,"delay",3,real(0.f));wrapper.set(ref,"end cap effect",4,flag(false));
                        data=wrapper.encode("dmx 1");
                    }catch(const std::exception &ex){QMessageBox::warning(&dialog,tr("Add Child Effect"),utf(ex.what()));return;}
                }else{
                    if(!factories){QMessageBox::warning(&dialog,tr("Add Particle Operator"),tr("The particle factory catalog is unavailable."));return;}
                    FunctionCatalog catalog;catalog.load(types[kind]);
                    QSet<QString> used;
                    // Read the working list, including uncommitted inserts and
                    // removals. A renamed function retains its factory identity.
                    for(int i=1;i<list->count();++i){
                        auto row=list->item(i);
                        if(row->data(Qt::UserRole+1).toByteArray()!=groups[kind])continue;
                        int t=row->data(Qt::UserRole+4).toInt();
                        const auto &graph=t<0?src:*templates.at(t);
                        auto &node=graph[row->data(Qt::UserRole+2).toInt()];
                        auto name=raw(node.str("functionName"));
                        if(name.isEmpty())name=raw(node.name);
                        used.insert(QString::fromUtf8(name).toCaseFolded());
                    }
                    chosen=pickParticleFunction(&dialog,std::move(catalog),category,used);
                    if(chosen.isEmpty())return;
                    auto name=chosen.toUtf8();
                    if(!factories->Default(types[kind],name.constData(),&data,[](void *ctx,const void *bytes,int size){
                        if(bytes && size>0 && size<16*1024*1024)*static_cast<QByteArray*>(ctx)=QByteArray(static_cast<const char*>(bytes),size);
                    }) || data.isEmpty()){
                        QMessageBox::warning(&dialog,tr("Add Particle Operator"),tr("The runtime could not create default settings for %1.").arg(chosen));return;
                    }
                }
                try{
                    auto graph=std::make_unique<dmx::Document>(dmx::Bytes(data.begin(),data.end()));
                    if(graph->nodes.empty() || (*graph)[0].type!=(types[kind]<0?"DmeParticleChild":"DmeParticleOperator"))throw std::runtime_error("Invalid particle entry.");
                    int t=int(templates.size());templateBytes.push_back(data);templates.push_back(std::move(graph));
                    placeItem(page(0,category+" / "+chosen,groups[kind],t),kind);
                }catch(const std::exception &ex){QMessageBox::warning(&dialog,tr("Add Particle Operator"),utf(ex.what()));}
            });
            auto move=[&](int delta){
                int row=list->currentRow(),next=row+delta;
                auto item=list->item(row),other=list->item(next);
                if(!item || !other)return;
                auto group=item->data(Qt::UserRole+1).toByteArray();
                if(group.isEmpty() || lockedGroups.contains(group) || other->data(Qt::UserRole+1).toByteArray()!=group)return;
                item=list->takeItem(row);list->insertItem(next,item);list->setCurrentItem(item);
            };
            connect(&up,&QPushButton::clicked,&dialog,[&]{move(-1);});
            connect(&down,&QPushButton::clicked,&dialog,[&]{move(1);});
            connect(&duplicate,&QPushButton::clicked,&dialog,[&]{
                auto item=list->currentItem();if(!item)return;
                auto group=item->data(Qt::UserRole+1).toByteArray();
                if(group.isEmpty() || lockedGroups.contains(group))return;
                int row=list->currentRow(),sourcePage=item->data(Qt::UserRole).toInt();
                QMap<QByteArray,QString> values;
                for(const auto &input:fields)if(input.page==sourcePage)values[input.key]=textOf(input);
                auto copy=page(item->data(Qt::UserRole+2).toInt(),item->text()+tr(" (copy)"),group,item->data(Qt::UserRole+4).toInt());
                copy->setData(Qt::UserRole+3,true);
                copy->setData(Qt::UserRole+5,item->data(Qt::UserRole+5));
                int copyPage=copy->data(Qt::UserRole).toInt();
                for(auto &input:fields)if(input.page==copyPage && values.contains(input.key))setTextOf(input,values.value(input.key));
                list->takeItem(list->row(copy));list->insertItem(row+1,copy);list->setCurrentItem(copy);
            });
            connect(&remove,&QPushButton::clicked,&dialog,[&]{
                auto item=list->currentItem();if(!item)return;
                auto group=item->data(Qt::UserRole+1).toByteArray();
                if(group.isEmpty() || lockedGroups.contains(group))return;
                delete list->takeItem(list->currentRow());
            });
            QLabel note(pcf?tr("Changes apply to the working particle file. Save it to write the changes."):tr("Changes apply to this instance in the session. The source PCF stays unchanged."));
            note.setTextFormat(Qt::PlainText);note.setWordWrap(true);
            // CParticleSystemPropertiesPanel::OnRename (particlesystempropertiespanel
            // :913-939): InputDialog "Rename Particle Function". The new
            // element name is written when the changes are applied.
            auto renameRow=[&]{
                auto item=list->currentItem();if(!item)return;
                auto group=item->data(Qt::UserRole+1).toByteArray();
                if(group.isEmpty() || lockedGroups.contains(group))return;
                bool ok=false;
                auto name=QInputDialog::getText(&dialog,tr("Rename Particle Function"),tr("Enter new name of particle function"),
                    QLineEdit::Normal,item->text().section(" / ",1),&ok).trimmed();
                if(!ok || name.isEmpty() || name.contains(QChar(0)))return;
                item->setData(Qt::UserRole+5,name.toUtf8());
                item->setText(item->text().section(" / ",0,0)+" / "+name);item->setToolTip(item->text());
            };
            auto valuesOf=[&](int pageId){
                QMap<QByteArray,QString> values;
                for(const auto &input:fields)if(input.page==pageId)values[input.key]=textOf(input);
                return values;
            };
            // OnCopy (:1085-1124) copies the selected function, or the System
            // Properties. Child effects stay with their definition.
            auto copyRow=[&]{
                auto item=list->currentItem();if(!item)return;
                auto group=item->data(Qt::UserRole+1).toByteArray();
                const int pageId=item->data(Qt::UserRole).toInt();
                if(group.isEmpty()){
                    particleSystemClipboard=valuesOf(pageId);particleFunctionClipboard.clear();
                    note.setText(tr("Copied System Properties"));return;
                }
                if(group=="children")return;
                try{
                    const int t=item->data(Qt::UserRole+4).toInt();
                    const auto &graph=t<0?src:*templates.at(t);
                    const auto &bytes=t<0?value.bytes:templateBytes.at(t);
                    DmxWriter copy;QMap<int,int> indices;
                    int node=copyNode(copy,graph,bytes,item->data(Qt::UserRole+2).toInt(),indices,1);
                    auto renamed=item->data(Qt::UserRole+5);
                    if(renamed.isValid())copy.rename(node,renamed.toByteArray());
                    ParticleFunctionClip clip{group,copy.encode("dmx 1"),item->text().section(" / ",1),valuesOf(pageId)};
                    particleFunctionClipboard={clip};particleSystemClipboard.clear();
                    note.setText(tr("Copied 1 function(s)"));
                }catch(const std::exception &ex){QMessageBox::warning(&dialog,tr("Copy Functions"),utf(ex.what()));}
            };
            // CParticleSystemDmeFrame::OnPaste (:1343-1376) adds a copy of each
            // operator. Pasted System Properties fill the matching fields.
            auto pasteRows=[&]{
                if(particleFunctionClipboard.isEmpty()){
                    if(particleSystemClipboard.isEmpty() || !list->count())return;
                    const int pageId=list->item(0)->data(Qt::UserRole).toInt();
                    for(const auto &input:fields)
                        if(input.page==pageId && particleSystemClipboard.contains(input.key))setTextOf(input,particleSystemClipboard.value(input.key));
                    list->setCurrentRow(0);return;
                }
                try{
                    for(const auto &clip:particleFunctionClipboard){
                        int kind=-1;
                        for(int j=0;j<6;++j)if(clip.group==groups[j]){kind=j;break;}
                        if(kind<0 || lockedGroups.contains(clip.group))continue;
                        auto graph=std::make_unique<dmx::Document>(dmx::Bytes(clip.bytes.begin(),clip.bytes.end()));
                        if(graph->nodes.empty() || (*graph)[0].type!="DmeParticleOperator")throw std::runtime_error("Invalid particle entry.");
                        int t=int(templates.size());templateBytes.push_back(clip.bytes);templates.push_back(std::move(graph));
                        auto item=page(0,labels.at(kind)+" / "+clip.title,clip.group,t);
                        const int pageId=item->data(Qt::UserRole).toInt();
                        for(const auto &input:fields)if(input.page==pageId && clip.values.contains(input.key))setTextOf(input,clip.values.value(input.key));
                        placeItem(item,kind);
                    }
                }catch(const std::exception &ex){QMessageBox::warning(&dialog,tr("Paste Functions"),utf(ex.what()));}
            };
            auto bind=[&](QKeySequence sequence,std::function<void()> action){
                auto key=new QShortcut(sequence,list);key->setContext(Qt::WidgetShortcut);key->setAutoRepeat(false);
                connect(key,&QShortcut::activated,&dialog,action);
            };
            bind(QKeySequence(Qt::Key_F2),renameRow);
            bind(QKeySequence(QKeySequence::Copy),copyRow);
            bind(QKeySequence(QKeySequence::Paste),pasteRows);
            bind(QKeySequence(Qt::Key_Delete),[&]{remove.click();});
            list->setContextMenuPolicy(Qt::CustomContextMenu);
            connect(list,&QWidget::customContextMenuRequested,&dialog,[&](QPoint point){
                if(auto hit=list->itemAt(point))list->setCurrentItem(hit);
                auto item=list->currentItem();
                const auto group=item?item->data(Qt::UserRole+1).toByteArray():QByteArray();
                const bool function=item && !group.isEmpty(),editable=function && !lockedGroups.contains(group);
                const bool systemRow=item && group.isEmpty();
                // CParticleSystemPropertiesPanel::OnOpenContextMenu (:1032-1063):
                // Remove | Copy Functions, Paste Functions | Add..., Rename... |
                // Move Up, Move Down. x64 items follow the retail block.
                QMenu menu(&dialog);
                menu.addAction(tr("Remove\tDel"),&dialog,[&]{remove.click();})->setEnabled(editable);
                menu.addSeparator();
                menu.addAction(systemRow?tr("Copy System Properties\tCtrl+C"):tr("Copy Functions\tCtrl+C"),&dialog,copyRow)
                    ->setEnabled(systemRow || (function && group!="children"));
                if(!particleFunctionClipboard.isEmpty())menu.addAction(tr("Paste Functions\tCtrl+V"),&dialog,pasteRows);
                menu.addSeparator();
                menu.addAction(tr("Add..."),&dialog,[&,group]{addGroup=group;add.click();});
                if(function){
                    menu.addAction(tr("Rename...\tF2"),&dialog,renameRow)->setEnabled(editable);
                    menu.addSeparator();
                    const int row=list->row(item);
                    auto previous=list->item(row-1),next=list->item(row+1);
                    menu.addAction(tr("Move Up"),&dialog,[&]{move(-1);})
                        ->setEnabled(editable && previous && previous->data(Qt::UserRole+1).toByteArray()==group);
                    menu.addAction(tr("Move Down"),&dialog,[&]{move(1);})
                        ->setEnabled(editable && next && next->data(Qt::UserRole+1).toByteArray()==group);
                }
                const bool pasteProperties=particleFunctionClipboard.isEmpty() && !particleSystemClipboard.isEmpty();
                if(function || pasteProperties)menu.addSeparator();
                if(function)menu.addAction(tr("Duplicate"),&dialog,[&]{duplicate.click();})->setEnabled(editable);
                if(pasteProperties)menu.addAction(tr("Paste System Properties\tCtrl+V"),&dialog,pasteRows);
                menu.exec(list->viewport()->mapToGlobal(point));
            });
            layout.addWidget(&note);
            QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
            // Retail CQParticleSystemDialog is modeless and applies each edit.
            // Apply commits the current state without closing, so the session
            // viewport (or the Particle Editor preview) shows it at once.
            auto apply=buttons.addButton(QDialogButtonBox::Apply);
            apply->setVisible(!pcf || bool(onApply));
            connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
            connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));layout.addWidget(&buttons);
            if(addNow)QTimer::singleShot(0,&add,&QPushButton::click);
            // Builds the definition from the widgets: -1 invalid, 0 unchanged, 1 changed.
            // A quiet build (for the preview) leaves the focus and note alone.
            auto build=[&](QByteArray &next,bool quiet)->int{
                DmxWriter out;out.import(src,value.bytes);
                bool changed=false;
                QSet<int> activePages;
                QMap<int,int> targets;
                for(int row=0;row<list->count();++row){
                    auto item=list->item(row);
                    int pageId=item->data(Qt::UserRole).toInt();
                    int index=item->data(Qt::UserRole+2).toInt();
                    int t=item->data(Qt::UserRole+4).toInt();
                    if(t>=0){
                        QMap<int,int> indices;index=copyNode(out,*templates.at(t),templateBytes.at(t),index,indices,1);
                        if(localChildren.contains(t))out.replaceFieldFrom(*templates.at(t),0,index,"child",1,word(localChildren.value(t)));
                    }
                    else if(item->data(Qt::UserRole+3).toBool())index=out.duplicateNode(index);
                    auto renamed=item->data(Qt::UserRole+5);
                    if(renamed.isValid()){out.rename(index,renamed.toByteArray());changed=true;}
                    activePages.insert(pageId);targets[pageId]=index;
                }
                for(auto &input:fields){
                    if(!activePages.contains(input.page))continue;
                    auto field=input.field;
                    QString text=textOf(input);
                    if(text==fieldText(input.field))continue;
                    bool ok=parseParticleValue(input.key,text,field);
                    if(!ok){
                        if(quiet)return -1;
                        for(int row=0;row<list->count();++row)
                            if(list->item(row)->data(Qt::UserRole).toInt()==input.page){list->setCurrentRow(row);break;}
                        if(input.line){input.scroll->ensureWidgetVisible(input.line);input.line->setFocus();input.line->selectAll();}
                        note.setText(tr("Invalid value for %1. Original value was %2.").arg(QString::fromUtf8(input.key),fieldText(input.field)));
                        return -1;
                    }
                    const auto &source=input.templateIndex<0?src:*templates.at(input.templateIndex);
                    out.replaceFieldFrom(source,input.node,targets.value(input.page),input.key.constData(),field.type,
                                         field.kind()==5?out.text(field.value):field.value);
                    changed=true;
                }
                QMap<QByteArray,QVector<int>> order;
                for(int row=0;row<list->count();++row){
                    auto item=list->item(row);
                    auto group=item->data(Qt::UserRole+1).toByteArray();
                    if(group.isEmpty())continue;
                    int index=targets.value(item->data(Qt::UserRole).toInt());
                    order[group]<<index;
                }
                for(auto it=originalOrder.constBegin();it!=originalOrder.constEnd();++it){
                    if(lockedGroups.contains(it.key()) || order.value(it.key())==it.value())continue;
                    auto entries=order.value(it.key());
                    QByteArray refs=word(entries.size());for(int index:entries)refs+=word(index);
                    out.replaceField(src,root,it.key().constData(),15,refs);
                    changed=true;
                }
                if(!changed)return 0;
                next=out.encode(pcf?"pcf 2":"dmx 1");
                return 1;
            };
            // Added, pasted and duplicated rows get fresh GUIDs on every build,
            // so a repeat Apply/OK is detected from the widget state instead.
            auto signature=[&]{
                QStringList parts;
                for(int row=0;row<list->count();++row){
                    auto item=list->item(row);
                    QStringList row_;
                    for(int role=0;role<5;++role)row_<<item->data(Qt::UserRole+role).toString();
                    auto renamed=item->data(Qt::UserRole+5);
                    row_<<(renamed.isValid()?"R"+QString::fromUtf8(renamed.toByteArray()):QString());
                    parts<<row_.join('|');
                }
                for(auto &input:fields)parts<<QString::number(input.page)+"|"+QString::fromUtf8(input.key)+"|"+textOf(input);
                return parts.join(QChar(0));
            };
            QByteArray lastApplied;QString lastSignature;bool applied=false;
            // Session instances with no edits before the dialog stay unedited
            // when an Apply is reverted.
            const bool wasEdited=!pcf && ParticleDefs::edited.contains(id);
            // After an Apply, unchanged widgets restore the opening definition.
            auto publish=[&](bool final)->bool{
                const QString sig=signature();
                if(applied && sig==lastSignature)return true;
                QByteArray next;int state=build(next,false);
                if(state<0)return false;
                if(!state){if(!applied)return true;next=value.bytes;}
                if(applied && next==lastApplied){lastSignature=sig;return true;}
                if(pcf){
                    if(!final && !onApply(next))return false;
                    *pcf=next;
                }else history.push(new ParticleDefs::Change(id,state?ParticleDefs::read(next):wasEdited?value:ParticleDefs::Definition{}));
                lastApplied=next;lastSignature=sig;applied=true;
                return true;
            };
            // The preview simulates the definition built from the widgets, from
            // its root, through the PET helper. It rebuilds only when the widget
            // state changes; invalid values keep the last good preview.
            QString previewSignature;
            // extract assigns fresh GUIDs, and the client registers each new
            // one for good: reuse the first extraction of identical content
            // (GUID slots zeroed), as PetTool::previewDefinition does.
            QHash<QByteArray,ParticleDefs::Definition> previewDefs;
            auto updatePreview=[&]{
                previewDelay.stop();
                const QString sig=signature();
                if(sig==previewSignature && !preview->effect.bytes.isEmpty())return;
                try{
                    QByteArray next;
                    const int state=build(next,true);
                    if(state<0)return;
                    const QByteArray bytes=state?next:value.bytes;
                    dmx::Document graph(dmx::Bytes(bytes.begin(),bytes.end()));
                    auto effect=ParticleDefs::extract(graph,bytes,root);
                    {
                        auto plain=effect.bytes;
                        dmx::Document extracted(dmx::Bytes(plain.begin(),plain.end()));
                        const int start=int(extracted.tableEnd)+4;
                        for(int i=0;i<int(extracted.nodes.size());++i)
                            memset(plain.data()+start+24*i+8,0,16);
                        const auto key=QCryptographicHash::hash(plain,QCryptographicHash::Sha256);
                        auto known=previewDefs.constFind(key);
                        if(known!=previewDefs.constEnd())effect=known.value();
                        else previewDefs.insert(key,effect);
                    }
                    preview->resetEffect();
                    preview->effect=effect;
                    preview->probe();
                    previewSignature=sig;
                    preview->sample(previewScrub->value());
                }catch(const std::exception &ex){
                    preview->resetEffect();previewSignature.clear();
                    preview->note=utf(ex.what());preview->update();
                }
            };
            connect(&previewDelay,&QTimer::timeout,&dialog,updatePreview);
            auto restartPreview=[&previewDelay]{previewDelay.start();};
            connect(list->model(),&QAbstractItemModel::rowsInserted,&previewDelay,restartPreview);
            connect(list->model(),&QAbstractItemModel::rowsRemoved,&previewDelay,restartPreview);
            connect(list->model(),&QAbstractItemModel::rowsMoved,&previewDelay,restartPreview);
            connect(list->model(),&QAbstractItemModel::dataChanged,&previewDelay,restartPreview);
            connect(previewScrub,&QSlider::valueChanged,&previewClock,[&previewClock,preview,previewPlay](int ms){
                if(preview->effect.bytes.isEmpty())return;
                preview->sample(ms);
                if(preview->count<0){previewClock.stop();previewPlay->setText(tr("Play"));}
            });
            connect(&previewClock,&QTimer::timeout,preview,[preview,previewScrub]{
                if(preview->visibleRegion().isEmpty())return;
                previewScrub->setValue(previewScrub->value()>=previewScrub->maximum()?0:previewScrub->value()+50);
            });
            connect(previewPlay,&QPushButton::clicked,&previewClock,[&previewClock,previewPlay]{
                if(previewClock.isActive()){previewClock.stop();previewPlay->setText(tr("Play"));}
                else{previewClock.start(50);previewPlay->setText(tr("Pause"));}
            });
            connect(previewGrid,&QCheckBox::toggled,preview,[preview](bool on){preview->flags=on?1:0;preview->refresh();});
            QTimer::singleShot(0,&dialog,[&]{updatePreview();previewClock.start(50);});
            connect(apply,&QPushButton::clicked,&dialog,[&]{
                try{if(publish(false))note.setText(tr("Changes applied."));}
                catch(const std::exception &ex){QMessageBox::warning(&dialog,tr("Particle Definition"),utf(ex.what()));}
                updatePreview();
            });
            while(dialog.exec()){
                if(publish(true))return;
            }
        }catch(const std::exception &ex){QMessageBox::warning(this,tr("Particle Definition"),utf(ex.what()));}
    }
