// CTranslationManipulatorHelper and CRotationManipulatorHelper. Screen
// tool parts 4-6 are separate from translation planes and free rotation.
struct GizmoShape {
    enum { YZ=7,XZ,XY,Sphere };
    HandleView view;
    QPointF pivot;
    QVector3D center,basis[3];
    float radius=0;
    bool valid=false,rotation=false;
    static float dot(QVector3D a,QVector3D b){return QVector3D::dotProduct(a,b);}
    static QVector3D cross(QVector3D a,QVector3D b){return QVector3D::crossProduct(a,b);}
    static bool plane(int part){return part>=YZ && part<=XY;}
    // ComputeWorldScale 0x2dcff0 measures all three projected unit axes.
    static float scale(const HandleView &v,QVector3D origin){
        QPointF p;if(!v.project(origin,p))return 0;
        double sum=0;
        for(int i=0;i<3;++i){
            QPointF q;auto tip=origin;tip[i]+=1;
            if(!v.project(tip,q))return 0;
            sum+=QPointF::dotProduct(q-p,q-p);
        }
        return sum>1.e-10?float(100/std::sqrt(sum)):0;
    }
    GizmoShape(const HandleView &v,const WorldHandle &h):view(v){
        rotation=tools3d.rotate();
        center=tools3d.gizmoCenter(h);
        if(!view.project(center,pivot) || !view.area.contains(pivot.toPoint()))return;
        radius=scale(view,center);
        for(int i=0;i<3;++i)basis[i]=handleAxis(h,i);
        valid=radius>0;
    }
    // 0x2dd720 uses the near semicircle when a ring is seen edge-on.
    static QVector3D rotationHit(const HandleView &v,QVector3D c,QVector3D axis,float r,int part,QPointF pos){
        auto ray=v.ray(pos),to=c-v.eye;
        float depth=dot(ray,to);
        auto closest=ray*depth-to;
        if(part==3)return closest.normalized()*(1.1f*r);
        if(part==Sphere){
            float inside=r*r-closest.lengthSquared();
            return inside>0?closest-ray*std::sqrt(inside):closest.normalized()*r;
        }
        auto denom=dot(ray,axis);
        if(qAbs(dot(to.normalized(),axis))>.1f && qAbs(denom)>.001f){
            float t=dot(to,axis)/denom;
            return (ray*t-to).normalized()*(t<0?-r:r);
        }
        auto side=cross(v.f,axis).normalized();
        if(qAbs(dot(v.f,ray))<.001f)return {};
        float d=dot(ray*(dot(to,v.f)/dot(ray,v.f))-to,side);
        if(qAbs(d)>=r)return side*(d>0?r:-r);
        return (side*d-(ray-axis*denom)*std::sqrt(r*r-d*d)).normalized()*r;
    }
    int hit(QPointF pos)const{
        if(!valid)return -1;
        if(tools3d.mode==ViewTools::Screen)return ScreenGizmo::hit(pos-pivot);
        auto ray=view.ray(pos),to=center-view.eye;
        if(dot(ray,view.f)<=0)return -1;
        if(rotation){
            // PickRotationRing 0x2ddc70.
            float distance=cross(to,ray).length();
            if(distance>radius*1.2f)return -1;
            int chosen=-1;float best=radius*.1f;
            if(distance<=radius*1.1f)for(int i=0;i<3;++i){
                auto d=rotationHit(view,center,basis[i],radius,i,pos);
                if(d.isNull() || dot(view.f,d)>1.e-5f)continue;
                float error=cross(to+d,ray).length();
                if(error<best){chosen=i;best=error;}
            }
            return chosen>=0?chosen:distance>=radius?3:Sphere;
        }
        if(qAbs(pos.x()-pivot.x())<=10 && qAbs(pos.y()-pivot.y())<=10)return 3;
        // SelectConstraintAxis 0x2debe0. The whole disk is pickable.
        for(int i=0;i<3;++i){
            float denom=dot(ray,basis[i]);
            if(qAbs(denom)<.001f)continue;
            float t=dot(to,basis[i])/denom;
            auto offset=(basis[(i+1)%3]+basis[(i+2)%3])*(.4995f*radius);
            if(t>0 && (ray*t-to-offset).lengthSquared()<.333f*.333f*radius*radius)return YZ+i;
        }
        int chosen=-1;float best=radius*.2f;
        for(int i=0;i<3;++i){
            float along;
            if(!view.axisDistance(center,basis[i],pos,along) || along<0 || along>radius*1.2f)continue;
            float error=cross(to+basis[i]*along,ray).lengthSquared();
            if(error<best){best=error;chosen=i;}
        }
        return chosen;
    }
    QPolygonF arc(QVector3D c,QVector3D a,QVector3D b,int steps=96,double start=0,double sweep=6.283185307179586)const{
        QPolygonF points;points.reserve(steps+1);
        for(int i=0;i<=steps;++i){
            double t=start+sweep*i/steps;QPointF point;
            if(!view.project(c+a*float(std::cos(t))+b*float(std::sin(t)),point))return {};
            points<<point;
        }
        return points;
    }
    QPolygonF silhouette(float r)const{
        auto d=center-view.eye;
        if(d.length()<=r)return {};
        float size=r*std::sqrt(1-r*r/d.lengthSquared());
        auto a=cross(d,view.u).normalized();
        return arc(center,a*size,cross(d,a).normalized()*size);
    }
    void draw(QPainter &p,int hot)const{
        if(!valid)return;
        const QColor colors[]={Qt::red,Qt::green,Qt::blue};
        p.save();p.setBrush(Qt::NoBrush);
        if(rotation){
            for(int i=0;i<3;++i){
                auto a=basis[(i+1)%3],b=basis[(i+2)%3];
                float x=dot(view.f,a),y=dot(view.f,b);
                p.setPen(QPen(hot==i?QColor(Qt::yellow):colors[i],1.4));
                if(hot==i || (qAbs(x)<.001f && qAbs(y)<.001f))
                    p.drawPolyline(arc(center,a*radius,b*radius));
                else{
                    double start=std::atan2(y,x)+1.570796326794897;
                    p.drawPolyline(arc(center,a*radius,b*radius,48,start,3.141592653589793));
                    p.setPen(QPen(QColor(128,128,128),1.4));
                    p.drawPolyline(arc(center,a*radius,b*radius,48,start+3.141592653589793,3.141592653589793));
                }
            }
            p.setPen(QPen(hot==3?Qt::yellow:Qt::cyan,1.4));
            p.drawPolyline(silhouette(radius*1.1f));
            if(hot==Sphere){p.setPen(Qt::NoPen);p.setBrush(QColor(255,255,0,32));p.drawPolygon(silhouette(radius));}
        }else{
            QPointF tips[3];
            for(int i=0;i<3;++i){
                auto tip=center+basis[i]*radius;
                QPointF end;
                if(!view.project(tip,tips[i]) || !view.project(tip+basis[i]*(radius*.2f),end)){p.restore();return;}
                auto color=hot==i?QColor(Qt::yellow):colors[i];
                p.setPen(QPen(color,hot==i?5:3));p.drawLine(pivot,tips[i]);
                float width=radius*(hot==i?.1f:.05f);
                auto rim=arc(tip,basis[(i+1)%3]*width,basis[(i+2)%3]*width,8);
                p.setBrush(color);p.setPen(Qt::NoPen);
                for(int j=1;j<rim.size();++j)p.drawPolygon(QPolygonF{end,rim[j-1],rim[j]});
            }
            p.setBrush(Qt::NoBrush);
            for(int i=0;i<3;++i){
                int a=(i+1)%3,b=(i+2)%3;
                QLinearGradient grad((pivot+tips[a])*.5,(pivot+tips[b])*.5);
                grad.setColorAt(0,colors[a]);grad.setColorAt(1,colors[b]);
                p.setPen(hot==YZ+i?QPen(Qt::yellow,5):QPen(QBrush(grad),3));
                p.drawPolyline(arc(center+(basis[a]+basis[b])*(radius*.5f),basis[a]*(radius*.3f),basis[b]*(radius*.3f),48));
            }
            p.setPen(Qt::NoPen);p.setBrush(hot==3?Qt::yellow:Qt::cyan);
            p.drawRect(QRectF(pivot-QPointF(10,10),QSizeF(20,20)));
        }
        p.restore();
    }
};
