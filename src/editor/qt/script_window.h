#pragma once
// CQScriptEditorWidget, CQPythonTextEdit and CQPythonConsoleTextEdit in
// src/tools/ifm/shell_qt. Keep the script workspace separate from the film.
#include <QtGui/QtGui>
#include <QtCore/QCryptographicHash>
#include <QtCore5Compat/QTextCodec>
#include <QtCore/QTemporaryFile>
#include <QtCore/QFileSystemWatcher>
#include "script_highlighter.h"
#include "script_completion.h"
#include "script_indent.h"
#include "script_search.h"

class CQPythonTextEdit : public QPlainTextEdit {
    Q_OBJECT
    Q_PROPERTY(QColor currentLineHighlightColor READ lineColor WRITE setLineColor)
    Q_PROPERTY(QColor lineNumberBackgroundColor READ gutterBackground WRITE setGutterBackground)
    Q_PROPERTY(QColor lineNumberColor READ gutterText WRITE setGutterText)
    Q_PROPERTY(QFont lineNumberFont READ gutterFont WRITE setGutterFont)
    QWidget *numbers;
    QColor background=QColor(60,60,60),foreground=QColor(100,100,100),highlight=Qt::black;
    QFont numberFont;
    QColor gutterBackground()const{return background;}
    QColor gutterText()const{return foreground;}
    QColor lineColor()const{return highlight;}
    QFont gutterFont()const{return numberFont;}
    void setGutterBackground(QColor c){background=c;numbers->update();}
    void setGutterText(QColor c){foreground=c;numbers->update();}
    void setLineColor(QColor c){highlight=c;markLine();}
    void setGutterFont(const QFont &f){numberFont=f;sizeNumbers();numbers->update();}
    bool eventFilter(QObject *object,QEvent *e)override{
        if(object!=numbers || e->type()!=QEvent::Paint)return QPlainTextEdit::eventFilter(object,e);
        QPainter p(numbers);p.fillRect(numbers->rect(),background);p.setPen(foreground);p.setFont(numberFont);
        for(auto block=firstVisibleBlock();block.isValid();block=block.next()){
            int y=int(blockBoundingGeometry(block).translated(contentOffset()).top());
            if(y>=numbers->height())break;
            // Retail LineNumberAreaPaintEvent 0xb8710: width-2, AlignRight.
            if(block.isVisible())p.drawText(0,y,numbers->width()-2,fontMetrics().height(),
                Qt::AlignRight,QString::number(block.blockNumber()+1));
        }
        return true;
    }
    void resizeEvent(QResizeEvent *e)override{QPlainTextEdit::resizeEvent(e);sizeNumbers();}
    void changeEvent(QEvent *e)override{
        QPlainTextEdit::changeEvent(e);
        if(e->type()==QEvent::FontChange)sizeNumbers();
        else if(e->type()==QEvent::ReadOnlyChange)markLine();
    }
    void keyPressEvent(QKeyEvent *e)override{
        if(e->key()==Qt::Key_Enter){
            if(!e->isAutoRepeat())emit submitRequested();
            e->accept();return;
        }
        if(!ScriptIndent::key(this,e))QPlainTextEdit::keyPressEvent(e);
    }
private slots:
    void sizeNumbers(){
        setTabStopDistance(4*fontMetrics().horizontalAdvance(QLatin1Char(' ')));
        int digitWidth=qMax(fontMetrics().horizontalAdvance(QLatin1Char('9')),
                            QFontMetrics(numberFont).horizontalAdvance(QLatin1Char('9')));
        int w=5+digitWidth*qMax(3,QString::number(blockCount()).size());
        setViewportMargins(w,0,0,0);
        QRect r=contentsRect();numbers->setGeometry(r.left(),r.top(),w,r.height());
    }
    void markLine(){
        // Retail highlightCurrentLine 0xb8d60 skips read-only editors.
        if(isReadOnly()){setExtraSelections({});return;}
        QTextEdit::ExtraSelection line;
        line.cursor=textCursor();line.cursor.clearSelection();
        line.format.setBackground(highlight);line.format.setProperty(QTextFormat::FullWidthSelection,true);
        setExtraSelections(QList<QTextEdit::ExtraSelection>()<<line);
    }
signals:
    void submitRequested();
public:
    ScriptCompletion *completion=nullptr;
    QString fileName,label;
    QByteArray diskHash,codecName;
    bool crlf=true,bom=false;
    bool keepDraft=false,diskChanged=false,diskMissing=false;
    CQPythonTextEdit():numbers(new QWidget(this)){
        setObjectName("QPythonTextEdit");numbers->setObjectName("QPythonLineNumberArea");
        numbers->installEventFilter(this);
        setLineWrapMode(QPlainTextEdit::NoWrap);setFont(QFont("Courier",9));numberFont=font();
        connect(this,SIGNAL(blockCountChanged(int)),this,SLOT(sizeNumbers()));
        connect(this,SIGNAL(updateRequest(QRect,int)),numbers,SLOT(update()));
        connect(this,SIGNAL(cursorPositionChanged()),this,SLOT(markLine()));
        new ScriptHighlighter(document());completion=new ScriptCompletion(this);
        sizeNumbers();markLine();
    }
};

