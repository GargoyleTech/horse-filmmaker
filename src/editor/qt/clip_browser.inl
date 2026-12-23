// Clip browser: x64 port of the retail clip editor page.
// src/tools/ifm/clippages/clipbrowserpage.cpp (CClipBrowserPage: the Add.../Edit.../Delete
// page buttons, the right-click menu and the "Delete Clips" undo scope) and
// clipbrowserclientarea.cpp (CClipBrowserClientArea and CClipImagePanel: a card per clip
// with thumbnail, name, camera and duration, plus click / Ctrl / Shift selection).
// Retail lists bin clips with pre-rendered TGA thumbnails; the x64 build lists the
// session's film-track shots (lane 0; sound clips stay out like the retail bin) in a
// horizontal strip docked above the timeline rows, visible in Clip mode only.
// MOD/dmeclips stills take priority over temporary live viewport previews.
// The retail right-click menu shipped as placeholder items ("item1"/"item2"/"item3");
// this one reuses the timeline clip menu's shot operations instead.
class ClipBrowser;
QWidget *browserContainer=nullptr;
ClipBrowser *browser=nullptr;
QPushButton *browserBinButton=nullptr;
QLabel *browserDropHint=nullptr;
QPushButton *browserAddBtn=nullptr,*browserEditBtn=nullptr,*browserDeleteBtn=nullptr;
void browserOpenClip(int i){
    if(i<0 || i>=s.clips.size() || s.clips[i].lane)return;
    seek(s.clips[i].begin);
}
void browserOpenMenu(int i,const QPoint &pos,const QList<QString> &selected){
    if(i<0 || i>=s.clips.size() || s.clips[i].lane)return;
    const Clip c=s.clips[i];
    QMenu menu(this);
    // Same order as the timeline's shot menu (clip_menus.inl).
    menu.addAction(Timestrip::clipMenuTitle(c.name,tr("Film Clip"),int(selected.size())))->setEnabled(false);
    menu.addSeparator();
    auto start=menu.addAction(tr("Go to Start"));
    auto properties=menu.addAction(tr("Shot Properties..."));
    menu.addSeparator();
    auto cut=menu.addAction(timeline->clipBindings.caption(ClipBindings::Cut,tr("Cut")));
    auto copy=menu.addAction(timeline->clipBindings.caption(ClipBindings::Copy,tr("Copy")));
    auto paste=menu.addAction(timeline->filmPasteCaption());
    paste->setEnabled(canPasteClip(0) || Timestrip::setsReady());
    auto ripple=menu.addAction(timeline->clipBindings.caption(ClipBindings::Ripple,tr("Delete (Close Gap)")));
    auto remove=menu.addAction(tr("Delete and Leave Gap"));
    auto duplicate=menu.addAction(timeline->clipBindings.caption(ClipBindings::Duplicate,tr("Duplicate")));
    menu.addSeparator();
    shotLevelMenu(menu,selected);
    auto thumbnails=menu.addMenu(tr("Thumbnail"));
    auto still=thumbnails->addAction(tr("Set Thumbnail from Current Frame"));
    still->setEnabled(browser && browser->canCapture(c));
    thumbnailMenu(*thumbnails,selected);
    auto session=menu.addMenu(tr("Export && Session"));
    timeline->clipPropertyAction(*session,ClipBindings::ExportFilm);
    session->addAction(tr("Add to Clip Bin"),this,[this,selected]{changeClipBin(ClipBin::Link,selected);});
    if(selected.size()==1){
        session->addSeparator();
        timeline->clipPropertyAction(*session,ClipBindings::SetActiveMovie);
    }
    auto inspect=c.added?nullptr:menu.addAction(tr("Show in Element Viewer"));
    auto choice=menu.exec(pos);
    if(!choice)return;
    if(i>=s.clips.size() || s.clips[i].id!=c.id)return;
    if(choice==properties){shotProperties(i);return;}
    if(choice==inspect){inspectClip(i);return;}
    if(choice==start){seek(s.clips[i].begin);return;}
    if(choice==still){browser->savePreview(s.clips[i]);return;}
    if(choice==copy || choice==cut || choice==duplicate || choice==paste){
        menu.setParent(nullptr);
        timeline->editStructure(i,choice==copy?Timestrip::CopyClip:choice==cut?Timestrip::CutClip:
            choice==paste?Timestrip::PasteAtHead:selected.size()>1?Timestrip::DuplicateSelection:Timestrip::Duplicate);
        return;
    }
    if(choice==remove || choice==ripple)browserDeleteClips(selected,choice==ripple);
}
void browserDeleteClips(const QList<QString> &selected,bool ripple=false,bool black=false,int direction=1,
                        const QString &label={}){
    if(openRequested || movie || selected.isEmpty())return;
    QList<int> order;
    QSet<QString> requested(selected.cbegin(),selected.cend());
    for(int i=0;i<s.clips.size();++i)if(requested.contains(s.clips[i].id))order<<i;
    if(order.isEmpty() || order.size()!=requested.size())return;
    bool sounds=s.clips[order.first()].lane!=0;
    for(int i:order)if(bool(s.clips[i].lane)!=sounds || (sounds && (ripple || black)))return;
    std::stable_sort(order.begin(),order.end(),[&](int a,int b){return s.clips[a].begin<s.clips[b].begin;});
    pause();
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QString error;
    {
        // One document round trip removes every selected shot, so the whole
        // operation is a single undo step, like the retail "Delete Clips" scope.
        int privateCount=0;QMap<int,int> copies;
        QByteArray before,after;
        int frame=s.clips[order.first()].begin;
        error=renderBase(before,nullptr,copies);
        if(error.isEmpty())error=SessionFile::encodeOverrides(before,privateCount,copies);
        if(error.isEmpty()){
            after=before;
            error=deleteClipBatch(after,order,ripple,black);
        }
        if(error.isEmpty()){
            ClipHistory::Change step;
            step.label=black?tr("Replace with Black"):ripple?tr("Ripple Delete Shots"):
                !label.isEmpty()?label:tr("Delete Clips");
            step.from.frame=s.frame;
            step.from.selection=s.clips[order.first()].id;
            step.from.selectedClips=selected;
            // Browser cards are enumerated in film order. Retain the user's
            // actual keyboard endpoint for a backwards range after undo.
            if(browser && browser->hasFocus() && timeline->clipIds.size()==selected.size() &&
               std::all_of(timeline->clipIds.cbegin(),timeline->clipIds.cend(),[&](const QString &id){return requested.contains(id);}))
                step.from.selectedClips=timeline->clipIds;
            QString survivor;
            int index=direction<0?order.first():order.last();
            int adjacent=neighbour(index,direction);
            if(adjacent<0)adjacent=neighbour(direction<0?order.last():order.first(),-direction);
            if(adjacent>=0 && !requested.contains(s.clips[adjacent].id))survivor=s.clips[adjacent].id;
            step.to.selection=survivor;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            error=finishStructure(step,before,after,frame);
        }
    }
    QApplication::restoreOverrideCursor();
    if(!error.isEmpty()){QMessageBox::warning(this,tr("Clip Browser"),error);return;}
    if(browser){browser->clearSelection();browser->syncButtons();}
}
class ClipBrowserCard : public QFrame {
public:
    QString id;
    int begin=0,end=0;
    QPixmap thumb;
    bool selected=false,current=false,endpoint=false;
    QLabel *name,*camera,*duration;
    QString shotName,cameraName;
    void updateLabels(){
        name->setText(name->fontMetrics().elidedText(shotName,Qt::ElideRight,name->width()));
        camera->setText(camera->fontMetrics().elidedText(cameraName,Qt::ElideRight,camera->width()));
        duration->setText(s.time(qMax(0,end-begin)));
        setToolTip(Qt::convertFromPlainText(shotName+"\n"+cameraName+"\n"+duration->text()+
            tr("\nDrag to reorder, hold Ctrl to copy, or drop on Clip Bin to link.")));
    }
    ClipBrowserCard(QWidget *parent):QFrame(parent){
        setFixedSize(160,146);
        setFrameShape(QFrame::NoFrame);
        name=makeLabel(QColor(239,239,239),true);
        camera=makeLabel(QColor(168,173,183),false);
        duration=makeLabel(QColor(168,173,183),false);

    }
    QLabel *makeLabel(const QColor &color,bool bold){
        auto *label=new QLabel(this);label->setTextFormat(Qt::PlainText);
        label->setStyleSheet(QString("color:%1;background:transparent;").arg(color.name()));
        if(bold){QFont f=label->font();f.setBold(true);label->setFont(f);}
        return label;
    }
protected:
    void resizeEvent(QResizeEvent *event)override{
        QFrame::resizeEvent(event);
        if(height()>=120){
            name->setGeometry(5,height()-52,150,16);
            camera->setGeometry(5,height()-36,150,16);
            duration->setGeometry(5,height()-20,150,16);
            camera->show();
        }else{
            int left=height()>=32?50:5;
            const bool three=height()>=4+3*qMax(14,fontMetrics().height());
            int line=qBound(1,(height()-4)/(three?3:2),16);
            const int w=width()-left-4;
            name->setGeometry(left,2,w,line);
            camera->setGeometry(left,2+line,w,line);
            camera->setVisible(three);
            duration->setGeometry(left,2+(three?2:1)*line,w,line);
        }
        updateLabels();
    }
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);
        p.fillRect(rect(),selected?QColor(52,58,76):QColor(41,42,48));
        QRect t=height()>=120?QRect(5,5,width()-10,height()-62):
            height()>=32?QRect(5,5,40,height()-10):QRect();
        if(!t.isEmpty()){
            p.fillRect(t,QColor(28,30,36));
            if(!thumb.isNull()){
                QPixmap scaled=thumb.scaled(t.size(),Qt::KeepAspectRatio,Qt::SmoothTransformation);
                p.drawPixmap(QPoint(t.center().x()-scaled.width()/2,t.center().y()-scaled.height()/2),scaled);
            }else{
                p.setPen(QColor(150,155,166));
                p.drawText(t,Qt::AlignCenter,height()>=120?tr("No preview"):tr("?"));
            }
        }
        p.setPen(QPen(selected?QColor(255,194,81):current?QColor(94,118,182):QColor(70,72,80),selected||current?2:1));
        p.drawRect(rect().adjusted(0,0,-1,-1));
        if(endpoint && parentWidget()->hasFocus()){
            p.setPen(QPen(QColor(255,239,193),1,Qt::DotLine));
            p.drawRect(rect().adjusted(2,2,-3,-3));
        }
    }
};
class ClipBrowser : public QWidget {
    Editor *host;
    QPushButton *editBtn,*deleteBtn;
    struct ShotInfo {QString id,name,camera;int begin=0,end=0;};
    QList<ClipBrowserCard*> cards;
    int pivot=-1,currentIdx=-1;
    QByteArray signature;
    QScrollArea *area=nullptr;
    QMap<QString,QPixmap> thumbs;
    QMap<QString,int> captured;
    QSet<QString> saved;
    QString rangeAnchor;
    bool extending=false;
    static QString cameraFor(const Clip &c){
        auto group=cameraGroups.constFind(c.id);
        if(group==cameraGroups.constEnd() || group->cameras.isEmpty())return QString();
        auto cam=group->cameras.constFind(group->selected);
        if(cam==group->cameras.constEnd())cam=group->cameras.constBegin();
        return cam->name;
    }
    int cardIndexAt(const QPoint &pos)const{
        for(int i=0;i<cards.size();++i)if(cards[i]->geometry().contains(pos))return i;
        return -1;
    }
    void rebuild(const QVector<ShotInfo> &shots){
        const auto anchor=rangeAnchor;
        while(QLayoutItem *item=layout()->takeAt(0)){
            auto *widget=item->widget();
            delete item;
            if(widget)widget->deleteLater();
        }
        cards.clear();pivot=-1;currentIdx=-1;
        for(const auto &in:shots){
            auto *card=new ClipBrowserCard(this);
            card->id=in.id;card->begin=in.begin;card->end=in.end;
            card->selected=host->timeline->hasClip(in.id);
            if(!thumbs.contains(in.id)){
                auto image=ClipThumbnail::read(ClipThumbnail::path(s.modPath,in.id));
                if(!image.isNull()){saved.insert(in.id);thumbs[in.id]=QPixmap::fromImage(image);}
            }
            auto pix=thumbs.constFind(in.id);
            if(pix!=thumbs.constEnd())card->thumb=*pix;
            card->shotName=in.name;
            card->cameraName=in.camera.isEmpty()?tr("no camera"):tr("cam: %1").arg(in.camera);
            card->setAccessibleName(in.name);
            card->updateLabels();
            layout()->addWidget(card);
            cards<<card;
        }
        updateViewportSize();
        syncSelection();
        restoreAnchor(anchor);
        refreshCurrent();
    }
    void refreshCurrent(bool presented=false,bool refined=false){
        int idx=-1;
        for(int i=0;i<cards.size();++i)
            if(s.frame>=cards[i]->begin && s.frame<cards[i]->end){idx=i;break;}
        if(idx!=currentIdx){
            if(currentIdx>=0 && currentIdx<cards.size()){cards[currentIdx]->current=false;cards[currentIdx]->update();}
            currentIdx=idx;
            if(idx>=0){cards[idx]->current=true;cards[idx]->update();}
        }
        if(!presented || idx<0 || host->shown!=s.frame || !host->viewport || host->viewport->frame.isNull())return;
        ClipBrowserCard *card=cards[idx];
        if(saved.contains(card->id) || (!refined && captured.value(card->id,-1)==s.frame))return;
        QImage scaled=host->viewport->gateImage().scaled(180,100,Qt::KeepAspectRatio,Qt::SmoothTransformation);
        if(scaled.isNull())return;
        QPixmap pix=QPixmap::fromImage(scaled);
        thumbs[card->id]=pix;
        captured.insert(card->id,s.frame);
        card->thumb=pix;card->update();
    }
    void updateViewportSize(){
        if(!area)return;
        int h=qMax(1,area->viewport()->height());
        int cardHeight=qMax(1,qMin(146,h-6));
        layout()->setContentsMargins(6,3,6,3);
        for(auto *card:cards)card->setFixedHeight(cardHeight);
        setFixedSize(qMax(140,12+cards.size()*166),h);
    }
public:
    void setScrollArea(QScrollArea *scrollArea){
        area=scrollArea;
        area->viewport()->installEventFilter(this);
        updateViewportSize();
    }
    int scrollPosition()const{return area?area->horizontalScrollBar()->value():0;}
    QString selectionAnchor()const{return rangeAnchor;}
    void restoreAnchor(const QString &anchor){
        if(!anchor.isEmpty() && host->timeline->hasClip(anchor))rangeAnchor=anchor;
    }
    void restoreScrollPosition(int value,bool reveal,const QString &anchor){
        if(!area)return;
        syncSelection();
        restoreAnchor(anchor);
        area->horizontalScrollBar()->setValue(value);
        if(reveal && pivot>=0 && pivot<cards.size())area->ensureWidgetVisible(cards[pivot],4,0);
    }
    void syncSelection(){
        const auto &ids=host->timeline->clipIds;
        pivot=-1;
        for(int i=0;i<cards.size();++i){
            auto card=cards[i];
            bool on=host->timeline->hasClip(card->id);
            if(on && !ids.isEmpty() && ids.last()==card->id)pivot=i;
            if(card->selected!=on || card->endpoint!=(pivot==i)){
                card->selected=on;card->endpoint=pivot==i;card->update();
            }
        }
        if(!extending)rangeAnchor=pivot>=0?cards[pivot]->id:QString();
        syncButtons();
    }
    QString selectionSummary;
    void showSelectionSummary(){
        auto hint=host->browserDropHint;
        if(!hint)return;
        hint->setPalette(host->browserContainer->palette());
        hint->setText(selectionSummary);
    }
    void syncButtons(){
        int count=0;
        qint64 duration=0;
        for(auto card:cards)if(card->selected){
            ++count;duration+=qMax(0,card->end-card->begin);
        }
        selectionSummary=count>1?tr("%1 shots    %2").arg(count).arg(s.time(int(qMin<qint64>(duration,INT_MAX)))):QString();
        if(!dragging)showSelectionSummary();
        bool on=count>0;
        if(editBtn)editBtn->setEnabled(on);
        if(deleteBtn)deleteBtn->setEnabled(on);
    }
    TimelineBindings browserKeys;
    explicit ClipBrowser(Editor *e,QPushButton *edit,QPushButton *del):host(e),editBtn(edit),deleteBtn(del){
        auto *flow=new QHBoxLayout(this);
        flow->setContentsMargins(6,6,6,6);flow->setSpacing(6);
        setFocusPolicy(Qt::StrongFocus);
        setAccessibleName(tr("Clip Browser"));
        // Follow the editor's remapped shortcuts without forwarding unrelated
        // timeline commands or changing the browser's default gap operation.
        for(auto cmd:{ClipBindings::DeleteRight,ClipBindings::DeleteLeft,ClipBindings::Ripple,
                      ClipBindings::SelectAll,ClipBindings::Deselect,ClipBindings::Toggle,
                      ClipBindings::Cut,ClipBindings::Copy,ClipBindings::Duplicate,ClipBindings::Paste}){
            auto binding=host->timeline->clipBindings.actions.at(cmd);
            auto local=new QAction(this);
            auto sync=[binding,local]{local->setShortcut(binding->shortcut());local->setEnabled(binding->isEnabled());};
            connect(binding,&QAction::changed,local,sync);sync();
            browserKeys.actions.append(local);
            connect(local,&QAction::triggered,this,[this,cmd]{
                auto strip=host->timeline;
                if(host->openRequested || host->movie || strip->mode || strip->insideClip())return;
                if(cmd==ClipBindings::SelectAll){strip->selectTrackClips(0,0);return;}
                if(cmd==ClipBindings::Deselect){clearSelection();return;}
                if(cmd==ClipBindings::DeleteRight || cmd==ClipBindings::DeleteLeft || cmd==ClipBindings::Ripple){
                    // CClipBrowserClientArea::OnRemoveClip names its keyboard
                    // undo scope "Remove Clips"; the Delete button keeps "Delete Clips".
                    host->browserDeleteClips(selectedIds(),cmd==ClipBindings::Ripple,false,cmd==ClipBindings::DeleteLeft?-1:1,
                        cmd==ClipBindings::Ripple?QString():tr("Remove Clips"));
                    return;
                }
                if(pivot<0){
                    if(cmd==ClipBindings::Paste && canPasteClip(0))host->editTimeline(-1,13,0,s.frame);
                    return;
                }
                const auto stroke=strip->clipBindings.original.at(cmd);
                QKeyEvent edit(QEvent::KeyPress,stroke.key(),stroke.keyboardModifiers());
                strip->clipShortcut(&edit);
            });
        }
    }
    void framePresented(bool refined){
        if(host->timeline->mode==0 || isVisible())refreshCurrent(true,refined);
    }
    QPixmap preview(const QString &id)const{return thumbs.value(id);}
    bool canCapture(const Clip &c)const{
        return !host->movie && !host->openRequested && !c.lane && host->shown==s.frame &&
            s.frame>=c.begin && s.frame<c.end && host->viewport && !host->viewport->frame.isNull() &&
            !ClipThumbnail::path(s.modPath,c.id).isEmpty();
    }
    QString storePreview(const QString &id,const QImage &image){
        QImage result;
        auto error=ClipThumbnail::save(ClipThumbnail::path(s.modPath,id),image,result);
        if(!error.isEmpty())return error;
        saved.insert(id);thumbs[id]=QPixmap::fromImage(result);
        for(auto card:cards)if(card->id==id){card->thumb=thumbs[id];card->update();}
        host->timeline->update();
        return {};
    }
    void savePreview(const Clip &c){
        if(!canCapture(c))return;
        const auto file=ClipThumbnail::path(s.modPath,c.id);
        auto error=storePreview(c.id,host->viewport->gateImage());
        if(!error.isEmpty()){QMessageBox::warning(host,tr("Shot Thumbnail"),error);return;}
        host->thumbnailPending.remove(c.id);
        host->statusBar()->showMessage(tr("Saved thumbnail to %1").arg(QDir::toNativeSeparators(file)),6000);
    }
    void refreshTimes(){
        for(auto card:cards)card->updateLabels();
        syncButtons();
    }
    void refresh(){
        QVector<ShotInfo> shots;
        for(const auto &c:s.clips)if(!c.lane){
            ShotInfo in;in.id=c.id;in.name=c.name;in.camera=cameraFor(c);in.begin=c.begin;in.end=c.end;
            shots<<in;
        }
        std::stable_sort(shots.begin(),shots.end(),[](const ShotInfo &a,const ShotInfo &b){return a.begin<b.begin;});
        QByteArray sig;
        for(const auto &in:shots){
            sig+=in.id.toLatin1();sig+=' ';
            sig+=QByteArray::number(in.begin);sig+=' ';
            sig+=QByteArray::number(in.end);sig+=' ';
            sig+=in.name.toUtf8();sig+=' ';
            sig+=in.camera.toUtf8();sig+='\n';
        }
        if(sig!=signature){signature=sig;rebuild(shots);return;}
        refreshCurrent();
    }
    QList<QString> selectedIds()const{
        QList<QString> out;
        for(auto *card:cards)if(card->selected)out<<card->id;
        return out;
    }
    void clearSelection(){
        host->timeline->setClipIds({});
    }
    void selectCard(int i,Qt::KeyboardModifiers mods){
        if(i<0 || i>=cards.size())return;
        auto strip=host->timeline;
        const QString id=cards[i]->id;
        strip->clearClipMark();
        int anchor=-1;
        if(mods&Qt::ShiftModifier)
            for(int j=0;j<cards.size();++j)if(cards[j]->id==rangeAnchor){anchor=j;break;}
        if(anchor>=0){
            QStringList ids=(mods&Qt::ControlModifier)?strip->clipIds:QStringList{};
            for(int j=qMin(anchor,i);j<=qMax(anchor,i);++j)ids<<cards[j]->id;
            ids.removeAll(id);ids<<id;
            QScopedValueRollback<bool> keep(extending,true);
            strip->setClipIds(ids);
        }else if(mods&Qt::ControlModifier){
            auto ids=pivot>=0?strip->clipIds:QStringList{};
            if(!ids.removeAll(id))ids<<id;
            strip->setClipIds(ids);
        }else{
            rangeAnchor=id;
            strip->setClipIds({id});
        }
        if(area)area->ensureWidgetVisible(cards[i],4,0);
    }
    void backgroundPress(QMouseEvent *e){
        setFocus(Qt::MouseFocusReason);
        if(e->button()==Qt::LeftButton && !(e->modifiers()&(Qt::ShiftModifier|Qt::ControlModifier))){
            host->timeline->clearClipMark();clearSelection();
        }else if(e->button()==Qt::RightButton){
            auto ids=selectedIds();
            QMenu menu(this);
            auto add=menu.addAction(tr("Add..."));
            auto remove=ids.isEmpty()?nullptr:menu.addAction(tr("Delete Selected Shots and Leave Gap"));
            auto choice=menu.exec(e->globalPosition().toPoint());
            if(!choice)return;
            if(choice==add)host->browserAddShot();
            else if(choice==remove && ids==selectedIds())host->browserDeleteClips(ids);
        }
    }
    bool navigation(QKeyEvent *e)const{
        if(cards.isEmpty() || (e->modifiers()&~(Qt::ShiftModifier|Qt::KeypadModifier)))return false;
        switch(e->key()){
        case Qt::Key_Home:case Qt::Key_End:case Qt::Key_Left:case Qt::Key_Right:return true;
        case Qt::Key_Return:case Qt::Key_Enter:return pivot>=0;
        default:return false;
        }
    }
protected:
    bool event(QEvent *e)override{
        if(e->type()==QEvent::UngrabMouse || e->type()==QEvent::Hide || e->type()==QEvent::FocusOut)cancelDrag();
        if(dragging && (e->type()==QEvent::ShortcutOverride || e->type()==QEvent::KeyPress) &&
           static_cast<QKeyEvent*>(e)->key()==Qt::Key_Escape){
            if(e->type()==QEvent::KeyPress)cancelDrag();
            e->accept();return true;
        }
        if((e->type()==QEvent::FocusOut || e->type()==QEvent::FocusIn) && pivot>=0 && pivot<cards.size())
            cards[pivot]->update();
        if(e->type()==QEvent::FocusOut || e->type()==QEvent::Hide)browserKeys.reset();
        if(!dragging && (e->type()==QEvent::ShortcutOverride || e->type()==QEvent::KeyPress) &&
           browserKeys.route(static_cast<QKeyEvent*>(e)))return true;
        if(e->type()==QEvent::ShortcutOverride && navigation(static_cast<QKeyEvent*>(e))){
            e->accept();return true;
        }
        return QWidget::event(e);
    }
    bool eventFilter(QObject *object,QEvent *event)override{
        if(area && object==area->viewport()){
            if(event->type()==QEvent::Resize)updateViewportSize();
            if(event->type()==QEvent::MouseButtonPress){
                backgroundPress(static_cast<QMouseEvent*>(event));return true;
            }
            if(event->type()==QEvent::Wheel){
                auto wheel=static_cast<QWheelEvent*>(event);
                auto bar=area->horizontalScrollBar();
                if(bar->maximum()>0 && !wheel->angleDelta().x() && !wheel->pixelDelta().x()){
                    if(wheel->pixelDelta().y())bar->setValue(bar->value()-wheel->pixelDelta().y());
                    else bar->setValue(bar->value()-qRound(wheel->angleDelta().y()*166./120));
                    wheel->accept();return true;
                }
            }
        }
        return QWidget::eventFilter(object,event);
    }
    // Keep mouse handling in the editor pump, as BinGrid does.
    QPoint pressAt;
    QString pressedId;
    QStringList moving;
    bool dragging=false,collapseOnClick=false,toggleOnClick=false;
    QWidget *cutMarker=nullptr;
    void cancelDrag(){
        pressedId.clear();moving.clear();collapseOnClick=false;
        if(!dragging)return;
        dragging=false;unsetCursor();clearCut();host->timeline->clearBinHover();
    }
public:
    void clearCut(){
        if(cutMarker)cutMarker->hide();
        showSelectionSummary();
    }
    void showCut(const Timestrip::BinDrop &dest,int count,bool link=false){
        if(!link && dest.lane!=0)return;
        auto hint=host->browserDropHint;
        QString label=link?tr("Link to Clip Bin"):dest.copy?tr("Copy"):tr("Move");
        label+=count==1?tr("  1 shot"):tr("  %1 shots").arg(count);
        if(!link)label+=tr("    Cut  %1").arg(s.time(dest.frame));
        auto palette=hint->palette();
        palette.setColor(QPalette::WindowText,link?QColor(154,213,161):dest.copy?QColor(101,202,234):QColor(255,193,79));
        hint->setPalette(palette);
        hint->setText(hint->fontMetrics().elidedText(label,Qt::ElideRight,hint->width()));
    }
    Timestrip::BinDrop cardCut(QPoint global,bool copy,bool scroll){
        Timestrip::BinDrop dest;
        if(cards.isEmpty() || !area || !isVisible())return dest;
        auto viewport=area->viewport();
        QPoint v=viewport->mapFromGlobal(global);
        if(!viewport->rect().contains(v))return dest;
        auto bar=area->horizontalScrollBar();
        if(scroll && (v.x()<16 || v.x()>=viewport->width()-16))
            bar->setValue(bar->value()+(v.x()<16?-20:20));
        int x=mapFromGlobal(global).x(),slot=0;
        while(slot<cards.size() && x>cards[slot]->geometry().center().x())++slot;
        bool after=slot==cards.size();
        auto card=cards[after?slot-1:slot];
        int index=host->timeline->clipIndexOf(card->id);
        if(index<0)return dest;
        const auto &clip=s.clips[index];
        dest.index=index;dest.lane=0;dest.copy=copy;
        dest.op=after?Timestrip::PasteAfter:Timestrip::PasteBefore;
        dest.tick=after?clip.state.end():clip.state.start;
        dest.frame=after?clip.end:clip.begin;
        if(!cutMarker){
            cutMarker=new QWidget(this);
            cutMarker->setAttribute(Qt::WA_TransparentForMouseEvents);
            cutMarker->setObjectName("ClipBrowserCut");
        }
        cutMarker->setStyleSheet(copy?"background:#65caea":"background:#ffc14f");
        cutMarker->setGeometry(after?card->geometry().right()+2:card->x()-5,2,4,height()-4);
        cutMarker->show();cutMarker->raise();
        return dest;
    }
private:
    void dragCards(QMouseEvent *e,bool release){
        const auto global=e->globalPosition().toPoint();
        auto hit=host->clipDropWidget(global);
        auto over=[&](QWidget *w){return w && hit && (w==hit || w->isAncestorOf(hit));};
        bool activate=moving.size()==1 && (over(host->viewport) || over(host->secondary));
        bool link=over(host->browserBinButton) || over(host->binGrid);
        bool copy=e->modifiers()&Qt::ControlModifier;
        auto strip=host->timeline;
        Timestrip::BinDrop dest;
        Transfer::Source payload;
        clearCut();
        if(over(area->viewport()))dest=cardCut(global,copy,!release);
        else if(hit==strip){
            payload.label=tr("%n shot(s)",nullptr,moving.size());
            dest=strip->binDestination(strip->mapFromGlobal(global),copy,&payload);
        }
        if(!release){
            if(activate){
                host->browserDropHint->setText(tr("Set Active Movie"));
                strip->clearBinHover();setCursor(Qt::DragLinkCursor);return;
            }
            showCut(dest,moving.size(),link);
            strip->binHover=dest;strip->update();
            setCursor(link?Qt::DragLinkCursor:dest.lane<0?Qt::ForbiddenCursor:copy?Qt::DragCopyCursor:Qt::DragMoveCursor);
            return;
        }
        auto ids=moving;cancelDrag();
        if(ids.isEmpty() || ids!=selectedIds() || host->movie || host->openRequested || host->inGame || host->take || strip->mode || strip->insideClip())return;
        if(activate){host->requestSequence(ids.first());return;}
        if(link){host->changeClipBin(ClipBin::Link,ids);return;}
        if(dest.lane!=0)return;
        host->pause();
        QString error;
        try{
            if(copy){
                error=host->snapshotBinClips(payload,ids);
                if(error.isEmpty())error=host->pasteFrom(payload,dest.index,dest.op,0,dest.frame);
            }else error=host->placeBinClips(ids,dest,payload,true,false,true);
        }catch(const std::exception &ex){error=QString::fromLocal8Bit(ex.what());}
        if(!error.isEmpty())host->statusBar()->showMessage(error,6000);
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(!(e->buttons()&Qt::LeftButton)){cancelDrag();return;}
        if(pressedId.isEmpty())return;
        if(!dragging){
            if((e->globalPosition().toPoint()-pressAt).manhattanLength()<QApplication::startDragDistance())return;
            if(!host->timeline->hasClip(pressedId)){cancelDrag();return;}
            moving=selectedIds();dragging=true;
        }
        dragCards(e,false);
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if(e->button()!=Qt::LeftButton)return;
        if(dragging){dragCards(e,true);return;}
        if(collapseOnClick && host->timeline->hasClip(pressedId)){
            QStringList ids=host->timeline->clipIds;
            if(toggleOnClick)ids.removeAll(pressedId);else ids={pressedId};
            host->timeline->setClipIds(ids);
        }
        cancelDrag();
    }
    void mousePressEvent(QMouseEvent *e)override{
        cancelDrag();
        int i=cardIndexAt(e->pos());
        if(i<0){backgroundPress(e);return;}
        auto strip=host->timeline;
        auto id=cards[i]->id;
        int index=strip->clipIndexOf(id);if(index<0)return;
        setFocus(Qt::MouseFocusReason);
        strip->clearClipMark();
        if(e->button()==Qt::RightButton){
            if(!cards[i]->selected)strip->setClipIds({id});
            host->browserOpenMenu(index,mapToGlobal(e->pos()),selectedIds());
            return;
        }
        if(e->button()!=Qt::LeftButton)return;
        pressAt=e->globalPosition().toPoint();pressedId=id;
        if(cards[i]->selected && !(e->modifiers()&Qt::ShiftModifier)){
            toggleOnClick=e->modifiers()&Qt::ControlModifier;
            collapseOnClick=true;
        }else selectCard(i,e->modifiers());
    }
    void mouseDoubleClickEvent(QMouseEvent *e)override{
        cancelDrag();
        if(e->button()!=Qt::LeftButton)return;
        int i=cardIndexAt(e->pos());
        if(i<0)return;
        auto id=cards[i]->id;
        host->timeline->setClipIds({id});
        host->browserOpenClip(host->timeline->clipIndexOf(id));
    }
    void keyPressEvent(QKeyEvent *e)override{
        if(navigation(e)){
            const int last=int(cards.size())-1;
            int i=pivot>=0?pivot:qMax(0,currentIdx);
            if(e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter){
                host->browserOpenClip(host->timeline->clipIndexOf(cards[i]->id));return;
            }
            if(e->key()==Qt::Key_Home)i=0;
            else if(e->key()==Qt::Key_End)i=last;
            else if(pivot>=0)i=qBound(0,i+(e->key()==Qt::Key_Left?-1:1),last);
            selectCard(i,e->modifiers());return;
        }
        QWidget::keyPressEvent(e);
    }
};
#include "thumbnail_rebuild.inl"
QWidget *buildClipBrowser(){
    browserContainer=new QWidget;
    browserContainer->setObjectName("ClipBrowserStrip");
    browserContainer->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);
    auto *outer=new QVBoxLayout(browserContainer);
    outer->setContentsMargins(0,0,0,0);outer->setSpacing(0);
    auto *bar=new QWidget(browserContainer);
    auto *row=new QHBoxLayout(bar);
    row->setContentsMargins(6,3,6,1);row->setSpacing(6);
    browserAddBtn=new QPushButton(tr("Add..."),bar);
    browserEditBtn=new QPushButton(tr("Edit..."),bar);
    browserDeleteBtn=new QPushButton(tr("Delete"),bar);
    browserAddBtn->setToolTip(tr("Add a new shot at the end of the film"));
    browserEditBtn->setToolTip(tr("Open the properties of the first selected shot"));
    browserDeleteBtn->setToolTip(tr("Delete the selected shots"));
    for(auto *b:{browserAddBtn,browserEditBtn,browserDeleteBtn})b->setMaximumHeight(22);
    row->addWidget(browserAddBtn);row->addWidget(browserEditBtn);row->addWidget(browserDeleteBtn);
    browserDropHint=new QLabel(bar);
    browserDropHint->setObjectName("BrowserDropHint");
    browserDropHint->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    browserDropHint->setAlignment(Qt::AlignCenter);
    row->addWidget(browserDropHint,1);
    auto binButton=browserBinButton=new QPushButton(tr("Clip Bin"),bar);
    binButton->setToolTip(tr("Open the session Clip Bin or drag shots here to add them"));
    binButton->setMaximumHeight(22);row->addWidget(binButton);
    connect(binButton,&QPushButton::clicked,this,[this]{showClipBin();});
    outer->addWidget(bar);
    auto *area=new QScrollArea(browserContainer);
    area->setObjectName("ClipBrowserArea");
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setWidgetResizable(false);
    area->setMaximumHeight(172);
    area->setMinimumHeight(0);
    area->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
    browser=new ClipBrowser(this,browserEditBtn,browserDeleteBtn);
    timeline->addToBin=[this](QStringList ids){changeClipBin(ClipBin::Link,ids);};
    timeline->thumbnailActions=[this](QMenu &menu,QStringList ids){thumbnailMenu(menu,ids);};
    timeline->shotLevelActions=[this](QMenu &menu,QStringList ids){shotLevelMenu(menu,ids);};
    timeline->selectionChangedInClips=[this]{browser->syncSelection();};
    timeline->replaceShots=[this](QStringList ids,bool black){browserDeleteClips(ids,false,black);};
    timeline->deletePicture=[this](QStringList ids,int direction){browserDeleteClips(ids,true,false,direction);};
    timeline->editGap=[this](int frame,int op){changeFilmGap(frame,op);};
    timeline->deleteSelectedClips=[this](QStringList ids,bool ripple){browserDeleteClips(ids,ripple);};
    area->setWidget(browser);
    browser->setScrollArea(area);
    outer->addWidget(area,1);
    browserContainer->setVisible(false);
    connect(browserAddBtn,&QPushButton::clicked,this,[this]{browserAddShot();});
    connect(browserEditBtn,&QPushButton::clicked,this,[this]{browserEditClip();});
    connect(browserDeleteBtn,&QPushButton::clicked,this,[this]{browserDeleteClips(browser->selectedIds());});
    return browserContainer;
}
void clipBrowserMode(int n){
    refreshPositionActions();
    if(browserContainer)browserContainer->setVisible(n==0 && !timeline->insideClip() && settings.value("Timeline/ClipBrowser",true).toBool());
    if(browser){browser->refresh();browser->syncButtons();}
}
void browserAddShot(){
    if(openRequested || movie)return;
    int last=-1;
    for(int i=0;i<s.clips.size();++i)
        if(!s.clips[i].lane && (last<0 || s.clips[i].state.start>s.clips[last].state.start))last=i;
    if(last<0){statusBar()->showMessage(tr("The session has no shots to extend."),5000);return;}
    // The existing "Insert Shot After" flow: duration dialog with a five second
    // default, then insertShot names the clip "shotN" with a unique suffix.
    // The undo step keeps the retail AddNewFilmClipToSequence name.
    structureLabel=tr("Add New Film Clip To Sequence");
    editTimeline(last,5,0,s.frame);
    structureLabel.clear();
}
void browserEditClip(){
    if(!browser)return;
    const QList<QString> selected=browser->selectedIds();
    if(selected.isEmpty())return;
    // Cards are returned in timeline order, but retail edits the first item
    // in selection order. Keep that distinction when Ctrl-selecting shots.
    for(const auto &id:timeline->clipIds){
        if(!selected.contains(id))continue;
        int i=timeline->clipIndexOf(id);
        if(i>=0){shotProperties(i);return;}
    }
}
