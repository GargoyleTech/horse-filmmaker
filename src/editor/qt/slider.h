#pragma once
// A label that keeps its full text for tooltips and elides only while painting.
class CQElidedLabel : public QLabel {
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        QRect area=contentsRect().adjusted(2,0,-2,0);
        QString shown=fontMetrics().elidedText(text(),Qt::ElideMiddle,qMax(0,area.width()));
        style()->drawItemText(&painter,area,alignment(),palette(),isEnabled(),shown,foregroundRole());
    }
};
// The style build also compiles the general CQSlider painters against this
// header. Animation Set Editor rows use the simpler CQHandlelessSlider UI.
class CQSlider : public QSlider {
    int m_nDragState=0,startValue=0;
    bool m_b70=false,m_bDragging=false;
    double m_flMinimum=0,m_flMaximum=1,m_flDefaultValue;
    QVector<double> m_values;
    void PaintFillStandard(QPainter*);
    void PaintBackgroundCapsule(QPainter*);
    void PaintValueHandle(QPainter*,QRect,double,bool);
    void SetTabPen(QPainter*);
    double ValueToPixel(double);
    void PaintTabLine(QPainter*);
    QString label;
    double units,startPeer=0;
    QString displayName()const{return linked && !pairedName.isEmpty()?pairedName:label;}
    void applyValues(int left,double right){
        bool changed=linked && peerValue!=right;
        if(linked)peerValue=right;
        // A right-only gesture has no QSlider change to carry its signal.
        if(left!=value())setValue(left);
        else if(changed){update();emit valueChanged(left);}
    }
protected:
    QPoint pressPoint,lastPoint;
    qint64 travelTenths=0;
    bool nativeDrag=false;
    void beginRelative(QMouseEvent *e){
        pressPoint=lastPoint=e->globalPosition().toPoint();
        nativeDrag=e->spontaneous() && isActiveWindow();
        travelTenths=0;
        setCursor(Qt::BlankCursor);setSliderDown(true);e->accept();
    }
    double relativeMove(QMouseEvent *e,double low){
        // Only scale the new displacement when Shift changes. Sample the
        // live pointer during native capture to ignore queued warp events.
        bool live=nativeDrag && isActiveWindow() && e->spontaneous() && (e->buttons()&Qt::LeftButton);
        QPoint point=live?QCursor::pos():e->globalPosition().toPoint();
        int dx=point.x()-lastPoint.x();
        lastPoint=point;
        // CQHandlelessSlider and CQPresetSlider clamp the delta from
        // the press point. Keep overshoot so retracing a drag undoes it.
        travelTenths+=qint64(dx)*((e->modifiers()&Qt::ShiftModifier)?1:10);
        if(live && dx && !QGuiApplication::screenAt(point+QPoint(dx>0?1:-1,0))){
            if(auto screen=QGuiApplication::screenAt(point)){
                QCursor::setPos(screen->geometry().center());
                lastPoint=QCursor::pos();
            }
        }
        e->accept();return qBound(low,travelTenths/(10.*qMax(1,width())),1.);
    }
    void restorePointer(){
        if(nativeDrag && isSliderDown() && isActiveWindow() && QGuiApplication::screenAt(pressPoint))
            QCursor::setPos(pressPoint);
        nativeDrag=false;
    }
public:
    QString id,peer,pairedName;
    double peerValue=0,peerNeutral=0;
    int balance=10;
    void setNeutral(double n){if(n!=m_flDefaultValue){m_flDefaultValue=n;update();}}
    
