        auto tabs=qobject_cast<QTabWidget*>(w);
        auto stackPages=qobject_cast<QStackedWidget*>(w);
        auto split=qobject_cast<QSplitter*>(w);
        auto scroll=qobject_cast<QScrollArea*>(w);
        if(tabs || stackPages || split || scroll){
            const bool inserting=op=="insertTab" || op=="insertWidget";
            auto child=qobject_cast<QWidget*>(get(inserting?b:a));
            if(op=="addTab" || op=="addWidget" || op=="setWidget" || inserting){
                if(!child || child==w || child->isAncestorOf(w) || widgetInLayout(child) ||
                   child->property("scriptTab").toBool() || qobject_cast<QDialog*>(child))
                    return fail("Invalid page, widget already in use or cyclic parent");
                auto host=containerOwner(child);
                if(host && host!=w)return fail("Widget belongs to another container");
                if(tabs){
                    if(tabs->indexOf(child)>=0)return fail("Duplicate tab");
                    return tabs->insertTab(inserting?a:tabs->count(),child,arg(inserting?2:1));
                }
                if(stackPages){
                    if(stackPages->indexOf(child)>=0)return fail("Duplicate page");
                    return stackPages->insertWidget(inserting?a:stackPages->count(),child);
                }
                if(split){
                    split->insertWidget(inserting?a:split->count(),child);return {};
                }
                if(scroll->widget()!=child){
                    // Avoid destroying the source of an in-flight Python signal.
                    if(auto old=scroll->takeWidget())old->hide();
                    scroll->setWidget(child);
                }
                return {};
            }
            if(scroll){
                if(op=="widget")return idFor(scroll->widget());
                if(op=="takeWidget"){
                    auto old=scroll->takeWidget();if(old)old->hide();return idFor(old);
                }
                if(op=="widgetResizable")return scroll->widgetResizable();
                if(op=="setWidgetResizable"){scroll->setWidgetResizable(a!=0);return {};}
                if(op=="alignment")return int(scroll->alignment());
                if(op=="setAlignment"){scroll->setAlignment(Qt::Alignment(a));return {};}
            }
            if(split){
                if(op=="count")return split->count();
                if(op=="widget")return idFor(split->widget(a));
                if(op=="indexOf")return child?split->indexOf(child):-1;
                if(op=="sizes"){
                    auto result=ScriptResult::array();
                    for(int size:split->sizes())result<<size;
                    return result;
                }
                if(op=="setSizes"){
                    QList<int> sizes;for(const auto &value:args)sizes<<qMax(0,value.toInt());
                    split->setSizes(sizes);return {};
                }
                if(op=="orientation")return int(split->orientation());
                if(op=="setOrientation"){
                    if(a!=1 && a!=2)return fail("Invalid orientation");
                    split->setOrientation(Qt::Orientation(a));return {};
                }
                if(op=="childrenCollapsible")return split->childrenCollapsible();
                if(op=="setChildrenCollapsible"){split->setChildrenCollapsible(a!=0);return {};}
                if(op=="handleWidth")return split->handleWidth();
                if(op=="setHandleWidth"){split->setHandleWidth(a);return {};}
                if(op=="isCollapsible" || op=="setCollapsible" || op=="setStretchFactor"){
                    if(a<0 || a>=split->count())return fail("Invalid splitter index");
                    if(op=="isCollapsible")return split->isCollapsible(a);
                    if(op=="setCollapsible")split->setCollapsible(a,b!=0);
                    else split->setStretchFactor(a,b);
                    return {};
                }
            }
            if(tabs || stackPages){
                if(op=="count")return tabs?tabs->count():stackPages->count();
                if(op=="widget")return idFor(tabs?tabs->widget(a):stackPages->widget(a));
                if(op=="indexOf")return !child?-1:tabs?tabs->indexOf(child):stackPages->indexOf(child);
                if(op=="currentIndex")return tabs?tabs->currentIndex():stackPages->currentIndex();
                if(op=="currentWidget")return idFor(tabs?tabs->currentWidget():stackPages->currentWidget());
                if(op=="setCurrentIndex" || op=="setCurrentWidget"){
                    if(op=="setCurrentWidget"){
                        if(!child)return fail("Expected a page");
                        a=tabs?tabs->indexOf(child):stackPages->indexOf(child);
                        if(a<0)return fail("Widget is not a page of this container");
                    }
                    if(tabs)tabs->setCurrentIndex(a);else stackPages->setCurrentIndex(a);
                    return {};
                }
                if(stackPages && op=="removeWidget"){
                    if(child && stackPages->indexOf(child)>=0)stackPages->removeWidget(child);
                    return {};
                }
            }
            if(tabs){
                if(op=="removeTab"){tabs->removeTab(a);return {};}
                if(op=="clear"){tabs->clear();return {};}
                if(op=="tabText")return tabs->tabText(a);
                if(op=="setTabText"){tabs->setTabText(a,arg(1));return {};}
                if(op=="tabToolTip")return tabs->tabToolTip(a);
                if(op=="setTabToolTip"){tabs->setTabToolTip(a,arg(1));return {};}
                if(op=="isTabEnabled")return tabs->isTabEnabled(a);
                if(op=="setTabEnabled"){tabs->setTabEnabled(a,b!=0);return {};}
                if(op=="tabPosition")return int(tabs->tabPosition());
                if(op=="setTabPosition"){
                    if(a<0 || a>3)return fail("Invalid tab position");
                    tabs->setTabPosition(QTabWidget::TabPosition(a));return {};
                }
                if(op=="tabsClosable")return tabs->tabsClosable();
                if(op=="setTabsClosable"){tabs->setTabsClosable(a!=0);return {};}
                if(op=="isMovable")return tabs->isMovable();
                if(op=="setMovable"){tabs->setMovable(a!=0);return {};}
                if(op=="documentMode")return tabs->documentMode();
                if(op=="setDocumentMode"){tabs->setDocumentMode(a!=0);return {};}
            }
        }
