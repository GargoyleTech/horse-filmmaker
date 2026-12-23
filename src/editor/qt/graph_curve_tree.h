#pragma once
// CQGraphEditorTreeView 0xca410 listens to selection changes, including
// deselection and ranges. Wait for Qt to update its current index before
// reading the selected rows, and never retain a row across a model reset.
class GraphCurveTree final : public QTreeWidget {
    QTimer pending;
    bool subtracting=false;
    static bool navigation(QKeyEvent *key){
        // Qt tags keypad Enter and navigation keys with KeypadModifier.
        const auto mods=key->modifiers() & ~Qt::KeypadModifier;
        if(key->key()==Qt::Key_Space && mods==Qt::ControlModifier)return true;
        switch(key->key()){
        case Qt::Key_Left:case Qt::Key_Right:case Qt::Key_Up:case Qt::Key_Down:
        case Qt::Key_PageUp:case Qt::Key_PageDown:case Qt::Key_Home:case Qt::Key_End:
            return !(mods&~(Qt::ControlModifier|Qt::ShiftModifier));
        case Qt::Key_Return:case Qt::Key_Enter:case Qt::Key_Escape:
            return !mods;
        default:return key->matches(QKeySequence::SelectAll);
        }
    }
    void commit(){
        if(!pending.isActive())return;
        pending.stop();if(picked)picked();
    }
    bool subtractLeaf(QTreeWidgetItem *item){
        if(!item || item->isDisabled() || !item->parent() || !item->parent()->isSelected())return false;
        auto group=item->parent();
        group->setSelected(false);
        for(int i=0;i<group->childCount();++i){
            auto child=group->child(i);
            if(!child->isDisabled())child->setSelected(child!=item);
        }
        setCurrentItem(item,0,QItemSelectionModel::NoUpdate);
        return true;
    }
    void frameCurrent(){
        commit();
        auto row=currentItem();
        if(!row || row->isDisabled() || row->childCount() || !frame)return;
        // Committing the last active component promotes the selection to
        // its parent. The current leaf still belongs to the active curves.
        if(row->isSelected() || (row->parent() && row->parent()->isSelected()))frame();
    }
public:
    std::function<void()> picked,frame,returnFocus;
    using RowCommands=QMap<QAction*,std::function<void()>>;
    std::function<void(QMenu&,QTreeWidgetItem*,RowCommands&)> layerMenu;
    GraphCurveTree(){
        setObjectName("QGraphEditorTreeView");
        setHeaderHidden(true);setColumnCount(1);setUniformRowHeights(true);
        setSelectionMode(QAbstractItemView::ExtendedSelection);
        // CreateWidgets_d54c0: frame style 0, and a double-click frames a
        // leaf (OnDoubleClicked) instead of toggling a group. Enter and
        // the branch arrow still expand or collapse groups.
        setFrameShape(QFrame::NoFrame);
        setExpandsOnDoubleClick(false);
        setFocusPolicy(Qt::StrongFocus);
        pending.setSingleShot(true);
        connect(&pending,&QTimer::timeout,this,[this]{if(picked)picked();});
        connect(this,&QTreeWidget::itemDoubleClicked,this,[this](QTreeWidgetItem *row,int){
            if(row && !row->childCount() && !row->isDisabled())frameCurrent();
        });
    }
    void queueSelection(){pending.start(0);}
    void resetPending(){pending.stop();subtracting=false;}
protected:
    bool event(QEvent *e)override{
        if(e->type()==QEvent::ShortcutOverride && navigation(static_cast<QKeyEvent*>(e))){
            e->accept();return true;
        }
        return QTreeWidget::event(e);
    }
    void keyPressEvent(QKeyEvent *e)override{
        if(navigation(e)){
            if(e->key()==Qt::Key_Space){
                auto item=currentItem();
                if(item && !item->isDisabled() && !subtractLeaf(item))item->setSelected(!item->isSelected());
                commit();e->accept();return;
            }
            if(e->key()==Qt::Key_Escape){if(returnFocus)returnFocus();e->accept();return;}
            if(e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter){
                if(auto row=currentItem();row && row->childCount())row->setExpanded(!row->isExpanded());
                else frameCurrent();
                e->accept();return;
            }
            QTreeWidget::keyPressEvent(e);commit();return;
        }
        // Keep graph key bindings available after clicking a row.
        if(e->key()<Qt::Key_Escape && !e->text().isEmpty()){e->ignore();return;}
        QTreeWidget::keyPressEvent(e);
    }
    void mousePressEvent(QMouseEvent *e)override{
        subtracting=false;
        // The popup commands apply to the existing curve selection,
        // even when invoked over an inactive row or empty area.
        if(e->button()==Qt::RightButton){e->accept();return;}
        auto item=itemAt(e->position().toPoint());
        // A fully selected group is represented by its parent alone.
        // Ctrl-clicking a starred child should remove just that component.
        if(e->button()==Qt::LeftButton && e->modifiers()==Qt::ControlModifier &&
           subtractLeaf(item)){
            subtracting=true;e->accept();return;
        }
        QTreeWidget::mousePressEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(subtracting && (e->buttons()&Qt::LeftButton)){e->accept();return;}
        QTreeWidget::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if(e->button()==Qt::RightButton){e->accept();return;}
        if(subtracting){subtracting=false;e->accept();}
        else QTreeWidget::mouseReleaseEvent(e);
        commit();
        if(e->button()==Qt::LeftButton && returnFocus)returnFocus();
    }
    void contextMenuEvent(QContextMenuEvent *e)override{
        commit();
        QMenu menu(this);
        RowCommands commands;
        auto target=e->reason()==QContextMenuEvent::Keyboard?currentItem():itemAt(e->pos());
        if(target && !target->isDisabled() && layerMenu)layerMenu(menu,target,commands);
        if(!commands.isEmpty())menu.addSeparator();
        auto fit=menu.addAction(tr("Frame Selection"));
        fit->setEnabled(!selectedItems().isEmpty());
        menu.addSeparator();
        auto all=menu.addAction(tr("Select All Curves"));
        auto none=menu.addAction(tr("Clear Curve Selection"));
        auto invert=menu.addAction(tr("Invert Curve Selection"));
        menu.addSeparator();
        auto expand=menu.addAction(tr("Expand All"));
        auto collapse=menu.addAction(tr("Collapse All"));
        auto chosen=menu.exec(e->globalPos());
        if(!chosen)return;
        if(commands.contains(chosen)){commands.value(chosen)();return;}
        if(chosen==fit){commit();if(frame)frame();return;}
        if(chosen==expand){expandAll();return;}
        if(chosen==collapse){collapseAll();return;}
        if(chosen==none)clearSelection();
        else if(chosen==all)selectAll();
        else if(chosen==invert){
            for(int n=0;n<topLevelItemCount();++n){
                auto row=topLevelItem(n);if(row->isDisabled())continue;
                bool full=row->isSelected();
                row->setSelected(!row->childCount() && !full);
                for(int i=0;i<row->childCount();++i){
                    auto child=row->child(i);
                    if(!child->isDisabled())child->setSelected(!full && !child->isSelected());
                }
            }
        }
        commit();
    }
};
