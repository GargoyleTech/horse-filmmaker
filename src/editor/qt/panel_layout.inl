    void clear(){
        restoreFocus();cancelDrag();
        const auto all=groups;
        for(auto g:all){
            auto ids=g->pages.keys();for(int id:ids)g->detach(id,store);
        }
        groups.clear();
        const auto windows=floating.keys();floating.clear();
        for(auto shell:windows)delete shell;
        while(main->count())delete main->widget(0);
    }
    // Same Splitters/TabWindow/lookupString hierarchy as the retail INIs.
    void readTree(QSettings &file,QString path,QSplitter *parent,int depth=0){
        if(depth>64)return;
        int count=qBound(0,file.value(path+"size").toInt(),int(PageCount)+MaxExtensions);
        parent->setOrientation(file.value(path+"Orientation",2).toInt()==1?Qt::Horizontal:Qt::Vertical);
        QList<int> sizes;
        for(int i=1;i<=count;++i){
            QString key=path+QString::number(i)+"/";
            QString nested=key+"Splitter/Splitters/";
            if(file.contains(nested+"size")){
                auto split=splitter(Qt::Vertical);
                readTree(file,nested,split,depth+1);
                if(!split->count()){delete split;continue;}
                parent->addWidget(split);split->show();
            }else{
                auto tabs=key+"TabWindow/";
                int n=qBound(0,file.value(tabs+"Tabs/size").toInt(),int(PageCount)+MaxExtensions);
                PanelTabs *g=nullptr;
                for(int j=1;j<=n;++j){
                    QString page=file.value(tabs+"Tabs/"+QString::number(j)+"/lookupString").toString();
                    int id=page=="Steam Community"?int(Workshop):page=="Keyboard Shortcuts"?int(Options):names.indexOf(page);
                    if(id<0){
                        auto label=file.value(tabs+"Tabs/"+QString::number(j)+"/extensionTitle").toString();
                        // CQTabbedWindow::RestoreState: retail INIs flag extension
                        // tabs with extensionEditor and title them "Extension Tab".
                        if(label.isEmpty() && file.value(tabs+"Tabs/"+QString::number(j)+"/extensionEditor",false).toBool())
                            label=tr("Extension Tab");
                        if(!label.isEmpty())id=extensionPage(page,label);
                    }
                    if(id<0 || groupOf(id))continue;
                    if(!g)g=group(parent);
                    attach(g,id);
                }
                if(!g)continue;
                g->bar->setCurrentIndex(qBound(0,file.value(tabs+"currentTab",0).toInt(),g->bar->count()-1));
            }
            sizes.append(10*qBound(1,file.value(key+"Size",500).toInt(),1000));
        }
        parent->setSizes(sizes);
    }
    void writeTree(QSettings &file,QString path,QSplitter *parent)const{
        file.setValue(path+"size",parent->count());
        file.setValue(path+"Orientation",int(parent->orientation()));
        auto sizes=parent->sizes();int total=0;for(int n:sizes)total+=n;
        for(int i=0;i<parent->count();++i){
            auto key=path+QString::number(i+1)+"/";
            file.setValue(key+"Size",total?qRound(sizes[i]*1000./total):500);
            auto widget=parent->widget(i);
            if(auto sub=qobject_cast<QSplitter*>(widget))writeTree(file,key+"Splitter/Splitters/",sub);
            else if(auto g=qobject_cast<PanelTabs*>(widget)){
                auto tabs=key+"TabWindow/";
                file.setValue(tabs+"currentTab",g->bar->currentIndex());
                file.setValue(tabs+"Tabs/size",g->bar->count());
                for(int t=0;t<g->bar->count();++t){
                    const auto prefix=tabs+"Tabs/"+QString::number(t+1)+"/";
                    int id=g->pageAt(t);
                    file.setValue(prefix+"lookupString",names[id]);
                    // CQTabbedWindow::SaveState writes this flag for every tab.
                    file.setValue(prefix+"extensionEditor",id>=PageCount);
                    if(id>=PageCount)file.setValue(prefix+"extensionTitle",title(id));
                    else file.remove(prefix+"extensionTitle");
                }
            }
        }
    }
    // Retail stores window rectangles in thousandths of the primary
    // available desktop. Keep Qt geometry too for native round trips.
    static QRect desktopBounds(){
        auto screen=QGuiApplication::primaryScreen();
        return screen?screen->availableGeometry():QRect(0,0,1920,1080);
    }
    static QRect percentageGeometry(QRect rect){
        QRect desktop=desktopBounds();int w=qMax(1,desktop.width()),h=qMax(1,desktop.height());
        return QRect(int(qint64(rect.x())*1000/w),int(qint64(rect.y())*1000/h),
                     int(qint64(rect.width())*1000/w),int(qint64(rect.height())*1000/h));
    }
    static QRect desktopGeometry(QRect rect){
        QRect desktop=desktopBounds();int w=qMax(1,desktop.width()),h=qMax(1,desktop.height());
        return QRect(int(qint64(rect.x())*w/1000),int(qint64(rect.y())*h/1000),
                     int(qint64(rect.width())*w/1000),int(qint64(rect.height())*h/1000));
    }
    bool read(QSettings &file,QString key,QList<QWidget*> *previous=nullptr){
        if(!file.contains(key+"MainWindow/Splitters/size"))return false;
        restoring=true;setUpdatesEnabled(false);clear();
        readTree(file,key+"MainWindow/Splitters/",main);
        int count=qBound(0,file.value(key+"SecondaryWindows/size").toInt(),int(PageCount)+MaxExtensions);
        for(int i=1;i<=count;++i){
            QString path=key+"SecondaryWindows/"+QString::number(i)+"/";
            QWidget *reuse=previous && !previous->isEmpty()?previous->takeFirst():nullptr;
            auto root=newWindow(reuse);auto shell=root->window();
            readTree(file,path+"Splitters/",root);
            if(!root->count()){floating.remove(shell);delete shell;continue;}
            if(reuse){
                // Do not restoreGeometry or show a minimized window on reload.
                root->show();shell->layout()->activate();shell->setUpdatesEnabled(true);
                continue;
            }
            shell->resize(700,490);
            QByteArray geometry=file.value(path+"geometry").toByteArray();
            if(geometry.isEmpty() || !shell->restoreGeometry(geometry)){
                QRect rect=desktopGeometry(file.value(path+"SecondaryWindowPercentageGeometry",QRect(100,100,800,800)).toRect());
                if(rect.isValid())shell->setGeometry(rect);
            }
            shell->show();
        }
        setUpdatesEnabled(true);restoring=false;++s.revision;
        return !groups.isEmpty();
    }
    void write(QSettings &file,QString key){
        restoreFocus();
        // A drag's placeholder tab (PreviewTab) is never saved.
        removeTabPreview();
        file.remove(key.left(key.size()-1));
        writeTree(file,key+"MainWindow/Splitters/",main);
        // SaveLayout uses GetSecondaryWindows(true): closed (hidden) windows are skipped.
        QList<QWidget*> shown;
        for(auto shell:floating.keys())if(!shell->isHidden())shown.append(shell);
        file.setValue(key+"SecondaryWindows/size",int(shown.size()));
        int i=0;
        for(auto shell:shown){
            QString path=key+"SecondaryWindows/"+QString::number(++i)+"/";
            file.setValue(path+"geometry",shell->saveGeometry());
            file.setValue(path+"SecondaryWindowPercentageGeometry",percentageGeometry(shell->geometry()));
            writeTree(file,path+"Splitters/",floating.value(shell));
        }
    }
    void preset(int number){
        QSettings file(stockContentRoot("platform")+QString("/tools/layouts/sfm/layout%1.ini").arg(number),QSettings::IniFormat);
        if(read(file,QString("Layouts_9/%1/").arg(number)))return;
        // CQSFMController::ApplyDefaultLayout (sfm_controller_r8d.cpp:9-62),
        // used for slots 6-10 that have no stock layoutN.ini: a vertical root
        // with a 33/66 top row over a full-width tab type 3 window at 60/40.
        // Pages go by GetTabType in registration order (cqsfmcontroller/
        // ctor.cpp:65-84): type 1 Element Viewer, Animation Set Editor; type 2
        // Primary Viewport (0x105d3960 returns 2), Console; type 3 Timestrip.
        // AddPage keeps the first page added current. x64: the Secondary
        // Viewport (also type 2) stays closed; it opens from the View menu.
        clear();main->setOrientation(Qt::Vertical);
        auto top=splitter(Qt::Horizontal);main->addWidget(top);
        auto g=group(top);attach(g,Elements);attach(g,Sets);g->bar->setCurrentIndex(0);
        g=group(top);attach(g,Primary);attach(g,Console);g->bar->setCurrentIndex(0);
        attach(group(main),Timeline);
        main->setSizes(QList<int>()<<6000<<4000);top->setSizes(QList<int>()<<3300<<6600);
    }
