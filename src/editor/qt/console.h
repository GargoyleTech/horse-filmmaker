static ConsoleService consoleService={};
void QtBindConsole(ConsoleService service){consoleService=service;}
// Drains the engine sink's pending batch so editor-written console lines
// keep their order with earlier engine Msg output (retail uses Msg).
static void (*consoleFlush)()=nullptr;
void QtBindConsoleFlush(void (*flush)()){consoleFlush=flush;}
static QStringList consoleHistory;
static QTextDocument *consoleDocument=nullptr;
// console_commands.inl: commands accepted only from this input line.
bool QtConsoleWatchFile(const QString &line);

// Retail fires OnBackquoteHasBeenPressed (sfm_controller_r2d.cpp:55-64) from
// the backquote key, which toggles the Console, while Windows > Console only
// calls OnShowConsoleWidget. The x64 menu action carries the key, so the
// QShortcutEvent it receives before triggering marks a key activation.
static bool consoleBackquote=false;
class ConsoleBackquoteFilter:public QObject {
public:
    using QObject::QObject;
    bool eventFilter(QObject *watched,QEvent *event) override{
        if(event->type()==QEvent::Shortcut && !static_cast<QShortcutEvent*>(event)->isAmbiguous())consoleBackquote=true;
        return QObject::eventFilter(watched,event);
    }
};
static QAction *consoleBackquoteAction(QAction *action){
    // Retail reacts once per WM_KEYUP, so a held key must not keep toggling.
    action->setAutoRepeat(false);action->installEventFilter(new ConsoleBackquoteFilter(action));return action;
}
static bool takeConsoleBackquote(){bool pressed=consoleBackquote;consoleBackquote=false;return pressed;}
// Retail console fonts (console.cpp:211, 279-292): Courier 9 for the output,
// fixed-pitch Courier 8 for the command line and the completion popup. Courier
// New stands in where the bitmap Courier cannot be rendered.
static QFont consoleFont(int points){
    QFont font;font.setFamilies({QStringLiteral("Courier"),QStringLiteral("Courier New")});
    font.setPointSize(points);font.setStyleHint(QFont::TypeWriter);font.setFixedPitch(true);return font;
}

class ConsoleLogView:public QPlainTextEdit {
public:
    // Retail changeEvent 0xb83c0: four space widths per tab stop.
    void tabStops(){
        setTabStopDistance(4*QFontMetricsF(document()->defaultFont()).horizontalAdvance(QLatin1Char(' ')));
    }
protected:
    void changeEvent(QEvent *event) override{
        QPlainTextEdit::changeEvent(event);
        if(event->type()==QEvent::FontChange)tabStops();
    }
    void resizeEvent(QResizeEvent *event) override{
        auto bar=verticalScrollBar();
        bool follow=bar->value()+1>=bar->maximum() && !textCursor().hasSelection();
        QPlainTextEdit::resizeEvent(event);
        if(follow)bar->setValue(bar->maximum());
    }
};

