#include "tree_indicators.inl"
// CQTabbedToolButton::event (toolbutton.cpp:61-77) builds the tooltip on
// hover: the button's fixed tip plus " (<shortcut>)" of its first action in
// PortableText, so rebinding a key updates every tool button. A non-empty
// base replaces toolTip(), which setDefaultAction rewrites from the action.
// The optional "toolTipExtra" property (on the button or its action) holds x64
// notes shown after the shortcut.
class RetailToolTip final : public QObject {
    QString base;
    QPointer<QAction> action;
public:
    RetailToolTip(QAbstractButton *button,const QString &tip,QAction *source)
        :QObject(button),base(tip),action(source){button->installEventFilter(this);}
    bool eventFilter(QObject *watched,QEvent *event)override{
        if(event->type()!=QEvent::ToolTip)return false;
        auto widget=static_cast<QWidget*>(watched);
        QString tip=base.isEmpty()?widget->toolTip():base;
        if(action){
            const QString key=action->shortcut().toString(QKeySequence::PortableText);
            if(!key.isEmpty())tip+=QString(" (%1)").arg(key);
            tip+=action->property("toolTipExtra").toString();
        }
        tip+=widget->property("toolTipExtra").toString();
        QToolTip::showText(static_cast<QHelpEvent*>(event)->globalPos(),tip,widget);
        return true;
    }
    static void bind(QAbstractButton *button,const QString &tip,QAction *source){
        if(button)new RetailToolTip(button,tip,source);
    }
};
// Parent -> child is a reference operation, never a QTreeWidget row move.
class AnimationTree : public QTreeWidget {
    Q_OBJECT
public:
    // Retail lock targets are transform, pos and rot rows (types 4, 5, 9).
    // An individual axis is still a script selection, never a lock target.
    static int lockParts(QTreeWidgetItem *item){
        if(!item)return 0;
        auto bits=item->data(0,ComponentRole);
        if(!bits.isValid())return 3;
        return bits.toInt()==0xe?1:bits.toInt()==0x70?2:0;
    }
    AnimationTree(){
        setObjectName("QAnimationSetControlTree");
        setUniformRowHeights(true);setAutoScroll(true);setMouseTracking(true);
        setTextElideMode(Qt::ElideRight);
        setStyleSheet("QTreeWidget#QAnimationSetControlTree { padding-top:1px; }"
                      "QTreeWidget#QAnimationSetControlTree::item { border-bottom:1px solid rgb(38,38,39); }"
                      "QTreeWidget#QAnimationSetControlTree::item:selected { background-color:rgb(79,82,89); }");
        setColumnCount(4);
        // The stock model keeps the text in logical column 0 and the lock,
        // visible and selectable flags in 1-3, but SetController (0x837b0,
        // moveSection at 0x1008387d) moves section 0 to visual position 3.
        // The indicators are drawn left of the name, which fills the rest.
        // Logical indices stay the same for clicks, drops and the delegate.
        // Retail setResizeMode(0,ResizeToContents) with the last (name)
        // section stretched: fitNameColumn keeps the name at least as wide
        // as the viewport and lets long or deeply nested names scroll.
        header()->setStretchLastSection(false);
        header()->setMinimumSectionSize(18);
        header()->setSectionResizeMode(0,QHeaderView::Fixed);
        for(int i=1;i<4;++i){
            header()->setSectionResizeMode(i,QHeaderView::Fixed);setColumnWidth(i,18);
        }
        header()->moveSection(0,3);
        // Keep the branch decoration on the name column.
        setTreePosition(0);
        indicators=new AnimationTreeDelegate(this);setItemDelegate(indicators);
        setSelectionBehavior(QAbstractItemView::SelectRows);
        setSelectionMode(QAbstractItemView::ExtendedSelection);
        setDragDropMode(QAbstractItemView::DragDrop);
        // Retail drags run as Qt::LinkAction (animation_set_control_tree.cpp:52).
        setDefaultDropAction(Qt::LinkAction);setDropIndicatorShown(false);
        // Retail never sets autoExpandDelay (-1): drags never open branches.
        setAutoExpandDelay(-1);
        // CQAnimationSetControlTree ctor: setFocusPolicy(Qt::NoFocus). A click
        // focuses the StrongFocus Animation Set Editor panel instead (the
        // editor makes it this tree's focus proxy), so arrow keys and letters
        // never move or search the control selection.
        setFocusPolicy(Qt::NoFocus);
        connect(this,&QTreeView::expanded,this,[this]{fitNameColumn();});
        connect(this,&QTreeView::collapsed,this,[this]{fitNameColumn();});
    }
    // Translucent push-button label of the dragged name (DragLabelPixmap
    // 0xb4560, used by Unk_83a20 with a count of one).
    static QPixmap dragLabelPixmap(const QString &text,int count){
        QPushButton button;
        QPixmap pixmap(200,30);pixmap.fill(Qt::transparent);
        if(count==1 && !text.isEmpty()){
            QString label=text;
            if(label.length()>21){label.truncate(20);label.append("...");}
            button.setText(label);
        }else if(count==1)button.setText(QStringLiteral("1 item"));
        else button.setText(QStringLiteral("%1 items").arg(count));
        button.setMaximumWidth(175);
        button.ensurePolished();
        const QSize hint=button.sizeHint();
        button.resize(qMin(hint.width(),175),qMin(hint.height(),27));
        QPainter painter(&pixmap);
        painter.setOpacity(0.5);
        painter.translate(QPointF(20.0,3.0));
        button.render(&painter);
        return pixmap;
    }
    // Qt 4 QTreeWidget::scrollToItem calls QTreeView::scrollTo directly
    // and bypasses the virtual override below.
    void scrollToItem(QTreeWidgetItem *row,ScrollHint hint=EnsureVisible){
        scrollTo(indexFromItem(row,0),hint);
    }
    void scrollTo(const QModelIndex &index,ScrollHint hint=EnsureVisible)override{
        // Qt scrolls the oversized name column all the way to its left
        // edge on keyboard / viewport picks, losing the indicator columns.
        // Keep the user's horizontal offset and only reveal the row.
        int x=horizontalScrollBar()->value();
        QTreeWidget::scrollTo(index,hint);
        horizontalScrollBar()->setValue(x);
    }
    void setVisibleColumnVisible(bool visible){setColumnHidden(2,!visible);fitNameColumn();}
    void setSelectableColumnVisible(bool visible){setColumnHidden(3,!visible);fitNameColumn();}
    // ResizeToContents for the name column, never narrower than the space
    // left of the indicators, so the header length exceeds the viewport
    // (and the horizontal scroll bar appears) only for long names.
    void fitNameColumn(){
        if(fittingName || isColumnHidden(0))return;
        fittingName=true;
        int room=viewport()->width();
        for(int i=1;i<4;++i)if(!isColumnHidden(i))room-=columnWidth(i);
        const int width=qMax(qMax(room,header()->minimumSectionSize()),sizeHintForColumn(0));
        if(columnWidth(0)!=width)setColumnWidth(0,width);
        fittingName=false;
    }
    void setWorkParent(const QString &id){
        if(indicators->workParent==id)return;
        indicators->workParent=id;
        scheduleDelayedItemsLayout();viewport()->update();
    }
    void refreshIndicators(){
        indicators->ancestors.clear();
        bool was=blockSignals(true);
        for(int i=0;i<topLevelItemCount();++i)updateLocks(topLevelItem(i));
        blockSignals(was);
        currentFields=-1;refreshSelectability();
    }
    void refreshSelectability(){
        if(currentFields==fieldRevision)return;
        currentFields=fieldRevision;
        bool was=blockSignals(true);
        unpickableControls.clear();suppressedControls.clear();
        auto graph=SceneTree::base.constFind(s.uid(s.shotId));
        if(graph!=SceneTree::base.constEnd())
            for(int i=0;i<topLevelItemCount();++i)updateGroups(topLevelItem(i),*graph,-1,QString(),true);
        blockSignals(was);
        viewport()->update();
    }
signals:
    void groupSelectability(QByteArray id,bool enabled);
    void branchSelectability(QList<QByteArray> ids,bool enabled);
    void lockDropped(QString child,QString parent,bool wholeSets,int parts);
    // Empty target: after the last row (0x84110 drop on empty space).
    void setsReordered(QString target,bool below);
    void lockClicked(QString child,int parts);
    void visibilityClicked(QTreeWidgetItem *row);
private:
    void resizeEvent(QResizeEvent *event)override{
        QTreeWidget::resizeEvent(event);
        const int indent=viewport()->width()<180?10:14;
        if(indentation()!=indent)setIndentation(indent);
    }
    // Rows were laid out again (rebuild, filter, rename, work label) or the
    // viewport changed size.
    void updateGeometries()override{
        fitNameColumn();
        QTreeWidget::updateGeometries();
    }
    bool fittingName=false;
    AnimationTreeDelegate *indicators=nullptr;
    QPersistentModelIndex pressedIndicator;
    bool branchPressed=false;
    int currentFields=-1;
    // 0x84110 keeps the insert line in m_pressedRect while dragging.
    QRect dropLine;
    QPersistentModelIndex dragRow;
public:
    // The last hierarchy drop for the queued setsReordered slot (0x84110
    // pParent / pInsertBefore): an explicit new parent (a drop into a group
    // row), the DAG to insert before, or the row whose parent receives an
    // append. All empty: append to the scene.
    QString dropParent,dropBefore,dropAfter;
private:
    bool updateLocks(QTreeWidgetItem *row){
        if(row->data(0,TreeGroups::SuppressedRole).toBool())return false;
        bool folder=row->data(0,Qt::UserRole+3).isValid();
        if(folder || row->data(0,SceneTree::GroupRole).toBool()){
            // Group text carries the color. Only animation sets have icons.
            row->setIcon(0,QIcon());
            if(folder)row->setData(0,Qt::SizeHintRole,QVariant());
            else row->setForeground(0,QBrush(QColor(128,128,128)));
        }else if(row->data(0,Qt::UserRole+12).isValid()){
            row->setIcon(0,QIcon("tools:images/sfm/icon_particle_item.png"));
        }
        bool any=false;
        for(int i=0;i<row->childCount();++i)if(updateLocks(row->child(i)))any=true;
        auto id=key(row);
        int parts=lockParts(row);
        if(!id.isEmpty() && parts && transformRow(row)->data(0,Qt::UserRole+8).toString()==id && !row->data(0,SceneTree::TargetRole).isValid()){
            int flags=currentLink(id).flags&parts;
            row->setData(1,Qt::UserRole,int(!flags?Qt::Unchecked:flags==parts?Qt::Checked:Qt::PartiallyChecked));
            row->setToolTip(1,currentLink(id).flags?tr("Click to unlock this transform."):tr("Click to lock to the scene root."));
            any|=flags!=0;
        }else if(any){
            row->setData(1,Qt::UserRole,int(Qt::PartiallyChecked));
            row->setToolTip(1,tr("Contains locked controls"));
        }
        if(row->data(0,Qt::CheckStateRole).isValid() || row->data(0,Qt::UserRole).isValid())row->setToolTip(2,tr("Toggle Visibility"));
        return any;
    }
    static QColor groupColor(QByteArray guid,const char *name,QColor fallback){
        FieldKey key={guid,name};FieldChange field;
        if(guid.isEmpty() || !fieldRead(-1,key,field) || field.type!=8 || field.value.size()!=4)return fallback;
        auto p=reinterpret_cast<const unsigned char*>(field.value.constData());
        return QColor(p[0],p[1],p[2],p[3]);
    }
    // A real DmeControlGroup owns its own switch. A scene folder instead
    // summarizes the first group reached in each child branch (0x8e260).
    int updateGroups(QTreeWidgetItem *row,const SceneTree::Graph &graph,int set,QString path,bool enabled,QColor controls=QColor(200,200,200)){
        int state=0;
        auto object=row->data(0,SceneTree::TargetRole).toString();
        auto folder=row->data(0,Qt::UserRole+3).toString();
        if(!object.isEmpty()){
            set=graph.nodes.value(object).set;path.clear();enabled=true;
        }else if(!folder.isEmpty()){
            if(!path.isEmpty())path+=QChar(31);
            path+=folder;
        }
        if(set>=0 && (!folder.isEmpty() || !object.isEmpty())){
            auto g=TreeGroups::groups.value(set).value(path);
            auto guid=g.id.isEmpty()?g.visibility:g.id;
            if(!guid.isEmpty()){
                row->setForeground(0,QBrush(groupColor(guid,"groupColor",QColor(200,200,200))));
                controls=groupColor(guid,"controlColor",QColor(200,200,200));
            }
            if(!g.id.isEmpty()){
                row->setData(3,Qt::UserRole+1,enabled?QVariant(g.id):QVariant());
                row->setToolTip(3,enabled?tr("Toggle Selectability"):tr("A parent group disables viewport selection"));
                enabled=enabled && TreeGroups::enabled(g);
                state=enabled?2:1;
                row->setData(3,Qt::UserRole,int(enabled?Qt::Checked:Qt::Unchecked));
            }
        }else if(object.isEmpty() && folder.isEmpty() &&
                 (!row->childCount() || row->data(0,Qt::UserRole+8).isValid() || row->data(0,ComponentRole).isValid())){
            row->setForeground(0,QBrush(controls));
        }
        bool hidden=row->data(0,TreeGroups::SuppressedRole).toBool();
        if(hidden || !enabled){
            auto id=row->data(0,Qt::UserRole+8).toString();
            if(!id.isEmpty()){
                if(hidden)suppressedControls.insert(id);
                if(!enabled)unpickableControls.insert(id);
            }
        }
        int descendants=0;
        for(int i=0;i<row->childCount();++i)
            descendants|=updateGroups(row->child(i),graph,set,path,enabled,controls);
        if(hidden)return 0;
        if(!state && descendants && row->data(0,SceneTree::GroupRole).toBool()){
            row->setData(3,Qt::UserRole,int(descendants==3?Qt::PartiallyChecked:descendants==2?Qt::Checked:Qt::Unchecked));
            row->setToolTip(3,tr("Toggle Selectability"));
        }
        return state?state:descendants;
    }
    static void collectBranch(QTreeWidgetItem *row,bool enabled,QList<QByteArray> &ids){
        if(row->data(0,TreeGroups::SuppressedRole).toBool())return;
        if(!row->data(0,SceneTree::GroupRole).toBool() && row->data(3,Qt::UserRole).isValid()){
            auto id=row->data(3,Qt::UserRole+1).toByteArray();
            if(!id.isEmpty() && (row->data(3,Qt::UserRole).toInt()==Qt::Checked)!=enabled && !ids.contains(id))ids.append(id);
            return;
        }
        for(int i=0;i<row->childCount();++i)collectBranch(row->child(i),enabled,ids);
    }
    int selectedMask(QTreeWidgetItem *row,const QSet<QTreeWidgetItem*> &parents){
        if(row->data(0,TreeGroups::SuppressedRole).toBool())return 0;
        if(row->isSelected())return 2;
        if(!parents.contains(row))return 1;
        int mask=0;
        for(int i=0;i<row->childCount();++i)mask|=selectedMask(row->child(i),parents);
        if(mask>1)indicators->ancestors.insert(indexFromItem(row,0),mask);
        return mask;
    }
protected:
    bool viewportEvent(QEvent *event){
        if(event->type()==QEvent::ToolTip){
            auto help=static_cast<QHelpEvent*>(event);
            auto index=indexAt(help->pos());
            if(index.isValid() && !index.column()){
                auto rect=visualRect(index);
                auto text=index.data().toString();
                if(indicators->workLabel(index))text+=tr(" (work camera parent)");
                if(fontMetrics().horizontalAdvance(text)+6+(index.data(Qt::DecorationRole).isValid()?18:0)>rect.intersected(viewport()->rect()).width()){
                    auto detail=index.data(Qt::ToolTipRole).toString();
                    if(!detail.isEmpty() && detail!=text)text+="\n"+detail;
                    QToolTip::showText(help->globalPos(),text,viewport(),rect);
                    return true;
                }
            }
        }
        return QTreeWidget::viewportEvent(event);
    }
    void selectionChanged(const QItemSelection &selected,const QItemSelection &removed){
        QTreeWidget::selectionChanged(selected,removed);
        if(!indicators)return;
        indicators->ancestors.clear();
        // QtGui owns allocated QModelIndex entries in selectedRows(). The
        // x64 host uses tier0 delete. Cross the DLL boundary with pointers.
        QSet<QTreeWidgetItem*> parents;
        for(auto item:selectedItems())
            for(auto p=item->parent();p;p=p->parent())parents.insert(p);
        for(auto row:parents)if(!row->parent())selectedMask(row,parents);
        viewport()->update();
    }
    QItemSelectionModel::SelectionFlags selectionCommand(const QModelIndex &index,const QEvent *event=nullptr)const{
        if(event && event->type()==QEvent::MouseMove)return QItemSelectionModel::NoUpdate;
        return QTreeWidget::selectionCommand(index,event);
    }
    // A selected branch implicitly includes its descendants. Ctrl-click
    // on a highlighted child removes that subtree while keeping adjacent
    // branches selected. Use real tree selections so procedural presets
    // and the graph operate on the same rows as the control bank.
    bool subtractBranch(QTreeWidgetItem *item){
        if(!item || indicators->selectionState(indexFromItem(item,0))!=2)return false;
        auto root=item;
        for(auto p=item->parent();p;p=p->parent())if(p->isSelected())root=p;
        if(root==item && !item->childCount())return false;
        bool was=blockSignals(true);
        for(auto other:selectedItems()){
            for(auto p=other;p;p=p->parent())if(p==root){other->setSelected(false);break;}
        }
        for(auto part=item;part!=root;part=part->parent()){
            auto parent=part->parent();
            for(int i=0;i<parent->childCount();++i){
                auto sibling=parent->child(i);
                if(sibling!=part && !sibling->isHidden())sibling->setSelected(true);
            }
        }
        setCurrentItem(item,0,QItemSelectionModel::NoUpdate);
        blockSignals(was);
        emit itemSelectionChanged();
        return true;
    }
    void mousePressEvent(QMouseEvent *e){
        branchPressed=false;
        auto index=indexAt(e->pos());
        pressedIndicator=QModelIndex();
        if(e->button()==Qt::LeftButton && index.column()==1 && indicators->indicator(index).isValid()){
            auto row=itemFromIndex(index);
            if(row && transformRow(row)->data(0,Qt::UserRole+8).isValid() && !row->data(0,SceneTree::TargetRole).isValid() &&
               lockParts(row) && !key(row).isEmpty()){
                pressedIndicator=index;e->accept();return;
            }
        }
        if(e->button()==Qt::LeftButton && (index.column()==2 || index.column()==3) && indicators->indicator(index).isValid()){
            pressedIndicator=index;e->accept();return;
        }
        if(e->button()==Qt::LeftButton && e->modifiers()==Qt::ControlModifier &&
           index.column()==0 && visualRect(index).contains(e->pos()) && subtractBranch(itemFromIndex(index))){
            branchPressed=true;e->accept();return;
        }
        QTreeWidget::mousePressEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e){
        if(branchPressed || pressedIndicator.isValid()){e->accept();return;}
        QTreeWidget::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent *e){
        if(e->button()==Qt::LeftButton && branchPressed){branchPressed=false;e->accept();return;}
        if(e->button()==Qt::LeftButton && pressedIndicator.isValid()){
            auto index=indexAt(e->pos());
            bool same=pressedIndicator==index;pressedIndicator=QModelIndex();e->accept();
            if(!same)return;
            if(index.column()==1){
                auto row=itemFromIndex(index);
                emit lockClicked(key(row),lockParts(row));
            }else if(index.column()==2){
                // Let Qt finish its dataChanged delivery before editing the
                // session. A structural edit can replace all of the rows.
                QPersistentModelIndex row=index.sibling(index.row(),0);
                if(indicators->toggleVisibility(model(),index) && row.isValid())
                    emit visibilityClicked(itemFromIndex(row));
            }
            else if(index.column()==3){
                auto id=index.data(Qt::UserRole+1).toByteArray();
                bool enabled=index.data(Qt::UserRole).toInt()!=Qt::Checked;
                if(!id.isEmpty())emit groupSelectability(id,enabled);
                else if(auto row=itemFromIndex(index)){
                    if(row->data(0,SceneTree::GroupRole).toBool()){
                        QList<QByteArray> ids;collectBranch(row,enabled,ids);
                        if(!ids.isEmpty())emit branchSelectability(ids,enabled);
                    }
                }
            }
            return;
        }
        QTreeWidget::mouseReleaseEvent(e);
    }
    static QString key(QTreeWidgetItem *item){return item?item->data(0,Qt::UserRole+19).toString():QString();}
    QString source(QDropEvent *e)const{
        if(e->source()!=this)return QString();
        return QString::fromLatin1(e->mimeData()->data("application/x-sfm-parent"));
    }
    void startDrag(Qt::DropActions){
        auto item=currentItem();if(lockParts(item)!=3)return;
        auto id=key(item),target=item->data(0,Qt::UserRole+20).toString();
        if(id.isEmpty() && target.isEmpty())return;
        auto data=mimeData(selectedItems());
        if(!data)return;
        if(!target.isEmpty())data->setData("application/x-sfm-view-object",target.toLatin1());
        auto ref=item->data(0,SceneTree::SetElementRole).toString();
        if(ref.isEmpty())ref=target;
        if(ref.size()==32 && selectedItems().size()==1)
            data->setData("application/x-sfm-element-ref",QByteArray::fromHex(ref.toLatin1()));
        if(!id.isEmpty())data->setData("application/x-sfm-parent",id.toLatin1());
        if(item->data(0,Qt::UserRole).isValid())data->setData("application/x-sfm-set","1");
        if(!target.isEmpty())data->setData("application/x-sfm-set-row",target.toLatin1());
        QDrag drag(this);drag.setMimeData(data);
        // Unk_83a20: the drag image is the pressed element's name label.
        drag.setPixmap(dragLabelPixmap(item->text(0),1));
        dragRow=QPersistentModelIndex(indexFromItem(item,0));
        // Retail pDrag->exec(Qt::LinkAction). Move marks tree reorders
        // (0x84110 setDropAction(MoveAction)); Copy stays allowed for the
        // viewport, element viewer and storyboard targets that ask for it.
        drag.exec(Qt::LinkAction|Qt::MoveAction|Qt::CopyAction,Qt::LinkAction);
        dragRow=QPersistentModelIndex();clearDropLine();
    }
    QString setRow(QDropEvent *e)const{
        if(e->source()!=this)return QString();
        return QString::fromLatin1(e->mimeData()->data("application/x-sfm-set-row"));
    }
    void clearDropLine(){
        if(dropLine.isNull())return;
        viewport()->update(dropLine.adjusted(-2,-2,2,2));dropLine=QRect();
    }
    void showDropLine(const QRect &line){
        if(line==dropLine)return;
        clearDropLine();dropLine=line;viewport()->update(line.adjusted(-2,-2,2,2));
    }
    static QString objectOf(QTreeWidgetItem *row){
        return row?row->data(0,SceneTree::TargetRole).toString():QString();
    }
    static QString objectParent(QTreeWidgetItem *row){
        for(auto p=row?row->parent():nullptr;p;p=p->parent())if(!objectOf(p).isEmpty())return objectOf(p);
        return QString();
    }
    // 0x84110 splits a set row into quarters: the top quarter inserts
    // before it, the bottom quarter after it, and the middle half keeps
    // the lock drop. In the scene hierarchy the middle of a group (DAG)
    // row drops into it, a group dragged onto a set's middle goes before
    // it (upper) or to the end of its parent (lower), the bottom quarter
    // goes before the first child row shown below or after the row, and
    // rows under other parents are targets too (Reparent Animationsets).
    // Empty space below the rows moves to the end (the scene, nested).
    bool reorderTarget(QDropEvent *e,QTreeWidgetItem *&target,bool &below,QRect &line){
        auto id=setRow(e);
        auto dragged=dragRow.isValid()?itemFromIndex(dragRow):nullptr;
        if(id.isEmpty() || !dragged)return false;
        const auto pos=e->pos();
        const int width=viewport()->width();
        QString parent,before,after;
        auto place=[&](const QRect &mark){
            line=mark;dropParent=parent;dropBefore=before;dropAfter=after;return true;
        };
        // A row in a virtual container (Recorded models, Particle Systems:
        // every nested row of the flat list) only reorders among its
        // siblings, as before hierarchy drops.
        auto boxed=[](QTreeWidgetItem *row){return row && row->parent() && objectOf(row->parent()).isEmpty();};
        target=itemAt(pos);
        if(!target){
            if(boxed(dragged))return false;
            QModelIndex last;
            for(auto i=indexAt(QPoint(1,1));i.isValid();i=indexBelow(i))last=i;
            if(!last.isValid())return false;
            auto rect=visualRect(last);
            if(pos.y()<=rect.bottom())return false;
            below=true;return place(QRect(0,rect.bottom()-1,width,2));
        }
        auto object=objectOf(target);
        if(object.isEmpty() || object==id || target->isSelected())return false;
        if(target->parent()!=dragged->parent() && (boxed(target) || boxed(dragged)))return false;
        // Never drop inside a branch that moves with the selection.
        for(auto p=target->parent();p;p=p->parent())if(p->isSelected() && !objectOf(p).isEmpty())return false;
        auto rect=visualItemRect(target);
        const int zone=(pos.y()-rect.top())*4/qMax(1,rect.height());
        if(zone==1 || zone==2){
            const QRect cell=QRect(0,rect.top(),width,rect.height()).adjusted(1,1,-1,-1);
            below=true;
            if(target->data(0,SceneTree::GroupRole).toBool()){parent=object;return place(cell);}
            // A set dropped on a set's middle locks it (lockDropped).
            if(!dragged->data(0,SceneTree::GroupRole).toBool())return false;
            if(zone==1){below=false;before=object;return place(QRect(0,rect.top(),width,2));}
            after=object;return place(cell);
        }
        below=zone>=3;
        if(!below){before=object;return place(QRect(0,rect.top(),width,2));}
        if(auto next=itemBelow(target);next && !objectOf(next).isEmpty() && objectParent(next)==object && !next->isSelected()){
            before=objectOf(next);
            auto r=visualItemRect(next);return place(QRect(0,r.top(),width,2));
        }
        // Insert before the next sibling that stays, or append.
        auto up=target->parent();
        const int count=up?up->childCount():topLevelItemCount();
        for(int i=(up?up->indexOfChild(target):indexOfTopLevelItem(target))+1;i<count && before.isEmpty();++i){
            auto row=up?up->child(i):topLevelItem(i);
            if(!objectOf(row).isEmpty() && !row->isSelected())before=objectOf(row);
        }
        if(before.isEmpty())after=object;
        // Draw below an expanded set's visible descendants.
        auto end=target;
        for(bool deeper=true;deeper && end->isExpanded();){
            deeper=false;
            for(int i=end->childCount()-1;i>=0;--i)if(!end->child(i)->isHidden()){end=end->child(i);deeper=true;break;}
        }
        rect=visualItemRect(end);
        return place(QRect(0,rect.bottom()-1,width,2));
    }
    // CQAnimationSetControlTree::paintEvent outlines m_pressedRect with a
    // 2 pixel HighlightedText pen over a 50-alpha fill of the same color:
    // a thin insert line for reorders, the whole target cell for locks.
    void paintEvent(QPaintEvent *e)override{
        QTreeWidget::paintEvent(e);
        if(dropLine.isNull())return;
        QPainter p(viewport());
        QColor color=palette().color(QPalette::Active,QPalette::HighlightedText);
        QPen pen(color);pen.setWidth(2);p.setPen(pen);
        color.setAlpha(50);p.setBrush(color);
        p.drawRect(dropLine);
    }
    // QTreeModel forwards supportedDropActions to the view; the base Copy|Move
    // would make canDrop reject the retail default LinkAction drag-enter.
    Qt::DropActions supportedDropActions()const override{return Qt::CopyAction|Qt::MoveAction|Qt::LinkAction;}
    void dragEnterEvent(QDragEnterEvent *e){
        if(source(e).isEmpty() && setRow(e).isEmpty()){e->ignore();return;}
        QTreeWidget::dragEnterEvent(e);
    }
    void dragLeaveEvent(QDragLeaveEvent *e){
        clearDropLine();
        QTreeWidget::dragLeaveEvent(e);
    }
    void dragMoveEvent(QDragMoveEvent *e){
        QTreeWidget::dragMoveEvent(e);
        QTreeWidgetItem *row=nullptr;bool below=false;QRect line;
        if(reorderTarget(e,row,below,line)){
            showDropLine(line);
            e->setDropAction(Qt::MoveAction);e->accept();return;
        }
        auto target=itemAt(e->pos());auto child=key(target),parent=source(e);
        if(parent.isEmpty() || child.isEmpty() || child==parent){clearDropLine();e->ignore();return;}
        // 0x84110 marks a lock target with visualRect(index) of the hovered cell.
        showDropLine(visualRect(indexAt(e->pos())).adjusted(1,1,-1,-1));
        e->setDropAction(Qt::LinkAction);e->accept();
    }
    void dropEvent(QDropEvent *e){
        QTreeWidgetItem *row=nullptr;bool below=false;QRect line;
        const bool reorder=reorderTarget(e,row,below,line);
        clearDropLine();
        if(reorder){
            e->setDropAction(Qt::MoveAction);e->accept();
            emit setsReordered(row?row->data(0,SceneTree::TargetRole).toString():QString(),below);
            return;
        }
        auto child=key(itemAt(e->pos())),parent=source(e);
        if(parent.isEmpty() || child.isEmpty() || child==parent){e->ignore();return;}
        auto target=itemAt(e->pos());
        bool wholeSets=e->mimeData()->hasFormat("application/x-sfm-set") && target->data(0,Qt::UserRole).isValid();
        e->setDropAction(Qt::LinkAction);e->accept();emit lockDropped(child,parent,wholeSets,lockParts(target));
    }
};
// CQTabbedMainSplitterHandle::paintEvent (0x6b1120) draws the workspace dividers
// itself instead of through CQTabbedStyle::DrawSplitter. Retail never enables
// m_bLinkedDrag, so there is a single centered grip and no junction dragging.
class WorkspaceSplitterHandle final : public QSplitterHandle {
public:
    WorkspaceSplitterHandle(Qt::Orientation o,QSplitter *parent):QSplitterHandle(o,parent){}
protected:
    void paintEvent(QPaintEvent*)override{
        static const QColor dark(27,27,27),light(32,32,33),background(38,38,39);
        QPainter painter(this);
        const QRect r=rect();
        QRect grip=r;
        painter.fillRect(r,background);
        painter.setBrush(Qt::NoBrush);
        if(orientation()==Qt::Horizontal){
            painter.setPen(dark);
            painter.drawLine(0,0,0,r.height());
            painter.drawLine(r.width()-1,0,r.width()-1,r.height());
            painter.setPen(light);
            painter.drawLine(1,0,1,r.height());
            painter.drawLine(r.width()-2,0,r.width()-2,r.height());
            const int y=int(r.height()*0.5-6.0);
            grip.setTop(y);grip.setBottom(y+12);
        }else{
            painter.setPen(dark);
            painter.drawLine(QPoint(0,0),QPoint(r.width(),0));
            painter.drawLine(QPoint(0,r.height()-1),QPoint(r.width(),r.height()-1));
            painter.setPen(light);
            painter.drawLine(QPoint(0,1),QPoint(r.width(),1));
            painter.drawLine(QPoint(0,r.height()-2),QPoint(r.width(),r.height()-2));
            const int x=int(r.width()*0.5-6.0);
            grip.setLeft(x);grip.setRight(x+12);
        }
        DrawSplitterGrip_006a2bc0(&painter,orientation(),grip);
    }
};
// CQEditorLowerBarWidget / CQEditorUpperBarWidget (editorbars.cpp, 0x69d940..0x69ddf0).
// Colours from the CRT initializers 0x10a716e0 (line 104), 0x10a71700 (tall
// strip 54), 0x10a71720 (gradient top 54) and 0x10a71740 (gradient bottom 40).
// Children are placed by their owners at fixed retail positions.
struct EditorBars {
    static void paintLower(QPainter *p,const QRect &r,bool tall){
        int offset=0;
        if(tall){p->fillRect(QRect(r.left(),r.bottom()-47,r.width(),6),QColor(54,54,54));offset=6;}
        p->setPen(QColor(104,104,104));p->setBrush(Qt::NoBrush);
        p->drawLine(r.left(),r.top()+offset,r.width(),r.top()+offset);
        ++offset;
        QLinearGradient gradient(r.left(),r.top()+offset,r.left(),r.bottom()+1);
        gradient.setColorAt(0.0,QColor(54,54,54));gradient.setColorAt(1.0,QColor(40,40,40));
        p->fillRect(QRect(r.left(),r.top()+offset,r.width(),r.height()-offset),QBrush(gradient));
    }
    static void paintUpper(QPainter *p,const QRect &r,bool leftEdge,bool rightEdge){
        QLinearGradient gradient(r.left(),r.top(),r.left(),r.height());
        gradient.setColorAt(0.0,QColor(54,54,54));gradient.setColorAt(1.0,QColor(40,40,40));
        const int left=leftEdge?2:0,right=rightEdge?2:0;
        p->fillRect(QRect(left,r.top(),r.width()-left-right,r.height()),QBrush(gradient));
        p->setPen(QColor(104,104,104));p->setBrush(Qt::NoBrush);
        p->drawLine(left,r.height()-2,r.width()-right-left+1,r.height()-2);
    }
};
// Fixed 42 px (50 px tall), size hints 45/53 as in retail.
class EditorLowerBar : public QWidget {
public:
    explicit EditorLowerBar(QWidget *parent=nullptr,bool tall=false):QWidget(parent),tall(tall){
        setMinimumHeight(tall?50:42);setMaximumHeight(tall?50:42);
    }
    QSize sizeHint()const override{return QSize(1,tall?53:45);}
    QSize minimumSizeHint()const override{return QSize(1,tall?53:45);}
protected:
    void paintEvent(QPaintEvent *event)override{
        QWidget::paintEvent(event);
        QPainter p(this);EditorBars::paintLower(&p,rect(),tall);
    }
private:
    bool tall;
};
// Fixed 39 px with optional 2 px insets at the left and right edges.
class EditorUpperBar : public QWidget {
public:
    explicit EditorUpperBar(QWidget *parent=nullptr,bool leftEdge=false,bool rightEdge=false)
        :QWidget(parent),leftEdge(leftEdge),rightEdge(rightEdge){setMinimumHeight(39);setMaximumHeight(39);}
    QSize sizeHint()const override{return QSize(1,39);}
    QSize minimumSizeHint()const override{return QSize(1,39);}
protected:
    void paintEvent(QPaintEvent *event)override{
        QWidget::paintEvent(event);
        QPainter p(this);EditorBars::paintUpper(&p,rect(),leftEdge,rightEdge);
    }
private:
    bool leftEdge,rightEdge;
};
// CQTabbedMainSplitter (0x6aff30) only differs from QSplitter by its handle.
// The -qtstylesheet path keeps stock handles so the .qss can style them.
class WorkspaceSplitter final : public QSplitter {
public:
    explicit WorkspaceSplitter(Qt::Orientation o):QSplitter(o){}
protected:
    QSplitterHandle *createHandle()override{
        if(useSheets)return QSplitter::createHandle();
        return new WorkspaceSplitterHandle(orientation(),this);
    }
};
class PanelTabs : public QWidget {
    Q_OBJECT
public:
    QTabBar *bar;
    QStackedWidget *stack;
    QWidget *title;
    QMap<int,QWidget*> pages;
    bool active=false;
public:
    PanelTabs(){
        setMinimumSize(100,100);
        stack=new QStackedWidget(this);
        title=new QWidget(this);
        title->setAutoFillBackground(true);
        title->setBackgroundRole(QPalette::Dark);
        QHBoxLayout *layout=new QHBoxLayout(title);
        layout->setContentsMargins(0,0,0,0);layout->setSpacing(0);
        bar=useSheets?new QTabBar:new PanelBar;
        bar->setDocumentMode(true);bar->setExpanding(false);
        bar->setMovable(false);bar->setUsesScrollButtons(true);
        bar->setElideMode(Qt::ElideRight);
        bar->setSelectionBehaviorOnRemove(QTabBar::SelectPreviousTab);
        bar->setFocusPolicy(Qt::NoFocus);
        layout->addWidget(bar,1);
        QPushButton *close=new QPushButton;
        QIcon x;
        QString path="tools:images/valve_style/tab-closebutton";
        x.addFile(path+".png",QSize(12,12),QIcon::Normal,QIcon::Off);
        x.addFile(path+"-selected.png",QSize(12,12),QIcon::Normal,QIcon::On);
        x.addFile(path+"-hovered.png",QSize(12,12),QIcon::Active,QIcon::Off);
        x.addFile(path+"-selected-hovered.png",QSize(12,12),QIcon::Active,QIcon::On);
        // CQTitleBarCloseButton (titlebar.cpp:55-67) is a default push button
        // sized by the style, with no tooltip: only the status hint below.
        close->setIcon(x);close->setIconSize(QSize(12,12));
        layout->addWidget(close);
        // CQTabbedWindowTitleBar, CQTabbedWindowTabBar and CQTitleBarCloseButton
        // enterEvent (0x6ffc40, 0x716a50, 0x6ffb80) post this status message.
        const QString hint=tr("[CTRL]-Close closes all tabs ");
        for(QWidget *w:{title,static_cast<QWidget*>(bar),static_cast<QWidget*>(close)})w->setStatusTip(hint);
        connect(close,SIGNAL(clicked()),this,SLOT(closeSelected()));
        connect(bar,SIGNAL(currentChanged(int)),this,SLOT(selectTab(int)));
    }
    int pageAt(int i)const{return i<0 || i>=bar->count()?-1:bar->tabData(i).toInt();}
    int current()const{return pageAt(bar->currentIndex());}
    int index(int id)const{for(int i=0;i<bar->count();++i)if(pageAt(i)==id)return i;return -1;}
    void attach(int id,QWidget *page,const QString &title,int at=-1){
        bar->blockSignals(true);
        pages[id]=page;stack->addWidget(page);
        if(at<0)at=bar->count();
        bar->setTabData(bar->insertTab(at,title),id);
        bar->setCurrentIndex(at);bar->blockSignals(false);selectTab(at);
    }
    void detach(int id,QWidget *store){
        int i=index(id);if(i<0)return;
        auto widget=pages.take(id);
        bar->blockSignals(true);bar->removeTab(i);bar->blockSignals(false);
        stack->removeWidget(widget);widget->hide();widget->setParent(store);
        selectTab(bar->currentIndex());
    }
    void focusTab(int id){
        int i=index(id);if(i<0)return;
        if(bar->currentIndex()==i)selectTab(i);else bar->setCurrentIndex(i);
    }
    void highlight(bool value){if(active!=value){active=value;update();}}
    QSize sizeHint()const{return stack->sizeHint()+QSize(2,34);}
    QSize minimumSizeHint()const{return stack->minimumSizeHint().expandedTo(QSize(120,90))+QSize(2,34);}
signals:
    void selected(int);
    void closeRequest();
private slots:
    void selectTab(int index){
        int id=pageAt(index);if(id<0 || !pages.contains(id))return;
        stack->setCurrentWidget(pages[id]);
        // CQTabbedSecondaryWindow keeps its blank " " title (windows.cpp:31).
        emit selected(id);
    }
    void closeSelected(){emit closeRequest();}
protected:
    void resizeEvent(QResizeEvent*){
        title->setGeometry(3,1,width()-6,32);
        stack->setGeometry(1,32,width()-2,height()-34);
    }
    void paintEvent(QPaintEvent*){
        QPainter p(this);
        p.setPen(active?g_TabbedStyleColor_fbdc40:g_TabbedStyleColor_fbdb60);
        p.drawRect(rect().adjusted(0,0,-1,-1));
    }
};

