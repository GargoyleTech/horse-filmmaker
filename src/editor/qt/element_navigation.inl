    // CQPropertyEditorWidget keeps a unique history and chooses its Up
    // destination from incoming DMX references, independent of tree expansion.
    struct ElementPlace {
        QByteArray id;
        QString name,type,field;
        QString label()const{return QString("%1 (%2)").arg(name,type);}
    };
    QVector<ElementPlace> elementVisits,elementParents;
    int elementCursor=-1;
    QByteArray elementDisplayed,elementPinned;
    QToolButton *elementHome,*elementUp,*elementBack,*elementForward;
    QMenu *elementUpMenu;
    static QString displayUniqueId(const void *id){
        GUID guid;
        memcpy(&guid,id,sizeof(guid));
        return QUuid(guid).toString(QUuid::WithoutBraces);
    }
    static bool lookupElement(ElementPlace &place,int &handle){
        FieldData data={};
        if(!inspectRead || (!place.id.isEmpty() && place.id.size()!=16) ||
           !QtInspectInfo(handle,place.id.isEmpty()?nullptr:place.id.constData(),data))return false;
        place.id=QByteArray((const char*)data.id,16);
        place.name=utf((const char*)data.value);place.type=utf(data.owner);
        handle=data.handle;
        return true;
    }
    static void collectParent(void *context,const char *field,const char *type,const char *name,
                              int,const void *id,int){
        auto &parents=*static_cast<QVector<ElementPlace>*>(context);
        parents.append({QByteArray((const char*)id,16),utf(name),utf(type),utf(field)});
    }
    void navigateElement(ElementPlace place,int position=-1){
        int handle=-1;
        if(!lookupElement(place,handle)){
            // Retail SetRootFromHandle_138fc0 warns and leaves the root alone.
            QMessageBox::warning(this,tr("Root not changed..."),
                                 tr("There was no element found. The root was not changed."));
            return;
        }
        if(position>=0)elementCursor=position;
        pinElement(handle,place.name);
    }
    void elementStep(int step){
        int i=elementCursor+step;
        if(i>=0 && i<elementVisits.size())navigateElement(elementVisits[i],i);
    }
    void historyPopup(QMenu *menu,int step){
        menu->clear();
        for(int i=elementCursor+step;i>=0 && i<elementVisits.size();i+=step){
            const auto place=elementVisits[i];
            auto a=menu->addAction(place.label().replace("&","&&"));
            connect(a,&QAction::triggered,this,[this,place,i]{navigateElement(place,i);});
        }
        menu->addSeparator();
        auto reset=menu->addAction(tr("Reset History"));
        connect(reset,&QAction::triggered,this,[this]{
            if(elementCursor<0)return;
            auto current=elementVisits.at(elementCursor);
            elementVisits.clear();elementVisits.append(current);elementCursor=0;
            elementBack->setEnabled(false);elementForward->setEnabled(false);
        });
    }
    void fillParentMenu(QMenu *menu,const QVector<ElementPlace> &list,bool complete){
        menu->clear();menu->setToolTipsVisible(true);
        for(auto place:list){
            auto a=menu->addAction(place.label().replace("&","&&"));
            a->setToolTip(place.field);
            connect(a,&QAction::triggered,this,[this,place]{navigateElement(place);});
        }
        if(!complete)menu->addAction(tr("Reference list truncated"))->setEnabled(false);
    }
    void updateElementNavigation(const ElementPlace &place,int handle){
        elementHome->setEnabled(inspectRoot!=-1);
        if(!place.id.isEmpty()){
            // Stale handles must never redirect history into unrelated objects.
            for(int i=int(elementVisits.size())-1;i>=0;--i){
                int id=-1;
                if(lookupElement(elementVisits[i],id))continue;
                elementVisits.removeAt(i);
                if(i<=elementCursor)--elementCursor;
            }
            if(elementCursor<0 || elementVisits[elementCursor].id!=place.id){
                elementVisits.resize(elementCursor+1);
                for(int i=0;i<elementVisits.size();++i)if(elementVisits[i].id==place.id){
                    elementVisits.removeAt(i);break;
                }
                elementVisits.append(place);
                elementCursor=int(elementVisits.size())-1;
            }
        }
        elementBack->setEnabled(elementCursor>0);
        elementForward->setEnabled(elementCursor+1<elementVisits.size());
        // Retail UpdateHistoryButtons_13a460 attaches the history drop-down
        // only when there are more than two visits and the button is enabled.
        for(auto button:{elementBack,elementForward}){
            auto menu=button->findChild<QMenu*>(QStringLiteral("historyMenu"),Qt::FindDirectChildrenOnly);
            button->setMenu(menu && button->isEnabled() && elementVisits.size()>2?menu:nullptr);
        }
        elementParents.clear();
        bool all=true;
        if(handle!=-1 && handle!=inspectRoot)
            all=QtElementReferrers(s.film,handle,collectParent,&elementParents);
        elementUp->setEnabled(!elementParents.isEmpty());
        elementUp->setToolTip(elementParents.isEmpty()?tr("Up"):tr("Up to %1").arg(elementParents.first().label()));
        elementUp->setMenu(elementParents.size()>1?elementUpMenu:nullptr);
        elementUpMenu->setProperty("complete",all);
    }
    class ElementRootButton : public QToolButton {
    public:
        Editor *editor;
        explicit ElementRootButton(Editor *e):editor(e){setAcceptDrops(true);}
        bool sourcePlace(QDropEvent *event,ElementPlace &place){
            // The root button accepts one element from a property tree or storyboard, not
            // just this editor's tree. Resolve it in the current document.
            auto ids=event->mimeData()->data("application/x-sfm-element-ref");
            if(!event->source() || ids.size()!=16)return false;
            place.id=ids;
            int handle=-1;
            return editor->lookupElement(place,handle);
        }
        void dragEnterEvent(QDragEnterEvent *event)override{
            ElementPlace place;
            if(sourcePlace(event,place)){event->setDropAction(Qt::CopyAction);event->accept();}
        }
        void dragMoveEvent(QDragMoveEvent *event)override{
            ElementPlace place;
            if(sourcePlace(event,place)){event->setDropAction(Qt::CopyAction);event->accept();}
        }
        void dropEvent(QDropEvent *event)override{
            ElementPlace place;
            if(!sourcePlace(event,place))return;
            event->setDropAction(Qt::CopyAction);event->accept();
            // Let Qt finish the drag before replacing the source items.
            QTimer::singleShot(0,editor,[e=editor,place]{e->navigateElement(place);});
        }
    };
    struct ElementNavBar : QWidget {
        QList<QToolButton*> buttons;
        // Retail resizeEvent (0x1013a850) shows the middle buttons only when
        // the gear's left edge is past Forward's right edge + 6: width > 216.
        int sizeHintWidth()const{return 32+4*40+4*5+5;}
        QSize sizeHint()const override{return QSize(sizeHintWidth(),34);}
        void resizeEvent(QResizeEvent *ev)override{
            QWidget::resizeEvent(ev);
            int x=2;
            for(auto button:buttons){
                bool tools=button==buttons.last();
                button->move(tools?width()-button->width()-2:x,1);
                button->setVisible(tools || button==buttons.first() || width()>=sizeHintWidth());
                x+=button->width()+5;
            }
        }
    };
    void initElementBar(QVBoxLayout *layout){
        auto bar=new ElementNavBar;
        bar->setFixedHeight(34);bar->setMinimumWidth(82);
        layout->addWidget(bar);
        auto add=[&](QString text,QString iconName,bool home=false){
            QToolButton *b=home?new ElementRootButton(this):new QToolButton;
            b->setParent(bar);bar->buttons<<b;
            b->setFixedSize(home?32:40,32);
            b->setToolTip(text);b->setAccessibleName(text);b->setAutoRaise(true);
            QString base="tools:images/sfm/icon_"+iconName;
            QIcon icon(base+".png");
            icon.addFile(base+"_disabled.png",QSize(32,32),QIcon::Disabled);
            icon.addFile(base+"_activated.png",QSize(32,32),QIcon::Active);
            b->setIcon(icon);b->setIconSize(QSize(32,32));
            if(!home)b->setPopupMode(QToolButton::MenuButtonPopup);
            return b;
        };
        elementHome=add(tr("Root"),"nav_home",true);
        elementUp=add(tr("Up"),"nav_up");
        elementBack=add(tr("Back"),"nav_back");
        elementForward=add(tr("Forward"),"nav_forward");
        auto tools=add(tr("Tools"),"gear");
        connect(elementHome,&QToolButton::clicked,this,[this]{
            if(inspectRoot!=-1){fieldFilter->clear();inspectSource->setCurrentIndex(3);}
        });
        elementUpMenu=new QMenu(elementUp);
        connect(elementUpMenu,&QMenu::aboutToShow,this,[this]{
            fillParentMenu(elementUpMenu,elementParents,elementUpMenu->property("complete").toBool());
        });
        connect(elementUp,&QToolButton::clicked,this,[this]{
            if(!elementParents.isEmpty())navigateElement(elementParents.first());
        });
        auto historyButton=[&](QToolButton *button,int step){
            auto menu=new QMenu(button);menu->setObjectName(QStringLiteral("historyMenu"));button->setMenu(menu);
            connect(menu,&QMenu::aboutToShow,this,[this,menu,step]{historyPopup(menu,step);});
            connect(button,&QToolButton::clicked,this,[this,step]{elementStep(step);});
        };
        auto navigationKey=[this](QToolButton *button,const char *sequence){
            auto key=new QShortcut(QKeySequence(sequence),elementSplit);
            key->setContext(Qt::WidgetWithChildrenShortcut);
            connect(key,&QShortcut::activated,button,&QToolButton::click);
        };
        navigationKey(elementHome,"Alt+Home");navigationKey(elementUp,"Alt+Up");
        navigationKey(elementBack,"Alt+Left");navigationKey(elementForward,"Alt+Right");
        historyButton(elementBack,-1);historyButton(elementForward,1);
        auto menu=new QMenu(tools);
        tools->setMenu(menu);tools->setPopupMode(QToolButton::InstantPopup);
        auto column=[&](int index,QString label,QString key){
            auto action=menu->addAction(label);action->setCheckable(true);
            key.prepend("ElementViewer/");
            bool hidden=settings.value(key,true).toBool();
            action->setChecked(!hidden);elementData->setColumnHidden(index,hidden);
            connect(action,&QAction::toggled,this,[this,key,index](bool on){
                elementData->setColumnHidden(index,!on);sizeElementColumns();settings.setValue(key,!on);
            });
        };
        column(3,tr("Type Column"),"TypeColumnHidden");
        column(2,tr("Unique Id Column"),"UniqueIdColumnHidden");
        // The compact upper bar hides its three middle buttons. Keep all
        // destinations available, including non-default incoming references.
        auto separator=menu->addSeparator();
        auto parents=menu->addMenu(tr("Up"));
        auto back=menu->addMenu(tr("Back"));
        auto forward=menu->addMenu(tr("Forward"));
        connect(menu,&QMenu::aboutToShow,this,[this,separator,parents,back,forward]{
            const bool compact=elementBack->isHidden();
            separator->setVisible(compact);
            for(auto sub:{parents,back,forward})sub->menuAction()->setVisible(compact);
            parents->menuAction()->setEnabled(elementUp->isEnabled());
            back->menuAction()->setEnabled(elementBack->isEnabled());
            forward->menuAction()->setEnabled(elementForward->isEnabled());
        });
        connect(parents,&QMenu::aboutToShow,this,[this,parents]{
            fillParentMenu(parents,elementParents,elementUpMenu->property("complete").toBool());
        });
        connect(back,&QMenu::aboutToShow,this,[this,back]{historyPopup(back,-1);});
        connect(forward,&QMenu::aboutToShow,this,[this,forward]{historyPopup(forward,1);});
        for(auto button:bar->buttons)button->setEnabled(button==tools);
    }
