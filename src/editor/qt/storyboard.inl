// Shot identity follows the film clip GUID, independent of timeline order.
// Artwork lives next to the session, never inside the engine's DMX graph.
namespace Boards {
static QString directory(){return s.file+".boards";}
static QString imagePath(const QString &id){return directory()+"/"+id+".png";}
static QList<int> shots(){
    QList<int> result;
    for(int i=0;i<s.clips.size();++i)if(!s.clips[i].lane)result<<i;
    std::stable_sort(result.begin(),result.end(),[](int l,int r){return s.clips[l].state.start<s.clips[r].state.start;});
    return result;
}
// Unattended runs (SFM_QT_MOVIE, SFM_QT_SILENT, HDR workers) open no modal pickers.
static bool unattended(){
    return !qgetenv("SFM_QT_MOVIE").isEmpty() || !qgetenv("SFM_QT_SILENT").isEmpty() || HdrExport::worker();
}
static QImage fitImage(const QImage &image,QSize size){
    return image.scaled(size,Qt::KeepAspectRatio,Qt::SmoothTransformation);
}
static bool saveImage(QWidget *owner,const QString &id,QImage image){
    if(image.isNull() || !QDir().mkpath(directory()) || !image.save(imagePath(id),"PNG")){
        QMessageBox::warning(owner,QObject::tr("Storyboard"),QObject::tr("Could not write artwork to %1").arg(imagePath(id)));
        return false;
    }
    return true;
}
static QString imageFile(QWidget *owner){
    return QFileDialog::getOpenFileName(owner,QObject::tr("Import artwork"),QString(),QObject::tr("Images (*.png *.jpg *.jpeg *.bmp)"));
}

class Cards:public QListWidget {
public:
    Editor *editor;
    explicit Cards(Editor *e):editor(e){
        setSelectionMode(ExtendedSelection);
        setViewMode(IconMode);setMovement(Snap);setResizeMode(Adjust);
        setIconSize(QSize(222,125));setGridSize(QSize(246,204));setSpacing(6);
        setDragDropMode(InternalMove);setDragEnabled(true);setAcceptDrops(true);
        setDefaultDropAction(Qt::MoveAction);setDropIndicatorShown(false);
    }
    QString shotId()const{return currentItem()?currentItem()->data(Qt::UserRole+1).toString():QString();}
    int clip()const{return currentItem()?editor->timeline->clipIndexOf(shotId()):-1;}
    QString anchor;
    QStringList selection()const{
        QStringList result;
        for(int i=0;i<count();++i)if(item(i)->isSelected())result<<item(i)->data(Qt::UserRole+1).toString();
        return result;
    }
    void restore(const QString &focus,const QStringList &ids,const QString &base){
        QSet<QString> chosen(ids.cbegin(),ids.cend());
        QListWidgetItem *first=nullptr,*active=nullptr;
        anchor.clear();
        for(int i=0;i<count();++i){
            auto card=item(i);auto id=card->data(Qt::UserRole+1).toString();
            card->setSelected(chosen.contains(id));
            if(card->isSelected() && !first)first=card;
            if(id==focus)active=card;
            if(id==base)anchor=id;
        }
        if(active || first)setCurrentItem(active?active:first,QItemSelectionModel::NoUpdate);
        else if(count())setCurrentRow(0);
        if(anchor.isEmpty())anchor=shotId();
    }
    int adjacent(int direction)const{
        for(int i=direction<0?0:count()-1;i>=0 && i<count();i-=direction)
            if(item(i)->isSelected())return i+direction;
        return -1;
    }
    void moveToCut(int row,bool after){
        if(row<0 || row>=count() || !isEnabled() || editor->movie || editor->openRequested ||
           editor->take || editor->inGame || scriptRunning)return;
        const auto ids=selection();
        if(ids.isEmpty())return;
        const int target=editor->timeline->clipIndexOf(item(row)->data(Qt::UserRole+1).toString());
        if(target<0)return;
        const auto &dest=s.clips[target];
        // Remove original placements before inserting the ordered selection,
        // as in ClipBin::place. Keep unoccupied time and synchronized media.
        const qint64 boundary=after?dest.state.end():dest.state.start;
        qint64 span=0,at=boundary,removed=0,previous=LLONG_MIN;
        const QSet<QString> chosen(ids.cbegin(),ids.cend());
        const auto order=shots();
        QList<int> moving;
        for(int i:order){
            const auto &c=s.clips[i];
            if(c.trackId!=dest.trackId)continue;
            if(c.state.start<previous || c.state.duration<=0)return;
            previous=c.state.end();
            if(!chosen.contains(c.id))continue;
            moving<<i;span+=c.state.duration;
            if(previous<=boundary)at-=c.state.duration;
        }
        if(moving.size()!=ids.size())return;
        ClipChanges changes;
        auto place=[&](int i,qint64 start){
            auto state=s.clips[i].state;
            if(start<=-INT_MAX || start+state.duration>=INT_MAX)return false;
            if(start!=state.start){state.start=int(start);changes[i]=state;}
            return true;
        };
        for(int i:order){
            const auto &c=s.clips[i];
            if(c.trackId!=dest.trackId)continue;
            if(chosen.contains(c.id))removed+=c.state.duration;
            else if(!place(i,c.state.start-removed+(c.state.start>=boundary?span:0)))return;
        }
        for(int i:moving){
            if(!place(i,at))return;
            at+=s.clips[i].state.duration;
        }
        editor->timeline->changeClips(changes,ids.size()==1?tr("Reorder shot"):tr("Reorder shots"),
                                     chosen.contains(shotId())?clip():moving.first());
    }
protected:
    QWidget *caret=nullptr;
    void mousePressEvent(QMouseEvent *event) override{
        auto card=itemAt(event->pos());
        if(card){
            editor->pause();
            if(event->button()==Qt::RightButton){
                setCurrentItem(card,card->isSelected()?QItemSelectionModel::NoUpdate:QItemSelectionModel::ClearAndSelect);
                event->accept();return;
            }
            if(event->button()==Qt::LeftButton){
                if(event->modifiers()==Qt::ShiftModifier && !anchor.isEmpty()){
                    // IconMode's rubber band selects a rectangle, not a range
                    // in film order across rows.
                    for(int i=0;i<count();++i)if(item(i)->data(Qt::UserRole+1).toString()==anchor){
                        const int end=row(card);
                        setCurrentItem(card,QItemSelectionModel::NoUpdate);
                        selectionModel()->select(QItemSelection(model()->index(qMin(i,end),0),model()->index(qMax(i,end),0)),
                                                 QItemSelectionModel::ClearAndSelect);
                        event->accept();return;
                    }
                }
                anchor=card->data(Qt::UserRole+1).toString();
            }
        }
        QListWidget::mousePressEvent(event);
    }
    void startDrag(Qt::DropActions)override{
        const auto selected=selection();
        if(selected.isEmpty())return;
        QDrag drag(this);auto mime=new QMimeData;
        mime->setData("application/x-sfm-storyboard",selected.join('\n').toUtf8());
        QByteArray refs;
        for(const auto &id:selected)refs+=QByteArray::fromHex(id.toLatin1());
        mime->setData("application/x-sfm-clip-bin-links",refs);
        if(selected.size()==1)
            mime->setData("application/x-sfm-element-ref",QByteArray::fromHex(selected.first().toLatin1()));
        drag.setMimeData(mime);
        // Keep the selection visible under the pointer and call out when a
        // reorder will gather separated cards into one contiguous block.
        int first=-1,last=-1;
        QList<QListWidgetItem*> selectedCards;
        for(int i=0;i<count();++i)if(item(i)->isSelected()){
            if(first<0)first=i;
            last=i;
            selectedCards<<item(i);
        }
        const bool gathers=last-first+1>selected.size();
        QPixmap preview(190,140);preview.fill(Qt::transparent);
        QPainter painter(&preview);
        const int layers=qMin(3,int(selected.size()));
        for(int i=layers-1;i>=0;--i){
            QRect rect(4+i*7,4+i*7,150,85);
            painter.fillRect(rect,QColor(35,38,42));
            painter.drawPixmap(rect,selectedCards[i]->icon().pixmap(rect.size()));
            painter.setPen(Qt::white);painter.drawRect(rect.adjusted(0,0,-1,-1));
        }
        painter.fillRect(QRect(0,110,190,30),QColor(35,38,42,220));
        painter.setPen(Qt::white);
        painter.drawText(QRect(4,112,182,25),Qt::AlignLeft|Qt::AlignVCenter,
                         gathers?tr("Move gathers %1 shots").arg(selected.size()):tr("%1 selected").arg(selected.size()));
        painter.end();
        drag.setPixmap(preview);drag.setHotSpot(QPoint(12,12));
        // Never let the list model delete rows after a successful move.
        drag.exec(Qt::MoveAction|Qt::CopyAction|Qt::LinkAction,Qt::MoveAction);
        if(caret)caret->hide();
    }
    void dragEnterEvent(QDragEnterEvent *event)override{
        if(event->source()==this){event->setDropAction(Qt::MoveAction);event->accept();}
        else event->ignore();
    }
    void dragMoveEvent(QDragMoveEvent *event)override{
        if(caret)caret->hide();
        auto target=itemAt(event->position().toPoint());
        if(event->source()!=this || !target){event->ignore();return;}
        auto rect=visualItemRect(target);
        if(!caret){
            caret=new QWidget(viewport());caret->setAttribute(Qt::WA_TransparentForMouseEvents);
            caret->setStyleSheet("background:#ffc14f");
        }
        caret->setGeometry(event->position().x()<rect.center().x()?rect.left():rect.right()-2,rect.top(),3,rect.height());
        caret->show();caret->raise();
        event->setDropAction(Qt::MoveAction);event->accept();
    }
    void dragLeaveEvent(QDragLeaveEvent *event)override{
        if(caret)caret->hide();
        QListWidget::dragLeaveEvent(event);
    }
    void dropEvent(QDropEvent *event) override{
        if(caret)caret->hide();
        auto target=itemAt(event->position().toPoint());
        if(event->source()!=this || !target || event->mimeData()->data("application/x-sfm-storyboard")!=selection().join('\n').toUtf8()){
            event->ignore();return;
        }
        event->setDropAction(Qt::MoveAction);event->accept();
        moveToCut(row(target),event->position().x()>=visualItemRect(target).center().x());
    }
};

class Storyboard:public QDialog {
    Q_OBJECT
    Editor *editor;
    Cards *cards;
    int revision=-1,labels=-1;
    QString path;
    QPushButton *capture,*fill,*earlier,*later;
    QLabel *selectionSummary;
    void refreshSelection(){
        qint64 frames=0;
        const auto ids=cards->selection();
        for(const auto &id:ids){
            const int i=editor->timeline->clipIndexOf(id);
            if(i>=0)frames+=qMax(0,s.clips[i].end-s.clips[i].begin);
        }
        selectionSummary->setText(tr("%1 selected, %2 frames").arg(ids.size()).arg(frames));
    }
    void refreshMoves(){
        int i=cards->clip();
        bool enabled=i>=0 && requested<0 && !editor->openRequested && !editor->movie;
        earlier->setEnabled(enabled && cards->adjacent(-1)>=0);
        later->setEnabled(enabled && cards->adjacent(1)>=0 && cards->adjacent(1)<cards->count());
    }
    void moveShot(int direction){
        if(!ready())return;
        cards->moveToCut(cards->adjacent(direction),direction>0);
        if(!editor->openRequested){refresh();cards->scrollToItem(cards->currentItem());}
    }
    QList<int> pending;
    int resume=0,requested=-1,cutRevision=0;
    bool rendering=false;
    QElapsedTimer waiting;
    void stopFill(bool restore){
        if(requested<0)return;
        pending.clear();requested=-1;rendering=false;cards->setEnabled(true);
        fill->setText(tr("Fill missing frames"));
        if(restore && !editor->openRequested && !editor->movie)editor->seek(resume);
        refresh();
    }
    void requestStill(){
        if(pending.isEmpty()){stopFill(true);return;}
        const auto &c=s.clips[pending.first()];
        requested=(qMax(0,c.begin)+qMin(s.count,c.end)-1)/2;
        editor->seek(requested);waiting.start();
        fill->setText(tr("Stop (%1 left)").arg(pending.size()));
    }
    void hideEvent(QHideEvent *event) override{
        stopFill(true);QDialog::hideEvent(event);
    }
    void refresh(){
        auto wanted=cards->shotId();
        auto chosen=cards->selection();
        auto anchor=cards->anchor;
        QSignalBlocker block(cards);
        int scroll=cards->verticalScrollBar()->value();
        cards->clear();
        foreach(int i,shots()){
            const auto &c=s.clips[i];
            QImage image(imagePath(c.id));
            QPixmap thumb(222,125);thumb.fill(c.tint.isValid() && c.tint.alpha()?c.tint:QColor(44,48,53));
            QPainter p(&thumb);
            if(!image.isNull()){
                image=fitImage(image,thumb.size());
                p.drawImage((222-image.width())/2,(125-image.height())/2,image);
            }else{
                p.setPen(Qt::white);p.drawText(thumb.rect(),Qt::AlignCenter,QString::number(cards->count()+1));
            }
            p.end();
            auto card=new QListWidgetItem(QIcon(thumb),c.name+"\n"+s.time(c.begin)+"   /   "+QString::number(c.end-c.begin)+" f\n"+c.note.simplified().left(32),cards);
            card->setData(Qt::UserRole,i);card->setData(Qt::UserRole+1,c.id);card->setToolTip(c.name+"\n"+c.note);
            if(wanted.isEmpty() && c.begin<=s.frame && s.frame<c.end){wanted=c.id;chosen<<c.id;}
        }
        cards->restore(wanted,chosen,anchor);
        cards->verticalScrollBar()->setValue(scroll);
        refreshSelection();
        revision=s.clipRevision;labels=fieldRevision;path=s.file;
    }
    bool ready()const{return requested<0 && cards->clip()>=0 && !editor->openRequested && !editor->movie;}
    bool canCapture()const{
        if(!ready() || editor->shown!=s.frame || editor->viewport->frame.isNull())return false;
        const auto &c=s.clips[cards->clip()];return c.begin<=s.frame && s.frame<c.end;
    }
    bool interrupted()const{
        return editor->movie || editor->running || s.frame!=requested || s.clipRevision!=cutRevision ||
            editor->viewport->overrideView() || path!=s.file;
    }
    void timerEvent(QTimerEvent *) override{
        if(!isVisible() || editor->openRequested || QApplication::activeModalWidget())return;
        if(requested>=0){
            if(interrupted()){stopFill(false);return;}
            if(rendering)return;
            if(waiting.elapsed()>15000){stopFill(true);return;}
            if(editor->shown!=requested || editor->viewport->frame.isNull() || editor->viewportStill.done)return;
            const QString id=s.clips[pending.first()].id;
            rendering=true;
            editor->captureStill(editor->viewport,editor->artworkSize(),[self=QPointer<Storyboard>(this),id,at=requested](const QImage &image){
                if(!self || !self->rendering || self->requested!=at)return;
                self->rendering=false;
                // The user took over while the picture rendered.
                if(self->interrupted()){self->stopFill(false);return;}
                if(image.isNull()){self->stopFill(true);return;}
                self->pending.removeFirst();
                if(!QFileInfo(imagePath(id)).exists() && !saveImage(self,id,image)){self->stopFill(true);return;}
                self->requestStill();
            });
            return;
        }
        if((path!=s.file || revision!=s.clipRevision || labels!=fieldRevision) && QApplication::mouseButtons()==Qt::NoButton)refresh();
        capture->setEnabled(canCapture());refreshMoves();
    }
private slots:
    void jump(){if(ready())editor->seek(s.clips[cards->clip()].begin);}
    void details(){if(ready()){editor->shotProperties(cards->clip());refresh();}}
    void insert(){
        if(!ready())return;
        editor->pause();bool ok=false;
        int frames=QInputDialog::getInt(this,tr("Insert shot after selection"),tr("Frames"),qMax(1,qRound(s.fps*3)),1,100000,1,&ok);
        if(!ok)return;
        auto error=editor->applyStructure(cards->clip(),5,frames);
        if(!error.isEmpty())QMessageBox::warning(this,tr("Insert shot"),error);
    }
    void fillMissing(){
        if(requested>=0){stopFill(true);return;}
        if(!ready())return;
        if(editor->viewport->overrideView()){
            QMessageBox::information(this,tr("Storyboard"),tr("Switch the primary viewport to the shot camera first."));return;
        }
        editor->pause();refresh();
        foreach(int i,shots()){
            const auto &c=s.clips[i];
            if(qMax(0,c.begin)<qMin(s.count,c.end) && !QFileInfo(imagePath(c.id)).exists())pending<<i;
        }
        if(pending.isEmpty()){
            QMessageBox::information(this,tr("Storyboard"),tr("All playable shots already have artwork."));return;
        }
        resume=s.frame;cutRevision=s.clipRevision;cards->setEnabled(false);capture->setEnabled(false);
        requestStill();
    }
    void grabFrame(){
        if(!canCapture())return;
        editor->pause();
        editor->captureStill(editor->viewport,editor->artworkSize(),
            [self=QPointer<Storyboard>(this),id=s.clips[cards->clip()].id](const QImage &image){
                if(self && !image.isNull() && saveImage(self,id,image))self->refresh();
            });
    }
    void importArt(){
        if(!ready())return;
        auto file=imageFile(this);
        if(!file.isEmpty() && saveImage(this,s.clips[cards->clip()].id,QImage(file)))refresh();
    }
public:
    void remember(ClipHistory::Journal &j){
        stopFill(false);
        j.boardSelection=cards->selection();j.boardAnchor=cards->anchor;
        j.boardShot=cards->shotId();j.boardGeometry=saveGeometry();
        j.boardScroll=cards->verticalScrollBar()->value();j.boardActive=isActiveWindow();
    }
    void resumeBoard(const ClipHistory::Journal &j){
        restoreGeometry(j.boardGeometry);
        cards->restore(j.boardShot,j.boardSelection,j.boardAnchor);
        setAttribute(Qt::WA_ShowWithoutActivating,!j.boardActive);
        show();setAttribute(Qt::WA_ShowWithoutActivating,false);
        cards->doItemsLayout();
        cards->verticalScrollBar()->setValue(j.boardScroll);
        if(j.boardActive){raise();activateWindow();cards->setFocus();cards->scrollToItem(cards->currentItem());}
    }
    explicit Storyboard(Editor *e):QDialog(e),editor(e){
        setObjectName("ShotStoryboard");setWindowTitle(tr("Storyboard"));resize(1040,580);
        auto layout=new QVBoxLayout(this);
        auto status=new QLabel(tr("Ctrl-click to toggle, Shift-click for a range. Drag before or after a shot. Double-click to seek."));
        auto commands=new QHBoxLayout;commands->addWidget(status,1);layout->addLayout(commands);
        earlier=new QPushButton(tr("Move earlier"));later=new QPushButton(tr("Move later"));
        for(auto b:{earlier,later}){commands->addWidget(b);b->setAutoDefault(false);}
        earlier->setShortcut(QKeySequence(Qt::ALT|Qt::Key_Left));
        later->setShortcut(QKeySequence(Qt::ALT|Qt::Key_Right));
        earlier->setToolTip(tr("Move shot earlier (Alt+Left)"));
        later->setToolTip(tr("Move shot later (Alt+Right)"));
        addAction(e->undoClipAction);addAction(e->redoClipAction);
        cards=new Cards(e);cards->setObjectName("StoryboardCards");layout->addWidget(cards);
        selectionSummary=new QLabel;selectionSummary->setAccessibleName(tr("Storyboard selection summary"));
        layout->addWidget(selectionSummary);
        connect(earlier,&QPushButton::clicked,this,[this]{moveShot(-1);});
        connect(later,&QPushButton::clicked,this,[this]{moveShot(1);});
        connect(cards,&QListWidget::itemSelectionChanged,this,[this]{refreshMoves();refreshSelection();});
        connect(cards,&QListWidget::currentRowChanged,this,[this]{refreshMoves();});
        connect(cards,SIGNAL(itemDoubleClicked(QListWidgetItem*)),this,SLOT(jump()));
        auto bar=new QHBoxLayout;layout->addLayout(bar);
        auto button=[&](QString name,const char *slot){
            auto b=new QPushButton(name);b->setAutoDefault(false);bar->addWidget(b);
            connect(b,SIGNAL(clicked()),this,slot);return b;
        };
        button(tr("Go to shot"),SLOT(jump()));button(tr("Shot properties..."),SLOT(details()));
        button(tr("Insert after..."),SLOT(insert()));
        capture=button(tr("Capture frame"),SLOT(grabFrame()));capture->setEnabled(false);
        fill=button(tr("Fill missing frames"),SLOT(fillMissing()));
        button(tr("Import image..."),SLOT(importArt()));bar->addStretch();
        auto comic=new QPushButton(tr("Comic Editor..."));bar->addWidget(comic);
        connect(comic,SIGNAL(clicked()),e,SLOT(showComic()));
        refresh();refreshMoves();startTimer(200);
    }
};

// Lettering state of one page: text, kind, position, stacking, format and
// a per-session id. Undo swaps whole states, so ids survive edits.
using Letters=QList<QVariantMap>;
class LetterCommand:public QUndoCommand {
public:
    std::function<void(const Letters&)> apply;
    Letters before,after;
    bool first=true;
    LetterCommand(const QString &text,std::function<void(const Letters&)> f,Letters b,Letters a)
        :QUndoCommand(text),apply(std::move(f)),before(std::move(b)),after(std::move(a)){}
    void undo() override{apply(before);}
    void redo() override{if(first){first=false;return;}apply(after);}
};
static Letters comicClipboard;
static QVariantMap comicPageClipboard;   // retail page transport Cut/Copy/Paste

// Retail CComicPageTransportView: one thumbnail per page; dragging a page
// onto another moves it there ("Drop comic page").
class PageStrip:public QListWidget {
public:
    std::function<void(int,int)> moved;
    std::function<void(const QPoint&)> menu;
    PageStrip(){
        setViewMode(IconMode);setFlow(LeftToRight);setWrapping(false);setMovement(Static);setResizeMode(Adjust);
        setSelectionMode(SingleSelection);setIconSize(QSize(84,96));setGridSize(QSize(100,122));
        setDragEnabled(true);setAcceptDrops(true);setDragDropMode(DragDrop);setDropIndicatorShown(false);
        setAccessibleName(tr("Comic pages"));
    }
protected:
    void startDrag(Qt::DropActions) override{
        auto it=currentItem();if(!it)return;
        QDrag drag(this);auto mime=new QMimeData;
        mime->setData("application/x-sfm-comic-page",QByteArray::number(row(it)));
        drag.setMimeData(mime);drag.setPixmap(it->icon().pixmap(iconSize()/2));
        drag.exec(Qt::MoveAction,Qt::MoveAction);
    }
    void dragEnterEvent(QDragEnterEvent *e) override{
        if(e->source()==this && e->mimeData()->hasFormat("application/x-sfm-comic-page")){e->setDropAction(Qt::MoveAction);e->accept();}
        else e->ignore();
    }
    void dragMoveEvent(QDragMoveEvent *e) override{
        if(e->source()==this && e->mimeData()->hasFormat("application/x-sfm-comic-page")){e->setDropAction(Qt::MoveAction);e->accept();}
        else e->ignore();
    }
    void dropEvent(QDropEvent *e) override{
        if(e->source()!=this || !e->mimeData()->hasFormat("application/x-sfm-comic-page")){e->ignore();return;}
        const int from=e->mimeData()->data("application/x-sfm-comic-page").toInt();
        auto target=itemAt(e->position().toPoint());
        const int to=target?row(target):count()-1;
        e->setDropAction(Qt::MoveAction);e->accept();
        // Reorder after the drag loop has unwound.
        if(moved && from!=to && from>=0 && from<count() && to>=0)QTimer::singleShot(0,this,[this,from,to]{moved(from,to);});
    }
    void contextMenuEvent(QContextMenuEvent *e) override{if(menu)menu(e->globalPos());}
};

// Page-book undo steps (page comment, page background colour): the first
// redo is skipped because the change is already applied when pushed.
class PageSettingCommand:public QUndoCommand {
public:
    std::function<void()> undoStep,redoStep;
    bool first=true;
    PageSettingCommand(const QString &text,std::function<void()> u,std::function<void()> r)
        :QUndoCommand(text),undoStep(std::move(u)),redoStep(std::move(r)){}
    void undo() override{undoStep();}
    void redo() override{if(first){first=false;return;}redoStep();}
};
// Hands drag and drop on the comic page view to the editor ahead of the
// view's own event filter (retail CComicPageView / CQComicPageScene drops).
class PageDropRelay:public QObject {
public:
    std::function<bool(QEvent*)> handle;
    explicit PageDropRelay(QObject *parent):QObject(parent){}
protected:
    bool eventFilter(QObject *,QEvent *e) override{return handle && handle(e);}
};

// Page coordinates are output pixels. A page stores image IDs and text,
// so replacing a storyboard still updates the panel on the next open.
class Comic:public QDialog {
    Q_OBJECT
    QGraphicsScene *scene;
    QGraphicsView *view;
    QComboBox *page,*layoutBox,*panel,*art;
    std::unique_ptr<QSettings> book;   // the open comic (comic.ini or comic_<name>.ini)
    QString comicName;                 // empty for the default comic.ini
    int current=-1;
    bool loading=false;
    bool keepHistory=false;    // Export all pages revisits pages and returns: keep undo
    QStringList panels;
    QAction *deleteText=nullptr,*selectAllText=nullptr;
    QUndoStack *history=nullptr;
    QAction *undoAction=nullptr,*redoAction=nullptr;
    QList<int> picked;         // selected letter ids in selection order
    int nextId=1;
    bool restoring=false,dragArmed=false;
    Letters dragBefore;
    PageStrip *strip=nullptr;          // retail CComicPageTransportView
    QBoxLayout *stage=nullptr;         // page view plus page strip
    QComboBox *comicBox=nullptr;       // x64: comic book selector
    QList<QPixmap> thumbs;             // page thumbnails by page index
    bool stripSync=false;
    QPointer<QGraphicsTextItem> editing;   // single edit mode label
    QMetaObject::Connection editFlow;
    Letters editBefore;
    QList<QAction*> layoutKeys;        // shortcuts that would steal keys from typing
    bool reflowing=false;
    // Retail selection-box corner resize (DragMode_Move_*), Ctrl+Shift copy
    // drag, Shift+click extend and mouse-wheel undo chains.
    QPointer<QWidget> handles;         // corner knobs painted over the page view
    int resizeCorner=-1;               // 0 top-left, 1 top-right, 2 bottom-right, 3 bottom-left
    int shownLayout=-1;                // layout changeLayout last drew; -1 records no undo step
    bool resizeKeep=false,resizeCentre=false;
    QRectF resizeBox;
    QList<QPair<int,QRectF>> resizeStart;
    Letters resizeBefore;
    int copyHit=0,shiftHit=0,wheelRest=0;
    bool copyMade=false;
    const QUndoCommand *wheelTop=nullptr;
    int wheelId=0;                     // object the wheel undo chain edits
    int wheelMods=-1;                  // object id*8 + modifiers owning wheelRest
    QElapsedTimer wheelClock;
    QPointF lastPress;                 // retail m_flLastMousePressedX/Y (scene)
    bool pressSeen=false;
    // Linked/Grouped: set by refreshLinks on lettering (tail dropped, frame
    // drawn by the group shell). LinkShell marks a connected group's shell,
    // PanelMark the selected-panel outline.
    enum { Kind=0, Text=1, Style=2, Id=3, Body=4, Linked=5, Grouped=6, LinkShell=7, PanelMark=8 };
    Editor *owner=nullptr;
    // Retail ComicEditorMode_t (comicmodes.h): layout, text, content. Text
    // mode is also entered by typing into a balloon (beginEdit).
    enum { LayoutMode=0, TextMode=1, ContentMode=2 };
    int editorMode=LayoutMode;
    // Retail SetCanSelectPanelsInLayoutMode / SetCanSelectBalloonsInLayoutMode
    // (both on at start, at least one stays on).
    bool pickPanels=true,pickBalloons=true;
    int pickedPanel=-1;                // selected panel slot, -1 none
    QList<QRectF> cells;               // split or moved panel rects; empty = the layout grid
    static constexpr int maxPanels=64;
    bool linksQueued=false;
    // Retail balloon templates (CComicTemplateController), stepped by
    // cc_chyclethroughtemplates and stored as the style key "template":
    // 0 the default (speech balloon or caption box), 1 oval, 2 square
    // (rounded for captions), 3 thought cloud.
    static constexpr int balloonTemplates=4;
    // Retail CDmeComicSettings menu defaults (CCEditor\menuFontFaceNames,
    // menuFontSizes, menuFrameSizes).
    static QStringList menuFontFaces(){return QStringList()<<"Comic Sans MS"<<"Verdana"<<"Impact";}
    static QList<int> menuFontSizes(){return {9,10,11,12,13,14,18,24,36,48,64,72,96,144};}
    static QList<int> menuFrameSizes(){return {1,2,3,4,5,6,7,8,9,10,12,15,20};}
    struct Look { QString face; int size; bool bold,italic,useBack,useFrame; qreal frame; QColor back,edge,ink; };
    // A balloon's own style keys win; missing ones fall back to the comic's
    // default balloon settings (Comic Settings), then the built-in defaults.
    QVariant bookDefault(const char *key,const QVariant &fallback)const{return book?book->value(key,fallback):fallback;}
    Look look(const QGraphicsItem *item)const{
        const auto st=item->data(Style).toMap();const bool bubble=item->data(Kind).toBool();
        Look l;
        l.face=st.value("fontFace",bookDefault("balloonFontFace",QString("Arial"))).toString();
        l.size=qBound(1,st.value("fontSize",bookDefault("balloonFontSize",30)).toInt(),1000);
        l.bold=st.value("bold",bookDefault("balloonBold",true)).toBool();l.italic=st.value("italic",bookDefault("balloonItalic",false)).toBool();
        l.useBack=st.value("useBackground",bookDefault("balloonUseBackground",true)).toBool();
        l.useFrame=st.value("useFrame",bookDefault("balloonUseFrame",true)).toBool();
        l.frame=qBound<qreal>(0,st.value("frameWidth",bookDefault("balloonFrameWidth",4.0)).toReal(),200);
        // The default background colour is for speech balloons; captions keep their tint.
        l.back=st.value("background",bubble?bookDefault("balloonBackground",QColor(Qt::white)):QVariant::fromValue(QColor(255,236,148))).value<QColor>();
        l.edge=st.value("frameColor",bookDefault("balloonFrameColor",QColor(Qt::black))).value<QColor>();
        l.ink=st.value("foreground",bookDefault("balloonForeground",QColor(Qt::black))).value<QColor>();
        return l;
    }
    void applyStyle(QGraphicsItem *item){
        auto box=qgraphicsitem_cast<QGraphicsPathItem*>(item);
        auto label=box?qgraphicsitem_cast<QGraphicsTextItem*>(box->childItems().value(0)):nullptr;
        if(!label)return;
        const auto l=look(box);const bool bubble=box->data(Kind).toBool();
        QFont font(l.face);font.setPixelSize(l.size);font.setBold(l.bold);font.setItalic(l.italic);
        // Text Menu Weight: an explicit weight is used while it agrees with Bold.
        {const int w=qBound(0,box->data(Style).toMap().value("weight",0).toInt(),1000);if(w>0 && (w>=QFont::Bold)==l.bold)font.setWeight(QFont::Weight(w));}
        label->setFont(font);label->setDefaultTextColor(l.ink);
        // Retail CDmeComicTextBox horizontalAlignment 0-3 (left, center,
        // right, justify) and verticalAlignment 0-2 (top, middle, bottom).
        const auto st=box->data(Style).toMap();
        const int hAlign=qBound(0,st.value("hAlign",0).toInt(),3),vAlign=qBound(0,st.value("vAlign",0).toInt(),2);
        static const Qt::Alignment hAligns[]={Qt::AlignLeft,Qt::AlignHCenter,Qt::AlignRight,Qt::AlignJustify};
        QTextOption option=label->document()->defaultTextOption();
        if(option.alignment()!=hAligns[hAlign]){option.setAlignment(hAligns[hAlign]);label->document()->setDefaultTextOption(option);}
        // Make Same Width/Height/Size store an explicit body size. Oval and
        // cloud bodies (templates 1 and 3) circumscribe a text box 1.42 times
        // smaller each way.
        const int shapeId=qBound(0,st.value("template",0).toInt(),balloonTemplates-1);
        const qreal grow=shapeId==1 || shapeId==3?1.42:1.0;
        const qreal boxWidth=qBound<qreal>(0,st.value("boxWidth",0).toReal(),8192)/grow,boxHeight=qBound<qreal>(0,st.value("boxHeight",0).toReal(),8192)/grow;
        label->setTextWidth(-1);
        if(boxWidth>0)label->setTextWidth(qMax<qreal>(20,boxWidth-40));
        else{
            const qreal wrap=qMax<qreal>(120,l.size*14),natural=label->boundingRect().width();
            if(natural>wrap)label->setTextWidth(wrap);
            else if(hAlign)label->setTextWidth(natural+1);
        }
        const QRectF text=label->boundingRect();
        const qreal height=qMax(text.height()+28,boxHeight),spare=height-28-text.height();
        label->setPos(0,vAlign==1?spare/2:vAlign==2?spare:0);
        QRectF rect(-20,-14,text.width()+40,height);
        if(grow>1){const qreal dx=rect.width()*(grow-1)/2,dy=rect.height()*(grow-1)/2;rect.adjust(-dx,-dy,dx,dy);}
        box->setData(Body,rect);
        QPainterPath shape;
        const qreal cx=rect.center().x(),w=rect.width(),h=rect.height();
        // A connected balloon's tail is its connection (retail slot 71).
        const bool tailed=bubble && !box->data(Linked).toBool();
        if(shapeId==0 || shapeId==2){
            // Rounded: the default balloon and the square caption.
            if(bubble!=(shapeId==2))shape.addRoundedRect(rect,30,30);
            else shape.addRect(rect);
            if(tailed){
                QPainterPath tail;
                tail.moveTo(rect.left()+38,rect.bottom()-2);tail.lineTo(rect.left()+16,rect.bottom()+48);
                tail.lineTo(rect.left()+76,rect.bottom()-2);tail.closeSubpath();shape=shape.united(tail);
            }
        }else{
            shape.addEllipse(rect);
            if(tailed && shapeId==1){
                QPainterPath tail;
                tail.moveTo(cx-w*0.15,rect.bottom()-h*0.08);tail.lineTo(cx-w*0.3,rect.bottom()+48);
                tail.lineTo(cx+w*0.02,rect.bottom()-h*0.05);tail.closeSubpath();shape=shape.united(tail);
            }else if(tailed){
                shape.addEllipse(QPointF(cx-w*0.25,rect.bottom()+14),12,12);
                shape.addEllipse(QPointF(cx-w*0.35,rect.bottom()+40),7,7);
            }
        }
        box->setPath(shape);
        // A connected group's frame is drawn once around the whole group
        // (retail: the root paints every frame, then every background).
        box->setPen(l.useFrame && l.frame>0 && !box->data(Grouped).toBool()?QPen(l.edge,l.frame):QPen(Qt::NoPen));
        box->setBrush(l.useBack?QBrush(l.back):QBrush(Qt::NoBrush));
        // A grouped member's frame lives on its group shell, which a pure
        // frame-style change would not otherwise refresh.
        if(box->data(Grouped).toBool())queueLinks();
    }
    // Balloon body without the tail, like retail's bounding box.
    static QRectF body(const QGraphicsItem *item){
        const QRectF r=item->data(Body).toRectF();
        return r.isValid()?item->mapRectToScene(r):item->sceneBoundingRect();
    }
    static QGraphicsTextItem *labelOf(QGraphicsItem *item){
        return item?qgraphicsitem_cast<QGraphicsTextItem*>(item->childItems().value(0)):nullptr;
    }
    Letters snapshot()const{
        Letters result;
        for(auto item:lettering()){
            QVariantMap m;
            m["text"]=item->data(Text);m["bubble"]=item->data(Kind);m["pos"]=item->pos();
            m["z"]=item->zValue();m["style"]=item->data(Style);m["id"]=item->data(Id);
            result<<m;
        }
        return result;
    }
    void restoreLetters(const Letters &letters){
        dropEdit();
        restoring=true;
        for(auto item:lettering())delete item;
        for(const auto &m:letters){
            auto item=letter(m.value("text").toString(),m.value("bubble").toBool(),m.value("pos").toPointF(),
                             m.value("style").toMap(),m.value("id").toInt());
            item->setZValue(m.value("z").toReal());
            if(picked.contains(item->data(Id).toInt()))item->setSelected(true);
        }
        restoring=false;
        syncPicked();
    }
    void syncPicked(){
        if(restoring)return;
        QList<int> now;
        for(auto item:scene->selectedItems())if(item->data(Id).isValid())now<<item->data(Id).toInt();
        QList<int> order;
        for(int id:picked)if(now.contains(id))order<<id;
        for(int id:now)if(!order.contains(id))order<<id;
        picked=order;
    }
    // Selected lettering, first-selected first (retail m_SelectedObjects.Head()).
    QList<QGraphicsItem*> chosen()const{
        QList<QGraphicsItem*> result,rest;
        const auto all=lettering();
        for(int id:picked)for(auto item:all)if(item->isSelected() && item->data(Id).toInt()==id)result<<item;
        for(auto item:all)if(item->isSelected() && !result.contains(item))rest<<item;
        return result+rest;
    }
    void record(const QString &label,const Letters &before){
        auto after=snapshot();
        if(after==before)return;
        history->push(new LetterCommand(label,[this](const Letters &l){restoreLetters(l);snapThumb();},before,after));
        snapThumb();
    }
    template<class F> void change(const QString &label,F f){
        endEdit();
        auto before=snapshot();f();record(label,before);
    }
    // Retail EnterSingleEditMode (E, Enter): type into the selected balloon
    // in place. Escape or Ctrl+Enter returns to layout mode, recording one
    // "Type character" step. Shift+Enter inserts a new line.
    void beginEdit(){
        if(editing)return;
        const auto items=chosen();
        if(items.size()!=1)return;
        auto label=labelOf(items.first());
        if(!label)return;
        editBefore=snapshot();editing=label;
        if(editorMode!=TextMode){editorMode=TextMode;applySelectability();}
        syncModeButtons();
        for(auto a:layoutKeys)a->setEnabled(false);
        label->setAcceptedMouseButtons(Qt::LeftButton);
        label->setTextInteractionFlags(Qt::TextEditorInteraction);
        editFlow=connect(label->document(),&QTextDocument::contentsChanged,this,[this]{
            if(!editing || reflowing)return;
            reflowing=true;applyStyle(editing->parentItem());reflowing=false;
        });
        view->setFocus();label->setFocus();
        QTextCursor caret(label->document());caret.movePosition(QTextCursor::End);label->setTextCursor(caret);
    }
    // Leave single edit mode without recording (the item is going away).
    void dropEdit(){
        if(editFlow)disconnect(editFlow);
        editFlow=QMetaObject::Connection();
        if(editing){
            editing->setTextInteractionFlags(Qt::NoTextInteraction);editing->setAcceptedMouseButtons(Qt::NoButton);
        }
        const bool was=!editing.isNull() || !editBefore.isEmpty();
        editing=nullptr;
        if(was)for(auto a:layoutKeys)a->setEnabled(true);
        editBefore.clear();
    }
    void endEdit(){
        if(!editing){dropEdit();return;}
        auto label=editing.data();auto box=label->parentItem();
        const Letters before=editBefore;
        dropEdit();
        QTextCursor caret=label->textCursor();caret.clearSelection();label->setTextCursor(caret);label->clearFocus();
        QString text=label->toPlainText();
        if(text.trimmed().isEmpty())text=box->data(Text).toString();
        label->setPlainText(text);   // drop pasted rich-text formats: only plain text is saved
        box->setData(Text,text);applyStyle(box);
        record(tr("Type character"),before);
    }
    static QString pageKey(int i){return "page"+QString::number(i);}
    QVariantMap pageData(int i){
        QVariantMap data;
        book->beginGroup(pageKey(i));
        foreach(QString key,book->allKeys())data.insert(key,book->value(key));
        book->endGroup();return data;
    }
    void putPage(int i,const QVariantMap &data){
        book->remove(pageKey(i));book->beginGroup(pageKey(i));
        for(auto it=data.constBegin();it!=data.constEnd();++it)book->setValue(it.key(),it.value());
        book->endGroup();
    }
    void swapPage(int other){
        if(other<0 || other>=page->count())return;
        writePage();
        auto saved=pageData(current);putPage(current,pageData(other));putPage(other,saved);
        while(thumbs.size()<page->count())thumbs<<QPixmap();
        thumbs.swapItemsAt(current,other);
        current=-1;page->setCurrentIndex(other);refreshStrip();
    }
    int columns()const{return layoutBox->currentIndex()>=2?2:1;}
    static int panelCount(int layout){
        const int sizes[]={1,3,4,6};return sizes[layout];
    }
    int slotsPerPage()const{return cells.isEmpty()?panelCount(layoutBox->currentIndex()):int(cells.size());}
    // Panels on a stored page: its cells, else its layout's slots.
    int pageSlots(int i)const{
        const int n=int(book->value(pageKey(i)+"/cells").toList().size());
        return n>0?qMin(n,int(maxPanels)):panelCount(qBound(0,book->value(pageKey(i)+"/layout",3).toInt(),3));
    }
    int panelAt(const QPointF &at)const{
        for(int i=0;i<slotsPerPage();++i)if(bounds(i).contains(at))return i;
        return -1;
    }
    QRectF bounds(int index)const{
        if(!cells.isEmpty())return cells.value(index);
        // A 50 px margin around the panel grid, 30 px gutters (1280x1760 gives
        // the original 1230x1710 grid).
        const QRectF sheet=scene->sceneRect();
        int cols=columns(),rows=slotsPerPage()/cols;
        const qreal w=(sheet.width()-50)/cols,h=(sheet.height()-50)/rows;
        return QRectF(40+(index%cols)*w,40+(index/cols)*h,qMax<qreal>(1,w-30),qMax<qreal>(1,h-30));
    }
    // Page dimensions in output pixels. Pages written before per-page sizes
    // existed keep the original 1280x1760.
    QSize pageSize(int i)const{
        return QSize(qBound(64,book->value(pageKey(i)+"/width",1280).toInt(),8192),
                     qBound(64,book->value(pageKey(i)+"/height",1760).toInt(),8192));
    }
    // Retail CreateNewPage uses the comic settings' default page size.
    QSize newPageSize()const{
        return QSize(qBound(64,book->value("pageWidth",1280).toInt(),8192),qBound(64,book->value("pageHeight",1760).toInt(),8192));
    }
    QIcon blankThumb(int i)const{
        QPixmap pix(pageSize(i).scaled(strip?strip->iconSize():QSize(84,96),Qt::KeepAspectRatio));
        if(pix.isNull())return QIcon();
        pix.fill(Qt::white);QPainter p(&pix);p.setPen(Qt::gray);p.drawRect(pix.rect().adjusted(0,0,-1,-1));p.end();
        return QIcon(pix);
    }
    void snapThumb(){
        if(current<0 || !strip || loading)return;
        refreshLinks();
        const QRectF sheet=scene->sceneRect();
        const QSize size=sheet.size().toSize().scaled(strip->iconSize(),Qt::KeepAspectRatio);
        if(size.isEmpty())return;
        QPixmap pix(size);pix.fill(Qt::white);
        QPainter p(&pix);p.setRenderHint(QPainter::Antialiasing);p.setRenderHint(QPainter::SmoothPixmapTransform);
        QList<QGraphicsItem*> marks;
        for(auto item:scene->items())if(item->data(PanelMark).isValid() && item->isVisible()){item->hide();marks<<item;}
        scene->render(&p,QRectF(QPointF(),QSizeF(size)),sheet);p.end();
        for(auto item:marks)item->show();
        while(thumbs.size()<page->count())thumbs<<QPixmap();
        if(current<thumbs.size())thumbs[current]=pix;
        if(auto it=strip->item(current))it->setIcon(QIcon(pix));
    }
    // Rebuild the page strip after the page count or order changed.
    void refreshStrip(){
        if(!strip)return;
        stripSync=true;
        while(thumbs.size()<page->count())thumbs<<QPixmap();
        while(thumbs.size()>page->count())thumbs.removeLast();
        strip->clear();
        for(int i=0;i<page->count();++i)
            strip->addItem(new QListWidgetItem(thumbs[i].isNull()?blankThumb(i):QIcon(thumbs[i]),QString::number(i+1)));
        strip->setCurrentRow(page->currentIndex());
        stripSync=false;
    }
    // Pages the strip shows at once (retail Visible Pages Backward/Forward step).
    int visiblePages()const{
        if(!strip)return 1;
        const QSize grid=strip->gridSize();
        const bool across=strip->flow()==QListView::LeftToRight;
        const int span=across?strip->viewport()->width()/qMax(1,grid.width()):strip->viewport()->height()/qMax(1,grid.height());
        return qMax(1,span);
    }
    // Retail SetLayout: the page strip runs horizontally under the page or
    // vertically beside it.
    void setTransportLayout(bool vertical){
        if(!strip || !stage)return;
        strip->setFlow(vertical?QListView::TopToBottom:QListView::LeftToRight);strip->setWrapping(false);
        stage->setDirection(vertical?QBoxLayout::LeftToRight:QBoxLayout::TopToBottom);
        if(vertical){strip->setMinimumHeight(0);strip->setMaximumHeight(QWIDGETSIZE_MAX);strip->setFixedWidth(126);}
        else{strip->setMinimumWidth(0);strip->setMaximumWidth(QWIDGETSIZE_MAX);strip->setFixedHeight(146);}
        book->setValue("transportLayout",vertical?1:0);
        QTimer::singleShot(0,this,[this]{applyZoom();});
    }
    void drawPanels(){
        foreach(auto item,scene->items())if(item->zValue()<0 && !item->parentItem())delete item;
        for(int i=0;i<slotsPerPage();++i){
            auto rect=bounds(i);
            scene->addRect(rect,QPen(Qt::black,6),QBrush(QColor(236,236,232)))->setZValue(-3);
            auto id=panels.value(i);
            if(id.isEmpty())continue;
            QImage image(imagePath(id));
            if(image.isNull())continue;
            QSize size=rect.size().toSize()-QSize(6,6);
            if(size.width()<1 || size.height()<1)continue;
            // The panel's framing (viewport sub-mode); by default the centred
            // KeepAspectRatioByExpanding crop.
            const QRect source=frameSource(frameOf(i),image.size(),size).toAlignedRect().intersected(image.rect());
            if(source.isEmpty())continue;
            auto crop=image.copy(source).scaled(size,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
            auto pic=scene->addPixmap(QPixmap::fromImage(crop));
            pic->setPos(rect.topLeft()+QPointF(3,3));pic->setZValue(-2);
        }
        markPanel();
    }
    // The selected panel's outline (retail CCEditor\selectionColor, or
    // selectionContentModeColor in content mode). Below the lettering.
    void markPanel(){
        foreach(auto item,scene->items())if(item->data(PanelMark).isValid() && !item->parentItem())delete item;
        if(pickedPanel>=slotsPerPage())pickedPanel=-1;
        if(pickedPanel<0)return;
        auto mark=scene->addRect(bounds(pickedPanel),QPen(editorMode==ContentMode?QColor(248,180,0):QColor(248,139,0),8),Qt::NoBrush);
        mark->setData(PanelMark,true);mark->setZValue(-1);mark->setAcceptedMouseButtons(Qt::NoButton);
    }
    void pickPanel(int slot){
        if(slot>=slotsPerPage())slot=-1;
        if(slot>=0){
            if(!scene->selectedItems().isEmpty())scene->clearSelection();
            if(panel->currentIndex()!=slot)panel->setCurrentIndex(slot);
        }
        if(slot==pickedPanel)return;
        pickedPanel=slot;markPanel();
    }
    bool balloonsPickable()const{return editorMode==TextMode || (editorMode==LayoutMode && pickBalloons);}
    bool panelsPickable()const{return editorMode==ContentMode || (editorMode==LayoutMode && pickPanels);}
    // Retail UpdateSelectionAccordingToLayoutModes: lettering is selectable
    // only where balloons may be picked.
    void applySelectability(){
        const bool can=balloonsPickable();
        for(auto item:lettering()){item->setFlag(QGraphicsItem::ItemIsSelectable,can);item->setFlag(QGraphicsItem::ItemIsMovable,can);}
        if(!panelsPickable())pickPanel(-1);
        markPanel();
    }
    QGraphicsItem *letter(QString text,bool bubble,QPointF pos,const QVariantMap &style=QVariantMap(),int id=0){
        auto box=scene->addPath(QPainterPath());
        auto label=new QGraphicsTextItem(box);
        label->setPlainText(text);label->setAcceptedMouseButtons(Qt::NoButton);
        if(id<=0)id=nextId++;
        else nextId=qMax(nextId,id+1);
        box->setData(Kind,bubble);box->setData(Text,text);box->setData(Style,style);box->setData(Id,id);
        applyStyle(box);box->setPos(pos);
        if(balloonsPickable())box->setFlags(QGraphicsItem::ItemIsMovable|QGraphicsItem::ItemIsSelectable);
        return box;
    }
    void writePage(){
        endEdit();
        if(current<0 || loading)return;
        book->beginGroup(pageKey(current));
        book->setValue("layout",layoutBox->currentIndex());book->setValue("panels",panels);
        {   // Panel framing (viewport sub-mode), kept only while one is set.
            const QVariantList live=liveFraming();bool any=false;
            for(const QVariant &f:live)any=any || f.isValid();
            if(any)book->setValue("framing",live);else book->remove("framing");
        }
        if(cells.isEmpty())book->remove("cells");
        else{QVariantList rects;for(const QRectF &r:cells)rects<<r;book->setValue("cells",rects);}
        // Drop the old array first: beginWriteArray keeps stale per-index keys (style).
        book->remove("letters");book->beginWriteArray("letters");int n=0;
        foreach(auto item,scene->items(Qt::AscendingOrder)){
            if(!item->data(Text).isValid())continue;
            book->setArrayIndex(n++);book->setValue("text",item->data(Text));book->setValue("bubble",item->data(Kind));
            book->setValue("id",item->data(Id));   // balloon connections refer to ids
            book->setValue("pos",item->pos());
            const auto style=item->data(Style).toMap();
            if(!style.isEmpty())book->setValue("style",style);
        }
        book->endArray();book->endGroup();book->setValue("pages",page->count());
    }
    void editLetter(bool bubble,QGraphicsItem *old=nullptr){
        // New lettering would be unselectable where balloons cannot be picked.
        if(!old && !balloonsPickable())return;
        endEdit();
        QDialog dialog(this);dialog.setWindowTitle(bubble?tr("Speech balloon"):tr("Caption"));
        QVBoxLayout layout(&dialog);QPlainTextEdit field;layout.addWidget(&field);
        if(old)field.setPlainText(old->data(Text).toString());
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);layout.addWidget(&buttons);
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
        connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        if(!dialog.exec())return;
        QString text=field.toPlainText();
        if(text.trimmed().isEmpty())return;
        auto pos=old?old->pos():bounds(panel->currentIndex()).topLeft()+QPointF(46,36);
        // Keep an edited balloon's stacking; new lettering goes on top.
        qreal z=0;
        if(old)z=old->zValue();
        else for(auto item:scene->items())if(item->data(Kind).isValid())z=qMax(z,item->zValue()+1);
        // Edited lettering keeps its id and format.
        const auto style=old?old->data(Style).toMap():QVariantMap();
        const int id=old?old->data(Id).toInt():0;
        change(old?tr("Edit balloon text"):tr("Add new balloon"),[&]{
            delete old;scene->clearSelection();
            auto created=letter(text,bubble,pos,style,id);created->setZValue(z);created->setSelected(true);
        });
    }
    void resizeEvent(QResizeEvent *e) override{
        QDialog::resizeEvent(e);applyZoom();
    }
    void done(int code) override{
        writePage();book->sync();
        if(book->status()!=QSettings::NoError && QMessageBox::warning(this,tr("Comic Editor"),
           tr("Could not save %1. Close anyway?").arg(book->fileName()),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        QDialog::done(code);
    }
private slots:
    void openPage(int index){
        if(index<0 || loading)return;
        leaveViewport();
        writePage();loading=true;current=index;if(!keepHistory)history->clear();picked.clear();scene->clear();
        const QSize sheet=pageSize(current);
        scene->setSceneRect(0,0,sheet.width(),sheet.height());applyZoom();applyPageBackground();
        QString prefix=pageKey(current)+"/";
        layoutBox->setCurrentIndex(qBound(0,book->value(prefix+"layout",3).toInt(),3));
        cells.clear();pickedPanel=-1;
        for(const QVariant &v:book->value(prefix+"cells").toList()){
            const QRectF r=v.toRectF();
            if(r.isValid() && cells.size()<maxPanels)cells<<r;
        }
        const int slotCount=qMax(6,slotsPerPage());
        panels=book->value(prefix+"panels").toStringList().mid(0,maxPanels);
        if(panels.isEmpty()){
            auto order=shots();
            int first=0;
            for(int i=0;i<current;++i)first+=pageSlots(i);
            for(int j=0;j<slotCount;++j){
                int n=first+j;panels<<(n<order.size()?s.clips[order[n]].id:QString());
            }
        }
        while(panels.size()<slotCount)panels<<QString();
        for(int j=0;j<panels.size();++j)if(!QRegExp("[0-9a-f]{32}").exactMatch(panels[j]))panels[j].clear();
        framing=book->value(prefix+"framing").toList().mid(0,maxPanels);
        // Read the array first: letter() styles through bookDefault(), which
        // must not resolve inside the page<N>/letters/<i> group.
        struct Saved{QString text;bool bubble;QPointF pos;QVariantMap style;int id;};
        QList<Saved> saved;
        int count=book->beginReadArray(prefix+"letters");
        for(int i=0;i<count;++i){
            book->setArrayIndex(i);
            saved<<Saved{book->value("text").toString(),book->value("bubble").toBool(),book->value("pos").toPointF(),book->value("style").toMap(),book->value("id",0).toInt()};
        }
        book->endArray();
        QSet<int> seenIds;QList<QGraphicsItem*> loaded;
        for(const Saved &e:saved){
            const int id=(e.id<=0 || seenIds.contains(e.id))?0:e.id;
            auto made=letter(e.text,e.bubble,e.pos,e.style,id);
            seenIds<<made->data(Id).toInt();loaded<<made;
        }
        // A connection to a balloon no longer on the page is dropped, so a
        // later balloon reusing that id is not silently connected.
        for(auto item:loaded)if(linkOf(item)>0 && !seenIds.contains(linkOf(item)))setLink(item,0);
        loading=false;shownLayout=-1;changeLayout();
        if(strip){stripSync=true;strip->setCurrentRow(current);stripSync=false;}
        snapThumb();
    }
    // Retail CreateNewPage ("Add New Page (WxH)"): a page at the end in the
    // default size.
    void addPage(){addPageSized(newPageSize());}
    void duplicatePage(){
        if(page->count()>=10000)return;
        writePage();putPage(page->count(),pageData(current));
        while(thumbs.size()<page->count())thumbs<<QPixmap();
        thumbs<<thumbs.value(current);
        appendPage();
    }
    void earlier(){swapPage(current-1);}
    void later(){swapPage(current+1);}
    void deletePage(){
        if(page->count()<2)return;
        if(QMessageBox::question(this,tr("Delete page"),tr("Remove page %1 and its lettering? The image files will be kept.").arg(current+1),
                                  QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
        int last=page->count()-1;
        for(int i=current;i<last;++i)putPage(i,pageData(i+1));
        book->remove(pageKey(last));book->setValue("pages",last);
        loading=true;page->removeItem(last);loading=false;
        if(current>=0 && current<thumbs.size())thumbs.removeAt(current);
        current=-1;openPage(page->currentIndex());refreshStrip();
    }
    void changeLayout(){
        if(loading)return;
        const int was=shownLayout,beforeSel=panel->currentIndex();
        shownLayout=layoutBox->currentIndex();
        // Picking a layout drops split or moved panels (undone with it).
        const QList<QRectF> beforeCells=cells;
        const bool userPick=was>=0 && was!=shownLayout && current>=0;
        if(userPick)cells.clear();
        panel->clear();
        for(int i=0;i<slotsPerPage();++i)panel->addItem(tr("Panel %1").arg(i+1));
        drawPanels();snapThumb();
        // A layout picked in the combo is its own undo step, so undoing an
        // earlier panel change cannot silently revert it (opening a page,
        // addEmptyPanel and undo/redo reset shownLayout first).
        if(userPick)pushPanelChange(tr("Change page layout"),was,panels,beforeSel,&beforeCells);
    }
    void selectPanel(int i){
        if(i<0)return;
        int row=art->findData(panels.value(i));
        if(row<0){art->addItem(tr("Image %1").arg(art->count()),panels.value(i));row=art->count()-1;}
        art->setCurrentIndex(row);
    }
    void chooseArt(int i){
        const int slot=panel->currentIndex();
        if(slot<0 || slot>=panels.size())return;
        const QString id=art->itemData(i).toString();
        if(panels[slot]==id)return;
        const QStringList beforePanels=panels;
        panels[slot]=id;drawPanels();snapThumb();
        if(current>=0)pushPanelChange(tr("Set panel content"),layoutBox->currentIndex(),beforePanels,slot);
    }
    void importImage(){
        auto file=imageFile(this);if(file.isEmpty())return;
        auto id=QString::fromLatin1(QUuid::createUuid().toRfc4122().toHex());
        if(saveImage(this,id,QImage(file))){
            art->addItem(QFileInfo(file).fileName(),id);art->setCurrentIndex(art->count()-1);chooseArt(art->count()-1);
        }
    }
    void caption(){editLetter(false);}
    void speech(){editLetter(true);}
    void editText(){
        auto item=scene->selectedItems().value(0);if(item)editLetter(item->data(Kind).toBool(),item);
    }
    void removeText(){
        if(scene->selectedItems().isEmpty())return;
        change(tr("Remove selected objects"),[this]{qDeleteAll(scene->selectedItems());});
    }
    void exportPage(){
        QString path=QFileDialog::getSaveFileName(this,tr("Export page"),QString("page_%1.png").arg(current+1,4,10,QChar('0')),tr("PNG image (*.png)"));
        if(path.isEmpty())return;
        if(!path.endsWith(".png",Qt::CaseInsensitive))path+=".png";
        renderPage(path);
    }
    void exportBook(){
        // Retail ExportAllPages: "Export Directory for Pages", files %1\page_%2.png
        // with a 4-digit, 1-based page number. Existing files are still refused.
        QString folder=QFileDialog::getExistingDirectory(this,tr("Export Directory for Pages"));
        if(folder.isEmpty())return;
        QStringList paths;
        for(int i=1;i<=page->count();++i){
            QString name=QDir(folder).filePath(QString("page_%1.png").arg(i,4,10,QChar('0')));
            if(QFileInfo(name).exists()){
                QMessageBox::warning(this,tr("Export pages"),tr("%1 already exists. Choose another folder.").arg(name));return;
            }
            paths<<name;
        }
        endEdit();
        int restore=current;
        // Undo snapshots hold whole letter sets, so they still fit once the
        // original page is reopened at the end.
        keepHistory=true;
        // Retail CC_ExportComicCancelDialog: "Export Comic" / "Export complete
        // comic..." with a Cancel button (CancelExportComic).
        QProgressDialog progress(tr("Export complete comic..."),tr("Cancel"),0,paths.size(),this);
        progress.setWindowTitle(tr("Export Comic"));progress.setWindowModality(Qt::WindowModal);
        progress.setMinimumDuration(0);progress.setAutoClose(false);progress.setAutoReset(false);
        for(int i=0;i<paths.size();++i){
            progress.setValue(i);
            if(progress.wasCanceled())break;
            page->setCurrentIndex(i);
            if(!renderPage(paths[i]))break;
        }
        progress.setValue(paths.size());
        page->setCurrentIndex(restore);
        keepHistory=false;
    }
private:
    bool renderPage(const QString &path){
        endEdit();refreshLinks();
        const QSize sheet=scene->sceneRect().size().toSize();
        // No selection marks in the file (the panel outline included).
        const int keptPanel=pickedPanel;pickedPanel=-1;markPanel();
        scene->clearSelection();QImage image(sheet,QImage::Format_RGB32);image.fill(0xffffffff);
        if(!image.isNull()){QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing);scene->render(&painter);painter.end();}
        pickedPanel=keptPanel;markPanel();
        if(image.isNull()){QMessageBox::warning(this,tr("Export page"),tr("Could not write %1").arg(path));return false;}
        if(image.save(path,"PNG"))return true;
        QMessageBox::warning(this,tr("Export page"),tr("Could not write %1").arg(path));return false;
    }
    // A new combo entry for a page already written to the book; opens it.
    void appendPage(){
        const int n=page->count();
        book->setValue("pages",n+1);
        page->addItem(tr("Page %1").arg(n+1));page->setCurrentIndex(n);refreshStrip();
    }
    static QVariantMap freshPage(int layout,QSize size){
        QVariantMap data;data["layout"]=layout;data["width"]=size.width();data["height"]=size.height();
        return data;
    }
    // Retail AddPageWithDimension / AddCustomPage: a page of the given size
    // at the end of the comic.
    void addPageSized(QSize size){
        if(page->count()>=10000)return;
        writePage();
        putPage(page->count(),freshPage(layoutBox->currentIndex(),size));
        while(thumbs.size()<page->count())thumbs<<QPixmap();
        thumbs<<QPixmap();
        appendPage();
    }
    // Retail AddPageAfterSelectedPage (Ctrl+Insert) and page Paste: insert
    // after the given page and open it.
    void insertPage(int at,const QVariantMap &data){
        if(page->count()>=10000)return;
        writePage();
        const int count=page->count(),where=qBound(0,at,count);
        for(int i=count;i>where;--i)putPage(i,pageData(i-1));
        putPage(where,data);
        while(thumbs.size()<count)thumbs<<QPixmap();
        thumbs.insert(where,QPixmap());
        loading=true;page->addItem(tr("Page %1").arg(count+1));loading=false;
        book->setValue("pages",count+1);
        current=-1;
        if(page->currentIndex()==where)openPage(where);else page->setCurrentIndex(where);
        refreshStrip();
    }
    // Retail "Drop comic page": move one page to another position.
    void movePage(int from,int to){
        const int count=page->count();
        if(from<0 || from>=count || to<0 || to>=count || from==to)return;
        writePage();
        const auto moving=pageData(from);
        if(from<to)for(int i=from;i<to;++i)putPage(i,pageData(i+1));
        else for(int i=from;i>to;--i)putPage(i,pageData(i-1));
        putPage(to,moving);
        while(thumbs.size()<count)thumbs<<QPixmap();
        thumbs.move(from,to);
        current=-1;
        if(page->currentIndex()==to)openPage(to);else page->setCurrentIndex(to);
        refreshStrip();
    }
    // ---- Page view extras: zoom, editor HUD, colour and image drops, plain
    // text paste, page table and Comic Inspector. Their connections use
    // 'extras' as context: it is destroyed before the members they read and
    // before the child widgets whose teardown still emits signals.
    std::unique_ptr<QObject> extras{new QObject};
    QComboBox *zoomBox=nullptr;
    int zoomMode=-1,zoomPercent=100;   // retail SetZoomMode: -1 auto, -2 fit width, -3 fit height
    QLabel *hud=nullptr;
    bool hudShown=true;
    QPointer<QDialog> pageTable;
    QPointer<QTableWidget> pageTableWidget;
    bool pageTableQueued=false;
    QWidget *inspector=nullptr;
    QListWidget *shapeList=nullptr;
    QDoubleSpinBox *posX=nullptr,*posY=nullptr;
    QLabel *pageInfo=nullptr,*fileInfo=nullptr;
    QPushButton *revealFile=nullptr;
    bool inspectorQueued=false,inspectorSyncing=false;
    // Retail CQComicPageEditor::SetZoomMode and OnUpdateAfterZoomSelectionActivated.
    // Fit modes stay active here and refit when the window is resized.
    void applyZoom(){
        const QRectF sheet=scene->sceneRect();
        if(sheet.width()<=0 || sheet.height()<=0)return;
        if(zoomMode==-1){
            view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            view->fitInView(sheet,Qt::KeepAspectRatio);
        }else{
            view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
            const QSize area=view->maximumViewportSize();
            const int bar=view->style()->pixelMetric(QStyle::PM_ScrollBarExtent,nullptr,view);
            qreal scale=zoomPercent/100.0;
            if(zoomMode==-2){
                scale=qMax(1,area.width()-1)/sheet.width();
                if(sheet.height()*scale>area.height())scale=qMax(1,area.width()-bar-1)/sheet.width();
            }else if(zoomMode==-3){
                scale=qMax(1,area.height()-1)/sheet.height();
                if(sheet.width()*scale>area.width())scale=qMax(1,area.height()-bar-1)/sheet.height();
            }
            scale=qBound<qreal>(0.01,scale,10);
            view->resetTransform();view->scale(scale,scale);
        }
        updateHud();
    }
    void chooseZoom(const QString &text){
        bool ok=false;
        const int percent=QString(text).remove('%').trimmed().toInt(&ok);
        if(ok && percent>0 && percent<=1000){zoomMode=0;zoomPercent=percent;}
        else{
            const int row=zoomBox?zoomBox->findText(text):-1;
            const int mode=row>=0?zoomBox->itemData(row).toInt():0;
            zoomMode=mode<0?mode:-1;
            if(row<0 && zoomBox)zoomBox->setCurrentIndex(0);
        }
        applyZoom();view->setFocus();
    }
    // Retail CComicEditorOverlayView: a translucent strip with the zoom and
    // 'N / M' page strings. H (layout mode), Ctrl+H and the page menu's
    // Toggle HUD switch it; the state is the user setting CCEditor\Editor\showHUD.
    void updateHud(){
        if(!hud)return;
        hud->setVisible(hudShown);
        if(modeBar && !hudShown)modeBar->hide();
        if(!hudShown)return;
        const QRect port=view->viewport()->geometry();
        hud->setGeometry(port.left(),port.top(),port.width(),26);
        const int at=page->currentIndex(),count=page->count();
        const QString pages=at>=0 && count>0?QString("%1 / %2").arg(at+1).arg(count):QString();
        hud->setText(QString("%1 %").arg(qRound(view->transform().m11()*100))+"     "+pages);
        hud->raise();
        // Retail mode and type buttons sit on the overlay while a page is shown.
        if(modeBar){
            modeBar->setVisible(current>=0);
            modeBar->adjustSize();modeBar->move(port.left(),port.top()+qMax(0,(26-modeBar->height())/2));
            modeBar->raise();
        }
    }
    void toggleHud(){
        hudShown=!hudShown;
        QSettings().setValue("CCEditor/Editor/showHUD",hudShown);
        updateHud();
    }
    // Retail HandleDropColorOnPageView on empty page space colours the
    // page's background layer.
    void applyPageBackground(){
        if(current<0)return;
        const QColor color=book->value(pageKey(current)+"/background").value<QColor>();
        scene->setBackgroundBrush(color.isValid()?color:QColor(Qt::white));
    }
    // One undoable value in a page's book group (comment, background).
    void setPageValue(int index,const QString &key,const QVariant &value,const QString &label){
        if(index<0 || index>=page->count())return;
        endEdit();
        const QString full=pageKey(index)+"/"+key;
        const QVariant before=book->value(full);
        if(before==value)return;
        auto apply=[this,index,full](const QVariant &v){
            if(index>=page->count())return;
            if(v.isValid())book->setValue(full,v);else book->remove(full);
            if(index==current){applyPageBackground();snapThumb();}
            queuePageTable();
        };
        apply(value);
        history->push(new PageSettingCommand(label,[apply,before]{apply(before);},[apply,value]{apply(value);}));
    }
    // Retail HandleDropColorOnPageView: no modifier sets the background and
    // turns Use Background on, Ctrl the frame colour (Use Frame on), Alt the
    // foreground colour.
    void dropColor(const QColor &color,int id,Qt::KeyboardModifiers mods){
        if(!color.isValid())return;
        if(id<0){setPageValue(current,"background",color,tr("Set background color"));return;}
        const bool alt=mods.testFlag(Qt::AltModifier),ctrl=mods.testFlag(Qt::ControlModifier);
        change(alt?tr("Set foreground color"):ctrl?tr("Set frame color"):tr("Set background color"),[&]{
            for(auto item:lettering()){
                if(item->data(Id).toInt()!=id)continue;
                auto st=item->data(Style).toMap();
                if(alt)st["foreground"]=color;
                else if(ctrl){st["frameColor"]=color;st["useFrame"]=true;}
                else{st["background"]=color;st["useBackground"]=true;}
                item->setData(Style,st);applyStyle(item);
            }
        });
    }
    static QStringList droppedImages(const QMimeData *mime){
        QStringList files;
        if(!mime || !mime->hasUrls())return files;
        for(const QUrl &url:mime->urls()){
            if(!url.isLocalFile())continue;
            const QString file=url.toLocalFile(),suffix=QFileInfo(file).suffix().toLower();
            if(suffix=="png" || suffix=="jpg" || suffix=="jpeg" || suffix=="svg")files<<file;
        }
        return files;
    }
    // Retail CQComicPageScene::dropEvent adds dropped png/jpg/svg files as
    // image shapes. Pages here hold images in panel slots, so the files fill
    // the slot under the drop point and the slots after it.
    void dropImages(const QStringList &files,const QPointF &at){
        endEdit();
        if(current<0)return;
        int slot=-1;
        for(int i=0;i<slotsPerPage();++i)if(bounds(i).contains(at)){slot=i;break;}
        if(slot<0)slot=qMax(0,panel->currentIndex());
        const int first=slot,beforeSel=panel->currentIndex();
        const QStringList beforePanels=panels;
        for(const QString &file:files){
            if(slot>=slotsPerPage() || slot>=panels.size())break;
            const QImage image(file);
            if(image.isNull()){
                QMessageBox::warning(this,tr("Comic Editor"),tr("Could not read %1").arg(QDir::toNativeSeparators(file)));continue;
            }
            const QString id=QString::fromLatin1(QUuid::createUuid().toRfc4122().toHex());
            if(!saveImage(this,id,image))break;
            art->addItem(QFileInfo(file).fileName(),id);
            panels[slot++]=id;
        }
        if(slot==first)return;
        drawPanels();snapThumb();
        if(panel->currentIndex()!=first)panel->setCurrentIndex(first);else selectPanel(first);
        pushPanelChange(tr("Set panel content"),layoutBox->currentIndex(),beforePanels,beforeSel);
        queueInspector();
    }
    bool pageDrop(QEvent *event){
        const auto type=event->type();
        if(type!=QEvent::DragEnter && type!=QEvent::DragMove && type!=QEvent::Drop)return false;
        auto e=static_cast<QDropEvent*>(event);
        const QMimeData *mime=e->mimeData();
        const bool color=mime && mime->hasColor();
        const QStringList files=color?QStringList():droppedImages(mime);
        if(!color && files.isEmpty())return false;
        if(loading || current<0){e->ignore();return true;}
        e->setDropAction(Qt::CopyAction);e->accept();
        if(type!=QEvent::Drop)return true;
        const QPoint pos=e->position().toPoint();
        // Apply after the drag loop has unwound.
        if(color){
            const QColor value=qvariant_cast<QColor>(mime->colorData());
            auto hit=letterAt(view->itemAt(pos));
            const int id=hit?hit->data(Id).toInt():-1;
            const Qt::KeyboardModifiers mods=e->modifiers();
            QTimer::singleShot(0,extras.get(),[this,value,id,mods]{dropColor(value,id,mods);});
        }else{
            const QPointF at=view->mapToScene(pos);
            QTimer::singleShot(0,extras.get(),[this,files,at]{dropImages(files,at);});
        }
        return true;
    }
    // Retail OnPaste: plain text on the system clipboard becomes balloons
    // (ActionPasteUnicodeStringFromPasteboard, "Paste Text"). A blank line
    // starts a new balloon and a second blank line a new page of the same
    // size; line breaks inside a paragraph stay in the balloon. Copying
    // lettering here marks the clipboard so it pastes as objects instead.
    static QString letterMime(){return QStringLiteral("application/x-sfm-comic-letters");}
    void publishLetters(const Letters &copied){
        QStringList texts;
        for(const auto &m:copied)texts<<m.value("text").toString();
        auto mime=new QMimeData;
        mime->setData(letterMime(),QByteArray::number(copied.size()));
        mime->setText(texts.join("\n\n"));
        QGuiApplication::clipboard()->setMimeData(mime);
    }
    bool pasteClipboardText(){
        const QMimeData *mime=QGuiApplication::clipboard()->mimeData();
        if(!mime || mime->hasFormat(letterMime()) || mime->hasColor() || !mime->hasText())return false;
        QString text=mime->text();
        if(text.trimmed().isEmpty())return false;
        text.replace("\r\n","\n");text.replace('\r','\n');
        QList<QStringList> sheets;sheets<<QStringList();
        QStringList paragraph;bool lastBlank=false;
        auto flush=[&]{if(!paragraph.isEmpty()){sheets.last()<<paragraph.join('\n');paragraph.clear();}};
        for(const QString &line:text.split('\n')){
            const bool blank=line.trimmed().isEmpty();
            if(blank){
                flush();
                if(lastBlank && !sheets.last().isEmpty())sheets<<QStringList();
            }else paragraph<<line;
            lastBlank=blank;
        }
        flush();
        if(sheets.last().isEmpty())sheets.removeLast();
        if(sheets.isEmpty())return false;
        for(int n=0;n<sheets.size();++n){
            if(n>0){
                // Continuation pages follow the page pasted on (as splitBalloon).
                const int was=page->count();
                if(was>=10000)break;
                insertPage(current+1,freshPage(layoutBox->currentIndex(),pageSize(current)));
                if(page->count()==was)break;
            }
            const QStringList balloons=sheets[n];
            const bool last=n==sheets.size()-1;
            change(tr("Paste Text"),[&]{
                qreal z=0;
                for(auto item:lettering())z=qMax(z,item->zValue()+1);
                scene->clearSelection();
                const QRectF sheet=scene->sceneRect();
                QPointF at(sheet.left()+60,sheet.top()+60);
                qreal column=0;
                QGraphicsItem *made=nullptr;
                for(const QString &words:balloons){
                    made=letter(words,true,at);made->setZValue(z++);
                    const QRectF r=made->sceneBoundingRect();
                    column=qMax(column,r.width());
                    at.ry()=r.bottom()+30;
                    if(at.y()>sheet.bottom()-120){at=QPointF(at.x()+column+30,sheet.top()+60);column=0;}
                }
                if(made && last)made->setSelected(true);
            });
        }
        // Retail selects the last balloon and enters text mode.
        if(chosen().size()==1)beginEdit();
        return true;
    }
    // Retail CQComicBookEditor: a table of the comic's pages with an editable
    // per-page comment ("Set Comment", page attribute 'comment').
    void queuePageTable(){
        if(!pageTableWidget || pageTableQueued)return;
        pageTableQueued=true;
        QTimer::singleShot(0,extras.get(),[this]{pageTableQueued=false;refreshPageTable();});
    }
    void refreshPageTable(){
        if(!pageTableWidget)return;
        auto table=pageTableWidget.data();
        // Leave an open cell editor alone; its commit queues another refresh.
        if(auto focus=QApplication::focusWidget())if(table->viewport()->isAncestorOf(focus))return;
        QSignalBlocker block(table);
        table->setRowCount(page->count());
        for(int i=0;i<page->count();++i){
            const QSize size=pageSize(i);
            auto name=new QTableWidgetItem(tr("Page %1").arg(i+1));
            name->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
            name->setToolTip(tr("%1 x %2").arg(size.width()).arg(size.height()));
            if(i==page->currentIndex()){QFont font=name->font();font.setBold(true);name->setFont(font);}
            table->setItem(i,0,name);
            auto note=new QTableWidgetItem(book->value(pageKey(i)+"/comment").toString());
            note->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled|Qt::ItemIsEditable);
            table->setItem(i,1,note);
        }
        table->resizeColumnToContents(0);
    }
    void showPageTable(){
        endEdit();
        if(pageTable){pageTable->show();pageTable->raise();pageTable->activateWindow();return;}
        auto dialog=new QDialog(this);dialog->setObjectName("ComicBookEditor");
        dialog->setWindowTitle(tr("Comic Book"));dialog->setAttribute(Qt::WA_DeleteOnClose);
        auto layout=new QVBoxLayout(dialog);
        auto table=new QTableWidget(0,2,dialog);table->setObjectName("PageTable");
        table->setHorizontalHeaderLabels(QStringList()<<tr("Page")<<tr("Comment"));
        table->horizontalHeader()->setStretchLastSection(true);table->verticalHeader()->setVisible(false);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::DoubleClicked|QAbstractItemView::EditKeyPressed|QAbstractItemView::AnyKeyPressed);
        layout->addWidget(table);
        auto hint=new QLabel(tr("Double-click a page name to open it. Edit the Comment column to annotate a page."));
        hint->setWordWrap(true);layout->addWidget(hint);
        pageTable=dialog;pageTableWidget=table;
        connect(table,&QTableWidget::itemChanged,extras.get(),[this](QTableWidgetItem *item){
            if(item->column()!=1)return;
            const int row=item->row();const QString text=item->text();
            QTimer::singleShot(0,extras.get(),[this,row,text]{
                setPageValue(row,"comment",text.isEmpty()?QVariant():QVariant(text),tr("Set Comment"));
                queuePageTable();
            });
        });
        connect(table,&QTableWidget::cellDoubleClicked,extras.get(),[this](int row,int column){if(column==0)goPage(row);});
        refreshPageTable();
        dialog->resize(380,440);dialog->show();
    }
    // Retail CQComicInspectorEditor ("Comic Inspector"), compact: the page
    // inspector's shape list in stacking order (drag to reorder), the
    // position inspector's X/Y ("Set X", "Set Y") and the file inspector's
    // image path with Browse and Show in Explorer, for the current panel slot.
    void queueInspector(){
        if(!inspector || inspectorQueued)return;
        inspectorQueued=true;
        QTimer::singleShot(0,extras.get(),[this]{inspectorQueued=false;refreshInspector();});
    }
    void refreshInspector(){
        if(!inspector || !inspector->isVisible() || current<0)return;
        const QSize size=pageSize(current);
        pageInfo->setText(tr("Page %1 of %2, %3 x %4").arg(current+1).arg(page->count()).arg(size.width()).arg(size.height()));
        const auto all=lettering();
        // Keep the list while a row is being dragged in it.
        if(!(shapeList->hasFocus() && QGuiApplication::mouseButtons()!=Qt::NoButton)){
            QSignalBlocker block(shapeList);
            // Same shapes in the same order: update rows in place so the
            // current row and the range-selection anchor survive.
            bool same=shapeList->count()==all.size();
            for(int i=0;same && i<all.size();++i)same=shapeList->item(i)->data(Qt::UserRole).toInt()==all[i]->data(Id).toInt();
            const int keep=shapeList->currentRow();
            if(!same)shapeList->clear();
            for(int i=0;i<all.size();++i){
                auto item=all[i];
                const QString label=QString("%1  %2: %3").arg(i+1)
                    .arg(item->data(Kind).toBool()?tr("Balloon"):tr("Caption")).arg(item->data(Text).toString().simplified().left(40));
                auto row=same?shapeList->item(i):new QListWidgetItem(label,shapeList);
                if(same)row->setText(label);
                row->setData(Qt::UserRole,item->data(Id));
                row->setSelected(item->isSelected());
            }
            if(!same && keep>=0 && keep<shapeList->count())shapeList->setCurrentRow(keep,QItemSelectionModel::NoUpdate);
        }
        const auto items=chosen();
        const bool single=items.size()==1;
        {
            QSignalBlocker bx(posX),by(posY);
            posX->setEnabled(single);posY->setEnabled(single);
            if(single){posX->setValue(items.first()->pos().x());posY->setValue(items.first()->pos().y());}
        }
        const QString id=panels.value(panel->currentIndex());
        const bool exists=!id.isEmpty() && QFileInfo::exists(imagePath(id));
        fileInfo->setText(id.isEmpty()?tr("(blank)"):QDir::toNativeSeparators(imagePath(id))+(exists?QString():tr(" (missing)")));
        revealFile->setEnabled(exists);
    }
    void reorderShapes(){
        if(!shapeList)return;
        QList<int> ids;
        for(int i=0;i<shapeList->count();++i)ids<<shapeList->item(i)->data(Qt::UserRole).toInt();
        change(tr("Reorder shapes"),[&]{
            const auto all=lettering();
            for(int i=0;i<ids.size();++i)for(auto item:all)if(item->data(Id).toInt()==ids[i])item->setZValue(i);
        });
        queueInspector();
    }
    void buildInspector(QBoxLayout *host,QBoxLayout *tools){
        inspector=new QWidget;inspector->setObjectName("Comic Inspector");inspector->setFixedWidth(250);
        auto box=new QVBoxLayout(inspector);box->setContentsMargins(0,0,0,0);
        auto title=new QLabel(tr("Comic Inspector"));QFont bold=title->font();bold.setBold(true);title->setFont(bold);box->addWidget(title);
        pageInfo=new QLabel;pageInfo->setWordWrap(true);box->addWidget(pageInfo);
        box->addWidget(new QLabel(tr("Shapes, back to front:")));
        shapeList=new QListWidget;shapeList->setObjectName("ShapesList");
        shapeList->setSelectionMode(QAbstractItemView::ExtendedSelection);
        shapeList->setDragDropMode(QAbstractItemView::InternalMove);shapeList->setDefaultDropAction(Qt::MoveAction);
        box->addWidget(shapeList,1);
        auto form=new QFormLayout;box->addLayout(form);
        posX=new QDoubleSpinBox;posY=new QDoubleSpinBox;
        for(auto spin:{posX,posY}){spin->setRange(-100000,100000);spin->setDecimals(1);spin->setKeyboardTracking(false);}
        form->addRow(tr("X:"),posX);form->addRow(tr("Y:"),posY);
        box->addWidget(new QLabel(tr("Panel image:")));
        fileInfo=new QLabel;fileInfo->setWordWrap(true);fileInfo->setTextInteractionFlags(Qt::TextSelectableByMouse);box->addWidget(fileInfo);
        auto files=new QHBoxLayout;box->addLayout(files);
        auto browse=new QPushButton(tr("Browse..."));browse->setAutoDefault(false);files->addWidget(browse);
        revealFile=new QPushButton(tr("Show in Explorer"));revealFile->setAutoDefault(false);files->addWidget(revealFile);
        host->addWidget(inspector);inspector->hide();
        auto toggle=new QPushButton(tr("Comic Inspector"));toggle->setObjectName("ShowComicInspector");
        toggle->setCheckable(true);toggle->setAutoDefault(false);toggle->setFixedWidth(235);
        tools->insertWidget(1,toggle);
        connect(toggle,&QPushButton::toggled,extras.get(),[this](bool on){inspector->setVisible(on);if(on)refreshInspector();});
        connect(browse,&QPushButton::clicked,extras.get(),[this]{importImage();queueInspector();});
        // Opens the artwork folder (user action only).
        connect(revealFile,&QPushButton::clicked,extras.get(),[this]{
            const QString id=panels.value(panel->currentIndex());
            if(!id.isEmpty() && QFileInfo::exists(imagePath(id)))QDesktopServices::openUrl(QUrl::fromLocalFile(directory()));
        });
        connect(shapeList,&QListWidget::itemSelectionChanged,extras.get(),[this]{
            if(inspectorSyncing)return;
            QSet<int> ids;
            for(auto row:shapeList->selectedItems())ids<<row->data(Qt::UserRole).toInt();
            endEdit();
            inspectorSyncing=true;
            for(auto item:lettering())item->setSelected(ids.contains(item->data(Id).toInt()));
            inspectorSyncing=false;
        });
        // Internal moves arrive as rowsMoved, or as insert plus remove; a
        // rebuild clears the list with a model reset, so neither fires then.
        connect(shapeList->model(),&QAbstractItemModel::rowsMoved,extras.get(),[this]{
            QTimer::singleShot(0,extras.get(),[this]{reorderShapes();});
        });
        connect(shapeList->model(),&QAbstractItemModel::rowsRemoved,extras.get(),[this]{
            QTimer::singleShot(0,extras.get(),[this]{reorderShapes();});
        });
        auto place=[this](bool across,double value){
            const auto items=chosen();
            if(items.size()!=1)return;
            const int id=items.first()->data(Id).toInt();
            change(across?tr("Set X"):tr("Set Y"),[&]{
                for(auto item:lettering())if(item->data(Id).toInt()==id){
                    QPointF p=item->pos();
                    if(across)p.setX(value);else p.setY(value);
                    item->setPos(p);
                }
            });
        };
        connect(posX,QOverload<double>::of(&QDoubleSpinBox::valueChanged),extras.get(),[place](double v){place(true,v);});
        connect(posY,QOverload<double>::of(&QDoubleSpinBox::valueChanged),extras.get(),[place](double v){place(false,v);});
    }
    void buildExtras(QBoxLayout *host,QBoxLayout *tools){
        hudShown=QSettings().value("CCEditor/Editor/showHUD",true).toBool();
        hud=new QLabel(view);hud->setObjectName("ComicEditorOverlay");
        hud->setAttribute(Qt::WA_TransparentForMouseEvents);
        hud->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        hud->setStyleSheet("background:rgba(100,100,100,100);color:rgb(39,39,39);padding-right:20px;font-weight:bold;");
        zoomBox=new QComboBox;zoomBox->setObjectName("Zoom");zoomBox->setFixedWidth(235);
        zoomBox->setEditable(true);zoomBox->setInsertPolicy(QComboBox::NoInsert);zoomBox->setToolTip(tr("Zoom (percent or fit mode)"));
        zoomBox->addItem(tr("Auto"),-1);zoomBox->addItem(tr("Fit Width"),-2);zoomBox->addItem(tr("Fit Height"),-3);
        for(int percent:{25,50,75,100,150,200,300,400})zoomBox->addItem(QString::number(percent),0);
        tools->insertWidget(0,zoomBox);
        connect(zoomBox,&QComboBox::textActivated,extras.get(),[this](const QString &text){chooseZoom(text);});
        // A typed percentage not in the list emits no activated signal (NoInsert).
        connect(zoomBox->lineEdit(),&QLineEdit::returnPressed,extras.get(),[this]{chooseZoom(zoomBox->currentText());});
        buildInspector(host,tools);
        // Retail cc_toggleeditoroverlayvisibility: H in layout mode, Ctrl+H always.
        for(bool layoutOnly:{true,false}){
            auto a=new QAction(this);a->setObjectName("ToggleOverlayVisibility");
            a->setShortcut(layoutOnly?QKeySequence(Qt::Key_H):QKeySequence(Qt::CTRL|Qt::Key_H));a->setShortcutContext(Qt::WidgetShortcut);
            connect(a,&QAction::triggered,extras.get(),[this]{toggleHud();});
            view->addAction(a);
            if(layoutOnly)layoutKeys<<a;
        }
        auto relay=new PageDropRelay(extras.get());
        // Viewport resizes (Comic Inspector shown or hidden, scrollbars coming
        // and going) refit the zoom and the HUD as well as dialog resizes do.
        relay->handle=[this](QEvent *e){
            if(e->type()==QEvent::Resize){QTimer::singleShot(0,extras.get(),[this]{applyZoom();});return false;}
            return pageDrop(e);
        };
        view->viewport()->setAcceptDrops(true);view->viewport()->installEventFilter(relay);
        connect(page,QOverload<int>::of(&QComboBox::currentIndexChanged),extras.get(),[this]{updateHud();queuePageTable();queueInspector();});
        connect(strip->model(),&QAbstractItemModel::modelReset,extras.get(),[this]{updateHud();queuePageTable();queueInspector();});
        connect(scene,&QGraphicsScene::selectionChanged,extras.get(),[this]{queueInspector();});
        // Selecting lettering deselects the panel (one selection at a time).
        connect(scene,&QGraphicsScene::selectionChanged,extras.get(),[this]{if(!scene->selectedItems().isEmpty())pickPanel(-1);});
        // Connected balloons follow every move, edit and undo.
        connect(scene,&QGraphicsScene::changed,extras.get(),[this]{queueLinks();});
        buildModeBar();
        connect(history,&QUndoStack::indexChanged,extras.get(),[this]{queueInspector();});
        connect(panel,QOverload<int>::of(&QComboBox::currentIndexChanged),extras.get(),[this]{queueInspector();});
        connect(art,QOverload<int>::of(&QComboBox::activated),extras.get(),[this]{queueInspector();});
        applyZoom();
    }
    // Retail CComicCustomPageDialog (cc_comiccustompagedialog.res, 450x180).
    void customPage(){
        const QSize start=newPageSize();
        QDialog dialog(this);dialog.setWindowTitle(tr("Create page with custom dimensions..."));
        dialog.setFixedSize(450,180);
        QFormLayout form(&dialog);
        QLineEdit width(QString::number(start.width())),height(QString::number(start.height()));
        width.setObjectName("PageWidth");height.setObjectName("PageHeight");
        form.addRow(tr("Page Width:"),&width);form.addRow(tr("Page Height:"),&height);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);form.addRow(&buttons);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        width.selectAll();width.setFocus();
        if(dialog.exec()!=QDialog::Accepted)return;
        // Retail: an empty field means 1920 x 1080; atoi semantics otherwise.
        auto number=[](const QString &text,int fallback){
            if(text.isEmpty())return fallback;
            QRegularExpression lead("^\\s*[+-]?\\d+");auto m=lead.match(text);
            return m.hasMatch()?m.captured(0).trimmed().toInt():0;
        };
        const int w=number(width.text(),1920),h=number(height.text(),1080);
        if(w<64 || h<64 || w>8192 || h>8192){
            QMessageBox::warning(this,tr("Add Custom Page..."),tr("Page sizes must be between 64 and 8192 pixels."));return;
        }
        addPageSized(QSize(w,h));
    }
    // Retail CreateAddPageMenu: fixed sizes, then Add Custom Page....
    void addPageMenu(QMenu *parent){
        auto sizes=parent->addMenu(tr("Add Page"));sizes->setObjectName("CC_Menu_AddPage");
        const QSize presets[]={{1920,1080},{1920,810},{1920,540},{1920,270},{1080,1920},{810,1920},{540,1920},{270,1920},{1920,1920}};
        for(const QSize &size:presets){
            auto a=sizes->addAction(QString("%1 x %2").arg(size.width()).arg(size.height()),this,[this,size]{addPageSized(size);});
            a->setObjectName("AddPageWithDimension");a->setCheckable(true);
        }
        sizes->addSeparator();
        auto custom=sizes->addAction(tr("Add Custom Page..."),this,[this]{customPage();});
        custom->setObjectName("ShowCustomPageDialog");custom->setCheckable(true);
    }
    QAction *newPageAction(QMenu *parent){
        const QSize size=newPageSize();
        auto a=parent->addAction(tr("Add New Page (%1x%2)").arg(size.width()).arg(size.height()),this,[this]{addPage();});
        a->setObjectName("CreateNewPage");
        return a;
    }
    // Retail CreatePageGoMenu ("Go").
    void goMenu(QMenu *parent){
        auto go=parent->addMenu(tr("Go"));go->setObjectName("CC_Menu_GoPage");
        const int at=page->currentIndex(),last=page->count()-1,step=visiblePages();
        auto item=[&](const QString &name,const char *id,int index){
            auto a=go->addAction(name,this,[this,index]{goPage(index);});
            a->setObjectName(id);a->setEnabled(index!=at);
        };
        item(tr("First Page"),"GoFirstPage",0);item(tr("Last Page"),"GoLastPage",last);
        item(tr("Previous Page"),"GoPreviousPage",qMax(0,at-1));item(tr("Next Page"),"GoNextPage",qMin(last,at+1));
        go->addSeparator();
        item(tr("Visible Pages Backward"),"GoVisiblePagesBackward",qMax(0,at-step));
        item(tr("Visible Pages Forward"),"GoVisiblePagesForward",qMin(last,at+step));
        go->addSeparator();
        go->addAction(tr("Selected Page"),this,[this]{goSelectedPage();})->setObjectName("GoSelectedPage");
    }
    void goSelectedPage(){
        if(!strip)return;
        const int row=strip->currentRow();
        if(auto it=strip->item(row))strip->scrollToItem(it);
        goPage(row);
    }
    void stepPages(int direction){
        const int last=page->count()-1;
        goPage(qBound(0,page->currentIndex()+direction*visiblePages(),last));
    }
    // Page transport Edit commands act on whole pages.
    void copyPage(){writePage();comicPageClipboard=pageData(current);}
    void cutPage(){
        if(page->count()<2)return;
        copyPage();
        const int last=page->count()-1;
        for(int i=current;i<last;++i)putPage(i,pageData(i+1));
        book->remove(pageKey(last));book->setValue("pages",last);
        if(current>=0 && current<thumbs.size())thumbs.removeAt(current);
        loading=true;page->removeItem(last);loading=false;
        current=-1;openPage(page->currentIndex());refreshStrip();
    }
    void pastePage(){
        if(comicPageClipboard.isEmpty())return;
        insertPage(current+1,comicPageClipboard);
    }
    // Retail CComicPageTransportView::OnOpenContextMenu.
    void stripMenu(const QPoint &global){
        endEdit();
        QMenu menu(this);
        newPageAction(&menu);
        addPageMenu(&menu);
        menu.addSeparator();
        menu.addAction(tr("Create New Comic"),this,[this]{createComic();})->setObjectName("CreateNewComic");
        menu.addSeparator();
        auto edit=menu.addMenu(tr("Edit"));
        const bool many=page->count()>1;
        edit->addAction(tr("Cut"),this,[this]{cutPage();})->setEnabled(many);
        edit->addAction(tr("Copy"),this,[this]{copyPage();});
        edit->addAction(tr("Paste"),this,[this]{pastePage();})->setEnabled(!comicPageClipboard.isEmpty() && page->count()<10000);
        edit->addAction(tr("Delete"),this,SLOT(deletePage()))->setEnabled(many);
        edit->addSeparator();
        edit->addAction(tr("Select All"))->setEnabled(false);
        for(auto a:edit->actions())if(!a->isSeparator())a->setObjectName(QString(a->text()).remove(' '));
        auto flow=menu.addMenu(tr("Layout"));flow->setObjectName("CC_Menu_Layout");
        const bool vertical=strip && strip->flow()==QListView::TopToBottom;
        auto across=flow->addAction(tr("Horizontal"),this,[this]{setTransportLayout(false);});
        across->setCheckable(true);across->setChecked(!vertical);across->setObjectName("SetLayout");
        auto down=flow->addAction(tr("Vertical"),this,[this]{setTransportLayout(true);});
        down->setCheckable(true);down->setChecked(vertical);down->setObjectName("SetLayout");
        goMenu(&menu);
        menu.addSeparator();
        menu.addAction(tr("Comic Settings"),this,[this]{showComicSettings();})->setObjectName("ShowComicSettingsInMovieMaker");
        menu.exec(global);
    }
    // Comic books: comic.ini, plus comic_<name>.ini for each Create New Comic.
    static QString comicFile(const QString &name){
        return directory()+(name.isEmpty()?QString("/comic.ini"):"/comic_"+name+".ini");
    }
    static QStringList comicNames(){
        QStringList names;
        foreach(const QString &file,QDir(directory()).entryList(QStringList()<<"comic_*.ini",QDir::Files,QDir::Name))
            names<<file.mid(6,file.size()-10);
        return names;
    }
    static bool validComicName(const QString &name){return QRegExp("[A-Za-z0-9 _-]{1,64}").exactMatch(name);}
    void refreshComicBox(){
        if(!comicBox)return;
        QSignalBlocker block(comicBox);
        comicBox->clear();comicBox->addItem(tr("Comic"),QString());
        for(const auto &name:comicNames())comicBox->addItem(name,name);
        comicBox->setCurrentIndex(qMax(0,comicBox->findData(comicName)));
    }
    void switchComic(const QString &name){
        if(name==comicName)return;
        writePage();book->sync();
        if(book->status()!=QSettings::NoError && QMessageBox::warning(this,tr("Comic Editor"),
           tr("Could not save %1. Switch anyway?").arg(book->fileName()),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes){
            refreshComicBox();return;
        }
        book.reset(new QSettings(comicFile(name),QSettings::IniFormat));comicName=name;
        {
            QSettings first(comicFile(QString()),QSettings::IniFormat);
            if(name.isEmpty())first.remove("activeComic");else first.setValue("activeComic",name);
        }
        book->sync();   // pick up activeComic when switching back to comic.ini
        history->clear();thumbs.clear();picked.clear();
        loading=true;page->clear();
        const int count=qBound(1,book->value("pages",1).toInt(),10000);
        for(int i=1;i<=count;++i)page->addItem(tr("Page %1").arg(i));
        page->setCurrentIndex(0);loading=false;
        current=-1;openPage(0);
        setTransportLayout(book->value("transportLayout",0).toInt()==1);
        refreshStrip();refreshComicBox();
    }
    // Retail CreateNewComic / CreateComic ("New Comic Book").
    void createComic(){
        endEdit();
        bool ok=false;
        const QString name=QInputDialog::getText(this,tr("Create New Comic"),tr("Comic name:"),QLineEdit::Normal,QString(),&ok).trimmed();
        if(!ok || name.isEmpty())return;
        if(!validComicName(name)){
            QMessageBox::warning(this,tr("Create New Comic"),tr("Use up to 64 letters, digits, spaces, '_' or '-'."));return;
        }
        if(comicNames().contains(name,Qt::CaseInsensitive)){
            QMessageBox::warning(this,tr("Create New Comic"),tr("A comic named %1 already exists.").arg(name));return;
        }
        if(!QDir().mkpath(directory())){
            QMessageBox::warning(this,tr("Create New Comic"),tr("Could not create %1").arg(directory()));return;
        }
        {
            QSettings fresh(comicFile(name),QSettings::IniFormat);
            fresh.setValue("pages",1);fresh.sync();
        }
        switchComic(name);
    }
    // Retail MakeSelectedObjectsWithSame: match the first-selected object's
    // body width and/or height.
    void makeSame(bool width,bool height,const QString &label){
        const auto items=chosen();
        if(items.size()<2)return;
        change(label,[&]{
            const QRectF head=body(items.first());
            for(int i=1;i<items.size();++i){
                auto st=items[i]->data(Style).toMap();
                if(width)st["boxWidth"]=head.width();
                if(height)st["boxHeight"]=head.height();
                items[i]->setData(Style,st);applyStyle(items[i]);
            }
        });
    }
    // Retail #CC_Menu_Properties opens the balloon element in the Element
    // Viewer. Lettering is not a Dme element here, so its stored attributes
    // are edited in a small property sheet instead.
    void showProperties(){
        endEdit();
        const auto items=chosen();
        if(items.size()!=1)return;
        auto item=items.first();
        const Look l=look(item);const auto st=item->data(Style).toMap();
        QDialog dialog(this);dialog.setWindowTitle(tr("Properties"));
        QFormLayout form(&dialog);
        QLabel kind(item->data(Kind).toBool()?tr("Balloon"):tr("Caption"));form.addRow(tr("Type:"),&kind);
        QDoubleSpinBox x,y;
        for(auto box:{&x,&y}){box->setRange(-100000,100000);box->setDecimals(1);}
        x.setValue(item->pos().x());y.setValue(item->pos().y());
        form.addRow(tr("X:"),&x);form.addRow(tr("Y:"),&y);
        QSpinBox width,height;
        for(auto box:{&width,&height}){box->setRange(0,8192);box->setSpecialValueText(tr("Automatic"));}
        width.setValue(qRound(st.value("boxWidth",0).toReal()));height.setValue(qRound(st.value("boxHeight",0).toReal()));
        form.addRow(tr("Width:"),&width);form.addRow(tr("Height:"),&height);
        QComboBox face;face.setEditable(true);face.addItems(menuFontFaces());face.setCurrentText(l.face);
        form.addRow(tr("Font Face:"),&face);
        QSpinBox size;size.setRange(1,1000);size.setValue(l.size);form.addRow(tr("Font Size:"),&size);
        QCheckBox bold(tr("Bold")),italic(tr("Italic"));bold.setChecked(l.bold);italic.setChecked(l.italic);
        form.addRow(QString(),&bold);form.addRow(QString(),&italic);
        QComboBox hAlign,vAlign;
        hAlign.addItems(QStringList()<<tr("Left")<<tr("Center")<<tr("Right")<<tr("Justify"));
        vAlign.addItems(QStringList()<<tr("Top")<<tr("Middle")<<tr("Bottom"));
        hAlign.setCurrentIndex(qBound(0,st.value("hAlign",0).toInt(),3));vAlign.setCurrentIndex(qBound(0,st.value("vAlign",0).toInt(),2));
        form.addRow(tr("Horizontal:"),&hAlign);form.addRow(tr("Vertical:"),&vAlign);
        QCheckBox useBack(tr("Use Background")),useFrame(tr("Use Frame"));
        useBack.setChecked(l.useBack);useFrame.setChecked(l.useFrame);
        form.addRow(QString(),&useBack);form.addRow(QString(),&useFrame);
        QDoubleSpinBox frame;frame.setRange(0,200);frame.setDecimals(1);frame.setValue(l.frame);
        form.addRow(tr("Frame Size:"),&frame);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);form.addRow(&buttons);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        if(dialog.exec()!=QDialog::Accepted)return;
        const int id=item->data(Id).toInt();
        change(tr("Set attribute value"),[&]{
            QGraphicsItem *target=nullptr;
            for(auto each:lettering())if(each->data(Id).toInt()==id)target=each;
            if(!target)return;
            auto next=target->data(Style).toMap();
            // Only keys the user changed are written, so an unchanged dialog
            // leaves the stored style (and the undo snapshot) as it was.
            auto put=[&](const char *key,const QVariant &value,bool changed){if(changed)next[key]=value;};
            auto box=[&](const char *key,int value){
                if(value==qRound(st.value(key,0).toReal()))return;
                if(value>0)next[key]=value;else next.remove(key);
            };
            box("boxWidth",width.value());box("boxHeight",height.value());
            const QString faceName=face.currentText().trimmed();
            put("fontFace",faceName,!faceName.isEmpty() && faceName!=l.face);
            put("fontSize",size.value(),size.value()!=l.size);
            put("bold",bold.isChecked(),bold.isChecked()!=l.bold);put("italic",italic.isChecked(),italic.isChecked()!=l.italic);
            put("hAlign",hAlign.currentIndex(),hAlign.currentIndex()!=qBound(0,st.value("hAlign",0).toInt(),3));
            put("vAlign",vAlign.currentIndex(),vAlign.currentIndex()!=qBound(0,st.value("vAlign",0).toInt(),2));
            put("useBackground",useBack.isChecked(),useBack.isChecked()!=l.useBack);
            put("useFrame",useFrame.isChecked(),useFrame.isChecked()!=l.useFrame);
            put("frameWidth",frame.value(),qAbs(frame.value()-qRound64(l.frame*10)/10.0)>0.01);
            target->setData(Style,next);applyStyle(target);
            const QPointF was=target->pos();
            // The spin boxes show one decimal: compare with what they showed.
            auto shown=[](qreal v){return qRound64(v*10)/10.0;};
            const qreal nx=qAbs(x.value()-shown(was.x()))>0.01?x.value():was.x();
            const qreal ny=qAbs(y.value()-shown(was.y()))>0.01?y.value():was.y();
            if(nx!=was.x() || ny!=was.y())target->setPos(nx,ny);
        });
    }
    // Lettering in stacking order; panel art uses negative z and is excluded.
    QList<QGraphicsItem*> lettering()const{
        QList<QGraphicsItem*> result;
        foreach(auto item,scene->items(Qt::AscendingOrder))if(item->data(Text).isValid())result<<item;
        return result;
    }
    static QGraphicsItem *letterAt(QGraphicsItem *item){
        while(item && !item->data(Text).isValid())item=item->parentItem();
        return item;
    }
    // Retail #CC_Menu_BringToFront / #CC_Menu_SendToBack ("Bring to front",
    // "Bring to back"). Z values stay non-negative because drawPanels()
    // removes top-level items below zero.
    void arrange(bool front){
        QList<QGraphicsItem*> moving,rest;
        foreach(auto item,lettering())(item->isSelected()?moving:rest)<<item;
        if(moving.isEmpty())return;
        change(front?tr("Bring to front"):tr("Bring to back"),[&]{
            const auto order=front?rest+moving:moving+rest;
            for(int i=0;i<order.size();++i)order[i]->setZValue(i);
        });
    }
    // Retail AlignSelectedObjectsWithMode: everything aligns to the first
    // selected object. "Vertical centers" lines up centre x, as in retail.
    enum AlignMode { EdgeLeft, EdgeRight, EdgeTop, EdgeBottom, EdgeVertical, EdgeHorizontal };
    void align(AlignMode mode,const QString &label){
        const auto items=chosen();
        if(items.size()<2)return;
        change(label,[&]{
            const QRectF head=body(items.first());
            for(int i=1;i<items.size();++i){
                const QRectF r=body(items[i]);
                switch(mode){
                case EdgeLeft:items[i]->moveBy(head.left()-r.left(),0);break;
                case EdgeRight:items[i]->moveBy(head.right()-r.right(),0);break;
                case EdgeTop:items[i]->moveBy(0,head.top()-r.top());break;
                case EdgeBottom:items[i]->moveBy(0,head.bottom()-r.bottom());break;
                case EdgeVertical:items[i]->moveBy(head.center().x()-r.center().x(),0);break;
                case EdgeHorizontal:items[i]->moveBy(0,head.center().y()-r.center().y());break;
                }
            }
        });
    }
    // Retail OnMakeCenteredRow / OnMakeCenteredColumn.
    void centered(bool row){
        const auto items=chosen();
        if(items.size()<2)return;
        change(row?tr("Make centered row"):tr("Make centered column"),[&]{
            const QRectF head=body(items.first());
            qreal edge=row?head.right():head.bottom();
            for(int i=1;i<items.size();++i){
                const QRectF r=body(items[i]);
                if(row)items[i]->moveBy(edge-r.left(),head.center().y()-r.center().y());
                else items[i]->moveBy(head.center().x()-r.center().x(),edge-r.top());
                edge=row?body(items[i]).right():body(items[i]).bottom();
            }
        });
    }
    // Retail Nudge left/right/up/down: Ctrl 30, Shift 10, Alt 1 view pixels.
    bool nudge(QKeyEvent *e){
        int step=0;
        const auto mods=e->modifiers()&(Qt::ControlModifier|Qt::ShiftModifier|Qt::AltModifier);
        if(mods==Qt::ControlModifier)step=30;else if(mods==Qt::ShiftModifier)step=10;else if(mods==Qt::AltModifier)step=1;
        int dx=0,dy=0;QString label;
        switch(e->key()){
        case Qt::Key_Left:dx=-1;label=tr("Nudge left");break;
        case Qt::Key_Right:dx=1;label=tr("Nudge right");break;
        case Qt::Key_Up:dy=-1;label=tr("Nudge up");break;
        case Qt::Key_Down:dy=1;label=tr("Nudge down");break;
        default:return false;
        }
        if(!step || scene->selectedItems().isEmpty())return false;
        const qreal scale=qMax<qreal>(0.01,view->transform().m11());
        change(label,[&]{for(auto item:scene->selectedItems())item->moveBy(dx*step/scale,dy*step/scale);});
        return true;
    }
    QGraphicsItem *letterById(int id)const{
        for(auto item:lettering())if(item->data(Id).toInt()==id)return item;
        return nullptr;
    }
    static qreal topZ(const QList<QGraphicsItem*> &all){
        qreal z=0;
        for(auto item:all)z=qMax(z,item->zValue()+1);
        return z;
    }
    // Retail CDmeComicPage::GetObjectLeft/Right/Up/Down with Cycle: rows keyed
    // by the body's top edge, each row ordered by left edge; Up and Down take
    // the object of the next row nearest in x. No pivot going right gives the
    // last object.
    enum Toward { TowardLeft, TowardRight, TowardUp, TowardDown };
    QGraphicsItem *neighbour(QGraphicsItem *pivot,Toward dir)const{
        QMap<int,QMultiMap<int,QGraphicsItem*>> rows;
        for(auto item:lettering()){const QRectF r=body(item);rows[int(r.top())].insert(int(r.left()),item);}
        QList<QList<QGraphicsItem*>> grid;
        for(auto it=rows.cbegin();it!=rows.cend();++it){
            QList<QGraphicsItem*> row;
            for(auto c=it->cbegin();c!=it->cend();++c)row<<c.value();
            grid<<row;
        }
        if(grid.isEmpty())return nullptr;
        if(!pivot)return dir==TowardRight?grid.last().last():nullptr;
        int r=-1,c=-1;
        for(int i=0;i<grid.size() && r<0;++i){const int k=grid[i].indexOf(pivot);if(k>=0){r=i;c=k;}}
        if(r<0)return nullptr;
        const int rowCount=grid.size(),up=(r+rowCount-1)%rowCount,down=(r+1)%rowCount;
        auto nearest=[&](const QList<QGraphicsItem*> &row){
            const int x=int(body(pivot).left());QGraphicsItem *best=nullptr;
            for(auto item:row)if(!best || qAbs(int(body(item).left())-x)<qAbs(int(body(best).left())-x))best=item;
            return best;
        };
        switch(dir){
        case TowardLeft:return c>0?grid[r][c-1]:grid[up].last();
        case TowardRight:return c+1<grid[r].size()?grid[r][c+1]:grid[down].first();
        case TowardUp:return nearest(grid[up]);
        default:return nearest(grid[down]);
        }
    }
    // Select one letter and type into it with the caret at its start or end
    // (retail SetSelectedObject in text mode, OnMoveToBegin / OnMoveToEnd).
    void editAt(QGraphicsItem *item,bool atEnd){
        if(editing || !item)return;
        scene->clearSelection();item->setSelected(true);beginEdit();
        if(!editing)return;
        QTextCursor caret(editing->document());caret.movePosition(atEnd?QTextCursor::End:QTextCursor::Start);editing->setTextCursor(caret);
    }
    // Run f outside text mode, then type on in the same balloon with the
    // caret or selection where it was.
    void keepTyping(const std::function<void()> &f){
        if(!editing){f();return;}
        const int id=editing->parentItem()->data(Id).toInt();
        const QTextCursor was=editing->textCursor();const int anchor=was.anchor(),caretAt=was.position();
        endEdit();f();
        if(editing)return;
        editAt(letterById(id),true);
        if(!editing)return;
        const int n=qMax(0,editing->document()->characterCount()-1);
        QTextCursor caret(editing->document());caret.setPosition(qMin(anchor,n));caret.setPosition(qMin(caretAt,n),QTextCursor::KeepAnchor);
        editing->setTextCursor(caret);
    }
    // Retail PotentiallyMoveFromTextBox: Left at the start or Right at the end
    // of a balloon's text (no selection) types on in the previous or next object.
    bool crossBalloon(bool forward){
        if(!editing)return false;
        const QTextCursor caret=editing->textCursor();
        if(caret.hasSelection() || (forward?!caret.atEnd():!caret.atStart()))return false;
        auto here=editing->parentItem();
        auto next=neighbour(here,forward?TowardRight:TowardLeft);
        if(!next || next==here)return false;
        const int id=next->data(Id).toInt();
        endEdit();editAt(letterById(id),!forward);
        return true;
    }
    // Retail OnEnter in text mode: an empty balloon is replaced by a new
    // balloon on a new page after this one ("Create new balloon on new page");
    // otherwise the text from the caret (or the selection) moves into a new
    // balloon below ("Split balloon"). Shift+Enter stays a line break.
    void splitBalloon(){
        if(!editing)return;
        auto label=editing.data();auto box=label->parentItem();
        const Letters before=editBefore;
        const bool bubble=box->data(Kind).toBool();
        auto style=box->data(Style).toMap();style.remove("connectedTo");   // the new balloon starts unconnected
        if(label->document()->isEmpty()){
            dropEdit();delete box;record(tr("Create new balloon on new page"),before);
            const int was=page->count();
            insertPage(current+1,freshPage(layoutBox->currentIndex(),pageSize(current)));
            if(page->count()==was)return;
            QGraphicsItem *created=nullptr;
            change(tr("Create new balloon on new page"),[&]{
                // Retail autoPositioning balloonBorderX/Y default 30.
                scene->clearSelection();created=letter(QString(),bubble,QPointF(),style);
                created->setPos(QPointF(30,30)-created->data(Body).toRectF().topLeft());created->setSelected(true);
            });
            editAt(created,true);
            return;
        }
        const QTextCursor caret=label->textCursor();
        const bool hasSelection=caret.hasSelection(),blank=!hasSelection && caret.atEnd();
        QString moved;
        if(!blank){
            QTextCursor cut(label->document());
            cut.setPosition(hasSelection?caret.selectionStart():caret.position());
            if(hasSelection)cut.setPosition(caret.selectionEnd(),QTextCursor::KeepAnchor);
            else cut.movePosition(QTextCursor::End,QTextCursor::KeepAnchor);
            moved=cut.selectedText();
            moved.replace(QChar::ParagraphSeparator,QChar('\n')).replace(QChar::LineSeparator,QChar('\n'));
            cut.removeSelectedText();
        }
        const QString rest=label->toPlainText();
        dropEdit();
        label->clearFocus();label->setPlainText(rest);box->setData(Text,rest);applyStyle(box);
        const QRectF r=body(box),sheet=scene->sceneRect();
        auto created=letter(moved,bubble,QPointF(),style);
        const QRectF local=created->data(Body).toRectF();
        const qreal top=qMax(sheet.top(),qMin(r.bottom()+(bubble?60:24),sheet.bottom()-local.height()));
        created->setPos(QPointF(r.left(),top)-local.topLeft());
        created->setZValue(topZ(lettering()));
        record(tr("Split balloon"),before);
        editAt(created,true);
    }
    // Retail OnDelete / OnGoPreviousPage (Backspace) in text mode on an empty
    // balloon: remove it ("Remove empty balloon") and type on in the object
    // before it. Delete also removes the page this leaves empty (no prompt,
    // as retail) and types on in the last object of the page shown next.
    void removeEmptyBalloon(bool mayDropPage){
        if(!editing)return;
        auto box=editing->parentItem();
        auto prev=neighbour(box,TowardLeft);
        const int prevId=prev && prev!=box?prev->data(Id).toInt():0;
        const Letters before=editBefore;
        dropEdit();delete box;record(tr("Remove empty balloon"),before);
        if(prevId){editAt(letterById(prevId),true);return;}
        if(!mayDropPage || !lettering().isEmpty() || page->count()<2)return;
        // Only a truly empty page goes: no panel art, comment or background.
        for(const QString &id:panels)if(!id.isEmpty())return;
        const QString prefix=pageKey(current)+"/";
        if(!book->value(prefix+"comment").toString().isEmpty() || book->value(prefix+"background").value<QColor>().isValid())return;
        const int last=page->count()-1;
        for(int i=current;i<last;++i)putPage(i,pageData(i+1));
        book->remove(pageKey(last));book->setValue("pages",last);
        loading=true;page->removeItem(last);loading=false;
        if(current>=0 && current<thumbs.size())thumbs.removeAt(current);
        current=-1;openPage(page->currentIndex());refreshStrip();
        editAt(neighbour(nullptr,TowardRight),true);
    }
    // Retail ActionAddNewBalloon(x, y) for Shift+click on empty page space:
    // an empty balloon centred there, typed into at once.
    void addBalloonAt(const QPointF &at){
        if(!balloonsPickable())return;
        QGraphicsItem *created=nullptr;
        change(tr("Add New Balloon"),[&]{
            const qreal z=topZ(lettering());scene->clearSelection();
            created=letter(QString(),true,QPointF());created->setZValue(z);
            created->setPos(at-created->data(Body).toRectF().center());created->setSelected(true);
        });
        editAt(created,true);
    }
    // Retail cc_addnewelement (Insert, Ctrl+N; stock 0x1002eb70): in layout
    // mode, with only balloons selectable, a new balloon at the last mouse
    // press (ActionAddNewBalloon). Before any press: the current panel's centre.
    void addNewElement(){
        if(editing || !balloonsPickable())return;
        const QPointF at=pressSeen && scene->sceneRect().contains(lastPress)?lastPress:bounds(qMax(0,panel->currentIndex())).center();
        addBalloonAt(at);
    }
    // ---- Connected balloons (retail CDmeComicBalloon slots 71/72): a
    // connected balloon's first tail attaches to the balloon it is connected
    // to. The style key "connectedTo" holds that balloon's id; a group with
    // no outside link is drawn as one shape by refreshLinks.
    static int linkOf(const QGraphicsItem *item){return item->data(Style).toMap().value("connectedTo",0).toInt();}
    void setLink(QGraphicsItem *item,int to){
        auto st=item->data(Style).toMap();
        if(to>0 && to!=item->data(Id).toInt())st["connectedTo"]=to;else st.remove("connectedTo");
        item->setData(Style,st);
    }
    QGraphicsItem *linkTarget(const QGraphicsItem *item)const{
        const int id=linkOf(item);
        if(id<=0 || id==item->data(Id).toInt() || !item->data(Kind).toBool())return nullptr;
        auto target=letterById(id);
        return target && target->data(Kind).toBool()?target:nullptr;
    }
    bool reaches(const QGraphicsItem *from,int id)const{
        for(int guard=0;from && guard<10000;++guard){
            if(from->data(Id).toInt()==id)return true;
            from=linkTarget(from);
        }
        return false;
    }
    // The connected group of a balloon: its root first, then outward.
    QList<QGraphicsItem*> chainOf(QGraphicsItem *item)const{
        QGraphicsItem *root=item;QSet<QGraphicsItem*> seen;seen<<root;
        while(auto up=linkTarget(root)){if(seen.contains(up))break;seen<<up;root=up;}
        QList<QGraphicsItem*> chain{root};
        const auto all=lettering();
        for(int i=0;i<chain.size();++i)
            for(auto other:all)if(!chain.contains(other) && linkTarget(other)==chain[i])chain<<other;
        return chain;
    }
    // A band from one body to another, standing in for the connecting tail.
    static QPainterPath bridge(const QRectF &a,const QRectF &b){
        QPainterPath path;
        const QPointF p=a.center(),q=b.center();const qreal length=QLineF(p,q).length();
        if(length<1)return path;
        const qreal half=qBound<qreal>(16,0.3*qMin(a.height(),b.height()),60)/2;
        const QPointF n=QPointF(p.y()-q.y(),q.x()-p.x())/length*half;
        path.moveTo(p+n);path.lineTo(q+n);path.lineTo(q-n);path.lineTo(p-n);path.closeSubpath();
        return path;
    }
    void queueLinks(){
        if(linksQueued)return;
        linksQueued=true;
        QTimer::singleShot(0,extras.get(),[this]{linksQueued=false;refreshLinks();});
    }
    // Retail PaintToCairoContext: a connected group is painted by its root,
    // all frames first, then all backgrounds. Here one shell item per member
    // draws that member's frame and bridge in its own style, below a shell
    // that fills the merged outline; members drop their own frame (Grouped)
    // and connected members their tail (Linked). Only real changes are
    // applied, so the scene settles after one pass.
    void refreshLinks(){
        if(!scene || loading)return;
        const auto all=lettering();
        QHash<QGraphicsItem*,QGraphicsItem*> up;
        for(auto item:all)if(auto target=linkTarget(item))up.insert(item,target);
        // A loop has no root: drop the first link found in it.
        for(auto it=up.begin();it!=up.end();){
            QGraphicsItem *p=it.value();int guard=0;
            while(p && p!=it.key() && guard++<all.size())p=up.value(p,nullptr);
            if(p==it.key())it=up.erase(it);else ++it;
        }
        QHash<QGraphicsItem*,QList<QGraphicsItem*>> groups;
        for(auto it=up.cbegin();it!=up.cend();++it){
            QGraphicsItem *root=it.key();int guard=0;
            while(up.contains(root) && guard++<all.size())root=up.value(root);
            auto &members=groups[root];
            if(members.isEmpty())members<<root;
            members<<it.key();
        }
        for(auto item:all){
            const bool linked=up.contains(item),grouped=linked || groups.contains(item);
            if(item->data(Linked).toBool()!=linked || item->data(Grouped).toBool()!=grouped){
                item->setData(Linked,linked);item->setData(Grouped,grouped);applyStyle(item);
            }
        }
        QHash<int,QGraphicsPathItem*> shells;
        for(auto item:scene->items())
            if(item->data(LinkShell).isValid() && !item->parentItem())shells.insert(item->data(LinkShell).toInt(),static_cast<QGraphicsPathItem*>(item));
        QSet<int> kept;
        // Shells are keyed by the root id (the merged fill) and by minus a
        // member's id (that member's own frame and bridge).
        auto shellFor=[&](int key,const QPainterPath &path,const QPen &pen,const QBrush &brush,qreal z){
            kept<<key;
            auto shell=shells.value(key,nullptr);
            if(!shell){
                shell=scene->addPath(QPainterPath());shell->setData(LinkShell,key);shell->setAcceptedMouseButtons(Qt::NoButton);
                shells.insert(key,shell);
            }
            if(shell->path()!=path)shell->setPath(path);
            if(shell->pen()!=pen)shell->setPen(pen);
            if(shell->brush()!=brush)shell->setBrush(brush);
            if(shell->zValue()!=z)shell->setZValue(z);
        };
        for(auto it=groups.cbegin();it!=groups.cend();++it){
            auto root=it.key();const auto &members=it.value();
            QPainterPath outline;outline.setFillRule(Qt::WindingFill);
            qreal z=root->zValue();
            QList<QPair<QGraphicsItem*,QPainterPath>> frames;
            for(auto m:members){
                QPainterPath own;own.setFillRule(Qt::WindingFill);
                own.addPath(m->mapToScene(static_cast<QGraphicsPathItem*>(m)->path()));
                z=qMin(z,m->zValue());
                if(auto target=up.value(m,nullptr))own.addPath(bridge(body(m),body(target)));
                own=own.simplified();
                outline.addPath(own);frames.append({m,own});
            }
            outline=outline.simplified();
            // Every member's frame in its own style (twice its width: the
            // fills cover the inner half), all below the group's fill.
            for(const auto &f:frames){
                const Look l=look(f.first);
                const QPen pen=l.useFrame && l.frame>0?QPen(l.edge,l.frame*2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin):QPen(Qt::NoPen);
                shellFor(-f.first->data(Id).toInt(),f.second,pen,QBrush(Qt::NoBrush),z-0.6);
            }
            const Look l=look(root);
            const QBrush brush=l.useBack?QBrush(l.back):QBrush(Qt::NoBrush);
            shellFor(root->data(Id).toInt(),outline,QPen(Qt::NoPen),brush,z-0.5);
        }
        for(auto it=shells.cbegin();it!=shells.cend();++it)if(!kept.contains(it.key()))delete it.value();
    }
    // Retail AddConnectedBalloon ("Add connected balloon", slot 348): a new
    // balloon with the selected balloon's look (slot 81), connected to it.
    void addConnectedBalloon(){
        endEdit();
        const auto items=chosen();
        if(items.size()!=1 || !items.first()->data(Kind).toBool())return;
        auto source=items.first();
        const int target=source->data(Id).toInt();
        QVariantMap st=source->data(Style).toMap();
        st.remove("boxWidth");st.remove("boxHeight");st["connectedTo"]=target;
        QGraphicsItem *created=nullptr;
        change(tr("Add connected balloon"),[&]{
            const qreal z=topZ(lettering());scene->clearSelection();
            created=letter(QString(),true,QPointF(),st);created->setZValue(z);
            const QRectF r=body(source),local=created->data(Body).toRectF(),sheet=scene->sceneRect();
            const qreal x=qMax(sheet.left(),qMin(r.left()+r.width()/2,sheet.right()-local.width()));
            const qreal y=qMax(sheet.top(),qMin(r.bottom()+40,sheet.bottom()-local.height()));
            created->setPos(QPointF(x,y)-local.topLeft());created->setSelected(true);
        });
        refreshLinks();
        if(created)editAt(created,true);
    }
    // Retail DisconnectBalloon ("Disconnect balloon", slot 349).
    void disconnectBalloon(){
        const auto items=chosen();
        if(items.size()!=1 || linkOf(items.first())<=0)return;
        restyle(tr("Disconnect balloon"),[](QVariantMap &st,const Look &){st.remove("connectedTo");});
    }
    // Retail ConnectBalloons ("Connect Balloons", slot 350): each selected
    // balloon, in selection order, is connected to the next one. A link that
    // would close a loop is left out.
    void connectBalloons(){
        QList<int> ids;
        for(auto item:chosen())if(item->data(Kind).toBool())ids<<item->data(Id).toInt();
        if(ids.size()<2)return;
        change(tr("Connect Balloons"),[&]{
            for(int i=0;i+1<ids.size();++i){
                auto from=letterById(ids[i]),to=letterById(ids[i+1]);
                if(!from || !to)continue;
                setLink(from,0);
                if(!reaches(to,ids[i]))setLink(from,ids[i+1]);
                applyStyle(from);
            }
        });
        refreshLinks();
    }
    // Retail cc_control_tab / cc_control_shift_tab: step through the
    // selected balloon's connected group, wrapping; typing follows in text mode.
    void stepChain(bool forward){
        const auto items=chosen();
        QGraphicsItem *here=editing?editing->parentItem():items.size()==1?items.first():nullptr;
        if(!here || !here->data(Kind).toBool())return;
        const auto chain=chainOf(here);
        if(chain.size()<2)return;
        const int at=int(chain.indexOf(here)),count=int(chain.size());
        const int id=chain[(at+(forward?1:count-1))%count]->data(Id).toInt();
        if(editing || editorMode==TextMode){if(editing)endEdit();editAt(letterById(id),true);}
        else if(auto next=letterById(id)){scene->clearSelection();next->setSelected(true);}
        if(auto next=letterById(id))view->ensureVisible(next);
    }
    // ---- Comic Settings (retail #CC_Menu_ComicSettings,
    // ShowComicSettingsInMovieMaker: the book's CDmeComicSettings in the
    // Element Viewer). A property sheet edits the book keys: default page
    // size, panelSplitDistance and the default balloon look, which every
    // balloon without its own value for an attribute uses. One undo step.
    void setBookValues(const QVariantMap &values,const QString &label){
        if(values.isEmpty())return;
        QVariantMap before;
        for(auto it=values.cbegin();it!=values.cend();++it)before.insert(it.key(),book->value(it.key()));
        auto apply=[this](const QVariantMap &m){
            for(auto it=m.cbegin();it!=m.cend();++it){if(it.value().isValid())book->setValue(it.key(),it.value());else book->remove(it.key());}
            for(auto item:lettering())applyStyle(item);
            refreshLinks();snapThumb();queueInspector();
        };
        apply(values);
        history->push(new PageSettingCommand(label,[apply,before]{apply(before);},[apply,values]{apply(values);}));
    }
    void showComicSettings(){
        endEdit();
        QDialog dialog(this);dialog.setObjectName("ComicSettings");dialog.setWindowTitle(tr("Comic Settings"));
        QFormLayout form(&dialog);
        const QSize pageAt=newPageSize();
        QSpinBox width,height;
        for(auto box:{&width,&height})box->setRange(64,8192);
        width.setValue(pageAt.width());height.setValue(pageAt.height());
        width.setObjectName("defaultPageWidthInPixel");height.setObjectName("defaultPageHeightInPixel");
        form.addRow(tr("Default Page Width:"),&width);form.addRow(tr("Default Page Height:"),&height);
        QDoubleSpinBox split;split.setRange(0,1000);split.setDecimals(1);split.setValue(splitDistance());
        split.setObjectName("panelSplitDistance");form.addRow(tr("Panel Split Distance:"),&split);
        const QString faceWas=bookDefault("balloonFontFace",QString("Arial")).toString();
        const int sizeWas=qBound(1,bookDefault("balloonFontSize",30).toInt(),1000);
        const bool boldWas=bookDefault("balloonBold",true).toBool(),italicWas=bookDefault("balloonItalic",false).toBool();
        const bool backWas=bookDefault("balloonUseBackground",true).toBool(),frameWas=bookDefault("balloonUseFrame",true).toBool();
        const qreal widthWas=qBound<qreal>(0,bookDefault("balloonFrameWidth",4.0).toReal(),200);
        QComboBox face;face.setEditable(true);face.addItems(menuFontFaces());face.setCurrentText(faceWas);
        form.addRow(tr("Default Balloon Font Face:"),&face);
        QSpinBox size;size.setRange(1,1000);size.setValue(sizeWas);form.addRow(tr("Default Balloon Font Size:"),&size);
        QCheckBox bold(tr("Bold")),italic(tr("Italic")),useBack(tr("Use Background")),useFrame(tr("Use Frame"));
        bold.setChecked(boldWas);italic.setChecked(italicWas);useBack.setChecked(backWas);useFrame.setChecked(frameWas);
        form.addRow(QString(),&bold);form.addRow(QString(),&italic);form.addRow(QString(),&useBack);form.addRow(QString(),&useFrame);
        QDoubleSpinBox frame;frame.setRange(0,200);frame.setDecimals(1);frame.setValue(widthWas);
        form.addRow(tr("Default Balloon Frame Width:"),&frame);
        // Colour swatches: a click picks a colour (Select ... Color dialogs).
        struct Swatch { const char *key; QColor was,now; QPushButton *button; };
        QPushButton backButton,edgeButton,inkButton;
        Swatch swatches[3]={{"balloonBackground",bookDefault("balloonBackground",QColor(Qt::white)).value<QColor>(),QColor(),&backButton},
                            {"balloonFrameColor",bookDefault("balloonFrameColor",QColor(Qt::black)).value<QColor>(),QColor(),&edgeButton},
                            {"balloonForeground",bookDefault("balloonForeground",QColor(Qt::black)).value<QColor>(),QColor(),&inkButton}};
        const QString titles[3]={tr("Select Background Color"),tr("Select Frame Color"),tr("Select Foreground Color")};
        const QString rows[3]={tr("Default Balloon Background:"),tr("Default Balloon Frame Color:"),tr("Default Balloon Foreground:")};
        for(int i=0;i<3;++i){
            auto &sw=swatches[i];sw.now=sw.was;
            auto paint=[&sw]{QPixmap pix(32,14);pix.fill(sw.now);sw.button->setIcon(QIcon(pix));sw.button->setText(sw.now.name(QColor::HexArgb));};
            paint();sw.button->setAutoDefault(false);
            const QString title=titles[i];
            connect(sw.button,&QPushButton::clicked,&dialog,[&sw,paint,title,&dialog]{
                const QColor c=QColorDialog::getColor(sw.now,&dialog,title,QColorDialog::ShowAlphaChannel);
                if(c.isValid()){sw.now=c;paint();}
            });
            form.addRow(rows[i],sw.button);
        }
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);form.addRow(&buttons);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        if(dialog.exec()!=QDialog::Accepted)return;
        // Only changed values are written, so OK alone records nothing.
        QVariantMap next;
        if(width.value()!=pageAt.width())next["pageWidth"]=width.value();
        if(height.value()!=pageAt.height())next["pageHeight"]=height.value();
        if(qAbs(split.value()-qRound64(splitDistance()*10)/10.0)>0.01)next["panelSplitDistance"]=split.value();
        const QString faceNow=face.currentText().trimmed();
        if(!faceNow.isEmpty() && faceNow!=faceWas)next["balloonFontFace"]=faceNow;
        if(size.value()!=sizeWas)next["balloonFontSize"]=size.value();
        if(bold.isChecked()!=boldWas)next["balloonBold"]=bold.isChecked();
        if(italic.isChecked()!=italicWas)next["balloonItalic"]=italic.isChecked();
        if(useBack.isChecked()!=backWas)next["balloonUseBackground"]=useBack.isChecked();
        if(useFrame.isChecked()!=frameWas)next["balloonUseFrame"]=useFrame.isChecked();
        if(qAbs(frame.value()-qRound64(widthWas*10)/10.0)>0.01)next["balloonFrameWidth"]=frame.value();
        for(const auto &sw:swatches)if(sw.now!=sw.was)next[sw.key]=QVariant::fromValue(sw.now);
        setBookValues(next,tr("Change comic settings"));
    }
    // ---- Editor modes (retail CComicEditorPage mode and type buttons).
    QWidget *modeBar=nullptr;
    QToolButton *modeButtons[3]={nullptr,nullptr,nullptr},*typeButtons[2]={nullptr,nullptr};
    void syncModeButtons(){
        if(!modeBar)return;
        const int shown=editing?int(TextMode):editorMode;
        for(int i=0;i<3;++i)if(modeButtons[i]){QSignalBlocker block(modeButtons[i]);modeButtons[i]->setChecked(i==shown);}
        if(typeButtons[0]){QSignalBlocker block(typeButtons[0]);typeButtons[0]->setChecked(pickPanels);}
        if(typeButtons[1]){QSignalBlocker block(typeButtons[1]);typeButtons[1]->setChecked(pickBalloons);}
    }
    // Retail CComicBookController::EnterMode. Text mode types into the single
    // selected balloon when there is one; content mode picks panels only.
    void setMode(int next){
        leaveViewport();
        if(next==TextMode){
            editorMode=TextMode;applySelectability();
            const auto items=chosen();
            if(!editing && items.size()==1)beginEdit();
        }else{
            endEdit();
            if(next==ContentMode)scene->clearSelection();
            editorMode=next;applySelectability();
        }
        syncModeButtons();view->setFocus();
    }
    void setPickTypes(bool panels,bool balloons){
        if(!panels && !balloons){syncModeButtons();return;}   // retail SetEnsureAtLeastOneIsSelected
        pickPanels=panels;pickBalloons=balloons;
        applySelectability();syncModeButtons();view->setFocus();
    }
    void buildModeBar(){
        modeBar=new QWidget(view);modeBar->setObjectName("ComicEditorModes");
        modeBar->setStyleSheet("QToolButton{background:rgba(100,100,100,60);color:rgb(39,39,39);border:none;padding:2px 6px;font-weight:bold;}"
                               "QToolButton:checked{background:rgba(248,139,0,200);color:black;}");
        auto row=new QHBoxLayout(modeBar);row->setContentsMargins(4,1,4,1);row->setSpacing(2);
        const char *modeIds[3]={"ComicLayoutModeButtonID","ComicTextModeButtonID","ComicContentModeButtonID"};
        const QString modeNames[3]={tr("Layout"),tr("Text"),tr("Content")};
        const QString modeTips[3]={tr("Layout Mode"),tr("Text Mode"),tr("Content Mode")};
        for(int i=0;i<3;++i){
            auto b=new QToolButton(modeBar);b->setObjectName(modeIds[i]);b->setText(modeNames[i]);b->setToolTip(modeTips[i]);
            b->setCheckable(true);b->setFocusPolicy(Qt::NoFocus);row->addWidget(b);modeButtons[i]=b;
            connect(b,&QToolButton::clicked,extras.get(),[this,i]{setMode(i);});
        }
        row->addSpacing(12);
        const char *typeIds[2]={"ComicPanelModeButtonID","ComicBalloonModeButtonID"};
        const QString typeNames[2]={tr("Panels"),tr("Balloons")};
        const QString typeTips[2]={tr("Panel Mode: panels can be selected in layout mode"),tr("Balloon Mode: balloons can be selected in layout mode")};
        for(int i=0;i<2;++i){
            auto b=new QToolButton(modeBar);b->setObjectName(typeIds[i]);b->setText(typeNames[i]);b->setToolTip(typeTips[i]);
            b->setCheckable(true);b->setFocusPolicy(Qt::NoFocus);row->addWidget(b);typeButtons[i]=b;
            connect(b,&QToolButton::clicked,extras.get(),[this,i](bool on){
                setPickTypes(i==0?on:pickPanels,i==1?on:pickBalloons);
            });
        }
        syncModeButtons();
    }
    // Retail cc_addemptypanel (Ctrl+P, stock 0x1002ff00 "Add new panel").
    // Panels here are the slots of the page layout, so a new panel is the
    // first slot the next larger layout adds, left empty and selected. A page
    // of six panels has no room. Returns the new slot or -1.
    int addEmptyPanel(bool undoable=true){
        if(editing || loading || current<0)return -1;
        const int was=slotsPerPage(),next=layoutBox->currentIndex()+1;
        // Split or moved panels have no larger layout to grow into.
        if(next>=layoutBox->count() || !cells.isEmpty()){QApplication::beep();return -1;}
        const int beforeLayout=layoutBox->currentIndex(),beforeSel=panel->currentIndex();
        const QStringList beforePanels=panels;
        for(int j=was;j<panelCount(next) && j<panels.size();++j)panels[j].clear();
        shownLayout=-1;                     // this step records the layout change itself
        layoutBox->setCurrentIndex(next);   // changeLayout() redraws the grid
        panel->setCurrentIndex(was);
        if(undoable)pushPanelChange(tr("Add new panel"),beforeLayout,beforePanels,beforeSel);
        return was;
    }
    // One undo step for a panel change on the current page: layout, slot
    // contents (hidden slots included) and the selected panel.
    // beforeCells null: the panel rects did not change.
    // nextFraming: the framing re-keyed to the new slots when contents moved.
    void pushPanelChange(const QString &label,int beforeLayout,const QStringList &beforePanels,int beforeSel,const QList<QRectF> *beforeCells=nullptr,const QVariantList *nextFraming=nullptr){
        const int at=current,afterLayout=layoutBox->currentIndex(),afterSel=panel->currentIndex();
        const QStringList afterPanels=panels;
        const QList<QRectF> afterCells=cells,oldCells=beforeCells?*beforeCells:cells;
        // A slot's framing belongs to the content it was made for: drop it
        // when the content changes (undo brings it back).
        commitFraming();
        const QVariantList beforeFraming=framing;
        if(nextFraming)framing=*nextFraming;
        const QVariantList afterFraming=liveFraming();
        if(nextFraming || framing!=afterFraming){framing=afterFraming;drawPanels();snapThumb();}
        auto apply=[this,at](int l,const QStringList &p,int sel,const QList<QRectF> &c,const QVariantList &f){
            if(current!=at)return;
            panels=p;cells=c;framing=f;loading=true;layoutBox->setCurrentIndex(l);loading=false;shownLayout=-1;changeLayout();
            if(sel>=0 && sel<panel->count())panel->setCurrentIndex(sel);
        };
        history->push(new PageSettingCommand(label,[=]{apply(beforeLayout,beforePanels,beforeSel,oldCells,beforeFraming);},[=]{apply(afterLayout,afterPanels,afterSel,afterCells,afterFraming);}));
    }
    // Retail #CC_Menu_SplitPanel / #CC_Menu_CopySplitPanel (OnSplitPanelMByN,
    // "Split panel m by n" / "Copy split panel m by n"): the panel becomes a
    // columns x rows grid inside its rect, panelSplitDistance apart. Split
    // keeps the content in the first cell; Copy Split fills every cell.
    qreal splitDistance()const{return qBound<qreal>(0,book->value("panelSplitDistance",10.0).toReal(),1000);}
    void splitPanel(int at,int columns,int rows,bool copy){
        endEdit();
        const int n=slotsPerPage();
        if(current<0 || at<0 || at>=n)return;
        const QRectF r=bounds(at);const qreal gap=splitDistance();
        const qreal w=(r.width()-(columns-1)*gap)/columns,h=(r.height()-(rows-1)*gap)/rows;
        if(w<16 || h<16 || n-1+columns*rows>maxPanels){QApplication::beep();return;}
        const int beforeLayout=layoutBox->currentIndex(),beforeSel=panel->currentIndex();
        const QStringList beforePanels=panels;const QList<QRectF> beforeCells=cells;
        commitFraming();
        // Each framing entry moves with its content to the new slot.
        QList<QRectF> next;QStringList content;QVariantList moved;
        for(int i=0;i<n;++i){
            if(i!=at){next<<bounds(i);content<<panels.value(i);moved<<framing.value(i);continue;}
            for(int y=0;y<rows;++y)for(int x=0;x<columns;++x){
                const bool keep=copy || (x==0 && y==0);
                next<<QRectF(r.left()+x*(w+gap),r.top()+y*(h+gap),w,h);
                content<<(keep?panels.value(at):QString());
                moved<<(keep?framing.value(at):QVariant());
            }
        }
        while(content.size()<6)content<<QString();
        cells=next;panels=content;pickedPanel=at;
        shownLayout=-1;changeLayout();
        panel->setCurrentIndex(at);
        pushPanelChange(copy?tr("Copy split panel m by n"):tr("Split panel m by n"),beforeLayout,beforePanels,beforeSel,&beforeCells,&moved);
    }
    // Retail #CC_Menu_RefreshPanel (RefreshContentsOfPanel) re-renders the
    // panel; here its image is read from disk again.
    void refreshPanel(){drawPanels();snapThumb();queueInspector();}
    int clipOfPanel(int at)const{
        const QString id=panels.value(at);
        if(id.isEmpty())return -1;
        for(int i=0;i<s.clips.size();++i)if(s.clips[i].id==id)return i;
        return -1;
    }
    // Retail #CC_Menu_GotoAssociatedTimeInShot: the editor seeks to the start
    // of the shot the panel shows.
    void gotoPanelTime(int at){
        const int clip=clipOfPanel(at);
        if(clip<0 || !owner || owner->openRequested || owner->movie)return;
        owner->seek(s.clips[clip].begin);
    }
    // Retail #CC_Menu_Properties for a panel (the element in the Element
    // Viewer): its rect and image here. Editing the rect frees the panels from
    // the layout grid, as split panels are.
    void panelProperties(int at){
        endEdit();
        if(current<0 || at<0 || at>=slotsPerPage())return;
        const QRectF r=bounds(at);
        QDialog dialog(this);dialog.setObjectName("PanelProperties");dialog.setWindowTitle(tr("Properties"));
        QFormLayout form(&dialog);
        QLabel kind(tr("Panel %1").arg(at+1));form.addRow(tr("Type:"),&kind);
        QDoubleSpinBox x,y,width,height;
        for(auto box:{&x,&y}){box->setRange(-100000,100000);box->setDecimals(1);}
        for(auto box:{&width,&height}){box->setRange(16,100000);box->setDecimals(1);}
        x.setValue(r.x());y.setValue(r.y());width.setValue(r.width());height.setValue(r.height());
        form.addRow(tr("X:"),&x);form.addRow(tr("Y:"),&y);form.addRow(tr("Width:"),&width);form.addRow(tr("Height:"),&height);
        const QString id=panels.value(at);
        QLabel file(id.isEmpty()?tr("(blank)"):QDir::toNativeSeparators(imagePath(id)));file.setWordWrap(true);
        file.setTextInteractionFlags(Qt::TextSelectableByMouse);form.addRow(tr("Image:"),&file);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);form.addRow(&buttons);
        connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
        connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
        if(dialog.exec()!=QDialog::Accepted || current<0 || at>=slotsPerPage())return;
        auto shown=[](qreal v){return qRound64(v*10)/10.0;};
        auto pick=[&](const QDoubleSpinBox &box,qreal was){return qAbs(box.value()-shown(was))>0.01?box.value():was;};
        const QRectF next(pick(x,r.x()),pick(y,r.y()),pick(width,r.width()),pick(height,r.height()));
        if(next==r)return;
        const int beforeLayout=layoutBox->currentIndex(),beforeSel=panel->currentIndex();
        const QStringList beforePanels=panels;const QList<QRectF> beforeCells=cells;
        QList<QRectF> all;
        for(int i=0;i<slotsPerPage();++i)all<<(i==at?next:bounds(i));
        cells=all;shownLayout=-1;changeLayout();
        if(at<panel->count())panel->setCurrentIndex(at);
        pushPanelChange(tr("Set attribute value"),beforeLayout,beforePanels,beforeSel,&beforeCells);
    }
    // Retail #CC_Menu_Panel (stock 0x37b20) for the selected panel.
    void panelMenu(QMenu *parent){
        const int at=pickedPanel;
        const bool one=current>=0 && at>=0 && at<slotsPerPage();
        auto m=parent->addMenu(tr("Panel"));m->setObjectName("CC_Menu_Panel");
        // Retail ResetFOVValue (0x16650): FOV 90 and the default bounds. Here
        // the panel's framing returns to the centred fit.
        auto fov=m->addAction(tr("Reset FOV Value"),this,[this,at]{resetFraming(at);});fov->setObjectName("ResetFOVValueOfPanel");
        fov->setEnabled(one && !frameOf(at).isEmpty());
        for(bool copy:{false,true}){
            auto grid=m->addMenu(copy?tr("Copy Split Panel"):tr("Split Panel"));
            grid->setObjectName(copy?"CC_Menu_CopySplitPanel":"CC_Menu_SplitPanel");
            for(int c=1;c<=4;++c){
                if(c>1)grid->addSeparator();
                for(int r=c==1?2:1;r<=4;++r){
                    auto a=grid->addAction(QString("%1x%2").arg(c).arg(r),this,[this,at,c,r,copy]{splitPanel(at,c,r,copy);});
                    a->setObjectName(copy?"CopySplitPanelMByN":"SplitPanelMByN");a->setEnabled(one);
                }
            }
        }
        m->addSeparator();
        auto go=m->addAction(tr("Go to Associated Time in Shot"),this,[this,at]{gotoPanelTime(at);});
        go->setObjectName("GotoTimeInShot");go->setEnabled(one && clipOfPanel(at)>=0 && owner && !owner->openRequested && !owner->movie);
        m->addAction(tr("Refresh Panel"),this,[this]{refreshPanel();})->setObjectName("RefreshContentsOfPanel");
        m->actions().last()->setEnabled(one);
        m->addSeparator();
        // Retail single edit of a panel edits its outline points; panels here
        // are rectangles, so it stays disabled (see QT_PARITY).
        auto single=m->addAction(tr("Enter Single Edit Mode"));single->setObjectName("EnterSingleEditMode");single->setEnabled(false);
        m->addAction(tr("Properties"),this,[this,at]{panelProperties(at);})->setObjectName("ShowPropertiesInMovieMaker");
        m->actions().last()->setEnabled(one);
    }
    // ---- Retail panel viewport sub-mode (COMIC_VIEWPORT_SUBMODE,
    // CComicViewPortArea). A double-click on a panel in content mode shows
    // the panel's camera with everything outside its cutout dimmed
    // (CCEditor\viewPortPanelCutoutColor) so the framing can be adjusted.
    // Panels here show still shot artwork, so the sub-mode shows the whole
    // image under the panel's cutout: a drag moves the cutout, the wheel
    // zooms it (the retail field of view). Esc, Backspace, Space, a
    // double-click or Exit Viewport Mode return to content mode
    // (OnExitViewPortSubmode). Framing is stored per page slot with the
    // content it was made for; other content in the slot ignores it.
    static constexpr qreal maxFrameZoom=8;
    QWidget *stageView=nullptr;
    int stagePanel=-1;                 // panel slot shown, -1 outside the sub-mode
    QVariantList framing;              // per slot {id,x,y,zoom}
    QVariantList framingBefore;
    bool framingPending=false,stageDragging=false;
    QTimer *framingTimer=nullptr;      // ends a wheel undo step
    QPointF stageGrab,stageGrabCentre;
    QImage stageImage;QString stageImageId;
    QPixmap stageScaled;
    bool inViewport()const{return stagePanel>=0;}
    QVariantMap frameOf(int slot)const{
        const QString id=panels.value(slot);
        const QVariantMap m=framing.value(slot).toMap();
        if(id.isEmpty() || m.value("id").toString()!=id)return QVariantMap();
        return m;
    }
    // framing without the entries made for content no longer in their slot.
    QVariantList liveFraming()const{
        QVariantList live;
        for(int j=0;j<framing.size();++j){const QVariantMap f=frameOf(j);live<<(f.isEmpty()?QVariant():QVariant(f));}
        while(!live.isEmpty() && !live.last().isValid())live.removeLast();
        return live;
    }
    void setFrame(int slot,const QVariantMap &f){
        if(slot<0 || slot>=maxPanels)return;
        while(framing.size()<=slot)framing<<QVariant();
        framing[slot]=f.isEmpty()?QVariant():QVariant(f);
    }
    static qreal frameValue(const QVariantMap &f,const char *key,qreal fallback){
        bool ok=false;const qreal v=f.value(key).toReal(&ok);
        return ok && std::isfinite(v)?v:fallback;
    }
    // The image part a panel of panelSize shows. The default is the centred
    // KeepAspectRatioByExpanding crop; zoom narrows it about its centre.
    static QRectF frameSource(const QVariantMap &f,QSizeF image,QSizeF panelSize){
        if(image.isEmpty() || panelSize.isEmpty())return QRectF();
        const qreal zoom=qBound<qreal>(1,frameValue(f,"zoom",1),maxFrameZoom);
        const qreal scale=qMax(panelSize.width()/image.width(),panelSize.height()/image.height())*zoom;
        const qreal w=qMin(image.width(),panelSize.width()/scale),h=qMin(image.height(),panelSize.height()/scale);
        const qreal cx=qBound(w/2,frameValue(f,"x",0.5)*image.width(),image.width()-w/2);
        const qreal cy=qBound(h/2,frameValue(f,"y",0.5)*image.height(),image.height()-h/2);
        return QRectF(cx-w/2,cy-h/2,w,h);
    }
    QSizeF stagePanelSize()const{return bounds(stagePanel).size()-QSizeF(6,6);}
    // One undo step per drag, wheel run or reset.
    void beginFraming(){if(!framingPending){framingBefore=framing;framingPending=true;}}
    void commitFraming(const QString &label=QString()){
        if(framingTimer)framingTimer->stop();
        if(!framingPending)return;
        framingPending=false;
        const QVariantList before=framingBefore,after=framing;framingBefore.clear();
        drawPanels();snapThumb();
        if(before==after || current<0)return;
        const int at=current;
        auto apply=[this,at](const QVariantList &f){
            if(current!=at)return;
            framing=f;drawPanels();snapThumb();
            if(stageView)stageView->update();
        };
        history->push(new PageSettingCommand(label.isEmpty()?tr("Adjust panel framing"):label,[=]{apply(before);},[=]{apply(after);}));
    }
    // Ends a viewport drag (or wheel run) as its own undo step, so an undo
    // or redo during the drag cannot interleave with it.
    void endStageDrag(){
        if(stageDragging){stageDragging=false;if(stageView)stageView->unsetCursor();}
        commitFraming();
    }
    void resetFraming(int at){
        endEdit();
        if(current<0 || at<0 || at>=slotsPerPage() || frameOf(at).isEmpty())return;
        commitFraming();beginFraming();setFrame(at,QVariantMap());
        if(stageView)stageView->update();
        commitFraming(tr("Reset FOV of panel"));
    }
    void enterViewport(int slot){
        endEdit();
        if(inViewport() || current<0 || slot<0 || slot>=slotsPerPage())return;
        const QString id=panels.value(slot);
        QImage image=id.isEmpty()?QImage():QImage(imagePath(id));
        if(image.isNull()){QApplication::beep();return;}   // no content to frame
        if(editorMode!=ContentMode)setMode(ContentMode);
        pickPanel(slot);
        stageImage=image;stageImageId=id;stageScaled=QPixmap();
        stagePanel=slot;
        if(!stageView)buildStage();
        view->hide();stageView->show();stageView->setFocus();stageView->update();
    }
    // Retail OnExitViewPortSubmode: back to content mode, the panel selected.
    void leaveViewport(){
        if(!inViewport())return;
        endStageDrag();
        const int slot=stagePanel;
        stagePanel=-1;stageImage=QImage();stageImageId.clear();stageScaled=QPixmap();
        if(stageView){if(stageView->hasFocus())view->setFocus();stageView->hide();}
        view->show();
        editorMode=ContentMode;applySelectability();
        pickPanel(slot<slotsPerPage()?slot:-1);
        syncModeButtons();view->setFocus();
    }
    void buildStage(){
        stageView=new QWidget;stageView->setObjectName("ComicViewPort");
        stageView->setFocusPolicy(Qt::StrongFocus);stageView->setMouseTracking(false);
        stageView->setMinimumSize(64,64);stageView->hide();
        stage->insertWidget(stage->indexOf(view)+1,stageView,1);
        stageView->installEventFilter(this);
        framingTimer=new QTimer(stageView);framingTimer->setSingleShot(true);framingTimer->setInterval(500);
        connect(framingTimer,&QTimer::timeout,extras.get(),[this]{commitFraming();});
    }
    // The shown image rect inside the stage (fitted, centred).
    QRectF stageImageRect()const{
        if(!stageView || stageImage.isNull())return QRectF();
        const QSizeF fit=QSizeF(stageImage.size()).scaled(QSizeF(stageView->size())-QSizeF(16,16),Qt::KeepAspectRatio);
        return QRectF(QPointF((stageView->width()-fit.width())/2,(stageView->height()-fit.height())/2),fit);
    }
    QRectF stageCutout()const{
        const QRectF shown=stageImageRect();
        if(shown.isEmpty())return QRectF();
        const QRectF src=frameSource(frameOf(stagePanel),stageImage.size(),stagePanelSize());
        const qreal k=shown.width()/stageImage.width();
        return QRectF(shown.left()+src.left()*k,shown.top()+src.top()*k,src.width()*k,src.height()*k);
    }
    // The frame being edited with its defaults filled in.
    QVariantMap stageFrame()const{
        QVariantMap f=frameOf(stagePanel);
        const QRectF src=frameSource(f,stageImage.size(),stagePanelSize());
        f["id"]=panels.value(stagePanel);
        f["x"]=src.center().x()/qMax(1,stageImage.width());f["y"]=src.center().y()/qMax(1,stageImage.height());
        f["zoom"]=qBound<qreal>(1,frameValue(f,"zoom",1),maxFrameZoom);
        return f;
    }
    // The slot left the page or took other content (undo, layout change):
    // leave the sub-mode.
    bool stageValid(){
        if(!inViewport())return false;
        if(stagePanel>=slotsPerPage() || panels.value(stagePanel)!=stageImageId){
            QTimer::singleShot(0,extras.get(),[this]{if(inViewport() && (stagePanel>=slotsPerPage() || panels.value(stagePanel)!=stageImageId))leaveViewport();});
            return false;
        }
        return true;
    }
    void paintStage(){
        QPainter p(stageView);
        p.fillRect(stageView->rect(),QColor(48,48,48));
        if(!stageValid())return;
        const QRectF shown=stageImageRect();
        if(shown.isEmpty())return;
        if(stageScaled.size()!=shown.size().toSize())
            stageScaled=QPixmap::fromImage(stageImage.scaled(shown.size().toSize(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation));
        p.drawPixmap(shown.topLeft(),stageScaled);
        // Retail PaintBackground: four rects around the cutout.
        const QRectF cut=stageCutout();
        const QColor dim=bookDefault("viewPortPanelCutoutColor",QColor(100,100,100,100)).value<QColor>();
        QPainterPath outside;outside.addRect(QRectF(stageView->rect()));
        QPainterPath inside;inside.addRect(cut);
        p.fillPath(outside.subtracted(inside),dim);
    }
    void stageMenu(const QPoint &global){
        QMenu menu(this);menu.setObjectName("CC_ContextMenu_ComicViewPortArea");
        menu.addAction(tr("Exit Viewport Mode"),this,[this]{leaveViewport();})->setObjectName("OnExitViewPortSubmode");
        // x64: the panel's Reset FOV Value here too.
        menu.addSeparator();
        auto fov=menu.addAction(tr("Reset FOV Value"),this,[this]{resetFraming(stagePanel);});
        fov->setObjectName("ResetFOVValueOfPanel");fov->setEnabled(!frameOf(stagePanel).isEmpty());
        menu.exec(global);
    }
    bool stageEvent(QEvent *event){
        switch(event->type()){
        case QEvent::Paint:paintStage();return true;
        case QEvent::Resize:stageScaled=QPixmap();return false;
        case QEvent::KeyPress:{
            auto k=static_cast<QKeyEvent*>(event);
            const auto mods=k->modifiers()&~Qt::KeypadModifier;
            // Retail cc_exitviewportmode: Escape, Backspace and Space.
            if(mods==Qt::NoModifier && (k->key()==Qt::Key_Escape || k->key()==Qt::Key_Backspace || k->key()==Qt::Key_Space)){
                leaveViewport();return true;
            }
            return false;
        }
        case QEvent::MouseButtonPress:{
            auto e=static_cast<QMouseEvent*>(event);
            stageView->setFocus();
            if(e->button()!=Qt::LeftButton)return false;   // the right button opens the menu
            if(!stageValid())return true;
            commitFraming();beginFraming();
            stageDragging=true;stageGrab=e->position();
            const auto f=stageFrame();stageGrabCentre=QPointF(f.value("x").toReal(),f.value("y").toReal());
            stageView->setCursor(Qt::ClosedHandCursor);
            return true;
        }
        case QEvent::MouseMove:{
            auto e=static_cast<QMouseEvent*>(event);
            if(!stageDragging || !(e->buttons()&Qt::LeftButton) || !stageValid())return true;
            const QRectF shown=stageImageRect();
            if(shown.isEmpty())return true;
            const QPointF d=e->position()-stageGrab;
            auto f=stageFrame();
            f["x"]=stageGrabCentre.x()+d.x()/shown.width();f["y"]=stageGrabCentre.y()+d.y()/shown.height();
            // Store the clamped centre, so a later zoom starts from what is shown.
            const QRectF src=frameSource(f,stageImage.size(),stagePanelSize());
            f["x"]=src.center().x()/stageImage.width();f["y"]=src.center().y()/stageImage.height();
            setFrame(stagePanel,f);stageView->update();
            return true;
        }
        case QEvent::MouseButtonRelease:{
            auto e=static_cast<QMouseEvent*>(event);
            if(e->button()==Qt::LeftButton && stageDragging){
                stageDragging=false;stageView->unsetCursor();commitFraming();
            }
            return e->button()==Qt::LeftButton;
        }
        // Retail OnMouseDoublePressed leaves the sub-mode.
        case QEvent::MouseButtonDblClick:
            if(static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton){stageDragging=false;stageView->unsetCursor();leaveViewport();}
            return true;
        case QEvent::Wheel:{
            auto w=static_cast<QWheelEvent*>(event);
            if(stageDragging || !stageValid())return true;
            const int delta=w->angleDelta().y();
            if(!delta)return true;
            beginFraming();
            auto f=stageFrame();
            f["zoom"]=qBound<qreal>(1,frameValue(f,"zoom",1)*std::pow(1.1,delta/120.0),maxFrameZoom);
            const QRectF src=frameSource(f,stageImage.size(),stagePanelSize());
            f["x"]=src.center().x()/stageImage.width();f["y"]=src.center().y()/stageImage.height();
            // The default framing is stored as none.
            if(qFuzzyCompare(f.value("zoom").toReal(),1.0) && qAbs(f.value("x").toReal()-0.5)<1e-6 && qAbs(f.value("y").toReal()-0.5)<1e-6)
                setFrame(stagePanel,QVariantMap());
            else setFrame(stagePanel,f);
            stageView->update();framingTimer->start();
            return true;
        }
        case QEvent::ContextMenu:
            if(!stageDragging && stageValid())stageMenu(static_cast<QContextMenuEvent*>(event)->globalPos());
            return true;
        case QEvent::FocusOut:
            if(stageDragging && QApplication::mouseButtons()==Qt::NoButton){stageDragging=false;stageView->unsetCursor();commitFraming();}
            return false;
        default:return false;
        }
    }
    // Retail ComicSelectContentForPanelDialog: a shot of the sequence.
    QString pickShot(){
        const auto order=shots();
        if(order.isEmpty()){QApplication::beep();return QString();}
        // Unattended runs take the shot under the playhead (else the first
        // shot) instead of leaving the picker open.
        if(unattended()){
            for(int i:order)if(s.clips[i].begin<=s.frame && s.frame<s.clips[i].end)return s.clips[i].id;
            return s.clips[order.first()].id;
        }
        QDialog dialog(this);dialog.setObjectName("ComicSelectContentForPanelDialog");
        dialog.setWindowTitle(tr("Select Content For Panel"));
        QVBoxLayout layout(&dialog);QListWidget list;layout.addWidget(&list);
        for(int i:order){auto it=new QListWidgetItem(s.clips[i].name,&list);it->setData(Qt::UserRole,s.clips[i].id);}
        list.setCurrentRow(0);
        QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);layout.addWidget(&buttons);
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
        connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        connect(&list,&QListWidget::itemActivated,&dialog,&QDialog::accept);
        if(!dialog.exec() || !list.currentItem())return QString();
        return list.currentItem()->data(Qt::UserRole).toString();
    }
    // Retail #CC_Menu_SelectContentFromSequenceForPanel ("Replace panel with
    // selected content") for the selected panel.
    void selectContentForPanel(){
        endEdit();
        const int at=pickedPanel;
        if(current<0 || at<0 || at>=slotsPerPage())return;
        const QString id=pickShot();
        if(id.isEmpty() || editing || loading || current<0 || at>=slotsPerPage() || panels.value(at)==id)return;
        const int beforeLayout=layoutBox->currentIndex(),beforeSel=panel->currentIndex();
        const QStringList beforePanels=panels;
        while(panels.size()<=at)panels<<QString();
        panels[at]=id;drawPanels();snapThumb();
        if(panel->currentIndex()==at)selectPanel(at);else panel->setCurrentIndex(at);
        pushPanelChange(tr("Replace panel with selected content"),beforeLayout,beforePanels,beforeSel);
        queueInspector();
    }
    // Retail cc_addpanelfromsequenceforpage (Ctrl+Shift+P, stock 0x1002fda0):
    // ComicSelectContentForPanelDialog picks a shot of the sequence for a new
    // panel. On a full page the shot goes into the current panel instead
    // (one undo step either way, so a replaced shot comes back on Ctrl+Z).
    void addPanelFromSequence(){
        if(editing || loading)return;
        const QString id=pickShot();
        if(id.isEmpty() || editing || loading || current<0)return;
        const int beforeLayout=layoutBox->currentIndex(),beforeSel=panel->currentIndex();
        const QStringList beforePanels=panels;
        const bool room=cells.isEmpty() && layoutBox->currentIndex()+1<layoutBox->count();
        int slot=room?addEmptyPanel(false):panel->currentIndex();
        if(slot<0 || slot>=panels.size())return;
        panels[slot]=id;drawPanels();snapThumb();
        if(panel->currentIndex()==slot)selectPanel(slot);else panel->setCurrentIndex(slot);
        if(panels!=beforePanels || layoutBox->currentIndex()!=beforeLayout)
            pushPanelChange(room?tr("Add new panel"):tr("Set panel content"),beforeLayout,beforePanels,beforeSel);
    }
    // Retail cc_tab / cc_shift_tab (stock 0x10034100 / 0x10034270): in text
    // mode select the next or previous balloon on the page, wrapping, and
    // type on in it. In layout mode both enter text mode on the single
    // selected balloon, or the page's first one.
    void tabBalloon(bool forward){
        const auto all=lettering();
        QGraphicsItem *here=editing?editing->parentItem():nullptr,*target=nullptr;
        if(editing){
            const int at=all.indexOf(here);
            if(at>=0)target=all.value(forward?(at+1)%all.size():(at+all.size()-1)%all.size());
            if(target==here)return;
        }else{
            const auto items=chosen();
            target=items.size()==1?items.first():all.value(0);
        }
        if(!target)return;
        const int id=target->data(Id).toInt();
        endEdit();editAt(letterById(id),true);
        if(editing)view->ensureVisible(editing->parentItem());
    }
    // Retail cc_chyclethroughtemplates (Ctrl+U, stock 0x10030950): the single
    // selected balloon takes the next template, in layout or text mode.
    void cycleTemplate(){
        if(!editing && chosen().size()!=1)return;
        keepTyping([this]{
            restyle(tr("Cycle through balloon template"),[](QVariantMap &st,const Look &){
                st["template"]=(qBound(0,st.value("template",0).toInt(),balloonTemplates-1)+1)%balloonTemplates;
            });
        });
    }
    // Retail "Photoshop" copy drag (Ctrl+Shift, first move: OnCopy and
    // OnPasteAt). The copies keep the originals' place and stacking while
    // the originals, raised to the top, follow the mouse: the same result as
    // dragging fresh copies.
    void duplicateForDrag(){
        copyMade=true;
        if(auto hit=letterById(copyHit))hit->setSelected(true);
        const auto items=chosen();
        if(items.isEmpty())return;
        copyText();
        qreal z=topZ(lettering());
        QHash<int,int> copyOf;   // moving original id -> the copy left in its place
        for(auto item:items){
            auto copy=letter(item->data(Text).toString(),item->data(Kind).toBool(),item->pos(),item->data(Style).toMap());
            copy->setZValue(item->zValue());
            copyOf.insert(item->data(Id).toInt(),copy->data(Id).toInt());
        }
        for(auto item:items)item->setZValue(z++);
        // The copies stand in for the originals: links to a moving balloon go
        // to its copy, and the moving set keeps only its links among itself.
        for(auto other:lettering()){
            const int to=linkOf(other);
            if(to<=0)continue;
            if(copyOf.contains(other->data(Id).toInt())){if(!copyOf.contains(to))setLink(other,0);}
            else if(copyOf.contains(to))setLink(other,copyOf.value(to));
        }
    }
    // Set a letter's body through its stored box size (retail
    // ResizeBoundingBox*): the width wraps the text, the height never cuts it.
    // Without height only the width changes, about the vertical centre.
    void setBodyRect(QGraphicsItem *item,const QRectF &rect,bool height=true){
        auto st=item->data(Style).toMap();
        st["boxWidth"]=qBound(60,qRound(rect.width()),8192);
        if(height)st["boxHeight"]=qBound(1,qRound(rect.height()),8192);
        item->setData(Style,st);applyStyle(item);
        const QRectF now=item->data(Body).toRectF();
        item->setPos(height?rect.topLeft()-now.topLeft():QPointF(rect.left()-now.left(),rect.center().y()-now.center().y()));
    }
    static QRectF scaledAbout(const QRectF &r,const QPointF &o,qreal sx,qreal sy){
        return QRectF(QPointF(o.x()+(r.left()-o.x())*sx,o.y()+(r.top()-o.y())*sy),QSizeF(r.width()*sx,r.height()*sy));
    }
    void fontBy(QGraphicsItem *item,int delta){
        auto st=item->data(Style).toMap();st["fontSize"]=qBound(1,look(item).size-delta,1000);
        item->setData(Style,st);applyStyle(item);
    }
    // One wheel or Ctrl+=/- step on the single selected object, staying in
    // text mode. Steps under one label within 1.5 s share an undo entry
    // (retail UndoChainMouseWheel*).
    void chainStep(const QString &label,const std::function<void(QGraphicsItem*)> &f){
        const auto items=chosen();
        if(items.size()!=1)return;
        const int id=items.first()->data(Id).toInt();
        keepTyping([&]{
            auto item=letterById(id);
            if(!item)return;
            const auto before=snapshot();f(item);
            const int at=history->index();
            auto top=at>0 && at==history->count()?dynamic_cast<const LetterCommand*>(history->command(at-1)):nullptr;
            if(top && top==wheelTop && wheelId==id && top->text()==label && wheelClock.isValid() && wheelClock.elapsed()<1500){
                const auto after=snapshot();
                if(after!=before){const_cast<LetterCommand*>(top)->after=after;snapThumb();}
            }else{
                const int was=history->index();
                record(label,before);
                // Only a command this step pushed may be extended later.
                wheelTop=history->index()!=was && history->index()>0?history->command(history->index()-1):nullptr;
                wheelId=wheelTop?id:0;
            }
            wheelClock.restart();
        });
    }
    // Retail CDmeComicBalloon::ProcessMouseWheeled. delta is vgui's: +1 per
    // notch away from the user, which shrinks (OnGrowSelection sends -1).
    bool wheelEdit(int delta,Qt::KeyboardModifiers mods){
        if(chosen().size()!=1 || !delta)return false;
        const qreal factor=qMax<qreal>(0.05,(100.0-delta)/100.0);
        auto font=[this,delta](QGraphicsItem *item){fontBy(item,delta);};
        auto box=[this,factor](bool both){
            return [this,factor,both](QGraphicsItem *item){const QRectF r=body(item);setBodyRect(item,scaledAbout(r,r.center(),factor,both?factor:1),both);};
        };
        if(editing){
            if(mods==Qt::NoModifier || mods==Qt::ControlModifier){chainStep(tr("Set Font Size"),font);return true;}
            if(mods==Qt::ShiftModifier){chainStep(tr("Resize Textbox"),box(false));return true;}
            return false;
        }
        if(mods==Qt::AltModifier){
            chainStep(tr("Set Framewidth"),[this,delta](QGraphicsItem *item){
                auto st=item->data(Style).toMap();st["frameWidth"]=qBound<qreal>(0,look(item).frame-delta,200);
                item->setData(Style,st);applyStyle(item);
            });
            return true;
        }
        if(mods==Qt::ShiftModifier){chainStep(tr("Resize Text Box"),box(false));return true;}
        if(mods==Qt::ControlModifier){chainStep(tr("Set Font Size"),font);return true;}
        if(mods==Qt::NoModifier){chainStep(tr("Resize Bounding Box"),box(true));return true;}
        return false;
    }
    // Retail cc_growselection (Ctrl+=, Ctrl+keypad +) and cc_shrinkselection
    // (Ctrl+-): OnMouseWheeled(-1 / +1) with Ctrl held, a font size step.
    bool growKey(int key,Qt::KeyboardModifiers mods){
        if(mods!=Qt::ControlModifier)return false;
        int delta=0;
        if(key==Qt::Key_Equal || key==Qt::Key_Plus)delta=-1;
        else if(key==Qt::Key_Minus)delta=1;
        else return false;
        if(chosen().size()!=1)return false;
        chainStep(delta<0?tr("Grow selection"):tr("Shrink selection"),[this,delta](QGraphicsItem *item){fontBy(item,delta);});
        return true;
    }
    // Selection box with corner knobs (retail CComicSelectionBox).
    QRectF selectionBox()const{
        QRectF box;
        for(auto item:chosen())box=box.isNull()?body(item):box.united(body(item));
        return box;
    }
    QRect handleRect(int corner)const{
        const QRect v=view->mapFromScene(selectionBox()).boundingRect();
        const QPoint at=corner==0?v.topLeft():corner==1?v.topRight():corner==2?v.bottomRight():v.bottomLeft();
        return QRect(at-QPoint(4,4),QSize(9,9));
    }
    int cornerAt(const QPoint &p)const{
        if(editing || chosen().isEmpty())return -1;
        for(int i=0;i<4;++i)if(handleRect(i).adjusted(-2,-2,2,2).contains(p))return i;
        return -1;
    }
    void paintHandles(){
        if(!handles || editing || chosen().isEmpty())return;
        QPainter p(handles.data());
        p.setPen(QPen(QColor(0,120,215),1,Qt::DashLine));p.setBrush(Qt::NoBrush);
        p.drawRect(view->mapFromScene(selectionBox()).boundingRect());
        p.setPen(QPen(Qt::black,1));p.setBrush(Qt::white);
        for(int i=0;i<4;++i)p.drawRect(handleRect(i).adjusted(0,0,-1,-1));
    }
    // Retail corner drag: every selected object scales about the opposite
    // corner, Shift held at the start keeps the aspect, Ctrl scales about the
    // centre; one "Resize Bounding Box" step on release.
    void beginResize(int corner,Qt::KeyboardModifiers mods){
        resizeCorner=corner;resizeBox=selectionBox();
        resizeKeep=mods.testFlag(Qt::ShiftModifier);resizeCentre=mods.testFlag(Qt::ControlModifier);
        resizeBefore=snapshot();resizeStart.clear();
        for(auto item:chosen())resizeStart<<qMakePair(item->data(Id).toInt(),body(item));
    }
    void resizeTo(const QPointF &at){
        const QRectF b=resizeBox;
        const QPointF corners[4]={b.topLeft(),b.topRight(),b.bottomRight(),b.bottomLeft()};
        const QPointF c=corners[resizeCorner],o=resizeCentre?b.center():corners[(resizeCorner+2)%4];
        auto ratio=[](qreal now,qreal from,qreal origin){return qAbs(from-origin)<1e-6?1.0:(now-origin)/(from-origin);};
        qreal sx=ratio(at.x(),c.x(),o.x()),sy=ratio(at.y(),c.y(),o.y());
        if(resizeKeep)sx=sy=qMax(sx,sy);
        sx=qBound<qreal>(0.05,sx,50);sy=qBound<qreal>(0.05,sy,50);
        for(const auto &start:resizeStart)if(auto item=letterById(start.first))setBodyRect(item,scaledAbout(start.second,o,sx,sy));
        if(handles)handles->update();
    }
    // Retail CQComicTextItem::contextMenuEvent ("Text Menu") while typing.
    // Lettering stores one format per balloon, so the format items apply to
    // the whole balloon rather than the selected characters.
    void textMenu(const QPoint &global){
        if(!editing)return;
        QMenu menu(tr("Text Menu"),this);
        auto onCaret=[this](std::function<void(QTextCursor&)> f){
            return [this,f]{if(!editing)return;QTextCursor c=editing->textCursor();f(c);editing->setTextCursor(c);};
        };
        auto copy=[](const QTextCursor &c){
            QString text=c.selectedText();
            text.replace(QChar::ParagraphSeparator,QChar('\n')).replace(QChar::LineSeparator,QChar('\n'));
            if(!text.isEmpty())QGuiApplication::clipboard()->setText(text);
        };
        auto edit=menu.addMenu(tr("Edit"));
        edit->addAction(tr("Undo"),this,onCaret([this](QTextCursor &c){editing->document()->undo(&c);}));
        edit->addAction(tr("Redo"),this,onCaret([this](QTextCursor &c){editing->document()->redo(&c);}));
        edit->addSeparator();
        edit->addAction(tr("Cut"),this,onCaret([copy](QTextCursor &c){copy(c);c.removeSelectedText();}));
        edit->addAction(tr("Copy"),this,onCaret([copy](QTextCursor &c){copy(c);}));
        edit->addAction(tr("Paste"),this,onCaret([](QTextCursor &c){c.insertText(QGuiApplication::clipboard()->text());}));
        edit->addAction(tr("Delete"),this,onCaret([](QTextCursor &c){if(c.hasSelection())c.removeSelectedText();else c.deleteChar();}));
        edit->addSeparator();
        edit->addAction(tr("Select All"),this,onCaret([](QTextCursor &c){c.select(QTextCursor::Document);}));
        menu.addSeparator();
        auto styled=[this](const QString &label,std::function<void(QVariantMap&)> f){
            return [this,label,f]{keepTyping([&]{restyle(label,[&](QVariantMap &st,const Look &){f(st);});});};
        };
        auto weight=[](int w){return std::function<void(QVariantMap&)>([w](QVariantMap &st){st["bold"]=w>=int(QFont::Bold);st["weight"]=w;});};
        menu.addAction(tr("Normal"),this,styled(tr("Set Italic"),[](QVariantMap &st){st["italic"]=false;}));
        menu.addAction(tr("Italic"),this,styled(tr("Set Italic"),[](QVariantMap &st){st["italic"]=true;}));
        menu.addAction(tr("Bold"),this,styled(tr("Set Font Weight"),weight(QFont::Bold)));
        menu.addSeparator();
        auto weights=menu.addMenu(tr("Weight"));
        const QList<QPair<QString,int>> named={qMakePair(tr("Normal"),int(QFont::Normal)),qMakePair(tr("Light"),int(QFont::Light)),
            qMakePair(tr("DemiBold"),int(QFont::DemiBold)),qMakePair(tr("Bold"),int(QFont::Bold)),qMakePair(tr("Black"),int(QFont::Black))};
        for(const auto &w:named)weights->addAction(w.first,this,styled(tr("Set Font Weight"),weight(w.second)));
        auto sizes=menu.addMenu(tr("Size"));
        for(int size:menuFontSizes())sizes->addAction(QString::number(size),this,styled(tr("Set Font Size"),[size](QVariantMap &st){st["fontSize"]=size;}));
        auto fonts=menu.addMenu(tr("Font Name"));
        const QStringList families=QFontDatabase::families();
        auto face=[&](QMenu *m,const QString &name){m->addAction(name,this,styled(tr("Set font face name"),[name](QVariantMap &st){st["fontFace"]=name;}));};
        if(families.contains("CCAstroCity"))face(fonts,"CCAstroCity");
        auto more=fonts->addMenu(tr("More"));
        for(const auto &name:families)face(more,name);
        menu.exec(global);
    }
    // Format handlers (retail CComicPageView slots 400-409) with their undo
    // labels. Each sets one stored format key on every selected letter.
    template<class F> void restyle(const QString &label,F value){
        if(scene->selectedItems().isEmpty())return;
        change(label,[&]{
            for(auto item:chosen()){
                auto st=item->data(Style).toMap();
                value(st,look(item));
                item->setData(Style,st);applyStyle(item);
            }
        });
    }
    void pickColor(const QString &title,const QString &label,const char *key,QColor Look::*field){
        const auto items=chosen();
        if(items.isEmpty())return;
        const QColor color=QColorDialog::getColor(look(items.first()).*field,this,title,QColorDialog::ShowAlphaChannel);
        if(!color.isValid())return;
        restyle(label,[&](QVariantMap &st,const Look &){st[key]=color;});
    }
    // Retail #CC_Menu_Format (stock 0x38e60). A single balloon gets the font
    // items; Bold and Italic act on selected characters in retail text mode,
    // but lettering here is stored as plain text, so they stay disabled as in
    // retail page mode (use Properties for whole-balloon bold). Retail passes no
    // current size or face, so no item is checked.
    QMenu *formatMenu(QMenu *parent){
        const auto items=chosen();
        const int count=items.size();
        const bool single=count==1;
        auto format=parent->addMenu(tr("Format"));format->setObjectName("CC_Menu_Format");
        auto add=[&](QMenu *m,const QString &name,const char *id,bool enabled,std::function<void()> f){
            auto a=m->addAction(name,this,f);a->setObjectName(id);a->setEnabled(enabled);return a;
        };
        if(single){
            auto sizes=format->addMenu(tr("Font Size"));
            add(sizes,tr("Bigger"),"FontBigger",true,[this]{restyle(tr("Set font size"),[](QVariantMap &st,const Look &l){st["fontSize"]=l.size+1;});});
            add(sizes,tr("Smaller"),"FontSmaller",true,[this]{restyle(tr("Set font size"),[](QVariantMap &st,const Look &l){st["fontSize"]=qMax(1,l.size-1);});});
            sizes->addSeparator();
            for(int size:menuFontSizes()){
                add(sizes,QString::number(size),"FontSize",true,[this,size]{restyle(tr("Set font size"),[size](QVariantMap &st,const Look &){st["fontSize"]=size;});})->setCheckable(true);
            }
            format->addSeparator();
            auto faces=format->addMenu(tr("Font Face"));
            for(const auto &face:menuFontFaces()){
                add(faces,face,"FontFaceName",true,[this,face]{restyle(tr("Set font face name"),[face](QVariantMap &st,const Look &){st["fontFace"]=face;});})->setCheckable(true);
            }
            add(format,tr("Bold"),"ToggleSelectedTextBold",false,[]{});
            add(format,tr("Italic"),"ToggleSelectedTextItalic",false,[]{});
            format->addSeparator();
        }else{
            add(format,tr("Use Background"),"ToggleUseBackground",count>0,[this]{
                restyle(tr("Toggle use background"),[](QVariantMap &st,const Look &l){st["useBackground"]=!l.useBack;});});
        }
        add(format,tr("Background Color..."),"SetBackgroundColor",count>0,[this]{
            pickColor(tr("Select Background Color"),tr("Change background color"),"background",&Look::back);});
        format->addSeparator();
        add(format,tr("Use Frame"),"ToggleUseFrame",count>0,[this]{
            restyle(tr("Toggle use frame"),[](QVariantMap &st,const Look &l){st["useFrame"]=!l.useFrame;});});
        auto frames=format->addMenu(tr("Frame Size"));frames->setEnabled(count>0);
        add(frames,tr("Bigger"),"FrameBigger",count>0,[this]{restyle(tr("Set frame width"),[](QVariantMap &st,const Look &l){st["frameWidth"]=l.frame+1;});});
        add(frames,tr("Smaller"),"FrameSmaller",count>0,[this]{restyle(tr("Set frame width"),[](QVariantMap &st,const Look &l){st["frameWidth"]=qMax<qreal>(0,l.frame-1);});});
        frames->addSeparator();
        for(int size:menuFrameSizes())
            add(frames,QString::number(size),"FrameSize",count>0,[this,size]{restyle(tr("Set frame width"),[size](QVariantMap &st,const Look &){st["frameWidth"]=qreal(size);});});
        add(format,tr("Frame Color..."),"SetFrameColor",count>0,[this]{
            pickColor(tr("Select Frame Color"),tr("Change frame color"),"frameColor",&Look::edge);});
        format->addSeparator();
        add(format,tr("Foreground Color..."),"SetForegroundColor",count>0,[this]{
            pickColor(tr("Select Foreground Color"),tr("Change foreground color"),"foreground",&Look::ink);});
        format->setEnabled(count>0);
        return format;
    }
    void copyText(){
        const auto items=chosen();
        if(items.isEmpty())return;
        Letters copied;const auto all=snapshot();
        for(auto item:items)for(const auto &m:all)if(m.value("id").toInt()==item->data(Id).toInt())copied<<m;
        comicClipboard=copied;
        publishLetters(copied);
    }
    void cutText(){copyText();removeText();}
    // Pasted lettering lands offset from the original, on top, selected.
    // Plain text from other programs pastes as new balloons first.
    void pasteText(){
        // Pasted lettering must be selectable, as the menu items require.
        if(!balloonsPickable())return;
        if(pasteClipboardText())return;
        if(comicClipboard.isEmpty())return;
        change(tr("Copy and paste object"),[this]{
            qreal z=0;
            for(auto item:lettering())z=qMax(z,item->zValue()+1);
            scene->clearSelection();
            QHash<int,int> renumber;QList<QGraphicsItem*> made;
            for(const auto &m:comicClipboard){
                auto item=letter(m.value("text").toString(),m.value("bubble").toBool(),m.value("pos").toPointF()+QPointF(20,20),m.value("style").toMap());
                item->setZValue(z++);item->setSelected(true);
                renumber.insert(m.value("id").toInt(),item->data(Id).toInt());made<<item;
            }
            // Pasted balloons stay connected only among themselves.
            for(auto item:made)if(linkOf(item)>0)setLink(item,renumber.value(linkOf(item),0));
        });
    }
    void goPage(int index){if(index>=0 && index<page->count() && index!=page->currentIndex())page->setCurrentIndex(index);}
    // Page view context menu, ordered like retail CComicPageView (slot285
    // 0x39190). Layout mode: insert items (stock 0x38940), Remove, Panel (one
    // panel) or Balloon (one balloon), Edit, Format, Arrange, Page, Export.
    // Text mode: the balloon insert items, Balloon, Edit, Format, Arrange,
    // Export. Content mode: Panel, Select Content From Sequence For Panel,
    // Export (retail's Edit and Arrange act on panel elements, which are
    // layout slots here). Then the checkable Toggle HUD and Comic Settings.
    void pageMenu(const QPoint &global,QGraphicsItem *hit,const QPointF &at){
        endEdit();
        if(!balloonsPickable())hit=nullptr;
        if(hit){pickPanel(-1);if(!hit->isSelected()){scene->clearSelection();hit->setSelected(true);}}
        else pickPanel(panelsPickable()?panelAt(at):-1);
        const int count=scene->selectedItems().size();
        const bool selected=count>0,onePanel=pickedPanel>=0;
        const auto items=chosen();
        QGraphicsItem *single=items.size()==1?items.first():nullptr;
        const bool oneBubble=single && single->data(Kind).toBool();
        QMenu menu(this);
        auto contentItem=[&]{
            auto a=menu.addAction(tr("Select Content From Sequence For Panel"),this,[this]{selectContentForPanel();});
            a->setObjectName("SelectContentFromSequenceForPanel");a->setEnabled(onePanel && !shots().isEmpty());
        };
        auto exportMenu=[&]{
            auto output=menu.addMenu(tr("Export"));
            output->addAction(tr("Export page as PNG..."),this,SLOT(exportPage()));
            output->addAction(tr("Export all pages..."),this,SLOT(exportBook()))->setObjectName("ExportAllPages");
        };
        if(editorMode==ContentMode){
            panelMenu(&menu);
            menu.addSeparator();
            contentItem();
            menu.addSeparator();
            exportMenu();
            finishPageMenu(menu,global);
            return;
        }
        if(editorMode==LayoutMode){
            auto empty=menu.addAction(tr("Add Empty Panel"),this,[this]{addEmptyPanel();});
            empty->setObjectName("AddEmptyPanel");empty->setEnabled(pickPanels && cells.isEmpty() && layoutBox->currentIndex()+1<layoutBox->count());
            auto fromShots=menu.addAction(tr("Add Panel From Sequence"),this,[this]{addPanelFromSequence();});
            fromShots->setObjectName("AddPanelFromSequenceForPage");fromShots->setEnabled(pickPanels && !shots().isEmpty());
            if(onePanel){menu.addSeparator();contentItem();menu.addSeparator();}
            menu.addSeparator();
        }
        auto addBalloon=menu.addAction(tr("Add speech balloon"),this,SLOT(speech()));
        addBalloon->setObjectName("AddNewBalloon");addBalloon->setEnabled(balloonsPickable());
        auto linked=menu.addAction(tr("Add Connected Balloon"),this,[this]{addConnectedBalloon();});
        linked->setObjectName("AddConnectedBalloon");linked->setEnabled(oneBubble);
        auto unlink=menu.addAction(tr("Disconnect Balloon"),this,[this]{disconnectBalloon();});
        unlink->setObjectName("DisconnectBalloon");unlink->setEnabled(oneBubble && linkOf(single)>0);
        auto link=menu.addAction(tr("Connect Balloons"),this,[this]{connectBalloons();});
        link->setObjectName("ConnectBalloons");link->setEnabled(count>1);
        // x64: captions.
        menu.addAction(tr("Add caption"),this,SLOT(caption()))->setEnabled(balloonsPickable());
        if(editorMode==LayoutMode){
            menu.addSeparator();
            menu.addAction(tr("Remove"),this,SLOT(removeText()))->setEnabled(selected);
        }
        menu.addSeparator();
        if(editorMode==LayoutMode && onePanel)panelMenu(&menu);
        if(count==1){
            // Retail Unk_38630: [Balloon Shape], Vertical, Horizontal, Enter
            // Single Edit Mode, Properties. Balloon shapes are not stored here.
            // Stock hangs the Left..Justify list under "Vertical" and Top..Bottom
            // under "Horizontal"; each list sits under its own name here.
            auto balloon=menu.addMenu(tr("Balloon"));balloon->setObjectName("CC_Menu_Balloon");
            auto vertical=balloon->addMenu(tr("Vertical"));vertical->setObjectName("CC_Menu_VerticalAlignment");
            const QStringList downs=QStringList()<<tr("Top")<<tr("Middle")<<tr("Bottom");
            for(int i=0;i<downs.size();++i)
                vertical->addAction(downs[i],this,[this,i]{restyle(tr("Set Vertical Alignment"),[i](QVariantMap &st,const Look &){st["vAlign"]=i;});})
                    ->setObjectName("VerticalAlignment");
            auto horizontal=balloon->addMenu(tr("Horizontal"));horizontal->setObjectName("CC_Menu_HorizontalAlignment");
            const QStringList acrosses=QStringList()<<tr("Left")<<tr("Center")<<tr("Right")<<tr("Justify");
            for(int i=0;i<acrosses.size();++i)
                horizontal->addAction(acrosses[i],this,[this,i]{restyle(tr("Set Horizontal Alignment"),[i](QVariantMap &st,const Look &){st["hAlign"]=i;});})
                    ->setObjectName("HorizontalAlignment");
            balloon->addSeparator();
            balloon->addAction(tr("Enter Single Edit Mode"),this,[this]{beginEdit();})->setObjectName("EnterSingleEditMode");
            balloon->addAction(tr("Properties"),this,[this]{showProperties();})->setObjectName("ShowPropertiesInMovieMaker");
            // x64: the multi-line text dialog.
            balloon->addSeparator();
            balloon->addAction(tr("Edit selected text..."),this,SLOT(editText()))->setObjectName("EditSelectedText");
        }
        menu.addSeparator();
        auto edit=menu.addMenu(tr("Edit"));
        edit->addAction(tr("Cut"),this,[this]{cutText();})->setObjectName("Cut");
        edit->addAction(tr("Copy"),this,[this]{copyText();})->setObjectName("Copy");
        edit->addAction(tr("Paste"),this,[this]{pasteText();})->setObjectName("Paste");
        edit->addAction(deleteText);edit->addSeparator();edit->addAction(selectAllText);
        deleteText->setEnabled(selected);selectAllText->setEnabled(!lettering().isEmpty());
        formatMenu(&menu);
        auto order=menu.addMenu(tr("Arrange"));order->setEnabled(selected);
        auto arr=[&](const QString &name,const char *id,bool enabled,std::function<void()> f){
            auto a=order->addAction(name,this,f);a->setObjectName(id);a->setEnabled(enabled);
        };
        arr(tr("Bring To Front"),"BringToFront",count==1,[this]{arrange(true);});
        arr(tr("Send To Back"),"SendToBack",count==1,[this]{arrange(false);});
        order->addSeparator();
        arr(tr("Align Left Edges"),"AlignLeftEdges",count>1,[this]{align(EdgeLeft,tr("Create left edges"));});
        arr(tr("Align Right Edges"),"AlignRightEdges",count>1,[this]{align(EdgeRight,tr("Align right edges"));});
        arr(tr("Align Top Edges"),"AlignTopEdges",count>1,[this]{align(EdgeTop,tr("Align top edges"));});
        arr(tr("Align Bottom Edges"),"AlignBottomEdges",count>1,[this]{align(EdgeBottom,tr("Align bottom edges"));});
        order->addSeparator();
        arr(tr("Align Vertical Centers"),"AlignVerticalCenters",count>1,[this]{align(EdgeVertical,tr("Align vertical centers"));});
        arr(tr("Align Horizontal Centers"),"AlignHorizontalCenters",count>1,[this]{align(EdgeHorizontal,tr("Align horizontal centers"));});
        order->addSeparator();
        arr(tr("Make Centered Row"),"MakeCenteredRow",count>1,[this]{centered(true);});
        arr(tr("Make Centered Column"),"MakeCenteredColumn",count>1,[this]{centered(false);});
        order->addSeparator();
        arr(tr("Make Same Width"),"MakeSameWidth",count>1,[this]{makeSame(true,false,tr("Make selected objects same width"));});
        arr(tr("Make Same Height"),"MakeSameHeight",count>1,[this]{makeSame(false,true,tr("Make selected objects same height"));});
        arr(tr("Make Same Size"),"MakeSameSize",count>1,[this]{makeSame(true,true,tr("Make selected objects same size"));});
        // Retail Unk_387f0: Add New Page (WxH), Add Page, Go.
        if(editorMode==LayoutMode){
            auto pages=menu.addMenu(tr("Page"));pages->setObjectName("CC_Menu_Page");
            newPageAction(pages);
            addPageMenu(pages);
            goMenu(pages);
        }
        exportMenu();
        finishPageMenu(menu,global);
    }
    void finishPageMenu(QMenu &menu,const QPoint &global){
        // Retail #CC_Menu_ToggleEditorHUD, checked while the overlay shows.
        menu.addSeparator();
        auto hudItem=menu.addAction(tr("Toggle HUD"),this,[this]{toggleHud();});
        hudItem->setObjectName("ToggleOverlayVisibilityRespectMode");hudItem->setCheckable(true);hudItem->setChecked(hudShown);
        menu.addAction(tr("Comic Settings"),this,[this]{showComicSettings();})->setObjectName("ShowComicSettingsInMovieMaker");
        // x64: page-local undo for lettering (the modal editor cannot reach
        // the main Edit menu).
        menu.addSeparator();
        menu.addAction(undoAction);menu.addAction(redoAction);
        menu.exec(global);
        if(!editing){deleteText->setEnabled(true);selectAllText->setEnabled(true);}
    }
