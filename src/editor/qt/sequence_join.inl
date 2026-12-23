    enum Join { Automatic,Match,Blend,Cut };
    QComboBox join;
    QSpinBox blendFrames;
    SequencePathView trace;
    QLabel joinInfo;
    QTimer traceTimer;
    static QVector3D location(const BonePose &p){return {p.x,p.y,p.z};}
    static void place(BonePose &p,QVector3D v){p.x=v.x();p.y=v.y();p.z=v.z();}
    bool readRoot(int frame,BonePose &out)const{
        for(int axis=0;axis<2;++axis){
            Motion *m=path[axis];
            if(!m)return false;
            PoseKey key={};
            if(!m->animated)key=m->keys.first();
            else{
                if(!m->active(m->log,frame))return false;
                TransformGraph graph;graph.motion=m;
                graph.fallback=motions[staticId(m->target,axis)].base.first();
                key=graph.sample(m->keys,m->log.tick(m->log,frame));
            }
            if(axis)setBoneRotation(out,TransformGraph::rotation(key));
            else place(out,{key.v[0],key.v[1],key.v[2]});
        }
        return true;
    }
    bool holdEnd()const{
        if(join.currentIndex()!=Automatic || strength(last)<1)return false;
        for(auto m:path){
            if(!m)return false;
            if(m->animated && (m->log.below || m->log.movieLevel ||
               (!m->keys.isEmpty() && m->keys.last().tick>m->log.tick(m->log,last))))return false;
        }
        return true;
    }
    // Run after native sampling so preview and import use the same corrections.
    bool resolveTravel(QVector<BonePose> &travel,bool preview){
        const int anchor=qBound(first,s.frame,last);
        BonePose start={},before={},after={};
        if(!readRoot(anchor,start) || !readRoot(first,before) || !readRoot(last,after))return false;
        const auto head=travel.at(anchor-first);
        auto align=(boneRotation(start)*boneRotation(head).conjugated()).normalized();
        for(auto &p:travel){
            place(p,location(start)+align.rotatedVector(location(p)-location(head)));
            setBoneRotation(p,align*boneRotation(p));
        }
        const bool hold=holdEnd();
        const int mode=join.currentIndex();
        const auto left=travel.first(),right=travel.last();
        QVector<QVector3D> oldPoints,newPoints;
        for(int f=first;f<=last;++f){
            auto &p=travel[f-first];
            bool leftSide=f<anchor;
            int distance=leftSide?f-first:last-f;
            int span=leftSide?anchor-first:last-anchor;
            float weight=strength(f);
            if(span && (leftSide || !hold)){
                if(mode==Match || mode==Automatic){
                    // Distribute only the endpoint error. Preserve the sampled
                    // deviations from the straight line, including turns.
                    float t=1.f-float(distance)/span;
                    const auto &original=leftSide?before:after;
                    const auto &raw=leftSide?left:right;
                    auto correction=boneRotation(original)*boneRotation(raw).conjugated();
                    place(p,location(p)+(location(original)-location(raw))*t);
                    setBoneRotation(p,QQuaternion::slerp(QQuaternion(),correction,t)*boneRotation(p));
                    if(!distance)p=original;
                }else if(mode==Blend){
                    float t=qMin(1.f,float(distance)/qMin(span,blendFrames.value()));
                    weight=qMin(weight,t*t*(3-2*t));
                }
            }
            BonePose original={};
            if((weight<1 || preview) && !readRoot(f,original))return false;
            if(weight<1){
                place(p,location(original)+(location(p)-location(original))*weight);
                setBoneRotation(p,QQuaternion::slerp(boneRotation(original),boneRotation(p),weight));
            }
            if(preview){oldPoints<<location(original);newPoints<<location(p);}
        }
        if(preview){
            trace.setPaths(oldPoints,newPoints,anchor-first);
            float gap=(location(travel.last())-location(after)).length();
            auto q=boneRotation(travel.last())*boneRotation(after).conjugated();
            double angle=2*std::acos(qBound(0.,double(qAbs(q.scalar())),1.))*180./3.141592653589793;
            if(hold)joinInfo.setText(tr("Holds the final root pose after frame %1.").arg(last));
            else if(mode==Cut && (gap>.01f || angle>.1))joinInfo.setText(tr("Cut at frame %1 jumps %2 units, %3° back to the shot.").arg(last).arg(gap,0,'f',1).arg(angle,0,'f',1));
            else joinInfo.setText(tr("Rejoins the shot at frame %1. Later keys stay in place.").arg(last));
        }
        return true;
    }
    void previewTravel(){
        trace.setPaths({},{},0);
        if(root.currentData().toInt()!=1 || mix.index[0]<0)return;
        if(last-first>3600){joinInfo.setText(tr("Path preview limited to 3,601 frames."));return;}
        QVector<BonePose> travel;
        SequenceRootState state;state.accumulated.qw=1;
        bool moved=false;
        for(int f=first;f<=last;++f){
            BonePose p={};
            if(!QtSequenceSample(model,mix,cycle(f),float((f-first)/s.fps),nullptr,0,&p,&state,nullptr)){
                joinInfo.setText(tr("Cannot sample this path."));return;
            }
            travel<<p;
            moved|=p.x || p.y || p.z || p.qx || p.qy || p.qz;
        }
        if(!moved){joinInfo.setText(tr("No generated movement. The path stays unchanged."));return;}
        if(!resolveTravel(travel,true))joinInfo.setText(tr("Root channels unavailable for this range."));
    }
