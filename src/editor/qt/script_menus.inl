    // Only objects in 'objects' belong to Python. Borrowed menu entries
    // can vanish during a rescan, and the application owns the main window.
    QMap<int,QPointer<QObject>> borrowed;
    QObject *resolve(int id)const{return get(id)?get(id):borrowed.value(id).data();}
    int reference(QObject *o){
        if(!o)return 0;
        if(int id=idFor(o))return id;
        if(int id=borrowed.key(o,0))return id;
        if(serial==INT_MAX)return 0;
        borrowed[++serial]=o;
        return serial;
    }
    // EditorFrame retains the HWND across film changes. Expose the current
    // editor as the single main window, as in pyglue_app.cpp (0x15bdd0).
    ScriptResult objectInfo(QObject *o){
        if(!o)return {};
        if(o==editorFrame)o=window;
        const char *kind=qobject_cast<QMenu*>(o)?"QMenu":
            qobject_cast<QAction*>(o)?"QAction":
            qobject_cast<QMainWindow*>(o)?"QMainWindow":
            qobject_cast<QDialog*>(o)?"QDialog":o->isWidgetType()?"QWidget":"QObject";
        int handle=reference(o);
        if(o==window->scriptMenu && !origins.contains(handle)){
            origins[handle]=origin;wireMenu(handle,window->scriptMenu);
        }
        return ScriptResult::array()<<handle<<kind;
    }
    static bool reachesMenu(QMenu *from,QMenu *target){
        if(from==target)return true;
        for(auto action:from->actions())
            if(auto sub=action->menu();sub && reachesMenu(sub,target))return true;
        return false;
    }
    void keepMenu(QMenu *menu,QSet<int> &keep,QSet<QMenu*> &seen){
        if(!menu || seen.contains(menu))return;
        seen.insert(menu);
        if(int id=idFor(menu))keep.insert(root(id));
        for(auto action:menu->actions()){
            if(int id=idFor(action))keep.insert(root(id));
            if(auto sub=action->menu();sub && idFor(sub))keepMenu(sub,keep,seen);
        }
    }
    void wireMenu(int id,QMenu *menu){
        QObject::connect(menu,&QMenu::aboutToShow,this,[this,id]{fire(id,"aboutToShow");});
        QObject::connect(menu,&QMenu::aboutToHide,this,[this,id]{fire(id,"aboutToHide");});
        QObject::connect(menu,&QMenu::triggered,this,[this,id](QAction *a){
            if(subscriptions.value(id).contains("triggered"))fire(id,"triggered",{reference(a)});
        });
        QObject::connect(menu,&QMenu::hovered,this,[this,id](QAction *a){
            if(subscriptions.value(id).contains("hovered"))fire(id,"hovered",{reference(a)});
        });
    }
    void wireAction(int id,QAction *action){
        action->setProperty("sfmScriptAction",true);
        QObject::connect(action,&QAction::triggered,this,[this,id](bool b){fire(id,"triggered",{b});});
        QObject::connect(action,&QAction::toggled,this,[this,id](bool b){fire(id,"toggled",{b});});
        QObject::connect(action,&QAction::hovered,this,[this,id]{fire(id,"hovered");});
        QObject::connect(action,&QAction::changed,this,[this,id]{fire(id,"changed");});
    }
    // Retail PySide wraps the editor's own QMenu and QAction objects
    // (pyglue_app.cpp 0x15bdd0, 0x15be80), so scripts can connect to their
    // signals. Hook borrowed objects lazily on the first connection. The
    // callbacks are queued for the next safe tick and never mutate the action.
    QSet<int> hooked;
    void hookBorrowed(int id,QObject *o){
        if(hooked.contains(id))return;
        if(auto menu=qobject_cast<QMenu*>(o);menu && menu==window->scriptMenu){
            if(!origins.contains(id)){origins[id]=origin;wireMenu(id,menu);}
            hooked.insert(id);return;
        }
        if(auto action=qobject_cast<QAction*>(o);action && action->property("sfmScriptAction").toBool())return;
        hooked.insert(id);
        if(!origins.contains(id))origins[id]=origin;
        auto on=[this,id](const char *name){return subscriptions.value(id).contains(name);};
        if(auto menu=qobject_cast<QMenu*>(o)){
            QObject::connect(menu,&QMenu::aboutToShow,this,[this,id,on]{if(on("aboutToShow"))fire(id,"aboutToShow");});
            QObject::connect(menu,&QMenu::aboutToHide,this,[this,id,on]{if(on("aboutToHide"))fire(id,"aboutToHide");});
            QObject::connect(menu,&QMenu::triggered,this,[this,id,on](QAction *a){if(on("triggered"))fire(id,"triggered",{reference(a)});});
            QObject::connect(menu,&QMenu::hovered,this,[this,id,on](QAction *a){if(on("hovered"))fire(id,"hovered",{reference(a)});});
        }else if(auto action=qobject_cast<QAction*>(o)){
            QObject::connect(action,&QAction::triggered,this,[this,id,on](bool b){if(on("triggered"))fire(id,"triggered",{b});});
            QObject::connect(action,&QAction::toggled,this,[this,id,on](bool b){if(on("toggled"))fire(id,"toggled",{b});});
            QObject::connect(action,&QAction::hovered,this,[this,id,on]{if(on("hovered"))fire(id,"hovered");});
            QObject::connect(action,&QAction::changed,this,[this,id,on]{if(on("changed"))fire(id,"changed");});
        }
    }
    // Retail PySide parents static message and input dialogs to the
    // caller's widget. The bridge receives no parent, so prefer the script
    // dialog being executed, then a focused script-owned window.
    QWidget *dialogParent(QWidget *fallback)const{
        for(int i=stack.size()-1;i>=0;--i)if(stack[i] && stack[i]->isVisible())return stack[i];
        if(auto w=QApplication::activeWindow();w && w->isVisible() && idFor(w))return w;
        return fallback;
    }
