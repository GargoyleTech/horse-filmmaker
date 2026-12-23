    // Retail CQWrappedExtensionEditor (0x1613d0). The wrapper is the stable
    // workspace page. A script can replace its contents without moving the tab.
    static constexpr int MaxExtensions=128;
    QMenu *extensionMenu=nullptr;
    QMap<int,QAction*> extensions;
    int extensionPage(const QString &key,const QString &label,QWidget *widget=nullptr){
        if(key=="Steam Community" || key.trimmed().isEmpty() || label.trimmed().isEmpty())return -1;
        int id=names.indexOf(key);
        if(id>=0 && id<PageCount)return -1;
        if(id<0){
            if(extensions.size()>=MaxExtensions)return -1;
            id=int(names.size());names<<key;
            auto frame=new QFrame;
            frame->setObjectName("CQPythonWrappedEditor");
            frame->setProperty("extensionEditor",true);
            frame->setProperty("creatorLookupString",key);
            (new QVBoxLayout(frame))->setContentsMargins(2,2,2,2);
            registerPage(id,frame);
            auto action=extensionMenu->addAction(label);
            action->setToolTip(key);
            connect(action,&QAction::triggered,this,[this,id]{open(id,true);});
            extensions[id]=action;
            extensionMenu->menuAction()->setVisible(true);
            if(!widget){
                auto hint=new QLabel(tr("Run the script that registers %1 to activate this panel.").arg(key));
                hint->setTextFormat(Qt::PlainText);hint->setWordWrap(true);hint->setAlignment(Qt::AlignCenter);
                frame->layout()->addWidget(hint);
            }
        }
        auto frame=pages[id];
        frame->setWindowTitle(label);
        extensions[id]->setText(QString(label).replace("&","&&"));
        if(widget){
            auto box=frame->layout();
            auto previous=box->count()?box->itemAt(0)->widget():nullptr;
            if(previous && previous!=widget){
                box->removeWidget(previous);previous->hide();
                if(previous->property("scriptTab").toBool()){
                    previous->setProperty("scriptTab",false);previous->setParent(nullptr);
                }else delete previous;
            }
            if(previous!=widget){
                widget->setParent(frame,Qt::Widget);
                box->addWidget(widget);
                widget->setProperty("scriptTab",true);
                frame->setFocusProxy(widget);
            }
            widget->show();
        }
        if(auto g=groupOf(id))g->bar->setTabText(g->index(id),label);
        return id;
    }
