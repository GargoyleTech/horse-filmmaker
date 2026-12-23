class LayerKeyPlot:public QWidget {
public:
    const QVector<PoseKey> *keys=nullptr,*reference=nullptr;
    int component=0,selected=-1;
    std::function<void(int)> pick;
    std::function<void(int,int,float)> moveKey;
    std::function<void(int,float)> insertKey;
    // Samples are in local ticks and in the same order as requested.
    std::function<bool(const QVector<PoseKey>&,const QVector<int>&,QVector<PoseKey>&)> sample;

    void invalidateSamples(){activeCache.valid=false;referenceCache.valid=false;}

    explicit LayerKeyPlot(QWidget *parent=nullptr):QWidget(parent){
        setMinimumSize(300,180);
        setMouseTracking(true);
        setAccessibleName(tr("Animation layer keys"));
    }

    void frameKey(){
        if(!keys || selected<0 || selected>=keys->size())return;
        double t=keys->at(selected).tick;
        double radius=qMax(t-keys->at(qMax(0,selected-8)).tick,
                           keys->at(qMin(int(keys->size())-1,selected+8)).tick-t);
        if(radius<=0)radius=500;
        setTimeView(t-radius*1.08,2.16*radius);
    }

    void frameAll(){
        panning=false;unsetCursor();dragIndex=-1;dragging=false;
        double minTick=0,maxTick=0,minValue=0,maxValue=0;
        bool found=false;
        auto include=[&](const PoseKey &key){
            const double value=key.v[axis()];
            if(!qIsFinite(value))return;
            if(!found){
                minTick=maxTick=key.tick;
                minValue=maxValue=value;
                found=true;
            }else{
                minTick=qMin(minTick,double(key.tick));maxTick=qMax(maxTick,double(key.tick));
                minValue=qMin(minValue,value);maxValue=qMax(maxValue,value);
            }
        };
        for(const auto *track:{keys,reference})if(track){
            for(const auto &key:*track)include(key);
            if(track->isEmpty())continue;
            const auto *curve=sampleTrack(*track,track==keys,
                                          track->first().tick,track->last().tick);
            if(curve)for(const auto &key:*curve)include(key);
        }
        if(found){
            const double tickPad=qMax(1.,(maxTick-minTick)*.06);
            const double valuePad=maxValue==minValue?qMax(.1,qAbs(minValue)*.12):(maxValue-minValue)*.12;
            leftTick=minTick-tickPad;rightTick=maxTick+tickPad;
            bottomValue=minValue-valuePad;topValue=maxValue+valuePad;
        }else{
            leftTick=0;rightTick=10000;
            bottomValue=-1;topValue=1;
        }
        update();
    }

protected:
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),QColor(25,28,34));
        const QRectF area=canvas();
        p.fillRect(area,QColor(19,22,28));
        const QColor border(52,60,70),labels(168,177,190);
        const auto metrics=p.fontMetrics();
        const double tickStep=qMax(1.,gridStep((rightTick-leftTick)/qMax(2,int(area.width()/115))));
        const double valueStep=gridStep((topValue-bottomValue)/qMax(2,int(area.height()/43)));
        for(double tick=std::ceil(leftTick/tickStep)*tickStep;tick<=rightTick;tick+=tickStep){
            const double x=point(tick,0).x();
            p.setPen(border);
            p.drawLine(QPointF(x,area.top()),QPointF(x,area.bottom()));
            const auto text=QString::number(qRound64(tick));
            p.setPen(labels);
            p.drawText(QPointF(x-metrics.horizontalAdvance(text)/2.,area.bottom()+metrics.ascent()+5),text);
        }
        for(double value=std::ceil(bottomValue/valueStep)*valueStep;value<=topValue;value+=valueStep){
            const double y=point(0,value).y();
            p.setPen(qAbs(value)<valueStep*1.e-6?QColor(76,88,102):border);
            p.drawLine(QPointF(area.left(),y),QPointF(area.right(),y));
            p.setPen(labels);
            const QString text=QString::number(qAbs(value)<valueStep*1.e-6?0.:value,'g',4);
            p.drawText(QPointF(area.left()-metrics.horizontalAdvance(text)-7,y+metrics.ascent()/2.),text);
        }
        p.setPen(border);p.setBrush(Qt::NoBrush);p.drawRect(area);
        p.setPen(labels);
        p.drawText(QRectF(area.left(),area.bottom()+metrics.height()+5,area.width(),metrics.height()),
                   Qt::AlignRight|Qt::AlignVCenter,tr("Time (ticks)"));
        p.drawText(QPointF(area.left(),area.top()-5),tr("Value"));

        p.save();
        p.setClipRect(area.adjusted(-1,-1,1,1));
        if(reference && !reference->isEmpty())drawTrack(p,*reference,false);
        if(keys && !keys->isEmpty())drawTrack(p,*keys,true);
        else{
            p.setPen(labels);
            p.drawText(area,Qt::AlignCenter,insertKey?tr("Double-click to add a key"):tr("No keys"));
        }
        p.restore();
        if(hovering && !dragging && area.contains(hoverPosition))drawReadout(p,area);
    }

    void wheelEvent(QWheelEvent *e)override{
        auto area=canvas();
        if(panning || dragIndex>=0 || !area.contains(e->position())){e->ignore();return;}
        const double steps=e->angleDelta().y()?e->angleDelta().y()/120.:e->pixelDelta().y()/60.;
        if(!steps){e->ignore();return;}
        double span=rightTick-leftTick;
        double anchor=(e->position().x()-area.left())/area.width();
        double next=qBound(2.,span*std::pow(.75,steps),5.e9);
        setTimeView(leftTick+(span-next)*anchor,next);
        e->accept();
    }

    void mousePressEvent(QMouseEvent *e)override{
        if(panning){e->accept();return;}
        if(e->button()==Qt::MiddleButton && dragIndex<0 && canvas().contains(e->position())){
            panning=true;panStart=e->position().x();panLeft=leftTick;setCursor(Qt::ClosedHandCursor);
            e->accept();return;
        }
        if(e->button()!=Qt::LeftButton || !canvas().contains(e->position())){
            QWidget::mousePressEvent(e);
            return;
        }
        const int index=hit(e->position());
        dragging=false;
        selected=index;
        if(pick)pick(selected);
        dragIndex=keys && index>=0 && index<keys->size()?index:-1;
        if(dragIndex>=0){
            dragStart=e->position();
            const auto &key=keys->at(dragIndex);
            startTick=previewTick=key.tick;
            startValue=previewValue=key.v[axis()];
        }
        update();
        e->accept();
    }

    void mouseMoveEvent(QMouseEvent *e)override{
        if(panning && (e->buttons()&Qt::MiddleButton)){
            double span=rightTick-leftTick;
            setTimeView(panLeft-(e->position().x()-panStart)*span/canvas().width(),span);
            e->accept();return;
        }
        panning=false;
        hoverPosition=e->position();
        hovering=canvas().contains(hoverPosition);
        if(dragIndex>=0 && (e->buttons()&Qt::LeftButton) && moveKey){
            const QPointF delta=e->position()-dragStart;
            if(dragging || delta.manhattanLength()>=QApplication::startDragDistance()){
                dragging=true;
                const QRectF area=canvas();
                previewTick=toTick(startTick+delta.x()*(rightTick-leftTick)/area.width());
                previewValue=toValue(startValue-delta.y()*(topValue-bottomValue)/area.height());
                setCursor(Qt::ClosedHandCursor);
                update();
                e->accept();
                return;
            }
        }
        setCursor(moveKey && hit(e->position())>=0?Qt::OpenHandCursor:Qt::ArrowCursor);
        update();
        QWidget::mouseMoveEvent(e);
    }

    void leaveEvent(QEvent *e)override{
        hovering=false;
        update();
        QWidget::leaveEvent(e);
    }

    void mouseReleaseEvent(QMouseEvent *e)override{
        if(panning && e->button()==Qt::MiddleButton){
            panning=false;unsetCursor();update();e->accept();return;
        }
        if(e->button()!=Qt::LeftButton){
            QWidget::mouseReleaseEvent(e);
            return;
        }
        const int index=dragIndex;
        const bool commit=dragging && moveKey && keys && index>=0 && index<keys->size() &&
            keys->at(index).tick==startTick && keys->at(index).v[axis()]==startValue &&
            (previewTick!=startTick || previewValue!=startValue);
        dragging=false;dragIndex=-1;
        setCursor(moveKey && hit(e->position())>=0?Qt::OpenHandCursor:Qt::ArrowCursor);
        update();
        e->accept();
        if(commit)moveKey(index,previewTick,previewValue);
    }

    void mouseDoubleClickEvent(QMouseEvent *e)override{
        const QRectF area=canvas();
        if(e->button()!=Qt::LeftButton || !insertKey || !area.contains(e->position()) || hit(e->position())>=0){
            QWidget::mouseDoubleClickEvent(e);
            return;
        }
        dragIndex=-1;dragging=false;
        const QPointF pos=e->position();
        e->accept();
        insertKey(toTick(leftTick+(pos.x()-area.left())*(rightTick-leftTick)/area.width()),
                  toValue(bottomValue+(area.bottom()-pos.y())*(topValue-bottomValue)/area.height()));
    }

