    // Retail's control slider box walks the selected control records. An
    // expanded branch supplies its descendants once, even if a child is
    // also explicitly selected. Keep the active row independent of the tree.
    QList<QTreeWidgetItem*> bankRoots,graphItems;
    QStringList bankControlOrder;
    QMap<QString,QString> bankOwners;
    QTreeWidgetItem *bankOwner(QTreeWidgetItem *item)const{
        while(item->parent()){
            if(!objectId(item).isEmpty() || item->data(0,Qt::UserRole).isValid() ||
               item->data(0,Qt::UserRole+9).isValid() || item->data(0,Qt::UserRole+12).isValid() ||
               item->data(0,SceneTree::SetElementRole).isValid())break;
            item=item->parent();
        }
        return item;
    }
    QMap<QString,QTreeWidgetItem*> curveRows;
    QSet<QString> selectedScalars;
    QMap<QString,int> selectedParts;
    QMap<QObject*,QPair<QString,int> > transformLabels;
    QMap<QString,QLabel*> poseLabels[2];
    QMap<CQSlider*,QWidget*> sliderLines;
#include "light_color_controls.inl"
    quint64 bankGeneration=0;
    void forgetBank(){
        ++bankGeneration;
        bankOwners.clear();lightChips.clear();
        bankRoots.clear();graphItems.clear();bankControlOrder.clear();selectedScalars.clear();selectedParts.clear();
        bankItems.clear();bankId.clear();sliders.clear();sliderLines.clear();
        transformLabels.clear();poseLabels[0].clear();poseLabels[1].clear();
    }
    void addBankLine(QVBoxLayout *stack,CQSlider *bar=nullptr){
        auto line=new QWidget;
        line->setFixedHeight(1);line->setStyleSheet("background:#414141;");
        stack->addWidget(line);
        if(bar)sliderLines[bar]=line;
    }
    void addScalarRow(QTreeWidgetItem *item,BankSections &sections,const QString &id){
        if(!item || controlSuppressed(item))return;
        auto c=curveFor(id);if(!c || bankItems.contains(id))return;
        auto stack=sections.append(bankOwner(item),id);
        addLightChip(*c,stack);
        selectedScalars.insert(id);
        if(item->data(0,Qt::UserRole+2).toString()==id)graphItems.append(item);
        if(c->base.isEmpty())initEmptySlider(c);
        auto bar=new CQSlider(id,c->name,c->neutral,c->sliderLow,c->sliderHigh,c->sliderScale());
        bankItems[id]=item;sliders.append(bar);stack->addWidget(bar);addBankLine(stack,bar);
        connect(bar,SIGNAL(sliderPressed()),this,SLOT(bankPressed()));
        connect(bar,SIGNAL(sliderReleased()),this,SLOT(endSlider()));
        connect(bar,SIGNAL(valueChanged(int)),this,SLOT(bankAdjusted(int)));
        if(c->attribute=="focaldistance" && !c->camera.isEmpty()){
            connect(bar,&QSlider::sliderPressed,this,[this,bar,camera=c->camera]{
                viewport->previewFocalDistance(bar,camera);
                secondary->previewFocalDistance(bar,camera);
            });
            connect(bar,&QSlider::sliderReleased,this,[this]{
                viewport->previewFocalDistance(nullptr);
                secondary->previewFocalDistance(nullptr);
            });
        }
    }
    void addTransformRow(QTreeWidgetItem *row,BankSections &sections){
        auto item=transformRow(row);
        if(!item)return;
        auto id=item->data(0,Qt::UserRole+8).toString();
        if(!transforms.contains(id))return;
        int mask=row->data(0,ComponentRole).toInt();
        selectedParts[id]|=mask?mask:0x7e;
        if(bankItems.contains(id))return;
        bankItems[id]=item;
        auto stack=sections.append(bankOwner(item),id);
        for(int i=0;i<2;++i){
            auto row=new CQElidedLabel;
            row->setObjectName("QSliderFloatSFM"); // CQTransformControlLabel
            row->setTextFormat(Qt::PlainText);row->setFixedHeight(14);row->setAlignment(Qt::AlignCenter);
            row->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
            auto label=item->text(0)+(i?" - rot":" - pos");
            row->setText(label);
            row->setToolTip(label+(i?tr("\nDouble-click to edit roll, pitch and yaw."):tr("\nDouble-click to edit X, Y and Z."))+tr("\nRight-click for options."));
            poseLabels[i][id]=row;
            transformLabels[row]=qMakePair(id,i);
            stack->addWidget(row);addBankLine(stack);
        }
    }
    void addBankBranch(QTreeWidgetItem *item,BankSections &sections,QSet<QTreeWidgetItem*> &seen){
        if(!item || seen.contains(item) || controlSuppressed(item) || item->isHidden())return;
        seen.insert(item);
        if(item->data(0,Qt::UserRole+2).isValid()){
            addScalarRow(item,sections,item->data(0,Qt::UserRole+2).toString());
            addScalarRow(item,sections,item->data(0,StereoPeerRole).toString());
        }
        if(item->data(0,ComponentRole).isValid() || (item->data(0,Qt::UserRole+8).isValid() &&
            (!item->childCount() || item->child(0)->data(0,ComponentRole).isValid()))){
            addTransformRow(item,sections);return;
        }
        for(int i=0;i<item->childCount();++i)addBankBranch(item->child(i),sections,seen);
        // Added models have a root transform on both the model and its
        // first child. Prefer the child's label and keep only one copy.
        if(item->childCount() && item->data(0,Qt::UserRole+8).isValid())addTransformRow(item,sections);
    }
    QTreeWidgetItem *syncBank(){
        auto roots=sets->selectedItems();
        auto current=sets->currentItem();
        if(!roots.contains(current))current=roots.isEmpty()?nullptr:roots.last();
        if(roots!=bankRoots){
            forgetBank();bankRoots=roots;
            auto box=new QWidget;
            auto stack=new QVBoxLayout(box);
            stack->setContentsMargins(0,0,0,0);stack->setSpacing(2);
            QSet<QTreeWidgetItem*> seen;
            BankSections sections;
            for(auto root:roots)addBankBranch(root,sections,seen);
            sections.finish(stack,bankControlOrder,bankOwners);
            if(!bankOwners.isEmpty()){
                for(auto bar:sliders)bar->setToolTip(bankOwners.value(bar->id)+"\n"+bar->toolTip());
                for(auto it=transformLabels.cbegin();it!=transformLabels.cend();++it){
                    auto label=static_cast<QLabel*>(it.key());
                    label->setToolTip(bankOwners.value(it.value().first)+" / "+label->toolTip());
                }
            }
            bindStereo();
            stack->addStretch();
            auto base=box->palette();base.setColor(QPalette::Window,QColor(38,38,39));box->setPalette(base);
            // A focus change can rebuild the list from an input event.
            // Retire the old row only after the event has returned.
            if(auto old=bank->takeWidget()){old->hide();old->deleteLater();}
            bank->setWidget(box);
        }
        for(auto it=poseLabels[0].constBegin();it!=poseLabels[0].constEnd();++it){
            auto t=transforms.constFind(it.key());
            for(int i=0;i<2;++i)poseLabels[i].value(it.key())->setEnabled(t!=transforms.constEnd() && shown==s.frame && t->part(i) && (selectedParts.value(it.key())&(i?0x70:0x0e)));
        }
        if(bankItems.contains(bankId))return bankItems.value(bankId);
        if(current && current->data(0,ComponentRole).isValid())return current;
        if(!current || current->data(0,Qt::UserRole+1).isValid() || current->data(0,Qt::UserRole+2).isValid() ||
            current->data(0,Qt::UserRole+8).isValid())return current;
        if(!graphItems.isEmpty())return graphItems.first();
        return current;
    }
