    // CQGraphEditorView's grid uses decimal steps in movie time and value.
    // Keep the graph in the same frame coordinates as the time ruler.
    void drawGraphGrid(QPainter &p)const{
        const int top=graphTop(), bottom=graphBottom();
        const int area=bottom-top, plotWidth=width()-gutter;
        const double valueSpan=double(high)-double(low);
        if(area<=0 || plotWidth<=0 || graphScaleHeight()<=0 || timeWidth()<=0 ||
           !std::isfinite(valueSpan) || valueSpan<=0 || !std::isfinite(span) || span<=0 ||
           !std::isfinite(left))return;
        const double fps=std::isfinite(s.fps) && s.fps>0?s.fps:24.;
        const int display=rulerMode(false);
        const bool frames=display==TimeDisplay::Frames || display==TimeDisplay::Timecode;
        const double frameUnit=frames?1.:fps;
        double timePower=std::ceil(std::log10(3.*span/(frameUnit*timeWidth())));
        if(frames)timePower=qMax(-1.,timePower);
        // This is one major ruler step, or ten of its minor steps.
        timePower=qBound(-30.,timePower+1.,30.);
        const double timeStep=std::pow(10.,timePower);
        const double tStart=std::floor((double(left)/frameUnit)/timeStep);
        const double tEnd=std::ceil((double(left)+span)/frameUnit/timeStep);
        p.save();
        p.setClipRect(gutter,top,plotWidth,area);
        p.setPen(QColor(64,64,64));
        const int timeCount=int(qBound(0.,tEnd-tStart,4096.));
        for(int i=0;i<=timeCount;++i){
            const double units=(tStart+i)*timeStep;
            const double frame=units*frameUnit;
            if(!std::isfinite(frame))continue;
            const int px=x(frame);
            if(px<gutter || px>=width())continue;
            p.drawLine(px,top,px,bottom-1);
            if(qAbs(units)<timeStep*.000001 && px+1<width())p.drawLine(px+1,top,px+1,bottom-1);
        }
        const double pixelsPerValue=double(graphScaleHeight())/valueSpan;
        const double logValue=std::log10(3./pixelsPerValue);
        const double power=qBound(-30.,std::ceil(logValue),30.);
        const double minor=std::pow(10.,power),major=minor*10.;
        const double first=std::floor(double(low)/major)*10.;
        const double last=std::ceil(double(high)/major)*10.;
        const int count=int(qBound(0.,last-first,4096.));
        QColor minorColor(64,64,64);
        minorColor.setAlpha(qRound(qBound(0.,power-logValue,1.)*255.));
        for(int i=0;i<=count;++i){
            const double value=(first+i)*minor;
            if(!std::isfinite(value) || value<double(low) || value>double(high))continue;
            const int py=y(float(value));
            if(py<top || py>=bottom)continue;
            const bool majorLine=i%10==0;
            p.setPen(majorLine?QColor(64,64,64):minorColor);
            p.drawLine(gutter,py,width()-1,py);
            if(majorLine && qAbs(value)<minor*.000001 && py+1<bottom)
                p.drawLine(gutter,py+1,width()-1,py+1);
        }
        p.restore();
        // Value labels use the gutter and remain legible at any zoom level.
        p.save();
        p.setClipRect(0,top,gutter,area);
        p.setPen(QColor(177,177,178));
        const int step=count<=40?5:10;
        const int decimals=qBound(0,int(-power-(step==10?1:0)),9);
        int previousY=INT_MIN/2;
        const int textHeight=p.fontMetrics().height();
        for(int i=count-(count%step);i>=0;i-=step){
            double value=(first+i)*minor;
            if(!std::isfinite(value) || value<double(low) || value>double(high))continue;
            const int py=y(float(value));
            if(py<top || py>=bottom || py-previousY<textHeight+2)continue;
            if(qAbs(value)<minor*.000001)value=0;
            const QString label=QString::number(value,'f',decimals);
            p.drawText(QRect(0,py-textHeight/2,gutter-8,textHeight),
                       Qt::AlignRight|Qt::AlignVCenter,label);
            previousY=py;
        }
        p.restore();
    }

    // CQGraphEditorView::GetCrosshairKey and graph_editor_view_r16.cpp.
    // Move follows the earliest selected key. Scale follows the mouse.
    void drawGraphCrosshair(QPainter &p)const{
        if(!curve || !graphToolActive() || (nav.op!=GraphMove && nav.op!=GraphScale))return;
        QPoint point=nav.pointer;
        double frame=at(point.x());
        if(nav.op==GraphMove){
            const auto key=graphReadout();
            if(!key.count)return;
            frame=key.frame;point=key.point;
        }
        // Retail labels PixelToValue(y): the displayed graph coordinate,
        // including normalization, rather than the selected curve's value.
        const double value=fromY(point.y());
        p.save();
        p.setPen(Qt::black);p.setBrush(Qt::NoBrush);
        p.drawLine(point.x(),graphTop(),point.x(),graphBottom()-1);
        p.drawLine(gutter,point.y(),width()-1,point.y());
        p.drawEllipse(QRect(point-QPoint(5,5),QSize(11,11)));
        const auto time=rulerText(qRound(frame),false);
        int h=p.fontMetrics().ascent()+2;
        int tx=qBound(gutter+2,point.x()+2,qMax(gutter+2,width()-p.fontMetrics().horizontalAdvance(time)-2));
        // SoftGraphViewXform::DrawText defaults to m_c3 white. Only the
        // lines and the circle are black.
        p.setPen(Qt::white);
        p.drawText(tx,graphTop()+h,time);
        p.drawText(gutter+2,qBound(graphTop()+h,point.y()+h,qMax(graphTop()+h,graphBottom()-3)),
                   QString::number(value,'f',2));
        p.restore();
    }
