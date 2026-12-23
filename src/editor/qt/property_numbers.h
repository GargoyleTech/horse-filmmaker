#pragma once
#include <QtWidgets/QtWidgets>
#include <cmath>
#include <functional>
#include <memory>
#include <type_traits>

// CQSpinBox::LaunchPopUpArithmetic and CQArithmeticPopup (0x7158b0).
// A separate operand keeps intermediate typing out of the target's undo log.
namespace PropertyNumbers {
// ParseValueOp_bf4c0. A leading minus is a sign unless followed by '='.
inline int parseExpression(QString text,float &value){
    text=text.trimmed();
    int op=1;
    QChar prefix;
    if(text.size()>=2 && text.at(1)=='='){
        prefix=text.at(0);
        if(prefix=='+' || prefix=='-')op=2;
        else if(prefix=='*' || prefix=='/')op=3;
        else return 0;
        text=text.mid(2).trimmed();
    }
    bool ok=false;
    value=text.toFloat(&ok);
    if(!ok || !qIsFinite(value))return 0;
    if(prefix=='-')value=-value;
    if(prefix=='/'){
        if(value==0)return 0;
        value=1.f/value;
    }
    return qIsFinite(value)?op:0;
}
// Use the existing line editor for the operand so a context menu never
// commits a partially typed value or bypasses the graph's batch validation.
inline void expressionMenu(QLineEdit *line,std::function<void(QMenu*)> extra={}){
    line->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(line,&QWidget::customContextMenuRequested,line,[line,extra](QPoint pos){
        auto menu=line->createStandardContextMenu();
        menu->setParent(line,Qt::Popup);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->addSeparator();
        auto math=menu->addMenu(QCoreApplication::translate("PropertyNumbers","Math"));
        math->setEnabled(!line->isReadOnly());
        auto add=[&](const char *label,QString prefix){
            math->addAction(QCoreApplication::translate("PropertyNumbers",label),line,[line,prefix]{
                if(!line->isEnabled() || line->isReadOnly())return;
                line->setFocus(Qt::OtherFocusReason);line->selectAll();
                line->insert(prefix);
            });
        };
        add("Add  (+=)","+=");add("Subtract  (-=)","-=");
        add("Multiply  (*=)","*=");add("Divide  (/=)","/=");
        if(extra)extra(menu);
        menu->popup(line->mapToGlobal(pos));
    });
}
// CQPropertyWidget::Slot93_70d150: valueEdit_ModifierMoveTakesFocus (default
// on) focuses a field when the pointer moves over it with Ctrl, Shift or Alt
// held; valueEdit_PauseProxyTakesFocus (default off) focuses it after the
// pointer rests on it for 800 ms. Retail toggles them only in a hidden debug
// menu, so they are read once from the layout file and never written.
struct FocusRules {bool pause=false,modifierMove=true;};
inline const FocusRules &focusRules(){
    static const FocusRules rules=[]{
        QSettings prefs(QStringLiteral("../qt-layout.ini"),QSettings::IniFormat);
        FocusRules r;
        r.pause=prefs.value(QStringLiteral("valueEdit_PauseProxyTakesFocus"),false).toBool();
        r.modifierMove=prefs.value(QStringLiteral("valueEdit_ModifierMoveTakesFocus"),true).toBool();
        return r;
    }();
    return rules;
}
inline int operation(QKeyEvent *e){
    if(e->modifiers()&(Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier))return 0;
    switch(e->key()){
    case Qt::Key_Plus: case Qt::Key_Minus: case Qt::Key_Asterisk: case Qt::Key_Slash:return e->key();
    default:return 0;
    }
}
class Operand final:public QDoubleSpinBox {
    int op=0;
    bool latched=true;
public:
    std::function<void(int,double)> apply;
    explicit Operand(QWidget *parent):QDoubleSpinBox(parent){
        setButtonSymbols(NoButtons);setKeyboardTracking(false);
        setDecimals(3);setRange(-99999.999,99999.999);
    }
    void choose(int key){
        op=key;latched=true;setPrefix(QString(QChar(ushort(key)))+" ");selectAll();
    }
    bool event(QEvent *event) override{
        if(event->type()==QEvent::ShortcutOverride || event->type()==QEvent::KeyPress){
            auto e=static_cast<QKeyEvent*>(event);
            int key=e->key();
            bool commit=key==Qt::Key_Equal || key==Qt::Key_Return || key==Qt::Key_Enter;
            if(commit || key==Qt::Key_Escape || operation(e)){
                e->accept();
                if(event->type()==QEvent::ShortcutOverride)return true;
                if(key==Qt::Key_Escape){window()->close();return true;}
                if(commit){
                    if(!hasAcceptableInput()){selectAll();return true;}
                    interpretText();
                    if(op==Qt::Key_Slash && value()==0){
                        QToolTip::showText(mapToGlobal(rect().bottomLeft()),tr("Cannot divide by zero"),this);
                        selectAll();return true;
                    }
                    auto done=apply;const auto operand=value();const auto mode=op;
                    window()->close();done(mode,operand);return true;
                }
                if(key!=Qt::Key_Minus || !latched){choose(key);return true;}
            }
            if(event->type()==QEvent::KeyPress && !e->text().isEmpty())latched=false;
        }
        return QDoubleSpinBox::event(event);
    }
};

// CQPopUpScroller (arithmeticpopup.cpp, popupscroller_r4.cpp): a 32 pixel
// disc at the cursor. Every 50 ms the horizontal distance outside the disc
// pulses the value, scaled up with distance, x10 with Shift and x0.1 with Alt.
class ScrollPopup final:public QWidget {
    QTimer pulse;
    int outside=0;
    bool shift=false,alt=false,done=false;
    void finish(bool cancel,bool closing=true){
        if(done)return;
        done=true;pulse.stop();
        if(finished)finished(cancel);
        if(closing)close();
    }
    void track(QMouseEvent *e){
        const int x=int(e->position().x());
        outside=x>0 && x<width()?0:x>0?x-width():x;
        shift=e->modifiers().testFlag(Qt::ShiftModifier);alt=e->modifiers().testFlag(Qt::AltModifier);
        update();
    }
protected:
    void resizeEvent(QResizeEvent*)override{
        const int side=qMin(width(),height());
        setMask(QRegion(width()/2-side/2,height()/2-side/2,side,side,QRegion::Ellipse));
    }
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);
        QRadialGradient g(QPointF(width()/2.,height()/2.),width()/2.);
        g.setColorAt(0,QColor(255,255,255));g.setColorAt(.7,QColor(0xc7,0xc7,0xc7));g.setColorAt(1,QColor(0x8a,0x8a,0x8a));
        p.fillRect(rect(),g);
        p.setRenderHint(QPainter::Antialiasing);p.setPen(QPen(Qt::black,2));
        const QPointF c(width()/2.,height()/2.);
        if(outside)p.drawLine(c,c+QPointF(outside<0?-9:9,0));
        else p.drawEllipse(c,2.,2.);
    }
    void mouseMoveEvent(QMouseEvent *e)override{track(e);}
    void mousePressEvent(QMouseEvent *e)override{e->accept();finish(false);}
    void keyPressEvent(QKeyEvent *e)override{
        shift=e->modifiers().testFlag(Qt::ShiftModifier);alt=e->modifiers().testFlag(Qt::AltModifier);
        if(e->key()==Qt::Key_Escape){e->accept();finish(true);return;}
        if(e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter){e->accept();finish(false);return;}
        QWidget::keyPressEvent(e);
    }
    void keyReleaseEvent(QKeyEvent *e)override{
        shift=e->modifiers().testFlag(Qt::ShiftModifier);alt=e->modifiers().testFlag(Qt::AltModifier);
        QWidget::keyReleaseEvent(e);
    }
    void hideEvent(QHideEvent *e)override{finish(false,false);QWidget::hideEvent(e);}
