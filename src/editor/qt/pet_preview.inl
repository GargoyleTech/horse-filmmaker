// PET camera and simulation are independent of the film's viewport and clock.
class PetPreview final:public QWidget {
    QPoint last;
    int dragging=-1,chosen=-1;
    bool cancelled=false;
    float origin[3]={};
    double dragScale=1;
    // Same camera basis and 60 degree horizontal field as SFMPetRenderHelper.
    QPointF project(double x,double y,double z,double &scale)const{
        double c=std::cos(yaw),s=std::sin(yaw),a=std::cos(pitch),b=std::sin(pitch);
        x-=center[0];y-=center[1];z-=center[2];
        double depth=distance+(x*s+y*c)*a-z*b;
        scale=width()*.8660254/qMax(.1,depth);
        return QPointF(width()*.5+scale*(x*c-y*s),height()*.5-scale*(z*a+(x*s+y*c)*b));
    }
    bool spatial(int i)const{return i>=0 && i<cpCount && (((used&~numeric)>>i)&1);}
    int hitPoint(QPointF at)const{
        if(!(flags&8))return -1;
        double best=100;
        int hit=-1;
        for(int i=0;i<cpCount;++i)if(spatial(i)){
            auto v=xyz+3*i;double scale;
            auto d=project(v[0],v[1],v[2],scale)-at;
            double d2=QPointF::dotProduct(d,d);
            if(scale>width()*2 || d2>best)continue;
            if(d2==best && hit>=0 && i!=chosen)continue;
            best=d2;hit=i;
        }
        return hit;
    }
    void finishPoint(bool cancel){
        int i=dragging;if(i<0)return;
        dragging=-1;unsetCursor();
        if(cancel){
            cancelled=true;
            std::copy_n(origin,3,xyz+i*3);
            if(pointChanged)pointChanged(i);
            schedule();
        }
        update();
    }
    double yaw=.6,pitch=.28,distance=160;
    float center[3]={};
    QVector<float> samples;
    QTimer redraw;
    int at=0;
    using Probe=int(*)(const void*,const void*,int,unsigned long long*,unsigned long long*);
    using Samples=int(*)(const void*,const void*,int,int,float,float*,int,const float*,int,int);
    using Render=int(*)(const void*,const void*,int,int,float,const float*,int,float,float,float,int,int,unsigned char*,int,int,const float*,const void*);
    template<class T> static T api(const char *name){
        return reinterpret_cast<T>(GetProcAddress(GetModuleHandleW(L"client.dll"),name));
    }
public:
    std::function<void(int)> pointChanged;
    void choosePoint(int i){chosen=i;update();}
    ParticleDefs::Definition effect;
    QByteArray helper;
    int count=0,seed=1,stopAt=-1,flags=0;
    float xyz[64*3]={};
    unsigned long long used=0,numeric=0;
    int cpCount=1;
    QColor background=Qt::black;
    bool material=true;
    QImage frame;
    QString note;
    explicit PetPreview(QWidget *parent):QWidget(parent){
        setMinimumSize(200,140);setFocusPolicy(Qt::ClickFocus);
        setToolTip(tr("Left drag to orbit, middle or Shift drag to pan, right drag or scroll to zoom. Double-click to reset."));
        redraw.setSingleShot(true);
        connect(&redraw,&QTimer::timeout,this,[this]{refresh();});
    }
    void schedule(){
        if(!redraw.isActive())redraw.start(20);
    }
    void refresh(){if(!effect.bytes.isEmpty())sample(at);else update();}
    void resetEffect(){
        finishPoint(false);chosen=-1;redraw.stop();effect={};helper.clear();count=0;frame={};stopAt=-1;used=numeric=0;cpCount=1;
        std::fill_n(xyz,64*3,0.f);
        note=tr("Press Play or scrub to simulate.");update();
    }
    bool probe(){
        auto fn=api<Probe>("SFMPetControls");
        bool ok=fn && fn(effect.uid.constData(),effect.bytes.constData(),int(effect.bytes.size()),&used,&numeric)>=0;
        if(!ok)used=1;
        for(int i=0;i<64;++i)if((used>>i)&1)cpCount=i+1;
        return ok;
    }
    // CParticleSnapshotPanel draws on (32,32,32). *status receives the
    // helper result, or -5 when the client lacks the export.
    static QImage snapshot(const ParticleDefs::Definition &def,int ms,int *status=nullptr){
        auto fn=api<Render>("SFMPetRenderHelper");
        if(status)*status=-5;
        if(!fn)return {};
        QImage image(120,88,QImage::Format_RGBA8888);
        float xyz[64*3]={},center[3]={0,0,24};
        int n=fn(def.uid.constData(),def.bytes.constData(),int(def.bytes.size()),1,ms*.001f,
                 xyz,1,.6f,.28f,150,120,88,image.bits(),0x202020,1,center,nullptr);
        if(status)*status=n;
        return n>=0?image:QImage();
    }
    void sample(int ms){
        redraw.stop();at=ms;
        if(effect.bytes.isEmpty()){resetEffect();return;}
        const auto id=effect.uid.constData(),bytes=effect.bytes.constData();
        const int size=int(effect.bytes.size()),mode=flags|((stopAt+1)<<8);
        int result=-5;
        if(material){
            auto fn=api<Render>("SFMPetRenderHelper");
            auto res=this->size().boundedTo(QSize(1024,1024));
            res=this->size().scaled(res,Qt::KeepAspectRatio).expandedTo(QSize(16,16));
            if(frame.size()!=res)frame=QImage(res,QImage::Format_RGBA8888);
            if(fn)result=fn(id,bytes,size,seed,ms*.001f,xyz,cpCount,float(yaw),float(pitch),float(distance),
                             res.width(),res.height(),frame.bits(),int(background.rgb()&0xffffff),mode,center,helper.size()==16?helper.constData():nullptr);
        }
        if(!material || result<0){
            frame={};
            samples.resize(8192*8);
            auto fn=api<Samples>("SFMPetSamples");
            count=fn?fn(id,bytes,size,seed,ms*.001f,samples.data(),8192,xyz,cpCount,mode):-5;
        }else count=result;
        note=count<0?tr("Simulation unavailable (%1)").arg(count):
            tr("%1  |  %2 %3  |  %4 s").arg(effect.name).arg(count).arg(frame.isNull()?tr("samples"):tr("particles")).arg(ms*.001,0,'f',2);
        if(material && result<0)note+=tr("\nMaterial preview unavailable (%1)").arg(result);
        update();
    }
    void resizeEvent(QResizeEvent*) override{if(material && !effect.bytes.isEmpty())schedule();}
    void zoom(double factor){distance=qBound(1.,distance*factor,50000.);schedule();}
    void wheelEvent(QWheelEvent *e) override{if(dragging<0)zoom(std::pow(1.15,-e->angleDelta().y()/120.));}
    void mouseDoubleClickEvent(QMouseEvent *e) override{
        if(dragging>=0 || hitPoint(e->position())>=0)return;
        std::fill_n(center,3,0.f);yaw=.6;pitch=.28;distance=160;schedule();
    }
    void mousePressEvent(QMouseEvent *e) override{
        if(dragging>=0)return;
        cancelled=false;last=e->pos();
        if(e->button()!=Qt::LeftButton || e->modifiers()!=Qt::NoModifier)return;
        dragging=hitPoint(e->position());
        if(dragging<0)return;
        chosen=dragging;
        std::copy_n(xyz+3*dragging,3,origin);
        project(origin[0],origin[1],origin[2],dragScale);
        setCursor(Qt::ClosedHandCursor);update();
    }
    void mouseReleaseEvent(QMouseEvent *e) override{
        if(e->button()==Qt::LeftButton)finishPoint(false);
    }
    void keyPressEvent(QKeyEvent *e) override{
        if(dragging>=0 && e->key()==Qt::Key_Escape){finishPoint(true);e->accept();return;}
        QWidget::keyPressEvent(e);
    }
    void focusOutEvent(QFocusEvent *e) override{
        finishPoint(true);QWidget::focusOutEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e) override{
        if(cancelled)return;
        auto d=e->pos()-last;
        if(dragging>=0){
            double dx=d.x()/dragScale,dy=-d.y()/dragScale;
            auto v=xyz+3*dragging;
            v[0]=float(qBound(-1.e6,origin[0]+dx*std::cos(yaw)+dy*std::sin(yaw)*std::sin(pitch),1.e6));
            v[1]=float(qBound(-1.e6,origin[1]-dx*std::sin(yaw)+dy*std::cos(yaw)*std::sin(pitch),1.e6));
            v[2]=float(qBound(-1.e6,origin[2]+dy*std::cos(pitch),1.e6));
            if(pointChanged)pointChanged(dragging);
            schedule();update();return;
        }
        last=e->pos();
        if((e->buttons()&Qt::MiddleButton) || (e->modifiers()&Qt::ShiftModifier)){
            double unit=distance/(width()*.8660254),dx=-d.x()*unit,dy=d.y()*unit;
            center[0]+=float(dx*std::cos(yaw)+dy*std::sin(yaw)*std::sin(pitch));
            center[1]+=float(-dx*std::sin(yaw)+dy*std::cos(yaw)*std::sin(pitch));
            center[2]+=float(dy*std::cos(pitch));
        }else if(e->buttons()&Qt::RightButton)zoom(std::exp(.012*d.y()));
        else{yaw+=d.x()*.01;pitch=qBound(-1.56,pitch+d.y()*.01,1.56);}
        schedule();
    }
    void paintEvent(QPaintEvent*) override{
        QPainter p(this);p.fillRect(rect(),background);
        if(!frame.isNull()){
            p.setRenderHint(QPainter::SmoothPixmapTransform);p.drawImage(rect(),frame);
        }else{
            double scale;
            if(flags&1)for(int i=-10;i<=10;++i){
                p.setPen(i?QColor(58,61,64):QColor(100,104,108));
                p.drawLine(project(i*10,-100,0,scale),project(i*10,100,0,scale));
                p.drawLine(project(-100,i*10,0,scale),project(100,i*10,0,scale));
            }
            p.setPen(Qt::NoPen);p.setRenderHint(QPainter::Antialiasing);
            for(int i=0;i<count;++i){
                auto v=samples.constData()+i*8;
                if(!std::all_of(v,v+8,[](float k){return std::isfinite(k);}))continue;
                auto pos=project(v[0],v[1],v[2],scale);
                if(scale>width()*2)continue;
                auto r=qBound(1.,scale*v[3],256.);
                auto channel=[&](int j){return qBound(0.f,v[j],1.f);};
                p.setBrush(QColor::fromRgbF(channel(4),channel(5),channel(6),channel(7)));
                p.drawEllipse(pos,r,r);
            }
        }
        if(flags&8){
            p.setRenderHint(QPainter::Antialiasing);
            for(int pass=0;pass<2;++pass)for(int i=0;i<cpCount;++i){
                if(!spatial(i) || (i==chosen)!=(pass==1))continue;
                auto v=xyz+i*3;double scale;
                auto pos=project(v[0],v[1],v[2],scale);
                if(scale>width()*2)continue;
                QColor tint=pass?QColor(255,199,72):QColor(Qt::cyan);
                p.setPen(QPen(tint,1.5));p.setBrush(QColor(0,0,0,125));
                p.drawEllipse(pos,6,6);
                QString label=QString("CP %1").arg(i);
                auto box=QRectF(pos+QPointF(8,-20),QSizeF(fontMetrics().horizontalAdvance(label)+8,fontMetrics().height()+2));
                p.fillRect(box,QColor(0,0,0,195));p.drawText(box,Qt::AlignCenter,label);
            }
        }
        auto area=rect().adjusted(8,6,-8,-6);
        p.setPen(Qt::black);p.drawText(area.translated(1,1),Qt::AlignLeft|Qt::TextWordWrap,note);
        p.setPen(Qt::white);p.drawText(area,Qt::AlignLeft|Qt::TextWordWrap,note);
    }
};