class CQPythonConsoleTextEdit : public QPlainTextEdit {
    Q_OBJECT
public:
    struct Source : QTextBlockUserData {QPointer<CQPythonTextEdit> edit;};
    QPointer<CQPythonTextEdit> executing;
    std::function<bool(QString,int,CQPythonTextEdit*)> jump;
    void mouseDoubleClickEvent(QMouseEvent *e)override{
        auto block=cursorForPosition(e->pos()).block();
        static const QRegularExpression frame("^\\s*File \"(.+)\", line (\\d+)");
        auto match=frame.match(block.text());
        auto source=static_cast<Source*>(block.userData());
        if(match.hasMatch() && jump && jump(match.captured(1),match.captured(2).toInt(),source?source->edit.data():nullptr)){
            e->accept();return;
        }
        QPlainTextEdit::mouseDoubleClickEvent(e);
    }
    // Retail changeEvent 0xb83c0 (shared with CQConsoleTextEdit).
    void changeEvent(QEvent *e)override{
        QPlainTextEdit::changeEvent(e);
        if(e->type()==QEvent::FontChange)setTabStopDistance(4*fontMetrics().horizontalAdvance(QLatin1Char(' ')));
    }
    CQPythonConsoleTextEdit(){
        setToolTip(tr("Double-click a Python traceback line to jump to its open script."));
        setObjectName("QPythonConsoleTextEdit");setReadOnly(true);
        auto copyAction=new QAction(this);copyAction->setShortcut(QKeySequence::Copy);
        copyAction->setShortcutContext(Qt::WidgetShortcut);
        connect(copyAction,&QAction::triggered,this,&QPlainTextEdit::copy);addAction(copyAction);
        setFont(QFont("Courier",9));setWordWrapMode(QTextOption::WordWrap);
        setTabStopDistance(4*fontMetrics().horizontalAdvance(QLatin1Char(' ')));
        setBackgroundVisible(true);document()->setMaximumBlockCount(10000);
        QPalette colors=palette();colors.setColor(QPalette::Base,QColor(44,44,44));
        colors.setColor(QPalette::Window,colors.color(QPalette::Base));setPalette(colors);
    }
    void print(const QString &text,QColor color){
        // Retail ColorPrint (python_console_r20.cpp:69-78) always moves the
        // cursor to End and calls setTextCursor, so the pane jumps to new output.
        QScrollBar *bar=verticalScrollBar();
        QTextCursor c(document());c.movePosition(QTextCursor::End);
        // A cursor, not a block: the insert can trim the block it starts in.
        QTextCursor start(c);start.setKeepPositionOnInsert(true);
        QTextCharFormat format;format.setForeground(color);c.insertText(text,format);
        if(executing){
            for(auto b=start.block();b.isValid();b=b.next()){
                auto source=new Source;source->edit=executing;b.setUserData(source);
                if(b==c.block())break;
            }
        }
        setTextCursor(c);bar->setValue(bar->maximum());
    }
};

