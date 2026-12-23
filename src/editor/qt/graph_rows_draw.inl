    // A plain DmeQuaternionLog still interpolates complete rotations. Its
    // three Euler projections are only handles, not linear playback curves.
    // Curved transforms already have a published native sampling callback.
    const Samples *rowRotations(const Curve *c,TransformGraph &sampler)const{
        if(rowKind(c)!=2 || nativeInterpolation(c))return nullptr;
        auto m=motions.find(rowLayer(c->id));
        if(m==motions.end())return nullptr;
        sampler.motion=&m.value();sampler.axis=c->componentIndex-3;
        if(auto poses=previewPoses(c->id))return poses;
        return &m->keys;
    }
    static float rowValue(const Curve *c,const Keys &shown,const TransformGraph &sampler,const Samples *poses,int t){
        float reference=c->sample(t,shown);
        if(!poses || poses->isEmpty() || t<=poses->first().tick || t>=poses->last().tick || shown.contains(t))return reference;
        float v=sampler.component(sampler.sample(*poses,t));
        return v+float(360*std::round((double(reference)-v)/360.));
    }
    float evaluatedGraphValue(const Curve *c,int tick)const{
        TransformGraph sampler;
        auto poses=rowRotations(c,sampler);
        return rowValue(c,c->keys,sampler,poses,tick);
    }
