    int pressed=-1;
    QPoint origin;
    QRubberBand *band=0;
    QLabel *dragTab=nullptr;
    QPoint tabHotspot;
    // CQTabbedWindowDragWindow m_pSourceTabBar/m_nSourceIndex/m_sourceRect
    // (drag.cpp:69-99) and m_pPreviewTabBar (drag2.cpp:11-53). x64 keeps the
    // page in its source group during the drag: the source tab is moved live,
    // and other bars get a placeholder tab whose data is PreviewTab.
    QPointer<PanelTabs> dragSource,previewGroup;
    int sourceIndex=-1;
    QRect sourceRect;
    enum { PreviewTab=-2 };
    // QApplication::focusChanged hookup for the active-pane border.
    QMetaObject::Connection focusWatch;
    // CQTabbedWindowDragOverlayWindow buttons 1-4 (0x719290): 32x32
    // targets 30 px inside each edge dock the tab along the whole window.
    QLabel *edgeTargets[4]={nullptr,nullptr,nullptr,nullptr};
    QRect edgeArea;
    int edgeHover=-1;
    // Buttons 3c (centre), 2c/30/34/38 (left/above/right/below) of the same
    // overlay: a compass centred on the hovered tabbed window, 5 px apart.
    QLabel *compassTargets[5]={nullptr,nullptr,nullptr,nullptr,nullptr};
    QRect compassArea;
    bool compassEdges=false;
    int compassHover=-1;
    // Set while a compass side drop runs movePage: split() then gives the
    // new group the retail quarter (drag3.cpp) instead of the menu's half.
    bool quarterDock=false;
    static QRect compassTarget(QRect area,int i){
        // Update_719290 positions, including QRect::right()/bottom() + 5.
        QRect r(area.left()+(area.width()-32)/2,area.top()+(area.height()-32)/2,32,32);
        static const QPoint step[5]={{0,0},{-37,0},{0,-37},{36,0},{0,36}};
        return r.translated(step[i]);
    }
    static void showDropTarget(QLabel *&t,QRect geometry,bool hover){
        const QPixmap normal("tools:images/valve_style/tab_destination.png");
        const QPixmap hovered("tools:images/valve_style/tab_destination_hovered.png");
        if(!t){
            t=new QLabel(nullptr,Qt::ToolTip|Qt::FramelessWindowHint|
                         Qt::WindowTransparentForInput|Qt::WindowDoesNotAcceptFocus);
            t->setAttribute(Qt::WA_TransparentForMouseEvents);
            t->setAttribute(Qt::WA_ShowWithoutActivating);
            t->setAttribute(Qt::WA_TranslucentBackground);
            t->setAlignment(Qt::AlignCenter);
        }
        const QPixmap &icon=hover?hovered:normal;
        if(icon.isNull()){
            t->setPixmap({});t->setAutoFillBackground(true);
            t->setStyleSheet(hover?"background:#d08040;border:1px solid white;":"background:#606060;border:1px solid white;");
        }else t->setPixmap(icon);
        t->setGeometry(geometry);t->show();t->raise();
    }
    static QRect edgeTarget(QRect area,int side){
        QRect r(0,0,32,32);r.moveCenter(area.center());
        if(side==0)r.moveLeft(area.left()+30);
        else if(side==1)r.moveTop(area.top()+30);
        else if(side==2)r.moveRight(area.right()-30);
        else r.moveBottom(area.bottom()-30);
        return r;
    }
    QSplitter *rootAt(QWidget *w)const{
        if(!w)return nullptr;
        auto top=w->window();
        return top==window()?main:floating.value(top,nullptr);
    }
    void showEdgeTargets(){
        for(int i=0;i<4;++i){
            if(edgeArea.isNull()){if(edgeTargets[i])edgeTargets[i]->hide();continue;}
            showDropTarget(edgeTargets[i],edgeTarget(edgeArea,i),i==edgeHover);
        }
        for(int i=0;i<5;++i){
            if(compassArea.isNull() || (i && !compassEdges)){if(compassTargets[i])compassTargets[i]->hide();continue;}
            showDropTarget(compassTargets[i],compassTarget(compassArea,i),i==compassHover);
        }
    }
    // CQTabbedWindowDragWindow::DockInSplitter (0x7188d0) and
    // InsertIntoSplitter (0x718640): the new group takes a quarter.
    void dockAtEdge(int id,QSplitter *root,Place side){
        restoreFocus();
        auto old=groupOf(id);
        if(old && old->pages.size()==1 && root->count()==1 && root->widget(0)==old)return;
        const Qt::Orientation o=(side==Left || side==Right)?Qt::Horizontal:Qt::Vertical;
        const bool first=side==Left || side==Above;
        const int total=qMax(2,o==Qt::Horizontal?root->width():root->height());
        const int extent=qMax(1,total/4);
        auto sizes=root->sizes();
        if(root->count()==1)root->setOrientation(o);
        PanelTabs *g=nullptr;
        if(root->orientation()==o){
            int n=first?0:int(sizes.size())-1;
            if(n>=0)sizes[n]=qMax(1,sizes[n]-extent);
            g=group(root,first?0:-1);
            if(first)sizes.prepend(extent);else sizes.append(extent);
            // A lone child's size was read on the old axis before the
            // orientation flip, so use the new-axis total directly.
            if(sizes.size()==2 && root->count()==2)
                sizes=first?QList<int>{extent,total-extent}:QList<int>{total-extent,extent};
            root->setSizes(sizes);
        }else{
            auto inner=splitter(root->orientation());
            while(root->count()){auto w=root->widget(0);inner->addWidget(w);w->show();}
            inner->setSizes(sizes);
            root->setOrientation(o);root->addWidget(inner);inner->show();
            g=group(root,first?0:-1);
            root->setSizes(first?QList<int>{extent,total-extent}:QList<int>{total-extent,extent});
        }
        if(old)closePage(id);
        attach(g,id);g->focusTab(id);
        ++s.revision;
    }
    // Index of the live preview tab in g: the dragged tab itself in its source
    // group, otherwise the PreviewTab placeholder.
    int previewIndex(PanelTabs *g)const{
        if(!g)return -1;
        if(g==dragSource)return g->index(pressed);
        for(int i=0;i<g->bar->count();++i)if(g->bar->tabData(i).toInt()==PreviewTab)return i;
        return -1;
    }
    // RemovePreviewPage: the source tab returns to its original index.
    void removeTabPreview(){
        PanelTabs *g=previewGroup;previewGroup=nullptr;
        if(!g || !groups.contains(g))return;
        QSignalBlocker block(g->bar);
        int i=g==dragSource?g->index(pressed):previewIndex(g);
        if(i<0)return;
        if(g!=dragSource)g->bar->removeTab(i);
        else if(sourceIndex>=0 && i!=sourceIndex)g->bar->moveTab(i,qMin(sourceIndex,g->bar->count()-1));
    }
    // InsertPreviewTab_717db0: before or after the hovered tab's centre, or
    // appended over the empty part of the bar.
    void insertTabPreview(PanelTabs *g,QPoint global){
        removeTabPreview();
        if(!g || !groups.contains(g))return;
        auto bar=g->bar;
        const QPoint pos=bar->mapFromGlobal(global);
        const int hovered=bar->tabAt(pos);
        int at=bar->count();
        if(hovered>=0){
            const QRect r=bar->tabRect(hovered);
            at=pos.x()<(r.left()+r.right())/2?hovered:hovered+1;
        }
        QSignalBlocker block(bar);
        if(g==dragSource){
            const int from=g->index(pressed);if(from<0)return;
            if(at>from)--at;
            at=qBound(0,at,bar->count()-1);
            if(at!=from)bar->moveTab(from,at);
        }else bar->setTabData(bar->insertTab(at,title(pressed)),int(PreviewTab));
        previewGroup=g;
    }
    // MovePreviewTab_717d10: swap with the hovered tab once the dragged tab
    // (pointer minus hotspot, drag window width) straddles its centre.
    void moveTabPreview(PanelTabs *g,QPoint global){
        auto bar=g->bar;
        const QPoint pos=bar->mapFromGlobal(global);
        const int hovered=bar->tabAt(pos),current=previewIndex(g);
        if(hovered<0 || current<0 || hovered==current)return;
        const QRect r=bar->tabRect(hovered);
        const int centre=(r.left()+r.right())/2;
        const int left=pos.x()-tabHotspot.x(),right=left+(dragTab?dragTab->width():r.width());
        if((left<centre && pos.x()>=centre) || (right>centre && pos.x()<=centre)){
            QSignalBlocker block(bar);bar->moveTab(current,hovered);
        }
    }
    // FloatAt_718450: a 400x300 secondary window placed so the tab stays under
    // the pointer (pointer - hotspot - SM_CXBORDER, SM_CYCAPTION).
    QRect floatRect(QPoint global)const{
        const int caption=qMax(0,QApplication::style()->pixelMetric(QStyle::PM_TitleBarHeight));
        return QRect(global-tabHotspot-QPoint(1,caption),QSize(400,300));
    }
    void cancelDrag(bool revert=false){
        const int page=pressed;
        // RevertDragging skips the animation when the tab already sits at its
        // source index in the source bar.
        const bool home=dragSource && previewGroup==dragSource && dragSource->index(page)==sourceIndex;
        removeTabPreview();
        pressed=-1;
        for(auto &t:edgeTargets)if(t){delete t;t=nullptr;}
        for(auto &t:compassTargets)if(t){delete t;t=nullptr;}
        edgeArea=QRect();edgeHover=-1;
        compassArea=QRect();compassHover=-1;compassEdges=false;
        if(dragTab){
            QLabel *ghost=dragTab;dragTab=nullptr;
            if(revert && !home && ghost->isVisible() && sourceRect.isValid()){
                // RevertDragging (drag.cpp:69-99): a 150 ms geometry animation back
                // to the source tab, then FinalizeDraggingAfterRevertAnimation
                // reselects the page in its source window.
                auto animation=new QPropertyAnimation(ghost,"geometry",ghost);
                animation->setDuration(150);
                animation->setStartValue(ghost->geometry());animation->setEndValue(sourceRect);
                connect(animation,&QAbstractAnimation::finished,ghost,&QObject::deleteLater);
                QPointer<PanelTabs> back(dragSource.data());
                connect(animation,&QAbstractAnimation::finished,this,[this,back,page]{
                    if(back && groups.contains(back.data()) && back->pages.contains(page) && back->current()!=page)back->focusTab(page);
                });
                animation->start();
            }else delete ghost;
        }
        dragSource=nullptr;sourceIndex=-1;sourceRect=QRect();
        if(band){band->hide();delete band;band=0;}
    }
    // CQSFMController::OnFocusChanged (sfm_controller_r4.cpp:127-170): the
    // tabbed window holding the focus widget is the active one; focus outside
    // every tabbed window clears it. Popups (menus, combo lists) are ignored.
    void followFocus(QWidget *now){
        if(now && now->window() && (now->window()->windowType()==Qt::Popup ||
                                    now->window()->windowType()==Qt::ToolTip))return;
        PanelTabs *found=nullptr;
        for(QWidget *v=now;v;v=v->parentWidget()){
            auto g=qobject_cast<PanelTabs*>(v);
            if(g && groups.contains(g)){found=g;break;}
        }
        for(auto g:groups)g->highlight(g==found);
    }
    // Retail CQTabbedToolButton (toolbutton.cpp:13) is StrongFocus, so a
    // click on a panel bar button makes OnFocusChanged activate that panel.
    // x64 focuses the button itself, as retail does (unless focus is already
    // in the group): the panel's own bindings stay live, and focus never
    // lands in a filter field that would swallow single-key global shortcuts.
    void focusFromToolButton(QWidget *widget){
        auto button=qobject_cast<QToolButton*>(widget);
        if(!button || !button->isEnabled() || (button->focusPolicy()&Qt::ClickFocus))return;
        PanelTabs *group=nullptr;
        for(QWidget *v=button->parentWidget();v;v=v->parentWidget()){
            auto g=qobject_cast<PanelTabs*>(v);
            if(g && groups.contains(g)){group=g;break;}
            // Qt's own NoFocus buttons (line edit clear/action icons, tab bar
            // scroll arrows, spin box and scroll area parts) and dialog
            // buttons are not panel tool buttons: leave focus where it is.
            if(qobject_cast<QLineEdit*>(v) || qobject_cast<QTabBar*>(v) || qobject_cast<QAbstractSpinBox*>(v) ||
               qobject_cast<QDialog*>(v) || v->isWindow())return;
            // Panel content (preset pages, trees) lives in the viewport; only
            // the scroll bars and corner widget are Qt's own parts.
            if(auto area=qobject_cast<QAbstractScrollArea*>(v); area && !area->viewport()->isAncestorOf(button))return;
        }
        if(!group || group->bar->isAncestorOf(button))return;
        auto focus=QApplication::focusWidget();
        if(focus && group->isAncestorOf(focus))return;
        button->setFocus(Qt::MouseFocusReason);
    }
    // ShowObject_69de80 ends with pWidget->setFocus. Pages are containers, so
    // the focus goes to the page's focus proxy or first tab-focusable child.
    static void focusPageWidget(QWidget *page){
        if(!page)return;
        if(page->focusProxy() || page->focusPolicy()!=Qt::NoFocus){page->setFocus(Qt::OtherFocusReason);return;}
        int guard=0;
        for(QWidget *w=page->nextInFocusChain();w && w!=page && guard<4096;w=w->nextInFocusChain(),++guard){
            if(!page->isAncestorOf(w) || !w->isVisible() || !w->isEnabled() || !(w->focusPolicy()&Qt::TabFocus))continue;
            w->setFocus(Qt::OtherFocusReason);return;
        }
        page->setFocus(Qt::OtherFocusReason);
    }
    // Retail CQTabbedWindowTabBar::mouseMoveEvent (0x716d00). Keep
    // the source tab under the pointer alongside our docking outline.
    void startTabPreview(PanelTabs *source){
        auto bar=source->bar;
        auto rect=bar->tabRect(source->index(pressed));
        dragSource=source;sourceIndex=source->index(pressed);tabHotspot=QPoint();
        if(rect.isEmpty())return;
        sourceRect=rect.translated(bar->mapToGlobal(QPoint()));
        // The source bar holds the preview at the start (m_pPreviewTabBar).
        previewGroup=source;
        tabHotspot=bar->mapFromGlobal(origin)-rect.topLeft();
        dragTab=new QLabel(nullptr,Qt::ToolTip|Qt::FramelessWindowHint|
                           Qt::WindowTransparentForInput|Qt::WindowDoesNotAcceptFocus);
        dragTab->setAttribute(Qt::WA_TransparentForMouseEvents);
        dragTab->setAttribute(Qt::WA_ShowWithoutActivating);
        dragTab->setAttribute(Qt::WA_TranslucentBackground);
        dragTab->setWindowOpacity(0.7);
        dragTab->setPixmap(bar->grab(rect));
        dragTab->resize(rect.size());
    }
    struct Drop {
        PanelTabs *target=nullptr;
        QSplitter *edge=nullptr;
        Place place=Float;
        int at=-1;
        bool bar=false;	// over a tab bar strip: live preview tab (Slot50_717fb0)
        QRect preview;
    };
    Drop hit(QPoint point){
        Drop d;
        d.preview=floatRect(point);
        QWidget *w=QApplication::widgetAt(point);
        edgeArea=QRect();edgeHover=-1;
        // Retail hides the window-edge targets over a tab bar.
        auto root=rootAt(w);
        bool overBar=false;
        for(auto g:groups)if(w && (g->bar==w || g->bar->isAncestorOf(w) ||
            (g->isAncestorOf(w) && g->mapFromGlobal(point).y()<=32)))overBar=true;
        // Update_719290: the compass centre shows over a tabbed window unless
        // the pointer is on a tab bar. The sides need pages in that window and
        // a window splitter with more than one child.
        compassArea=QRect();compassHover=-1;compassEdges=false;
        PanelTabs *under=nullptr;
        for(QWidget *v=w;v;v=v->parentWidget()){
            if((under=qobject_cast<PanelTabs*>(v)))break;
            if(v->isWindow())break;
        }
        if(under && groups.contains(under) && !overBar){
            compassArea=QRect(under->mapToGlobal(QPoint()),under->size());
            // x64: a lone tab cannot split its own group (movePage), so hide those sides.
            compassEdges=!under->pages.isEmpty() && !(root && root->count()==1) &&
                         !(groupOf(pressed)==under && under->pages.size()==1);
        }
        if(root && root->count() && !overBar){
            edgeArea=QRect(root->mapToGlobal(QPoint()),root->size());
            static const Place sides[4]={Left,Above,Right,Below};
            for(int i=0;i<4;++i)if(edgeTarget(edgeArea,i).contains(point)){
                edgeHover=i;d.edge=root;d.place=sides[i];d.preview=edgeArea;
                if(i==0)d.preview.setWidth(edgeArea.width()/4);
                else if(i==1)d.preview.setHeight(edgeArea.height()/4);
                else if(i==2)d.preview.setLeft(edgeArea.right()-edgeArea.width()/4);
                else d.preview.setTop(edgeArea.bottom()-edgeArea.height()/4);
                return d;
            }
        }
        if(!compassArea.isNull()){
            // Compass hits (areas 5-9) win over the tab bar and floating below.
            static const Place places[5]={Center,Left,Above,Right,Below};
            for(int i=0;i<(compassEdges?5:1);++i)if(compassTarget(compassArea,i).contains(point)){
                const QRect r=compassArea;
                compassHover=i;d.target=under;d.place=places[i];d.preview=r.adjusted(4,4,-4,-4);
                // Update_719290 areas 5-8 (drag5.cpp:76-106): a quarter of the pane.
                if(i==1)d.preview.setRight(r.left()+r.width()/4);
                else if(i==2)d.preview.setBottom(r.top()+r.height()/4);
                else if(i==3)d.preview.setLeft(r.right()-r.width()/4);
                else if(i==4)d.preview.setTop(r.bottom()-r.height()/4);
                return d;
            }
        }
        while(w && !qobject_cast<PanelTabs*>(w)){
            if(w==main && !main->count()){
                d.place=Center;d.preview=QRect(main->mapToGlobal(QPoint()),main->size());return d;
            }
            if(w->isWindow())break;
            w=w->parentWidget();
        }
        auto g=qobject_cast<PanelTabs*>(w);
        if(!groups.contains(g))return d;
        QRect r(g->mapToGlobal(QPoint()),g->size());
        QPoint p=g->mapFromGlobal(point);
        if(p.y()<=32){
            d.target=g;d.place=Center;d.bar=true;
            auto bar=g->bar;
            d.at=bar->tabAt(bar->mapFromGlobal(point));
            if(d.at>=0)d.preview=bar->tabRect(d.at).translated(bar->mapToGlobal(QPoint()));
            else d.preview=QRect(r.topLeft(),QSize(r.width(),32));
            return d;
        }
        // DropAt (drag2.cpp:100-114): away from the overlay buttons and the tab
        // bars a drop floats the tab (FloatAt_718450). The former x64 quarter
        // zones of the pane body are gone.
        return d;
    }
    void tabMenu(PanelTabs *g,int id,QPoint pos){
        QMenu menu;
        auto expand=menu.addAction(focusedPage(id)?tr("Restore Panel Layout"):tr("Maximize Panel"));
        auto detach=menu.addAction(tr("Float tab"));
        auto join=menu.addMenu(tr("Move to tab group"));
        QMap<QAction*,PanelTabs*> to;
        for(auto other:groups)if(other!=g && !hiddenShell(other)){
            QStringList list;
            for(int i=0;i<other->bar->count();++i)list<<other->bar->tabText(i);
            to.insert(join->addAction(list.join(" / ")),other);
        }
        join->setEnabled(!to.isEmpty());
        auto right=menu.addAction(tr("Split right")),below=menu.addAction(tr("Split below"));
        right->setEnabled(g->pages.size()>1);below->setEnabled(g->pages.size()>1);
        menu.addSeparator();auto close=menu.addAction(tr("Close tab"));
        auto action=menu.exec(pos);
        if(action==expand)maximize(id);
        else if(action==close)closePage(id);
        else if(action==detach)movePage(id,nullptr,Float,-1,pos);
        else if(action==right || action==below)movePage(id,g,action==right?Right:Below);
        else if(to.contains(action))movePage(id,to[action],Center);
    }
    bool eventFilter(QObject *object,QEvent *event){
        if(!object->isWidgetType())return false;
        QWidget *widget=static_cast<QWidget*>(object);
        auto type=event->type();
        if(type==QEvent::Close && floating.contains(widget)){
            if(canClosePage){
                for(auto g:groups)if(g->window()==widget){
                    const auto ids=g->pages.keys();
                    for(int id:ids)if(!canClosePage(id)){event->ignore();return true;}
                }
            }
            // CQTabbedSecondaryWindow::closeEvent (windows.cpp:44-51) only hides
            // the window. Its tabs stay together and come back with it.
            cancelDrag();
            if(focused && focused->window()==widget)restoreFocus();
            widget->hide();
            event->ignore();return true;
        }
        if(pressed>=0){
            if(type==QEvent::WindowDeactivate && groupOf(pressed) && widget==groupOf(pressed)->window()){
                cancelDrag();return false;
            }
            // OnEscapeHasBeenPressed -> RevertDragging (animated).
            if(type==QEvent::KeyPress && static_cast<QKeyEvent*>(event)->key()==Qt::Key_Escape){cancelDrag(band!=nullptr);return true;}
            if(type==QEvent::MouseMove || type==QEvent::MouseButtonRelease){
                auto mouse=static_cast<QMouseEvent*>(event);
                if(type==QEvent::MouseButtonRelease && mouse->button()==Qt::LeftButton){
                    int page=pressed;bool dragging=band!=nullptr;
                    QPoint pos=mouse->globalPos();
                    auto d=dragging?hit(pos):Drop{};
                    // DropAt over a tab bar keeps the page where the live preview put it.
                    if(dragging && d.bar && d.target && previewGroup==d.target){
                        const int at=previewIndex(d.target);if(at>=0)d.at=at;
                    }
                    const QRect dropRect=floatRect(pos);
                    cancelDrag();
                    if(dragging && d.edge)dockAtEdge(page,d.edge,d.place);
                    else if(dragging && d.place==Float && !d.target)movePage(page,nullptr,Float,-1,pos,dropRect);
                    else if(dragging){
                        quarterDock=d.place!=Center;
                        movePage(page,d.target,d.place,d.at,pos);
                        quarterDock=false;
                    }
                    return true;
                }
                // Changing the active page sends synthetic, buttonless moves
                // to the old stack. Only a real release ends the drag.
                if(!(mouse->buttons()&Qt::LeftButton))return false;
                if(!band && (mouse->globalPos()-origin).manhattanLength()<QApplication::startDragDistance())return true;
                if(!band){
                    auto source=groupOf(pressed);
                    if(!source){cancelDrag();return false;}
                    startTabPreview(source);
                    band=new QRubberBand(QRubberBand::Rectangle);
                    band->setAttribute(Qt::WA_TransparentForMouseEvents);
                    band->setAttribute(Qt::WA_ShowWithoutActivating);
                }
                auto d=hit(mouse->globalPos());
                // Slot50_717fb0: over a tab bar the page is previewed in the bar
                // itself (insert, then move across tab centres); elsewhere the
                // preview tab is removed.
                if(d.bar && d.target){
                    if(previewGroup==d.target)moveTabPreview(d.target,mouse->globalPos());
                    else insertTabPreview(d.target,mouse->globalPos());
                }else removeTabPreview();
                band->setGeometry(d.preview);band->setVisible(!d.bar);showEdgeTargets();
                if(dragTab){dragTab->move(mouse->globalPos()-tabHotspot);dragTab->show();}
                return true;
            }
        }
        if(type==QEvent::Wheel){
            for(auto g:groups)if(g->bar==widget){event->accept();return true;}
            return false;
        }
        if(type==QEvent::MouseButtonPress && static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton)
            focusFromToolButton(widget);
        if(type!=QEvent::MouseButtonPress && type!=QEvent::MouseButtonDblClick && type!=QEvent::ContextMenu)return false;
        // The active border follows keyboard focus (followFocus), not presses.
        for(auto g:groups)if(g->bar==widget){
            if(type==QEvent::ContextMenu){
                auto m=static_cast<QContextMenuEvent*>(event);int id=g->pageAt(g->bar->tabAt(m->pos()));
                if(id>=0)tabMenu(g,id,m->globalPos());
                return true;
            }
            auto m=static_cast<QMouseEvent*>(event);
            int id=g->pageAt(g->bar->tabAt(m->pos()));if(id<0)return false;
            if(m->button()==Qt::MiddleButton){closePage(id);return true;}
            if(m->button()!=Qt::LeftButton)return false;
            cancelDrag();
            if(type==QEvent::MouseButtonDblClick){movePage(id,nullptr,Float,-1,m->globalPos());return true;}
            pressed=id;origin=m->globalPos();g->focusTab(id);
            auto page=g->stack->currentWidget();
            if(page && !page->isAncestorOf(QApplication::focusWidget()))page->setFocus(Qt::OtherFocusReason);
            return true;
        }
        return false;
    }
