// Retail CQSFMMainWindow::CreateEditMenu_a8730 and SendKey_a0830.
// Keep the panel that owned focus before the popup stole it. Call the
// panel's operation directly so a shortcut cannot recursively open itself.
QPointer<QWidget> lastEditFocus,menuEditFocus;
QAction *editCommands[4]={};
bool editPopup=false;
QWidget *editTarget()const{
    QWidget *target=editPopup?menuEditFocus.data():QApplication::focusWidget();
    return target && target->isVisible() && target->isEnabled()?target:nullptr;
}
template<class Text> bool textEditCommand(Text *field,int op,bool execute){
    const bool writable=!field->isReadOnly();
    bool selected,canUndo,canRedo,canDelete;
    if constexpr(std::is_same_v<Text,QLineEdit>){
        selected=field->hasSelectedText();
        canUndo=field->isUndoAvailable();canRedo=field->isRedoAvailable();
        canDelete=selected || field->cursorPosition()<field->text().size();
        if(op==2 && (!writable || QApplication::clipboard()->text().isEmpty()))return false;
        if((op==0 || op==1) && field->echoMode()!=QLineEdit::Normal)return false;
    }else{
        auto cursor=field->textCursor();
        selected=cursor.hasSelection();canDelete=selected || !cursor.atEnd();
        canUndo=field->document()->isUndoAvailable();canRedo=field->document()->isRedoAvailable();
        if(op==2 && (!writable || !field->canPaste()))return false;
    }
    if(op!=1 && !writable)return false;
    if((op==0 || op==1) && !selected)return false;
    if((op==3 && !canDelete) || (op==4 && !canUndo) || (op==5 && !canRedo))return false;
    if(execute)switch(op){
        case 0:field->cut();break;
        case 1:field->copy();break;
        case 2:field->paste();break;
        case 3:
            if constexpr(std::is_same_v<Text,QLineEdit>)field->del();
            else {auto cursor=field->textCursor();cursor.deleteChar();field->setTextCursor(cursor);}
            break;
        case 4:field->undo();break;
        case 5:field->redo();break;
    }
    return true;
}
bool routeEdit(int op,bool execute){
    QWidget *focus=editTarget();
    if(auto spin=qobject_cast<QAbstractSpinBox*>(focus))focus=spin->findChild<QLineEdit*>();
    if(auto combo=qobject_cast<QComboBox*>(focus))focus=combo->lineEdit();
    // Retail OnUndo/OnRedo (sfm_controller_r1.cpp:31-39) always run the document
    // undo. Ctrl+Z typed inside a field still reaches the field itself through
    // its ShortcutOverride; only Cut/Copy/Paste/Delete route to a text widget.
    if(op<4){
        if(auto line=qobject_cast<QLineEdit*>(focus))return textEditCommand(line,op,execute);
        if(auto plain=qobject_cast<QPlainTextEdit*>(focus))return textEditCommand(plain,op,execute);
        if(auto rich=qobject_cast<QTextEdit*>(focus))return textEditCommand(rich,op,execute);
    }
    if(op>=4){
        // r2x_b.cpp OnUndo/OnRedo: denied undo or redo plays the deny sound.
        if(movie || openRequested || take || inGame || scriptRunning){if(execute)playUndoDeny();return false;}
        auto &j=ClipHistory::journal;
        if(op==4 && !history.canUndo() && j.back.isEmpty()){if(execute)playUndoDeny();return false;}
        if(op==5 && !history.canRedo() && j.forward.isEmpty()){if(execute)playUndoDeny();return false;}
        if(execute){if(op==4)undoEdit();else redoEdit();}
        return true;
    }
    if(!focus || movie || openRequested || take || inGame || scriptRunning)return false;
    return treeMenuCommand(focus,op,execute) || clipMenuCommand(focus,op,execute) || graphMenuCommand(focus,op,execute) ||
        panelKeyCommand(focus,op,execute);
}
// Retail SendKey_a0830 sends Ctrl+X/C/V or Delete to the focus widget, which
// reaches that panel's own shortcuts (Storyboard Delete, clip bin, particle
// tool). Find the same enabled command without synthesizing input. Panels
// with dedicated routing above never fall through to their raw shortcuts.
bool panelKeyCommand(QWidget *focus,int op,bool execute){
    auto inside=[focus](QWidget *w){return w && (w==focus || w->isAncestorOf(focus));};
    if(inside(timeline) || inside(browserContainer) || inside(sets) || focus==sets->focusProxy() || inside(elements) ||
       inside(elementData) || inside(graphOutliner))return false;
    const QList<QKeySequence> keys=op==3?QList<QKeySequence>{QKeySequence(Qt::Key_Delete)}:
        QKeySequence::keyBindings(op==0?QKeySequence::Cut:op==1?QKeySequence::Copy:QKeySequence::Paste);
    auto bound=[&keys](const QList<QKeySequence> &list){
        for(const auto &k:list)if(keys.contains(k))return true;
        return false;
    };
    auto own=[this](QAction *a){
        return a==undoClipAction || a==redoClipAction || std::find(std::begin(editCommands),std::end(editCommands),a)!=std::end(editCommands);
    };
    // Window-level actions are menu commands registered for detached panels.
    for(QWidget *w=focus;w && w!=this && !w->isWindow();w=w->parentWidget()){
        for(auto a:w->actions()){
            if(own(a) || !a->isEnabled() || !a->isVisible() || !bound(a->shortcuts()) ||
               (a->shortcutContext()==Qt::WidgetShortcut && w!=focus))continue;
            if(execute)a->trigger();
            return true;
        }
        for(auto key:w->findChildren<QShortcut*>(Qt::FindDirectChildrenOnly)){
            if(!key->isEnabled() || !bound(key->keys()) || (key->context()==Qt::WidgetShortcut && w!=focus))continue;
            if(execute)emit key->activated();
            return true;
        }
    }
    // QAbstractItemView answers Copy with the current cell's display text.
    if(op==1){
        auto view=qobject_cast<QAbstractItemView*>(focus);
        if(!view && focus->parentWidget())view=qobject_cast<QAbstractItemView*>(focus->parentWidget());
        if(view && (view==focus || view->viewport()==focus) && view->model()){
            const auto value=view->currentIndex().data(Qt::DisplayRole);
            if(!view->currentIndex().isValid() || !value.canConvert<QString>() || value.toString().isEmpty())return false;
            if(execute)QApplication::clipboard()->setText(value.toString());
            return true;
        }
    }
    return false;
}
// Retail r2x_b.cpp PlayUndoDenySound: tools/ifm/ifm_denyundo.wav at volume 0.5.
// Only a loose GAME or PLATFORM file is played. SFM_QT_SILENT mutes it.
void playUndoDeny(){
    static Pcm deny;
    static bool loaded=false;
    if(!qgetenv("SFM_QT_SILENT").isEmpty())return;
    if(!loaded){
        loaded=true;
        char path[1024]={};
        if(QtLooseSoundPath("tools/ifm/ifm_denyundo.wav",path,sizeof path)){
            QFile file(QString::fromLocal8Bit(path));
            QString error;
            if(file.size()<(16<<20) && file.open(QIODevice::ReadOnly)){
                const auto bytes=file.readAll();
                if(!decodeWave(deny,bytes.constData(),int(bytes.size()),error))deny=Pcm();
            }
        }
    }
    if(deny.bytes.isEmpty() || !playPickerWave(deny,0.5,1.))QApplication::beep();
}
void installEditCommands(QMenu *edit,SharedMenus::Host &host){
    // Undo, Redo and the clipboard block come from SharedMenus (the same menu as
    // SessionHome). Host::command stores undoClipAction, redoClipAction and
    // editCommands, and the deny shortcuts call routeEdit.
    SharedMenus::buildEdit(host,edit);
    connect(qApp,&QApplication::focusChanged,this,[this](QWidget*,QWidget *now){
        if(!now || qobject_cast<QMenuBar*>(now) || qobject_cast<QMenu*>(now))return;
        if(now->window()==this->window() || workspace->floating.contains(now->window()))lastEditFocus=now;
    });
    connect(edit,&QMenu::aboutToShow,this,[this]{
        menuEditFocus=lastEditFocus;
        editPopup=true;
        // mainwindow_edit_r14.cpp:11-44 labels Undo/Redo from the document
        // history even while a text field has focus.
        refreshEditMenu();
        undoClipAction->setEnabled(routeEdit(4,false));
        redoClipAction->setEnabled(routeEdit(5,false));
        // Retail mainwindow_edit_r14.cpp OnAboutToShowEditMenu enables only
        // Undo/Redo; Cut/Copy/Paste/Delete stay clickable and do nothing
        // when routeEdit finds no target.
        for(auto a:editCommands)a->setEnabled(true);
    });
    connect(edit,&QMenu::aboutToHide,this,[this,edit]{
        // QMenu can hide before it emits triggered().
        QTimer::singleShot(0,this,[this,edit]{
            if(edit->isVisible())return;
            editPopup=false;menuEditFocus.clear();refreshEditMenu();
            for(auto a:editCommands)a->setEnabled(true);
        });
    });
}
