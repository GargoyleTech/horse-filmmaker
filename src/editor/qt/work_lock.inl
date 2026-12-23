    // Work camera navigation is independent of animation and never
    // writes a camera log. Store one rigid offset in the selected
    // handle's space. A navigation edit changes that offset in place.
    struct WorkParent {
        QString id;
        int shot=-1;
        WorldHandle previous;
        QVector3D local[4];
        CameraPose last={};
        static bool valid(const WorldHandle &h){
            return QVector3D::dotProduct(QVector3D::crossProduct(h.axis[0],h.axis[1]),h.axis[2])>.999f;
        }
        static QVector3D coords(const WorldHandle &h,QVector3D v){
            return QVector3D(QVector3D::dotProduct(h.axis[0],v),QVector3D::dotProduct(h.axis[1],v),QVector3D::dotProduct(h.axis[2],v));
        }
        static QVector3D world(const WorldHandle &h,QVector3D v){
            return h.axis[0]*v.x()+h.axis[1]*v.y()+h.axis[2]*v.z();
        }
        void capture(const WorldHandle &h){
            QVector3D f,r,u;cameraBasis(workPose,f,r,u);
            local[0]=coords(h,QVector3D(workPose.x,workPose.y,workPose.z)-h.pivot);
            local[1]=coords(h,f);local[2]=coords(h,r);local[3]=coords(h,u);
            previous=h;last=workPose;
        }
        void follow(const WorldHandle &h){
            if(!valid(h))return;
            if(workPose.x!=last.x || workPose.y!=last.y || workPose.z!=last.z || workPose.pitch!=last.pitch ||
               workPose.yaw!=last.yaw || workPose.roll!=last.roll)capture(previous);
            auto p=h.pivot+world(h,local[0]);
            auto f=world(h,local[1]),r=world(h,local[2]),u=world(h,local[3]);
            float xy=hypot(f.x(),f.y());
            double yaw=xy>.00001f?atan2(f.y(),f.x()):last.yaw*.017453292519943295;
            QVector3D horizontal(sin(yaw),-cos(yaw),0);
            workPose.x=p.x();workPose.y=p.y();workPose.z=p.z();
            workPose.pitch=atan2(-f.z(),xy)*57.2957795;
            workPose.yaw=yaw*57.2957795;
            workPose.roll=atan2(QVector3D::dotProduct(u,horizontal),QVector3D::dotProduct(r,horizontal))*57.2957795;
            previous=h;last=workPose;
        }
    } workParent;
    QAction *releaseWork=nullptr;
    void attachWork(QString id,Viewport *panel){
        pause();
        auto h=worldHandles.constFind(id);
        if(!panel->available() || shown!=s.frame || h==worldHandles.constEnd() || !WorkParent::valid(*h)){
            statusBar()->showMessage(tr("Select a visible transform with nonzero scale."),4500);return;
        }
        if(!panel->useWork)panel->toggleCamera();
        if(!hasWork)panel->copyCamera();
        autoAim->setChecked(false);
        workParent.id=id;workParent.shot=s.shotId;workParent.capture(*h);
        releaseWork->setEnabled(true);
        auto name=controlLabels.value(id,h->name);
        releaseWork->setToolTip(tr("Work Camera locked to %1").arg(name));
        statusBar()->showMessage(releaseWork->toolTip(),5000);
        ++s.revision;
    }