protected:
    bool eventFilter(QObject *watched,QEvent *event) override{
        if(handles && watched==handles.data() && event->type()==QEvent::Paint){paintHandles();return true;}
        if(stageView && watched==stageView)return stageEvent(event);
        if(watched==view && event->type()==QEvent::KeyPress){
            auto k=static_cast<QKeyEvent*>(event);
            const auto mods=k->modifiers()&~Qt::KeypadModifier;
            const bool enter=k->key()==Qt::Key_Return || k->key()==Qt::Key_Enter;
            // Retail cc_tab / cc_shift_tab / cc_control_tab / cc_control_shift_tab,
            // taken before focus traversal. The Ctrl pair (stock 0x10033f20 /
            // 0x10034010) steps through the selected balloon's connected chain
            // (stepChain); an unconnected balloon keeps the selection.
            // Not mid-gesture: a corner resize or drag records its own step
            // from a snapshot taken when it began.
            const bool gesture=resizeCorner>=0 || QApplication::mouseButtons()!=Qt::NoButton;
            if((k->key()==Qt::Key_Tab || k->key()==Qt::Key_Backtab) && !(mods&~(Qt::ControlModifier|Qt::ShiftModifier))){
                const bool forward=k->key()==Qt::Key_Tab && !(mods&Qt::ShiftModifier);
                if(!gesture && !(mods&Qt::ControlModifier))tabBalloon(forward);
                else if(!gesture)stepChain(forward);
                return true;
            }
            if(k->key()==Qt::Key_U && mods==Qt::ControlModifier){if(!gesture)cycleTemplate();return true;}
            // Escape leaves text or content mode for layout mode.
            if(!editing && editorMode!=LayoutMode && k->key()==Qt::Key_Escape && mods==Qt::NoModifier){setMode(LayoutMode);return true;}
            if(editing){
                // Retail OnEscape / OnControlEnter return to layout mode.
                if(k->key()==Qt::Key_Escape || (enter && mods==Qt::ControlModifier)){setMode(LayoutMode);return true;}
                // Retail text mode OnEnter, OnDelete, OnGoPreviousPage
                // (Backspace), OnSelectLeft/Right and Ctrl+= / Ctrl+-.
                if(enter && mods==Qt::NoModifier){splitBalloon();return true;}
                if((k->key()==Qt::Key_Delete || k->key()==Qt::Key_Backspace) && mods==Qt::NoModifier && editing->document()->isEmpty()){
                    removeEmptyBalloon(k->key()==Qt::Key_Delete);return true;
                }
                if((k->key()==Qt::Key_Left || k->key()==Qt::Key_Right) && mods==Qt::NoModifier && crossBalloon(k->key()==Qt::Key_Right))return true;
                if(growKey(k->key(),mods))return true;
                return false;
            }
            if(nudge(k))return true;
            if(growKey(k->key(),mods))return true;
            // Retail cc_selectleft/right/up/down: plain arrows select the
            // neighbouring object (cycling); they never scroll the page.
            if(mods==Qt::NoModifier){
                int dir=-1;
                switch(k->key()){
                case Qt::Key_Left:dir=TowardLeft;break;
                case Qt::Key_Right:dir=TowardRight;break;
                case Qt::Key_Up:dir=TowardUp;break;
                case Qt::Key_Down:dir=TowardDown;break;
                default:break;
                }
                if(dir>=0){
                    const auto items=chosen();
                    if(auto next=neighbour(items.isEmpty()?nullptr:items.first(),Toward(dir))){scene->clearSelection();next->setSelected(true);}
                    return true;
                }
            }
            // Retail cc_entersingleselectmode (E) and OnEnter in layout mode.
            if((k->key()==Qt::Key_E || enter) && mods==Qt::NoModifier && chosen().size()==1){beginEdit();return true;}
        }
        if(watched==view->viewport()){
            if(event->type()==QEvent::MouseButtonPress){
                lastPress=view->mapToScene(static_cast<QMouseEvent*>(event)->position().toPoint());pressSeen=true;
            }
            // Clicking anywhere but the balloon being typed in leaves edit mode.
            if(editing && event->type()==QEvent::MouseButtonPress){
                auto e=static_cast<QMouseEvent*>(event);
                auto under=letterAt(view->itemAt(e->position().toPoint()));
                // On empty page space this also returns to layout mode; on
                // another balloon text mode types on there (below).
                if(under!=editing->parentItem()){
                    if(under)endEdit();else setMode(LayoutMode);
                }
            }
            if(event->type()==QEvent::Resize && handles)handles->setGeometry(view->viewport()->geometry());
            // Retail presses (comicpageview_mouse.cpp): a selection-box corner
            // resizes, Shift on empty page adds a balloon, Shift on an object
            // extends the selection, Ctrl+Shift arms the copy drag.
            if(event->type()==QEvent::MouseButtonPress && static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton && !editing){
                auto e=static_cast<QMouseEvent*>(event);
                const auto mods=e->modifiers()&(Qt::ControlModifier|Qt::ShiftModifier|Qt::AltModifier);
                const QPoint at=e->position().toPoint();
                copyHit=shiftHit=0;copyMade=false;
                // Content mode: a click picks the panel under it, nothing else.
                if(editorMode==ContentMode){pickPanel(panelAt(view->mapToScene(at)));view->setFocus();return true;}
                const int corner=cornerAt(at);
                if(corner>=0){beginResize(corner,mods);return true;}
                auto hit=letterAt(view->itemAt(at));
                if(!balloonsPickable())hit=nullptr;
                // Retail text mode: clicking a balloon types in it.
                if(editorMode==TextMode && hit && mods==Qt::NoModifier){pickPanel(-1);editAt(hit,true);return false;}
                // Retail layout mode with panels selectable: a click on a panel selects it.
                if(!hit && mods==Qt::NoModifier)pickPanel(panelsPickable()?panelAt(view->mapToScene(at)):-1);
                else if(hit)pickPanel(-1);
                if(!hit && mods==Qt::ShiftModifier && balloonsPickable()){addBalloonAt(view->mapToScene(at));return true;}
                if(hit && mods==(Qt::ControlModifier|Qt::ShiftModifier))copyHit=hit->data(Id).toInt();
                if(hit && mods==Qt::ShiftModifier){
                    // As a Ctrl press, the scene keeps the rest of the selection.
                    hit->setSelected(true);shiftHit=hit->data(Id).toInt();
                    e->setModifiers(e->modifiers()|Qt::ControlModifier);
                }
            }
            if(event->type()==QEvent::MouseMove){
                auto e=static_cast<QMouseEvent*>(event);
                if(resizeCorner>=0){resizeTo(view->mapToScene(e->position().toPoint()));return true;}
                if(copyHit && !copyMade && (e->buttons()&Qt::LeftButton))duplicateForDrag();
            }
            if(event->type()==QEvent::MouseButtonRelease && static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton){
                auto e=static_cast<QMouseEvent*>(event);
                if(resizeCorner>=0){
                    resizeCorner=-1;resizeStart.clear();record(tr("Resize Bounding Box"),resizeBefore);resizeBefore.clear();
                    if(handles)handles->update();
                    return true;
                }
                if(copyMade && dragArmed){dragArmed=false;record(tr("Copy and paste object"),dragBefore);dragBefore.clear();}
                copyHit=0;copyMade=false;
                if(shiftHit){
                    // A Ctrl release toggles an unmoved item; Shift always adds it.
                    e->setModifiers(e->modifiers()|Qt::ControlModifier);
                    // Restore the selection order the toggle disturbed (chosen() head).
                    QTimer::singleShot(0,this,[this,id=shiftHit,order=picked]{
                        if(auto item=letterById(id))item->setSelected(true);
                        picked=order;syncPicked();
                    });
                    shiftHit=0;
                }
            }
            // Retail OnMouseWheeled: the wheel edits the single selected object.
            if(event->type()==QEvent::Wheel && resizeCorner<0 && chosen().size()==1){
                auto w=static_cast<QWheelEvent*>(event);
                const auto mods=w->modifiers()&(Qt::ControlModifier|Qt::ShiftModifier|Qt::AltModifier);
                const bool handled=mods==Qt::NoModifier || mods==Qt::ControlModifier || mods==Qt::ShiftModifier ||
                                   (mods==Qt::AltModifier && !editing);
                // A partial notch carries over only for the same object and keys.
                const int target=chosen().first()->data(Id).toInt()*8+(mods.toInt()>>25);
                if(target!=wheelMods){wheelMods=target;wheelRest=0;}
                if(handled){
                    const QPoint turn=w->angleDelta();
                    wheelRest+=turn.y()?turn.y():turn.x();   // Alt turns the wheel horizontal
                    const int steps=wheelRest/120;wheelRest-=steps*120;
                    if(!steps || wheelEdit(steps,mods))return true;
                }else wheelRest=0;
            }
            // Retail CQComicTextItem "Text Menu" on the balloon being typed in.
            if(event->type()==QEvent::ContextMenu && editing){
                auto e=static_cast<QContextMenuEvent*>(event);
                if(letterAt(view->itemAt(e->pos()))==editing->parentItem()){textMenu(e->globalPos());return true;}
            }
            // A mouse drag of lettering records "Move bounding box".
            if(event->type()==QEvent::MouseButtonPress && static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton){
                dragBefore=snapshot();dragArmed=true;
            }
            if(event->type()==QEvent::MouseButtonRelease && dragArmed &&
               static_cast<QMouseEvent*>(event)->button()==Qt::LeftButton){
                // Positions are final: the view moves items on mouse moves.
                dragArmed=false;record(tr("Move bounding box"),dragBefore);dragBefore.clear();
                // Dragging the balloon being typed in: the typing step starts here.
                if(editing)editBefore=snapshot();
            }
            if(event->type()==QEvent::ContextMenu){
                auto e=static_cast<QContextMenuEvent*>(event);
                pageMenu(e->globalPos(),letterAt(view->itemAt(e->pos())),view->mapToScene(e->pos()));return true;
            }
            if(event->type()==QEvent::MouseButtonDblClick){
                auto e=static_cast<QMouseEvent*>(event);
                if(auto item=letterAt(view->itemAt(e->position().toPoint()))){
                    if(editing && item==editing->parentItem())return false;   // word selection while typing
                    if(e->button()==Qt::LeftButton){
                        scene->clearSelection();item->setSelected(true);beginEdit();return true;
                    }
                }else if(e->button()==Qt::LeftButton && !editing && resizeCorner<0){
                    // Retail OnMouseDoublePressed: a panel enters content mode,
                    // or from content mode the viewport sub-mode; empty page
                    // space returns to layout mode with nothing selected.
                    const int slot=panelAt(view->mapToScene(e->position().toPoint()));
                    if(slot>=0){
                        if(editorMode==ContentMode)enterViewport(slot);
                        else{setMode(ContentMode);pickPanel(slot);}
                    }else{
                        scene->clearSelection();pickPanel(-1);
                        if(editorMode!=LayoutMode)setMode(LayoutMode);
                    }
                    return true;
                }
            }
        }
        return QDialog::eventFilter(watched,event);
    }
