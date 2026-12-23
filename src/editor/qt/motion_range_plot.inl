        struct Plot : QWidget {
            qint64 cutIn=0,cutOut=0;
            qint64 edge[4]={},head=0,baseTick=0,opening[4]={},start[4]={};
            bool infinite[2]={},valid=false,opened=false,openEnd[2]={};
            int type[2]={},openType[2]={};
            int active=-1,hover=-1,a=0,b=0;
            double press=0,scale=1,center=0,panCenter=0;
            bool manual=false,panning=false,wasManual=false;
            int chosen=-1;
            double pointer=-1;
            std::function<void(QString)> status;
            double tickAt(double x)const{return center+(x-width()*.5)/scale;}
            void describe(){
                if(!status)return;
                if(!valid || (pointer<0 && active<0)){status({});return;}
                auto t=active>=0?edge[active]:qRound64(tickAt(pointer));
                double w=1;
                if(!infinite[0] && t<edge[1]){
                    w=t<=edge[0]?0:QtMotionFalloff(float(double(t-edge[0])/(edge[1]-edge[0])),type[0]);
                }else if(!infinite[1] && t>edge[2]){
                    w=t>=edge[3]?0:QtMotionFalloff(float(double(edge[3]-t)/(edge[3]-edge[2])),type[1]);
                }
                status(tr("%1 ticks    %2%").arg(t).arg(w*100.,0,'f',1));
            }
            void framePart(int part){
                if(active>=0 || panning || !valid)return;
                manual=part>=0;
                if(!manual)fit();
                else{
                    center=(edge[part]+edge[part+1])*.5;
                    scale=(width()-60.)/qMax(8.,double(edge[part+1]-edge[part]));
                }
                highlight(-1);describe();update();
            }
            void wheelEvent(QWheelEvent *e)override{
                if(!valid || active>=0 || panning)return;
                pointer=e->position().x();
                auto t=tickAt(pointer);
                double amount=e->angleDelta().y()?e->angleDelta().y()/240.:e->pixelDelta().y()/160.;
                double minScale=(width()-60.)/qMax(10000.,double(edge[3]-edge[0]));
                scale=qBound(minScale,scale*std::pow(2.,amount),double(width()));
                center=t-(pointer-width()*.5)/scale;
                manual=true;highlight(hit(e->position()));describe();update();e->accept();
            }
            void mouseDoubleClickEvent(QMouseEvent *e)override{
                if(e->button()==Qt::LeftButton && active<0)framePart(-1);
            }
            std::function<void(int,int,const qint64*,qint64)> change;
            void fit(){
                if(!valid || active>=0)return;
                if(!opened){
                    std::copy(edge,edge+4,opening);
                    std::copy(type,type+2,openType);
                    std::copy(infinite,infinite+2,openEnd);
                    opened=true;
                }
                if(manual)return;
                center=(edge[0]+edge[3])*.5;
                scale=qMax(1.,width()-60.)/qMax(1.,double(edge[3]-edge[0]));
                if(edge[0]==edge[3])scale=(width()-60.)/10000.;
            }
            void resizeEvent(QResizeEvent*)override{fit();}
            double at(qint64 t)const{return width()*.5+(t-center)*scale;}
            int hit(QPointF pt)const{
                if(!valid)return -1;
                int best=-1;double cost=1e6;
                for(int i=0;i<4;++i)if(!infinite[i/2]){
                    double dx=pt.x()-at(edge[i]);
                    if(qAbs(dx)>9)continue;
                    double dy=pt.y()-((i==0 || i==3)?height()-13:13);
                    double d=qAbs(dx)+qAbs(dy)*.09;
                    if((i<2 && dx>0) || (i>=2 && dx<0))d+=.01;
                    if(d<cost){best=i;cost=d;}
                }
                return best;
            }
            void highlight(int i){
                if(hover==i)return;
                hover=i;
                if(i>=0)setCursor(Qt::SizeHorCursor);else unsetCursor();
                update();
            }
            void leaveEvent(QEvent*)override{pointer=-1;if(active<0)highlight(-1);describe();update();}
            void mousePressEvent(QMouseEvent *e)override{
                if(active>=0 || panning || !valid)return;
                pointer=e->position().x();
                if(e->button()==Qt::MiddleButton){
                    panning=true;panCenter=center;press=pointer;wasManual=manual;manual=true;
                    setFocus();setCursor(Qt::ClosedHandCursor);return;
                }
                if(e->button()!=Qt::LeftButton)return;
                active=hit(e->position());if(active<0)return;
                chosen=active;highlight(active);setFocus();
                press=e->position().x();
                std::copy(edge,edge+4,start);
                a=b=active;
                if(e->modifiers()&Qt::ShiftModifier){a=active&~1;b=a+1;}
                else if(e->modifiers()&Qt::ControlModifier){a=infinite[0]?2:0;b=infinite[1]?1:3;}
                update();
            }
            void moveEdge(double x){
                // When both upper or both lower handles coincide, the
                // direction of travel disambiguates them even at fractional pixels.
                int opposite=3-active;
                if(a==b && !infinite[opposite/2] && start[active]==start[opposite]){
                    int chosen=x<press?qMin(active,opposite):qMax(active,opposite);
                    if(chosen!=active){
                        change(a,b,start,0);
                        a=b=active=chosen;
                    }
                }
                qint64 lo=baseTick-INT_MAX+1,hi=baseTick+INT_MAX-1;
                if(a>0 && !infinite[(a-1)/2])lo=start[a-1];
                if(b<3 && !infinite[(b+1)/2])hi=start[b+1];
                change(a,b,start,qBound(lo-start[a],qRound64((x-press)/scale),hi-start[b]));
            }
            void mouseMoveEvent(QMouseEvent *e)override{
                pointer=e->position().x();
                if(panning)center=qBound(-5.e9,panCenter-(pointer-press)/scale,5.e9);
                else if(active<0)highlight(hit(e->position()));
                else if(e->buttons()&Qt::LeftButton)moveEdge(e->position().x());
                describe();update();
            }
            void finishDrag(bool cancel){
                if(panning){
                    if(cancel){center=panCenter;manual=wasManual;}
                    panning=false;hover=-1;unsetCursor();describe();update();return;
                }
                if(active<0)return;
                chosen=active;
                if(cancel)change(a,b,start,0);
                active=-1;fit();highlight(-1);describe();update();
            }
            void mouseReleaseEvent(QMouseEvent *e)override{
                if(panning && e->button()==Qt::MiddleButton){finishDrag(false);return;}
                if(active>=0 && e->button()==Qt::LeftButton){
                    moveEdge(e->position().x());finishDrag(false);highlight(hit(e->position()));
                }
            }
            void keyPressEvent(QKeyEvent *e)override{
                if((panning || active>=0) && e->key()==Qt::Key_Escape){finishDrag(true);e->accept();return;}
                if(valid && !panning && active<0){
                    if(e->key()==Qt::Key_F){framePart(-1);return;}
                    if(chosen>=0 && !infinite[chosen/2] && (e->key()==Qt::Key_Left || e->key()==Qt::Key_Right)){
                        qint64 lo=chosen && !infinite[(chosen-1)/2]?edge[chosen-1]:baseTick-INT_MAX+1;
                        qint64 hi=chosen<3 && !infinite[(chosen+1)/2]?edge[chosen+1]:baseTick+INT_MAX-1;
                        qint64 delta=e->key()==Qt::Key_Left?-1:1;
                        auto next=qBound(lo,edge[chosen]+delta,hi);
                        std::copy(edge,edge+4,start);
                        change(chosen,chosen,start,next-start[chosen]);
                        pointer=at(edge[chosen]);describe();update();return;
                    }
                }
                QWidget::keyPressEvent(e);
            }
            bool event(QEvent *e)override{
                if(e->type()==QEvent::WindowDeactivate || e->type()==QEvent::UngrabMouse)finishDrag(true);
                return QWidget::event(e);
            }
            void paintEvent(QPaintEvent*)override{
                QPainter p(this);p.fillRect(rect(),QColor(32,32,32));
                if(!valid)return;
                int top=13,base=height()-13;
                p.setPen(QColor(60,60,60));
                for(int j=0;j<=4;++j){
                    int y=top+(base-top)*j/4;p.drawLine(0,y,width(),y);
                }
                // Clip each ramp before sampling. Zooming a one-tick ramp
                // beside a long hold can put the other end billions of pixels away.
                auto clipX=[&](double x){return qBound(-2.,x,width()+2.);};
                auto curve=[&](const qint64 *t,const bool *open,const int *shape){
                    QPolygonF path;
                    path<<QPointF(open[0]?0:clipX(at(t[0])),base);
                    for(int side=0;side<2;++side){
                        if(open[side]){path<<QPointF(side?width():0,top);continue;}
                        double from=at(t[side?3:0]),to=at(t[side?2:1]);
                        double l=clipX(from),r=clipX(to);
                        int n=int(qBound(1.,qAbs(r-l),double(width())));
                        for(int j=0;j<=n;++j){
                            double u=(side?n-j:j)/double(n);
                            double x=l+(r-l)*u;
                            double f=from==to?u:qBound(0.,(x-from)/(to-from),1.);
                            double w=f==1?1.:QtMotionFalloff(float(f),shape[side]);
                            path<<QPointF(x,base-w*(base-top));
                        }
                    }
                    path<<QPointF(open[1]?width():clipX(at(t[3])),base);
                    return path;
                };
                p.setRenderHint(QPainter::Antialiasing);
                auto path=curve(edge,infinite,type);
                p.setBrush(QColor(58,109,47,175));p.setPen(Qt::NoPen);p.drawPolygon(path);
                if(opened && (!std::equal(edge,edge+4,opening) || !std::equal(type,type+2,openType) ||
                    !std::equal(infinite,infinite+2,openEnd))){
                    p.setPen(QPen(QColor(210,210,210,110),1,Qt::DashLine));
                    p.drawPolyline(curve(opening,openEnd,openType));
                }
                p.setPen(QPen(QColor(153,210,119),1.5));p.drawPolyline(path);
                for(int side=0;side<2;++side){
                    double x=clipX(at(side?cutOut:cutIn));
                    QRectF shade(side?x:0.,0.,side?width()-x:x,height());
                    if(shade.width()<=0)continue;
                    p.fillRect(shade,QColor(18,15,14,151));
                    p.setPen(QPen(QColor(253,181,97,185),1,Qt::DashLine));
                    p.drawLine(QPointF(x,0),QPointF(x,height()));
                }
                if(pointer>=0 && active<0 && !panning){
                    p.setPen(QPen(QColor(220,220,220,135),1,Qt::DotLine));
                    p.drawLine(QPointF(pointer,0),QPointF(pointer,height()));
                }
                if(at(head)>=0 && at(head)<width()){
                    int x=qRound(at(head));p.setPen(QColor(255,186,66));p.drawLine(x,0,x,height());
                }
                for(int i=0;i<4;++i)if(!infinite[i/2]){
                    double x=at(edge[i]);
                    if(x<-5 || x>width()+5)continue;
                    bool hot=active>=0?(i>=a && i<=b):i==hover || (hasFocus() && i==chosen);
                    p.setPen(QColor(215,215,215,145));p.drawLine(QPointF(x,top),QPointF(x,base));
                    p.setBrush(hot?QColor(255,200,90):QColor(179,225,146));p.setPen(QColor(33,51,27));
                    p.drawEllipse(QPointF(x,i==0 || i==3?base:top),4.5,4.5);
                }
            }
        } preview;
