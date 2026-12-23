// CClipBrowserPage operates on the session bin. Its selection is
// independent of the film-track selection in the horizontal browser.
class BinGrid : public QListWidget {
public:
    QWidget *sourceTree=nullptr;
    // Keep the gesture inside the normal pump. A native QDrag can
    // block the engine waiting for a release already in Qt's queue.
    std::function<bool()> beginPlacement;
    std::function<void(QMouseEvent *,bool)> placement;
    QPoint anchor;
    bool armed=false,placing=false;
    void cancelPlacement(){
        armed=false;
        if(!placing)return;
        placing=false;viewport()->unsetCursor();setState(NoState);
        placement(nullptr,false);
    }
    void mousePressEvent(QMouseEvent *e)override{
        cancelPlacement();
        anchor=e->position().toPoint();
        armed=e->button()==Qt::LeftButton && itemAt(anchor);
        QListWidget::mousePressEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(!(e->buttons()&Qt::LeftButton))cancelPlacement();
        if(armed && (e->position().toPoint()-anchor).manhattanLength()>=QApplication::startDragDistance()){
            armed=false;placing=beginPlacement();
        }
        if(placing){placement(e,false);return;}
        QListWidget::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        armed=false;
        if(placing && e->button()==Qt::LeftButton){
            placing=false;viewport()->unsetCursor();setState(NoState);
            placement(e,true);return;
        }
        QListWidget::mouseReleaseEvent(e);
    }
    void keyPressEvent(QKeyEvent *e)override{
        if(placing && e->key()==Qt::Key_Escape){cancelPlacement();e->accept();return;}
        // The clip browser consumes Escape when there is a selection; with
        // nothing selected it remains available to the enclosing window.
        if(e->key()==Qt::Key_Escape && !selectedItems().isEmpty()){
            clearSelection();e->accept();return;
        }
        QListWidget::keyPressEvent(e);
    }
    bool viewportEvent(QEvent *e)override{
        if(e->type()==QEvent::UngrabMouse || e->type()==QEvent::Hide)cancelPlacement();
        return QListWidget::viewportEvent(e);
    }
    void focusOutEvent(QFocusEvent *e)override{
        cancelPlacement();QListWidget::focusOutEvent(e);
    }
    std::function<void(QStringList)> link;
    bool accepts(QDropEvent *e)const{
        return e->source() && (e->source()==sourceTree || e->mimeData()->hasFormat("application/x-sfm-storyboard")) &&
               e->mimeData()->hasFormat("application/x-sfm-clip-bin-links");
    }
    void dragEnterEvent(QDragEnterEvent *e)override{
        if(accepts(e)){e->setDropAction(Qt::LinkAction);e->accept();}else e->ignore();
    }
    void dragMoveEvent(QDragMoveEvent *e)override{
        if(accepts(e)){e->setDropAction(Qt::LinkAction);e->accept();}else e->ignore();
    }
    void dropEvent(QDropEvent *e)override{
        if(!accepts(e)){e->ignore();return;}
        auto raw=e->mimeData()->data("application/x-sfm-clip-bin-links");
        if(raw.isEmpty() || raw.size()%16){e->ignore();return;}
        QStringList ids;
        for(int i=0;i<raw.size();i+=16)ids<<clipGuid(raw.constData()+i);
        e->setDropAction(Qt::LinkAction);e->accept();
        QTimer::singleShot(0,this,[this,ids]{link(ids);});
    }
};
QDialog *binDialog=nullptr;
BinGrid *binGrid=nullptr;
QLabel *binStatus=nullptr;
QPushButton *binRoot=nullptr,*binEdit=nullptr,*binDelete=nullptr,*binCopy=nullptr;
QStringList binSelection()const{
    QStringList ids;
    if(binGrid)for(int i=0;i<binGrid->count();++i){
        auto row=binGrid->item(i);
        if(row->isSelected())ids<<row->data(Qt::UserRole).toString();
    }
    return ids;
}
void syncBinButtons(){
    const auto rows=binGrid->selectedItems();
    bool active=false;
    for(auto row:rows)active|=row->data(Qt::UserRole+1).toBool();
    binEdit->setEnabled(!rows.isEmpty());
    binDelete->setEnabled(!rows.isEmpty() && !active);
    auto kind=rows.isEmpty()?QString():rows.first()->data(Qt::UserRole+2).toString();
    bool compatible=!active && (kind=="DmeFilmClip" || kind=="DmeSoundClip");
    for(auto row:rows)if(row->data(Qt::UserRole+2).toString()!=kind)compatible=false;
    binCopy->setEnabled(compatible);
    binRoot->setEnabled(!active && rows.size()==1 && kind=="DmeFilmClip");
    binStatus->setText(active?tr("The active movie must remain in the bin."):
        (binGrid->count()==1?tr("1 clip    %1 selected").arg(rows.size()):
            tr("%1 clips    %2 selected").arg(binGrid->count()).arg(rows.size())));
}
// CMovieDoc::SetRootSequence (0x2b55e0) records Set Current Sequence,
// clears the clip stack and writes the activeClip reference.
// askMap is SetCurrentMovie's bChangeMap (a sequence dropped on the viewport).
QString setCurrentSequence(const QString &id,bool askMap=false){
    using namespace SessionFile;
    if(movie || openRequested || take || inGame || scriptRunning || id.size()!=32)return tr("Cannot switch sequences now.");
    pause();
    try{
        QByteArray before;QMap<int,int> copies;
        auto error=renderBase(before,nullptr,copies);
        if(error.isEmpty())error=writeExportSizes(before);
        if(!error.isEmpty())return error;
        dmx::Document doc(dmx::Bytes(before.begin(),before.end()));
        const int old=doc[0].ref("activeClip"),next=Transfer::find(doc,id);
        if(next==old)return {};
        if(next<=0 || doc[next].type!="DmeFilmClip" || doc[next].ref("timeFrame")<0 ||
           doc.num(doc[next].ref("timeFrame"),"duration")<=0)return tr("Select a playable film clip.");
        DmxWriter out;out.import(doc,before);
        // Retain the old movie even in sessions that omitted its bin link.
        auto bin=doc[0].find("clipBin");
        if(bin && (bin->kind!=15 || !bin->strings.empty()))return tr("Unsupported clip bin references.");
        QByteArray links;int count=0;
        QSet<int> present;
        if(bin)for(int i:bin->refs){links+=word(i);++count;present.insert(i);}
        for(int i:{old,next})if(!present.contains(i)){links+=word(i);++count;}
        out.replaceField(doc,0,"clipBin",15,word(count)+links);
        out.replaceField(doc,0,"activeClip",1,word(next));
        // setcurrentmovie.cpp:562-590: the movie's map, else that of its shot
        // at the current time, is offered when it differs from the loaded map.
        bool keepMap=false;
        QString desired;
        if(askMap){
            auto raw=doc[next].str("mapname");
            QByteArray name(raw.data(),int(raw.size()));
            const int picture=doc[next].ref("subClipTrackGroup");
            const double tick=s.fps>0?s.frame*10000./s.fps:0;
            if(name.isEmpty() && picture>=0)for(int track:doc[picture].refs("tracks")){
                if(track<0 || doc.num(track,"clipType")!=3)continue;
                for(int shot:doc[track].refs("children")){
                    const int tf=shot>=0?doc[shot].ref("timeFrame"):-1;
                    if(tf<0)continue;
                    const double start=doc.num(tf,"start"),length=doc.num(tf,"duration");
                    if(tick<start || tick>=start+length)continue;
                    auto shotMap=doc[shot].str("mapname");
                    name=QByteArray(shotMap.data(),int(shotMap.size()));
                    break;
                }
                break;
            }
            desired=QString::fromUtf8(levelName(name));
            auto base=[](QString m){m.replace('\\','/');return m.section('/',-1);};
            if(!desired.isEmpty() && base(desired).compare(base(s.map),Qt::CaseInsensitive)!=0){
                QMessageBox box(QMessageBox::Question,tr("Auto-load map"),tr("Auto-load map from new movie?"),
                                QMessageBox::Yes|QMessageBox::No,this);
                keepMap=box.exec()!=QMessageBox::Yes;
                if(movie || openRequested || take || inGame || scriptRunning)return tr("Cannot switch sequences now.");
            }else desired.clear();
        }
        if(doc[next].str("mapname").empty())
            out.replaceField(doc,next,"mapname",5,out.text((!keepMap && !desired.isEmpty()?desired:s.map).toUtf8()));
        auto after=out.encode();
        QString level;
        error=validate(after,level);
        if(!error.isEmpty())return error;
        if(keepMap)level=s.map;
        int privateCount=0;
        error=encodeOverrides(before,privateCount,copies);
        if(!error.isEmpty())return error;
        ClipDelete::OverrideScope saved;
        s.playIn=0;s.count=s.playEnd=ClipHistory::length(after);
        error=encodeOverrides(after,privateCount,copies);
        if(!error.isEmpty())return error;
        ClipHistory::Change step;step.label=tr("Set Current Sequence");
        step.from.frame=s.frame;step.from.sequenceMap=s.map;step.to.sequenceMap=level;
        step.from.selectedClips=timeline->clipIds;step.from.explicitEmptyClips=timeline->clipIds.isEmpty();
        step.to.explicitEmptyClips=true;
        step.from.binEdit=step.to.binEdit=true;step.from.binItems=binSelection();step.to.binItems<<id;
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        return finishStructure(step,before,after,0);
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
void requestSequence(QString id,bool askMap=false){
    auto error=setCurrentSequence(id,askMap);
    if(!error.isEmpty()){
        if(binDialog && binDialog->isVisible())binStatus->setText(error);
        else statusBar()->showMessage(error,7500);
    }
}
// CClipBrowserClientArea::OnRemoveClip: the Delete, keypad decimal and
// Backspace bindings record "Remove Clips" and select the first card after
// the removed ones, or the last remaining card.
QStringList binRemovalSuccessor()const{
    QStringList next;
    if(!binGrid)return next;
    bool removed=false;
    QString last;
    for(int i=0;i<binGrid->count();++i){
        auto row=binGrid->item(i);
        if(row->isSelected()){removed=true;continue;}
        last=row->data(Qt::UserRole).toString();
        if(removed && next.isEmpty())next<<last;
    }
    if(next.isEmpty() && removed && !last.isEmpty())next<<last;
    return next;
}
void removeBinClipsByKey(){
    if(!binDelete || !binDelete->isEnabled())return;
    changeClipBin(ClipBin::Remove,binSelection(),true);
}
void changeClipBin(ClipBin::Operation op,QStringList ids={},bool byKey=false){
    const auto successor=op==ClipBin::Remove && byKey?binRemovalSuccessor():QStringList();
    if(movie || openRequested || take || inGame)return;
    pause();
    QByteArray before,after;int count=0;
    QStringList selected;
    // The private override payload is signed against the entire file.
    // Write each snapshot's payload only after its bin array is final.
    QMap<int,int> copies;
    auto error=renderBase(before,nullptr,copies);
    if(error.isEmpty())error=writeExportSizes(before);
    if(error.isEmpty())error=ClipBin::change(before,op,ids,after,selected);
    if(error.isEmpty())error=SessionFile::encodeOverrides(before,count,copies);
    if(error.isEmpty())error=SessionFile::encodeOverrides(after,count,copies);
    if(error.isEmpty()){
        ClipHistory::Change step;
        step.label=op==ClipBin::Create?tr("Add Clip"):op==ClipBin::Remove?(byKey?tr("Remove Clips"):tr("Delete Clips")):tr("Add Clip(s) to Clip Bin");
        step.from.frame=s.frame;
        step.from.binEdit=step.to.binEdit=true;
        step.from.binItems=binSelection();step.to.binItems=op==ClipBin::Remove && byKey?successor:selected;
        step.from.selectedClips=step.to.selectedClips=timeline->clipIds;
        step.from.explicitEmptyClips=step.to.explicitEmptyClips=timeline->clipIds.isEmpty();
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        error=finishStructure(step,before,after,s.frame);
    }
    if(!error.isEmpty()){
        if(binDialog && binDialog->isVisible())binStatus->setText(error);
        else statusBar()->showMessage(error,6000);
    }
}
QString snapshotBinClips(Transfer::Source &b,QStringList ids={}){
    if(movie || openRequested || take || inGame || (ids.isEmpty() && (!binCopy || !binCopy->isEnabled())))return tr("Select film clips or sounds of one type.");
    SessionFile::Loaded snapshot;int count=0;
    auto error=renderSession(snapshot.data,count);
    if(!error.isEmpty())return error;
    try{
        QString warning;
        if(!snapshot.restore(warning) && !warning.isEmpty())return warning;
        dmx::Document doc(dmx::Bytes(snapshot.data.begin(),snapshot.data.end()));
        if(ids.isEmpty())ids=binSelection();
        if(ids.isEmpty())return tr("Select clips in the bin.");
        for(const auto &id:ids){
            int index=Transfer::find(doc,id);
            ClipPaste::graph(doc,doc[0].ref("activeClip"),index);
            auto length=ClipPaste::tick(doc,doc[index].ref("timeFrame"),"duration");
            if(length<=0 || b.extent+length>=INT_MAX)return tr("Invalid clip duration.");
            if(b.clip.isEmpty()){
                b.clip=id;b.sound=doc[index].type=="DmeSoundClip";
                b.label=ids.size()==1?ClipPaste::name(doc[index]):tr("%1 clips").arg(ids.size());
            }
            if(ids.size()>1){b.sequence<<id;b.offsets<<b.extent;}
            b.extent+=int(length);
        }
        b.data=snapshot.data;b.settings=snapshot.overrides;
        return {};
    }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
}
void copyBinClip(){
    Transfer::Source b;
    auto error=snapshotBinClips(b);
    if(!error.isEmpty()){binStatus->setText(error);return;}
    Transfer::buffer=b;pasteSetsAction->setEnabled(false);
    binStatus->setText(tr("Copied %1. Paste in the Clip Editor.").arg(b.label));
}
#include "clip_bin_actions.inl"
QString placeBinClips(QStringList ids,const Timestrip::BinDrop &dest,const Transfer::Source &payload,bool shift,bool replaceOnly=false,bool fromStrip=false){
    if(dest.index<0 || dest.index>=s.clips.size())return tr("The destination track has changed.");
    const auto target=s.clips[dest.index];
    QVector<ClipBin::Match> matches;
    int action=0;
    bool keep=true,move=false;
    if(!shift && !fromStrip){
        dmx::Document doc(dmx::Bytes(payload.data.begin(),payload.data.end()));
        if(replaceOnly){
            int film=doc[0].ref("activeClip"),parent=film;
            int track=ClipPaste::findTrack(doc,film,target.trackId,true,parent);
            if(track<0)return tr("The current movie has no film track.");
            QMap<QString,int> names;
            for(int c:doc[track].refs("children"))if(c>=0)++names[ClipPaste::name(doc[c]).toLower()];
            for(const auto &id:ids){
                int i=Transfer::find(doc,id);
                if(i<0 || i==film || doc[i].type!="DmeFilmClip")return tr("Select film clips other than the active movie.");
                auto name=ClipPaste::name(doc[i]);
                int n=names.value(name.toLower());
                if(!n)return tr("No timeline shot is named %1.").arg(name);
                if(n>1)return tr("More than one timeline shot is named %1. Rename the duplicates first.").arg(name);
                if(doc[i].ref("timeFrame")<0)return tr("Missing timing on %1.").arg(name);
            }
        }
        matches=ClipBin::collisions(doc,ids,target.trackId);
        if(replaceOnly && matches.size()!=ids.size())
            return tr("Select alternate shots. A selected clip is already on this timeline.");
        if(!matches.isEmpty()){
            auto film=s.film;
            action=chooseBinAction(doc,matches,keep,move,replaceOnly);
            if(s.film!=film || take || inGame || scriptRunning)return {};
            if(!action || movie || openRequested)return {};
            ids.clear();
            for(auto &m:matches)ids<<(action==1?m.source:m.target);
        }
    }
    QByteArray before,after;QMap<int,int> copies;int count=0,placed=0;
    auto error=renderBase(before,nullptr,copies);
    if(error.isEmpty())error=writeExportSizes(before);
    if(!error.isEmpty())return error;
    after=before;
    error=SessionFile::encodeOverrides(before,count,copies);
    if(!error.isEmpty())return error;
    ClipDelete::OverrideScope saved;
    if(action==2){
        error=mergeBinSets(after,payload,matches);
        for(auto &c:s.clips)if(c.id==ids.first()){placed=c.state.start;break;}
    }else if(action==1){
        error=ClipBin::replaceNamed(after,matches,target.trackId,keep,move,placed,replaceOnly);
    }else error=ClipBin::place(after,ids,target.trackId,dest.tick,placed,fromStrip);
    if(!error.isEmpty())return error;
    int length=ClipHistory::length(after);
    if(length<1)return tr("The resulting movie would be empty.");
    if(s.playEnd==s.count || s.playEnd>length)s.playEnd=length;
    if(s.playIn>=s.playEnd)s.playIn=0;
    s.count=length;
    if(action==2){
        SetDelete::SnapshotCameras cameras;
        error=SessionFile::encodeOverrides(after,count,{});
    }else error=SessionFile::encodeOverrides(after,count,copies);
    if(!error.isEmpty())return error;
    ClipHistory::Change step;
    step.label=fromStrip?tr("Reorder Shots"):action==2?tr("Add/Replace AnimationSets in Clips"):action==1?tr("Replace Clips"):tr("Drag Move Film Clips Operation");step.from.frame=s.frame;
    step.from.selectedClips=timeline->clipIds;step.from.explicitEmptyClips=timeline->clipIds.isEmpty();
    step.to.selectedClips=ids;step.to.selection=ids.first();
    if(cleanProject())step.from.generation=ClipHistory::journal.generation;
    return finishStructure(step,before,after,target.frameAt(placed));
}
void dropFilmRefs(QStringList ids,Timestrip::BinDrop dest,bool placed,bool shift){
    if(movie || openRequested || take || inGame || scriptRunning || timeline->mode || timeline->insideClip())return;
    pause();
    Transfer::Source payload;
    QString error;
    try{
        if(dest.copy || !placed)error=snapshotBinClips(payload,ids);
        if(error.isEmpty()){
            if(dest.copy)error=pasteFrom(payload,dest.index,dest.op,0,dest.frame);
            else error=placeBinClips(ids,dest,payload,shift,false,placed);
        }
    }catch(const std::exception &ex){error=QString::fromLocal8Bit(ex.what());}
    if(!error.isEmpty())statusBar()->showMessage(error,6000);
}
Transfer::Source binDrag;
bool beginBinPlacement(){
    if(timeline->mode){binStatus->setText(tr("Switch to the Clip Editor to place clips."));return false;}
    if(!binCopy->isEnabled())return false;
    pause();
    binDrag=Transfer::Source{};
    auto error=snapshotBinClips(binDrag);
    if(!error.isEmpty()){binDrag=Transfer::Source{};binStatus->setText(error);return false;}
    return true;
}
QWidget *clipDropWidget(QPoint global){
    // During capture the desktop lookup can miss the native host entirely.
    // Check the floating bin before the dock underneath it.
    auto hit=QApplication::widgetAt(global);
    if(hit && !hit->isWindow())return hit;
    for(QWidget *root:{static_cast<QWidget*>(binDialog),browserContainer->window(),timeline->window()}){
        if(!root || !root->isVisible() || (hit && root!=hit))continue;
        auto pos=root->mapFromGlobal(global);
        if(root->rect().contains(pos))return root->childAt(pos);
    }
    return hit;
}
void binPlacement(QMouseEvent *e,bool release){
    Timestrip::BinDrop dest;
    if(browser)browser->clearCut();
    if(e && !openRequested && !movie && !inGame && !take){
        auto global=e->globalPosition().toPoint();
        auto hit=clipDropWidget(global);
        if(hit==timeline)
            dest=timeline->binDestination(timeline->mapFromGlobal(global),e->modifiers()&Qt::ControlModifier,&binDrag);
        else if(browser && !binDrag.sound && browserContainer->isVisible() && hit && browserContainer->isAncestorOf(hit))
            dest=browser->cardCut(global,e->modifiers()&Qt::ControlModifier,!release);
        if(!release){
            if(browser)browser->showCut(dest,binDrag.sequence.isEmpty()?1:int(binDrag.sequence.size()));
            timeline->binHover=dest;timeline->update();
            binGrid->viewport()->setCursor(dest.lane<0?Qt::ForbiddenCursor:dest.copy?Qt::DragCopyCursor:Qt::DragMoveCursor);
            return;
        }
    }
    if(browser)browser->clearCut();
    timeline->clearBinHover();
    Transfer::Source payload=std::move(binDrag);
    if(!release || dest.lane<0)return;
    auto ids=payload.sequence;
    if(ids.isEmpty())ids<<payload.clip;
    QString error;
    try{
        error=dest.copy?pasteFrom(payload,dest.index,dest.op,dest.lane,dest.frame):placeBinClips(ids,dest,payload,e->modifiers()&Qt::ShiftModifier);
    }catch(const std::exception &ex){error=QString::fromLocal8Bit(ex.what());}
    if(!error.isEmpty())binStatus->setText(error);
}
void editBinClip(){
    auto ids=binSelection();if(ids.isEmpty())return;
    FieldData info={};
    if(!QtInspectInfo(-1,QByteArray::fromHex(ids.first().toLatin1()).constData(),info)){
        binStatus->setText(tr("This clip is no longer available."));return;
    }
    pinElement(info.handle,utf((const char*)info.value));
    // A tool window remains above its parent even when the parent is raised.
    // Move it clear of both viewer panes when the screen has enough space.
    const QRect inspector(elementSplit->mapToGlobal(QPoint()),elementSplit->size());
    const QRect grid=binDialog->frameGeometry();
    if(grid.intersects(inspector)){
        const auto screen=elementSplit->screen()->availableGeometry();
        for(int x:{inspector.right()+12,inspector.left()-grid.width()-12}){
            QRect next=grid;next.moveLeft(x);
            if(screen.contains(next)){binDialog->move(next.topLeft());break;}
        }
    }
    elements->window()->raise();elements->window()->activateWindow();elements->setFocus();
}
void buildBinDialog(){
    binDialog=new QDialog(this);
    binDialog->setWindowTitle(tr("Clip Bin"));binDialog->setObjectName("ClipBinWindow");
    auto layout=new QVBoxLayout(binDialog);layout->setContentsMargins(8,8,8,8);
    // resource/BxClipBrowserPage.res: the client area fills the page and the
    // Add, Edit and Delete buttons are stacked at its top-right edge.
    auto body=new QHBoxLayout;layout->addLayout(body,1);
    auto bar=new QVBoxLayout;bar->setSpacing(4);
    auto add=new QPushButton(tr("Add..."));binEdit=new QPushButton(tr("Edit..."));
    binDelete=new QPushButton(tr("Delete"));binCopy=new QPushButton(tr("Copy"));
    add->setObjectName("AddClip");binEdit->setObjectName("EditClip");binDelete->setObjectName("DeleteClip");
    auto link=new QPushButton(tr("Add Timeline Selection"));
    binRoot=new QPushButton(tr("Set Current Sequence"));
    connect(binRoot,&QPushButton::clicked,this,[this]{auto ids=binSelection();if(ids.size()==1)requestSequence(ids.first());});
    for(auto b:{add,binEdit,binDelete,binCopy,link,binRoot}){b->setAutoDefault(false);bar->addWidget(b);}
    bar->insertSpacing(3,8);
    bar->addStretch();
    add->setToolTip(tr("Create a five-second film clip in the bin"));
    binEdit->setToolTip(tr("Inspect the first selected clip in the Element Viewer"));
    binDelete->setToolTip(tr("Remove the selected references from the bin. Timeline placements stay intact."));
    binCopy->setToolTip(tr("Copy a shot or sound to paste on the timeline"));
    binRoot->setToolTip(tr("Make the selected film clip the saved session root and clear the current clip stack."));
    binGrid=new BinGrid;body->addWidget(binGrid,1);body->addLayout(bar);
    binGrid->setObjectName("BxClipBrowserClientArea");
    binGrid->setAccessibleName(tr("Session clips"));
    binGrid->setViewMode(QListView::IconMode);binGrid->setMovement(QListView::Static);
    binGrid->setResizeMode(QListView::Adjust);binGrid->setWrapping(true);
    binGrid->setGridSize(QSize(196,164));binGrid->setIconSize(QSize(180,100));
    binGrid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    binGrid->setSelectionMode(QAbstractItemView::ExtendedSelection);
    binGrid->setDragDropMode(QAbstractItemView::DropOnly);
    binGrid->beginPlacement=[this]{return beginBinPlacement();};
    binGrid->placement=[this](QMouseEvent *e,bool release){binPlacement(e,release);};
    binGrid->setToolTip(tr("Drag film clips to a cut to place them. For matching names, Shift-drag skips replacement. Ctrl-drag copies them. Drag sounds to a free sound track to copy."));
    binGrid->sourceTree=elements;
    binGrid->link=[this](QStringList ids){changeClipBin(ClipBin::Link,ids);};
    binStatus=new QLabel;binStatus->setTextFormat(Qt::PlainText);binStatus->setWordWrap(true);layout->addWidget(binStatus);
    connect(binGrid,&QListWidget::itemSelectionChanged,this,[this]{syncBinButtons();});
    connect(add,&QPushButton::clicked,this,[this]{changeClipBin(ClipBin::Create);});
    connect(link,&QPushButton::clicked,this,[this]{changeClipBin(ClipBin::Link,timeline->clipIds);});
    connect(binDelete,&QPushButton::clicked,this,[this]{changeClipBin(ClipBin::Remove,binSelection());});
    connect(binEdit,&QPushButton::clicked,this,[this]{editBinClip();});
    connect(binCopy,&QPushButton::clicked,this,[this]{copyBinClip();});
    connect(binGrid,&QListWidget::itemActivated,this,[this]{editBinClip();});
    binGrid->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(binGrid,&QListWidget::customContextMenuRequested,this,[=](QPoint point){
        // CClipBrowserClientArea::CreateActionMenu: #BxAdd always, #BxRemove
        // only with a selection. x64 commands follow a separator.
        QMenu menu(binDialog);menu.setObjectName("ActionMenu");
        menu.addAction(tr("&Add..."),add,&QPushButton::click)->setObjectName("add");
        if(!binGrid->selectedItems().isEmpty()){
            auto remove=menu.addAction(tr("&Remove"),binDelete,&QPushButton::click);
            remove->setObjectName("remove");remove->setEnabled(binDelete->isEnabled());
        }
        menu.addSeparator();
        for(auto b:{binEdit,binCopy,link,binRoot})menu.addAction(b->text(),b,&QPushButton::click)->setEnabled(b->isEnabled());
        menu.exec(binGrid->viewport()->mapToGlobal(point));
    });
    // CClipBrowserPage key bindings deleteclipr (Delete, keypad decimal) and
    // deleteclipl (Backspace) both run OnRemoveClip.
    for(auto key:{QKeySequence(Qt::Key_Delete),QKeySequence(Qt::KeypadModifier|Qt::Key_Period),
                  QKeySequence(Qt::KeypadModifier|Qt::Key_Comma),QKeySequence(Qt::Key_Backspace)})
        connect(new QShortcut(key,binDialog),&QShortcut::activated,this,[this]{removeBinClipsByKey();});
    connect(new QShortcut(QKeySequence::Copy,binDialog),&QShortcut::activated,binCopy,&QPushButton::click);
    binDialog->addAction(undoClipAction);binDialog->addAction(redoClipAction);
    binDialog->resize(800,408);
    binDialog->restoreGeometry(settings.value("ClipBin/geometry").toByteArray());
    connect(binDialog,&QDialog::finished,this,[this]{settings.setValue("ClipBin/geometry",binDialog->saveGeometry());});
}
void showClipBin(QStringList select={}){
    if(openRequested || movie)return;
    if(!binDialog)buildBinDialog();
    if(select.isEmpty())select=binSelection();
    try{
        auto rows=ClipBin::read(s.basis);
        QMap<QString,const Clip*> placed;
        for(const auto &c:s.clips)placed.insert(c.id,&c);
        QSignalBlocker guard(binGrid);binGrid->clear();
        for(auto &entry:rows){
            if(auto c=placed.value(entry.id)){
                entry.name=c->name;entry.ticks=c->state.duration;
                auto group=cameraGroups.constFind(entry.id);
                if(group!=cameraGroups.constEnd())entry.camera=group->cameras.value(group->selected).name;
            }
            auto pix=browser?browser->preview(entry.id):QPixmap();
            if(pix.isNull())pix=QPixmap::fromImage(ClipThumbnail::read(ClipThumbnail::path(s.modPath,entry.id)));
            if(pix.isNull()){
                pix=QPixmap(180,100);pix.fill(QColor(28,30,36));QPainter paint(&pix);
                paint.setPen(QColor(172,178,189));paint.drawText(pix.rect(),Qt::AlignCenter,entry.active?tr("Active Movie"):entry.type);
            }
            auto shortText=[this](QString text){return binGrid->fontMetrics().elidedText(text,Qt::ElideRight,178);};
            auto text=shortText(entry.name)+"\n"+shortText(entry.camera.isEmpty()?entry.type:tr("cam: %1").arg(entry.camera))+
                "\n"+tr("%1 s.").arg(entry.ticks/10000.,0,'f',3);// AddClipToList "%.3f s."
            auto item=new QListWidgetItem(QIcon(pix),text,binGrid);
            item->setData(Qt::UserRole,entry.id);item->setData(Qt::UserRole+1,entry.active);
            item->setData(Qt::UserRole+2,entry.type);
            item->setToolTip(Qt::convertFromPlainText(entry.name+"\n"+entry.type+"\n"+entry.camera));
            if(select.contains(entry.id))item->setSelected(true);
        }
    }catch(const std::exception &ex){QMessageBox::warning(this,tr("Clip Bin"),QString::fromLocal8Bit(ex.what()));return;}
    syncBinButtons();binDialog->show();binDialog->raise();binDialog->activateWindow();binGrid->setFocus();
    if(!binGrid->selectedItems().isEmpty())binGrid->scrollToItem(binGrid->selectedItems().first());
}
void captureClipBin(){
    auto &j=ClipHistory::journal;
    j.binOpen=binDialog && binDialog->isVisible();
    if(j.binOpen){j.binGeometry=binDialog->saveGeometry();j.binSelection=binSelection();}
}
void resumeClipBin(){
    auto &j=ClipHistory::journal;
    if(!binDialog)buildBinDialog();
    binDialog->restoreGeometry(j.binGeometry);
    showClipBin(j.basis.binEdit?j.basis.binItems:j.binSelection);
}
