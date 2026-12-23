// All controls are overlays on the Qt image. They are never submitted to
// the material system, the frame capture buffer, or the movie exporter.
float QtTxformSensitivity();
struct WorldHandle {
    QString id,parent,name,drawParent,drawTarget;
    int shape=2;
    int kind=0;
    bool locked=false;
    QVector3D pivot,axis[3],offset;
    QMatrix4x4 worldBasis;
    QVector3D rotationCenter()const{
        return pivot+worldBasis.mapVector(offset);
    }
    QMatrix4x4 inverse;
    QVector3D moveAxis[3];
    bool positionWorld=false;
    PoseKey sample[2]={};
};
static QMap<QString,WorldHandle> worldHandles;
static bool samplingPose=false;
struct EyePoint {QVector3D origin,straight;};
static QMap<int,EyePoint> eyePoints;
void QtEyePoint(int model,const float *origin,const float *straight){
    if(samplingPose)return;
    for(int i=0;i<3;++i)if(!qIsFinite(origin[i]) || !qIsFinite(straight[i]))return;
    eyePoints[model]={QVector3D(origin[0],origin[1],origin[2]),QVector3D(straight[0],straight[1],straight[2])};
}
void QtTimeSample(bool enabled){samplingPose=enabled;}
// GetControlDrawInfo 0x2e37b0. Display links never change transform inheritance.
static int controlShape(const QString &name,bool skeleton){
    if(name=="roottransform")return 2;
    if(skeleton)return 0;
    if(!name.startsWith("rig_"))return 2;
    if(name=="rig_pelvis" || name=="rig_spine_0" || name=="rig_spine_1" ||
       name=="rig_spine_2" || name=="rig_chest" || name=="rig_neck" || name=="rig_head")return 0;
    if(name.endsWith("_l") || name.endsWith("_r")){
        auto base=name.chopped(2);
        if(base=="rig_toe" || base=="rig_collar")return 3;
        if(base=="rig_knee" || base=="rig_elbow")return 1;
    }
    return 2;
}
void QtWorldHandle(const void *t,const void *parent,const float *world,const float *parentWorld,
                   const float *p,const float *q,const char *label,int kind,bool constrained){
    if(samplingPose)return;
    auto id=handleIds.value(t);if(id.isEmpty())return;
    for(int i=0;i<12;++i)if(!qIsFinite(world[i]) || !qIsFinite(parentWorld[i]))return;
    WorldHandle h;h.id=id;h.parent=handleIds.value(parent);h.name=utf(label);h.kind=kind;
    h.pivot=QVector3D(world[3],world[7],world[11]);
    auto item=transforms.constFind(id);
    if(item!=transforms.constEnd()){
        const auto &ref=item->ref;
        if(*ref.displayName)h.name=utf(ref.displayName);
        h.shape=controlShape(h.name.toLower(),ref.skeletonShape || (!*ref.displayName && kind==1));
        h.drawParent=ref.displayParent?handleIds.value(ref.displayParent):h.parent;
        if(ref.displayTarget)h.drawTarget=handleIds.value(ref.displayTarget);
        auto p=item->ref.pivot;h.offset=QVector3D(p[0],p[1],p[2]);
    }
    QMatrix4x4 basis;
    for(int k=0;k<3;++k){
        h.axis[k]=QVector3D(world[k],world[k+4],world[k+8]).normalized();
        for(int j=0;j<3;++j){
            basis(k,j)=parentWorld[4*k+j];h.worldBasis(k,j)=world[4*k+j];
        }
    }
    bool ok=false;h.inverse=basis.inverted(&ok);h.locked=!ok || constrained;
    int flags=0;
    if(item!=transforms.cend())QtLockTarget(item->ref.dag,flags);
    h.positionWorld=flags==1;
    for(int i=0;i<3;++i)h.moveAxis[i]=h.positionWorld?QVector3D(i==0,i==1,i==2):
        QVector3D(parentWorld[i],parentWorld[i+4],parentWorld[i+8]).normalized();
    memcpy(h.sample[0].v,p,3*sizeof(float));memcpy(h.sample[1].v,q,4*sizeof(float));
    worldHandles.insert(id,h);
}
struct ViewTools {
    enum Mode {Select,Move,MoveWorld,Rotate,RotateWorld,Screen};
    int mode=Select;
    bool all=false,ctrl=false,hidden=false;
    int frame=-1;
    QString selected;
    // Highlight the whole ASE selection, but keep drag membership explicit.
    QMap<QString,int> highlightedParts;
    QSet<QString> explicitTransforms,explicitPositions;
    const QSet<QString> &participants()const{return rotate()?explicitTransforms:explicitPositions;}
    bool localRotation=false,interpolateFalloff=false;
    Timestrip *timeline=nullptr;
    QUndoStack *history=nullptr;
    int channelParts(const QString &id)const{
        int bits=highlightedParts.value(id,0x7e);
        // Graph X/Y/Z is roll/pitch/yaw. Logs use pitch/yaw/roll.
        if(timeline && timeline->mode==2)bits=(bits&0x0e)|((bits&0x10)<<2)|((bits&0x60)>>1);
        return bits;
    }
    QVector3D gizmoCenter(const WorldHandle &h)const{
        return rotate() && (localRotation || !(channelParts(h.id)&0x0e))?h.pivot:h.rotationCenter();
    }
    bool showAll()const{return all || ctrl || (mode==Select && timeline && timeline->mode);}
    bool rotate()const{return mode==Rotate || mode==RotateWorld;}
    bool global()const{return mode==MoveWorld || mode==RotateWorld;}
};
static ViewTools tools3d;
static void cameraBasis(const CameraPose &pose,QVector3D &forward,QVector3D &right,QVector3D &up){
    const double rad=.017453292519943295;
    double p=pose.pitch*rad,y=pose.yaw*rad,r=pose.roll*rad;
    forward=QVector3D(cos(p)*cos(y),cos(p)*sin(y),-sin(p));
    QVector3D horizontal(sin(y),-cos(y),0);
    QVector3D vertical=QVector3D::crossProduct(horizontal,forward);
    right=horizontal*cos(r)-vertical*sin(r);
    up=vertical*cos(r)+horizontal*sin(r);
}
struct HandleView {
    // The visible picture, and the camera's own frame. The frame sets the
    // scale and center of the projection. A filled viewport shows more.
    QRect area;
    QRectF gate;
    QVector3D eye,f,r,u;
    QPointF center;
    double focal=0;
    static float dot(QVector3D a,QVector3D b){return QVector3D::dotProduct(a,b);}
    HandleView()=default;
    HandleView(QRect viewport,CameraPose pose):HandleView(viewport,QRectF(viewport),pose){}
    HandleView(QRect viewport,QRectF cameraFrame,CameraPose pose):area(viewport),gate(cameraFrame),eye(pose.x,pose.y,pose.z){
        center=gate.center();
        cameraBasis(pose,f,r,u);
        // CViewSetup expands the authored horizontal FOV from a 4:3 frame.
        if(pose.fov>0 && pose.fov<180)focal=gate.height()/(1.5*tan(pose.fov*.008726646259971648));
    }
    bool project(QVector3D p,QPointF &screen)const{
        auto d=p-eye;double depth=dot(d,f);
        if(depth<=.1 || !focal)return false;
        screen=center+QPointF(dot(d,r),-dot(d,u))*(focal/depth);
        return qIsFinite(screen.x()) && qIsFinite(screen.y()) && qAbs(screen.x())<1.e6 && qAbs(screen.y())<1.e6;
    }
    QVector3D ray(QPointF pixel)const{
        QPointF d=pixel-center;
        return (f*float(focal)+r*float(d.x())-u*float(d.y())).normalized();
    }
    bool axisDistance(QVector3D pivot,QVector3D axis,QPointF cursor,float &out)const{
        QVector3D v=ray(cursor),d=eye-pivot;
        double cosine=dot(v,axis),denom=1-cosine*cosine;
        if(denom<.001)return false;
        out=float((dot(d,axis)-cosine*dot(d,v))/denom);
        return qIsFinite(out);
    }
};
static QVector3D handleAxis(const WorldHandle &h,int axis){
    if(!tools3d.global())return tools3d.rotate()?h.axis[axis]:h.moveAxis[axis];
    return QVector3D(axis==0,axis==1,axis==2);
}
static double pointDistance(QPointF a,QPointF b){return QLineF(a,b).length();}
static double controlLinkDistance(QPointF pos,QPointF a,QPointF b){
    auto d=b-a;
    double length2=QPointF::dotProduct(d,d);
    double t=length2>0?qBound(0.,QPointF::dotProduct(pos-a,d)/length2,1.):0.;
    return 1.1*pointDistance(pos,a+t*d);
}
template<class Visit> static void forControlLinks(const HandleView &view,Visit visit){
    for(const auto &h:worldHandles){
        const bool helper=h.shape==1;
        if(!helper && (h.shape!=0 || suppressedControls.contains(h.id) || unpickableControls.contains(h.id)))continue;
        const auto &id=helper?h.drawTarget:h.drawParent;
        if(id.isEmpty() || id==h.id)continue;
        auto it=worldHandles.constFind(id);
        if(it==worldHandles.cend() || (!helper && it->shape!=0))continue;
        const auto &source=helper?h:*it;
        const auto &target=helper?*it:h;
        QPointF a,b;
        if(view.project(source.pivot,a) && view.project(target.pivot,b))visit(source,target,a,b);
    }
}