public:
    // The scene outlives these members during QWidget teardown.
    ~Comic() override{
        dropEdit();disconnect(scene,nullptr,this,nullptr);
        if(strip){disconnect(strip,nullptr,this,nullptr);strip->moved=nullptr;strip->menu=nullptr;}
        if(comicBox)disconnect(comicBox,nullptr,this,nullptr);
    }
    explicit Comic(Editor *e):QDialog(e),book(new QSettings(comicFile(QString()),QSettings::IniFormat)){
        setWindowTitle(tr("Comic Editor"));resize(900,810);owner=e;
        // Reopen the comic last chosen in this session.
        const QString active=book->value("activeComic").toString();
        if(validComicName(active) && QFileInfo::exists(comicFile(active))){
            book.reset(new QSettings(comicFile(active),QSettings::IniFormat));comicName=active;
        }
        auto main=new QHBoxLayout(this);
        scene=new QGraphicsScene(0,0,1280,1760,this);scene->setBackgroundBrush(Qt::white);
        view=new QGraphicsView(scene);view->setRenderHints(QPainter::Antialiasing|QPainter::SmoothPixmapTransform);
        view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        view->setFocusPolicy(Qt::StrongFocus);
        stage=new QBoxLayout(QBoxLayout::TopToBottom);
        stage->addWidget(view,1);
        strip=new PageStrip;stage->addWidget(strip);
        strip->moved=[this](int from,int to){movePage(from,to);};
        strip->menu=[this](const QPoint &at){stripMenu(at);};
        connect(strip,&QListWidget::currentRowChanged,this,[this](int row){if(!stripSync && row>=0)goPage(row);});
        main->addLayout(stage,1);
        view->viewport()->installEventFilter(this);view->installEventFilter(this);
        // Selection-box corner knobs, painted over the page by eventFilter. A
        // sibling of the viewport, so view scrolling never shifts it.
        handles=new QWidget(view);handles->setAttribute(Qt::WA_TransparentForMouseEvents);
        handles->setGeometry(view->viewport()->geometry());handles->installEventFilter(this);handles->raise();handles->show();
        connect(scene,&QGraphicsScene::changed,this,[this]{if(handles)handles->update();});
        connect(scene,&QGraphicsScene::selectionChanged,this,[this]{if(handles)handles->update();});
        history=new QUndoStack(this);
        undoAction=history->createUndoAction(this,tr("Undo"));undoAction->setShortcut(QKeySequence::Undo);
        redoAction=history->createRedoAction(this,tr("Redo"));redoAction->setShortcut(QKeySequence::Redo);
        // Record pending single-edit typing before undo/redo restores the page.
        if(disconnect(undoAction,&QAction::triggered,history,&QUndoStack::undo))
            connect(undoAction,&QAction::triggered,this,[this]{endEdit();endStageDrag();history->undo();});
        if(disconnect(redoAction,&QAction::triggered,history,&QUndoStack::redo))
            connect(redoAction,&QAction::triggered,this,[this]{endEdit();endStageDrag();history->redo();});
        connect(scene,&QGraphicsScene::selectionChanged,this,[this]{syncPicked();});
        // Retail page view Edit commands Cut, Copy, Paste.
        for(auto entry:{std::make_pair(QKeySequence(QKeySequence::Cut),0),std::make_pair(QKeySequence(QKeySequence::Copy),1),
                        std::make_pair(QKeySequence(QKeySequence::Paste),2)}){
            auto a=new QAction(this);a->setShortcut(entry.first);a->setShortcutContext(Qt::WidgetWithChildrenShortcut);
            const int which=entry.second;
            connect(a,&QAction::triggered,this,[this,which]{if(which==0)cutText();else if(which==1)copyText();else pasteText();});
            addAction(a);
        }
        for(auto a:{undoAction,redoAction}){a->setShortcutContext(Qt::WidgetWithChildrenShortcut);addAction(a);}
        // Retail page view Edit commands "Delete" and "SelectAll".
        deleteText=new QAction(tr("Delete"),this);deleteText->setObjectName("Delete");
        deleteText->setShortcut(QKeySequence::Delete);
        connect(deleteText,&QAction::triggered,this,[this]{removeText();});
        selectAllText=new QAction(tr("Select All"),this);selectAllText->setObjectName("SelectAll");
        selectAllText->setShortcut(QKeySequence::SelectAll);
        connect(selectAllText,&QAction::triggered,this,[this]{foreach(auto item,lettering())item->setSelected(true);});
        for(auto a:{deleteText,selectAllText}){a->setShortcutContext(Qt::WidgetWithChildrenShortcut);addAction(a);}
        for(auto a:actions())if(a!=undoAction && a!=redoAction)layoutKeys<<a;
        // Retail CComicPageView page keys (comicpageview.h cc_space ...
        // cc_addnewballoon), active while the page view has focus.
        auto key=[&](const QKeySequence &seq,const char *id,std::function<void()> f){
            auto a=new QAction(this);a->setObjectName(id);a->setShortcut(seq);a->setShortcutContext(Qt::WidgetShortcut);
            connect(a,&QAction::triggered,this,f);view->addAction(a);layoutKeys<<a;
        };
        key(QKeySequence(Qt::Key_Space),"GoNextPage",[this]{goPage(page->currentIndex()+1);});
        key(QKeySequence(Qt::Key_Backspace),"GoPreviousPage",[this]{goPage(page->currentIndex()-1);});
        key(QKeySequence(Qt::Key_Home),"GoFirstPage",[this]{goPage(0);});
        key(QKeySequence(Qt::Key_End),"GoLastPage",[this]{goPage(page->count()-1);});
        key(QKeySequence(Qt::Key_PageUp),"GoVisiblePagesBackward",[this]{stepPages(-1);});
        key(QKeySequence(Qt::Key_PageDown),"GoVisiblePagesForward",[this]{stepPages(1);});
        key(QKeySequence(Qt::CTRL|Qt::Key_Insert),"AddPageAfterSelectedPage",[this]{
            insertPage(current+1,freshPage(layoutBox->currentIndex(),newPageSize()));});
        key(QKeySequence(Qt::CTRL|Qt::Key_B),"AddNewBalloon",[this]{speech();});
        // Retail cc_addnewelement (Insert, plus Ctrl+N), cc_addemptypanel
        // (Ctrl+P) and cc_addpanelfromsequenceforpage (Ctrl+Shift+P).
        key(QKeySequence(Qt::Key_Insert),"AddNewElement",[this]{addNewElement();});
        layoutKeys.last()->setShortcuts({QKeySequence(Qt::Key_Insert),QKeySequence(Qt::CTRL|Qt::Key_N)});
        key(QKeySequence(Qt::CTRL|Qt::Key_P),"AddEmptyPanel",[this]{addEmptyPanel();});
        key(QKeySequence(Qt::CTRL|Qt::SHIFT|Qt::Key_P),"AddPanelFromSequenceForPage",[this]{addPanelFromSequence();});
        auto tools=new QVBoxLayout;main->addLayout(tools);
        auto combo=[&](){auto box=new QComboBox;box->setFixedWidth(235);tools->addWidget(box);return box;};
        auto action=[&](QString name,const char *slot){
            auto b=new QPushButton(name);b->setAutoDefault(false);tools->addWidget(b);connect(b,SIGNAL(clicked()),this,slot);
        };
        // x64: comic book selector (retail keeps every comic in the session).
        comicBox=combo();comicBox->setAccessibleName(tr("Comic book"));
        connect(comicBox,QOverload<int>::of(&QComboBox::activated),this,[this](int i){switchComic(comicBox->itemData(i).toString());});
        page=combo();int count=qBound(1,book->value("pages",1).toInt(),10000);
        for(int i=1;i<=count;++i)page->addItem(tr("Page %1").arg(i));
        auto pages=new QPushButton(tr("Page actions"));pages->setAutoDefault(false);tools->addWidget(pages);
        auto menu=new QMenu(pages);pages->setMenu(menu);
        menu->addAction(tr("Add page"),this,SLOT(addPage()));
        menu->addAction(tr("Duplicate page"),this,SLOT(duplicatePage()));
        menu->addAction(tr("Move earlier"),this,SLOT(earlier()));
        menu->addAction(tr("Move later"),this,SLOT(later()));
        menu->addAction(tr("Delete page..."),this,SLOT(deletePage()));
        // Retail CQComicBookEditor page table (per-page Comment column).
        menu->addSeparator();
        menu->addAction(tr("Page table..."),this,[this]{showPageTable();})->setObjectName("ComicBookEditor");
        layoutBox=combo();layoutBox->addItems(QStringList()<<tr("Full page")<<tr("Three strips")<<tr("Four panels")<<tr("Six panels"));
        tools->addSpacing(16);panel=combo();art=combo();art->addItem(tr("Blank"),QString());
        foreach(int i,shots())art->addItem(s.clips[i].name,s.clips[i].id);
        action(tr("Import panel image..."),SLOT(importImage()));
        tools->addSpacing(16);action(tr("Add speech balloon"),SLOT(speech()));action(tr("Add caption"),SLOT(caption()));
        action(tr("Edit selected text"),SLOT(editText()));action(tr("Remove selected text"),SLOT(removeText()));
        auto tip=new QLabel(tr("Drag text to position it; double-click it or press E to type in it (Esc ends). Right-click the page or the page strip for more commands. Use the Storyboard to capture shot images. Pages save beside the session on close."));
        tip->setFixedWidth(235);tip->setWordWrap(true);tools->addWidget(tip);tools->addStretch();
        action(tr("Export page as PNG..."),SLOT(exportPage()));
        action(tr("Export all pages..."),SLOT(exportBook()));action(tr("Save and close"),SLOT(accept()));
        connect(page,SIGNAL(currentIndexChanged(int)),this,SLOT(openPage(int)));
        connect(layoutBox,SIGNAL(currentIndexChanged(int)),this,SLOT(changeLayout()));
        connect(panel,SIGNAL(currentIndexChanged(int)),this,SLOT(selectPanel(int)));
        connect(art,SIGNAL(activated(int)),this,SLOT(chooseArt(int)));
        setTransportLayout(book->value("transportLayout",0).toInt()==1);
        openPage(0);refreshStrip();refreshComicBox();
        buildExtras(main,tools);
    }
};
}
void Editor::captureStoryboard(){
    auto &j=ClipHistory::journal;
    auto board=findChild<Boards::Storyboard*>("ShotStoryboard");
    j.boardOpen=board && board->isVisible();
    if(j.boardOpen)board->remember(j);
}
void Editor::resumeStoryboard(){
    auto &j=ClipHistory::journal;
    if(!j.boardOpen || openRequested || movie)return;
    j.boardOpen=false;
    auto board=findChild<Boards::Storyboard*>("ShotStoryboard");
    if(!board)board=new Boards::Storyboard(this);
    board->resumeBoard(j);
}
void Editor::showStoryboard(){
    if(movie || openRequested)return;
    pause();auto board=findChild<Boards::Storyboard*>("ShotStoryboard");
    if(!board)board=new Boards::Storyboard(this);
    board->show();board->raise();board->activateWindow();
}
void Editor::showComic(){
    if(movie || openRequested)return;
    pause();Boards::Comic dialog(this);dialog.exec();
}
#include "storyboard.moc"