public:
    std::function<void(double)> offset;
    std::function<void(bool)> finished;
    explicit ScrollPopup(QWidget *owner):QWidget(owner,Qt::Popup){
        setObjectName("PopUpScroller");
        setAttribute(Qt::WA_DeleteOnClose);setMouseTracking(true);setWindowOpacity(.35);
        setFixedSize(32,32);setCursor(Qt::SizeHorCursor);
        pulse.setInterval(50);
        QObject::connect(&pulse,&QTimer::timeout,this,[this]{
            if(!outside || !offset)return;
            const int d=qAbs(outside);
            double scale=d>400?3.2:d>200?1.6:d>100?.8:d>50?.4:d>25?.2:.1;
            if(shift)scale*=10;
            if(alt)scale*=.1;
            offset(outside*scale);
        });
        pulse.start();
    }
};
// CQValueSliderPopupUnboundedH (valuesliderpopup_r5.cpp): a 162x31 strip of
// five power zones, 10^-2 to 10^2 steps per pixel. Horizontal motion changes
// the value and wraps at the strip edges. Clicking in the strip picks a zone,
// Shift/Ctrl or the wheel move between zones, the right button returns to
// the starting value, and a release after a drag, a second click or a click
// outside the strip commits. Escape cancels (x64: retail commits on every close).
class PowerPopup final:public QWidget {
    int zone=0,startX=0;
    double base=0,value=0,unit=1;
    bool picking=false,done=false;
    QPoint press;
    bool travelled=false,armed=false;
    QRect zoneRect(int z)const{return QRect(1+(z+2)*32,0,32,height());}
    void finish(bool cancel,bool closing=true){
        if(done)return;
        done=true;
        if(finished)finished(cancel);
        if(closing)close();
    }
    void rebase(int x){base=value;startX=x;}
    void pick(int z){
        z=qBound(-2,z,2);
        if(z==zone)return;
        zone=z;rebase(QCursor::pos().x());update();
    }
    void emitValue(){if(changed)changed(value);}
protected:
    void paintEvent(QPaintEvent*)override{
        QPainter p(this);
        p.fillRect(rect(),palette().color(QPalette::Window));
        static const char *names[]={"0.01","0.1","1","10","100"};
        for(int z=-2;z<=2;++z){
            const auto r=zoneRect(z).adjusted(0,0,-1,-1);
            if(z==zone)p.fillRect(r,palette().color(QPalette::Highlight));
            p.setPen(palette().color(z==zone?QPalette::HighlightedText:QPalette::WindowText));
            p.drawText(r,Qt::AlignCenter,QString::fromLatin1(names[z+2]));
            p.setPen(palette().color(QPalette::Mid));p.drawRect(r);
        }
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        const QPoint g=e->globalPosition().toPoint();
        if(!travelled && (g-press).manhattanLength()>4)travelled=true;
        if(picking && rect().contains(e->position().toPoint())){
            for(int z=-2;z<=2;++z)if(zoneRect(z).contains(e->position().toPoint()))pick(z);
            return;
        }
        const int left=mapToGlobal(QPoint(0,0)).x(),right=left+width()-1;
        const double step=std::pow(10.,zone)*unit;
        if(g.x()>right){base+=step*(right-left);QCursor::setPos(left+1,g.y());startX+=1;return;}
        if(g.x()<left){base-=step*(right-left);QCursor::setPos(right-1,g.y());startX-=1;return;}
        value=base+(g.x()-startX)*step;
        emitValue();
    }
    void mousePressEvent(QMouseEvent *e)override{
        e->accept();
        press=e->globalPosition().toPoint();travelled=false;
        if(e->button()==Qt::RightButton){value=original;rebase(press.x());emitValue();return;}
        if(e->button()!=Qt::LeftButton)return;
        if(!rect().contains(e->position().toPoint())){finish(false);return;}
        picking=true;
        for(int z=-2;z<=2;++z)if(zoneRect(z).contains(e->position().toPoint()))pick(z);
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        e->accept();
        if(e->button()!=Qt::LeftButton)return;
        picking=false;
        rebase(e->globalPosition().toPoint().x());
        // A second click, or a release after dragging, closes (m_bAB/m_bAA).
        if(travelled || armed)finish(false);
        else armed=true;
    }
    void wheelEvent(QWheelEvent *e)override{e->accept();const int dy=e->angleDelta().y();if(dy)pick(zone+(dy>0?1:-1));}
    void keyPressEvent(QKeyEvent *e)override{
        if(e->key()==Qt::Key_Escape){e->accept();finish(true);return;}
        if(e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter){e->accept();finish(false);return;}
        if(e->key()==Qt::Key_Shift){e->accept();pick(zone+1);return;}
        if(e->key()==Qt::Key_Control){e->accept();pick(zone-1);return;}
        QWidget::keyPressEvent(e);
    }
    void hideEvent(QHideEvent *e)override{finish(false,false);QWidget::hideEvent(e);}
public:
    double original=0;
    std::function<void(double)> changed;
    std::function<void(bool)> finished;
    PowerPopup(QWidget *owner,double start,double step):QWidget(owner,Qt::Popup),base(start),value(start),unit(step),original(start){
        setObjectName("ValueSliderPopup");
        setAttribute(Qt::WA_DeleteOnClose);setMouseTracking(true);
        setFixedSize(162,31);setCursor(Qt::SizeHorCursor);
    }
    void begin(){startX=QCursor::pos().x();press=QCursor::pos();}
};
// Paints the CQPropertyWidget grip and the plural box's sensitivity bar
// above the line editor. It never takes the mouse.
class GripLayer final:public QWidget {
public:
    std::function<void(QPainter&)> paint;
    explicit GripLayer(QWidget *owner):QWidget(owner){
        setAttribute(Qt::WA_TransparentForMouseEvents);setAttribute(Qt::WA_NoSystemBackground);
        setFocusPolicy(Qt::NoFocus);
    }
protected:
    void paintEvent(QPaintEvent*)override{if(paint){QPainter p(this);paint(p);}}
};

