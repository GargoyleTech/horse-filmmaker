// Help > Keyboard Shortcuts, Help > Screencast and the About actions, following the
// retail CQSFMMainWindow Help menu (shell_qt/mainwindow_help_r18.cpp and
// qtwidgets/cqsfmmainwindow/createmenus_aa9f0.cpp).
struct ScreencastTool : QObject {
    // CQScreencast (dialogs_qt/screencast.h, ifm.dll 0x111560-0x1154d0).
    // Retail creates the session folder on the first capture after a reset,
    // names frames 000000001.png onward, grabs only the main window, and
    // captures on F12 even when inactive. x64 differences: the capture flags
    // are honored, token expansion works on copies, arguments keep quotes,
    // encoding runs without blocking the editor and failures are reported.
    static constexpr const char *LegacyArguments="-y -loglevel panic -sameq -f image2 -i %9d.png -vcodec mpeg4 -aspect 16:9 -s 1280x720 -r 23.976 -vb 8000000 <FULL_MOVIE_PATH>";
    static constexpr const char *DefaultArguments="-y -loglevel error -framerate 23.976 -f image2 -i %9d.png -c:v mpeg4 -q:v 2 -vf scale=1280:720,setdar=16/9 -r 23.976 <FULL_MOVIE_PATH>";
    bool active=false,captureKeyboard=true,captureMouseRelease=true,captureContextMenus=true;
    int keyboardDelay=50,mouseReleaseDelay=130;
    QString moviePath,root,createCommand,createArgs,afterCommand,afterArgs;
    int sizeOption=1;
    QString sessionDir;
    int frame=1;
    bool needSession=true,reportedSaveError=false;
    QTimer *pending=nullptr;
    QWidget *target=nullptr;
    QPointer<QProcess> encoder;
    QList<QPointer<QAction>> ownActions;
    std::function<void(const QString&,bool)> notify;
    bool filtering=false;
    ScreencastTool(QObject *parent=nullptr):QObject(parent){
        pending=new QTimer(this);
        pending->setSingleShot(true);
        connect(pending,&QTimer::timeout,this,[this]{capture();});
    }
    void say(const QString &text,bool error=false){if(notify)notify(text,error);}
    void load(QSettings &settings){
        settings.beginGroup("Screencast");
        active=settings.value("active",false).toBool();
        captureKeyboard=settings.value("captureKeyboard",true).toBool();
        keyboardDelay=settings.value("keyboardDelay",50).toInt();
        captureMouseRelease=settings.value("captureMouseRelease",true).toBool();
        mouseReleaseDelay=settings.value("mouseReleaseDelay",130).toInt();
        captureContextMenus=settings.value("captureContextMenus",true).toBool();
        root=settings.value("rootDirectory",QDir::currentPath()+"/Screencast/").toString();
        moviePath=settings.value("fullMoviePath","<CURRENT_SCREENSHOT_DIRECTORY>/movie.mp4").toString();
        createCommand=settings.value("createMovieCommand","ffmpeg").toString();
        createArgs=settings.value("createMovieArguments",DefaultArguments).toString();
        // Current FFmpeg rejects -sameq; only the untouched retail default is replaced.
        if(createArgs==LegacyArguments)createArgs=DefaultArguments;
        afterCommand=settings.value("afterMovieCommand","C:/Program Files (x86)/Windows Media Player/wmplayer.exe").toString();
        afterArgs=settings.value("afterMovieArguments","<FULL_MOVIE_PATH>").toString();
        sizeOption=settings.value("desktopWindowSizeOption",1).toInt();
        settings.endGroup();
        if(active)activate();
    }
    void save(QSettings &settings){
        settings.beginGroup("Screencast");
        settings.setValue("active",active);
        settings.setValue("captureKeyboard",captureKeyboard);
        settings.setValue("keyboardDelay",keyboardDelay);
        settings.setValue("captureMouseRelease",captureMouseRelease);
        settings.setValue("mouseReleaseDelay",mouseReleaseDelay);
        settings.setValue("captureContextMenus",captureContextMenus);
        settings.setValue("rootDirectory",root);
        settings.setValue("fullMoviePath",moviePath);
        settings.setValue("createMovieCommand",createCommand);
        settings.setValue("createMovieArguments",createArgs);
        settings.setValue("afterMovieCommand",afterCommand);
        settings.setValue("afterMovieArguments",afterArgs);
        settings.setValue("desktopWindowSizeOption",sizeOption);
        settings.endGroup();
    }
    void activate(){
        if(!target || filtering)return;
        qApp->installEventFilter(this);
        filtering=true;
    }
    void deactivate(){
        if(filtering)qApp->removeEventFilter(this);
        filtering=false;
        pending->stop();
    }
    void setActive(bool on){
        active=on;
        if(active)activate();
        else deactivate();
    }
    // ToggleActive 0x112af0. Retail's settings tab could later undo this toggle
    // from its stale check box; x64 refreshes the Screencast tab instead.
    std::function<void()> stateChanged;
    void toggleActive(QSettings &settings){
        setActive(!active);save(settings);
        if(stateChanged)stateChanged();
        say(active?tr("Screencast recording active"):tr("Screencast recording inactive"));
    }
    // ResetSession_111c00: the next capture starts a new timestamped folder.
    void resetSession(){
        needSession=true;frame=1;pending->stop();
        say(tr("Screencast session reset. The next screenshot starts a new folder."));
    }
    bool openSession(){
        if(!needSession && !sessionDir.isEmpty() && QDir(sessionDir).exists())return true;
        // Retail concatenates root and yyMMddhhmmss. A suffix keeps two resets
        // within one second from overwriting the earlier frames.
        QString base=QDir::cleanPath(root.isEmpty()?QDir::currentPath()+"/Screencast":root);
        QString stamp=QDateTime::currentDateTime().toString("yyMMddhhmmss"),dir=base+"/"+stamp;
        for(int n=2;QDir(dir).exists() && !QDir(dir).isEmpty();++n)dir=base+"/"+stamp+QString("_%1").arg(n);
        if(!QDir().mkpath(dir)){
            say(tr("Could not create the screencast folder %1").arg(QDir::toNativeSeparators(dir)),true);
            return false;
        }
        sessionDir=dir;frame=1;needSession=false;reportedSaveError=false;
        return true;
    }
    // TakeScreenshot_111ea0: mode 0 keyboard, 1 mouse release, other immediate.
    void takeScreenshot(int mode){
        if(!openSession())return;
        if(pending->isActive())return;
        pending->start(qMax(0,mode==0?keyboardDelay:mode==1?mouseReleaseDelay:0));
    }
    // ExecuteScreenshotDelayed 0x111c10. With Capture Context Menus, retail
    // grabs the screen under the window so popups appear in the frame.
    void capture(){
        if(!target || !openSession())return;
        auto window=target->window();
        QPixmap image;
        // Only while SFM is in front: otherwise the screen holds other programs.
        if(captureContextMenus && QApplication::activeWindow()){
            if(auto screen=window->screen()){
                const QRect area=window->frameGeometry().translated(-screen->geometry().topLeft());
                image=screen->grabWindow(0,area.x(),area.y(),area.width(),area.height());
            }
        }
        if(image.isNull())image=window->grab();
        const QString file=sessionDir+"/"+QString("%1.png").arg(frame,9,10,QChar('0'));
        if(image.isNull() || !image.save(file,"png")){
            if(!reportedSaveError)say(tr("Could not save screencast frame %1").arg(QDir::toNativeSeparators(file)),true);
            reportedSaveError=true;return;
        }
        ++frame;
    }
    QString expand(QString text,const QString &movie)const{
        text.replace("<CURRENT_SCREENSHOT_DIRECTORY>",sessionDir);
        return text.replace("<FULL_MOVIE_PATH>",movie);
    }
    QString moviePathNow()const{return QDir::cleanPath(QString(moviePath).replace("<CURRENT_SCREENSHOT_DIRECTORY>",sessionDir));}
    // CreateMovie_113070, AfterMovie_112eb0 and Func_1154d0 (create, then after).
    void runCreate(bool thenAfter=false){
        if(encoder){say(tr("A screencast movie is already being created."),true);return;}
        if(createCommand.trimmed().isEmpty()){say(tr("No Create Movie Command is set."),true);return;}
        if(sessionDir.isEmpty() || !QDir(sessionDir).exists() || frame<=1){
            say(tr("This screencast session has no screenshots yet."),true);return;
        }
        const QString movie=moviePathNow();
        auto process=new QProcess(this);encoder=process;
        process->setWorkingDirectory(sessionDir);
        process->setProcessChannelMode(QProcess::MergedChannels);
        connect(process,&QProcess::errorOccurred,this,[this,process](QProcess::ProcessError error){
            if(error!=QProcess::FailedToStart)return;
            say(tr("Could not start %1: %2").arg(createCommand,process->errorString()),true);
            process->deleteLater();
        });
        connect(process,&QProcess::finished,this,[this,process,movie,thenAfter](int code,QProcess::ExitStatus status){
            const QString output=QString::fromLocal8Bit(process->readAll()).trimmed().right(600);
            process->deleteLater();
            if(status!=QProcess::NormalExit || code){
                say(tr("Create Movie failed (exit code %1).%2").arg(code).arg(output.isEmpty()?QString():"\n\n"+output),true);
                return;
            }
            say(tr("Screencast movie created: %1").arg(QDir::toNativeSeparators(movie)));
            if(thenAfter)runAfter();
        });
        process->start(createCommand,QProcess::splitCommand(expand(createArgs,movie)));
        // FailedToStart is reported from inside start(); keep that message.
        if(process->state()!=QProcess::NotRunning)say(tr("Creating screencast movie from %1 screenshots...").arg(frame-1));
    }
    void runAfter(){
        if(afterCommand.trimmed().isEmpty())return;
        const QString movie=moviePathNow();
        if(!QProcess::startDetached(afterCommand,QProcess::splitCommand(expand(afterArgs,movie)),sessionDir))
            say(tr("Could not start %1").arg(afterCommand),true);
    }
    bool editingFocused()const{
        auto w=qApp->focusWidget();
        return w && (qobject_cast<QLineEdit*>(w) || qobject_cast<QTextEdit*>(w) ||
            qobject_cast<QPlainTextEdit*>(w) || qobject_cast<QAbstractSpinBox*>(w) ||
            qobject_cast<QComboBox*>(w));
    }
    bool ownKey(QKeyEvent *key)const{
        const QKeySequence pressed(key->keyCombination());
        for(const auto &a:ownActions)if(a && a->shortcut()==pressed)return true;
        return false;
    }
    // CQSFMApplication::eventFilter 0x98950: key release (not autorepeat, no
    // mouse button, not in text entry) and mouse release within the editor.
    bool eventFilter(QObject *watched,QEvent *event)override{
        if(!active || !target)return false;
        auto widget=qobject_cast<QWidget*>(watched);
        // Events propagate through parents; the pending timer merges the copies.
        if(!widget || QApplication::activeModalWidget())return false;
        if(event->type()==QEvent::KeyRelease && captureKeyboard){
            auto key=static_cast<QKeyEvent*>(event);
            if(key->isAutoRepeat() || QApplication::mouseButtons() || editingFocused() || ownKey(key))return false;
            if(key->key()>=Qt::Key_Shift && key->key()<=Qt::Key_ScrollLock)return false;
            takeScreenshot(0);
        }else if(event->type()==QEvent::MouseButtonRelease && captureMouseRelease)takeScreenshot(1);
        return false;
    }
};
// Retail CQKeyboardShortcutItem (AddActionsTab 0x10f7d0) is an editable QStandardItem, so the
// binding cell is a plain line edit holding PortableText that OnShortcutItemChanged (0x110690)
// parses with QKeySequence::fromString. The trailing capture button is x64: it records the next
// key press (Tab and Shift+Tab included) and commits it; Escape cancels the capture.
struct ShortcutDelegate : QStyledItemDelegate {
    QWidget *createEditor(QWidget *parent,const QStyleOptionViewItem &,const QModelIndex &) const override {
        auto edit=new QLineEdit(parent);
        edit->setFrame(false);
        QPixmap glyph(16,16);glyph.fill(Qt::transparent);
        {
            QPainter p(&glyph);p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(edit->palette().color(QPalette::Text),1.2));
            p.drawRoundedRect(QRectF(1.5,3.5,13,9),2,2);
            p.drawLine(QPointF(5,9.5),QPointF(11,9.5));
            for(qreal x:{5.0,8.0,11.0})p.drawPoint(QPointF(x,6.5));
        }
        auto capture=edit->addAction(QIcon(glyph),QLineEdit::TrailingPosition);
        capture->setToolTip(QObject::tr("Capture the next key press"));
        QObject::connect(capture,&QAction::triggered,edit,[edit]{
            if(edit->property("bindingCapture").toBool())return;
            edit->setProperty("bindingBefore",edit->text());edit->setProperty("bindingCapture",true);
            edit->clear();edit->setPlaceholderText(QObject::tr("Press a key..."));edit->setFocus();
        });
        return edit;
    }
    void setEditorData(QWidget *editor,const QModelIndex &index) const override {
        auto edit=qobject_cast<QLineEdit*>(editor);
        edit->setText(index.data().toString());edit->selectAll();
    }
    void setModelData(QWidget *editor,QAbstractItemModel *model,const QModelIndex &index) const override {
        auto edit=qobject_cast<QLineEdit*>(editor);
        // Leaving the cell mid-capture keeps the binding the cell had.
        const auto text=(edit->property("bindingCapture").toBool()?edit->property("bindingBefore").toString():edit->text()).trimmed();
        const auto key=QKeySequence::fromString(text,QKeySequence::PortableText);
        bool valid=text.isEmpty() || !key.isEmpty();
        for(int i=0;valid && i<key.count();++i)valid=key[i].key()!=Qt::Key_unknown;
        if(!valid){QApplication::beep();return;}
        model->setData(index,key.toString(QKeySequence::PortableText));
    }
    bool eventFilter(QObject *object,QEvent *event) override {
        auto edit=qobject_cast<QLineEdit*>(object);
        if(edit && edit->property("bindingCapture").toBool()){
            if(event->type()==QEvent::ShortcutOverride){event->accept();return true;}
            if(event->type()==QEvent::KeyPress){
                auto press=static_cast<QKeyEvent*>(event);
                int code=press->key();
                auto mods=press->modifiers() & (Qt::ControlModifier|Qt::ShiftModifier|Qt::AltModifier|Qt::MetaModifier);
                if(code==Qt::Key_unknown || (code>=Qt::Key_Shift && code<=Qt::Key_ScrollLock) || code==Qt::Key_AltGr ||
                   code==Qt::Key_Super_L || code==Qt::Key_Super_R || code==Qt::Key_Hyper_L || code==Qt::Key_Hyper_R)return true;
                edit->setProperty("bindingCapture",false);edit->setPlaceholderText(QString());
                if(code==Qt::Key_Escape && !mods){
                    edit->setText(edit->property("bindingBefore").toString());edit->selectAll();return true;
                }
                if(code==Qt::Key_Backtab){code=Qt::Key_Tab;mods|=Qt::ShiftModifier;}
                edit->setText(QKeySequence(QKeyCombination(mods,Qt::Key(code))).toString(QKeySequence::PortableText));
                QPointer<QLineEdit> alive(edit);
                emit commitData(edit);
                if(alive)emit closeEditor(edit,QAbstractItemDelegate::NoHint);
                return true;
            }
        }
        return QStyledItemDelegate::eventFilter(object,event);
    }
    // CQKeyboardHelpItemDelegate::paint drops the focus rectangle.
    void paint(QPainter *painter,const QStyleOptionViewItem &option,const QModelIndex &index) const override {
        QStyleOptionViewItem opt(option);opt.state&=~QStyle::State_HasFocus;
        QStyledItemDelegate::paint(painter,opt,index);
    }
};
struct ShortcutBinding {
    QPointer<QAction> action;
    QString context,name,path;
    QKeySequence original;
};
QList<ShortcutBinding> bindings;
QMap<int,QKeySequence> stagedBindings;
std::function<void()> onBindingsDirty;
QTabWidget *bindingTabs=nullptr;
QLineEdit *bindingFilter=nullptr;
QLabel *bindingCount=nullptr;
QKeySequence effectiveBinding(int index)const{
    if(index<0 || index>=bindings.size())return {};
    if(stagedBindings.contains(index))return stagedBindings.value(index);
    const auto &b=bindings.at(index);
    return b.action?b.action->shortcut():QKeySequence();
}
bool hasStagedBindings()const{return !stagedBindings.isEmpty();}
void applyStagedBindings(){
    if(stagedBindings.isEmpty())return;
    for(auto it=stagedBindings.constBegin();it!=stagedBindings.constEnd();++it){
        const int i=it.key();
        if(i<0 || i>=bindings.size())continue;
        changeBinding(i,it.value(),it.value()==bindings.at(i).original);
    }
    stagedBindings.clear();
    refreshBindings();
}
void revertStagedBindings(){
    if(stagedBindings.isEmpty())return;
    stagedBindings.clear();
    refreshBindings();
}
void stageDefaultBindings(){
    for(int i=0;i<bindings.size();++i){
        const auto &b=bindings.at(i);
        if(!b.action)continue;
        if(b.action->shortcut()==b.original)stagedBindings.remove(i);
        else stagedBindings.insert(i,b.original);
    }
    refreshBindings();
    if(onBindingsDirty)onBindingsDirty();
}
void filterBindings(){
    if(!bindingTabs || !bindingFilter)return;
    const auto terms=bindingFilter->text().simplified().split(' ',Qt::SkipEmptyParts);
    int count=0,first=-1,active=bindingTabs->currentIndex();
    for(int i=0;i<bindingTabs->count();++i){
        auto table=qobject_cast<QTableWidget*>(bindingTabs->widget(i));
        if(!table){bindingTabs->setTabVisible(i,terms.isEmpty());continue;}
        int hits=0;
        for(int row=0;row<table->rowCount();++row){
            QString label=bindingTabs->tabText(i);
            for(int col=0;col<table->columnCount();++col)label+=" "+table->item(row,col)->text();
            bool show=std::all_of(terms.cbegin(),terms.cend(),[&](const QString &t){return label.contains(t,Qt::CaseInsensitive);});
            table->setRowHidden(row,!show);if(show)++hits;
        }
        if(hits && first<0)first=i;
        bindingTabs->setTabVisible(i,hits || terms.isEmpty());
        count+=hits;
    }
    if(active>=0 && bindingTabs->isTabVisible(active))bindingTabs->setCurrentIndex(active);
    else if(first>=0)bindingTabs->setCurrentIndex(first);
    bindingCount->setText(count==1?tr("1 command"):count?tr("%1 commands").arg(count):tr("No matching commands"));
}
void openKeyboardShortcuts(){
    openOptions(0);
}
void registerBinding(QAction *action,const QString &context,bool unbound=false){
    if(!action || action->property("motionViewProxy").toBool() || action->isSeparator() || action->menu() || action->text().isEmpty())return;
    for(const auto &b:bindings)if(b.action==action)return;
    const bool script=action->property("scriptDefault").isValid();
    if(!unbound && action->shortcut().isEmpty() && !script)return;
    auto original=script?action->property("scriptDefault").value<QKeySequence>():action->shortcut();
    QString name=action->text();
    if(action==undoClipAction)name=tr("Undo");
    if(action==redoClipAction)name=tr("Redo");
    const auto group=action->property("bindingGroup").toString();
    // Existing assigned commands keep their original preference paths. Newly
    // exposed menu entries use IDs so a same-named desktop action stays separate.
    const bool byId=!group.isEmpty() && original.isEmpty();
    const auto legacy="KeyboardShortcuts/"+name;
    const bool graph=action->property("graphCommand").toBool();
    const bool motion=action->property("motionCommand").toBool();
    const bool ase=action->property("aseCommand").toBool();
    const bool view=action->property("viewCommand").toBool();
    const bool clip=action->property("clipCommand").toBool();
    const auto path=clip?"ClipBindings/"+action->objectName():view?"ViewportBindings/"+action->objectName():byId?"MenuBindings/"+action->objectName():ase?"AnimationSetBindings/"+action->objectName():motion?"MotionBindings/"+action->objectName():graph?"GraphBindings/"+action->objectName():script?"ScriptBindings/"+name:"ActionBindings/"+context+"/"+name;
    if(!script){
        auto key=clip || view || byId || ase || motion || graph || settings.contains(path)?path:legacy;
        if(settings.contains(key))action->setShortcut(QKeySequence::fromString(settings.value(key).toString(),QKeySequence::PortableText));
    }
    if(!group.isEmpty())name=group+" / "+name;
    bindings.append(ShortcutBinding{action,context,name,path,original});
}
void changeBinding(int index,const QKeySequence &key,bool revert){
    const auto b=bindings.at(index);
    if(!b.action)return;
    b.action->setShortcut(key);
    if(revert){
        settings.remove(b.path);
        if(!b.action->property("clipCommand").toBool() && !b.action->property("viewCommand").toBool() && !b.path.startsWith("MenuBindings/") && !b.action->property("aseCommand").toBool() && !b.action->property("scriptDefault").isValid() && !b.action->property("graphCommand").toBool() && !b.action->property("motionCommand").toBool())settings.remove("KeyboardShortcuts/"+(b.action->property("bindingGroup").isValid()?b.action->text():b.name));
    }else settings.setValue(b.path,key.toString(QKeySequence::PortableText));
    // Detached workspaces normally inherit shortcuts when created. Also
    // register commands that acquired their first shortcut after detaching.
    if(!key.isEmpty() && b.action->shortcutContext()==Qt::WindowShortcut)
        for(auto shell:workspace->floating.keys())if(!shell->actions().contains(b.action))shell->addAction(b.action);
}
void refreshBindings(){
    if(scripts)for(auto a:scripts->actions())registerBinding(a,tr("Script Editor"));
    int selected=bindingTabs->currentIndex();
    while(bindingTabs->count()){
        auto page=bindingTabs->widget(0);bindingTabs->removeTab(0);page->deleteLater();
    }
    QStringList contexts={tr("Global"),tr("Desktop")};
    for(auto &b:bindings)if(!contexts.contains(b.context))contexts<<b.context;
    for(auto context:contexts){
        auto table=new QTableWidget(0,5,bindingTabs);
        table->setHorizontalHeaderLabels({tr("Name"),tr("Current Binding"),tr("Id"),tr("Context"),tr("Default Binding")});
        // AddActionsTab (0x10f7d0): 230/100/250/90 widths and fixed 20 pixel rows.
        table->horizontalHeader()->setMinimumSectionSize(90);
        table->setColumnWidth(0,230);table->setColumnWidth(1,100);
        table->setColumnWidth(2,250);table->setColumnWidth(3,90);table->setColumnWidth(4,135);
        bool grouped=false;
        table->verticalHeader()->setDefaultSectionSize(20);
        table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
        auto delegate=new ShortcutDelegate;delegate->setParent(table);
        table->setItemDelegate(delegate);
        table->setEditTriggers(QAbstractItemView::DoubleClicked|QAbstractItemView::EditKeyPressed);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setContextMenuPolicy(Qt::CustomContextMenu);
        for(int i=0;i<bindings.size();++i){
            const auto &b=bindings.at(i);
            if(!b.action || b.context!=context)continue;
            const int row=table->rowCount();table->insertRow(row);
            auto title=new QTableWidgetItem(QString(b.name).remove('&'));
            title->setFlags(title->flags() & ~Qt::ItemIsEditable);table->setItem(row,0,title);
            auto cell=new QTableWidgetItem(effectiveBinding(i).toString(QKeySequence::PortableText));
            if(stagedBindings.contains(i)){auto f=cell->font();f.setItalic(true);cell->setFont(f);}
            cell->setData(Qt::UserRole,i);table->setItem(row,1,cell);
            const auto group=b.action->property("bindingGroup").toString();
            grouped|=!group.isEmpty();
            auto readOnly=[&](int column,const QString &text){
                auto item=new QTableWidgetItem(text);
                item->setFlags(item->flags() & ~Qt::ItemIsEditable);table->setItem(row,column,item);
            };
            readOnly(2,b.action->objectName());
            readOnly(3,group);
            readOnly(4,b.original.toString(QKeySequence::PortableText));
        }
        table->setColumnHidden(3,!grouped);
        if(!table->rowCount()){delete table;continue;}
        connect(table,&QTableWidget::itemChanged,this,[this,table](QTableWidgetItem *changed){
            if(changed->column()!=1)return;
            // itemChanged fires inside the delegate's commitData; a modal Duplicate Shortcuts box
            // there would make the open editor commit, close and be deleted under the caller's
            // closeEditor. Queue the check until the editor has closed.
            const int row=changed->row();
            QTimer::singleShot(0,table,[this,table,row]{
            auto cell=table->item(row,1);if(!cell)return;
            const int i=cell->data(Qt::UserRole).toInt();
            const auto b=bindings.at(i);if(!b.action)return;
            auto key=QKeySequence::fromString(cell->text(),QKeySequence::PortableText);
            const auto current=effectiveBinding(i);
            if(key==current)return;
            QStringList conflicts;
            // Retail OnShortcutItemChanged (0x110690) message: name without the
            // group prefix, settings id in parentheses, group as [Context: ...].
            auto plainName=[](const ShortcutBinding &s){
                const auto group=s.action->property("bindingGroup").toString();
                auto text=group.isEmpty() || !s.name.startsWith(group+" / ")?s.name:s.name.mid(group.size()+3);
                return text.remove('&');
            };
            // Retail lists every command with the same sequence, whatever its panel; the
            // context prefix on each line shows which editor tab it belongs to.
            if(!key.isEmpty())for(int j=0;j<bindings.size();++j){
                const auto &other=bindings.at(j);
                if(other.action && other.action!=b.action && effectiveBinding(j)==key){
                    auto line=QString("%1: %2 (%3)").arg(other.context,plainName(other),other.action->objectName());
                    const auto group=other.action->property("bindingGroup").toString();
                    if(!group.isEmpty())line+=QString(" [Context: %1]").arg(group);
                    conflicts<<line;
                }
            }
            if(!conflicts.isEmpty()){
                const auto keyText=key.toString(QKeySequence::PortableText);
                QMessageBox box(table);
                box.setWindowTitle(tr("Duplicate Shortcuts"));
                box.setText(QString("The shortcut %1: %2 for %3 (%4) is also used in:\n").arg(b.context,keyText,plainName(b),b.action->objectName())+conflicts.join("\n")+"\n");
                box.setStandardButtons(QMessageBox::Save|QMessageBox::Discard);
                box.setDefaultButton(QMessageBox::Save);
                if(box.exec()!=QMessageBox::Save){
                    QSignalBlocker guard(table);cell->setText(current.toString(QKeySequence::PortableText));return;
                }
            }
            if(key==b.action->shortcut())stagedBindings.remove(i);
            else stagedBindings.insert(i,key);
            {
                QSignalBlocker guard(table);
                auto f=cell->font();f.setItalic(stagedBindings.contains(i));cell->setFont(f);
            }
            filterBindings();
            if(onBindingsDirty)onBindingsDirty();
            });
        });
        connect(table,&QWidget::customContextMenuRequested,this,[this,table](QPoint pos){
            const int row=table->rowAt(pos.y());if(row<0)return;
            auto cell=table->item(row,1);int i=cell->data(Qt::UserRole).toInt();
            QMenu menu(table);
            // Retail OnContextMenu (0x10f640) offers only Revert; Clear Binding is x64.
            auto revert=menu.addAction(tr("Revert"));
            auto clear=menu.addAction(tr("Clear Binding"));clear->setEnabled(!cell->text().isEmpty());
            auto chosen=menu.exec(table->viewport()->mapToGlobal(pos));
            if(!chosen)return;
            auto key=chosen==revert?bindings.at(i).original:QKeySequence();
            if(key==bindings.at(i).action->shortcut())stagedBindings.remove(i);
            else stagedBindings.insert(i,key);
            {
                QSignalBlocker guard(table);
                cell->setText(key.toString(QKeySequence::PortableText));
                auto f=cell->font();f.setItalic(stagedBindings.contains(i));cell->setFont(f);
            }
            filterBindings();
            if(onBindingsDirty)onBindingsDirty();
        });
        bindingTabs->addTab(table,context);
    }
    // BuildTabs (0x110260) adds a text tab for each shown editor with no actions.
    QStringList shownContexts;for(int i=0;i<bindingTabs->count();++i)shownContexts<<bindingTabs->tabText(i);
    for(auto id:workspace->pages.keys()){
        if(!workspace->groupOf(id))continue;
        QStringList own;
        if(id==PanelWorkspace::Sets)own<<tr("Animation Set Editor");
        else if(id==PanelWorkspace::Primary || id==PanelWorkspace::Secondary)own<<tr("Viewport");
        else if(id==PanelWorkspace::Timeline)own<<tr("Clip Editor")<<tr("Graph Editor")<<tr("Motion Editor");
        else if(id==PanelWorkspace::Scripts)own<<tr("Script Editor");
        if(std::any_of(own.cbegin(),own.cend(),[&](const QString &c){return shownContexts.contains(c);}))continue;
        const auto title=workspace->title(id);
        if(title.isEmpty() || shownContexts.contains(title))continue;
        auto page=new QWidget(bindingTabs);
        auto layout=new QVBoxLayout(page);layout->setContentsMargins(2,2,2,2);
        layout->addWidget(new QLabel(tr("This editor has no actions defined.")));layout->addStretch(1);
        bindingTabs->addTab(page,title);shownContexts<<title;
    }
    if(selected>=0 && selected<bindingTabs->count())bindingTabs->setCurrentIndex(selected);
    filterBindings();
}
void applyKeyboardShortcuts(){
    for(auto bar:findChildren<QToolBar*>())for(auto a:bar->actions())registerBinding(a,tr("Global"));
    for(auto a:actions())registerBinding(a,tr("Desktop"));
    for(auto a:menuBar()->actions())if(auto menu=a->menu()){
        if(menu==scriptMenu)continue;
        // Submenus marked "bindAll" are the grouped menus from the menu reorganization:
        // their commands stay bindable even without a shortcut, as they were at top level.
        std::function<void(QMenu*,bool)> walk=[&](QMenu *group,bool all){
            for(auto item:group->actions()){
                if(auto inner=item->menu()){
                    if(inner!=layouts && inner!=recent)walk(inner,inner->menuAction()->property("bindAll").toBool());
                }else registerBinding(item,tr("Desktop"),all);
            }
        };
        for(auto command:menu->actions()){
            registerBinding(command,tr("Desktop"),true);
            if(auto sub=command->menu())if(sub!=layouts && sub!=recent)
                walk(sub,sub->menuAction()->property("bindAll").toBool());
            // Recent entries are per-file; only ClearRecentDocuments is bindable.
            if(command->menu() && command->menu()==recent)registerBinding(clearRecentCommand(),tr("Desktop"),true);
        }
    }
    auto page=new QWidget;page->setObjectName("KeyboardShortcuts");
    auto layout=new QVBoxLayout(page);layout->setContentsMargins(6,6,6,6);
    bindingTabs=new QTabWidget(page);bindingTabs->setDocumentMode(true);
    auto search=new QHBoxLayout;layout->addLayout(search);
    bindingFilter=new QLineEdit;bindingFilter->setClearButtonEnabled(true);
    bindingFilter->setPlaceholderText(tr("Filter by command, panel or shortcut"));
    bindingCount=new QLabel;
    auto refresh=new QPushButton(tr("Refresh"),page);refresh->setAutoDefault(false);
    connect(refresh,&QPushButton::clicked,this,[this]{refreshBindings();});
    search->addWidget(bindingFilter,1);search->addWidget(bindingCount);search->addWidget(refresh);
    connect(bindingFilter,&QLineEdit::textChanged,this,[this]{filterBindings();});
    auto find=new QShortcut(QKeySequence::Find,page);find->setContext(Qt::WidgetWithChildrenShortcut);
    connect(find,&QShortcut::activated,page,[this]{bindingFilter->setFocus();bindingFilter->selectAll();});
    layout->addWidget(bindingTabs);
    installOptionsPage(page);
    refreshBindings();
    // The Screencast tab is registered here too, before the saved layout is read.
    installScreencastPage();
}
// CQScreencastSettingsEditor (cqsfmcontroller/ctor.cpp:76, screencast_editors.cpp):
// a "Screencast" tab in the tab environment, like Screencast Slides. Help >
// Screencast shows it (sfm_controller_r1.cpp:89-92); it floats at 625x540 when
// it has no window and can be docked, tabbed and saved in layouts.
std::function<void()> screencastRefresh;
void installScreencastPage(){
    if(!screencast || workspace->pages.contains(PanelWorkspace::Screencast))return;
    auto page=new QWidget;
    page->setObjectName("QScreencastSettingsEditor");
    page->setWindowTitle(tr("Screencast"));
    auto outer=new QVBoxLayout(page);outer->setContentsMargins(0,0,0,0);
    // The form keeps its width; a narrow dock scrolls instead of forcing the splitter.
    auto scroll=new QScrollArea;scroll->setFrameShape(QFrame::NoFrame);scroll->setWidgetResizable(true);
    outer->addWidget(scroll);
    auto form=new QWidget;scroll->setWidget(form);
    auto grid=new QGridLayout;
    grid->setAlignment(Qt::AlignTop);
    auto box=new QVBoxLayout(form);
    box->addLayout(grid);box->addStretch(1);
    auto separator=[grid](int row){
        auto line=new QFrame;
        line->setFrameShape(QFrame::HLine);
        line->setFixedHeight(6);
        grid->addWidget(line,row,0,1,2);
    };
    int row=0;
    auto label=[&](const char *text){
        grid->addWidget(new QLabel(tr(text)),row,0);
    };
    auto browseFile=[&](QLineEdit *edit,bool save){
        auto button=new QPushButton("...",form);
        button->setFixedWidth(26);
        connect(button,&QPushButton::clicked,this,[this,edit,save](){
            QString file=save?QFileDialog::getSaveFileName(this):QFileDialog::getOpenFileName(this);
            if(!file.isEmpty()){edit->setText(file);emit edit->editingFinished();}
        });
        grid->addWidget(button,row,2);
    };
    auto browseFolder=[&](QLineEdit *edit){
        auto button=new QPushButton("...",form);
        button->setFixedWidth(26);
        connect(button,&QPushButton::clicked,this,[this,edit]{
            QString dir=QFileDialog::getExistingDirectory(this);
            if(!dir.isEmpty()){edit->setText(dir);emit edit->editingFinished();}
        });
        grid->addWidget(button,row,2);
    };
    auto activeCheck=new QCheckBox;
    label("Recording Active");
    grid->addWidget(activeCheck,row++,1);
    separator(row++);
    auto keyCheck=new QCheckBox;
    auto keyDelay=new QLineEdit;
    keyDelay->setMaximumWidth(70);
    label("Keyboard Press (non focus)");
    {
        auto strip=new QHBoxLayout;
        strip->addWidget(keyCheck);
        strip->addWidget(keyDelay);
        strip->addWidget(new QLabel(tr("msec")));
        strip->addStretch(1);
        grid->addLayout(strip,row++,1);
    }
    auto mouseCheck=new QCheckBox;
    auto mouseDelay=new QLineEdit;
    mouseDelay->setMaximumWidth(70);
    label("Mouse Release");
    {
        auto strip=new QHBoxLayout;
        strip->addWidget(mouseCheck);
        strip->addWidget(mouseDelay);
        strip->addWidget(new QLabel(tr("msec")));
        strip->addStretch(1);
        grid->addLayout(strip,row++,1);
    }
    auto menuCheck=new QCheckBox;
    label("Capture Context Menus");
    {
        auto strip=new QHBoxLayout;
        strip->addWidget(menuCheck);
        strip->addStretch(1);
        grid->addLayout(strip,row++,1);
    }
    separator(row++);
    auto movieEdit=new QLineEdit;
    label("Full Movie Path");
    grid->addWidget(movieEdit,row,1);
    browseFile(movieEdit,true);
    row++;
    auto rootEdit=new QLineEdit;
    label("Screenshot Root Directory");
    grid->addWidget(rootEdit,row,1);
    browseFolder(rootEdit);
    row++;
    auto createEdit=new QLineEdit;
    label("Create Movie Command");
    grid->addWidget(createEdit,row,1);
    browseFile(createEdit,false);
    row++;
    auto createArgsEdit=new QLineEdit;
    label("Create Movie Arguments");
    grid->addWidget(createArgsEdit,row++,1);
    auto afterEdit=new QLineEdit;
    label("After Movie Command");
    grid->addWidget(afterEdit,row,1);
    browseFile(afterEdit,false);
    row++;
    auto afterArgsEdit=new QLineEdit;
    label("After Movie Arguments");
    grid->addWidget(afterArgsEdit,row++,1);
    separator(row++);
    // The retail desktop is the virtual capture desktop; the x64 build uses the
    // main editor window as its stand-in.
    auto sizeCombo=new QComboBox;
    sizeCombo->addItem(tr("Current"),0);
    sizeCombo->addItem(tr("1080p"),1);
    sizeCombo->addItem(tr("720p"),2);
    sizeCombo->addItem(tr("16 : 9"),3);
    sizeCombo->addItem(tr("4 : 3"),4);
    auto getButton=new QPushButton(tr("Get"));
    auto widthEdit=new QLineEdit;
    auto heightEdit=new QLineEdit;
    widthEdit->setMaximumWidth(60);
    heightEdit->setMaximumWidth(60);
    auto setButton=new QPushButton(tr("Set"));
    label("Desktop Window Size");
    {
        auto strip=new QHBoxLayout;
        strip->addWidget(sizeCombo);
        strip->addWidget(getButton);
        strip->addWidget(widthEdit);
        strip->addWidget(heightEdit);
        strip->addWidget(setButton);
        strip->addStretch(1);
        grid->addLayout(strip,row++,1);
    }
    connect(sizeCombo,QOverload<int>::of(&QComboBox::activated),this,[this,sizeCombo,widthEdit,heightEdit](int option){
        // The tab is permanent now, so save the choice here rather than on a dialog close.
        screencast->sizeOption=sizeCombo->itemData(option).toInt();
        screencast->save(settings);
        int w=widthEdit->text().toInt();
        int h=heightEdit->text().toInt();
        if(w<200)return;
        switch(option){
        case 0:
            w=width();h=height();break;
        case 1:
            w=1920;h=1080;break;
        case 2:
            w=1280;h=720;break;
        case 3:
            w-=w%32;h=int(w*0.5625);break;
        case 4:
            w-=w%8;h=int(w*0.75);break;
        }
        widthEdit->setText(QString::number(w));
        heightEdit->setText(QString::number(h));
        if(option!=0)resize(w,h);
    });
    connect(getButton,&QPushButton::clicked,this,[this,widthEdit,heightEdit]{
        widthEdit->setText(QString::number(width()));
        heightEdit->setText(QString::number(height()));
    });
    connect(setButton,&QPushButton::clicked,this,[this,widthEdit,heightEdit]{
        int w=widthEdit->text().toInt();
        int h=heightEdit->text().toInt();
        if(w>=200 && h>=200)resize(w,h);
    });
    separator(row++);
    auto startSession=new QPushButton(tr("Start New Session"));
    grid->addWidget(startSession,row++,1);
    auto runCreate=new QPushButton(tr("Execute Create Movie"));
    grid->addWidget(runCreate,row++,1);
    auto runAfter=new QPushButton(tr("Execute After Movie"));
    grid->addWidget(runAfter,row++,1);
    auto showFolder=new QPushButton(tr("Show in Explorer"));
    grid->addWidget(showFolder,row++,1);
    auto sync=[this,activeCheck,keyCheck,keyDelay,mouseCheck,mouseDelay,menuCheck,movieEdit,rootEdit,
               createEdit,createArgsEdit,afterEdit,afterArgsEdit,sizeCombo]{
        auto &tool=*screencast;
        tool.active=activeCheck->isChecked();
        tool.captureKeyboard=keyCheck->isChecked();
        tool.keyboardDelay=keyDelay->text().toInt();
        tool.captureMouseRelease=mouseCheck->isChecked();
        tool.mouseReleaseDelay=mouseDelay->text().toInt();
        tool.captureContextMenus=menuCheck->isChecked();
        tool.moviePath=movieEdit->text();
        tool.root=rootEdit->text();
        tool.createCommand=createEdit->text();
        tool.createArgs=createArgsEdit->text();
        tool.afterCommand=afterEdit->text();
        tool.afterArgs=afterArgsEdit->text();
        tool.sizeOption=sizeCombo->currentData().toInt();
        if(tool.active)tool.activate();
        else tool.deactivate();
        tool.save(settings);
    };
    for(auto check:{activeCheck,keyCheck,mouseCheck,menuCheck})connect(check,&QCheckBox::clicked,this,sync);
    for(auto edit:{keyDelay,mouseDelay,movieEdit,rootEdit,createEdit,createArgsEdit,afterEdit,afterArgsEdit})
        connect(edit,&QLineEdit::editingFinished,this,sync);
    // Start New Session is ResetSession_111c00, the same as Alt+F12.
    connect(startSession,&QPushButton::clicked,this,[this,sync]{sync();screencast->resetSession();});
    connect(runCreate,&QPushButton::clicked,this,[this,sync]{sync();screencast->runCreate(false);});
    connect(runAfter,&QPushButton::clicked,this,[this,sync]{sync();screencast->runAfter();});
    connect(showFolder,&QPushButton::clicked,this,[this,sync]{
        sync();
        QString dir=screencast->sessionDir.isEmpty()?screencast->root:screencast->sessionDir;
        if(!dir.isEmpty())QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    // Reload the fields from the tool whenever the tab is shown again.
    screencastRefresh=[this,activeCheck,keyCheck,keyDelay,mouseCheck,mouseDelay,menuCheck,movieEdit,rootEdit,
                       createEdit,createArgsEdit,afterEdit,afterArgsEdit,sizeCombo,widthEdit,heightEdit]{
        const auto &tool=*screencast;
        activeCheck->setChecked(tool.active);
        keyCheck->setChecked(tool.captureKeyboard);
        keyDelay->setText(QString::number(tool.keyboardDelay));
        mouseCheck->setChecked(tool.captureMouseRelease);
        mouseDelay->setText(QString::number(tool.mouseReleaseDelay));
        menuCheck->setChecked(tool.captureContextMenus);
        movieEdit->setText(tool.moviePath);
        rootEdit->setText(tool.root);
        createEdit->setText(tool.createCommand);
        createArgsEdit->setText(tool.createArgs);
        afterEdit->setText(tool.afterCommand);
        afterArgsEdit->setText(tool.afterArgs);
        sizeCombo->setCurrentIndex(sizeCombo->findData(tool.sizeOption));
        widthEdit->setText(QString::number(width()));
        heightEdit->setText(QString::number(height()));
    };
    screencastRefresh();
    // Ctrl+F12 changes the active flag outside the tab; keep the check box current.
    screencast->stateChanged=[activeCheck,tool=screencast]{QSignalBlocker block(activeCheck);activeCheck->setChecked(tool->active);};
    workspace->registerPage(PanelWorkspace::Screencast,page);
}
void openScreencast(){
    // A hidden tab may hold edits from before the last Ctrl+F12; the tool is current.
    if(screencastRefresh && !workspace->active(PanelWorkspace::Screencast))screencastRefresh();
    workspace->open(PanelWorkspace::Screencast);
}
void aboutSfm(){
    QString text="<table>";
    text.append("<tr><td>&nbsp;</td><td></td></tr>");
    text.append(QStringLiteral("<tr><td><b>Version:</b></td><td><b>%1 (%2)</b></td></tr>")
        .arg(QLatin1String(SfmVersionString()),QLatin1String(SfmVersionChannel())));
    text+="</table>";
    text+="<p>Copyright by Valve Corporation. All rights reserved.";
    QMessageBox::about(this,tr("About Horse Filmmaker [Alpha]"),text);
}
