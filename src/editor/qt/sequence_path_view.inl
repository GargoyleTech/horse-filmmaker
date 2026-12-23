// Compact view of the existing and proposed root paths. Both use the same
// projection and scale so displacement between the paths remains visible.
class SequencePathView:public QWidget {
    QVector<QVector3D> oldPath,newPath;
    int anchor=-1,frame=-1;
    static bool finite(const QVector3D &p){
        return std::isfinite(p.x()) && std::isfinite(p.y()) && std::isfinite(p.z());
    }
public:
    explicit SequencePathView(QWidget *parent=nullptr):QWidget(parent){
        setFixedHeight(120);
        setMinimumWidth(180);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        setAccessibleName(tr("Root path preview"));
        setToolTip(tr("Top-down view of the original and imported paths. The diamond marks the anchor, the circle marks the preview frame and the square marks the end."));
    }
    void setPaths(const QVector<QVector3D> &original,const QVector<QVector3D> &result,int anchorIndex){
        oldPath=original;newPath=result;anchor=anchorIndex;update();
    }
    void setFrame(int index){if(frame!=index){frame=index;update();}}
protected:
    void paintEvent(QPaintEvent *)override{
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(),QColor(42,45,49));
        p.setPen(QColor(76,80,85));p.drawRect(rect().adjusted(0,0,-1,-1));
        QFont font=p.font();font.setPointSizeF(qMax(7.0,font.pointSizeF()-1.0));p.setFont(font);
        const QColor oldColor(159,168,179),newColor(113,196,143);
        p.setPen(QPen(oldColor,2));p.drawLine(9,12,23,12);
        p.setPen(QColor(222,225,228));p.drawText(27,16,tr("Original"));
        p.setPen(QPen(newColor,2));p.drawLine(93,12,107,12);
        p.setPen(QColor(222,225,228));p.drawText(111,16,tr("Imported"));
        QRectF plot=QRectF(rect()).adjusted(11,26,-11,-10);
        if(plot.width()<2 || plot.height()<2)return;

        bool have=false;
        double low[3]={},high[3]={};
        auto bounds=[&](const QVector<QVector3D> &points){
            for(const auto &v:points)if(finite(v)){
                double c[]={v.x(),v.y(),v.z()};
                if(!have){for(int i=0;i<3;++i)low[i]=high[i]=c[i];have=true;}
                else for(int i=0;i<3;++i){low[i]=qMin(low[i],c[i]);high[i]=qMax(high[i],c[i]);}
            }
        };
        bounds(oldPath);bounds(newPath);
        if(!have){
            p.setPen(QColor(164,169,174));
            p.drawText(plot,Qt::AlignCenter,tr("No root path to preview"));
            return;
        }
        int a=0,b=1;
        double ex=high[0]-low[0],ey=high[1]-low[1],ez=high[2]-low[2];
        // Horizontal XY is the usual ground plane. If a path is nearly
        // vertical, show its largest horizontal extent alongside Z.
        if(ez>qMax(ex,ey)*2 && ez>1e-5){a=ex>=ey?0:1;b=2;}
        double w=high[a]-low[a],h=high[b]-low[b];
        double span=qMax(qMax(w,h),1e-4);
        double scale=qMin(plot.width()/qMax(w,span*.05),plot.height()/qMax(h,span*.05));
        auto project=[&](const QVector3D &v){
            double c[]={v.x(),v.y(),v.z()};
            return QPointF(plot.center().x()+(c[a]-(low[a]+high[a])*.5)*scale,
                           plot.center().y()-(c[b]-(low[b]+high[b])*.5)*scale);
        };
        p.setPen(QColor(63,67,72));p.drawLine(plot.center().x(),plot.top(),plot.center().x(),plot.bottom());
        p.drawLine(plot.left(),plot.center().y(),plot.right(),plot.center().y());
        auto drawPath=[&](const QVector<QVector3D> &points,const QColor &color){
            QPainterPath line;bool valid=false;
            for(const auto &v:points){
                if(!finite(v)){valid=false;continue;}
                auto pt=project(v);
                if(valid)line.lineTo(pt);else line.moveTo(pt);
                valid=true;
            }
            p.setPen(QPen(color,1.8));p.setBrush(Qt::NoBrush);p.drawPath(line);
        };
        p.save();p.setClipRect(plot.adjusted(-4,-4,4,4));
        drawPath(oldPath,oldColor);drawPath(newPath,newColor);
        const auto &markers=newPath.isEmpty()?oldPath:newPath;
        const QColor markerColor=newPath.isEmpty()?oldColor:newColor;
        auto mark=[&](int index,int kind){
            if(index<0 || index>=markers.size() || !finite(markers[index]))return;
            auto point=project(markers[index]);
            p.setPen(QPen(QColor(25,28,31),1));p.setBrush(markerColor);
            if(kind==0){QPolygonF diamond;diamond<<point+QPointF(0,-4)<<point+QPointF(4,0)<<point+QPointF(0,4)<<point+QPointF(-4,0);p.drawPolygon(diamond);}
            else if(kind==1)p.drawEllipse(point,3.5,3.5);
            else p.drawRect(QRectF(point.x()-3,point.y()-3,6,6));
        };
        mark(anchor,0);mark(frame,1);mark(markers.size()-1,2);
        p.restore();
        p.setPen(QColor(150,157,164));
        p.drawText(QRectF(plot.left(),plot.bottom()-12,plot.width(),12),Qt::AlignRight|Qt::AlignBottom,
                   b==2?(a==0?tr("X / Z"):tr("Y / Z")):tr("X / Y"));
    }
};