template<class Base> class Spin:public Base {
    using Number=decltype(std::declval<Base>().value());
    // Spin::offsetMenu: a drag started from the context menu with no button
    // held (CQSpinBox::DoDragOffsetStart, state 8).
    static constexpr Qt::MouseButton Buttonless=Qt::ExtraButton24;
    Qt::MouseButton drag=Qt::NoButton;
    // A buttonless drag ends on the release of the click that stops it, while
    // the grab still routes that release here (the press only records it).
    Qt::MouseButton endingButton=Qt::NoButton;
    // Set by a right click that cancels a buttonless drag: the context menu
    // Qt raises for that click is swallowed.
    bool swallowMenu=false;
    bool tracking=false;
    double defaultValue=0;
    QPoint start;
    double original=0;
    bool moved=false;
    double dragScale=1;
    double editStart=0;
    // Nonzero while the box handles its own input; a value change outside
    // it (panel refresh, external undo) starts a new edit for Escape.
    int inside=0;
    QElapsedTimer wheelClock;
    int wheelRest=0;
    // CQPropertyWidget m_pDropTimer: the pause-to-focus timer.
    QTimer *pauseTimer=nullptr;
    // CQPropertyWidget m_rect (spinbox_r4.cpp:484-487): the left 9 px are a
    // drag grip. Hovering highlights it (m_nDragState 2); a left or right
    // press holds it (state 4) with a closed hand (propertywidget_r3.cpp).
    static constexpr int GripWidth=9;
    int gripState=0;
    Qt::MouseButton gripButton=Qt::NoButton;
    QPoint gripPress;
    GripLayer *layer=nullptr;
    // CQSpinBoxPluralOLD m_sliderSensitivity: the drag scale is 2^sensitivity.
    int sensitivity=0;
    // CQSpinBoxPluralOLD key set (spinbox_r10.cpp), used by the colour editor.
    bool plural=false;
    bool inGrip(QPoint global)const{
        const QPoint at=this->mapFromGlobal(global);
        return at.x()>=0 && at.x()<GripWidth && at.y()>=0 && at.y()<this->height();
    }
    void setGrip(int state){
        if(gripState==state)return;
        gripState=state;
        auto line=this->lineEdit();
        if(state==4){line->setCursor(Qt::ClosedHandCursor);this->setCursor(Qt::ClosedHandCursor);}
        else{
            line->setCursor(state==2 || line->isReadOnly()?Qt::ArrowCursor:Qt::IBeamCursor);
            this->unsetCursor();
        }
        if(layer)layer->update();
    }
    void layoutGrip(){
        if(!layer)return;
        layer->setGeometry(this->rect());layer->raise();
        auto line=this->lineEdit();
        const auto m=line->textMargins();
        const int left=qMax(0,GripWidth-line->x());
        if(m.left()!=left)line->setTextMargins(left,m.top(),m.right(),m.bottom());
    }
    void paintLayer(QPainter &p){
        const auto pal=this->palette();
        if(this->isEnabled()){
            if(gripState){
                QColor wash=pal.color(QPalette::Highlight);wash.setAlpha(gripState==4?110:55);
                p.fillRect(QRect(1,1,GripWidth-1,this->height()-2),wash);
            }
            QColor dot=pal.color(QPalette::Mid);dot.setAlpha(gripState?220:120);
            const int cy=this->height()/2;
            for(int y=cy-4;y<=cy+4;y+=4)p.fillRect(QRect(3,y-1,2,2),dot);
        }
        // spinbox_r6.cpp:171-182: brown along the top for a raised
        // sensitivity, blue along the bottom for a lowered one.
        if(plural && sensitivity>0)p.fillRect(QRect(GripWidth,0,GripWidth-1+sensitivity*10,3),QColor(0x89,0x47,0,0x20));
        else if(plural && sensitivity<0)p.fillRect(QRect(GripWidth,this->height()-3,GripWidth-1-sensitivity*10,2),QColor(0,0x47,0x89,0x20));
    }
    // CQPropertyWidget::Slot85_70e060: the drag carries the value as text
    // and a picture of the field; Copy for the left button, Move for the right.
    void startValueDrag(bool move){
        const QPoint hot=this->mapFromGlobal(gripPress);
        gripButton=Qt::NoButton;setGrip(0);
        this->interpretText();
        auto mime=new QMimeData;
        mime->setText(QString::number(double(this->value()),'f',precision()));
        QPointer<Spin> self(this);
        auto d=new QDrag(this);
        d->setMimeData(mime);d->setPixmap(this->grab());d->setHotSpot(hot);
        d->exec(Qt::CopyAction|Qt::MoveAction,move?Qt::MoveAction:Qt::CopyAction);
        // The right release ends the drag; drop the menu it may raise.
        // The OLE drag loop usually eats the release, so clear the flag once
        // queued events have run rather than leave it to eat a Menu-key menu.
        if(self && move){
            self->swallowMenu=true;
            QTimer::singleShot(0,self.data(),[s=self.data()]{s->swallowMenu=false;});
        }
    }
    // Slot73_70e5d0 (left, no modifiers: at once) and Slot75_70ded0
    // (right: past 4 px).
    bool gripMove(QMouseEvent *m){
        m->accept();
        const QPoint g=m->globalPosition().toPoint();
        if(gripButton==Qt::LeftButton && (m->buttons()&Qt::LeftButton)){
            if(!(m->modifiers()&(Qt::ControlModifier|Qt::AltModifier|Qt::ShiftModifier)))startValueDrag(false);
        }else if(gripButton==Qt::RightButton && (m->buttons()&Qt::RightButton)){
            const QPoint d=g-gripPress;
            if(std::sqrt(double(d.x())*d.x()+double(d.y())*d.y())>4)startValueDrag(true);
        }else{gripButton=Qt::NoButton;setGrip(inGrip(g)?2:0);}
        return true;
    }
    bool focused()const{return this->hasFocus() || this->lineEdit()->hasFocus();}
    // CQPropertyWidget::mouseMoveEvent with no button held.
    void hover(QMouseEvent *e){
        if(!drag && e->buttons()==Qt::NoButton && focusRules().modifierMove && this->isEnabled() &&
           (e->modifiers()&(Qt::ControlModifier|Qt::ShiftModifier|Qt::AltModifier)) && !focused())
            this->setFocus(Qt::OtherFocusReason);
    }
    void pauseEnter(){
        if(!focusRules().pause || drag || focused() || !this->isEnabled())return;
        if(!pauseTimer){
            pauseTimer=new QTimer(this);pauseTimer->setSingleShot(true);
            QObject::connect(pauseTimer,&QTimer::timeout,this,[this]{
                if(!drag && this->isEnabled() && this->underMouse() && !focused() && this->window()->isActiveWindow())
                    this->setFocus(Qt::OtherFocusReason);
            });
        }
        if(!pauseTimer->isActive())pauseTimer->start(800);
    }
    // A fully selected value is the retail browse state, which steps by
    // the single step. Otherwise the user is typing.
    bool browsing()const{
        auto line=this->lineEdit();
        return line->text().isEmpty() || (line->hasSelectedText() && line->selectedText()==line->text());
    }
    // CQSpinBox::Slot107_6eb9d0: while typing, the increment is one unit of
    // the digit left of the cursor (the first digit when it is at the start).
    double digitStep()const{
        auto line=this->lineEdit();
        if(!this->specialValueText().isEmpty() && this->value()==this->minimum())return double(this->singleStep());
        QString text=line->displayText();
        int lead=0;
        const QString pre=this->prefix(),suf=this->suffix();
        if(!pre.isEmpty() && text.startsWith(pre)){text.remove(0,pre.size());lead=int(pre.size());}
        if(!suf.isEmpty() && text.endsWith(suf))text.chop(suf.size());
        const QString point=this->locale().decimalPoint();
        const bool sign=text.startsWith('-') || text.startsWith('+');
        const int dot=point.isEmpty()?-1:int(text.indexOf(point));
        QString digits=text;
        if(dot>=0)digits.remove(dot,point.size());
        if(sign)digits.remove(0,1);
        if(digits.isEmpty())return double(this->singleStep());
        for(auto c:digits)if(!c.isDigit())return double(this->singleStep());
        int digit=qMax(qBound(0,line->cursorPosition()-lead,int(text.size())),sign?2:1);
        int length=int(text.size());
        if(dot>=0){
            const int fraction=length-dot-int(point.size());
            digit+=digit>dot+1?fraction-1:fraction;
            length-=int(point.size());
        }
        const double step=std::pow(10.,length-digit);
        return qIsFinite(step) && step>0?step:double(this->singleStep());
    }
    // Keeps the cursor on the same place value after reformatting.
    void nudge(double steps,bool typing){
        auto line=this->lineEdit();
        const double step=typing?digitStep():double(this->singleStep());
        const int tail=int(line->text().size())-line->cursorPosition();
        this->interpretText();
        assign(double(this->value())+steps*step);
        if(!typing)this->selectAll();
        else line->setCursorPosition(qMax(0,int(line->text().size())-tail));
    }
    // CQSpinBox::wheelEvent: an unfocused box ignores the wheel unless a
    // modifier is held, so scrolling a panel cannot change values. Notches
    // within 200 ms accelerate up to five times.
    bool wheel(QWheelEvent *e){
        if(drag){e->accept();return true;}
        int dy=e->angleDelta().y();
        // CQSpinBox::wheelEvent (spinbox_r5.cpp:64-77): a horizontal (tilt)
        // wheel without Alt opens type-in with the value selected; a positive
        // delta moves the cursor back one place, which picks the digit later
        // wheel and arrow steps change. Only a whole-notch wheel tilt counts:
        // touchpad and partial horizontal scrolls still reach the parent.
        if(!dy && qAbs(e->angleDelta().x())>=120 && e->pixelDelta().isNull() &&
           e->phase()==Qt::NoScrollPhase && !(e->modifiers()&Qt::AltModifier)){
            if(this->isReadOnly() || !this->isEnabled())return false;
            e->accept();
            this->setFocus(Qt::OtherFocusReason);this->selectAll();
            if(e->angleDelta().x()>=0)this->lineEdit()->cursorBackward(false,1);
            return true;
        }
        // The Windows plugin turns Alt+wheel into a horizontal wheel.
        if(!dy && (e->modifiers()&Qt::AltModifier))dy=e->angleDelta().x();
        if(this->isReadOnly() || !this->isEnabled())return false;
        if(!dy){e->ignore();return true;}
        const bool focused=this->hasFocus() || this->lineEdit()->hasFocus();
        if(!focused){
            if(!(e->modifiers()&(Qt::ControlModifier|Qt::AltModifier|Qt::ShiftModifier))){e->ignore();return true;}
            this->setFocus(Qt::OtherFocusReason);
        }
        e->accept();
        wheelRest+=dy;
        const int notches=wheelRest/120;
        wheelRest%=120;
        if(!notches)return true;
        int factor=1;
        if(wheelClock.isValid()){
            const qint64 ms=wheelClock.elapsed();
            if(ms<200)factor=1-int(-4.f*((200.f-float(ms))*.005f));
        }
        wheelClock.start();
        nudge(double(notches)*factor,focused && !browsing());
        return true;
    }
    int precision()const{
        if constexpr(std::is_same_v<Base,QDoubleSpinBox>)return this->decimals();
        else return 0;
    }
    void assign(double v){
        if(!qIsFinite(v))return;
        v=qBound(double(this->minimum()),v,double(this->maximum()));
        if constexpr(std::is_integral_v<Number>)v=std::round(v);
        ++inside;this->setValue(Number(v));--inside;
    }
    void calculate(int op){
        this->interpretText();
        const double base=this->value();
        auto panel=new QWidget(this,Qt::Popup|Qt::WindowStaysOnTopHint);
        panel->setObjectName("ArithmeticPopup");
        panel->setAttribute(Qt::WA_DeleteOnClose);
        auto layout=new QVBoxLayout(panel);layout->setContentsMargins(2,2,2,2);
        auto input=new Operand(panel);input->setDecimals(precision());
        input->setMinimumWidth(qMax(115,this->width()-4));
        layout->addWidget(input);
        input->apply=[this,base](int mode,double x){
            if(!this->isEnabled() || this->isReadOnly() || this->value()!=base)return;
            const double v=mode=='+'?base+x:mode=='-'?base-x:mode=='*'?base*x:base/x;
            assign(v);
            this->selectAll();emit this->editingFinished();
        };
        panel->setWindowOpacity(.89);
        panel->adjustSize();
        auto pos=this->mapToGlobal(QPoint(0,this->height()));
        const auto screen=this->screen()->availableGeometry();
        if(pos.y()+panel->height()>screen.bottom())pos.ry()-=panel->height()+this->height();
        pos.setX(qMax(screen.left(),qMin(pos.x(),screen.right()-panel->width()+1)));
        panel->move(pos);panel->show();input->setFocus();input->choose(op);
    }
    bool editable()const{return this->isEnabled() && !this->isReadOnly();}
    // CQSpinBox::DoDragOffsetStart: the value follows horizontal motion with
    // no button held. A left or middle click keeps it, a right click or
    // Escape restores the starting value.
    void offsetMenu(){
        if(drag || !editable())return;
        this->setFocus(Qt::OtherFocusReason);this->interpretText();
        drag=Buttonless;start=QCursor::pos();original=this->value();moved=false;
        tracking=this->hasMouseTracking();this->setMouseTracking(true);
        this->grabMouse(Qt::SizeHorCursor);
    }
    void endDrag(bool cancel){
        const bool buttonless=drag==Buttonless;
        drag=Qt::NoButton;endingButton=Qt::NoButton;this->releaseMouse();
        if(buttonless)this->setMouseTracking(tracking);
        if(cancel)assign(original);
        else if(moved)emit this->editingFinished();
    }
    // Spin::finishPopup: shared commit/cancel for the Scroll and Power popups.
    void finishPopup(double startValue,bool cancel){
        if(cancel){assign(startValue);return;}
        if(double(this->value())!=startValue)emit this->editingFinished();
        this->selectAll();
    }
    // CQSpinBox::LaunchPopUpScrollerAll: centred on the menu position.
    void scrollMenu(QPoint at){
        if(!editable())return;
        this->interpretText();
        const double startValue=this->value();
        // Unparented so a popup outliving the box never calls into it.
        auto popup=new ScrollPopup(nullptr);
        QPointer<Spin> self(this);
        // Sub-step pulses build up here; assign() alone would round them away.
        auto total=std::make_shared<double>(startValue);
        popup->offset=[self,total](double steps){
            if(!self)return;
            *total=qBound(double(self->minimum()),*total+steps*double(self->singleStep()),double(self->maximum()));
            self->assign(*total);
        };
        popup->finished=[self,startValue](bool cancel){if(self)self->finishPopup(startValue,cancel);};
        popup->move(at-QPoint(16,16));popup->show();
    }
    // CQSpinBox::LaunchPopUpSlider_Horizontal: 79 pixels left of the menu
    // position and 11 below the box.
    void powerMenu(QPoint at){
        if(!editable())return;
        this->interpretText();
        const double startValue=this->value();
        auto popup=new PowerPopup(nullptr,startValue,double(this->singleStep()));
        QPointer<Spin> self(this);
        popup->changed=[self](double v){if(self)self->assign(v);};
        popup->finished=[self,startValue](bool cancel){if(self)self->finishPopup(startValue,cancel);};
        QPoint pos(at.x()-79,this->mapToGlobal(QPoint(0,this->height())).y()+11);
        if(auto screen=this->screen()){
            const auto area=screen->availableGeometry();
            pos.setX(qBound(area.left(),pos.x(),area.right()-popup->width()+1));
            if(pos.y()+popup->height()>area.bottom())pos.setY(this->mapToGlobal(QPoint(0,0)).y()-popup->height()-11);
        }
        popup->move(pos);popup->show();popup->begin();
    }
    // CQSpinBox::Slot81/SoftAddMathMenu, CQPropertyWidget::Slot80/82 and
    // CQSpinBox::Slot83: Edit/Offset/Scroll/Power, Math, the clipboard
    // group (the line editor's own actions here), then Reset (default) and
    // the always disabled Revert (P4)...
    void menu(QContextMenuEvent *e){
        const QPoint at=e->globalPos();
        auto m=this->lineEdit()->createStandardContextMenu();
        m->setParent(this,Qt::Popup);
        m->setAttribute(Qt::WA_DeleteOnClose);
        // x64: Qt's line editor actions (Undo/Redo/Cut/Copy/Paste/Delete/Select
        // All) stand in for retail's property Copy/Paste/Paste Special group.
        auto first=m->actions().value(0);
        const bool can=editable();
        auto item=[&](QString label,const char *name,auto slot){
            auto a=new QAction(label,m);a->setObjectName(QString::fromLatin1(name));a->setEnabled(can);
            QObject::connect(a,&QAction::triggered,this,slot);
            m->insertAction(first,a);
            return a;
        };
        item(Base::tr("&Edit..."),"ActivateTypeInput",[this]{
            if(!editable())return;
            this->lineEdit()->setFocus(Qt::OtherFocusReason);this->selectAll();
        });
        item(Base::tr("&Offset..."),"DoDragOffsetStart",[this]{QTimer::singleShot(0,this,[this]{offsetMenu();});});
        item(Base::tr("&Scroll..."),"LaunchPopUpScrollerAll",[this,at]{QTimer::singleShot(0,this,[this,at]{scrollMenu(at);});});
        item(Base::tr("&Power..."),"LaunchPopUpSlider_Horizontal",[this,at]{QTimer::singleShot(0,this,[this,at]{powerMenu(at);});});
        auto math=new QMenu(Base::tr("Math"),m);
        math->setEnabled(!this->isReadOnly());
        auto add=[&](QString label,int op){
            auto a=math->addAction(label,this,[this,op]{calculate(op);});
            if(op!='-')a->setShortcut(QKeySequence(op));
        };
        add(Base::tr("&Add..."),'+');add(Base::tr("&Subtract..."),'-');
        add(Base::tr("&Multiply..."),'*');add(Base::tr("&Divide..."),'/');
        m->insertMenu(first,math);
        if(first)m->insertSeparator(first);
        m->addSeparator();
        {
            auto reset=m->addAction(Base::tr("&Reset")+" ("+QString::number(defaultValue,'f',precision())+")",this,[this]{resetToDefault();});
            reset->setObjectName("ResetAllValuesToDefault");reset->setEnabled(can);
        }
        m->addAction(Base::tr("&Revert (P4)..."))->setEnabled(false);
        m->popup(at);e->accept();
    }
    bool gesture(QMouseEvent *e){
        if(drag==Buttonless){
            if(e->type()==QEvent::MouseMove){
                if(endingButton)return true;
                moved=true;
                assign(original+std::round((e->globalPosition().toPoint().x()-start.x())*dragScale)*double(this->singleStep()));
            }else if(e->type()==QEvent::MouseButtonPress){
                if(!endingButton){
                    endingButton=e->button();
                    if(e->button()==Qt::RightButton)swallowMenu=true;
                }
            }else if(e->type()==QEvent::MouseButtonRelease && endingButton && e->button()==endingButton){
                endDrag(endingButton==Qt::RightButton);
                // Platforms that raise the menu on release do so right after
                // this event; drop the flag if none arrived.
                if(swallowMenu)QTimer::singleShot(0,this,[this]{swallowMenu=false;});
            }
            return true;
        }
        if(e->type()==QEvent::MouseButtonPress)swallowMenu=false;
        if(e->type()==QEvent::MouseButtonPress && !this->isReadOnly() &&
           (e->button()==Qt::MiddleButton || (e->button()==Qt::LeftButton && e->modifiers()&Qt::ControlModifier))){
            this->setFocus(Qt::MouseFocusReason);this->interpretText();
            drag=e->button();start=e->globalPosition().toPoint();original=this->value();moved=false;
            this->grabMouse(Qt::SizeHorCursor);return true;
        }
        if(!drag)return false;
        if(e->type()==QEvent::MouseMove){
            const int pixels=e->globalPosition().toPoint().x()-start.x();
            if(moved || qAbs(pixels)>=3){
                moved=true;
                assign(original+std::round(pixels*dragScale)*double(this->singleStep()));
            }
        }else if(e->type()==QEvent::MouseButtonRelease && e->button()==drag){
            drag=Qt::NoButton;this->releaseMouse();
            if(moved)emit this->editingFinished();
        }
        return true;
    }
    // CQSpinBox::ResetAllValuesToDefault: the menu's Reset and the plural Delete key.
    void resetToDefault(){
        if(!editable())return;
        const double before=this->value();
        assign(defaultValue);
        if(double(this->value())!=before)emit this->editingFinished();
        this->selectAll();
    }
    // CQSpinBoxPluralOLD::keyPressEvent (spinbox_r10.cpp:96-130, 244-250,
    // 329-340). Only the modifier keys themselves change the sensitivity,
    // so AltGr characters and Ctrl+Alt shortcuts are not taken.
    bool pluralKey(QKeyEvent *e){
        const auto mods=e->modifiers();
        const int key=e->key();
        const bool ctrl=mods&Qt::ControlModifier,alt=mods&Qt::AltModifier,shift=mods&Qt::ShiftModifier;
        if((key==Qt::Key_Control || key==Qt::Key_Alt || key==Qt::Key_Shift) && alt && ctrl!=shift){
            e->accept();
            if(!e->isAutoRepeat())setDragSensitivity(sensitivity+(shift?1:-1));
            return true;
        }
        if(mods&(Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier))return false;
        // Delete while the value is selected rather than being typed.
        if(key==Qt::Key_Delete && !shift && browsing()){e->accept();resetToDefault();return true;}
        // '[' and ']' open type-in on the low and high end of a mixed set.
        if(key==Qt::Key_BracketLeft || key==Qt::Key_BraceLeft || key==Qt::Key_BracketRight || key==Qt::Key_BraceRight){
            e->accept();
            const bool high=key==Qt::Key_BracketRight || key==Qt::Key_BraceRight;
            this->setFocus(Qt::OtherFocusReason);
            double v=0;
            if(memberExtent && memberExtent(high,v) && qIsFinite(v)){
                auto line=this->lineEdit();
                line->setText(this->prefix()+QString::number(v,'f',precision())+this->suffix());
                line->setModified(true);
                // A type-in, as if typed: mixed-set commits listen to
                // textEdited, which setText does not emit.
                emit line->textEdited(line->text());
            }
            this->selectAll();
            return true;
        }
        return false;
    }
    // CQPropertyWidget::Slot87/Slot88: apply a dropped number, or blend
    // toward it (Paste Special, retail SetPasteBlendAmount).
    void pasteValue(double v,bool blend){
        if(!editable())return;
        this->interpretText();
        const double before=this->value();
        double target=v;
        if(blend){
            bool ok=false;
            const double amount=QInputDialog::getDouble(this,Base::tr("Paste Special"),
                Base::tr("Blend from %1 toward %2:").arg(QString::number(before,'f',precision()),QString::number(v,'f',precision())),
                .5,0,1,2,&ok,Qt::WindowFlags(),.05);
            if(!ok || !editable())return;
            target=before+(v-before)*amount;
        }
        assign(target);
        if(double(this->value())!=before)emit this->editingFinished();
        this->selectAll();
    }
    // Paste Here applies the dropped number. Paste Special Here blends toward
    // it (retail AcceptDropSpecialMenu / SetPasteBlendAmount).
    void dropMenu(double v){
        if(!editable())return;
        QMenu menu(this);
        auto here=menu.addAction(Base::tr("&Paste Here"));here->setObjectName("AcceptDropMenu");
        auto special=menu.addAction(Base::tr("&Paste Special Here..."));special->setObjectName("AcceptDropSpecialMenu");
        menu.addSeparator();
        menu.addAction(Base::tr("&Cancel"));
        auto chosen=menu.exec(this->mapToGlobal(QPoint(0,0)));
        if(!chosen || (chosen!=here && chosen!=special) || !editable())return;
        pasteValue(v,chosen==special);
    }
    bool ownDrag(const QDropEvent *d)const{return d->source()==this || d->source()==this->lineEdit();}
    bool intercept(QEvent *ev){
        switch(ev->type()){
        case QEvent::ContextMenu:
            // The right click that cancelled an Offset... drag, or any
            // menu request while that drag is still running.
            if(swallowMenu || drag==Buttonless){swallowMenu=false;ev->accept();return true;}
            menu(static_cast<QContextMenuEvent*>(ev));return true;
        case QEvent::MouseMove:{
            auto m=static_cast<QMouseEvent*>(ev);
            if(gripState==4)return gripMove(m);
            if(!drag && m->buttons()==Qt::NoButton)setGrip(inGrip(m->globalPosition().toPoint())?2:0);
            hover(m);
            return gesture(m);
        }
        case QEvent::MouseButtonPress:{
            auto m=static_cast<QMouseEvent*>(ev);
            // Slot68_70c320 / Slot71_70c3f0: a left or right press on the grip.
            // Ctrl+left keeps the value scrub.
            if(!drag && (m->button()==Qt::RightButton || (m->button()==Qt::LeftButton && !(m->modifiers()&Qt::ControlModifier))) &&
               inGrip(m->globalPosition().toPoint())){
                swallowMenu=false;gripButton=m->button();gripPress=m->globalPosition().toPoint();
                setGrip(4);m->accept();return true;
            }
            return gesture(m);
        }
        case QEvent::MouseButtonRelease:{
            auto m=static_cast<QMouseEvent*>(ev);
            if(gripState==4){
                if(m->button()==gripButton){gripButton=Qt::NoButton;setGrip(inGrip(m->globalPosition().toPoint())?2:0);}
                m->accept();return true;
            }
            return gesture(m);
        }
        case QEvent::Enter:
            pauseEnter();
            break;
        case QEvent::Leave:
            // Leaving the line editor for the box's own arrows keeps waiting.
            if(pauseTimer && !this->underMouse())pauseTimer->stop();
            if(gripState==2 && !inGrip(QCursor::pos()))setGrip(0);
            break;
        case QEvent::WindowDeactivate:case QEvent::Hide:case QEvent::UngrabMouse:
            if(drag)endDrag(true);
            if(gripState && ev->type()!=QEvent::UngrabMouse){gripButton=Qt::NoButton;setGrip(0);}
            break;
        case QEvent::DragEnter:case QEvent::DragMove:
            // A field never takes its own value back.
            if(ownDrag(static_cast<QDropEvent*>(ev))){ev->ignore();return true;}
            break;
        case QEvent::Drop:{
            // CQPropertyWidget::dropEvent (0x70dae0): Ctrl, Shift or Alt opens
            // Paste Special, a right-button drop asks first (Slot86_70cc70),
            // and a plain drop applies the number (Slot87_70cef0).
            auto d=static_cast<QDropEvent*>(ev);
            if(ownDrag(d)){d->ignore();return true;}
            if(!editable() || !d->mimeData() || !d->mimeData()->hasText())break;
            const QString text=d->mimeData()->text().trimmed();
            bool ok=false;
            double v=this->locale().toDouble(text,&ok);
            if(!ok)v=text.toDouble(&ok);
            if(!ok || !qIsFinite(v))break;
            d->setDropAction(Qt::CopyAction);d->accept();
            const auto mods=d->modifiers();
            const bool special=mods==Qt::ControlModifier || mods==Qt::ShiftModifier || mods==Qt::AltModifier;
            if(special)QTimer::singleShot(0,this,[this,v]{pasteValue(v,true);});
            else if(d->buttons()&Qt::RightButton)QTimer::singleShot(0,this,[this,v]{dropMenu(v);});
            else pasteValue(v,false);
            this->setFocus(Qt::OtherFocusReason);
            return true;
        }
        case QEvent::ShortcutOverride:case QEvent::KeyPress:{
            auto e=static_cast<QKeyEvent*>(ev);
            int op=operation(e);
            auto line=this->lineEdit();
            // Leave a leading sign available when replacing the entire value.
            if(op=='-' && (line->hasSelectedText()?line->selectionStart()<=1:line->cursorPosition()==0))op=0;
            if(drag || (op && !this->isReadOnly())){
                e->accept();
                if(ev->type()==QEvent::KeyPress){
                    if(!drag)calculate(op);
                    else if(e->key()==Qt::Key_Escape)endDrag(true);
                    else if(drag==Buttonless && (e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter))endDrag(false);
                }
                return true;
            }
            if(this->isReadOnly())break;
            if(plural && ev->type()==QEvent::KeyPress && pluralKey(e))return true;
            const auto mods=e->modifiers();
            // SoftEditorKeyPress_6f30c0: Escape restores the value from the
            // start of the edit. With nothing to undo it reaches the dialog.
            if(e->key()==Qt::Key_Escape && !(mods&~Qt::KeyboardModifiers(Qt::KeypadModifier)) &&
               (line->isModified() || double(this->value())!=editStart)){
                e->accept();
                if(ev->type()==QEvent::KeyPress){assign(editStart);line->setModified(false);this->selectAll();}
                return true;
            }
            // While typing, arrows step the digit left of the cursor and the
            // page keys ten of them. A fully selected value keeps Qt stepping.
            if(ev->type()==QEvent::KeyPress && !(mods&(Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier)) && !browsing()){
                const int key=e->key();
                const double steps=key==Qt::Key_Up?1:key==Qt::Key_Down?-1:key==Qt::Key_PageUp?10:key==Qt::Key_PageDown?-10:0;
                if(steps!=0){e->accept();nudge(steps,true);return true;}
            }
            break;
        }
        case QEvent::FocusIn:
            if(!drag && static_cast<QFocusEvent*>(ev)->reason()!=Qt::PopupFocusReason){
                editStart=double(this->value());this->lineEdit()->setModified(false);
            }
            break;
        default:break;
        }
        return false;
    }
public:
    void setDragSensitivity(int exponent){
        sensitivity=qBound(-10,exponent,10);dragScale=std::ldexp(1.,sensitivity);
        if(layer)layer->update();
    }
    // CQSpinBoxPluralOLD keys: Ctrl+Alt / Shift+Alt step the sensitivity
    // (shown as a bar), Delete resets, '[' / ']' type in a set's ends.
    void setPluralKeys(bool on){plural=on;if(layer)layer->update();}
    // For '[' / ']': stores the lowest or highest member value of a mixed
    // set and returns true; returns false when the set is uniform.
    std::function<bool(bool high,double &value)> memberExtent;
    QSize sizeHint()const override{QSize s=Base::sizeHint();s.rwidth()+=GripWidth;return s;}
    QSize minimumSizeHint()const override{QSize s=Base::minimumSizeHint();s.rwidth()+=GripWidth;return s;}
    // The context menu's "Reset (<default>)" target (CQSpinBox::Slot83).
    // Retail always offers the item; an unset default is zero.
    void setDefaultValue(double v){if(qIsFinite(v))defaultValue=v;}
    void clearDefaultValue(){defaultValue=0;}
    explicit Spin(QWidget *parent=nullptr):Base(parent){
        this->lineEdit()->installEventFilter(this);
        // Qt::WheelFocus would focus the box before wheel() can ignore it.
        this->setFocusPolicy(Qt::StrongFocus);
        // Buttonless moves reach hover() and the grip highlight only with tracking on.
        this->setMouseTracking(true);this->lineEdit()->setMouseTracking(true);
        layer=new GripLayer(this);
        layer->paint=[this](QPainter &p){paintLayer(p);};
        QObject::connect(this,&Base::editingFinished,this,[this]{
            editStart=double(this->value());this->lineEdit()->setModified(false);
        });
        QObject::connect(this,&Base::valueChanged,this,[this]{
            if(!inside && !drag && !this->lineEdit()->isModified())editStart=double(this->value());
        });
    }
    void stepBy(int steps)override{++inside;Base::stepBy(steps);--inside;}
    void resizeEvent(QResizeEvent *e)override{Base::resizeEvent(e);layoutGrip();}
    bool event(QEvent *e)override{
        ++inside;
        const bool done=(e->type()==QEvent::Wheel && wheel(static_cast<QWheelEvent*>(e))) || intercept(e) || Base::event(e);
        --inside;
        return done;
    }
    bool eventFilter(QObject *obj,QEvent *e)override{
        ++inside;
        const bool done=(obj==this->lineEdit() && intercept(e)) || Base::eventFilter(obj,e);
        --inside;
        return done;
    }
};
using Decimal=Spin<QDoubleSpinBox>;
using Integer=Spin<QSpinBox>;
}
