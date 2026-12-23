// CUberScreenManipulatorHelper Pick 0x25bc70, DrawQt 0x25df30,
// Drag 0x25d4b0. Part 3 is shared with ordinary screen-plane moves.
namespace ScreenGizmo {
enum { Move=3,Roll=4,Free=5,Pivot=6 };
static int hit(QPointF d){
    if(qAbs(d.x())<12 && qAbs(d.y())<12)return Move;
    double radius=std::hypot(d.x(),d.y());
    if(radius<90)return Free;
    if(radius<100)return Roll;
    if(radius<=112 && qAbs(std::atan2(d.y(),d.x()))>=3.05432619099)return Pivot;
    return -1;
}
static QVector3D ball(const HandleView &view,QPointF d){
    // Source camera columns are forward, left, up.
    float x=float(d.x()/90.),y=float(d.y()/90.);
    return (view.f*std::sqrt(qMax(0.f,1-x*x-y*y))-view.r*x+view.u*y).normalized();
}
static bool setPivot(const QString &id,QVector3D offset){
    auto it=transforms.find(id);auto h=worldHandles.find(id);
    if(it==transforms.end() || !it->ref.setPivot || h==worldHandles.end())return false;
    float value[]={offset.x(),offset.y(),offset.z()};
    if(!it->ref.setPivot(it->ref.pivotHandle,value))return false;
    memcpy(it->ref.pivot,value,sizeof value);h->offset=offset;
    ++s.revision;
    return true;
}
static void draw(QPainter &p,QPointF center,int part,bool dragging,QPointF start,QPointF cursor,double degrees){
    if(dragging && part==Move)return;
    p.save();p.translate(center);
    auto arc=[&](double radius,double width,int opacity,double angle,double sweep){
        p.setPen(QPen(QColor(255,155,0,opacity),width,Qt::SolidLine,Qt::FlatCap));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(-radius,-radius,2*radius,2*radius),qRound(angle*16),qRound(sweep*16));
    };
    arc(95,10,dragging?64:part==Roll?255:128,0,360);
    p.setPen(Qt::NoPen);p.setBrush(QColor(255,155,0,dragging?64:part==Pivot?255:128));
    p.drawRect(QRectF(-108,-8,8,16));p.drawChord(QRectF(-116,-8,16,16),90*16,180*16);
    if(part==Roll && dragging){
        double angle=-std::atan2(start.y()-center.y(),start.x()-center.x())*57.295779513;
        double width=10/qMax(1.,std::ceil(qAbs(degrees)/360.));
        if(width<10)arc(95-width*.5,10-width,255,0,360);
        arc(100-width*.5,width,255,angle,-std::fmod(degrees,360.));
    }
    if(part==Free){
        if(dragging){
            p.setPen(Qt::yellow);p.drawLine(QPointF(),start-center);p.drawLine(QPointF(),cursor-center);
        }else{
            p.setBrush(QColor(255,255,0,32));p.drawEllipse(QPointF(),90.,90.);
        }
    }
    if(!dragging){
        p.setPen(Qt::NoPen);p.setBrush(QColor(255,255,0,part==Move?255:120));
        p.drawRect(QRectF(-12,-12,24,24));
    }
    p.restore();
}
}