    bool linked=false;
    bool active=false;
    CQSlider(const QString &key,const QString &name,double neutral,double lo,double hi,double scale):
        QSlider(Qt::Horizontal),m_flMinimum(lo),m_flMaximum(hi),m_flDefaultValue(neutral),label(name),units(scale),id(key){
        setObjectName("QFloatControlSlider");
        setFixedHeight(14);setRange(qRound(lo*units),qRound(hi*units));setFocusPolicy(Qt::ClickFocus);
        setToolTip(tr("Drag left or right to adjust. Shift for fine changes. Double-click for numbers. Right-click for options."));
    }
    QSize minimumSizeHint()const override{return QSize(100,14);}
    QSize sizeHint()const override{return minimumSizeHint();}
    bool event(QEvent *e)override{
        if(isSliderDown() && objectName()!="QPresetSlider" &&
           (e->type()==QEvent::UngrabMouse || e->type()==QEvent::Hide ||
            e->type()==QEvent::WindowDeactivate || (e->type()==QEvent::EnabledChange && !isEnabled()))){
            unsetCursor();
            setSliderDown(false);
        }
        if(e->type()==QEvent::ToolTip && objectName()!="QPresetSlider"){
            auto help=static_cast<QHelpEvent*>(e);
            auto format=[&](double v){return QString::number(v,'f',units>1000?6:3);};
            QString text=format(value()/units);
            if(linked)text=tr("L %1   R %2").arg(text,format(peerValue));
            QToolTip::showText(help->globalPos(),displayName()+"  "+text+"\n"+toolTip(),this);
            return true;
        }
        return QSlider::event(e);
    }
    void paintEvent(QPaintEvent*)override{
        QRect r(0,0,width()-1,height()-1);
        QPainter p(this);
        QColor color=palette().color(QPalette::Active,QPalette::WindowText);
        color.setAlpha(40);
        // Retail rows are normalized. Host curves such as camera FOV
        // and aperture are stored in their native units.
        auto pixel=[&](double v){
            double extent=m_flMaximum-m_flMinimum;
            return extent>0?int(r.width()*qBound(0.,(v-m_flMinimum)/extent,1.)):0;
        };
        auto fill=[&](double v,int y,int h,double base){
            int x=pixel(v),neutral=pixel(base);
            p.fillRect(qMin(neutral,x),y,qAbs(x-neutral),h,color);
        };
        if(linked){
            int half=r.height()/2;
            fill(value()/units,0,half,m_flDefaultValue);
            fill(peerValue,half,r.height()-half,peerNeutral);
        }else fill(value()/units,0,r.height(),m_flDefaultValue);
        QRect textRect=r.adjusted(2,0,-2,0);
        QString shown=fontMetrics().elidedText(displayName(),Qt::ElideMiddle,qMax(0,textRect.width()));
        style()->drawItemText(&p,textRect,Qt::AlignCenter,palette(),isEnabled(),shown);
    }
    void mousePressEvent(QMouseEvent *e)override{
        if(isSliderDown() || e->button()!=Qt::LeftButton){e->ignore();return;}
        startValue=value();startPeer=peerValue;
        beginRelative(e);
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(!isSliderDown())return;
        double delta=relativeMove(e,-1.)*(m_flMaximum-m_flMinimum);
        double b=linked?qBound(0,balance,20)*.05:.5;
        int left=qRound(qBound(double(minimum()),startValue+units*delta*qMin(1.,2*(1-b)),double(maximum())));
        double right=qBound(m_flMinimum,startPeer+delta*qMin(1.,2*b),m_flMaximum);
        applyValues(left,right);e->accept();
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if(e->button()!=Qt::LeftButton){e->ignore();return;}
        // CQHandlelessSlider restores an arrow after a left-button drag.
        restorePointer();setCursor(Qt::ArrowCursor);setSliderDown(false);update();e->accept();
    }
    void wheelEvent(QWheelEvent *e){e->ignore();}
};

// Presets are relative gestures. A click starts a transaction without
// changing the pose. QSlider supplies the existing editor signals.
class CQPresetSlider final:public CQSlider {
    QString m_Text;
    float m_flDelta=0;
public:
    CQPresetSlider(const QString &key,const QString &name):
        CQSlider(key,name,0,0,1,1000),m_Text(name){
        setObjectName("QPresetSlider");setFixedHeight(14);setFocusPolicy(Qt::ClickFocus);setCursor(Qt::ArrowCursor);
    }
    QSize minimumSizeHint()const override{return QSize(100,14);}
    void paintEvent(QPaintEvent*)override;
    // Retail's handleless widget has no independent slider position.
    // Let the scroll area handle wheels and don't leave a stale value
    // behind when a popup or a window switch interrupts a drag.
    void wheelEvent(QWheelEvent *e)override{e->ignore();}
    void keyPressEvent(QKeyEvent *e)override{e->ignore();}
    void finishDrag(){
        m_flDelta=0;setCursor(Qt::ArrowCursor);
        if(isSliderDown())setSliderDown(false);
        update();
    }
    bool event(QEvent *e)override{
        if(isSliderDown() && (e->type()==QEvent::UngrabMouse || e->type()==QEvent::Hide ||
           e->type()==QEvent::WindowDeactivate || (e->type()==QEvent::EnabledChange && !isEnabled())))
            finishDrag();
        return CQSlider::event(e);
    }
    void mousePressEvent(QMouseEvent *e)override{
        if(e->button()!=Qt::LeftButton){e->ignore();return;}
        if(!isSliderDown())beginRelative(e);
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(!isSliderDown())return;
        m_flDelta=float(relativeMove(e,0.));
        setValue(qRound(1000*m_flDelta));update();e->accept();
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if(e->button()!=Qt::LeftButton){e->ignore();return;}
        restorePointer();finishDrag();e->accept();
    }
};
