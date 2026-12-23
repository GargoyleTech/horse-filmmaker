import os,sys,subprocess,shutil,runpy,time
from pathlib import Path
d=Path(__file__).resolve().parent
os.chdir(d)
root=d.parents[1]
rt=root/'modules/x64_runtime'
editor=root/'modules/x64_qt/editor'
host=root.parents[1]/'SFM decomp/build/x64_runtime'
hook=r"""
    static int stage282=0;
    static QString id282;
    static int depth282=0;
    auto path282=qEnvironmentVariable("SFM_TEST282");
    if(!path282.isEmpty() && !window->openRequested && window->shown==s.frame && s.film && s.shotId!=-1){
        auto report=[&](QString text){QFile log(path282+"/report.log");log.open(QIODevice::Append);log.write((text+"\n").toUtf8());};
        QString error;
        int extra=0;
        if(!window->probe282(stage282,report))return false;
        ++stage282;
    }
"""
if 'build' in sys.argv:
 sys.path.insert(0,str(editor.parent))
 from qt6 import includes
 src=(editor/'editor.cpp').read_text(encoding='utf8')
 shutil.copyfile("ifm_host.lib","host282.lib")
 assert src.count('    window->tick();')==1
 Path('round282.cpp').write_text(src.replace('    friend bool QtPump(EditorRequest &);','''    friend bool QtPump(EditorRequest &);
    bool probe282(int stage,std::function<void(QString)> report){
        static int phase=0;
        if(phase++)return false;
        // Everything runs from timers inside the Comic Editor's modal exec();
        // showComic() returns once the last step accepts the dialog.
        struct Ctx {
            QPointer<QDialog> dlg;QPointer<QGraphicsView> view;QPointer<QGraphicsScene> scene;QPointer<QUndoStack> hist;
            QPointer<QComboBox> pageBox,layoutBox,panelBox,zoomBox,artBox;QPointer<QLabel> hud;
            QList<std::function<void()>> steps;int at=0;bool finished=false;
            int idA=0,idB=0,idC=0,idD=0,base=0,pages0=0;QPointF pA,pB,pC;
        };
        auto c=std::make_shared<Ctx>();
        auto pass=[](bool b){return QString(b?"PASS ":"FAIL ");};
        auto add=[c](std::function<void()> f){c->steps.append(f);};
        auto letters=[c]{QList<QGraphicsItem*> r;if(c->scene)for(auto i:c->scene->items(Qt::AscendingOrder))if(i->data(1).isValid())r<<i;return r;};
        auto labelOf=[](QGraphicsItem *i)->QGraphicsTextItem*{return i?qgraphicsitem_cast<QGraphicsTextItem*>(i->childItems().value(0)):nullptr;};
        auto byId=[letters](int id)->QGraphicsItem*{if(!id)return nullptr;for(auto i:letters())if(i->data(3).toInt()==id)return i;return nullptr;};
        auto editingItem=[letters,labelOf]()->QGraphicsItem*{
            for(auto i:letters())if(auto l=labelOf(i))if(l->textInteractionFlags().testFlag(Qt::TextEditable))return i;
            return nullptr;
        };
        auto nameOf=[c](QGraphicsItem *i)->QString{
            if(!i)return QString("none");
            const int id=i->data(3).toInt();
            if(id==c->idA)return QString("A");
            if(id==c->idB)return QString("B");
            if(id==c->idC)return QString("C");
            if(id==c->idD)return QString("D");
            return QString("#%1").arg(id);
        };
        auto textOf=[labelOf](QGraphicsItem *i){auto l=labelOf(i);return l?l->toPlainText():QString("<none>");};
        auto selNames=[letters,nameOf]{QStringList r;for(auto i:letters())if(i->isSelected())r<<nameOf(i);return r.isEmpty()?QString("none"):r.join("+");};
        auto selectOnly=[c](QGraphicsItem *i){if(!c->scene)return;c->scene->clearSelection();if(i)i->setSelected(true);};
        auto bodyOf=[](QGraphicsItem *i){return i?i->mapRectToScene(i->data(4).toRectF()):QRectF();};
        auto hs=[c]{
            if(!c->hist)return QString("undo=<none>");
            QStringList l;for(int i=0;i<c->hist->count();++i)l<<c->hist->text(i);
            return QString("undo count=%1 index=%2 top='%3' [%4]").arg(c->hist->count()).arg(c->hist->index()).arg(c->hist->undoText()).arg(l.join("|"));
        };
        auto styleOf=[](QGraphicsItem *i,const char *k,QVariant d){return i?i->data(2).toMap().value(k,d):QVariant();};
        auto act=[c](const QString &n,const QKeySequence &seq)->QAction*{
            if(!c->dlg)return nullptr;
            for(auto a:c->dlg->findChildren<QAction*>(n))if(seq.isEmpty() || a->shortcuts().contains(seq))return a;
            return nullptr;
        };
        auto undoAct=[c]()->QAction*{if(c->dlg)for(auto a:c->dlg->actions())if(a->text().startsWith("Undo"))return a;return nullptr;};
        // With the comic the active window, a real (non-spontaneous) key press
        // through QApplication, so its shortcut map runs too. Otherwise only the
        // comic's own view filter sees the press: no main window shortcut can fire.
        auto key=[c](int k,Qt::KeyboardModifiers m,const QString &t=QString())->QString{
            if(!c->dlg || !c->view)return QString("none");
            QKeyEvent press(QEvent::KeyPress,k,m,t),release(QEvent::KeyRelease,k,m,t);
            if(QApplication::activeWindow()==c->dlg.data()){
                if(QApplication::focusWidget()!=c->view.data())c->view->setFocus();
                QApplication::sendEvent(c->view.data(),&press);QApplication::sendEvent(c->view.data(),&release);
                return QString("send");
            }
            static_cast<QObject*>(c->dlg.data())->eventFilter(c->view.data(),&press);
            return QString("filter");
        };
        // Ctrl+Enter leaves single edit mode (never Escape: unhandled it would close the dialog).
        auto leave=[key,editingItem]{if(editingItem())key(Qt::Key_Return,Qt::ControlModifier);};
        auto click=[c](QPointF at){
            if(!c->view)return;
            const QPointF vp=QPointF(c->view->mapFromScene(at));const QPointF g=c->view->viewport()->mapToGlobal(vp);
            QMouseEvent press(QEvent::MouseButtonPress,vp,g,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
            QApplication::sendEvent(c->view->viewport(),&press);
            QMouseEvent release(QEvent::MouseButtonRelease,vp,g,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
            QApplication::sendEvent(c->view->viewport(),&release);
        };
        auto wheel=[c](QGraphicsItem *i,Qt::KeyboardModifiers m){
            if(!c->view || !i)return;
            const QPointF vp=QPointF(c->view->mapFromScene(i->sceneBoundingRect().center()));const QPointF g=c->view->viewport()->mapToGlobal(vp);
            QWheelEvent w(vp,g,QPoint(),QPoint(0,120),Qt::NoButton,m,Qt::NoScrollPhase,false);
            QApplication::sendEvent(c->view->viewport(),&w);
        };
        // Insert (AddNewElement); the action is triggered only if the key did nothing.
        auto addElement=[letters,key,act](QString &via)->int{
            QSet<int> before;for(auto i:letters())before<<i->data(3).toInt();
            via=key(Qt::Key_Insert,Qt::NoModifier);
            if(letters().size()==before.size()){
                if(auto a=act("AddNewElement",QKeySequence(Qt::Key_Insert))){a->trigger();via+="+action";}else via+="+noaction";
            }
            for(auto i:letters())if(!before.contains(i->data(3).toInt()))return i->data(3).toInt();
            return 0;
        };
        auto typeText=[key,labelOf](QGraphicsItem *i,const QString &text)->QString{
            auto l=labelOf(i);if(!l)return QString("nolabel");
            const QString was=l->toPlainText();
            QString via;
            for(QChar ch:text){
                const int k=ch==QChar(' ')?int(Qt::Key_Space):int(Qt::Key_A)+(ch.unicode()-'a');
                via=key(k,Qt::NoModifier,QString(ch));
            }
            if(l->toPlainText()==was+text)return via;
            const QString got=l->toPlainText();
            QTextCursor cur(l->document());cur.select(QTextCursor::Document);cur.insertText(was+text);
            cur.movePosition(QTextCursor::End);l->setTextCursor(cur);
            return via+"+direct(keys gave '"+got+"')";
        };

        // ---- S0: find the comic, C1a zoom combo, C2a HUD label.
        add([=]{
            QDialog *d=qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if(!d || !d->inherits("Boards::Comic"))for(auto x:findChildren<QDialog*>())if(x->inherits("Boards::Comic") && x->isVisible())d=x;
            if(!d || !d->inherits("Boards::Comic")){report("FAIL OPEN no Boards::Comic dialog found");return;}
            c->dlg=d;c->view=d->findChildren<QGraphicsView*>().value(0);c->scene=c->view?c->view->scene():nullptr;
            c->hist=d->findChild<QUndoStack*>();
            for(auto b:d->findChildren<QComboBox*>()){
                const QString t=b->count()?b->itemText(0):QString();
                if(b->objectName()=="Zoom")c->zoomBox=b;
                else if(t=="Full page")c->layoutBox=b;
                else if(t=="Panel 1")c->panelBox=b;
                else if(t=="Blank")c->artBox=b;
                else if(t.startsWith("Page ") && !b->isEditable())c->pageBox=b;
            }
            c->hud=d->findChild<QLabel*>("ComicEditorOverlay");
            d->raise();d->activateWindow();if(c->view)c->view->setFocus();
            report(QString("OPEN title='%1' view=%2 scene=%3x%4 undoStack=%5 pages=%6 page=%7 layout='%8'")
                   .arg(d->windowTitle()).arg(c->view?1:0).arg(c->scene?c->scene->sceneRect().width():0).arg(c->scene?c->scene->sceneRect().height():0)
                   .arg(c->hist?1:0).arg(c->pageBox?c->pageBox->count():-1).arg(c->pageBox?c->pageBox->currentIndex()+1:-1).arg(c->layoutBox?c->layoutBox->currentText():QString("?")));
            if(c->zoomBox){
                QStringList z;for(int i=0;i<c->zoomBox->count();++i)z<<c->zoomBox->itemText(i);
                const bool good=z.join("|")=="Auto|Fit Width|Fit Height|25|50|75|100|150|200|300|400" && c->zoomBox->isEditable();
                report(pass(good)+QString("C1a ZOOM combo objectName=Zoom editable=%1 items=%2").arg(int(c->zoomBox->isEditable())).arg(z.join("|")));
            }else report("FAIL C1a ZOOM combo 'Zoom' missing");
            report(pass(!c->hud.isNull())+QString("C2a HUD label ComicEditorOverlay exists=%1 hidden=%2 text='%3'")
                   .arg(c->hud?1:0).arg(c->hud?int(c->hud->isHidden()):-1).arg(c->hud?c->hud->text():QString()));
        });
        // ---- S1/S2: a fresh page (clears the comic undo stack), C4, C2b HUD 'N / M'.
        add([=]{
            c->pages0=c->pageBox->count();
            QAction *a=nullptr;for(auto x:c->dlg->findChildren<QAction*>())if(x->text()=="Add page")a=x;
            if(a)a->trigger();
            report(QString("SETUP 'Add page' action found=%1").arg(a?1:0));
        });
        add([=]{
            const int n=c->pageBox->count(),at=c->pageBox->currentIndex();
            report(pass(n==c->pages0+1 && at==n-1 && c->hist->count()==0)+QString("C4 ADD PAGE pages %1->%2 current=%3 ").arg(c->pages0).arg(n).arg(at+1)+hs());
            const QString want=QString("%1 / %2").arg(at+1).arg(n);
            const QString text=c->hud?c->hud->text():QString();
            report(pass(text.contains(want))+"C2b HUD text='"+text+"' want contains '"+want+"'");
            report(QString("FOCUS activeWindowIsComic=%1 focusIsView=%2 (key delivery: send if 1, view filter only if 0)")
                   .arg(int(QApplication::activeWindow()==c->dlg.data())).arg(int(QApplication::focusWidget()==c->view.data())));
        });
        // ---- S3: C3 HUD toggle (Ctrl+H, ToggleOverlayVisibility), toggled back.
        add([=]{
            if(!c->hud){report("FAIL C3 HUD missing");return;}
            auto toggle=[&]()->QString{
                const bool was=c->hud->isHidden();
                QString via=key(Qt::Key_H,Qt::ControlModifier);
                if(c->hud->isHidden()==was){
                    if(auto a=act("ToggleOverlayVisibility",QKeySequence(Qt::CTRL|Qt::Key_H))){a->trigger();via+="+action";}else via+="+noaction";
                }
                return via;
            };
            const bool h0=c->hud->isHidden();const QString v1=toggle();const bool h1=c->hud->isHidden();const QString v2=toggle();const bool h2=c->hud->isHidden();
            report(pass(h1!=h0 && h2==h0)+QString("C3 HUD Ctrl+H hidden %1->%2->%3 via=%4,%5").arg(int(h0)).arg(int(h1)).arg(int(h2)).arg(v1,v2));
        });
        // ---- S4: C1b zoom 200 then Auto.
        add([=]{
            if(!c->zoomBox){report("FAIL C1b zoom combo missing");return;}
            c->zoomBox->textActivated(QString("200"));
            const qreal m200=c->view->transform().m11();const QString hud200=c->hud?c->hud->text():QString();
            c->zoomBox->textActivated(QString("Auto"));
            const qreal mAuto=c->view->transform().m11();
            report(pass(qAbs(m200-2.0)<0.001 && hud200.startsWith("200 %") && qAbs(mAuto-2.0)>0.001)
                   +QString("C1b ZOOM '200' -> scale=%1 hud='%2'; 'Auto' -> scale=%3").arg(m200).arg(hud200).arg(mAuto));
        });
        // ---- S5-S7: C5 Ctrl+P add empty panel, then undo.
        add([=]{
            const int before=c->layoutBox->currentIndex();
            if(before!=0)c->layoutBox->setCurrentIndex(0);
            report(QString("SETUP layout %1->%2 (Full page) ").arg(before).arg(c->layoutBox->currentIndex())+hs());
        });
        add([=]{
            const int i0=c->hist->index();
            QString via=key(Qt::Key_P,Qt::ControlModifier);
            if(c->layoutBox->currentIndex()==0){
                if(auto a=act("AddEmptyPanel",QKeySequence(Qt::CTRL|Qt::Key_P))){a->trigger();via+="+action";}else via+="+noaction";
            }
            const bool good=c->layoutBox->currentIndex()==1 && c->panelBox->count()==3 && c->panelBox->currentIndex()==1 && c->hist->undoText()=="Add new panel" && c->hist->index()==i0+1;
            report(pass(good)+QString("C5a CTRL+P layout=%1 '%2' panels=%3 selectedPanel=%4 via=%5 ").arg(c->layoutBox->currentIndex()).arg(c->layoutBox->currentText())
                   .arg(c->panelBox->count()).arg(c->panelBox->currentIndex()+1).arg(via)+hs());
        });
        add([=]{
            auto u=undoAct();const QString label=u?u->text():QString("<none>");const int i0=c->hist->index();
            if(u)u->trigger();
            const bool good=label=="Undo Add new panel" && c->layoutBox->currentIndex()==0 && c->panelBox->count()==1 && c->hist->index()==i0-1;
            report(pass(good)+QString("C5b UNDO action='%1' -> layout=%2 panels=%3 ").arg(label).arg(c->layoutBox->currentIndex()).arg(c->panelBox->count())+hs());
        });
        // ---- S8-S10: C6 Insert balloons A, B (same row) and C (below A), type into A.
        add([=]{
            leave();
            const QRectF sr=c->scene->sceneRect();
            c->pA=QPointF(sr.left()+sr.width()*0.3,sr.top()+sr.height()*0.25);
            c->pB=QPointF(sr.left()+sr.width()*0.7,c->pA.y());
            c->pC=QPointF(c->pA.x(),sr.top()+sr.height()*0.6);
            c->base=c->hist->index();
            click(c->pA);QString via;c->idA=addElement(via);
            auto a=byId(c->idA);
            const QPointF centre=bodyOf(a).center();
            const bool good=a && editingItem()==a && c->hist->undoText()=="Add New Balloon" && c->hist->index()==c->base+1 && QLineF(centre,c->pA).length()<8;
            report(pass(good)+QString("C6a INSERT A via=%1 letters=%2 editing=%3 centre=(%4,%5) clicked=(%6,%7) ").arg(via).arg(letters().size()).arg(nameOf(editingItem()))
                   .arg(centre.x(),0,'f',1).arg(centre.y(),0,'f',1).arg(c->pA.x(),0,'f',1).arg(c->pA.y(),0,'f',1)+hs());
        });
        add([=]{
            auto a=byId(c->idA);
            if(!a || editingItem()!=a){report("FAIL C6b TYPE A not in edit mode: editing="+nameOf(editingItem()));return;}
            const QString via=typeText(a,"hello world");
            const int i0=c->hist->index();
            leave();
            a=byId(c->idA);
            const bool good=textOf(a)=="hello world" && a && a->data(1).toString()=="hello world" && !editingItem() && c->hist->undoText()=="Type character" && c->hist->index()==i0+1;
            report(pass(good)+QString("C6b TYPE A via=%1 text='%2' editingAfterCtrlEnter=%3 ").arg(via,textOf(a),nameOf(editingItem()))+hs());
        });
        add([=]{
            leave();click(c->pB);QString vb;c->idB=addElement(vb);leave();
            click(c->pC);QString vc;c->idC=addElement(vc);leave();
            QStringList l;for(int i=0;i<c->hist->index();++i)l<<c->hist->text(i);
            const QStringList want={"Add New Balloon","Type character","Add New Balloon","Add New Balloon"};
            const bool good=c->idB && c->idC && letters().size()==3 && l.mid(c->base)==want;
            QStringList geo;for(auto i:letters()){const QRectF r=bodyOf(i);geo<<QString("%1:top=%2,left=%3,z=%4").arg(nameOf(i)).arg(int(r.top())).arg(int(r.left())).arg(i->zValue());}
            report(pass(good)+QString("C6c INSERT B via=%1 C via=%2 letters=%3 steps since page setup=[%4] geometry %5 ").arg(vb,vc).arg(letters().size()).arg(l.mid(c->base).join("|")).arg(geo.join(" "))+hs());
        });
        // ---- S11: C7 plain arrows select neighbours (no undo step).
        add([=]{
            leave();selectOnly(byId(c->idA));
            const int i0=c->hist->index();
            QStringList seen;QString via;
            for(int k:{int(Qt::Key_Right),int(Qt::Key_Right),int(Qt::Key_Up),int(Qt::Key_Left)}){via=key(k,Qt::NoModifier);seen<<selNames();}
            const bool good=seen.join(",")=="B,C,A,C" && c->hist->index()==i0 && !editingItem();
            report(pass(good)+QString("C7 ARROWS from A: Right,Right,Up,Left -> %1 (want B,C,A,C) via=%2 ").arg(seen.join(","),via)+hs());
        });
        // ---- S12: C8 Enter in layout mode enters single edit mode.
        add([=]{
            leave();selectOnly(byId(c->idA));const int i0=c->hist->index();
            const QString via=key(Qt::Key_Return,Qt::NoModifier);
            const bool good=editingItem()==byId(c->idA) && c->hist->index()==i0;
            report(pass(good)+QString("C8 ENTER (layout mode, A selected) -> editing=%1 via=%2 ").arg(nameOf(editingItem()),via)+hs());
            leave();
        });
        // ---- S13: C9 Tab / Shift+Tab balloon cycling (stacking order A,B,C).
        add([=]{
            leave();selectOnly(byId(c->idB));const int i0=c->hist->index();
            QStringList seen;
            key(Qt::Key_Tab,Qt::NoModifier);seen<<nameOf(editingItem());
            key(Qt::Key_Tab,Qt::NoModifier);seen<<nameOf(editingItem());
            key(Qt::Key_Tab,Qt::NoModifier);seen<<nameOf(editingItem());
            key(Qt::Key_Backtab,Qt::ShiftModifier);seen<<nameOf(editingItem());
            key(Qt::Key_Backtab,Qt::ShiftModifier);seen<<nameOf(editingItem());
            const bool good=seen.join(",")=="B,C,A,C,B" && c->hist->index()==i0;
            report(pass(good)+QString("C9 TAB with B selected: Tab,Tab,Tab,Shift+Tab,Shift+Tab -> editing %1 (want B,C,A,C,B) ").arg(seen.join(","))+hs());
            leave();
        });
        // ---- S14: C10 Ctrl+U template cycling in layout and text mode.
        add([=]{
            leave();auto b=byId(c->idB);selectOnly(b);const int i0=c->hist->index();
            const int t0=styleOf(b,"template",0).toInt();
            const QString via=key(Qt::Key_U,Qt::ControlModifier);
            b=byId(c->idB);const int t1=styleOf(b,"template",0).toInt();const QString top1=c->hist->undoText();const int i1=c->hist->index();const QString e1=nameOf(editingItem());
            key(Qt::Key_Tab,Qt::NoModifier);const QString e2=nameOf(editingItem());
            key(Qt::Key_U,Qt::ControlModifier);
            b=byId(c->idB);const int t2=styleOf(b,"template",0).toInt();const QString e3=nameOf(editingItem());
            const bool good=t0==0 && t1==1 && t2==2 && top1=="Cycle through balloon template" && c->hist->undoText()==top1 && i1==i0+1 && c->hist->index()==i0+2 && e1=="none" && e2=="B" && e3=="B";
            report(pass(good)+QString("C10 CTRL+U B template %1->%2 (layout mode, editing=%3) ->%4 (text mode on %5, editing after=%6) via=%7 ")
                   .arg(t0).arg(t1).arg(e1).arg(t2).arg(e2).arg(e3).arg(via)+hs());
            leave();
        });
        // ---- S15: C11 Enter in text mode splits the balloon at the caret.
        add([=]{
            leave();auto a=byId(c->idA);selectOnly(a);
            key(Qt::Key_Tab,Qt::NoModifier);
            if(!a || editingItem()!=a){report("FAIL C11 SPLIT could not enter A: editing="+nameOf(editingItem()));return;}
            auto l=labelOf(a);QTextCursor cur(l->document());cur.setPosition(5);l->setTextCursor(cur);
            QSet<int> before;for(auto i:letters())before<<i->data(3).toInt();
            const int i0=c->hist->index();
            const QString via=key(Qt::Key_Return,Qt::NoModifier);
            for(auto i:letters())if(!before.contains(i->data(3).toInt()))c->idD=i->data(3).toInt();
            auto dd=byId(c->idD);a=byId(c->idA);
            const bool below=dd && a && bodyOf(dd).top()>bodyOf(a).bottom();
            const bool good=dd && textOf(a)=="hello" && textOf(dd)==" world" && editingItem()==dd && below && c->hist->undoText()=="Split balloon" && c->hist->index()==i0+1;
            report(pass(good)+QString("C11 ENTER SPLIT A at caret 5: A='%1' new D='%2' editing=%3 Dbelow=%4 letters=%5 via=%6 ")
                   .arg(textOf(a),textOf(dd),nameOf(editingItem())).arg(int(below)).arg(letters().size()).arg(via)+hs());
            leave();
        });
        // ---- S16/S17: C12 mouse wheel undo chain, Ctrl+wheel font size, Undo action label.
        add([=]{
            leave();auto a=byId(c->idA);selectOnly(a);const int i0=c->hist->index();
            const QRectF r0=bodyOf(a);
            wheel(a,Qt::NoModifier);const int i1=c->hist->index();const QString top1=c->hist->undoText();
            wheel(byId(c->idA),Qt::NoModifier);const int i2=c->hist->index();
            a=byId(c->idA);const QRectF r2=bodyOf(a);
            const int f0=styleOf(a,"fontSize",30).toInt();
            wheel(a,Qt::ControlModifier);a=byId(c->idA);
            const int f1=styleOf(a,"fontSize",30).toInt();const QString top3=c->hist->undoText();const int i3=c->hist->index();
            const bool good=top1=="Resize Bounding Box" && i1==i0+1 && i2==i1 && r2!=r0 && f0==30 && f1==29 && top3=="Set Font Size" && i3==i2+1;
            report(pass(good)+QString("C12a WHEEL on A: plain x2 -> top='%1' index %2->%3->%4 width %5->%6; Ctrl -> fontSize %7->%8 top='%9' ")
                   .arg(top1).arg(i0).arg(i1).arg(i2).arg(r0.width(),0,'f',1).arg(r2.width(),0,'f',1).arg(f0).arg(f1).arg(top3)+hs());
        });
        add([=]{
            auto u=undoAct();const QString label=u?u->text():QString("<none>");const int i0=c->hist->index();
            if(u)u->trigger();
            const int f=styleOf(byId(c->idA),"fontSize",30).toInt();
            const bool good=label=="Undo Set Font Size" && c->hist->index()==i0-1 && f==30 && c->hist->undoText()=="Resize Bounding Box";
            report(pass(good)+QString("C12b UNDO action='%1' -> A fontSize=%2 ").arg(label).arg(f)+hs());
        });
        // ---- S18-S20: second fresh page, C13 page table Comment column.
        add([=]{
            leave();c->pages0=c->pageBox->count();
            for(auto x:c->dlg->findChildren<QAction*>())if(x->text()=="Add page"){x->trigger();break;}
            report(QString("SETUP second new page pages %1->%2 current=%3 letters=%4 ").arg(c->pages0).arg(c->pageBox->count()).arg(c->pageBox->currentIndex()+1).arg(letters().size())+hs());
        });
        add([=]{
            QAction *t=act("ComicBookEditor",QKeySequence());
            if(t)t->trigger();
            auto table=c->dlg->findChild<QTableWidget*>("PageTable");
            if(!table){report(QString("FAIL C13a PAGE TABLE not opened (action=%1)").arg(t?1:0));return;}
            QStringList heads;for(int i=0;i<table->columnCount();++i)heads<<(table->horizontalHeaderItem(i)?table->horizontalHeaderItem(i)->text():QString("?"));
            QStringList rows;for(int i=0;i<table->rowCount();++i)rows<<(table->item(i,0)?table->item(i,0)->text():QString("?"));
            const int row=c->pageBox->currentIndex();
            const bool editable=table->item(row,1) && table->item(row,1)->flags().testFlag(Qt::ItemIsEditable);
            report(pass(heads.join("|")=="Page|Comment" && table->rowCount()==c->pageBox->count() && editable)
                   +QString("C13a PAGE TABLE window='%1' columns=%2 rows=%3 pages=%4 commentEditable=%5 names=%6")
                   .arg(table->window()->windowTitle(),heads.join("|")).arg(table->rowCount()).arg(c->pageBox->count()).arg(int(editable)).arg(rows.join(",")));
            if(table->item(row,1))table->item(row,1)->setText("probe282 note");
        });
        add([=]{
            auto table=c->dlg->findChild<QTableWidget*>("PageTable");
            const int row=c->pageBox->currentIndex();
            const QString shown=table && table->item(row,1)?table->item(row,1)->text():QString("<none>");
            report(pass(c->hist->undoText()=="Set Comment" && c->hist->index()==1 && shown=="probe282 note")+QString("C13b COMMENT edited -> cell='%1' ").arg(shown)+hs());
            if(table)table->window()->close();
            c->dlg->activateWindow();c->view->setFocus();
        });
        // ---- S21/S22: C14 Delete on the only, empty balloon keeps the commented page.
        add([=]{
            leave();QString via;const int id=addElement(via);
            report(pass(id && editingItem()==byId(id) && letters().size()==1)+QString("C14a INSERT empty balloon on commented page via=%1 letters=%2 editing=%3 ")
                   .arg(via).arg(letters().size()).arg(QString(editingItem()?"yes":"no"))+hs());
        });
        add([=]{
            const int n0=c->pageBox->count(),p0=c->pageBox->currentIndex(),i0=c->hist->index();
            const bool wasEditing=editingItem()!=nullptr;
            QString via=QString("skipped");
            if(wasEditing)via=key(Qt::Key_Delete,Qt::NoModifier);
            const bool good=wasEditing && letters().isEmpty() && c->pageBox->count()==n0 && c->pageBox->currentIndex()==p0 && c->hist->undoText()=="Remove empty balloon" && c->hist->index()==i0+1 && !editingItem();
            report(pass(good)+QString("C14b DELETE empty balloon (page has a comment): letters=%1 pages %2->%3 page %4->%5 editing=%6 via=%7 ")
                   .arg(letters().size()).arg(n0).arg(c->pageBox->count()).arg(p0+1).arg(c->pageBox->currentIndex()+1).arg(nameOf(editingItem())).arg(via)+hs());
        });
        // ---- S23/S24: C15 (INFO) without the comment the page may be dropped.
        add([=]{
            QStringList labels;for(int k=0;k<3;++k)if(auto u=undoAct()){labels<<u->text();u->trigger();}
            QStringList art;
            if(c->artBox && c->panelBox){
                const int keep=c->panelBox->currentIndex();
                for(int i=0;i<c->panelBox->count();++i){c->panelBox->setCurrentIndex(i);art<<(c->artBox->currentData().toString().isEmpty()?QString("blank"):QString("art"));}
                c->panelBox->setCurrentIndex(keep);
            }
            report(QString("INFO C15a undid [%1] -> letters=%2 visible panel slots=%3 ").arg(labels.join("|")).arg(letters().size()).arg(art.join(","))+hs());
        });
        add([=]{
            leave();QString via;addElement(via);const int n0=c->pageBox->count();
            const bool ed=editingItem()!=nullptr;
            if(ed)key(Qt::Key_Delete,Qt::NoModifier);
            report(QString("INFO C15b DELETE empty balloon on the uncommented page: editingBefore=%1 pages %2->%3 current=%4 editingAfter=%5 (dropped only if all 6 panel slots, comment and background are empty) ")
                   .arg(int(ed)).arg(n0).arg(c->pageBox->count()).arg(c->pageBox->currentIndex()+1).arg(nameOf(editingItem()))+hs());
        });
        add([=]{leave();report("CLOSE accepting the comic dialog");c->dlg->accept();});

        auto run=std::make_shared<std::function<void()>>();
        *run=[this,c,report,run]{
            if(c->finished || c->at>=c->steps.size())return;
            if(c->at>0 && (!c->dlg || !c->view || !c->scene || !c->hist || !c->pageBox || !c->layoutBox || !c->panelBox)){
                report(QString("FAIL ABORT before step %1: comic widgets missing dlg=%2 view=%3 scene=%4 undo=%5 page=%6 layout=%7 panel=%8")
                       .arg(c->at).arg(c->dlg?1:0).arg(c->view?1:0).arg(c->scene?1:0).arg(c->hist?1:0).arg(c->pageBox?1:0).arg(c->layoutBox?1:0).arg(c->panelBox?1:0));
                c->at=c->steps.size();
                if(c->dlg)c->dlg->reject();
                return;
            }
            c->steps[c->at++]();
            QTimer::singleShot(250,this,[run]{(*run)();});
        };
        // Dump and dismiss any popup or other modal that opens (inspect helper pattern).
        auto watch=std::make_shared<std::function<void()>>();
        *watch=[this,c,report,watch]{
            if(c->finished)return;
            if(auto m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){report("POPUP closed: "+m->title());m->close();}
            auto w=QApplication::activeModalWidget();
            if(auto mb=qobject_cast<QMessageBox*>(w)){
                report("MODAL message: "+mb->windowTitle()+" / "+mb->text());
                if(auto y=mb->button(QMessageBox::Yes))y->click();else mb->reject();
            }else if(auto d=qobject_cast<QDialog*>(w)){
                if(d!=c->dlg.data() && !d->inherits("Boards::Comic")){report("MODAL dialog rejected: "+d->windowTitle());d->reject();}
            }
            QTimer::singleShot(100,this,[watch]{(*watch)();});
        };
        QTimer::singleShot(30000,this,[c,report]{
            if(c->finished)return;
            report(QString("TIMEOUT at step %1/%2").arg(c->at).arg(c->steps.size()));
            c->at=c->steps.size();
            if(c->dlg)c->dlg->reject();
        });
        report("START opening the Comic Editor");
        QTimer::singleShot(300,this,[run]{(*run)();});
        QTimer::singleShot(100,this,[watch]{(*watch)();});
        showComic();
        c->finished=true;
        report(QString("END comic closed steps=%1/%2 stillOpen=%3").arg(c->at).arg(c->steps.size()).arg(c->dlg?1:0));
        return false;
    }''').replace('    window->tick();','    window->tick();\n'+hook),encoding='utf8')
 flags='cl /nologo /MD /EHsc /Od /bigobj /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /DQT_DLL /DQT_NO_DEBUG /DWIN32 /DNOMINMAX /I. '+ ' '.join(f'/I"{p}"' for p in [editor,*includes()])
 Path('round282.rsp').write_text(Path('widgets.rsp').read_text().replace('ifm_host.lib','host282.lib').replace('qt_shell.obj','round282.obj').replace('sfm_widgets.dll','round282.dll').replace('sfm_widgets.map','round282.map'))
 vc=r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
 subprocess.run(f'call "{vc}" >nul && {flags} /c round282.cpp > round282-build.log 2>&1 && link @round282.rsp',shell=True,check=True)
if 'run' in sys.argv:
 sys.path.insert(0,str(rt))
 import stage
 orig=stage.modules
 dest=stage.bin/'sfm_widgets.dll'
 def probe(*args,**kw):
  assert orig(*args,**kw)
  shutil.copy2(d/'round282.dll',dest)
  return True
 stage.modules=probe
 out=d/('round282-'+str(time.time_ns()))
 out.mkdir()
 os.environ['SFM_TEST282']=str(out)
 width='1' if 'scalar' in sys.argv else '3'
 os.environ['SFM_WIDTH282']=width
 os.environ['PY282']=sys.executable
 fixture=Path(os.getenv('FRAME282',str(d/'round222-1797390542653996500/history.dmx')))
 sys.argv=['launch.py','--qt','--session',str(fixture),'--start','160','--silent','--timeout','65']
 try:runpy.run_path(str(rt/'launch.py'),run_name='__main__')
 finally:
  if dest.read_bytes()==(d/'round282.dll').read_bytes():shutil.copy2(d/'sfm_widgets.dll',dest)
  if (out/'report.log').exists():print((out/'report.log').read_text())