private:
    bool panning=false;
    double panStart=0,panLeft=0;
    void setTimeView(double left,double span){
        leftTick=qBound(double(INT_MIN)-span*.5,left,double(INT_MAX)-span*.5);
        rightTick=leftTick+span;hovering=false;update();
    }
    double leftTick=0,rightTick=10000,bottomValue=-1,topValue=1;
    int dragIndex=-1,startTick=0,previewTick=0;
    float startValue=0,previewValue=0;
    bool dragging=false;
    QPointF dragStart,hoverPosition;
    bool hovering=false;
    struct SampleCache {
        QVector<PoseKey> keys,values;
        int steps=0;
        double low=0,high=0;
        bool valid=false,ok=false;
    };
    SampleCache activeCache,referenceCache;

    static bool sameKeys(const QVector<PoseKey> &a,const QVector<PoseKey> &b){
        if(a.size()!=b.size())return false;
        if(a.constData()==b.constData())return true;
        for(int i=0;i<a.size();++i){
            if(a[i].tick!=b[i].tick || a[i].curve!=b[i].curve)return false;
            for(int j=0;j<4;++j)if(a[i].v[j]!=b[i].v[j])return false;
        }
        return true;
    }

    const QVector<PoseKey> *sampleTrack(const QVector<PoseKey> &track,bool active,double low,double high){
        if(!sample || track.isEmpty())return nullptr;
        low=qMax(low,double(track.first().tick));
        high=qMin(high,double(track.last().tick));
        if(high<low)return nullptr;
        QVector<int> ticks;
        // Sampling at pixel intervals keeps the drawing cost bounded as the range grows.
        int steps=qBound(1,int(canvas().width()),2048);
        auto &cache=active?activeCache:referenceCache;
        if(cache.valid && cache.steps==steps && cache.low==low && cache.high==high && sameKeys(cache.keys,track))
            return cache.ok?&cache.values:nullptr;
        ticks.reserve(steps+3*track.size()+2);
        for(int i=0;i<=steps;++i)ticks.append(toTick(low+(high-low)*i/steps));
        for(const auto &key:track){
            if(key.tick>=low && key.tick<=high)ticks.append(key.tick);
            if(key.tick>INT_MIN && key.tick-1>=low && key.tick-1<=high)ticks.append(key.tick-1);
            if(key.tick<INT_MAX && key.tick+1>=low && key.tick+1<=high)ticks.append(key.tick+1);
        }
        std::sort(ticks.begin(),ticks.end());
        ticks.erase(std::unique(ticks.begin(),ticks.end()),ticks.end());
        {
            cache.steps=steps;cache.low=low;cache.high=high;
            cache.keys=track;cache.values.clear();cache.valid=true;
            cache.ok=sample(track,ticks,cache.values) && cache.values.size()==ticks.size();
            if(cache.ok)for(int i=0;i<ticks.size();++i){
                cache.values[i].tick=ticks[i];
                for(float value:cache.values[i].v)if(!qIsFinite(value)){cache.ok=false;break;}
            }
        }
        return cache.ok?&cache.values:nullptr;
    }

    // Read both displayed curves at the same time. Their sample grids differ
    // when the layers have different spans or adjacent discontinuities.
    bool plottedValue(const SampleCache &cache,const QVector<PoseKey> *track,int tick,double &result)const{
        if(!track || track->isEmpty() || !cache.valid || !cache.ok || cache.values.isEmpty() ||
           !sameKeys(cache.keys,*track) || tick<cache.values.first().tick || tick>cache.values.last().tick)return false;
        auto it=std::lower_bound(cache.values.cbegin(),cache.values.cend(),tick,
            [](const PoseKey &key,int time){return key.tick<time;});
        result=it->v[axis()];
        if(it->tick!=tick){
            const auto &a=*(it-1);
            double u=(double(tick)-a.tick)/(double(it->tick)-a.tick);
            result=a.v[axis()]*(1-u)+result*u;
        }
        return true;
    }
    void drawReadout(QPainter &p,const QRectF &area){
        const int tick=toTick(leftTick+(hoverPosition.x()-area.left())*(rightTick-leftTick)/area.width());
        double a=0,b=0;
        bool draft=plottedValue(activeCache,keys,tick,a);
        bool compare=plottedValue(referenceCache,reference,tick,b);
        QStringList lines;
        lines<<tr("Cursor %1 ticks").arg(tick);
        auto value=[](double v){return QString::number(v,'g',6);};
        lines<<(draft?tr("Draft \u2248 %1").arg(value(a)):tr("Draft unavailable"));
        if(reference){
            lines<<(compare?tr("Compare \u2248 %1").arg(value(b)):tr("Compare unavailable"));
            if(draft && compare)lines<<tr("Difference \u2248 %1").arg(value(a-b));
        }
        p.save();
        p.setClipRect(area);
        p.setPen(QPen(QColor(173,185,200,150),1,Qt::DashLine));
        p.drawLine(QPointF(hoverPosition.x(),area.top()),QPointF(hoverPosition.x(),area.bottom()));
        const QFontMetrics fm=p.fontMetrics();
        int width=0;
        for(const auto &line:lines)width=qMax(width,fm.horizontalAdvance(line));
        const qreal w=qMin(area.width(),qreal(width+14));
        const qreal h=qMin(area.height(),qreal(lines.size()*fm.height()+10));
        const qreal x=hoverPosition.x()+w+10<=area.right()?hoverPosition.x()+7:hoverPosition.x()-w-7;
        const QRectF box(qBound(area.left(),x,area.right()-w),area.top()+3,w,h);
        p.setPen(QColor(74,84,98));p.setBrush(QColor(28,33,41,235));p.drawRoundedRect(box,3,3);
        p.setPen(QColor(220,227,234));
        for(int i=0;i<lines.size();++i)
            p.drawText(QRectF(box.left()+7,box.top()+5+i*fm.height(),box.width()-14,fm.height()),
                       Qt::AlignLeft|Qt::AlignVCenter,lines[i]);
        p.restore();
    }

    int axis()const{return qBound(0,component,3);}
    QRectF canvas()const{return QRectF(rect()).adjusted(62,24,-24,-40);}
    QPointF point(double tick,double value)const{
        const auto r=canvas();
        return QPointF(r.left()+(tick-leftTick)*r.width()/(rightTick-leftTick),
                       r.bottom()-(value-bottomValue)*r.height()/(topValue-bottomValue));
    }
    static double gridStep(double target){
        const double unit=std::pow(10.,std::floor(std::log10(target)));
        const double interval=target/unit;
        return unit*(interval<=1?1:interval<=2?2:interval<=5?5:10);
    }
    static int toTick(double tick){
        return int(qRound64(qBound(double(INT_MIN),tick,double(INT_MAX))));
    }
    static float toValue(double value){
        const double limit=std::numeric_limits<float>::max();
        return float(qBound(-limit,value,limit));
    }
    int hit(const QPointF &pos)const{
        if(!keys || !canvas().contains(pos))return -1;
        int nearest=-1;
        double best=64;
        for(int i=0;i<keys->size();++i){
            const auto &key=keys->at(i);
            const QPointF delta=point(key.tick,key.v[axis()])-pos;
            const double distance=delta.x()*delta.x()+delta.y()*delta.y();
            if(distance<=best){best=distance;nearest=i;}
        }
        return nearest;
    }
    void drawTrack(QPainter &p,const QVector<PoseKey> &track,bool active){
        const QColor line=active?QColor(105,195,229):QColor(99,111,132);
        QPainterPath path;
        auto append=[&](double tick,double value){
            if(!qIsFinite(value))return;
            const auto pos=point(tick,value);
            if(path.elementCount())path.lineTo(pos);else path.moveTo(pos);
        };
        // During a drag the original keys have not been committed yet. Draw the
        // preview using those keys, then restore native sampling after release.
        const auto *curve=active && dragging?nullptr:sampleTrack(track,active,leftTick,rightTick);
        if(curve){
            for(const auto &key:*curve)append(key.tick,key.v[axis()]);
        }else{
            bool pending=active && dragging && dragIndex>=0 && dragIndex<track.size();
            for(int i=0;i<track.size();++i){
                if(active && dragging && i==dragIndex)continue;
                const auto &key=track[i];
                if(pending && key.tick>=previewTick){append(previewTick,previewValue);pending=false;}
                append(key.tick,key.v[axis()]);
            }
            if(pending)append(previewTick,previewValue);
        }
        QPen pen(line,active?1.7:1.2);
        if(!active)pen.setStyle(Qt::DashLine);
        p.setPen(pen);p.setBrush(Qt::NoBrush);p.drawPath(path);
        for(int i=0;i<track.size();++i){
            const auto &key=track[i];
            const bool moving=active && dragging && i==dragIndex;
            const double value=moving?previewValue:key.v[axis()];
            if(!qIsFinite(value))continue;
            const auto pos=point(moving?previewTick:key.tick,value);
            if(!canvas().contains(pos))continue;
            const bool focus=active && i==selected;
            const double radius=focus?6.:active?4.:2.5;
            QPolygonF diamond{pos+QPointF(0,-radius),pos+QPointF(radius,0),
                              pos+QPointF(0,radius),pos+QPointF(-radius,0)};
            p.setPen(QPen(focus?QColor(255,223,165):line,1.1));
            p.setBrush(focus?QColor(226,164,71):active?QColor(55,128,154):QColor(63,71,87));
            p.drawPolygon(diamond);
        }
    }
};
