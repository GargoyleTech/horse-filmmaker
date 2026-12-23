// One definition of the File, Edit (undo and clipboard block) and Help menus,
// used by the Editor and by SessionHome (the no-document page). This file owns
// structure: order, captions, command ids, default keys and submenus. Each
// host owns behavior, through Host::command and a few hooks, so the two menu
// bars cannot drift apart. Included from editor.cpp before both classes.
//
// Windows, View, Playback and Scripts differ too much between the two hosts
// and stay with each host.
namespace SharedMenus {

static QString tr(const char *text){return QObject::tr(text);}

struct Host{
    QMainWindow *window=nullptr;
    // Creates, names and wires one command; returns it. A host without that
    // command returns a disabled action.
    std::function<QAction*(QMenu*,const QString&,const char*,const QKeySequence&)> command;
    // Optional hooks, called at fixed points of the layout.
    std::function<void(QMenu*)> recent;         // after Open: builds the Recent submenu
    std::function<void(QMenu*)> recovery;       // after Close: autosave commands
    std::function<void(QMenu*,QMenu*,QMenu*)> fileBuilt; // File, Import, Export once their items exist
    std::function<void(QMenu*)> community;      // Community submenu (Workshop)
    std::function<void(QMenu*)> dlc;            // fills Downloadable Content
    std::function<void(QMenu*)> helpExtras;     // host-only Help entries before the links
    std::function<void(int)> denyUndo;          // 4 = Undo, 5 = Redo: nothing to do, play the deny sound
};

struct Item{const char *id,*caption,*key;};   // id == nullptr is a separator

static const Item importItems[]={
    {"ImportRenderSettings","Render Settings...",nullptr},
    {"ImportMovieSettings","Movie Settings...",nullptr},
    {nullptr,nullptr,nullptr},
    {"ImportShotsFromSession","Shots from Session...",nullptr},
    {"ImportPackedSound","Sound from Source VPK...",nullptr},
    {"ImportSound","Sound...","Ctrl+Shift+I"},
    {nullptr,nullptr,nullptr},
    {"ImportSequence","Sequence...",nullptr},
    {"ImportModelAnimation","Model Animation...",nullptr},
    {"ImportShotCameraAnimation","Shot Camera Animation...",nullptr}};

static const Item exportItems[]={
    {"ExportMovie","Movie...","Ctrl+M"},
    {"ExportPoster","Poster...",nullptr},
    {"ExportImage","Image...","Ctrl+E"},
    {nullptr,nullptr,nullptr},
    {"ExportImageToClipboard","Image to Clipboard",nullptr},
    {nullptr,nullptr,nullptr},
    {"ExportRenderSettings","Render Settings...",nullptr},
    {"ExportMovieSettings","Movie Settings...",nullptr},
    {nullptr,nullptr,nullptr},
    {"ExportActiveSequence","Export Sequence to File...",nullptr},
    {"ExportEditedSession","Edited session to new DMX...",nullptr},
    {"PackageWorkshopFiles","Package Workshop Files...",nullptr},
    {"ExportSound","Sound...",nullptr},
    {"ExportFinalCutProXML","Final Cut Pro XML (Sounds)...",nullptr},
    {"ExportShotList","Shot List...",nullptr},
    {nullptr,nullptr,nullptr},
    {"ExportModelAnimation","Model Animation...",nullptr},
    {"ExportShotCameraAnimation","Shot Camera Animation...",nullptr}};

template<size_t N> static void fill(Host &host,QMenu *menu,const Item (&items)[N]){
    for(const auto &item:items){
        if(!item.id){menu->addSeparator();continue;}
        host.command(menu,QObject::tr(item.caption),item.id,item.key?QKeySequence(QString::fromLatin1(item.key)):QKeySequence());
    }
}

static QAction *link(Host &host,QMenu *menu,const QString &caption,const char *id,const char *target){
    auto action=menu->addAction(caption);
    action->setObjectName(id);
    const QUrl url=QUrl::fromEncoded(QByteArray(target));
    QWidget *parent=host.window;
    QObject::connect(action,&QAction::triggered,host.window,[parent,url]{
        if(!QDesktopServices::openUrl(url))
            QMessageBox::warning(parent,QObject::tr("Help"),QObject::tr("Could not open the requested link."));
    });
    return action;
}

// File: documents, Recent, autosave, Load Map, Import, Export, Adjustments,
// Community, Downloadable Content, Quit.
static void buildFile(Host &host,QMenu *file){
    host.command(file,tr("New"),"NewDocument",QKeySequence::New);
    host.command(file,tr("New Blank Stage..."),"NewBlankStage",QKeySequence());
    host.command(file,tr("Open..."),"OpenDocument",QKeySequence::Open);
    if(host.recent)host.recent(file);
    file->addSeparator();
    host.command(file,tr("Save"),"SaveDocument",QKeySequence::Save);
    host.command(file,tr("Save As..."),"SaveAsDocument",QKeySequence());   // retail: no key
    host.command(file,tr("Close"),"CloseDocument",QKeySequence());
    file->addSeparator();
    if(host.recovery)host.recovery(file);
    file->addSeparator();
    host.command(file,tr("Load Map"),"LoadMap",QKeySequence("Ctrl+L"));
    file->addSeparator();
    QMenu *importMenu=file->addMenu(tr("Import"));
    fill(host,importMenu,importItems);
    QMenu *exportMenu=file->addMenu(tr("Export"));
    fill(host,exportMenu,exportItems);
    if(host.fileBuilt)host.fileBuilt(file,importMenu,exportMenu);
    // Adjustments are .sfmedit side files, separate from the session itself.
    QMenu *adjust=file->addMenu(tr("Adjustments"));
    host.command(adjust,tr("Open adjustments..."),"OpenAdjustments",QKeySequence("Ctrl+Shift+O"));
    host.command(adjust,tr("Save adjustments"),"SaveAdjustments",QKeySequence("Ctrl+Alt+S"));
    host.command(adjust,tr("Save adjustments as..."),"SaveAdjustmentsAs",QKeySequence());
    adjust->menuAction()->setProperty("bindAll",true);
    importMenu->menuAction()->setProperty("bindAll",true);
    exportMenu->menuAction()->setProperty("bindAll",true);
    if(host.community)host.community(file);
    QMenu *dlc=file->addMenu(tr("Downloadable Content"));
    dlc->menuAction()->setObjectName("DownloadableContent");
    if(host.dlc)host.dlc(dlc);
    file->addSeparator();
    // QKeySequence::Quit has no Windows binding; Alt+F4 still closes the frame.
    host.command(file,tr("Quit"),"QuitApplication",QKeySequence::Quit);
}

// Edit: Undo and Redo (two keys for Redo, a deny shortcut while disabled),
// then Cut, Copy, Paste and Delete. Hosts add their own commands after it.
static void buildEdit(Host &host,QMenu *edit){
    auto undo=host.command(edit,tr("Undo"),"Undo",QKeySequence::Undo);
    auto redo=host.command(edit,tr("Redo"),"Redo",QKeySequence());
    redo->setShortcuts({QKeySequence("Ctrl+Shift+Z"),QKeySequence("Ctrl+Y")});
    // Retail still reaches OnUndo/OnRedo for a disabled action and plays the deny
    // sound. A shortcut takes the same keys only while its action is disabled, so
    // the two never compete for one key sequence.
    for(auto action:{undo,redo}){
        auto deny=new QShortcut(host.window);
        deny->setAutoRepeat(false);
        auto sync=[action,deny]{
            if(deny->keys()!=action->shortcuts())deny->setKeys(action->shortcuts());
            deny->setEnabled(!action->isEnabled() && !action->shortcuts().isEmpty());
        };
        QObject::connect(action,&QAction::changed,deny,sync);sync();
        const int op=action==undo?4:5;
        QObject::connect(deny,&QShortcut::activated,host.window,[deny=host.denyUndo,op]{if(deny)deny(op);});
    }
    edit->addSeparator();
    const struct {const char *label,*id;QKeySequence::StandardKey key;} clipboard[]={
        {"Cut","Cut",QKeySequence::Cut},{"Copy","Copy",QKeySequence::Copy},
        {"Paste","Paste",QKeySequence::Paste},{"Delete","Delete",QKeySequence::Delete}};
    for(const auto &entry:clipboard){
        auto a=host.command(edit,tr(entry.label),entry.id,QKeySequence(entry.key));
        a->setAutoRepeat(false);
        // Standard bindings already live on individual panels. A key rebound on the
        // Keyboard Shortcuts page works application-wide, since a widget shortcut
        // on a menu-only action never fires.
        a->setShortcutContext(Qt::WidgetShortcut);
        const QKeySequence standard(entry.key);
        QObject::connect(a,&QAction::changed,a,[a,standard]{
            auto context=a->shortcut()==standard?Qt::WidgetShortcut:Qt::ApplicationShortcut;
            if(a->shortcutContext()!=context)a->setShortcutContext(context);
        });
    }
    edit->addSeparator();
}

// Help: manual, shortcuts, host extras, community, legal, About.
static void buildHelp(Host &host,QMenu *help){
    auto manual=link(host,help,tr("Help..."),"Help","https://developer.valvesoftware.com/wiki/Source_Filmmaker");
    manual->setShortcut(QKeySequence(Qt::Key_F1));
    manual->setShortcutContext(Qt::ApplicationShortcut);
    auto keys=host.command(help,tr("Keyboard Shortcuts"),"KeyboardShortcuts",QKeySequence("Ctrl+Shift+Alt+E"));
    keys->setShortcutContext(Qt::ApplicationShortcut);
    help->addSeparator();
    if(host.helpExtras)host.helpExtras(help);
    // Retail's forum link and the Valve contact and bug-report mail links are gone.
    link(host,help,tr("Visit Steam Community"),"VisitSteamCommunity","http://steamcommunity.com/app/1840");
    QMenu *legal=help->addMenu(tr("Legal"));
    link(host,legal,tr("Source Filmmaker Subscription Terms"),"SFMSubscriberAgreement","http://www.sourcefilmmaker.com/sfm_subscription_agreement");
    link(host,legal,tr("Steam Subscriber Agreement"),"SteamSubscriberAgreement","http://store.steampowered.com/subscriber_agreement/");
    help->addSeparator();
    host.command(help,tr("About Horse Filmmaker [Alpha]"),"AboutSfm",QKeySequence());
    host.command(help,tr("About Qt"),"AboutQt",QKeySequence());
}

}
