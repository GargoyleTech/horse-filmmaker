// Visible tools and active timers live until closed, stopped or the film changes.
// Python sees opaque, monotonically allocated IDs. Actual widgets remain on
// the editor thread, including during nested modal loops.
class ScriptForms : public QObject {
    struct Event { int id; QString name; QVariantList args; };
    QList<Event> pending;
    QMap<int,QSet<QString>> subscriptions;
    QMap<int,QString> origins;
    QString origin;
    bool collecting=false,hidden=false;
    // Qt inserts a private stack or viewport between a page and its owner.
    int scriptParent(QObject *o)const{
        for(auto p=o->parent();p;p=p->parent()){
            if(int id=idFor(p))return id;
            if(p->property("extensionEditor").toBool() || p==window)break;
        }
        return 0;
    }
    QWidget *containerOwner(QWidget *w)const{
        auto owner=get(scriptParent(w));
        if(auto tabs=qobject_cast<QTabWidget*>(owner);tabs && tabs->indexOf(w)>=0)return tabs;
        if(auto pages=qobject_cast<QStackedWidget*>(owner);pages && pages->indexOf(w)>=0)return pages;
        if(auto split=qobject_cast<QSplitter*>(owner);split && split->indexOf(w)>=0)return split;
        if(auto scroll=qobject_cast<QScrollArea*>(owner);scroll && scroll->widget()==w)return scroll;
        return nullptr;
    }
#include "script_menus.inl"
    int root(int id)const{
        while(auto o=get(id)){
            int parent=scriptParent(o);
            if(!parent)break;
            id=parent;
        }
        return id;
    }
    bool eventFilter(QObject *obj,QEvent *event)override{
        if(event->type()==QEvent::Hide && !collecting && !active)
            if(auto w=qobject_cast<QWidget*>(obj);w && w->isWindow())hidden=true;
        return false;
    }
    ScriptResult collect(bool success){
        collecting=true;
        hidden=false;
        QSet<int> keep;
        QSet<QMenu*> seenMenus;
        if(window)keepMenu(window->scriptMenu,keep,seenMenus);
        for(auto it=objects.cbegin();it!=objects.cend();++it){
            auto p=it.value().data();
            if(auto w=qobject_cast<QWidget*>(p);w && (w->property("scriptTab").toBool() || (w->isWindow() && !w->isHidden())))keep.insert(root(it.key()));
            if(auto t=qobject_cast<QTimer*>(p);t && t->isActive()){
                int r=root(it.key());
                if(!qobject_cast<QWidget*>(get(r)))keep.insert(r);
            }
        }
        if(!success && delivering && !pending.isEmpty()){
            if(auto timer=qobject_cast<QTimer*>(get(pending.first().id))){
                timer->stop();
                if(root(pending.first().id)==pending.first().id)keep.remove(pending.first().id);
            }
        }
        if(delivering && !pending.isEmpty())pending.removeFirst();
        for(const auto &e:pending)if(e.id)keep.insert(root(e.id));
        auto live=ScriptResult::array();
        QList<int> dead;
        for(int id:objects.keys()){
            if(get(id) && keep.contains(root(id)))live<<id;
            else dead<<id;
        }
        for(int id:dead){
            auto o=objects.take(id);
            subscriptions.remove(id);origins.remove(id);
            if(o)delete o.data();
        }
        for(int id:borrowed.keys()){
            if(borrowed.value(id))live<<id;
            else {borrowed.remove(id);subscriptions.remove(id);origins.remove(id);hooked.remove(id);}
        }
        collecting=false;
        return live;
    }
    bool delivering=false;
    int startId=0;
    QMap<int,QPointer<QObject>> objects;
    inline static int serial=0;
    QList<QDialog*> stack;
    bool failed=false;
    int depth=0;
    QObject *get(int id)const{return objects.value(id).data();}
    int idFor(QObject *p)const{return p?objects.key(p,0):0;}
    bool widgetInLayout(QWidget *w)const{
        for(auto p:objects)if(auto l=qobject_cast<QLayout*>(p.data()))
            if(l->indexOf(w)>=0)return true;
        return false;
    }
    static bool containsAncestor(QLayout *layout,QWidget *w){
        for(int i=0;i<layout->count();++i){
            auto item=layout->itemAt(i);if(!item)continue;
            if(auto child=item->widget())if(child==w || child->isAncestorOf(w))return true;
            if(auto group=item->layout())if(containsAncestor(group,w))return true;
        }
        return false;
    }
    void fire(int id,const char *signalName,const QVariantList &args={}){
        if(collecting || !resolve(id))return;
        // A previously scheduled timer can expire in another script's
        // nested dialog. Leave it for its own transaction and traceback.
        if(active!=this || (id<=startId && qobject_cast<QTimer*>(get(id)))){
            // Qt may emit while CPython has released the GIL. Deliver at
            // the next safe editor tick. Coalesce missed timer periods.
            if(!subscriptions.value(id).contains(signalName))return;
            if(qobject_cast<QTimer*>(get(id)))
                for(const auto &e:pending)if(e.id==id)return;
            // Editor actions can repeat changed or hovered many times
            // before the next tick. Collapse only an exact repeat of the
            // newest queued event for this id, so order and final state
            // survive (toggled true,false,true keeps all three). Never
            // merge into the event that is being delivered right now.
            if(borrowed.contains(id))
                for(int i=pending.size()-1;i>=(delivering?1:0);--i){
                    const auto &e=pending.at(i);if(e.id!=id)continue;
                    if(e.name==signalName && e.args==args)return;
                    break;
                }
            pending.append(Event{id,signalName,args});
            return;
        }
        if(failed)return;
        ++depth;
        bool ok=depth<=64 && scriptWidgetSignal(id,signalName,args);
        --depth;
        if(!ok){
            failed=true;
            if(!stack.isEmpty() && stack.last()->isVisible())stack.last()->reject();
        }
    }
#include "script_control_signals.inl"
#include "script_item_views.inl"
    QObject *create(QString kind,QWidget *p,QWidget *owner){
        if(kind=="QObject")return new QObject(p);
        if(kind=="QDialog")return new QDialog(p?p:owner);
        if(kind=="QWidget")return new QWidget(p);
        if(kind=="QTabWidget")return new QTabWidget(p);
        if(kind=="QStackedWidget")return new QStackedWidget(p);
        if(kind=="QSplitter")return new QSplitter(p);
        if(kind=="QScrollArea")return new QScrollArea(p);
        if(kind=="QDialogButtonBox")return new QDialogButtonBox(p);
        if(kind=="QLabel")return new QLabel(p);
        if(kind=="QLineEdit")return new QLineEdit(p);
        if(kind=="QPlainTextEdit")return new QPlainTextEdit(p);
        if(kind=="QPushButton")return new QPushButton(p);
        if(kind=="QCheckBox")return new QCheckBox(p);
        if(kind=="QRadioButton")return new QRadioButton(p);
        if(kind=="QGroupBox")return new QGroupBox(p);
        if(kind=="QSpinBox")return new QSpinBox(p);
        if(kind=="QDoubleSpinBox")return new QDoubleSpinBox(p);
        if(kind=="QSlider")return new QSlider(p);
        if(kind=="QComboBox")return new QComboBox(p);
        if(kind=="QListWidget")return new QListWidget(p);
        if(kind=="QTreeWidget")return new QTreeWidget(p);
        if(kind=="QTableWidget")return new QTableWidget(p);
        if(kind=="QProgressBar")return new QProgressBar(p);
        if(kind=="QTextEdit")return new QTextEdit(p);
        if(kind=="QToolButton")return new QToolButton(p);
        if(kind=="QProgressDialog"){
            // Stop the forced show; it appears on show() or when setValue
            // passes the minimum duration, as in PySide.
            auto d=new QProgressDialog(p?p:owner);
            d->reset();
            return d;
        }
        if(p && p->layout())return nullptr;
        if(kind=="QVBoxLayout")return new QVBoxLayout(p);
        if(kind=="QHBoxLayout")return new QHBoxLayout(p);
        if(kind=="QGridLayout")return new QGridLayout(p);
        if(kind=="QFormLayout")return new QFormLayout(p);
        return nullptr;
    }
    // CQSFMApplication (moc_CQSFMApplication.cpp) is borrowed under one handle
    // for the whole Python run, so qApp connections survive film changes.
    inline static int appId=0;
    inline static QSet<QString> appSubscriptions;
    inline static QString appOrigin;
    // qApp events still queued when the session unloads (DocumentClosed,
    // DocumentSaved before a reload) are carried into the next session.
    inline static QList<Event> appPending;
    void adoptApplication(){
        if(!appId)return;
        borrowed[appId]=qApp;
        if(!appSubscriptions.isEmpty())subscriptions[appId]=appSubscriptions;
        if(!appOrigin.isEmpty())origins[appId]=appOrigin;
        pending.append(appPending);appPending.clear();
    }
public:
    inline static ScriptForms *active=nullptr;
    inline static ScriptForms *session=nullptr;
    static void unload(){
        if(session && appId){
            appSubscriptions=session->subscriptions.value(appId);
            appOrigin=session->origins.value(appId);
            for(const auto &e:session->pending)if(e.id==appId)appPending.append(e);
        }
        delete session;session=nullptr;
    }
    // Retail emits these on qApp. Engine callbacks (map, render) can arrive
    // inside nested loops, so always queue for the next safe tick (pump).
    static void appSignal(const char *name,const QVariantList &args={}){
        const QString signal=QString::fromLatin1(name);
        if(!appId || !qApp)return;
        if(!session){
            if(!appSubscriptions.contains(signal))return;
            session=new ScriptForms;session->adoptApplication();
        }
        if(!session->borrowed.value(appId))session->adoptApplication();
        if(session->collecting || !session->subscriptions.value(appId).contains(signal))return;
        session->pending.append(Event{appId,signal,args});
    }
    static bool appSubscribed(const char *name){
        if(!appId)return false;
        const QString signal=QString::fromLatin1(name);
        return session?session->subscriptions.value(appId).contains(signal):appSubscriptions.contains(signal);
    }
    // CQSFMApplication::eventFilter (shared/cqsfmapplication/eventfilter.cpp)
    // emits KeyPressedEvent/KeyReleasedEvent; winEventFilter (wineventfilter.cpp)
    // emits Escape on WM_KEYDOWN VK_ESCAPE, Backquote on WM_KEYUP VK_OEM_3 and
    // EngineWindowGot(De)Activated on WM_ACTIVATE whose other window is the
    // engine's. Installed once qApp is first wrapped; idle unless subscribed.
    // x64: key events are reported once, at the first widget that receives
    // them, without retail's shortcut-routing exclusions. The payload is
    // QKeyEvent(type, key, modifiers, text, autorep, count) for Python.
    struct AppSignalFilter : QObject,QAbstractNativeEventFilter {
        bool eventFilter(QObject *object,QEvent *event)override{
            const auto type=event->type();
            if((type==QEvent::KeyPress || type==QEvent::KeyRelease) && object->isWidgetType()){
                const char *name=type==QEvent::KeyPress?"KeyPressedEvent":"KeyReleasedEvent";
                // First receiver only: the focus widget, else the active window.
                // Propagation to parents re-enters this filter for the same event.
                auto first=QApplication::focusWidget();
                if(!first)first=QApplication::activeWindow();
                if(object==first && appSubscribed(name)){
                    auto key=static_cast<QKeyEvent*>(event);
                    appSignal(name,QVariantList()<<int(type)<<key->key()<<int(key->modifiers().toInt())
                        <<key->text()<<key->isAutoRepeat()<<key->count());
                }
            }
            return false;
        }
        bool nativeEventFilter(const QByteArray &kind,void *message,qintptr*)override{
            if(kind!="windows_generic_MSG" || !message)return false;
            auto msg=static_cast<MSG*>(message);
            if(msg->message==WM_KEYDOWN && msg->wParam==VK_ESCAPE)appSignal("EscapeHasBeenPressed");
            else if(msg->message==WM_KEYUP && msg->wParam==VK_OEM_3)appSignal("BackquoteHasBeenPressed");
            else if(msg->message==WM_ACTIVATE && msg->lParam &&
                    (appSubscribed("EngineWindowGotActivated") || appSubscribed("EngineWindowGotDeactivated"))){
                const HWND other=HWND(msg->lParam);
                char type[16]={};DWORD pid=0;
                GetWindowThreadProcessId(other,&pid);
                if(pid==GetCurrentProcessId() && GetClassNameA(other,type,sizeof(type)) && !strcmp(type,"Valve001"))
                    appSignal(LOWORD(msg->wParam)==WA_INACTIVE?"EngineWindowGotActivated":"EngineWindowGotDeactivated");
            }
            return false;
        }
    };
    static void installAppSignalFilter(){
        static AppSignalFilter *filter=nullptr;
        if(filter || !qApp)return;
        filter=new AppSignalFilter;
        filter->setParent(qApp);
        qApp->installEventFilter(filter);
        qApp->installNativeEventFilter(filter);
    }
    // CQSFMApplication slots 16/17: LoadStyleSheets_99340 and RemoveStyleSheet.
    static void loadAppStyleSheets(){
        QString css;
        for(const auto &name:{"tools:stylesheets/valve_base.qss","tools:stylesheets/sfm.qss","tools:stylesheets/propertyeditor.qss"}){
            QFile file(QString::fromLatin1(name));
            if(file.exists() && file.open(QIODevice::ReadOnly))css+=QString::fromUtf8(file.readAll())+"\n";
            else QtConsoleLine(QString("Could not load %1\n").arg(QString::fromLatin1(name)).toUtf8().constData(),212,212,212,true);
        }
        qApp->setStyleSheet(css);
    }
    static QWidget *dialogHost(QWidget *fallback){return active?active->dialogParent(fallback):fallback;}
    static void begin(const QString &file,bool callback){
        if(!session){session=new ScriptForms;session->adoptApplication();}
        active=session;active->startId=serial;active->failed=false;active->origin=file;active->delivering=callback;
    }
    static void pump(){
        if(active || scriptRunning || !window || window->movie || window->inGame ||
           window->take || window->openRequested)return;
        if(!session && !appPending.isEmpty()){session=new ScriptForms;session->adoptApplication();}
        if(!session)return;
        if(auto modal=QApplication::activeModalWidget();modal && !session->idFor(modal))return;
        auto &queue=session->pending;
        if(queue.isEmpty() && session->hidden)queue.append(Event{0,{},{}});
        if(!queue.isEmpty())runEditorScript({},session->origins.value(queue.first().id),0);
    }
    ~ScriptForms(){
        collecting=true;active=nullptr;
        // Layout ownership is independent of creation order. Delete only
        // roots, then any objects released by orphan layouts.
        for(auto obj:objects)if(obj && !idFor(obj->parent()))delete obj.data();
        for(auto obj:objects)if(obj)delete obj.data();
    }
    ScriptResult invoke(QWidget *owner,int id,const QString &op,const QVariantList &args,QString &error){
        auto arg=[&](int i){return args.value(i).toString();};
        auto fail=[&](const QString &why){error=why;return ScriptResult();};
        if(!id && window){
            if(op=="keyNames"){
                const auto keys=QMetaEnum::fromType<Qt::Key>();
                auto list=ScriptResult::array();
                for(int i=0;i<keys.keyCount();++i)
                    list<<(ScriptResult::array()<<keys.key(i)<<keys.value(i));
                return list;
            }
            if(op=="keyboardModifiers")return int(QApplication::keyboardModifiers());
            if(op=="focusWidget")return objectInfo(QApplication::focusWidget());
            if(op=="activeWindow")return objectInfo(QApplication::activeWindow());
            if(op=="activeModalWidget")return objectInfo(QApplication::activeModalWidget());
            if(op=="activePopupWidget")return objectInfo(QApplication::activePopupWidget());
            if(op=="topWidgets"){
                auto list=ScriptResult::array();
                for(auto widget:QApplication::topLevelWidgets())
                    if((widget->isVisible() || idFor(widget) || widget==editorFrame))
                        list<<objectInfo(widget);
                return list;
            }
            if(op=="mainWindow")return reference(window);
            // sfmApp.GetScriptController, ScriptPy_GetScriptController_15ef00:
            // one QObject named ScriptController for the whole process.
            if(op=="scriptController"){
                static QPointer<QObject> controller;
                if(!controller){controller=new QObject(qApp);controller->setObjectName("ScriptController");}
                return reference(controller);
            }
            if(op=="application"){
                if(!appId && serial<INT_MAX)appId=++serial;
                if(appId)borrowed[appId]=qApp;
                installAppSignalFilter();
                return appId;
            }
            if(op=="loadStyleSheets"){loadAppStyleSheets();return {};}
            if(op=="removeStyleSheet"){qApp->setStyleSheet(QString());return {};}
            if(op=="scriptsMenu" || op=="rescanMenus"){
                auto menu=window->scriptMenu;
                if((menu->isEmpty() || op=="rescanMenus") && !menu->isVisible())
                    QMetaObject::invokeMethod(window,"fillScripts");
                // buildscriptmenus_1600c0.cpp: CQSFMApplication::RescanMenusFinished.
                if(op=="rescanMenus"){appSignal("RescanMenusFinished");return {};}
                int handle=reference(menu);
                if(!origins.contains(handle)){origins[handle]=origin;wireMenu(handle,menu);}
                return handle;
            }
        }
        if(!id && (op=="registerTab" || op=="showTab")){
            if(!window)return false;
            auto ws=window->workspace;
            int page=ws->names.indexOf(arg(0));
            if(op=="showTab"){
                if(page<0 || !ws->pages.value(page))return false;
                ws->open(page);return true;
            }
            // pyglue_tabwindow.cpp 0x15b560 + SetHostedWidget 0x161550: a null
            // handle registers (or retitles) the wrapper and empties its page.
            if(!args.value(2).toInt()){
                if(page>=0 && page<PanelWorkspace::PageCount)return false;
                int id=ws->extensionPage(arg(0),arg(1),nullptr);
                auto frame=ws->pages.value(id);
                if(id<0 || !frame || !frame->layout())return false;
                while(auto item=frame->layout()->takeAt(0)){
                    if(auto old=item->widget()){
                        old->hide();
                        if(old->property("scriptTab").toBool()){old->setProperty("scriptTab",false);old->setParent(nullptr);}
                        else old->deleteLater();
                    }
                    delete item;
                }
                frame->setFocusProxy(nullptr);
                return true;
            }
            auto widget=qobject_cast<QWidget*>(get(args.value(2).toInt()));
            if(!widget || widgetInLayout(widget) || containerOwner(widget))return false;
            if(auto d=qobject_cast<QDialog*>(widget);d && stack.contains(d))return false;
            if(widget->property("scriptTab").toBool()){
                if(page<0 || widget->parentWidget()!=ws->pages.value(page))return false;
            }else if(widget->parentWidget() && !widget->isWindow())return false;
            return ws->extensionPage(arg(0),arg(1),widget)>=0;
        }
        if(!id && op=="collect" && !depth && stack.isEmpty())return collect(args.value(0).toBool());
        if(!id && op=="event" && delivering && !pending.isEmpty()){
            const auto &e=pending.first();
            auto data=ScriptResult::array();data<<e.id<<e.name;
            for(auto v:e.args){ScriptResult item;item.scalar=v;data<<item;}
            return data;
        }
        if(!id){
            if(args.size()!=1 || serial==INT_MAX)return fail("Invalid form request");
            int parent=args.first().toInt();
            auto p=qobject_cast<QWidget*>(resolve(parent));
            if(borrowed.contains(parent) && (p!=window && p!=window->scriptMenu))
                return fail("Invalid editor parent");
            if(borrowed.contains(parent) && op.endsWith("Layout"))return fail("Editor layouts are reserved");
            if(parent && !p && !(op=="QTimer" && get(parent)))return fail("Invalid form parent");
            QObject *object=nullptr;
            if(op=="QTimer")object=new QTimer(resolve(parent));
            else if(op=="QAction")object=new QAction(p);
            else if(op=="QMenu")object=new QMenu(p);
            else if(op=="QMainWindow")object=new QMainWindow(p);
            else object=create(op,p,owner);
            if(!object)return fail("Unknown control or parent already has a layout");
            id=++serial;objects.insert(id,object);origins.insert(id,origin);
            if(object->isWidgetType())object->installEventFilter(this);
            if(auto timer=qobject_cast<QTimer*>(object))
                QObject::connect(timer,&QTimer::timeout,timer,[this,id]{fire(id,"timeout");});
            if(auto d=qobject_cast<QDialog*>(object)){
                QObject::connect(d,&QDialog::accepted,d,[this,id]{fire(id,"accepted");});
                QObject::connect(d,&QDialog::rejected,d,[this,id]{fire(id,"rejected");});
                QObject::connect(d,&QDialog::finished,d,[this,id](int n){fire(id,"finished",{n});});
            }
            if(auto b=qobject_cast<QDialogButtonBox*>(object)){
                QObject::connect(b,&QDialogButtonBox::accepted,b,[this,id]{fire(id,"accepted");});
                QObject::connect(b,&QDialogButtonBox::rejected,b,[this,id]{fire(id,"rejected");});
                QObject::connect(b,&QDialogButtonBox::helpRequested,b,[this,id]{fire(id,"helpRequested");});
            }
            if(auto menu=qobject_cast<QMenu*>(object)){
                wireMenu(id,menu);
                int action=reference(menu->menuAction());origins[action]=origin;
                wireAction(action,menu->menuAction());
            }
            if(auto action=qobject_cast<QAction*>(object))wireAction(id,action);
            wireControls(id,object);
            wireItemViews(id,object);
            return id;
        }
        QObject *object=resolve(id);
        if(!object)return fail("This script widget is no longer available");
#include "script_event_calls.inl"
        if(op=="parent"){
            if(object->parent()==window || object->parent()==window->scriptMenu)return reference(object->parent());
            return scriptParent(object);
        }
        if(op=="descendants"){
            auto list=ScriptResult::array();
            for(auto child:object->findChildren<QObject*>())if(int n=idFor(child))list<<n;
            return list;
        }
        if(op=="objectName")return object->objectName();
        if(op=="setObjectName" && get(id)){object->setObjectName(arg(0));return {};}
        if(op=="subscribe"){
            if(borrowed.contains(id))hookBorrowed(id,object);
            subscriptions[id].insert(arg(0));return {};
        }
        if(op=="unsubscribe"){subscriptions[id].remove(arg(0));return {};}
#include "script_menu_calls.inl"
#include "script_timer_calls.inl"
#include "script_layout_calls.inl" 
        auto w=qobject_cast<QWidget*>(object);
        if(!w)return fail("Expected a form widget");
        int a=args.value(0).toInt(),b=args.value(1).toInt();
        if(w->property("scriptTab").toBool() && window){
            auto ws=window->workspace;
            int page=ws->pages.key(w->parentWidget(),-1);
            if(page<PanelWorkspace::PageCount)return fail("Missing script tab");
            if(op=="exec")return fail("A registered panel cannot run as a modal dialog");
            if(op=="setVisible" || op=="raise" || op=="activateWindow" || op=="close"){
                if(op=="close" || (op=="setVisible" && !a))ws->closePage(page);
                else ws->open(page);
                if(op=="close")return true;
                return {};
            }
        }
        if(auto d=qobject_cast<QDialog*>(w)){
            if(op=="exec"){
                if(stack.contains(d) || failed)return fail("Cannot re-enter this dialog");
                stack<<d;
                auto result=d->exec();
                stack.removeLast();
                return result;
            }
            if(op=="accept"){d->accept();return {};}
            if(op=="reject"){d->reject();return {};}
            if(op=="done"){d->done(a);return {};}
            if(op=="result")return d->result();
            if(op=="isModal")return d->isModal();
            if(op=="setModal"){d->setModal(a!=0);return {};}
        }
        if(auto buttons=qobject_cast<QDialogButtonBox*>(w)){
            if(op=="setStandardButtons"){
                if(a & ~0xffffc00)return fail("Invalid dialog buttons");
                buttons->setStandardButtons(QDialogButtonBox::StandardButtons::fromInt(a));return {};
            }
            if(op=="standardButtons")return int(buttons->standardButtons());
            if(op=="setOrientation"){
                if(a!=1 && a!=2)return fail("Invalid orientation");
                buttons->setOrientation(Qt::Orientation(a));return {};
            }
        }
        if(op=="setLayout"){
            auto l=qobject_cast<QLayout*>(get(a));
            if(!l)return fail("Expected a layout");
            if(l==w->layout())return {};
            if(l->parent() || w->layout() || containsAncestor(l,w))return fail("Layout is already owned or would create a cycle");
            w->setLayout(l);return {};
        }
        if(op=="layout")return idFor(w->layout());
        if(op=="setWindowTitle"){w->setWindowTitle(arg(0));return {};}
        if(op=="windowTitle")return w->windowTitle();
        if(op=="setToolTip"){w->setToolTip(arg(0));return {};}
        if(op=="toolTip")return w->toolTip();
        if(op=="setEnabled"){w->setEnabled(a!=0);return {};}
        if(op=="isEnabled")return w->isEnabled();
        if(op=="setVisible"){

            w->setVisible(a!=0);return {};
        }
        if(op=="raise"){w->raise();return {};}
        if(op=="activateWindow"){w->activateWindow();return {};}
        if(op=="isVisible")return w->isVisible();
        if(op=="isHidden")return w->isHidden();
        if(op=="setFocus"){w->setFocus();return {};}
        if(op=="close")return w->close();
        if(op=="resize"){w->resize(a,b);return {};}
        if(op=="width")return w->width();
        if(op=="height")return w->height();
        if(op=="setFixedSize"){w->setFixedSize(a,b);return {};}
        if(op=="setMinimumSize"){w->setMinimumSize(a,b);return {};}
        if(op=="setMinimumWidth"){w->setMinimumWidth(a);return {};}
        if(op=="setMinimumHeight"){w->setMinimumHeight(a);return {};}
        if(op=="setFixedWidth"){w->setFixedWidth(a);return {};}
        if(op=="setFixedHeight"){w->setFixedHeight(a);return {};}
        if(op=="setWindowModality"){
            if(a<0 || a>2)return fail("Invalid window modality");
            w->setWindowModality(Qt::WindowModality(a));return {};
        }
        if(op=="windowModality")return int(w->windowModality());
        {
            bool handled=false;
            auto result=itemViewCall(w,op,args,error,handled);
            if(handled)return result;
        }
#include "script_container_calls.inl"
#include "script_control_calls.inl"
        return fail("Unsupported form operation: "+op);
    }
};