class ScriptWindow : public QWidget {
    Q_OBJECT
    CQPythonConsoleTextEdit *console;
    QTabWidget *tabs;
    QSplitter *split;
    QMenu *tools;
    QAction *echo,*reloadAction=nullptr;
    QFileSystemWatcher diskWatch;
    QTimer diskCheck;
    QWidget *notice=new QWidget;
    QLabel *noticeText=new QLabel;
    QPushButton *compareDisk=new QPushButton(tr("Open Disk Copy"));
    void showDiskStatus(){
        auto edit=current();
        bool available=edit && !edit->fileName.isEmpty() && !edit->diskMissing;
        if(reloadAction)reloadAction->setEnabled(available);
        notice->setVisible(edit && edit->diskChanged);
        if(!edit || !edit->diskChanged)return;
        compareDisk->setVisible(available);
        noticeText->setText(edit->diskMissing?tr("File unavailable. This tab keeps its text."):
            tr("File changed on disk. Submit runs this tab."));
        noticeText->setToolTip(QDir::toNativeSeparators(edit->fileName));
    }
    void checkFiles(){
        QStringList files,dirs;
        for(int i=0;i<tabs->count();++i){
            auto edit=page(i);
            const auto path=edit->fileName;
            edit->diskChanged=edit->diskMissing=false;
            if(!path.isEmpty()){
                QFile disk(path);
                if(!disk.open(QIODevice::ReadOnly))edit->diskMissing=true;
                else{
                    QCryptographicHash digest(QCryptographicHash::Sha1);
                    if(!digest.addData(&disk))edit->diskMissing=true;
                    else edit->diskChanged=digest.result()!=edit->diskHash;
                }
                if(edit->diskMissing){
                    edit->diskChanged=true;
                    dirs.append(QFileInfo(path).absolutePath());
                }else files.append(path);
            }
            title(edit);
        }
        auto reconcile=[this](QStringList old,QStringList wanted){
            wanted.removeDuplicates();
            for(const auto &path:old)if(!wanted.removeAll(path))diskWatch.removePath(path);
            if(!wanted.isEmpty())diskWatch.addPaths(wanted);
        };
        reconcile(diskWatch.files(),files);reconcile(diskWatch.directories(),dirs);
        showDiskStatus();
    }
    ScriptSearch *search=new ScriptSearch;
    QLabel *location=new QLabel;
    struct Submission {QString label,text;int line;};
    QList<Submission> submissions;
    void updateLocation(){
        if(!current()){location->clear();return;}
        auto c=current()->textCursor();
        location->setText(tr("Ln %1, Col %2").arg(c.blockNumber()+1).arg(c.positionInBlock()+1));
    }
    bool jumpToLine(CQPythonTextEdit *edit,int line){
        if(!edit || tabs->indexOf(edit)<0)return false;
        auto block=edit->document()->findBlockByNumber(line-1);
        if(!block.isValid())return false;
        tabs->setCurrentWidget(edit);edit->setTextCursor(QTextCursor(block));
        edit->centerCursor();edit->setFocus();return true;
    }
    QPlainTextEdit *searchTarget(){
        if(console->hasFocus())return console;
        return current();
    }
    QString directory;
    // GenerateFullPath("scripts\\sfm","GAME"): the first GAME path is the mod.
    static QString scriptsDirectory(){return QDir(activeModDirectory()).absoluteFilePath("scripts/sfm");}
    int runCount=0;
    bool running=false,rememberEnabled=true;
    // Set after restore(); tab switches store the workspace like retail
    // OnCurrentTabChanged (0xba900) once the stored tabs are open.
    bool ready=false;
    CQPythonTextEdit *page(int index)const{return static_cast<CQPythonTextEdit*>(tabs->widget(index));}
    CQPythonTextEdit *current()const{return page(tabs->currentIndex());}
    void title(CQPythonTextEdit *edit){
        int i=tabs->indexOf(edit);if(i<0)return;
        QString label=edit->label;
        if(edit->document()->isModified())label+=" *";
        if(edit->diskChanged)label+=" !";
        tabs->setTabText(i,label.replace("&","&&"));
        tabs->setTabToolTip(i,QDir::toNativeSeparators(edit->fileName));
    }
    CQPythonTextEdit *createPage(){
        auto edit=new CQPythonTextEdit;
        edit->label=tabs->count()?tr("Script %1").arg(tabs->count()+1):tr("Script");
        tabs->addTab(edit,edit->label);
        connect(edit,SIGNAL(modificationChanged(bool)),this,SLOT(modified()));
        connect(edit,SIGNAL(submitRequested()),this,SLOT(submit()));
        connect(edit,&QPlainTextEdit::cursorPositionChanged,this,[this,edit]{if(edit==current())updateLocation();});
        tabs->setCurrentWidget(edit);return edit;
    }
    int indexFor(const QString &path)const{
        for(int i=0;i<tabs->count();++i)
            if(!page(i)->fileName.isEmpty() && QFileInfo(page(i)->fileName)==QFileInfo(path))return i;
        return -1;
    }
    void removePage(CQPythonTextEdit *edit){
        tabs->removeTab(tabs->indexOf(edit));edit->deleteLater();diskCheck.start();
    }
    static QByteArray hash(const QByteArray &data){return QCryptographicHash::hash(data,QCryptographicHash::Sha1);}
    // Respect Python source encoding declarations in the first two lines.
    static QByteArray encoding(const QString &text,QByteArray fallback){
        QRegExp cookie("^\\s*#.*coding[:=]\\s*([-\\w.]+)");
        for(int i=0;i<2;++i)
            if(cookie.indexIn(text.section('\n',i,i))>=0)return cookie.cap(1).toLatin1();
        return fallback;
    }
public:
    bool readFile(const QString &path,CQPythonTextEdit *edit,bool rename=true){
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly)){appendError(tr("Cannot open %1. %2\n").arg(path,file.errorString()));return false;}
        QByteArray data=file.readAll();
        if(file.error()!=QFile::NoError || data.contains('\0')){
            appendError(tr("Could not read Python text from %1.\n").arg(path));return false;
        }
        bool bom=data.startsWith("\xef\xbb\xbf");
        QByteArray raw=bom?data.mid(3):data;
        auto codec=QTextCodec::codecForName(encoding(QString::fromLatin1(raw),"UTF-8"));
        QTextCodec::ConverterState state(QTextCodec::IgnoreHeader);
        QString source=codec?codec->toUnicode(raw.constData(),raw.size(),&state):QString();
        if(!codec || state.invalidChars || state.remainingChars){
            appendError(tr("Cannot decode %1. Check its Python source encoding.\n").arg(path));return false;
        }
        edit->keepDraft=false;edit->fileName=path;
        if(rename)edit->label=QFileInfo(path).fileName();
        edit->bom=bom;edit->codecName=codec->name();edit->crlf=data.contains("\r\n");
        edit->diskHash=hash(data);edit->setPlainText(source);edit->document()->setModified(false);
        edit->diskChanged=edit->diskMissing=false;title(edit);showDiskStatus();diskCheck.start();return true;
    }
