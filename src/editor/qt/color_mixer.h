#pragma once
#include "element_colors.h"
#include <functional>

namespace ElementColors {
// The retail mixer blends each vertical pair, then blends those results.
class Mixer final : public QWidget {
    int dropCorner=-1;
    QColor dropColor;
    QPoint dropPosition;

    static QColor blend(QColor a,QColor b,double t){
        t=qBound(0.0,t,1.0);
        auto channel=[t](int x,int y){return int(x*(1.0-t)+y*t);};
        return QColor(channel(a.red(),b.red()),channel(a.green(),b.green()),
                      channel(a.blue(),b.blue()),255);
    }
    static QColor interpolated(const QColor *c,double x,double y){
        return blend(blend(c[0],c[1],y),blend(c[2],c[3],y),x);
    }
    int quadrant(QPointF pos)const{
        return (pos.x()>=width()/2.0?2:0)+(pos.y()>=height()/2.0?1:0);
    }
    void choose(QPointF pos){
        if(!picked || width()<=0 || height()<=0)return;
        picked(at(pos.x()/width(),pos.y()/height()));
    }
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);
        QColor preview[4]={corners[0],corners[1],corners[2],corners[3]};
        if(dropCorner>=0)preview[dropCorner]=dropColor;
        const int step=qMax(2,width()/256);
        for(int x=0;x<width();x+=step){
            double t=width()?double(x)/width():0;
            QLinearGradient g(0,0,0,height());
            g.setColorAt(0,blend(preview[0],preview[2],t));
            g.setColorAt(1,blend(preview[1],preview[3],t));
            p.fillRect(x,0,step,height(),g);
        }
        p.setPen(QColor(0,0,0,128));p.setBrush(Qt::NoBrush);
        p.drawRect(rect().adjusted(0,0,-1,-1));
        if(dropCorner>=0){
            // CQColorMixer::paintEvent (0x706340): a layered glow at the
            // pointer, then the solid target corner on top.
            p.setRenderHint(QPainter::Antialiasing);p.setPen(Qt::NoPen);
            const int rings[4][2]={{12,50},{9,75},{6,100},{4,255}};
            for(auto &ring:rings){
                p.setBrush(QColor(dropColor.red(),dropColor.green(),dropColor.blue(),ring[1]));
                p.drawEllipse(dropPosition,ring[0],ring[0]);
            }
            p.setRenderHint(QPainter::Antialiasing,false);p.setBrush(Qt::NoBrush);
            const int size=qMin(32,qMin(width(),height()));
            QRect corner(dropCorner>=2?width()-size:0,
                         (dropCorner&1)?height()-size:0,size,size);
            p.fillRect(corner,QColor(dropColor.red(),dropColor.green(),dropColor.blue()));
            p.setPen(Qt::black);p.drawRect(corner.adjusted(0,0,-1,-1));
            p.setPen(Qt::white);p.drawRect(corner.adjusted(1,1,-2,-2));
        }
    }
    void mousePressEvent(QMouseEvent *e)override{
        if(e->button()==Qt::LeftButton){choose(e->position());e->accept();}
        else QWidget::mousePressEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e)override{
        if(e->buttons()&Qt::LeftButton){choose(e->position());e->accept();}
        else QWidget::mouseMoveEvent(e);
    }
    void dragEnterEvent(QDragEnterEvent *e)override{
        auto color=read(e->mimeData());
        if(!color.isValid())return;
        dropColor=color;dropPosition=e->position().toPoint();dropCorner=quadrant(e->position());
        update();e->acceptProposedAction();
    }
    void dragMoveEvent(QDragMoveEvent *e)override{
        if(dropCorner<0)return;
        dropPosition=e->position().toPoint();dropCorner=quadrant(e->position());
        update();e->acceptProposedAction();
    }
    void dragLeaveEvent(QDragLeaveEvent *e)override{
        dropCorner=-1;update();e->accept();
    }
    void dropEvent(QDropEvent *e)override{
        auto color=read(e->mimeData());
        if(color.isValid()){
            corners[quadrant(e->position())]=color;e->acceptProposedAction();
        }
        dropCorner=-1;update();
    }
    void contextMenuEvent(QContextMenuEvent *e)override{
        auto color=read(QApplication::clipboard()->mimeData());
        QMenu menu(this);
        const QStringList labels={tr("Top left"),tr("Bottom left"),tr("Top right"),tr("Bottom right")};
        for(int i=0;i<4;++i){
            auto action=menu.addAction(QIcon(sample(corners[i],16,16)),tr("Paste into %1").arg(labels[i]));
            action->setEnabled(color.isValid());
            connect(action,&QAction::triggered,this,[this,i,color]{corners[i]=color;update();});
        }
        menu.exec(e->globalPos());
    }
public:
    std::function<void(QColor)> picked;
    QColor corners[4]={QColor(0xac,0xaa,0xb8),QColor(0x96,0x94,0xa6),
                       QColor(0x75,0x72,0x88),QColor(0x59,0x57,0x68)};
    explicit Mixer(QWidget *parent=nullptr):QWidget(parent){
        setMinimumSize(128,128);setAcceptDrops(true);setMouseTracking(true);
        setAccessibleName(tr("Four-corner color mixer"));
        setToolTip(tr("Click or drag to mix. Drop a color onto a corner to change it."));
    }
    QColor at(double x,double y)const{return interpolated(corners,x,y);}
};
}
