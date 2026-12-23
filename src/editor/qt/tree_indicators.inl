// Column zero is the retail name column and the source of the visibility
// checkbox and all row metadata; the indicator columns follow it.
class AnimationTreeDelegate : public QStyledItemDelegate {
    QPixmap pictures[3][3];
public:
    QHash<QModelIndex,int> ancestors;
    QString workParent;
    explicit AnimationTreeDelegate(QTreeWidget *tree):QStyledItemDelegate(tree){
        const char *names[][3]={{"ase_unlocked","ase_partially_locked","ase_locked"},
            {"icon_item_visible_off","icon_item_visible_partial","icon_item_visible_on"},
            {"icon_item_selectable_off","icon_item_selectable_partial","icon_item_selectable_on"}};
        for(int i=0;i<3;++i)for(int j=0;j<3;++j)
            pictures[i][j]=QPixmap(QString("tools:images/sfm/%1.png").arg(names[i][j]));
    }
    bool helpEvent(QHelpEvent *event,QAbstractItemView *view,const QStyleOptionViewItem &option,const QModelIndex &index)override{
        if(index.column()==0 && !index.data(Qt::ToolTipRole).isValid()){
            QStyleOptionViewItem item(option);
            initStyleOption(&item,index);
            if(item.fontMetrics.horizontalAdvance(item.text)>option.rect.width()){
                QToolTip::showText(event->globalPos(),item.text,view);
                return true;
            }
        }
        return QStyledItemDelegate::helpEvent(event,view,option,index);
    }
    bool workLabel(const QModelIndex &index)const{
        return !workParent.isEmpty() && !index.data(SceneTree::TargetRole).isValid() &&
               index.data(Qt::UserRole+8).toString()==workParent;
    }
    int selectionState(const QModelIndex &index)const{
        auto tree=static_cast<QTreeWidget*>(parent());
        for(auto p=index;p.isValid();p=p.parent())
            if(tree->selectionModel()->isSelected(p))return 2;
        return ancestors.value(index);
    }
    void initStyleOption(QStyleOptionViewItem *option,const QModelIndex &index)const{
        QStyledItemDelegate::initStyleOption(option,index);
        if(auto item=qstyleoption_cast<QStyleOptionViewItem*>(option)){
            item->features&=~QStyleOptionViewItem::HasCheckIndicator;
            item->state&=~QStyle::State_HasFocus;
            if(index.column())return;
            if(workLabel(index))item->text+=tr(" (work camera parent)");
            QColor text=item->palette.color(QPalette::Text);
            if(index.data(TreeGroups::HiddenRole).toBool())text.setAlpha(64);
            item->palette.setBrush(QPalette::All,QPalette::Text,QBrush(text));
            item->palette.setBrush(QPalette::All,QPalette::HighlightedText,QBrush(text));
            item->palette.setBrush(QPalette::All,QPalette::Highlight,QBrush(Qt::transparent));
            int state=selectionState(index);
            if(state){
                QColor color(79,82,89);
                item->backgroundBrush=state==2?color:color.darker(135);
            }
        }
    }
    QSize sizeHint(const QStyleOptionViewItem &option,const QModelIndex &index)const{
        if(index.column())return QSize(18,16);
        auto size=QStyledItemDelegate::sizeHint(option,index);
        size.setHeight(qMax(16,size.height()));
        return size;
    }
    static QVariant indicator(const QModelIndex &index){
        if(index.column()==2)return index.sibling(index.row(),0).data(Qt::CheckStateRole);
        return index.data(Qt::UserRole);
    }
    void paint(QPainter *p,const QStyleOptionViewItem &option,const QModelIndex &index)const{
        if(!index.column()){
            if(ancestors.value(index)==3)p->fillRect(option.rect,QColor(0x35,0x37,0x3c));
            QStyledItemDelegate::paint(p,option,index);
            return;
        }
        if(index.column()>3)return;
        auto state=indicator(index);
        if(!state.isValid())return;
        // A blocked eye still edits the child's own persistent flag.
        if(index.column()==2 && state.toInt()==Qt::Checked && index.data(Qt::UserRole).toBool())
            state=int(Qt::PartiallyChecked);
        // Retail paints only the three defined states; an unknown value has
        // no indicator rather than appearing as the nearest valid state.
        int stateValue=state.toInt();
        if(stateValue<0 || stateValue>2)return;
        const auto &picture=pictures[index.column()-1][stateValue];
        // The ASE images are already 14x14. Stock offsets leave four
        // pixels on the left of each 18-pixel indicator column.
        QRect area(option.rect.topLeft()+QPoint(4,1),QSize(14,14));
        if(!picture.isNull())p->drawPixmap(area.topLeft(),picture);
        else{
            QStyleOptionButton box;box.rect=area;box.palette=option.palette;
            box.state=QStyle::State_Enabled | (state.toInt()==Qt::Checked?QStyle::State_On:
                state.toInt()==Qt::PartiallyChecked?QStyle::State_NoChange:QStyle::State_Off);
            QApplication::style()->drawPrimitive(QStyle::PE_IndicatorCheckBox,&box,p);
        }
    }
    bool editorEvent(QEvent *,QAbstractItemModel *,const QStyleOptionViewItem &,const QModelIndex &){
        // Suppress the stock label-column checkbox hit target. The view
        // validates a left press and release on the same indicator first.
        return false;
    }
    bool toggleVisibility(QAbstractItemModel *model,const QModelIndex &index){
        auto row=index.sibling(index.row(),0);
        auto state=row.data(Qt::CheckStateRole);
        if(!state.isValid() || !(row.flags()&Qt::ItemIsUserCheckable) || !(row.flags()&Qt::ItemIsEnabled))return false;
        return model->setData(row,state.toInt()==Qt::Checked?Qt::Unchecked:Qt::Checked,Qt::CheckStateRole);
    }
};