private:
    bool saveFile(CQPythonTextEdit *edit,bool as){
        QString path=edit->fileName;
        if(as || path.isEmpty()){
            // Retail OnSave 0xba370: CQTabbedFileDialog::GetFileName_69ae80 with
            // the "LoadSaveScript" state key. A named tab opens at its file;
            // an unnamed one at GAME scripts\sfm unless saved state restores.
            const bool named=!path.isEmpty();
            QSettings prefs(HdrExport::settingsPath(),QSettings::IniFormat);
            path=editorFilePicker(this,prefs,tr("Save Script File..."),named?path:scriptsDirectory()+"/",true,
                                  "LoadSaveScript",tr("Python (*.py);;All Files (*.*)"),QString(),false,named);
            if(path.isEmpty())return false;
            // Retail passes no default suffix. x64 keeps the previous .py for
            // a bare name and confirms replacing that file.
            if(QFileInfo(path).suffix().isEmpty() && !QFileInfo(path).isDir()){
                path+=".py";
                if(QFileInfo::exists(path) &&
                   QMessageBox::question(this,tr("Save Script File..."),tr("Replace %1?").arg(QDir::toNativeSeparators(path)),
                       QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return false;
            }
        }
        int other=indexFor(path);
        if(other>=0 && page(other)!=edit){
            QMessageBox::warning(this,tr("Save Script"),tr("The file is already open in another tab."));return false;
        }
        if(other>=0 && QFile::exists(path)){
            QFile old(path);
            if((!old.open(QIODevice::ReadOnly) || hash(old.readAll())!=edit->diskHash) &&
                QMessageBox::question(this,tr("Save Script"),tr("%1 changed on disk. Overwrite it?").arg(path),
                    QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return false;
        }
        QString text=edit->toPlainText();
        auto codec=QTextCodec::codecForName(encoding(text,edit->codecName.isEmpty()?QByteArray("UTF-8"):edit->codecName));
        if(!codec || !codec->canEncode(text)){
            QMessageBox::warning(this,tr("Save Script"),tr("This script cannot be saved with its specified encoding."));return false;
        }
        if(edit->crlf)text.replace("\n","\r\n");
        QTextCodec::ConverterState state(QTextCodec::IgnoreHeader);
        QByteArray data=codec->fromUnicode(text.constData(),text.size(),&state);
        if(edit->bom && codec->mibEnum()==106)data.prepend("\xef\xbb\xbf");
        QString temp;
        {
            QTemporaryFile file(path+".XXXXXX");
            if(!file.open() || file.write(data)!=data.size() || !file.flush()){
                // script_editor_r11.cpp OnSave: "Application" / "Cannot write file %1:\n%2."
                QMessageBox::warning(this,tr("Application"),tr("Cannot write file %1:\n%2.").arg(path,file.errorString()));return false;
            }
            temp=file.fileName();file.setAutoRemove(false);
        }
        if(!MoveFileExW((LPCWSTR)temp.utf16(),(LPCWSTR)path.utf16(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
            const auto reason=qt_error_string(int(GetLastError()));
            QFile::remove(temp);QMessageBox::warning(this,tr("Application"),tr("Cannot write file %1:\n%2.").arg(path,reason));return false;
        }
        directory=QFileInfo(path).absolutePath();
        if(edit->fileName!=path)edit->label=QFileInfo(path).fileName();
        edit->keepDraft=false;edit->fileName=path;edit->diskHash=hash(data);edit->codecName=codec->name();
        edit->diskChanged=edit->diskMissing=false;edit->document()->setModified(false);title(edit);showDiskStatus();diskCheck.start();return true;
    }
    bool canRemove(CQPythonTextEdit *edit,bool closingWorkspace=false){
        if(!edit->document()->isModified())return true;
        tabs->setCurrentWidget(edit);
        if(closingWorkspace && edit->keepDraft)return true;
        QMessageBox prompt(QMessageBox::Question,tr("Script Editor"),tr("Save changes to %1?").arg(edit->label),
                           QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel,this);
        QPushButton *keep=nullptr;
        if(closingWorkspace)
            keep=prompt.addButton(tr("Keep in Workspace"),QMessageBox::ActionRole);
        prompt.setDefaultButton(QMessageBox::Save);
        auto answer=prompt.exec();
        if(keep && prompt.clickedButton()==keep){edit->keepDraft=true;return true;}
        return answer==QMessageBox::Discard || (answer==QMessageBox::Save && saveFile(edit,false));
    }
    bool remember(){
        if(rememberEnabled){
            QSettings prefs("../qt-scripts.ini",QSettings::IniFormat);
            prefs.setValue("split",split->saveState());
            prefs.setValue("directory",directory);prefs.setValue("echo",echo->isChecked());
        }
        QSettings settings("../qt-script-workspace.ini",QSettings::IniFormat);
        settings.setValue("selectedTab",tabs->currentIndex());
        settings.remove("scripts");
        settings.beginWriteArray("scripts",tabs->count());
        for(int i=0;i<tabs->count();++i){
            auto edit=page(i);
            settings.setArrayIndex(i);settings.setValue("filename",edit->fileName);
            settings.setValue("name",edit->label);
            if(!edit->document()->isModified() || edit->keepDraft){
                settings.setValue("cursor",edit->textCursor().position());
                settings.setValue("anchor",edit->textCursor().anchor());
                settings.setValue("viewHash",edit->diskHash);
            }
            // Keep the original disk fingerprint so a restored draft cannot
            // silently overwrite a file edited outside SFM.
            if(edit->keepDraft && edit->document()->isModified()){
                settings.setValue("script",edit->toPlainText());
                settings.setValue("diskHash",edit->diskHash);
                settings.setValue("codec",edit->codecName);
                settings.setValue("crlf",edit->crlf);
                settings.setValue("bom",edit->bom);
            }
        }
        settings.endArray();
        settings.sync();
        return settings.status()==QSettings::NoError;
    }
    void restore(){
        QSettings prefs("../qt-scripts.ini",QSettings::IniFormat);
        split->restoreState(prefs.value("split").toByteArray());
        directory=prefs.value("directory",QDir("usermod/scripts/sfm").absolutePath()).toString();
        // Retail CQScriptController reads IsEchoScript with a default of true.
        echo->setChecked(prefs.value("echo",true).toBool());
        QSettings workspace("../qt-script-workspace.ini",QSettings::IniFormat);
        auto &settings=workspace.contains("scripts/size")?workspace:prefs;
        int selected=settings.value("selectedTab",0).toInt();
        int n=settings.beginReadArray("scripts");
        for(int i=0;i<n;++i){
            settings.setArrayIndex(i);
            QString file=settings.value("filename").toString();
            auto edit=createPage();
            if(settings.contains("script")){
                edit->fileName=file;edit->keepDraft=true;
                edit->diskHash=settings.value("diskHash").toByteArray();
                edit->codecName=settings.value("codec").toByteArray();
                edit->crlf=settings.value("crlf",true).toBool();
                edit->bom=settings.value("bom",false).toBool();
                edit->setPlainText(settings.value("script").toString());
                edit->document()->setModified(true);
            }else if(!file.isEmpty() && !readFile(file,edit)){removePage(edit);continue;}
            edit->label=settings.value("name",edit->label).toString();title(edit);
            if(settings.contains("cursor") && settings.value("viewHash").toByteArray()==edit->diskHash){
                int last=edit->document()->characterCount()-1;
                auto c=edit->textCursor();
                c.setPosition(qBound(0,settings.value("anchor").toInt(),last));
                c.setPosition(qBound(0,settings.value("cursor").toInt(),last),QTextCursor::KeepAnchor);
                edit->setTextCursor(c);
            }
        }
        settings.endArray();
        if(!tabs->count())createPage();
        tabs->setCurrentIndex(qBound(0,selected,tabs->count()-1));
    }
    void execute(bool all){
        if(running || !current())return;
        auto edit=current();auto cursor=edit->textCursor();
        bool selection=!all && cursor.hasSelection();
        QString source=selection?cursor.selection().toPlainText():edit->toPlainText();
        // Retail OnExecuteCommand (script_editor_r11.cpp:40-73) has no empty
        // check: an empty buffer still echoes, advances the run counter and runs.
        int line=selection?edit->document()->findBlock(cursor.selectionStart()).blockNumber()+1:1;
        const int run=nextRun();
        if(!source.trimmed().isEmpty() && source.size()<=1024*1024){
            submissions.prepend(Submission{edit->label,source,line});
            if(submissions.size()>40)submissions.removeLast();
        }
        console->executing=edit;
        if(echo->isChecked())console->print(tr("%1> Running Script...\n").arg(run)+source+"\n",QColor(181,196,80));
        // Retail RunScript (0x15bf60) also writes Msg("%d> Running script...\n")
        // to the engine console, sharing the counter with menu scripts.
        if(consoleFlush)consoleFlush();
        QtConsoleLine(QString("%1> Running script...\n").arg(run).toUtf8().constData(),212,212,212,true);
        running=true;
        runEditorScript(source,edit->fileName,line);
        console->executing=nullptr;running=false;
        edit->setFocus();
    }
    void closeEvent(QCloseEvent *event)override{
        if(confirmClose())event->accept();else event->ignore();
    }
private slots:
    void modified(){title(static_cast<CQPythonTextEdit*>(sender()));}
    void focusPage(int i){
        search->hide();updateLocation();showDiskStatus();
        setFocusProxy(i>=0?page(i):nullptr);
        if(i>=0 && isVisible())page(i)->setFocus();
        if(ready && !running)remember();
    }
    // Retail OnNewTab 0xb9e30 and OnRenameTab 0xba980 store the workspace at once.
    void addTab(){createPage();remember();}
    void closeTab(){
        if(running || !current() || !canRemove(current()))return;
        removePage(current());if(!tabs->count())createPage();
        remember();
    }
    void renameTab(){
        auto edit=current();if(!edit)return;
        bool accepted=false;
        QString label=QInputDialog::getText(this,tr("Get Name for Tab"),tr("Name:"),QLineEdit::Normal,edit->label,&accepted,
            Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint).trimmed();
        if(accepted && !label.isEmpty()){edit->label=label;title(edit);remember();}
    }
    void tabMenu(QPoint pos){
        auto bar=tabs->findChild<QTabBar*>();
        if(!bar)return;
        int i=bar->tabAt(bar->mapFrom(tabs,pos));
        if(i<0)return;
        tabs->setCurrentIndex(i);tools->exec(tabs->mapToGlobal(pos));
    }
    void reloadScript(){
        auto edit=current();
        if(running || !edit || edit->fileName.isEmpty())return;
        if(edit->document()->isModified() && QMessageBox::question(this,tr("Reload Script"),
            tr("Discard this tab's unsaved changes and reload %1?").arg(edit->label),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        auto c=edit->textCursor();
        int line=c.blockNumber(),column=c.positionInBlock();
        if(!readFile(edit->fileName,edit,false))return;
        auto block=edit->document()->findBlockByNumber(qMin(line,edit->blockCount()-1));
        QTextCursor restored(block);
        restored.setPosition(block.position()+qMin(column,block.length()-1));
        edit->setTextCursor(restored);edit->setFocus();remember();
    }
    void openDiskCopy(){
        auto edit=current();
        if(running || !edit || edit->fileName.isEmpty())return;
        auto copy=createPage();
        if(!readFile(edit->fileName,copy)){removePage(copy);tabs->setCurrentWidget(edit);return;}
        copy->fileName.clear();copy->diskHash.clear();
        copy->label=tr("%1 (disk copy)").arg(edit->label);
        copy->document()->setModified(true);title(copy);showDiskStatus();copy->setFocus();
    }
    void openScript(){
        auto edit=current();
        if(running || !edit)return;
        // Retail OnLoad 0xb9ee0: GetFileName_69ae80, "LoadSaveScript" key,
        // recent directory GenerateFullPath("scripts\\sfm","GAME").
        QSettings prefs(HdrExport::settingsPath(),QSettings::IniFormat);
        QString file=editorFilePicker(this,prefs,tr("Load Script File..."),scriptsDirectory(),false,
            "LoadSaveScript",tr("Python (*.py);;All Files (*.*)"),QString());
        if(file.isEmpty())return;
        file=QFileInfo(file).absoluteFilePath();
        int index=indexFor(file);
        if(index>=0 && page(index)!=edit){
            tabs->setCurrentIndex(index);
            return;
        }
        // Retail OnLoad 0xb9ee0 keeps the tab label and reports an unreadable
        // file in a modal "Application" / "Cannot read file %1:\n%2." box.
        if(!canRemove(edit))return;
        {
            QFile probe(file);
            if(!probe.open(QIODevice::ReadOnly)){
                QMessageBox::warning(this,tr("Application"),tr("Cannot read file %1:\n%2.").arg(file,probe.errorString()));return;
            }
        }
        if(!readFile(file,edit,false))return;
        directory=QFileInfo(file).absolutePath();
        edit->setFocus();
        remember();
    }
    void save(){if(current() && saveFile(current(),false))remember();}
    void saveAs(){if(current() && saveFile(current(),true))remember();}
    void submit(){execute(false);}
    void runAll(){execute(true);}
    void findText(){search->openFor(searchTarget(),false);}
    void findNext(){search->repeat(searchTarget(),false);}
    void findPrevious(){search->repeat(searchTarget(),true);}
    void replaceText(){search->openFor(current(),true);}
    void goToLine(){
        auto edit=current();if(!edit)return;
        bool ok=false;
        int n=QInputDialog::getInt(this,tr("Go to Line"),tr("Line number"),edit->textCursor().blockNumber()+1,
                                   1,edit->blockCount(),1,&ok);
        if(ok)jumpToLine(edit,n);
    }
    void toggleComment(){if(current()){current()->setFocus();ScriptIndent::toggleComment(current());}}
    void completeName(){if(current()){current()->setFocus();current()->completion->showSuggestions();}}
    void showHistory(){
        QDialog dialog(this);dialog.setWindowTitle(tr("Submission History"));dialog.resize(620,380);
        QVBoxLayout layout(&dialog);
        layout.addWidget(new QLabel(tr("Recent submissions in this editor session. Open a copy to edit it before running.")));
        QSplitter panes(Qt::Horizontal);layout.addWidget(&panes,1);
        QListWidget list;QPlainTextEdit preview;preview.setReadOnly(true);preview.setLineWrapMode(QPlainTextEdit::NoWrap);
        preview.setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));new ScriptHighlighter(preview.document());
        panes.addWidget(&list);panes.addWidget(&preview);panes.setSizes({190,410});
        int n=0;
        for(const auto &item:submissions){
            list.addItem(tr("%1 - %2 - line %3").arg(++n).arg(item.label).arg(item.line));
        }
        QDialogButtonBox buttons(QDialogButtonBox::Close);layout.addWidget(&buttons);
        auto open=buttons.addButton(tr("Open Copy"),QDialogButtonBox::AcceptRole);
        auto clear=buttons.addButton(tr("Clear History"),QDialogButtonBox::ActionRole);
        open->setEnabled(!submissions.isEmpty());clear->setEnabled(!submissions.isEmpty());
        connect(&list,&QListWidget::currentRowChanged,&dialog,[&](int i){
            if(i>=0 && i<submissions.size())preview.setPlainText(submissions[i].text);
        });
        connect(&list,&QListWidget::itemDoubleClicked,&dialog,[&]{dialog.accept();});
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        connect(clear,&QPushButton::clicked,&dialog,[&]{submissions.clear();dialog.reject();});
        if(submissions.isEmpty())preview.setPlainText(tr("No submissions yet."));
        else list.setCurrentRow(0);
        if(dialog.exec()!=QDialog::Accepted || list.currentRow()<0)return;
        auto item=submissions.at(list.currentRow());
        auto edit=createPage();edit->label=tr("%1 copy").arg(item.label);
        edit->setPlainText(item.text);edit->document()->setModified(true);title(edit);edit->setFocus();
    }
public:
    // Docked panels share the film window's Ctrl+S, Ctrl+O, F2, F3, F5 and
    // Ctrl+L. Retail binds none of the script commands, so by default only
    // x64 keys no global uses are claimed while a child of this page has focus.
    bool commandEvent(QObject *target,QEvent *event){
        if(event->type()!=QEvent::ShortcutOverride && event->type()!=QEvent::KeyPress)return false;
        auto focus=QApplication::focusWidget();
        if(!focus || target!=focus || !isAncestorOf(focus) || focus->window()!=window() ||
           QApplication::activeModalWidget() || QApplication::activePopupWidget())return false;
        auto key=static_cast<QKeyEvent*>(event);
        if(search->isVisible() && key->key()==Qt::Key_Escape && key->modifiers()==Qt::NoModifier){
            event->accept();if(event->type()==QEvent::KeyPress)search->dismiss();return true;
        }
        const QKeySequence stroke(key->keyCombination());
        for(auto action:actions()){
            if(!action->isEnabled() || action->shortcut().isEmpty() || action->shortcut()!=stroke)continue;
            event->accept();
            if(event->type()==QEvent::KeyPress && !key->isAutoRepeat())action->trigger();
            return true;
        }
        // Retail gives the Submit button Ctrl+Enter (keypad Enter), so it also
        // runs while focus is in the output pane or the find bar. A user
        // binding on the same stroke wins above.
        if(key->key()==Qt::Key_Enter && (key->modifiers()&~Qt::KeypadModifier)==Qt::ControlModifier){
            event->accept();
            if(event->type()==QEvent::KeyPress && !key->isAutoRepeat())submit();
            return true;
        }
        return false;
    }
    explicit ScriptWindow(QWidget *parent):QWidget(parent){
        setObjectName("QScriptEditorWidget");setWindowTitle(tr("Script Editor"));
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(2,2,2,2);layout->setSpacing(3);
        diskCheck.setSingleShot(true);diskCheck.setInterval(200);
        connect(&diskCheck,&QTimer::timeout,this,&ScriptWindow::checkFiles);
        connect(&diskWatch,&QFileSystemWatcher::fileChanged,this,[this]{diskCheck.start();});
        connect(&diskWatch,&QFileSystemWatcher::directoryChanged,this,[this]{diskCheck.start();});
        connect(qApp,&QGuiApplication::applicationStateChanged,this,[this](Qt::ApplicationState state){
            if(state==Qt::ApplicationActive && isVisible())diskCheck.start();
        });
        auto warning=new QHBoxLayout(notice);warning->setContentsMargins(4,1,4,1);
        noticeText->setWordWrap(true);noticeText->setStyleSheet("color:#ffcf80;");
        warning->addWidget(noticeText,1);
        auto reload=new QToolButton;reload->setToolButtonStyle(Qt::ToolButtonTextOnly);warning->addWidget(reload);warning->addWidget(compareDisk);
        connect(compareDisk,&QPushButton::clicked,this,&ScriptWindow::openDiskCopy);
        layout->addWidget(notice);notice->hide();
        split=new QSplitter(Qt::Vertical,this);layout->addWidget(split,1);
        console=new CQPythonConsoleTextEdit;split->addWidget(console);
        tabs=new QTabWidget;tabs->setUsesScrollButtons(true);tabs->setDocumentMode(true);
        tabs->setContextMenuPolicy(Qt::CustomContextMenu);split->addWidget(tabs);
        split->setSizes(QList<int>()<<180<<360);
        layout->addWidget(search);
        console->jump=[this](QString path,int line,CQPythonTextEdit *source){
            if(path=="<Script Editor>")return jumpToLine(source,line);
            int i=indexFor(path);return i>=0 && jumpToLine(page(i),line);
        };
        connect(tabs,SIGNAL(currentChanged(int)),this,SLOT(focusPage(int)));
        connect(tabs,SIGNAL(customContextMenuRequested(QPoint)),this,SLOT(tabMenu(QPoint)));
        auto row=new QHBoxLayout;row->setContentsMargins(6,2,6,4);row->setSpacing(6);layout->addLayout(row);
        auto gear=new QToolButton;gear->setPopupMode(QToolButton::InstantPopup);
        gear->setToolTip(tr("Tools"));gear->setIcon(QIcon("tools:images/sfm/icon_gear.png"));
        gear->setFixedSize(40,32);gear->setIconSize(QSize(32,32));row->addWidget(gear);
        tools=new QMenu(tr("File"),gear);gear->setMenu(tools);
        QSettings keys("../qt-layout.ini",QSettings::IniFormat);
        auto command=[&](const QString &label,const char *slot,const QKeySequence &shortcut){
            auto action=tools->addAction(label,this,slot,shortcut);
            action->setProperty("scriptDefault",QVariant::fromValue(shortcut));
            if(keys.contains("ScriptBindings/"+label))
                action->setShortcut(QKeySequence::fromString(keys.value("ScriptBindings/"+label).toString(),QKeySequence::PortableText));
            action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
            addAction(action);return action;
        };
        // Retail script_editor_ctor_r19 gives New no key (UnknownKey); Ctrl+N
        // inside the editor must reach File > New Session (NewDocument).
        auto create=command(tr("New"),SLOT(addTab()),QKeySequence());
        create->setIcon(QIcon("tools:images/sfm/icon_cp_plus.png"));
        // Retail command id of the plus button's action (ctor 0xbade0).
        create->setObjectName("AddNewTabInScriptEditor");
        tools->addSeparator();
        // Retail script_editor_ctor_r19 creates Open..., Save, Save As...,
        // Rename and Close with QString(""): Ctrl+O/Ctrl+S, F2 and the rest
        // reach the session commands. Saved ScriptBindings still apply.
        command(tr("Open..."),SLOT(openScript()),QKeySequence());
        command(tr("Save"),SLOT(save()),QKeySequence());
        command(tr("Save As..."),SLOT(saveAs()),QKeySequence());
        tools->addSeparator();
        // Retail script_editor_ctor_r19: Rename and Echo Script share a group,
        // then Close. x64 commands follow the retail items.
        command(tr("Rename"),SLOT(renameTab()),QKeySequence());
        echo=tools->addAction(tr("Echo Script"));echo->setCheckable(true);
        tools->addSeparator();
        {
            auto close=command(tr("Close"),SLOT(closeTab()),QKeySequence());
            close->setToolTip(tr("Close Tab"));
            // Bindings saved before the retail label was restored used "Close Tab".
            if(!keys.contains("ScriptBindings/"+close->text()) && keys.contains("ScriptBindings/Close Tab")){
                // Migrate once so a later revert to default sticks.
                auto legacy=keys.value("ScriptBindings/Close Tab");
                close->setShortcut(QKeySequence::fromString(legacy.toString(),QKeySequence::PortableText));
                keys.setValue("ScriptBindings/"+close->text(),legacy);keys.remove("ScriptBindings/Close Tab");keys.sync();
            }
        }
        tools->addSeparator();
        // x64: kept out of the retail Open/Save group.
        reloadAction=command(tr("Reload from Disk"),SLOT(reloadScript()),QKeySequence());
        reload->setDefaultAction(reloadAction);
        command(tr("Find..."),SLOT(findText()),QKeySequence::Find);
        // F3 is the retail Motion Editor key (ShowMotionEditor); Enter in the
        // find field still steps forward.
        command(tr("Find Next"),SLOT(findNext()),QKeySequence());
        command(tr("Find Previous"),SLOT(findPrevious()),QKeySequence::FindPrevious);
        command(tr("Replace..."),SLOT(replaceText()),QKeySequence(Qt::CTRL|Qt::Key_H));
        command(tr("Go to Line..."),SLOT(goToLine()),QKeySequence(Qt::CTRL|Qt::Key_G));
        command(tr("Toggle Comment"),SLOT(toggleComment()),QKeySequence(Qt::CTRL|Qt::Key_Slash));
        command(tr("Complete Name"),SLOT(completeName()),QKeySequence(Qt::CTRL|Qt::Key_Space));
        command(tr("Submission History..."),SLOT(showHistory()),QKeySequence(Qt::CTRL|Qt::SHIFT|Qt::Key_H));
        tools->addSeparator();
        command(tr("Submit selection or script"),SLOT(submit()),QKeySequence(Qt::CTRL+Qt::Key_Return));
        // x64 commands: F5 is Toggle Primary Camera and Ctrl+L is Load Map.
        command(tr("Run entire script"),SLOT(runAll()),QKeySequence());
        command(tr("Clear console"),SLOT(clearOutput()),QKeySequence());
        auto plus=new QToolButton;plus->setDefaultAction(create);plus->setFixedSize(32,32);plus->setIconSize(QSize(32,32));
        row->addWidget(plus);location->setMinimumWidth(0);location->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);row->addWidget(location,1);
        auto run=new QPushButton(tr("Submit"));run->setFixedSize(80,26);
        run->setToolTip(tr("Run the selection or the whole script (Ctrl+Enter)"));
        auto clear=new QPushButton(tr("Clear"));clear->setFixedSize(80,26);
        row->addWidget(run);row->addWidget(clear);
        connect(run,SIGNAL(clicked()),this,SLOT(submit()));
        connect(clear,SIGNAL(clicked()),this,SLOT(clearOutput()));
        restore();focusPage(tabs->currentIndex());diskCheck.start();
        ready=true;
    }
    // Child teardown can still emit currentChanged; never store then.
    ~ScriptWindow() override{ready=false;}
    // Retail shares one run counter (0xe85ac4) between the editor and menu scripts.
    int nextRun(){return ++runCount;}
    bool loadFile(const QString &path){
        QString file=QFileInfo(path).absoluteFilePath();
        int index=indexFor(file);
        if(index>=0){tabs->setCurrentIndex(index);current()->setFocus();return true;}
        auto edit=current();
        bool added=!edit || !edit->fileName.isEmpty() || edit->document()->isModified() || !edit->document()->isEmpty();
        if(added)edit=createPage();
        if(!readFile(file,edit)){if(added)removePage(edit);return false;}
        directory=QFileInfo(file).absolutePath();edit->setFocus();return true;
    }
    bool confirmClose(){
        if(running)return false;
        QList<CQPythonTextEdit*> discard;
        int previous=tabs->currentIndex();
        for(int i=0;i<tabs->count();++i){
            auto edit=page(i);
            if(!canRemove(edit,true))return false;
            if(edit->document()->isModified() && !edit->keepDraft)discard<<edit;
        }
        tabs->setCurrentIndex(previous);
        for(auto edit:discard)removePage(edit);
        if(!tabs->count())createPage();
        if(!remember()){
            for(int i=0;i<tabs->count();++i)if(page(i)->keepDraft){
                page(i)->keepDraft=false;
                tabs->setCurrentIndex(i);
                QMessageBox::warning(this,tr("Script Editor"),tr("Cannot store script drafts. Save them to files before closing."));
                return false;
            }
        }
        return true;
    }
    void resetPreferences(){rememberEnabled=false;}
    void appendOutput(const QString &text){console->print(text,QColor(216,222,211));}
    void appendError(const QString &text){console->print(text,QColor(196,181,80));}
    void setEcho(bool on){echo->setChecked(on);}
    bool echoEnabled()const{return echo->isChecked();}
public slots:
    void clearOutput(){console->clear();}
};