#include "graph_display.inl"
    QColor rowColor(int n)const{
        auto c=rowCurve(rows.at(n));
        if(c && rowKind(c)){
            // DrawLogKeysVector 0xdcb30 colorSet m_c14/m_c15/m_c16. Pitch
            // rotates about Y, yaw about Z, roll about X, as in the Euler
            // vector retail draws for a rotation.
            static const int axis[]={0,1,2,1,2,0};
            static const QColor rgb[]={QColor(255,90,90),QColor(92,192,99),QColor(0,0,255)};
            return rgb[axis[qBound(0,c->componentIndex,5)]];
        }
        // Every float curve uses the single curve colour m_c4.
        return QColor(32,192,192);
    }
    // DrawLogKeys 0xdc820/0xdcb30 desaturate sub-layer traces: Lerp(0.7,
    // colour,160) per channel.
    static QColor graphSubLayerColor(const QColor &c){
        auto mix=[](int v){return qRound(v+.7*(160-v));};
        return QColor(mix(c.red()),mix(c.green()),mix(c.blue()));
    }
    void plainRowPath(QPolygonF &path,const Curve *c,const Keys &shown)const{
        int lo=c->time(left),hi=c->time(left+span);
        if(hi<lo)qSwap(lo,hi);
        if(c->b.below){
            if(shown.isEmpty())return;
            lo=qMax(lo,shown.constBegin().key());
            hi=qMin(hi,(shown.constEnd()-1).key());
            if(hi<lo)return;
        }
        TransformGraph sampler;
        auto poses=rowRotations(c,sampler);
        // Merge exact handle ticks with the visible sampling grid. A
        // narrow sub-frame bend should survive even at low zoom.
        auto it=shown.lowerBound(lo);
        int count=poses && poses->size()>1?timeWidth():1;
        int lastTick=lo;
        for(int i=0;i<=count;++i){
            int t=int(std::round(lo+(double(hi)-lo)*i/count));
            if(i && t==lastTick)continue;
            lastTick=t;
            while(it!=shown.constEnd() && it.key()<=t){
                path<<QPointF(x(c->frame(it.key())),graphY(c,it.value()));++it;
            }
            if(!shown.contains(t)){
                float v=rowValue(c,shown,sampler,poses,t);
                if(qIsFinite(v))path<<QPointF(x(c->frame(t)),graphY(c,v));
            }
        }
    }
    QPolygonF graphRowPath(const Curve *c,const Keys &shown)const{
        QPolygonF path;
        if(nativeInterpolation(c))nativePath(path,c,shown);
        else plainRowPath(path,c,shown);
        return path;
    }
    QString graphCurveAt(QPointF position)const{
        // Use the same interpolated trace as painting. A click between
        // keys can isolate the component even on a curved segment.
        QString hit;
        double closestSquared=9.0;
        for(const auto &id:rows){
            const auto c=rowCurve(id);
            if(!c)continue;
            const auto path=graphRowPath(c,c->keys);
            if(path.isEmpty())continue;
            QPointF previous=path.first();
            for(const QPointF &point:path){
                const QPointF direction=point-previous;
                const QPointF relative=position-previous;
                const double lengthSquared=QPointF::dotProduct(direction,direction);
                const double fraction=lengthSquared>0.0
                    ? qBound(0.0,QPointF::dotProduct(relative,direction)/lengthSquared,1.0)
                    : 0.0;
                const QPointF distance=relative-fraction*direction;
                const double squared=QPointF::dotProduct(distance,distance);
                if(squared<closestSquared){
                    hit=id;
                    closestSquared=squared;
                }
                previous=point;
            }
        }
        return hit;
    }
    void drawRows(QPainter &p){
        auto space=statusSpace(p);
        QVector<QPoint> selected;QVector<QColor> selectedColors;
        for(int n=rows.size()-1;n>=0;--n){
            auto id=rows.at(n);auto c=rowCurve(id);if(!c)continue;
            auto preview=rowPreview.constFind(id);bool live=preview!=rowPreview.constEnd();
            const auto &shown=live?preview->values:c->keys;
            auto chosen=live?preview->selection:chosenRows.value(id);
            auto mask=live?preview->generated:rowMask(id);
            QColor tint=rowColor(n);
            if(c->b.below)drawUnderlying(p,c,shown,graphSubLayerColor(tint));
            const auto path=graphRowPath(c,shown);
            // One pen for every row, matching the single-curve trace.
            p.setRenderHint(QPainter::Antialiasing);p.setPen(QPen(tint,1.5));p.drawPolyline(path);
            p.setRenderHint(QPainter::Antialiasing,false);
            if(mode==2)paintSelectedSegments(p,c,shown,chosen,mask,path,1.5);
            for(auto i=shown.constBegin();i!=shown.constEnd();++i){
                int a=x(c->frame(i.key()));if(a<gutter || a>width())continue;
                int b=graphY(c,i.value());
                if(!mask.contains(i.key()) || chosen.contains(i.key()))space.mark(a,b);
                if(chosen.contains(i.key())){selected<<QPoint(a,b);selectedColors<<keyGlyphColor(id,i.key(),true);continue;}
                if(mask.contains(i.key())){p.fillRect(a-1,b-1,3,3,tint.darker(135));continue;}
                p.fillRect(a-2,b-2,5,5,keyGlyphColor(id,i.key(),false));
            }
        }
        paintTangents(p);
        for(int i=0;i<selected.size();++i){
            const QPoint pt=selected.at(i);
            p.fillRect(pt.x()-2,pt.y()-2,5,5,selectedColors.at(i));
        }
        int y0=graphTop()+3,w=graphOutliner?0:qMin(235,(width()-gutter)/3),h=qMax(16,p.fontMetrics().height()+2);
        for(int n=0;n<rows.size() && w>36 && y0+h<graphBottom();++n){
            auto c=rowCurve(rows.at(n));if(!c)continue;
            QRect r(width()-w-5,y0,w,h);
            p.fillRect(r,QColor(28,28,29,190));p.setPen(rowColor(n));
            p.fillRect(r.left()+5,y0+h/2-1,12,2,rowColor(n));
            p.drawText(r.adjusted(21,0,-4,0),Qt::AlignRight|Qt::AlignVCenter,
                p.fontMetrics().elidedText(c->name,Qt::ElideMiddle,w-25));
            y0+=h+1;
        }
        if(box)drawGraphBox(p);
        QString msg=rows.size()==1?tr("1 curve   %1 selected").arg(selectedCount()):
            tr("%1 curves   %2 selected").arg(rows.size()).arg(selectedCount());
        drawGraphStatus(p,msg,space,w);
    }
    Curve *rowAt(QPoint pos,int &tick)const{
        Curve *result=nullptr;int best=10;bool preferred=false;
        for(const auto &id:rows)if(auto c=rowCurve(id)){
            auto mask=rowMask(id),chosen=chosenRows.value(id);
            for(auto it=c->keys.constBegin();it!=c->keys.constEnd();++it){
                double f=c->frame(it.key());if(!inShot(f))continue;
                int d=(QPoint(x(f),graphY(c,it.value()))-pos).manhattanLength();
                bool selected=chosen.contains(it.key());
                if(!selected && mask.contains(it.key()))d+=4;
                if(d<best || (result && d==best && selected && !preferred)){
                    best=d;result=c;tick=it.key();preferred=selected;
                }
            }
        }
        return result;
    }
