// Read-only view of a channel's sampled values. Times are local log ticks.
class ChannelGraph : public QWidget {
public:
    explicit ChannelGraph(QWidget *parent=nullptr):QWidget(parent){
        setObjectName(QStringLiteral("QChannelGraphWidget"));
        setMinimumSize(240,120);
        setMouseTracking(true);
        setAccessibleName(tr("Channel graph"));
        setToolTip(tr("Drag inside to inspect values. Drag the axes to pan or zoom. Double-click to frame all."));
    }

    void setSeries(QVector<int> ticks,QVector<float> values,int components,int first,int last){
        m_ticks=std::move(ticks);m_values=std::move(values);m_components=components;
        if(m_components<1 || m_components>16 ||
           qint64(m_ticks.size())*m_components!=m_values.size() ||
           !std::is_sorted(m_ticks.cbegin(),m_ticks.cend())){
            m_ticks.clear();m_values.clear();m_components=0;
        }
        m_first=first;m_last=last;
        if(m_userView && !m_ticks.isEmpty())update();else frameAll();
    }
    void setPlayhead(int tick){m_playhead=tick;update();}
    void frameAll(){
        m_userView=false;
        if(m_ticks.isEmpty()){m_left=0;m_right=10000;m_bottom=-1;m_top=1;update();return;}
        double lo=m_ticks.first(),hi=m_ticks.last();
        if(m_first<=m_last && m_first!=INT_MIN && m_last!=INT_MAX){
            lo=qMin(lo,double(m_first));hi=qMax(hi,double(m_last));
        }
        if(hi<=lo){lo-=5000;hi+=5000;}
        else {double pad=(hi-lo)*.035;lo-=pad;hi+=pad;}
        m_left=lo;m_right=hi;
        bool found=false;double low=0,high=0;
        for(float v:m_values)if(qIsFinite(v)){
            if(!found){low=high=v;found=true;}else{low=qMin(low,double(v));high=qMax(high,double(v));}
        }
        if(!found){low=-1;high=1;}
        double pad=high>low?(high-low)*.10:qMax(.1,qAbs(low)*.10);
        m_bottom=low-pad;m_top=high+pad;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),QColor(25,28,34));
        const QRectF area=canvas();p.fillRect(area,QColor(19,22,28));
        const QColor grid(52,60,70),text(178,188,201);
        auto fm=p.fontMetrics();
        const double xt=gridStep((m_right-m_left)/10000./qMax(2,int(area.width()/92)));
        const double yt=gridStep((m_top-m_bottom)/qMax(2,int(area.height()/37)));
        for(double v=std::ceil(m_left/10000./xt)*xt;v<=m_right/10000. && v+xt>v;v+=xt){
            double x=point(v*10000.,0).x();p.setPen(grid);p.drawLine(QPointF(x,area.top()),QPointF(x,area.bottom()));
            QString label=QString::number(v,'g',5);p.setPen(text);
            p.drawText(QPointF(x-fm.horizontalAdvance(label)/2.,area.bottom()+fm.ascent()+4),label);
        }
        for(double v=std::ceil(m_bottom/yt)*yt;v<=m_top && v+yt>v;v+=yt){
            double y=point(0,v).y();p.setPen(grid);p.drawLine(QPointF(area.left(),y),QPointF(area.right(),y));
            QString label=QString::number(qAbs(v)<yt*1e-7?0:v,'g',4);p.setPen(text);
            p.drawText(QPointF(area.left()-fm.horizontalAdvance(label)-5,y+fm.ascent()/2.),label);
        }
        p.setPen(grid);p.setBrush(Qt::NoBrush);p.drawRect(area);
        p.setPen(text);p.drawText(QRectF(area.left(),height()-fm.height()-1,area.width(),fm.height()),Qt::AlignRight,tr("Time (seconds)"));
        if(m_ticks.isEmpty()){
            p.drawText(area,Qt::AlignCenter,tr("No samples"));return;
        }
        static const QColor colors[]={QColor(255,113,105),QColor(113,218,152),QColor(117,171,255),QColor(240,208,124),QColor(222,148,246),QColor(126,220,220)};
        p.save();p.setClipRect(area.adjusted(-1,-1,1,1));
        for(int c=0;c<m_components;++c){
            QPainterPath path;bool have=false;
            for(qsizetype i=0;i<m_ticks.size();++i){
                float v=m_values[i*m_components+c];
                if(!qIsFinite(v)){have=false;continue;}
                auto pt=point(m_ticks[i],v);
                if(have)path.lineTo(pt);else{path.moveTo(pt);have=true;}
            }
            p.setPen(QPen(colors[c%6],1.5));p.setBrush(Qt::NoBrush);p.drawPath(path);
            if(m_ticks.size()<=area.width())for(qsizetype i=0;i<m_ticks.size();++i){
                auto pos=point(m_ticks[i],m_values[i*m_components+c]);
                if(!area.contains(pos))continue;
                p.drawLine(pos-QPointF(2,0),pos+QPointF(2,0));
                p.drawLine(pos-QPointF(0,2),pos+QPointF(0,2));
            }
        }
        if(m_playhead!=INT_MIN && m_playhead>=m_left && m_playhead<=m_right){
            p.setPen(QPen(QColor(247,218,151,190),1,Qt::DashLine));double x=point(m_playhead,0).x();
            p.drawLine(QPointF(x,area.top()),QPointF(x,area.bottom()));
        }
        p.restore();
    }

    void mousePressEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton){
            auto r=canvas();auto pos=e->position();m_pointer=pos;
            if(pos.x()>=r.left() && pos.y()>r.bottom())m_drag=2;
            else if(pos.x()<r.left() && pos.y()<=r.bottom())m_drag=3;
            else if(r.contains(pos)){m_drag=1;showValue(e);}
            if(m_drag){e->accept();return;}
        }
        QWidget::mousePressEvent(e);
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if(m_drag && (e->buttons()&Qt::LeftButton)){
            if(m_drag==1)showValue(e);
            else{
                auto delta=e->position()-m_pointer;auto r=canvas();bool zoom=false;
                if(m_drag==2){
                    if(qAbs(delta.y())>qAbs(delta.x())){
                        double mid=(m_left+m_right)*.5;
                        double span=qBound(1.,(m_right-m_left)*std::exp(qBound(-2.,delta.y()*2./r.width(),2.)),1.e12);
                        m_left=mid-span*.5;m_right=mid+span*.5;zoom=true;
                    }else{
                        double shift=delta.x()*(m_right-m_left)/r.width();m_left-=shift;m_right-=shift;
                    }
                }else{
                    if(qAbs(delta.x())>qAbs(delta.y())){
                        double mid=(m_bottom+m_top)*.5;
                        double span=qBound(1.e-9,(m_top-m_bottom)*std::exp(qBound(-2.,-delta.x()*2./r.height(),2.)),1.e20);
                        if(mid-span*.5<mid+span*.5){m_bottom=mid-span*.5;m_top=mid+span*.5;}
                        zoom=true;
                    }else{
                        double shift=delta.y()*(m_top-m_bottom)/r.height();m_bottom+=shift;m_top+=shift;
                    }
                }
                m_userView=true;QToolTip::hideText();update();
                // CQChannelGraphWidget 0xe4500 returns the cursor to the last
                // point after a zoom step so the drag is not limited by the
                // screen edge. Only a real mouse is warped; pens and touch
                // report absolute positions and would fight the warp.
                if(zoom && e->source()==Qt::MouseEventNotSynthesized &&
                   e->pointerType()==QPointingDevice::PointerType::Generic){
                    m_pointer=QPointF(m_pointer.toPoint());
                    QCursor::setPos(mapToGlobal(m_pointer.toPoint()));
                    e->accept();return;
                }
            }
            m_pointer=e->position();e->accept();return;
        }
        QWidget::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton){m_drag=0;QToolTip::hideText();}
        QWidget::mouseReleaseEvent(e);
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        if(e->button()==Qt::LeftButton){m_drag=0;QToolTip::hideText();frameAll();e->accept();return;}
        QWidget::mouseDoubleClickEvent(e);
    }
    void wheelEvent(QWheelEvent *e) override {
        if(!canvas().contains(e->position()) || !e->angleDelta().y()){QWidget::wheelEvent(e);return;}
        double factor=std::pow(0.8,e->angleDelta().y()/120.);
        double fraction=qBound(0.,(e->position().x()-canvas().left())/canvas().width(),1.);
        double anchor=m_left+fraction*(m_right-m_left);
        double span=qBound(1.,(m_right-m_left)*factor,1.e12);
        m_left=anchor-fraction*span;m_right=m_left+span;m_userView=true;update();e->accept();
    }