class ConsolePanel:public QWidget {
    Q_OBJECT
    struct Hint {
        QString name,detail,help;
        bool hasValue;
        QString completion() const{return hasValue?name+" "+detail:name;}
    };
    QVector<Hint> results;
    QString draft;
    // Last line text at a Tab press; like the retail m_s24, the next Tab with
    // the list open steps to the next match instead of expanding again.
    QString tabPrefix;
    int position=0;
    bool redraw=false;
    // Window whose moves and deactivation close the floating completion list.
    QPointer<QWidget> matchFrame;
    // OnShowConsoleWidget state (sfm_controller_r1c.cpp:12-24) that a later
    // backquote restores (RestoreConsole_9a570). The x64 build returns focus to
    // the widget that had it instead of only to the engine window.
    // A floating shell that was closed only hides with its tabs (panels.h
    // hiddenShell), so a backquote hides it again instead of dropping the page.
    bool wasClosed=false,wasMinimized=false,wasHiddenShell=false;
    QPointer<QWidget> priorFocus;
    static void addHint(void *ctx,const char *name,const char *value,const char *help){
        auto panel=static_cast<ConsolePanel*>(ctx);
        panel->results.append(Hint{QString::fromLocal8Bit(name),value?QString::fromLocal8Bit(value):QString(),
                                    help?QString::fromLocal8Bit(help).simplified().left(300):QString(),value!=nullptr});
    }
    void remember(QString line,bool record){
        // Retail QComboBox InsertAtBottom with duplicates disabled: Return adds a
        // new line at the end and leaves a repeated one where it was (the match
        // is case-insensitive, like its completer). Submit records nothing.
        if(record && !consoleHistory.contains(line,Qt::CaseInsensitive))consoleHistory.append(line);
        position=consoleHistory.size();draft.clear();
        history->blockSignals(true);history->clear();history->addItems(consoleHistory);
        history->setCurrentIndex(-1);history->blockSignals(false);
    }
    void choose(int index){
        if(index<0 || index>=results.size())return;
        input->setText(results[index].completion());matches->hide();input->setFocus();
    }
    // Completer popup Up/Down with wrap-around; OnCompletionHighlighted writes
    // the highlighted row into the line.
    void stepMatch(int d){
        int n=matches->count(),row=matches->currentRow();
        if(n<=0)return;
        row=row<0?(d<0?n-1:0):(row+n+d)%n;
        matches->setCurrentRow(row);input->setText(results[row].completion());
    }
    void placeMatches(){
        int rows=qMin(20,matches->count());
        int h=rows*qMax(1,matches->sizeHintForRow(0))+2*matches->frameWidth();
        QPoint top=history->mapToGlobal(QPoint(0,0)),bottom=history->mapToGlobal(QPoint(0,history->height()));
        auto screen=history->screen();
        QRect area=screen?screen->availableGeometry():QRect(top,QSize(history->width(),h*2+history->height()));
        int below=area.bottom()+1-bottom.y(),above=top.y()-area.top();
        int y=bottom.y();
        if(h>below && above>below){h=qMin(h,above);y=top.y()-h;}
        else h=qMin(h,qMax(below,matches->sizeHintForRow(0)));
        matches->setGeometry(top.x(),y,history->width(),h);
        if(matchFrame!=input->window()){
            if(matchFrame)matchFrame->removeEventFilter(this);
            matchFrame=input->window();matchFrame->installEventFilter(this);
        }
    }
    // A click on the list must reach pickHint before focus changes close it.
    void dropMatchesLater(){
        QTimer::singleShot(0,this,[this]{if(!input->hasFocus() && !matches->underMouse())matches->hide();});
    }
    void tabComplete(){
        // Retail OnTabKeyWasPressed: with the popup open and the line still
        // starting with the last Tab text, Tab moves to the next match.
        QString text=input->text();
        if(!tabPrefix.isEmpty() && !text.isEmpty() && text.startsWith(tabPrefix,Qt::CaseInsensitive) && !matches->isHidden()){stepMatch(1);return;}
        if(matches->isHidden())suggest(text);
        if(matches->isHidden())return;
        if(results.size()==1){choose(0);return;}
        QString prefix=results.first().name;
        for(auto &hint:results){
            int i=0;
            while(i<hint.name.size() && i<prefix.size() && hint.name[i].toLower()==prefix[i].toLower())++i;
            prefix.truncate(i);
        }
        // Retail setEditText(common) also adopts the matches' letter case. It
        // only extends the line: a longer picked completion is kept.
        if(!prefix.isEmpty() && prefix!=text && prefix.size()>=text.size()){input->setText(prefix);suggest(prefix);}
        tabPrefix=input->text();
        if(results.size()==1)choose(0);
    }
    bool eventFilter(QObject *watched,QEvent *event) override{
        if(matchFrame && watched==matchFrame.data()){
            auto t=event->type();
            if(t==QEvent::Move || t==QEvent::Resize || t==QEvent::Hide || t==QEvent::WindowStateChange)matches->hide();
            else if(t==QEvent::WindowDeactivate)dropMatchesLater();
            return QWidget::eventFilter(watched,event);
        }
        // An ignored ShortcutOverride propagates from the line edit to the
        // editable combo, whose event() hands it straight back to
        // QLineEdit::event (no filter) and accepts it. Ignore it here too.
        if(watched==history && event->type()==QEvent::ShortcutOverride &&
           static_cast<QKeyEvent*>(event)->key()==Qt::Key_QuoteLeft){event->ignore();return true;}
        // The editable combo is its line edit's focus proxy, so the combo is the
        // focus widget and gets the ShortcutOverride and KeyPress first; it then
        // hands KeyPress straight to QLineEdit::event, past this filter. Handle
        // the keys at either widget, or Return reaches neither (unaccepted, the
        // override climbs to window shortcuts) and never runs the command.
        if(watched!=input && watched!=history)return QWidget::eventFilter(watched,event);
        if(event->type()==QEvent::FocusOut)dropMatchesLater();
        if(event->type()==QEvent::ShortcutOverride){
            auto key=static_cast<QKeyEvent*>(event);
            // QLineEdit accepts the override for printable keys, which would type
            // the backquote instead of letting the Console action toggle.
            if(key->key()==Qt::Key_QuoteLeft){event->ignore();return true;}
            if(key->modifiers()&Qt::AltModifier)return false;
            if(key->key()<Qt::Key_Escape || key->key()==Qt::Key_Left || key->key()==Qt::Key_Right ||
               key->key()==Qt::Key_Delete || key->key()==Qt::Key_Insert ||
               key->key()==Qt::Key_Up || key->key()==Qt::Key_Down ||
               key->key()==Qt::Key_Tab || key->key()==Qt::Key_Backtab ||
               key->key()==Qt::Key_Return || key->key()==Qt::Key_Enter || key->key()==Qt::Key_Escape){
                event->accept();return true;
            }
        }
        if(event->type()==QEvent::KeyPress){
            int k=static_cast<QKeyEvent*>(event)->key();
            if(k==Qt::Key_Return || k==Qt::Key_Enter){execute(true);return true;}
            if(k==Qt::Key_Tab){tabComplete();return true;}
            if(k==Qt::Key_Escape){
                if(matches->isHidden())input->clear();else matches->hide();
                return true;
            }
            if(k==Qt::Key_Down || k==Qt::Key_Up){
                int d=k==Qt::Key_Up?-1:1;
                if(!matches->isHidden())stepMatch(d);
                else{
                    if(position==consoleHistory.size())draft=input->text();
                    position=qBound(0,position+d,consoleHistory.size());
                    input->setText(position==consoleHistory.size()?draft:consoleHistory[position]);
                }
                return true;
            }
        }
        return QWidget::eventFilter(watched,event);
    }
public:
    QPlainTextEdit *output;
    QComboBox *history;
    QLineEdit *input;
    QListWidget *matches;
    ConsolePanel(){
        setObjectName("QConsoleWidget");
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(8,8,8,8);layout->setSpacing(8);
        output=new ConsoleLogView;output->setObjectName("QConsoleTextEdit");
        output->setReadOnly(true);output->setWordWrapMode(QTextOption::NoWrap);
        if(!consoleDocument){
            consoleDocument=new QTextDocument(qApp);
            consoleDocument->setDocumentLayout(new QPlainTextDocumentLayout(consoleDocument));
            consoleDocument->setMaximumBlockCount(10000);
            consoleDocument->setDefaultFont(consoleFont(9));
        }
        output->setDocument(consoleDocument);
        static_cast<ConsoleLogView*>(output)->tabStops();
        // Retail CQConsoleTextEdit: widget-scoped Copy, click-only focus.
        output->setFocusPolicy(Qt::ClickFocus);
        {
            auto copyAction=new QAction(output);copyAction->setShortcut(QKeySequence::Copy);
            copyAction->setShortcutContext(Qt::WidgetShortcut);
            connect(copyAction,&QAction::triggered,output,&QPlainTextEdit::copy);output->addAction(copyAction);
        }
        layout->addWidget(output,1);
        // Retail QCompleter PopupCompletion list (console.cpp:284-293): floats
        // under the command line, at most 20 rows, never takes the focus.
        matches=new QListWidget(this);
        matches->setWindowFlags(Qt::ToolTip|Qt::FramelessWindowHint|Qt::WindowDoesNotAcceptFocus);
        matches->setAttribute(Qt::WA_ShowWithoutActivating);matches->setFocusPolicy(Qt::NoFocus);
        matches->setAutoFillBackground(true);matches->setUniformItemSizes(true);
        matches->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        matches->setFont(consoleFont(8));matches->hide();
        auto bar=new QHBoxLayout;bar->setSpacing(8);layout->addLayout(bar);
        history=new QComboBox;history->setObjectName("QCommandComboBox");
        history->setEditable(true);history->setInsertPolicy(QComboBox::NoInsert);history->setMaxVisibleItems(20);
        history->setCompleter(nullptr);history->setMinimumWidth(20);history->setFixedHeight(26);
        history->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        history->addItems(consoleHistory);history->setCurrentIndex(-1);position=consoleHistory.size();
        input=history->lineEdit();input->setObjectName("QCommandLineEdit");
        history->setFont(consoleFont(8));input->setFont(consoleFont(8));input->installEventFilter(this);
        history->installEventFilter(this);
        input->setPlaceholderText(tr("Enter command"));setFocusProxy(input);
        bar->addWidget(history,1);
        auto run=new QPushButton(tr("Submit")),clearButton=new QPushButton(tr("Clear"));
        for(auto button:{run,clearButton}){button->setFixedSize(80,26);bar->addWidget(button);}
        connect(run,SIGNAL(clicked()),this,SLOT(submit()));
        connect(clearButton,SIGNAL(clicked()),this,SLOT(clearLog()));
        connect(matches,SIGNAL(itemClicked(QListWidgetItem*)),this,SLOT(pickHint()));
        connect(input,&QLineEdit::textEdited,this,[this](const QString &text){tabPrefix.clear();suggest(text);});
        connect(history,SIGNAL(activated(int)),this,SLOT(recall(int)));
        if(consoleDocument->isEmpty() && !consoleService.submit){
            QFile log("usermod/console.log");
            if(log.open(QIODevice::ReadOnly)){log.seek(qMax<qint64>(0,log.size()-32000));output->setPlainText(QString::fromLocal8Bit(log.readAll()));}
        }
        run->setEnabled(consoleService.submit!=nullptr);
        input->setReadOnly(!consoleService.submit);
    }
    void append(const QString &text,int r,int g,int b,bool signature=false){
        auto scroll=output->verticalScrollBar();
        QTextCursor cursor(consoleDocument);cursor.movePosition(QTextCursor::End);
        QTextCharFormat format;format.setForeground(QColor(r,g,b));
        if(!signature)cursor.insertText(text,format);
        else{
            // Qt's automatic fallback for Courier New can miss these
            // supplementary-plane glyphs even when the font is installed.
            QTextCharFormat wings=format;
            wings.setFontFamilies({QStringLiteral("Segoe UI Historic"),QStringLiteral("Noto Sans Egyptian Hieroglyphs")});
            wings.setFontPointSize(13);
            const QRegularExpression ornaments(QStringLiteral("[\\x{131A9}\\x{131AA}]"));
            auto matches=ornaments.globalMatch(text);
            qsizetype start=0;
            while(matches.hasNext()){
                const auto match=matches.next();
                cursor.insertText(text.mid(start,match.capturedStart()-start),format);
                cursor.insertText(match.captured(),wings);
                start=match.capturedEnd();
            }
            cursor.insertText(text.mid(start),format);
        }
        // Retail OnColorPrintInternally moves the cursor to the end and calls
        // setTextCursor for every print, so new output always shows.
        output->setTextCursor(cursor);scroll->setValue(scroll->maximum());
    }
    bool needsUpdate(){
        bool pending=redraw;redraw=false;return pending;
    }
    // IsTabActive_69e8f0: the Console is the current tab of an active,
    // unminimized window. Without a workspace the panel is its own window.
    bool backquoteActive(PanelWorkspace *workspace)const{
        const QWidget *frame=window();
        if(workspace){
            auto g=workspace->groupOf(PanelWorkspace::Console);
            if(!g || g->current()!=PanelWorkspace::Console)return false;
            frame=g->window();
        }else if(isHidden())return false;
        return frame->isActiveWindow() && !frame->isMinimized();
    }
    // OnShowConsoleWidget: note the state before the Console is shown.
    void noteShow(PanelWorkspace *workspace){
        QWidget *frame=window();
        if(workspace){
            auto g=workspace->groupOf(PanelWorkspace::Console);
            wasClosed=!g;frame=g && g->window()!=workspace->window()?g->window():nullptr;
            wasHiddenShell=g && workspace->hiddenShell(g);
        }else{wasClosed=isHidden();wasHiddenShell=false;}
        wasMinimized=frame && frame->isMinimized();
        QWidget *focus=QApplication::focusWidget();
        priorFocus=focus && focus!=this && !isAncestorOf(focus)?focus:nullptr;
    }
    // RestoreConsole_9a570(true): close or minimize the Console again and give
    // the focus back.
    void restoreFromBackquote(PanelWorkspace *workspace){
        matches->hide();
        if(wasHiddenShell && workspace){
            auto g=workspace->groupOf(PanelWorkspace::Console);
            if(g && g->window()!=workspace->window())g->window()->hide();
        }else if(wasClosed){
            if(workspace)workspace->closePage(PanelWorkspace::Console);else hide();
        }else if(wasMinimized){
            QWidget *frame=window();
            if(workspace){auto g=workspace->groupOf(PanelWorkspace::Console);frame=g?g->window():nullptr;}
            if(frame && (!workspace || frame!=workspace->window()))frame->showMinimized();
        }
        if(priorFocus && priorFocus->isVisible() && !priorFocus->window()->isMinimized()){
            priorFocus->window()->activateWindow();priorFocus->setFocus(Qt::OtherFocusReason);
        }
    }
protected:
    void hideEvent(QHideEvent *event) override{
        matches->hide();QWidget::hideEvent(event);
    }
public slots:
    void recall(int index){
        matches->hide();position=index<0?consoleHistory.size():index;input->setFocus();
    }
    void pickHint(){input->window()->activateWindow();choose(matches->currentRow());}
    void suggest(QString text){
        matches->hide();matches->clear();results.clear();position=consoleHistory.size();
        if(!consoleService.complete || text.isEmpty() || text.contains(QRegularExpression("[\\s;]")))return;
        consoleService.complete(text.toLocal8Bit(),addHint,this);
        if(results.isEmpty())return;
        std::sort(results.begin(),results.end(),[](const Hint &a,const Hint &b){return a.name.compare(b.name,Qt::CaseInsensitive)<0;});
        // Retail rows are "name" or "name value" (UpdateCompletions_b71b0); the
        // help text stays in the x64 tooltip.
        for(auto &item:results){
            QString label=item.name;
            if(item.hasValue)label+=" "+item.detail.left(200);
            // Retail lists every match (no row cap); the popup shows 20 rows and scrolls.
            auto row=new QListWidgetItem(label,matches);row->setToolTip(item.help);
        }
        if(!input->isVisible())return;
        placeMatches();matches->show();matches->raise();
    }
    void clearLog(){
        output->clear();if(consoleService.clear)consoleService.clear();input->setFocus();
    }
    // The Submit button: retail OnCommandAccepted adds no history entry.
    void submit(){execute(false);}
private:
    void execute(bool record){
        QString line=input->text().trimmed();
        if(!consoleService.submit || line.isEmpty())return;
        auto raw=line.toLocal8Bit();
        // Retail CQCommandLineEdit keeps the QLineEdit default length and the
        // combo has no maxCount (console.cpp:271-351): any length goes to the
        // engine, whose command buffer reports its own overflow.
        if(raw.contains('\0') || raw.contains('\r') || raw.contains('\n')){
            append("Enter one command line.\n",248,182,96);return;
        }
        matches->hide();remember(line,record);input->clear();
        if(QtConsoleWatchFile(line)){redraw=true;input->setFocus();return;}
        consoleService.submit(raw.constData());
        if(!line.compare("clear",Qt::CaseInsensitive))clearLog();
        redraw=true;input->setFocus();
    }
};
