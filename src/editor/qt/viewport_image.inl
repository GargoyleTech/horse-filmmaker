    // The host's picture and the camera's own frame (the gate) inside it. Both
    // normally match this viewport pixel for pixel. While a resize is pending,
    // or when the host fell back to the backbuffer size, the picture is scaled
    // so that its gate covers the gate that belongs here.
    QImage frame,edgeFrame;
    ViewFraming framing,edgeFraming;
    bool cropToCamera=true;
    QAction *cropAction=nullptr;
    void setImage(const QImage &image,const ViewFraming &f){frame=image;framing=f;update();}
    void setEdgeImage(const QImage &image,const ViewFraming &f){edgeFrame=image;edgeFraming=f;update();}
    static QImage cameraPicture(const QImage &image,const ViewFraming &f){
        return f.cropped()?image:image.copy(f.gate.x,f.gate.y,f.gate.width,f.gate.height);
    }
    // The picture of the camera alone, for anything saved or shown elsewhere.
    QImage gateImage()const{return cameraPicture(frame,framing);}
    float cameraAspect()const{return framing.aspect>0?framing.aspect:16.f/9;}
    // Qt rounds the edges of a child widget to physical pixels of the window.
    // At 125% or 150% the size of one viewport can differ by a pixel with its
    // position, so round the edges the same way instead of the size.
    struct PixelArea{
        double ratio;
        QPointF offset; // From the widget's origin to its first whole pixel.
        QSize size;
    };
    PixelArea pixelArea()const{
        const double ratio=devicePixelRatioF();
        const QPointF at=QPointF(mapTo(window(),QPoint()))*ratio;
        const QPoint first(qRound(at.x()),qRound(at.y()));
        return {ratio,first-at,QSize(qRound(at.x()+width()*ratio)-first.x(),qRound(at.y()+height()*ratio)-first.y())};
    }
    ViewSurface surface()const{
        ViewSurface out;
        if(!isVisible())return out;
        const auto size=pixelArea().size;
        out.width=qMax(16,size.width());out.height=qMax(16,size.height());
        out.fill=!cropToCamera;
        return out;
    }
    struct ImageLayout{
        PixelArea area;
        QRectF image,gate,visible;  // Physical pixels from area.offset.
        bool exact=false;           // One image pixel per screen pixel.
        QRectF logical(const QRectF &r)const{
            return QRectF((r.topLeft()+area.offset)/area.ratio,r.size()/area.ratio);
        }
    };
    ImageLayout imageLayout(const ViewFraming &f)const{
        ImageLayout out;
        out.area=pixelArea();
        if(f.gate.width<1 || f.gate.height<1)return out;
        const auto fit=FitCameraGate(out.area.size.width(),out.area.size.height(),f.aspect,true).gate;
        const double sx=double(fit.width)/f.gate.width,sy=double(fit.height)/f.gate.height;
        out.gate=QRectF(fit.x,fit.y,fit.width,fit.height);
        out.image=QRectF(fit.x-f.gate.x*sx,fit.y-f.gate.y*sy,f.width*sx,f.height*sy);
        out.visible=cropToCamera?out.gate:out.image.intersected(QRectF(QPointF(),QSizeF(out.area.size)));
        out.exact=fit.width==f.gate.width && fit.height==f.gate.height;
        return out;
    }
    // Drawing in physical pixels keeps the picture unfiltered at any scale.
    void pixelPainter(QPainter &p,const ImageLayout &layout)const{
        p.scale(1/layout.area.ratio,1/layout.area.ratio);
        p.translate(layout.area.offset);
    }
    void paintImage(QPainter &p,const QImage &image,const ViewFraming &f)const{
        const auto layout=imageLayout(f);
        if(image.isNull() || layout.visible.isEmpty())return;
        p.save();
        pixelPainter(p,layout);
        p.setClipRect(layout.visible);
        p.setRenderHint(QPainter::SmoothPixmapTransform,!layout.exact);
        p.drawImage(layout.image,image);
        p.restore();
    }
    // x64: outlines the camera's frame in a filled viewport. The lines stay
    // outside it so they never cover the picture that will be exported.
    void paintCameraBorder(QPainter &p)const{
        if(cropToCamera || !lightId.isEmpty() || !available())return;
        const auto layout=imageLayout(framing);
        if(layout.visible.width()<=layout.gate.width() && layout.visible.height()<=layout.gate.height())return;
        p.save();
        pixelPainter(p,layout);
        p.setRenderHint(QPainter::Antialiasing,false);p.setBrush(Qt::NoBrush);
        const QRect gate=layout.gate.toRect();
        p.setPen(QPen(QColor(0,0,0,150),1));p.drawRect(gate.adjusted(-2,-2,1,1));
        p.setPen(QPen(QColor(255,255,255,200),1));p.drawRect(gate.adjusted(-1,-1,0,0));
        p.restore();
    }
    // What is on screen in widget coordinates. Picking and clipping use it.
    QRect imageRect()const{
        if(frame.isNull())return {};
        const auto layout=imageLayout(framing);
        return layout.logical(layout.visible).toRect();
    }
    // The camera's frame in widget coordinates, for guides and projection.
    QRectF gateRect()const{
        if(frame.isNull())return {};
        const auto layout=imageLayout(framing);
        return layout.logical(layout.gate);
    }
    HandleView projection()const{
        return HandleView(imageRect(),gateRect(),currentPose());
    }
