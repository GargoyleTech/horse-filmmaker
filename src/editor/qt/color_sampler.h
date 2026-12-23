#pragma once
#include <QtWidgets/QtWidgets>
#include <functional>

namespace ElementColors {
// CQColorSampler (0x705680, 0x705f60). Only keep the small patch used
// by the magnifier. Nothing outside it needs to be captured or stored.
class Sampler final:public QToolButton {
    QTimer timer;
    QPixmap lens,dropper{"tools:images/cursors/eyedropper.png"};
    QPoint origin,last,lastRead;
    QColor original,working;
    int extent=6,strength=100,wheelDelta=0;
    bool active=false,latched=false,moved=false,hasRead=false;
    static QImage screenPatch(QPoint pos,int size){
        auto screen=QGuiApplication::screenAt(pos);if(!screen)return {};
        const auto geometry=screen->geometry();
        const auto local=pos-geometry.topLeft();
        const QRect requested(local-QPoint(size/2,size/2),QSize(size,size));
        const QRect clipped=requested.intersected(QRect(QPoint(),geometry.size()));
        if(clipped.isEmpty())return {};
        auto image=screen->grabWindow(0,clipped.x(),clipped.y(),clipped.width(),clipped.height()).toImage();
        if(image.isNull())return {};
        // Use the screen's local logical coordinates, including at negative
        // desktop origins. Pad clipped edges to keep the sample centered.
        image.setDevicePixelRatio(1);
        image=image.scaled(clipped.size(),Qt::IgnoreAspectRatio,Qt::FastTransformation);
        if(clipped==requested)return image;
        QImage patch(size,size,QImage::Format_RGB32);patch.fill(Qt::black);
        QPainter painter(&patch);painter.drawImage(clipped.topLeft()-requested.topLeft(),image);
        return patch;
    }
    void capture(bool apply=true){
        if(!active)return;
        const auto patch=readPatch(last,extent);
        if(patch.isNull()){lens={};setCursor(Qt::ForbiddenCursor);update();return;}
        auto color=patch.pixelColor(patch.width()/2,patch.height()/2).toRgb();
        color.setAlpha(255);
        lens=QPixmap::fromImage(patch.scaled(32,32,Qt::IgnoreAspectRatio,Qt::FastTransformation));
        QPixmap cursor(32,32);cursor.fill(Qt::transparent);
        {
            QPainter p(&cursor);p.drawPixmap(QRect(0,7,24,24),lens);
            p.setPen(Qt::black);p.drawRect(0,7,23,23);
            if(!dropper.isNull())p.drawPixmap(QRect(5,1,24,24),dropper);
            p.setPen(Qt::white);p.drawRect(10,17,4,4);
            p.setPen(Qt::black);p.drawRect(11,18,2,2);
        }
        setCursor(QCursor(cursor,12,19));
        if(apply){
            working=pulse(working,color,strength);
            hasRead=true;lastRead=last;preview(working);
        }
        update();
    }
    void finish(bool accept){
        if(!active)return;
        timer.stop();pending=false;
        if(accept && (!hasRead || last!=lastRead))capture();
        active=false;latched=false;
        qApp->removeEventFilter(this);
        if(QWidget::mouseGrabber()==this)releaseMouse();
        unsetCursor();lens={};setDown(false);update();
        if(!accept || !hasRead || lastRead!=last || !working.isValid()){
            if(cancelled)cancelled();else preview(original);
        }
        if(status)status({});
    }
    void hint(){
        if(status)status(tr("Blend %1%   •   %2 × %2 px   •   Esc to cancel").arg(strength).arg(extent));
    }
    void mousePressEvent(QMouseEvent *e)override{
        if(active){
            last=e->globalPosition().toPoint();
            finish(e->button()==Qt::LeftButton);e->accept();return;
        }
        if(e->button()!=Qt::LeftButton || !current || !preview){e->ignore();return;}
        setFocus(Qt::MouseFocusReason);
        original=working=current();
        origin=last=e->globalPosition().toPoint();wheelDelta=0;
        active=true;moved=latched=hasRead=false;
        qApp->installEventFilter(this);
        grabMouse();setDown(true);hint();setCursor(Qt::CrossCursor);e->accept();
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(!active)return;
        last=e->globalPosition().toPoint();
        if(hasRead && last==lastRead){pending=false;return;}
        if(!moved && !latched && (last-origin).manhattanLength()<4)return;
        moved=true;
        if(!timer.isActive()){capture();timer.start();}
        else pending=true;
        e->accept();
    }
    void mouseReleaseEvent(QMouseEvent *e)override{
        if(!active)return;
        last=e->globalPosition().toPoint();
        if(e->button()!=Qt::LeftButton)finish(false);
        else if(moved || (last-origin).manhattanLength()>=4)finish(true);
        else latched=true;
        e->accept();
    }
    bool pending=false;
    bool eventFilter(QObject *watched,QEvent *event)override{
        if(!active)return false;
        auto type=event->type();
        if((watched==window() && (type==QEvent::WindowDeactivate || type==QEvent::Hide)) ||
            (watched==this && (type==QEvent::Hide || type==QEvent::UngrabMouse)) ||
            type==QEvent::ApplicationDeactivate){
            finish(false);return false;
        }
        if(type==QEvent::ShortcutOverride || type==QEvent::KeyPress){
            auto k=static_cast<QKeyEvent*>(event);
            if(type==QEvent::ShortcutOverride){k->accept();return true;}
            if(k->key()==Qt::Key_Up || k->key()==Qt::Key_Down){
                strength=qBound(0,strength+(k->key()==Qt::Key_Up?1:-1),100);hint();
            }else if(k->key()==Qt::Key_Return || k->key()==Qt::Key_Enter)finish(true);
            else if(k->key()==Qt::Key_Escape)finish(false);
            else if(k->key()==Qt::Key_F4 && k->modifiers().testFlag(Qt::AltModifier)){finish(false);return false;}
            return true;
        }
        if(type==QEvent::Wheel){
            auto wheel=static_cast<QWheelEvent*>(event);
            wheelDelta+=wheel->angleDelta().y();
            int steps=wheelDelta/120;wheelDelta%=120;
            if(wheel->modifiers()&Qt::ShiftModifier)steps*=10;
            if(wheel->modifiers()&Qt::ControlModifier){
                extent=qBound(1,extent+steps,64);
                if(moved)capture(false);
            }else strength=qBound(0,strength+steps,100);
            hint();event->accept();return true;
        }
        return false;
    }
    void paintEvent(QPaintEvent *e)override{
        QToolButton::paintEvent(e);
        if(!active || lens.isNull())return;
        QPainter p(this);QRect box=rect().adjusted(2,2,-2,-2);
        p.drawPixmap(box,lens);p.setPen(Qt::white);p.drawRect(QRect(box.center()-QPoint(2,2),QSize(5,5)));
        p.setPen(Qt::black);p.drawRect(QRect(box.center()-QPoint(1,1),QSize(3,3)));
    }
public:
    std::function<QImage(QPoint,int)> readPatch=screenPatch;
    std::function<QColor()> current;
    std::function<void(QColor)> preview;
    std::function<void()> cancelled;
    std::function<void(QString)> status;
    static QColor pulse(QColor base,QColor sample,int percent){
        float t=percent*.01f;
        return QColor::fromRgbF(base.redF()*(1-t)+sample.redF()*t,base.greenF()*(1-t)+sample.greenF()*t,
                               base.blueF()*(1-t)+sample.blueF()*t,base.alphaF()*(1-t)+sample.alphaF()*t);
    }
    Sampler(){
        setObjectName("ColorSampler");setAccessibleName(tr("Sample screen color"));
        setFixedSize(34,32);setMouseTracking(true);setFocusPolicy(Qt::StrongFocus);
        if(dropper.isNull())setText(tr("Pick"));else{setIcon(dropper);setIconSize(QSize(24,24));}
        setToolTip(tr("Click then pick, or drag to sample. Wheel or Up/Down changes blend. Ctrl+wheel changes magnification. Shift speeds up the wheel. Escape or right-click cancels."));
        timer.setSingleShot(true);timer.setInterval(50);
        connect(&timer,&QTimer::timeout,this,[this]{
            if(active && pending){pending=false;capture();timer.start();}
        });
    }
};
}
