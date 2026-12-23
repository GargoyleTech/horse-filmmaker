    // CameraHelper::ContinueRecording stores new * inverse(old). Capture
    // local-space inputs, never a viewport, live DAG or mutable curve pointer.
    struct ViewMotion {
        QString owner,position,orientation;
        int frame=0,mode=MotionStamp::Offset;
        bool interpolate=false;
        ModelPose from={},to={};
        float zoom=0;
        QList<LensControl> lenses;
        QStringList layers()const{
            QStringList ids;
            if(!position.isEmpty())ids<<position;
            if(!orientation.isEmpty())ids<<orientation;
            for(const auto &l:lenses)ids<<l.layer;
            return ids;
        }
        static QQuaternion rotation(const ModelPose &p){
            return (QQuaternion::fromAxisAndAngle(0,0,1,p.yaw)*QQuaternion::fromAxisAndAngle(0,1,0,p.pitch)*
                    QQuaternion::fromAxisAndAngle(1,0,0,p.roll)).normalized();
        }
        using Pending=std::vector<std::unique_ptr<QUndoCommand>>;
        bool stamp(const int *bounds,int &budget,Pending *record)const{
            const bool overwrite=mode==MotionStamp::Overwrite;
            const auto target=rotation(to),turn=(target*rotation(from).conjugated()).normalized();
            const QVector3D center(from.x,from.y,from.z),goal(to.x,to.y,to.z),delta=goal-center;
            HandleTrack tracks[2];
            Motion *channels[2]={};
            for(int r=0;r<2;++r){
                const auto &id=r?orientation:position;
                if(id.isEmpty())continue;
                auto m=motions.find(id);
                if(m==motions.end() || m->target!=owner || m->rotation!=bool(r) || !m->animated)return false;
                auto &track=tracks[r];
                if(!track.prepareTrack(&m.value(),PoseKey{},bounds,frame,budget) || !track.weighted)return false;
                channels[r]=&m.value();
                track.preview=track.seed;
                for(int i=0;i<track.preview.size();++i){
                    const float w=track.weights[i];if(w<=0)continue;
                    auto &k=track.preview[i];
                    if(r){
                        auto q=overwrite?MotionStamp::blend(TransformGraph::rotation(track.edgeAt(k.tick)),target,w):
                            QQuaternion::slerp(QQuaternion(),turn,w)*TransformGraph::rotation(k);
                        TransformGraph::store(k,q.normalized());
                    }else{
                        const auto p=MotionStamp::point(k);
                        QVector3D result=p+delta*w;
                        if(overwrite)result=MotionStamp::blend(MotionStamp::point(track.edgeAt(k.tick)),goal,w);
                        else if(mode==MotionStamp::Transform && !orientation.isEmpty()){
                            result=interpolate?MotionStamp::blend(p,goal+turn.rotatedVector(p-center),w):
                                center+delta*w+QQuaternion::slerp(QQuaternion(),turn,w).rotatedVector(p-center);
                        }
                        MotionStamp::store(k,result);
                    }
                    for(float value:k.v)if(!qIsFinite(value))return false;
                }
            }
            QList<MotionControlGrid> cones;
            for(const auto &lens:lenses){
                auto c=curveFor(lens.layer);
                MotionControlGrid grid;
                if(!c || c->shot!=s.shotId || !grid.prepare(c,bounds,budget,false))return false;
                for(auto it=grid.keys.lowerBound(grid.edge[0]);it!=grid.keys.end() && it.key()<=grid.edge[3];++it){
                    float w=motionWeight(it.key(),grid.edge);if(w<=0)continue;
                    float value=overwrite?lens.value+zoom-(lens.base+lens.scale*it.value()):zoom;
                    it.value()+=w*value/lens.scale;
                    float physical=lens.base+lens.scale*it.value();
                    if(!(physical>0 && physical<180) || !validLensSample(c,c->attribute,it.value()))return false;
                }
                cones.append(std::move(grid));
            }
            // No partial publication if a paired channel rejects this range.
            for(auto &grid:cones){
                auto c=curveFor(grid.id);
                if(record)record->emplace_back(new KeyEdit(c,grid.keys,0,&grid.mask));
                else KeyEdit(c,grid.keys,0,&grid.mask).redo();
            }
            for(int r=0;r<2;++r)if(auto m=channels[r]){
                auto &edit=tracks[r];
                if(record)record->emplace_back(new TransformCommand(m,edit.preview,0,edit.motionMask()));
                else TransformCommand(m,edit.preview,0,edit.motionMask()).redo();
            }
            return true;
        }
    };