// Retail shows title bar and tab hover help ("[CTRL]-Close closes all tabs ")
// in the main status bar even for floating frames. QStatusTipEvent stops at
// the first top-level widget, so a detached shell forwards it to the editor.
class DetachedStatusTips final:public QObject {
public:
    using QObject::QObject;
    bool eventFilter(QObject *object,QEvent *event)override{
        if(event->type()!=QEvent::StatusTip || !object->isWidgetType())return false;
        auto parent=static_cast<QWidget*>(object)->parentWidget();
        auto main=parent?qobject_cast<QMainWindow*>(parent->window()):nullptr;
        if(!main)return false;
        main->statusBar()->showMessage(static_cast<QStatusTipEvent*>(event)->tip());
        return true;
    }
};

// The leaf widgets live for the full session. Moving or closing a tab never
// recreates its controls or transfers their state to another document.
class PanelWorkspace:public QWidget {
    Q_OBJECT
public:
    enum Page { Sets,Elements,Primary,Secondary,Console,Timeline,Slides,Scripts,Options,History,Workshop,Screencast,PageCount };
    enum Place { Center,Left,Right,Above,Below,Float };
    std::function<bool(int)> canClosePage;
    QSplitter *main;
    QList<PanelTabs*> groups;
    QMap<QWidget*,QSplitter*> floating;
    QStringList names;
    QMap<int,QWidget*> pages;
    QWidget *store;
    bool restoring=false;
    explicit PanelWorkspace(QWidget *parent):QWidget(parent){
        names<<"Animation Set Editor"<<"Element Viewer"<<"Primary Viewport"<<"Secondary Viewport"<<"Console"<<"Timestrip"<<"Screencast Slides"<<"Script Editor";
        // cqsfmcontroller/ctor.cpp:76 registers the "Screencast" settings tab.
        names<<"Options"<<"Undo Editor"<<"Workshop"<<"Screencast";
        store=new QWidget(this);store->hide();
        auto frame=new QVBoxLayout(this);frame->setContentsMargins(3,0,3,0);
        main=splitter(Qt::Horizontal);frame->addWidget(main);
        qApp->installEventFilter(this);
        // shared/cqsfmcontroller/ctor.cpp:42 connects focusChanged to OnFocusChanged.
        focusWatch=connect(qApp,&QApplication::focusChanged,this,[this](QWidget*,QWidget *now){followFocus(now);});
    }
    ~PanelWorkspace(){
        // Children die after this body; their focus changes must not reach followFocus.
        disconnect(focusWatch);
        qApp->removeEventFilter(this);cancelDrag();
        // Detached frames are parented to the persistent editor frame.
        const auto windows=floating.keys();floating.clear();
        for(auto shell:windows)delete shell;
    }
    QList<QWidget*> releaseWindows(){
        cancelDrag();
        // Same QMap order as write(). Only transfer the native shells.
        // Hidden (closed) windows are not saved, so they are not reused.
        const auto all=floating.keys();
        QList<QWidget*> windows;
        for(auto shell:all){
            const bool keep=!shell->isHidden();
            if(keep){shell->setUpdatesEnabled(false);windows.append(shell);}
            for(auto action:shell->actions())shell->removeAction(action);
            auto root=floating.take(shell);
            shell->layout()->removeWidget(root);
            root->setParent(store);
            if(!keep)delete shell;
        }
        return windows;
    }
    void registerPage(int id,QWidget *w){pages[id]=w;w->setParent(store);w->hide();}
#include "extension_pages.inl"
    QString title(int id)const{
        if(id>=PageCount && pages.contains(id))return pages.value(id)->windowTitle();
        return id==Workshop?tr("Steam Community"):id==History?tr("History"):id==Timeline?tr("Timeline"):names.value(id);
    }
    static QSplitter *splitter(Qt::Orientation orientation){
        auto result=new WorkspaceSplitter(orientation);result->setChildrenCollapsible(false);return result;
    }
    PanelTabs *groupOf(int id)const{
        for(auto g:groups)if(g->pages.contains(id))return g;
        return nullptr;
    }
    // A closed secondary window only hides (windows.cpp:44-51) and keeps its tabs.
    bool hiddenShell(const QWidget *g)const{
        auto shell=g?g->window():nullptr;
        return shell && floating.contains(const_cast<QWidget*>(shell)) && shell->isHidden();
    }
    bool active(int id)const{auto g=groupOf(id);return g && g->current()==id && !hiddenShell(g);}
    PanelTabs *group(QSplitter *parent,int index=-1){
        auto g=new PanelTabs;
        connect(g,SIGNAL(closeRequest()),this,SLOT(closeTab()));
        connect(g,SIGNAL(selected(int)),this,SLOT(selectPage(int)));
        if(index<0)parent->addWidget(g);else parent->insertWidget(index,g);
        groups.append(g);g->show();return g;
    }
    void attach(PanelTabs *g,int id,int index=-1){
        g->attach(id,pages[id],title(id),index);
        g->setMinimumWidth(g->pages.contains(Sets)?235:120);
        g->show();
    }
    QSplitter *newWindow(QWidget *shell=nullptr){
        if(!shell){
            // CQTabbedSecondaryWindow (windows.cpp:28-38): a Qt::Tool window
            // titled " " with 3,0,3,0 margins. x64 keeps the editor frame as
            // its parent so shells survive document reloads.
            shell=new QWidget(window(),Qt::Tool);
            shell->setProperty("sfmDetached",true);shell->setWindowIcon(window()->windowIcon());
            shell->setWindowTitle(" ");
            auto layout=new QHBoxLayout(shell);layout->setSpacing(0);layout->setContentsMargins(3,0,3,0);
        }
        if(!shell->property("sfmStatusTips").toBool() && shell->setProperty("sfmStatusTips",true)==false)
            shell->installEventFilter(new DetachedStatusTips(shell));
        auto root=splitter(Qt::Horizontal);shell->layout()->addWidget(root);
        floating[shell]=root;
        // Register the main menu shortcuts with each top-level window too.
        for(auto menu:window()->findChildren<QMenu*>())
            for(auto action:menu->actions())if(!action->shortcut().isEmpty() &&
                action->shortcutContext()==Qt::WindowShortcut)shell->addAction(action);
        return root;
    }
    void prune(QSplitter *node){
        while(node && node!=main && !floating.values().contains(node) && node->count()<2){
            auto parent=qobject_cast<QSplitter*>(node->parentWidget());if(!parent)break;
            auto sizes=parent->sizes();int i=parent->indexOf(node);
            if(node->count()){
                auto child=node->widget(0);parent->insertWidget(i,child);child->show();
            }else sizes.removeAt(i);
            node->hide();node->setParent(store);node->deleteLater();
            parent->setSizes(sizes);node=parent;
        }
        if(node && !node->count() && node!=main){
            auto shell=floating.key(node);if(shell){floating.remove(shell);shell->hide();shell->deleteLater();}
        }
    }
    void removeGroup(PanelTabs *g){
        auto parent=qobject_cast<QSplitter*>(g->parentWidget());
        groups.removeOne(g);g->hide();g->setParent(store);g->deleteLater();prune(parent);
    }
    void closePage(int id){
        if(canClosePage && !canClosePage(id))return;
        restoreFocus();auto g=groupOf(id);if(!g)return;
        g->detach(id,store);
        if(g->pages.isEmpty())removeGroup(g);
        else g->setMinimumWidth(g->pages.contains(Sets)?235:120);
        ++s.revision;
    }
    PanelTabs *split(PanelTabs *target,Place side){
        auto parent=qobject_cast<QSplitter*>(target->parentWidget());
        Qt::Orientation o=(side==Left || side==Right)?Qt::Horizontal:Qt::Vertical;
        bool after=side==Right || side==Below;
        int i=parent->indexOf(target);auto sizes=parent->sizes();
        if(parent->count()==1)parent->setOrientation(o);
        if(parent->orientation()!=o){
            auto nested=splitter(o);
            parent->insertWidget(i,nested);nested->addWidget(target);
            target->show();nested->show();parent->setSizes(sizes);
            // DockNextTo_718970 (drag3.cpp:56-68): a compass drop wraps the
            // target and the new group in a 25/75 splitter, new group a quarter.
            auto g=group(nested,after?1:0);
            if(quarterDock)nested->setSizes(after?QList<int>{750,250}:QList<int>{250,750});
            else nested->setSizes(QList<int>()<<500<<500);
            return g;
        }
        auto g=group(parent,i+int(after));
        if(quarterDock){
            // InsertIntoSplitter_718640: the new group takes the quarter-size
            // highlight extent, subtracted from the target.
            const int whole=qMax(2,sizes.value(i));
            const int extent=qMax(1,whole/4);
            sizes[i]=qMax(1,whole-extent);sizes.insert(after?i+1:i,extent);
        }else{
            // x64 tab menu Split right/below: halves.
            int width=qMax(1,sizes.value(i)/2);sizes[i]=width;sizes.insert(i,width);
        }
        parent->setSizes(sizes);return g;
    }
    // dropRect: FloatAt_718450 frame rectangle for a tab dropped away from every
    // dock target. Other floats (tab menu, double-click) keep the x64 sizing.
    void movePage(int id,PanelTabs *target,Place where,int at=-1,QPoint position=QPoint(),QRect dropRect=QRect()){
        restoreFocus();
        auto old=groupOf(id);
        if(old && old==target){
            if(where==Center){
                if(at>=0 && at<old->bar->count())old->bar->moveTab(old->index(id),at);
                old->focusTab(id);return;
            }
            if(old->pages.size()==1 && where!=Float)return;
        }
        QSize size=old?old->size():QSize(720,500);
        if(where==Float){
            auto root=newWindow();target=group(root);
            auto shell=root->window();
            if(position.isNull())position=QCursor::pos();
            QRect screen=screenForPoint(position)->availableGeometry();
            if(dropRect.isValid()){
                // x64: only keep the new frame's title bar on the screen.
                shell->resize(dropRect.size());
                shell->move(qBound(screen.left(),dropRect.x(),qMax(screen.left(),screen.right()-shell->width())),
                            qBound(screen.top(),dropRect.y(),qMax(screen.top(),screen.bottom()-30)));
            }else{
                shell->resize(size.expandedTo(QSize(380,260)).boundedTo(QSize(1250,850)));
                shell->move(qBound(screen.left(),position.x()-60,qMax(screen.left(),screen.right()-shell->width())),
                            qBound(screen.top()+30,position.y()-15,qMax(screen.top()+30,screen.bottom()-shell->height())));
            }
        }else if(!target)target=group(main);
        else if(where!=Center)target=split(target,where);
        if(old)closePage(id);
        attach(target,id,at);
        if(where==Float){target->window()->show();target->window()->raise();}
        ++s.revision;
    }
    // ShowObject_69de80: a page in the tabbed window that already has focus is
    // only selected; otherwise its window is raised and activated and the page
    // takes keyboard focus (a newly floated page too).
    PanelTabs *groupContaining(QWidget *w)const{
        for(;w;w=w->parentWidget())if(auto g=qobject_cast<PanelTabs*>(w))if(groups.contains(g))return g;
        return nullptr;
    }
    // Only the Windows menu and key commands (takeFocus) run the ShowObject focus
    // step; programmatic opens (editor modes, creation flows) leave focus alone.
    void open(int id,bool takeFocus=false){
        auto g=groupOf(id);
        if(focused && focused!=g)restoreFocus();
        const bool focusHere=g && g==groupContaining(QApplication::focusWidget());
        if(!g){
            floatPage(id);
            g=groupOf(id);if(!g)return;
        }
        // Show the hidden shell first so activated handlers see the page as active().
        if(g->window()!=window()){
            // ShowObject_69de80: raise() and show() a hidden secondary window.
            if(g->window()->isMinimized())g->window()->showNormal();
            else if(g->window()->isHidden())g->window()->show();
        }
        g->focusTab(id);
        if(g->window()!=window()){g->window()->raise();g->window()->activateWindow();}
        if(focusHere || !takeFocus)return;
        if(g->window()==window() && !window()->isActiveWindow()){window()->raise();window()->activateWindow();}
        // Activated handlers (Console input, Script Editor) may already have
        // placed the focus inside the page: keep it there.
        auto page=pages.value(id);
        auto current=page?page->window()->focusWidget():nullptr;
        if(page && !(current && (current==page || page->isAncestorOf(current))))focusPageWidget(page);
    }
    // GetDefaultTabSize of each retail tab (editor_tabs.cpp, animsetedit_ctor.cpp,
    // console.cpp, undo_editor.cpp, workshopfiles_ctor.cpp, screencast_editors.cpp,
    // wrapped_editor_c6.cpp; CQScriptEditorWidget shares 0x1019e220).
    static QSize defaultTabSize(int id){
        switch(id){
        case Elements:return QSize(300,300);
        case Primary:case Secondary:return QSize(500,300);
        case Options:return QSize(740,620);
        case Workshop:return QSize(640,600);
        case Slides:case Screencast:return QSize(625,540);
        default:return QSize(300,500);
        }
    }
    // CQTabbedEnvironmentController::ShowObject (envcontroller.cpp:42-47): a page
    // with no window opens in a new secondary window of its default tab size,
    // centred on the available geometry of the main window's screen.
    void floatPage(int id){
        if(!pages.value(id) || groupOf(id))return;
        restoreFocus();cancelDrag();
        auto root=newWindow();auto target=group(root);
        auto shell=root->window();
        auto screen=window()->screen();
        const QRect area=screen?screen->availableGeometry():desktopBounds();
        const QRect rect=QStyle::alignedRect(Qt::LeftToRight,Qt::AlignCenter,defaultTabSize(id),area);
        attach(target,id);
        shell->move(rect.topLeft());shell->resize(rect.size());
        shell->raise();shell->show();shell->activateWindow();
        ++s.revision;
    }
    bool focusedPage(int id)const{return focused && focused->current()==id;}
    void restoreFocus(){
        focused=nullptr;
        if(maximized){maximized->showNormal();maximized=nullptr;}
        for(auto item:hidden)if(item)item->show();
        hidden.clear();
        // The outer splitter must recover its width before nested dividers.
        while(!savedDividers.isEmpty()){
            auto entry=savedDividers.takeLast();
            if(entry.first)entry.first->setSizes(entry.second);
        }
    }
    void maximize(int id=Primary){
        const bool restore=focusedPage(id);
        restoreFocus();
        if(restore)return;
        open(id);auto g=groupOf(id);if(!g)return;
        focused=g;
        QWidget *child=g;
        while(auto parent=qobject_cast<QSplitter*>(child->parentWidget())){
            savedDividers.append(qMakePair(QPointer<QSplitter>(parent),parent->sizes()));
            for(int i=0;i<parent->count();++i){
                auto w=parent->widget(i);if(w!=child && !w->isHidden()){hidden.append(w);w->hide();}
            }
            child=parent;
        }
        if(g->window()!=window() && !g->window()->isMaximized()){maximized=g->window();maximized->showMaximized();}
    }
signals:
    void activated(int);
private slots:
    void selectPage(int id){if(!restoring)emit activated(id);}
    void closeTab(){
        auto g=qobject_cast<PanelTabs*>(sender());if(!g)return;
        if(QApplication::keyboardModifiers() & Qt::ControlModifier){
            auto ids=g->pages.keys();
            for(int id:ids)if(canClosePage && !canClosePage(id))return;
            for(int id:ids)closePage(id);
        }else closePage(g->current());
    }
private:
    QList<QPointer<QWidget>> hidden;
    QList<QPair<QPointer<QSplitter>,QList<int>>> savedDividers;
    QPointer<PanelTabs> focused;
    QPointer<QWidget> maximized;
#include "panel_drag.inl"
public:
#include "panel_layout.inl"
};