private:
    QVector<int> m_ticks;QVector<float> m_values;
    int m_components=0,m_first=0,m_last=0,m_playhead=INT_MIN;
    double m_left=0,m_right=10000,m_bottom=-1,m_top=1;
    bool m_userView=false;int m_drag=0;QPointF m_pointer;
    QRectF canvas()const{return QRectF(58,8,qMax(1,width()-70),qMax(1,height()-38));}
    QPointF point(double t,double value)const{
        auto r=canvas();return QPointF(r.left()+(t-m_left)*r.width()/(m_right-m_left),r.bottom()-(value-m_bottom)*r.height()/(m_top-m_bottom));
    }
    static double gridStep(double target){
        if(!std::isfinite(target) || target<=0)return 1;
        double unit=std::pow(10.,std::floor(std::log10(target))),n=target/unit;
        return unit*(n<=1?1:n<=2?2:n<=5?5:10);
    }
    void showValue(QMouseEvent *e){
        auto r=canvas();double fraction=qBound(0.,(e->position().x()-r.left())/r.width(),1.);
        double tick=m_left+fraction*(m_right-m_left);
        QStringList lines{tr("%1 s").arg(tick/10000.,0,'f',4)};
        if(!m_ticks.isEmpty() && tick>=m_ticks.first() && tick<=m_ticks.last()){
            auto it=std::lower_bound(m_ticks.cbegin(),m_ticks.cend(),tick);
            qsizetype right=it-m_ticks.cbegin(),left=right;
            if(right>=m_ticks.size())right=left=m_ticks.size()-1;
            else if(right && m_ticks[right]!=tick)left=right-1;
            double u=left==right?0:(tick-m_ticks[left])/(double(m_ticks[right])-m_ticks[left]);
            for(int c=0;c<m_components;++c){
                float a=m_values[left*m_components+c],b=m_values[right*m_components+c];
                if(qIsFinite(a) && qIsFinite(b))lines<<tr("%1 ≈ %2").arg(c+1).arg(a+(b-a)*u,0,'g',6);
            }
        }
        QToolTip::showText(e->globalPosition().toPoint(),lines.join('\n'),this,rect());
    }
};