#include "screen_gizmo.inl"
#include "axis_gizmo.inl"

// DmeLog::StampKey. Each overwrite ramp starts at its outer edge.
// Capture the edited head pose and mode independently of the live playhead.
namespace MotionStamp {
enum { Offset=1,Overwrite=2,Transform=3 };
static QVector3D point(const PoseKey &k){return {k.v[0],k.v[1],k.v[2]};}
static void store(PoseKey &k,const QVector3D &v){
    k.v[0]=v.x();k.v[1]=v.y();k.v[2]=v.z();
}
static QVector3D blend(QVector3D base,QVector3D target,float amount){
    return amount==1?target:base+(target-base)*amount;
}
static QQuaternion blend(QQuaternion base,QQuaternion target,float amount){
    return (amount==1?target:QQuaternion::slerp(base,target,amount)).normalized();
}
}
struct HandleTrack {
    PoseKey outer[2]={};
    int holdStart=0;
    const PoseKey &edgeAt(int tick)const{return outer[tick<holdStart?0:1];}
    QString layer;
    int undoIndex=-1;
    Samples before,seed,preview;
    QVector<float> weights;
    SampleMask seedMask;
    bool sampledRange=false,weighted=false;
    const SampleMask *motionMask()const{return sampledRange?&seedMask:nullptr;}
    // A shared log stores all three values. New samples must not create
    // editable Graph keys on axes outside the gesture.
    TransformCommand *command(Motion *m,const Samples &next,int parts)const{
        int axes=(parts>>(m->rotation?4:1))&7;
        if(axes==7)return new TransformCommand(m,next,0,motionMask());
        SampleMask masks[3];
        auto old=asSet(graphTimes(m->keys)),now=asSet(graphTimes(next));
        for(int axis=0;axis<3;++axis){
            masks[axis]=graphAxisMask(m->id,axis)&now;
            if(!(axes&(1<<axis)))masks[axis]|=now-old;
            else if(motionMask())masks[axis]|=*motionMask();
        }
        auto shared=masks[0]&masks[1]&masks[2];
        return new TransformCommand(m,next,0,&shared,masks);
    }
    bool prepareSamples(Motion *m,const PoseKey &sample){
        int bounds[6],budget=2500000;
        bool range=m->animated && tools3d.timeline->motionSelection(bounds);
        if(m->animated && tools3d.timeline->mode==1 && !range)return false;
        return prepareTrack(m,sample,range?bounds:nullptr,s.frame,budget) && weighted;
    }
    bool prepareTrack(Motion *m,const PoseKey &sample,const int *bounds,int head,int &budget){
        before=preview=m->keys;seed=before;weights.clear();seedMask.clear();weighted=false;
        int edge[4]={};
        bool range=bounds!=nullptr;
        sampledRange=range && (m->log.sampleTransform || nonlinearFalloff());
        // A moved selection may miss this clip completely. Leave it at its base.
        int focus=range?qBound(bounds[0],head,bounds[3]):head;
        if(range && !m->active(m->log,focus))return true;
        if(range && !motionLayerEdges(m->log,bounds,edge,&sampledRange))return false;
        auto insert=[&](PoseKey k){
            auto it=std::lower_bound(seed.begin(),seed.end(),k.tick,[](const PoseKey &a,int b){return a.tick<b;});
            if(it==seed.end() || it->tick!=k.tick)seed.insert(it,k);
        };
        int lo=edge[0],hi=edge[3];
        if(sampledRange){
            // Recorded channels can cover only part of a shot. Clip the
            // edit to their active frames, keeping the original falloff.
            int a=bounds[0],b=focus;
            while(a<b){
                int mid=a+(b-a)/2;
                if(m->active(m->log,mid))b=mid;else a=mid+1;
            }
            int start=a;
            a=focus;b=bounds[3];
            while(a<b){
                int mid=b-(b-a)/2;
                if(m->active(m->log,mid))a=mid;else b=mid-1;
            }
            int clipped[6]={start,qBound(start,bounds[1],b),qBound(start,bounds[2],b),b,bounds[4],bounds[5]};
            TransformGraph graph;graph.bind(m,0);
            MotionControlGrid grid;
            if(!grid.prepare(&graph.display,clipped,budget,false,&graph))return false;
            seed=grid.poses;seedMask=grid.mask;
            lo=grid.edge[0];hi=grid.edge[3];
        }else if(range){
            // Keys at both falloff limits and adjacent guard frames preserve
            // the untouched portions of a sparse curve.
            TransformGraph graph;graph.bind(m,0);
            int start=qMax(bounds[4],bounds[0]-1),stop=qMin(bounds[5],bounds[3]+1);
            if(m->log.below){
                auto lower=exposedTicks(m->log,m->log.tick(m->log,start),m->log.tick(m->log,stop),
                                         before.isEmpty()?1:before.first().tick,before.isEmpty()?0:before.last().tick,true);
                for(int tick:lower){auto k=graph.sample(before,tick);k.tick=tick;insert(k);}
            }
            for(int f:{start,bounds[0],bounds[1],bounds[2],bounds[3],stop}){
                if(!m->active(m->log,f))continue;
                int tick=m->log.tick(m->log,f);
                auto k=graph.sample(before,tick);k.tick=tick;insert(k);
            }
        }else{
            auto k=sample;k.tick=m->tick();insert(k);
        }
        if(range && !sampledRange && (budget-=seed.size())<0)return false;
        if(range){
            holdStart=edge[1];
            TransformGraph graph;graph.motion=m;graph.fallback=sample;
            outer[0]=graph.sample(seed,lo);outer[1]=graph.sample(seed,hi);
            outer[0].tick=lo;outer[1].tick=hi;
        }
        for(const auto &k:seed){
            float w=0;
            if(!range)w=k.tick==m->tick()?1:0;
            else if(k.tick>=lo && k.tick<=hi)w=motionWeight(k.tick,edge);
            weights<<w;weighted|=w>0;
        }
        return true;
    }
    Motion *current()const{
        auto m=motions.find(layer);
        if(m==motions.end() || !tools3d.history || undoIndex!=tools3d.history->index() || !(m->keys==preview))return nullptr;
        return &m.value();
    }
};
struct HandleDrag:HandleTrack {
    QString rejection;
    bool reject(const QString &why){rejection=why;return false;}
    int handle=-1,frame=-1,component=-1;
    int parts=0x7e; // fixed for the entire gesture, including floating replay
    bool rotation=false,interpolate=false,local=false,body=false;
    std::vector<HandleDrag> followers;
    HandleTrack companion;
    bool pairedTrack=false;
    int writeMode=MotionStamp::Offset;
    QVector<QVector3D> arms;
    Samples pivotRotations;
    QQuaternion baseRotation[2];
    HandleView view;
    WorldHandle h;
    QPointF press,projectedPivot;
    QVector3D axis,firstRay,ringHit,planeA,planeB;
    float ringRadius=0,lastAngle=0;
    QVector3D lastDelta;
    bool active()const{return handle>=0;}
    QString activeControl,snapId;
    bool tracing=false,surfaceHit=false;
    int surfaceModel=-1;
    QVector3D surfacePoint,surfaceNormal,lastScreenDelta;
    QVector3D traceSurface(QVector3D origin,QPointF pixel){
        tracing=true;
        QVector<int> skip;
        if(!movingPivot()){
            auto exclude=[&](const QString &id){
                auto it=transforms.constFind(id);
                if(it!=transforms.cend() && it->model>=0 && !skip.contains(it->model))skip.append(it->model);
            };
            exclude(activeControl);exclude(h.id);
            for(const auto &id:tools3d.explicitPositions)exclude(id);
        }
        auto dir=view.ray(pixel);
        float eye[]={view.eye.x(),view.eye.y(),view.eye.z()},ray[]={dir.x(),dir.y(),dir.z()};
        float hit[3],normal[3];
        surfaceHit=QtSurfaceTrace(eye,ray,skip.constData(),int(skip.size()),hit,normal,surfaceModel);
        // A miss must not send the selected object to the far plane.
        if(!surfaceHit)return lastScreenDelta;
        surfacePoint={hit[0],hit[1],hit[2]};surfaceNormal={normal[0],normal[1],normal[2]};
        return surfacePoint-origin;
    }
    float nearZ=3.f,farZ=28378.f;
    QVector3D screenTranslation(QPointF d,Qt::KeyboardModifiers mods){
        snapId.clear();tracing=surfaceHit=false;
        auto origin=movingPivot()?h.rotationCenter():h.pivot;
        auto z=HandleView::dot(origin-view.eye,view.f);
        if(!(z>0 && view.focal>0))return {};
        // ProjectDrag 0x2593f0 adjusts projected depth by 0.0001 per pixel.
        if((mods&Qt::AltModifier) && !(mods&(Qt::ControlModifier|Qt::ShiftModifier))){
            double inv=1./z-d.x()*.0001*(1./nearZ-1./farZ);
            double next=1./qBound(1./farZ,inv,1./nearZ);
            return (origin-view.eye)*float(next/z-1.);
        }
        QPointF projected;
        if((mods&Qt::ControlModifier) && view.project(origin,projected)){
            double best=10;
            auto consider=[&](const WorldHandle &other,double distance){
                if(distance>=best || (!movingPivot() && (other.id==activeControl ||
                    tools3d.explicitPositions.contains(other.id))))return;
                if(suppressedControls.contains(other.id) || unpickableControls.contains(other.id))return;
                best=distance;snapId=other.id;
            };
            for(const auto &other:worldHandles){
                QPointF pt;if(view.project(other.pivot,pt))consider(other,pointDistance(pt,projected+d));
            }
            forControlLinks(view,[&](const WorldHandle &other,const WorldHandle &,QPointF a,QPointF b){
                consider(other,controlLinkDistance(projected+d,a,b));
            });
            if(!snapId.isEmpty())return worldHandles.value(snapId).pivot-origin;
        }
        if((mods&Qt::ShiftModifier) && view.project(origin,projected))
            return traceSurface(origin,projected+d);
        auto scale=float(z/view.focal);
        return (view.r*float(d.x())-view.u*float(d.y()))*scale;
    }
    QPointF screenCenter,screenCursor;
    double rollAngle=0;
    QVector3D pivotPreview;
    bool movingPivot()const{return handle==ScreenGizmo::Pivot;}
    int inherited=0,skipped=0;
    static bool inherits(const WorldHandle &child,bool turn,const QSet<QString> &editable){
        // Mounted model bones publish studio parents. Other DAGs can have
        // intermediate nodes without a visible control, or per-axis locks.
        QString id=child.id;
        for(int depth=0;depth<256;++depth){
            auto h=worldHandles.constFind(id);
            if(h==worldHandles.cend())break;
            auto t=transforms.constFind(id);
            int mask=0;
            if(t!=transforms.cend())QtLockTarget(t->ref.dag,mask);
            if(h->parent.isEmpty() || (mask & (turn?2:1))){
                if(t==transforms.cend())break;
                const void *ancestors[256];
                int count=QtHandleParents(t->ref.dag,turn,ancestors,256);
                for(int i=0;i<count;++i)if(editable.contains(handleIds.value(ancestors[i])))return true;
                break;
            }
            id=h->parent;
            if(editable.contains(id))return true;
        }
        return false;
    }
    bool start(const HandleView &v,const WorldHandle &control,int part,QPointF at){
        rejection.clear();followers.clear();snapId.clear();tracing=surfaceHit=false;lastScreenDelta={};inherited=skipped=0;activeControl=control.id;
        if(part>=ScreenGizmo::Roll && part<=ScreenGizmo::Pivot){
            if(!v.project(control.rotationCenter(),screenCenter))return false;
            screenCursor=at;rollAngle=0;
            if(part==ScreenGizmo::Pivot){
                auto t=transforms.constFind(control.id);
                if(t==transforms.cend() || !t->ref.setPivot)return reject(QObject::tr("This control has no editable pivot."));
                h=control;view=v;press=at;frame=s.frame;handle=part;component=-1;
                pivotPreview=h.offset;rotation=false;lastDelta={};return true;
            }
        }
        rollAngle=0;
        if(!beginControl(v,control,part,at,false))return false;
        const auto &selected=rotation?tools3d.explicitTransforms:tools3d.explicitPositions;
        if(selected.size()<2 || !selected.contains(control.id))return true;
        QSet<QString> used{layer},editable{control.id};
        if(pairedTrack)used.insert(companion.layer);
        std::vector<HandleDrag> ready;
        auto ids=selected.values();std::sort(ids.begin(),ids.end());
        for(const auto &id:ids){
            if(id==control.id)continue;
            ++skipped;
            auto it=worldHandles.constFind(id);
            if(it==worldHandles.cend() || it->locked || suppressedControls.contains(id))continue;
            auto peer=*it;
            if(rotation && !local){
                bool ok=false;
                peer.offset=peer.worldBasis.inverted(&ok).mapVector(h.pivot-peer.pivot);
                if(!ok)continue;
            }
            HandleDrag follower;
            if(!follower.beginControl(v,peer,part,at,true) || used.contains(follower.layer) ||
               (follower.pairedTrack && used.contains(follower.companion.layer)))continue;
            used.insert(follower.layer);
            if(follower.pairedTrack)used.insert(follower.companion.layer);
            editable.insert(id);--skipped;
            ready.push_back(std::move(follower));
        }
        for(auto &peer:ready){
            if(!local && inherits(peer.h,rotation,editable)){++inherited;continue;}
            followers.push_back(std::move(peer));
        }
        if(!local && inherits(h,rotation,editable)){
            if(followers.empty()){handle=-1;return false;}
            // The clicked child still owns the mouse ray and pivot. Record
            // only roots so the evaluated child inherits the gesture once.
            auto root=std::move(followers.back());followers.pop_back();
            root.followers=std::move(followers);root.activeControl=control.id;
            root.inherited=inherited+1;root.skipped=skipped;
            root.h.pivot=h.pivot;root.axis=axis;root.firstRay=firstRay;
            root.screenCenter=screenCenter;root.screenCursor=screenCursor;
            root.projectedPivot=projectedPivot;root.ringRadius=ringRadius;root.ringHit=ringHit;
            root.planeA=planeA;root.planeB=planeB;
            *this=std::move(root);
        }
        return true;
    }
    bool beginControl(const HandleView &v,const WorldHandle &control,int part,QPointF at,bool follower){
        auto t=transforms.find(control.id);
        if(control.locked)return reject(QObject::tr("This transform is constrained or its parent has zero scale."));
        if(t==transforms.end() || !tools3d.history || !tools3d.timeline)return false;
        rotation=tools3d.rotate() || part==ScreenGizmo::Roll || part==ScreenGizmo::Free;
        parts=tools3d.channelParts(control.id);
        if(!(parts&(rotation?0x70:0x0e)))
            return reject(rotation?QObject::tr("Select a rotation component to rotate this control."):
                                   QObject::tr("Select a position component to move this control."));
        Motion *m=t->part(rotation);
        if(!m){
            if(t->blocked[rotation])return reject(rotation?QObject::tr("Rotation is driven by another operator."):QObject::tr("Position is driven by another operator."));
            int count=0;
            for(const auto &id:t->drivers[rotation]){
                auto channel=motions.constFind(id);
                if(channel!=motions.cend() && channel->active && channel->active(channel->log,s.frame))++count;
            }
            return reject(count>1?QObject::tr("Multiple clips drive this channel at the playhead. Select a frame with one active clip."):
                                  QObject::tr("Move the playhead inside the active channel clip."));
        }
        view=v;h=control;press=at;
        local=rotation && tools3d.localRotation;
        body=local && !tools3d.global();
        interpolate=tools3d.interpolateFalloff;
        if(local || (rotation && !(parts&0x0e)))h.offset={};
        else h.pivot=control.rotationCenter();
        axis=part>=3?v.f:handleAxis(h,part);
        if(!follower && (part<=3 || part>=GizmoShape::YZ)){
            if(!v.project(h.pivot,projectedPivot))return false;
            if(rotation){
                ringRadius=GizmoShape::scale(v,h.pivot);
                if(!(ringRadius>0))return false;
                firstRay=ringHit=GizmoShape::rotationHit(v,h.pivot,axis,ringRadius,part,at);
                if(firstRay.isNull())return false;
            }else if(GizmoShape::plane(part)){
                int i=part-GizmoShape::YZ;
                axis=handleAxis(h,i);
                planeA=handleAxis(h,(i+1)%3);planeB=handleAxis(h,(i+2)%3);
            }
        }
        frame=s.frame;undoIndex=tools3d.history->index();layer=m->id;
        lastAngle=0;lastDelta={};
        if(!prepareSamples(m,h.sample[rotation])){
            int bounds[6];
            if(m->animated && tools3d.timeline->mode==1 && !tools3d.timeline->motionSelection(bounds))
                return reject(QObject::tr("Move the time selection into this shot."));
            return reject(QObject::tr("Choose a shorter time selection inside the active channel clip."));
        }
        writeMode=m->animated && tools3d.timeline->mode==1?tools3d.timeline->writeMode:MotionStamp::Offset;
        pairedTrack=false;arms.clear();pivotRotations.clear();
        if(local && writeMode==MotionStamp::Transform)writeMode=MotionStamp::Offset;
        const bool pivot=rotation && !h.offset.isNull();
        if((parts&(rotation?0x0e:0x70)) &&
           (pivot || writeMode==MotionStamp::Overwrite || (rotation && writeMode==MotionStamp::Transform))){
            int mask=0;QtLockTarget(t->ref.dag,mask);
            auto other=t->part(!rotation);
            bool usable=other && mask!=1 && mask!=2 && other->animated==m->animated &&
                (!m->animated || other->log.clip==m->log.clip);
            if(!usable && pivot)return reject(QObject::tr("Rotating around an offset pivot needs matching position and rotation channels. Reset the pivot to rotate in place."));
            if(usable){
                companion.layer=other->id;companion.undoIndex=undoIndex;
                if(!companion.prepareSamples(other,h.sample[!rotation]))return reject(QObject::tr("The paired channel cannot be sampled over this time selection."));
                pairedTrack=true;
                if(rotation)preparePivot(m);
            }
        }
        handle=part;component=-1;return true;
    }
    void preparePivot(Motion *m){
        TransformGraph graph;graph.motion=m;graph.fallback=h.sample[1];
        // Paired logs need not have the same keys. Sample the original
        // orientation at each position tick before publishing any preview.
        if((parts&0x70)!=0x70){
            pivotRotations.reserve(companion.seed.size());
            for(const auto &k:companion.seed){
                auto pose=graph.sample(seed,k.tick);pose.tick=k.tick;
                pivotRotations.append(pose);
            }
        }
        if(writeMode==MotionStamp::Offset && pivotRotations.isEmpty()){
            for(const auto &k:companion.seed){
                auto q=TransformGraph::rotation(graph.sample(seed,k.tick)).normalized();
                arms<<q.rotatedVector(h.offset);
            }
        }else if(writeMode==MotionStamp::Overwrite){
            for(int side=0;side<2;++side)
                baseRotation[side]=TransformGraph::rotation(graph.sample(seed,companion.outer[side].tick)).normalized();
        }
    }
    bool collectReplay(Motion *m,Motion *pos,QStringList &layers,QVector<FloatReplay> &ops){
        if(!m->animated || !tools3d.timeline || tools3d.timeline->mode!=1)return false;
        QStringList ids;ids<<m->id;
        if(pos)ids<<pos->id;
        layers+=ids;
        // Capture the last valid local-space gesture only. Re-evaluate both
        // logs, including pivot compensation, on every replay.
        const auto target=m->target;
        const auto headPos=h.sample[0],headRot=h.sample[1];
        const auto delta=lastDelta,offset=h.offset;
        const int mode=writeMode;
        const float angle=lastAngle;
        const bool turn=rotation;
        const int head=frame;
        const bool chord=interpolate;
        const int capturedParts=parts;
        ops.append(
            [ids,target,headPos,headRot,delta,offset,angle,turn,head,mode,chord,capturedParts](const int *bounds,int &budget){
                if(!bounds)return true;
                auto channel=motions.find(ids.first());
                if(channel==motions.end() || !channel->animated || channel->rotation!=turn || channel->target!=target)return false;
                HandleDrag edit;edit.parts=capturedParts;edit.rotation=turn;edit.writeMode=mode;edit.interpolate=chord;
                edit.h.sample[0]=headPos;edit.h.sample[1]=headRot;edit.h.offset=offset;
                if(!edit.prepareTrack(&channel.value(),PoseKey{},bounds,head,budget))return false;
                if(!edit.weighted)return true;
                Motion *paired=nullptr;
                if(ids.size()==2){
                    auto p=motions.find(ids.last());
                    if(p==motions.end() || !p->animated || p->rotation==turn || p->target!=target || p->log.clip!=channel->log.clip)return false;
                    paired=&p.value();
                    if(!edit.companion.prepareTrack(paired,PoseKey{},bounds,head,budget))return false;
                    if(!edit.companion.weighted)return true;
                    edit.pairedTrack=true;
                    if(turn)edit.preparePivot(&channel.value());
                }
                if(!edit.render(delta,angle,true))return false;
                // Reuse the normal command's generated-sample and per-axis
                // masks without adding individual channels to the undo stack.
                auto apply=[&](HandleTrack &track,Motion *m){
                    if(track.preview!=track.before){
                        std::unique_ptr<TransformCommand> cmd(track.command(m,track.preview,capturedParts));
                        cmd->redo();
                    }
                };
                apply(edit,&channel.value());
                if(paired)apply(edit.companion,paired);
                return true;
            });
        return true;
    }
    void finish(bool commit){
        if(!active())return;
        if(handle==ScreenGizmo::Move || movingPivot())QtEndSurfaceTrace();
        if(movingPivot()){
            if(commit && frame==s.frame && activeControl==tools3d.selected && pivotPreview!=h.offset)
                ScreenGizmo::setPivot(activeControl,pivotPreview);
            if(pivotPreview!=h.offset)++s.revision;
            handle=-1;return;
        }
        handle=-1;
        QVector<HandleDrag*> group{this};
        for(auto &peer:followers)group.append(&peer);
        bool keep=commit && frame==s.frame,changed=false;
        bool canFloat=true;QStringList layers;QVector<FloatReplay> ops;
        for(auto edit:group){
            auto m=edit->current();
            auto pos=edit->pairedTrack?edit->companion.current():nullptr;
            if(!m || (edit->pairedTrack && !pos))keep=false;
            if(m)m->apply(edit->before);
            if(pos)pos->apply(edit->companion.before);
            changed|=edit->before!=edit->preview || (pos && edit->companion.before!=edit->companion.preview);
            if(keep && canFloat)canFloat=edit->collectReplay(m,pos,layers,ops);
        }
        if(keep && changed){
            auto title=rotation?QObject::tr("Rotate"):QObject::tr("Move");
            if(rotation && !h.offset.isNull())title=QObject::tr("Rotate Around Pivot");
            bool floated=canFloat && floatingPush(*tools3d.history,nextGesture(),title,layers,
                [ops](const int *bounds,int &budget){
                    for(const auto &op:ops)if(!op(bounds,budget))return false;
                    return true;
                });
            if(!floated){
                bool macro=pairedTrack || !followers.empty();
                if(macro)tools3d.history->beginMacro(title);
                for(auto edit:group){
                    auto push=[edit](HandleTrack &track){
                        if(track.before!=track.preview)tools3d.history->push(track.command(
                            &motions[track.layer],track.preview,edit->parts));
                    };
                    push(*edit);if(edit->pairedTrack)push(edit->companion);
                }
                if(macro)tools3d.history->endMacro();
            }
        }
        followers.clear();
        pairedTrack=false;arms.clear();pivotRotations.clear();companion=HandleTrack();
        seed.clear();before.clear();preview.clear();weights.clear();seedMask.clear();
    }
    void move(QPointF at,Qt::KeyboardModifiers mods){
        if(movingPivot()){
            if(frame!=s.frame || activeControl!=tools3d.selected){finish(false);return;}
            auto d=at-press;bool ok=false;
            lastDelta=lastScreenDelta=screenTranslation(d,mods);
            auto localOffset=h.worldBasis.inverted(&ok).mapVector(lastDelta);
            if(ok && pivotPreview!=h.offset+localOffset){pivotPreview=h.offset+localOffset;++s.revision;}
            return;
        }
        auto m=current();
        if(!m || s.frame!=frame || tools3d.selected!=activeControl){finish(false);return;}
        float amount=0;QVector3D delta,worldDelta;
        QPointF d=at-press;
        if(rotation){
            // GetNormalizedMouse (transformmanipulator.cpp:2001-2009) scales the
            // cursor's offset from the press by sfm_txformsensitivity. Its .25
            // default keeps the x64 ring-tracking rate.
            const float sensitivity=QtTxformSensitivity()/.25f;
            if(sensitivity!=1.f)at=press+(at-press)*sensitivity;
            if(handle==ScreenGizmo::Roll){
                auto a=screenCursor-screenCenter,b=at-screenCenter;
                if(std::hypot(b.x(),b.y())<1)return;
                rollAngle+=std::atan2(a.x()*b.y()-a.y()*b.x(),a.x()*b.x()+a.y()*b.y())*57.295779513;
                screenCursor=at;amount=float(rollAngle);
            }else if(handle==ScreenGizmo::Free){
                screenCursor=at;
                auto a=ScreenGizmo::ball(view,press-screenCenter),b=ScreenGizmo::ball(view,at-screenCenter);
                auto cross=QVector3D::crossProduct(a,b);
                amount=57.29578f*std::atan2(cross.length(),HandleView::dot(a,b));
                if(cross.lengthSquared()>1.e-12f)axis=cross.normalized();
            }else{
                auto hit=GizmoShape::rotationHit(view,h.pivot,axis,ringRadius,handle,at);
                if(hit.isNull())return;
                ringHit=hit;
                auto a=firstRay.normalized(),b=hit.normalized();
                if(handle==3){
                    a=(a-axis*HandleView::dot(a,axis)).normalized();
                    b=(b-axis*HandleView::dot(b,axis)).normalized();
                }
                auto cross=QVector3D::crossProduct(a,b);
                float angle=57.29578f*std::atan2(cross.length(),HandleView::dot(a,b));
                if(handle==GizmoShape::Sphere){
                    if(cross.lengthSquared()>1.e-12f)axis=cross.normalized();
                    amount=angle;
                }else{
                    if(HandleView::dot(cross,axis)<0)angle=-angle;
                    rollAngle+=std::remainder(double(angle)-rollAngle,360.);
                    amount=float(rollAngle);
                }
            }
            if(mods&Qt::ShiftModifier)amount*=.1f;
            if(mods&Qt::ControlModifier){
            const float step=qBound(1.f,gOptions.rotateSnapDegrees,90.f);
            amount=qRound(amount/step)*step;
        }
            delta=h.inverse.mapVector(axis).normalized();
        }else{
            if(handle==3){
                delta=lastScreenDelta=screenTranslation(d,mods);
            }else{
                // 0x2598c0 subtracts the press offset so the cursor ray
                // passes through the pivot at the start of the gesture.
                bool planar=GizmoShape::plane(handle);
                auto toward=view.eye-h.pivot;
                auto normal=planar?axis:QVector3D::crossProduct(QVector3D::crossProduct(toward,axis),axis).normalized();
                auto dir=view.ray(projectedPivot+d);
                float denom=HandleView::dot(normal,dir);
                if(qAbs(denom)<.001f)return;
                float t=-HandleView::dot(normal,toward)/denom;
                if(!qIsFinite(t) || t<0)return;
                auto offset=toward+dir*t;
                auto componentDelta=[&](QVector3D basis){
                    float value=HandleView::dot(offset,basis);
                    if(mods&Qt::ShiftModifier)value*=.1f;
                    if(mods&Qt::ControlModifier)value=std::round(value);
                    return basis*value;
                };
                delta=d.isNull()?QVector3D():planar?componentDelta(planeA)+componentDelta(planeB):componentDelta(axis);
            }
            worldDelta=delta;
            if(!h.positionWorld)delta=h.inverse.mapVector(worldDelta);
            for(int i=0;i<3;++i)if(!(parts&(2<<i)))delta[i]=0;
        }
        bool changed=rotation?fabs(amount)>.00001:delta.lengthSquared()>1.e-12f;
        component=-1;
        if(changed){
            float x=qAbs(delta.x()),y=qAbs(delta.y()),z=qAbs(delta.z());
            if(rotation){
                auto k=h.sample[1];float start[3],end[3];
                TransformGraph::angles(k,start);
                TransformGraph::store(k,QQuaternion::fromAxisAndAngle(delta,amount)*TransformGraph::rotation(k));
                TransformGraph::angles(k,end);
                x=fabs(std::remainder(end[0]-start[0],360.f));
                y=fabs(std::remainder(end[1]-start[1],360.f));
                z=fabs(std::remainder(end[2]-start[2],360.f));
            }
            int base=rotation?3:0;
            const float magnitude[]={x,y,z};
            for(int i=0;i<3;++i)if((parts&(2<<(base+i))) &&
                (component<0 || magnitude[i]>=magnitude[component-base]))component=base+i;
        }
        auto pos=pairedTrack?companion.current():nullptr;
        if(pairedTrack && !pos){finish(false);return;}
        if(!render(delta,amount,changed)){finish(false);return;}
        lastDelta=delta;lastAngle=amount;
        if(pos)pos->apply(companion.preview);
        m->apply(preview);
        for(auto &peer:followers){
            auto channel=peer.current();
            auto other=peer.pairedTrack?peer.companion.current():nullptr;
            if(!channel || (peer.pairedTrack && !other)){finish(false);return;}
            // CIFMTransformManipulator::ApplyRotationToContext uses body
            // axes from the primary selection only in local rotation mode.
            auto direction=axis;
            if(body)direction=peer.h.worldBasis.mapVector(h.worldBasis.inverted().mapVector(axis));
            auto relative=rotation?peer.h.inverse.mapVector(direction).normalized():
                peer.h.positionWorld?worldDelta:peer.h.inverse.mapVector(worldDelta);
            if(!rotation)for(int i=0;i<3;++i)if(!(peer.parts&(2<<i)))relative[i]=0;
            const bool peerChanged=rotation?changed:relative.lengthSquared()>1.e-12f;
            if(!peer.render(relative,amount,peerChanged)){finish(false);return;}
            peer.lastDelta=relative;peer.lastAngle=amount;
            if(other)other->apply(peer.companion.preview);
            channel->apply(peer.preview);
        }
    }
    bool render(const QVector3D &delta,float amount,bool changed){
        using namespace MotionStamp;
        const QVector3D head=point(h.sample[0]);
        const auto orientation=TransformGraph::rotation(h.sample[1]).normalized();
        const auto pivot=head+orientation.rotatedVector(h.offset);
        const auto fullTurn=QQuaternion::fromAxisAndAngle(delta,amount);
        auto rotated=[&](const PoseKey &base,float weight){
            auto q=TransformGraph::rotation(base);
            auto edge=writeMode==Overwrite?TransformGraph::rotation(edgeAt(base.tick)):q;
            auto target=writeMode==Overwrite?orientation:q;
            auto result=interpolate?blend(edge,fullTurn*target,weight):
                (QQuaternion::fromAxisAndAngle(delta,amount*weight)*
                 (writeMode==Overwrite?blend(edge,orientation,weight):q)).normalized();
            auto key=base;
            TransformGraph::store(key,result);
            maskTransform(key,base,true,parts);
            return key;
        };
        Samples next=changed?seed:before;
        if(changed)for(int i=0;i<next.size();++i){
            const float w=weights[i];if(!w)continue;
            auto &k=next[i];
            if(rotation)k=rotated(seed.at(i),w);
            else{
                store(k,writeMode==Overwrite?blend(point(edgeAt(k.tick)),head+delta,w):point(k)+delta*w);
                maskTransform(k,seed.at(i),false,parts);
            }
            for(float x:k.v)if(!qIsFinite(x) || fabs(x)>1.e7)return false;
        }
        if(pairedTrack){
            auto other=changed?companion.seed:companion.before;
            if(changed)for(int i=0;i<other.size();++i){
                const float w=companion.weights[i];if(!w)continue;
                auto &k=other[i];
                if(!rotation){
                    TransformGraph::store(k,blend(TransformGraph::rotation(companion.edgeAt(k.tick)),orientation,w));
                }else if(!pivotRotations.isEmpty()){
                    // A masked turn is generally not the mouse quaternion.
                    // Preserve the authored arc or the straight falloff chord
                    // using the same constrained orientation as the rotation log.
                    const auto &source=pivotRotations.at(i);
                    auto initial=TransformGraph::rotation(source).normalized();
                    auto finalRotation=TransformGraph::rotation(rotated(source,interpolate?1.f:w)).normalized();
                    auto base=point(k);
                    QVector3D target;
                    if(writeMode==Overwrite){
                        base=point(companion.edgeAt(k.tick));
                        auto edge=baseRotation[k.tick<companion.holdStart?0:1];
                        auto center=interpolate?pivot:blend(base+edge.rotatedVector(h.offset),pivot,w);
                        target=center-finalRotation.rotatedVector(h.offset);
                    }else if(writeMode==Transform){
                        auto turn=finalRotation*initial.conjugated();
                        target=pivot+turn.rotatedVector(base-pivot);
                    }else{
                        target=base+initial.rotatedVector(h.offset)-finalRotation.rotatedVector(h.offset);
                    }
                    store(k,interpolate?blend(base,target,w):target);
                }else{
                    const auto turn=QQuaternion::fromAxisAndAngle(delta,amount*w);
                    // CLogFalloffBlend::StampKey, dmelog.cpp 5819. Interpolate
                    // the result instead of scaling the manipulation angle.
                    if(interpolate){
                        auto base=point(k);
                        QVector3D target;
                        if(writeMode==Transform)target=pivot+fullTurn.rotatedVector(base-pivot);
                        else if(writeMode==Overwrite){
                            base=point(companion.edgeAt(k.tick));
                            target=pivot-(fullTurn*orientation).rotatedVector(h.offset);
                        }else target=base+arms[i]-fullTurn.rotatedVector(arms[i]);
                        store(k,blend(base,target,w));
                    }else if(writeMode==Transform){
                        store(k,pivot+turn.rotatedVector(point(k)-pivot));
                    }else if(writeMode==Overwrite){
                        const auto &edge=companion.edgeAt(k.tick);
                        const auto base=baseRotation[k.tick<companion.holdStart?0:1];
                        auto center=blend(point(edge)+base.rotatedVector(h.offset),pivot,w);
                        store(k,center-(turn*blend(base,orientation,w)).rotatedVector(h.offset));
                    }else{
                        store(k,point(k)+arms[i]-turn.rotatedVector(arms[i]));
                    }
                }
                maskTransform(k,companion.seed.at(i),!rotation,parts);
                for(float x:k.v)if(!qIsFinite(x) || fabs(x)>1.e7)return false;
            }
            companion.preview=other==companion.seed?companion.before:other;
        }
        preview=next==seed?before:next;return true;
    }
};

class HandleButton:public QToolButton {
public:
    int mode;
    bool doubleClicked=false;
    HandleButton(int tool,const QString &tip):mode(tool){
        setAutoRaise(true);setCheckable(true);setToolTip(tip);
        setFixedSize(32,32);setIconSize(QSize(32,32));setFocusPolicy(Qt::NoFocus);
    }
    void refresh(){
        const char *names[]={"select","move","move","rotate","rotate","screen"};
        bool alternate=(mode==ViewTools::Move || mode==ViewTools::Rotate) && tools3d.mode==mode+1;
        setChecked(tools3d.mode==mode || alternate);
        auto name=QString("manipulator_")+names[mode];
        auto pix=::icon(name+(alternate?"_global":isChecked()?"_activated":""));
        if(pix.isNull())pix=::icon(name);
        setIcon(pix);
    }
    void mouseDoubleClickEvent(QMouseEvent *e){
        if(e->button()==Qt::LeftButton){doubleClicked=true;click();doubleClicked=false;}
    }
};
