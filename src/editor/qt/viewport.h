#include <array>

// A separate editor camera shared by both viewports. The authored DmeCamera
// is read after channel evaluation. Scene gestures preview a separate pose until release.
static CameraPose scenePose={},workPose={};
static bool hasWork=false;
// Session view overlays, toggled from the viewport menus (retail "Display" items).
static bool showShotIdOverlay=false,showCameraFrustum=true,showFocalPlane=false;
#include "handles.inl"
// CQViewportArea::DrawMapLoadState (0x1a3e80) shows the document's map state,
// else its warning text. CMovieDoc::UpdateActiveLights (moviedoc_lights_r7.cpp:46-82)
// sets that warning when more than MAX_SHADOWED_LIGHTS (8) lights cast shadows.
int QtMapLoadState(const char *desired);
namespace EngineNotices {static void levelReady();}
static QString viewportStateText(bool &mapReady){
    mapReady=false;
    if(!s.film)return QStringLiteral("NO SESSION");
    // A shot's level: keep the old frame up and say what is loading.
    const auto &gate=SessionMaps::gate;
    if(gate.phase==SessionMaps::Gate::Load)
        return QObject::tr("LOADING %1...  %2 s").arg(gate.level).arg(gate.since.elapsed()/1000);
    int state=2;
    if(!SessionMaps::reloadRequested){
        const QByteArray map=SessionMaps::live().toLocal8Bit();
        state=QtMapLoadState(map.constData());
        if(state<0)state=SessionMaps::levelLoaded?0:1;
    }
    switch(state){
        case 1:return QStringLiteral("NO MAP LOADED!");
        case 2:return QStringLiteral("LOADING MAP...");
        case 3:return QStringLiteral("WRONG MAP LOADED!");
    }
    mapReady=true;
    const QString shot=s.uid(s.shotId);
    int shadowed=0;
    for(const auto &l:lights)if(l.shot==shot && l.state.shadows && l.state.visible)++shadowed;
    if(shadowed>8)return QStringLiteral("Too many shadowed lights! (%1 > %2)").arg(shadowed).arg(8);
    return {};
}
static CameraPose sceneCameraPose(){
    auto pose=scenePose;
    pose.fov=s.get(lensKey("fov"),pose.fov);
    return pose;
}

// Convert the authored 4:3 horizontal FOV to the vertical half-angle tangent.
static float frustumVerticalTangent(float fov){return .75f*tan(fov*.008726646259971648);}

// Scene camera clipping planes and the frustum test, shared by the frustum
// overlay and the "outside camera frustum" selections.
static float frustumPlane(QByteArray name,float fallback){
    auto group=cameraGroups.constFind(s.uid(s.shotId));
    if(group==cameraGroups.constEnd() || group->selected.isEmpty())return fallback;
    int handle=group->cameras.value(group->selected).handle;
    if(handle==-1)return fallback;
    FieldKey key={{},name};FieldChange field;
    if(!fieldRead(handle,key,field) || field.type!=3)return fallback;
    float value=fieldText(field).toFloat();
    return value>0 && value<100000?value:fallback;
}
// The stereo rays may use a zero eye separation, which frustumPlane rejects.
static float frustumEyeSeparation(){
    const float marker=-1.f,value=frustumPlane("eyeSeparation",marker);
    if(value!=marker)return value;
    auto group=cameraGroups.constFind(s.uid(s.shotId));
    if(group==cameraGroups.constEnd() || group->selected.isEmpty())return LiveCamera::EyeSeparation;
    int handle=group->cameras.value(group->selected).handle;
    FieldKey key={{},"eyeSeparation"};FieldChange field;
    if(handle!=-1 && fieldRead(handle,key,field) && field.type==3 && fieldText(field).toFloat()==0.f)return 0.f;
    return LiveCamera::EyeSeparation;
}
bool QtDrawStereoFrustum();
int QtPlotPointTriangle();
// The triangle the last QtSurfaceTrace hit on a puppet (nine floats), and
// each skinned triangle of a traced puppet, for sfm_showplotpointtriangle.
bool QtSurfaceTraceTriangle(float *corners);
void QtSurfaceTriangles(int model,void *ctx,void (*send)(void*,const float *corners,int count));
// Retail 0x276010 rejects a world AABB only if all eight corners
// lie behind the same plane. Test the most positive corner per plane.
static bool outsideCameraFrustum(const FrustumObject &box,const CameraPose &pose,float aspect,float nearZ,float farZ){
    if(!(pose.fov>0 && pose.fov<180 && aspect>0 && nearZ>0 && farZ>nearZ))return false;
    for(int i=0;i<3;++i)if(!qIsFinite(box.mins[i]) || !qIsFinite(box.maxs[i]) || box.mins[i]>box.maxs[i])return false;
    QVector3D forward,right,up;cameraBasis(pose,forward,right,up);
    const QVector3D eye(pose.x,pose.y,pose.z);
    const float y=frustumVerticalTangent(pose.fov),x=y*aspect;
    auto behind=[&](QVector3D normal,double offset=0.){
        double distance=offset;
        for(int i=0;i<3;++i){
            const double edge=normal[i]>=0?box.maxs[i]:box.mins[i];
            distance+=(edge-double(eye[i]))*normal[i];
        }
        return qIsFinite(distance) && distance<-.001;
    };
    return behind(forward,-nearZ) || behind(-forward,farZ) ||
           behind(forward*x+right) || behind(forward*x-right) ||
           behind(forward*y+up) || behind(forward*y-up);
}
class Viewport:public QWidget {
    Q_OBJECT
    QPointer<QSlider> focalSlider;
    QString focalCamera;
    QPoint pressGlobal,anchor;
    int previewAnchor=-1,previewX=0;
    Qt::MouseButton previewButton=Qt::NoButton;
    void endScrub(bool commit=false,bool shift=false,bool restore=true){
        if(previewAnchor<0)return;
        endRelativeMotion(restore);previewAnchor=-1;previewButton=Qt::NoButton;
        if(strip)strip->endViewPreview(commit,shift);
        unsetCursor();update();
    }
    QTimer lensReadout;
    QAction *lensAction;
    QMenu *lensPresets;
    // SetCameraTransform 0x1a2cc0. Keep the evaluated camera and the
    // shared Work Camera untouched while the native override draws a drag.
    CameraPose draft={},initial={};
    QString draftTarget,draftLight,invalidManipulation;
    bool explainedDrag=false;
    void explainDrag(QPoint pos){
        if(invalidManipulation.isEmpty() || explainedDrag)return;
        QPoint delta=mapToGlobal(pos)-pressGlobal;
        if(qMax(qAbs(delta.x()),qAbs(delta.y()))<=50)return;
        explainedDrag=true;
        QToolTip::showText(mapToGlobal(pos),tr("Invalid Manipulation")+"\n"+invalidManipulation,this);
    }
    int draftFrame=-1,draftShot=-1,draftLightHandle=-1;
    bool drafting()const{return draftFrame>=0;}
    CameraPose &navigationPose(){return drafting()?draft:workPose;}
    bool sameTarget()const{
        return s.frame==draftFrame && s.shotId==draftShot && lightId==draftLight &&
               (draftLight.isEmpty()?shotCamera.value(s.shotId)==draftTarget:
                lights.contains(draftLight) && lights.value(draftLight).handle==draftLightHandle);
    }
    void finishSceneDrag(bool commit){
        if(!drafting())return;
        bool apply=commit && sameTarget();
        draftFrame=-1;held.clear();fly=Fly{};lensReadout.stop();
        ++s.revision;update();
        if(apply && sceneEdit)sceneEdit(initial,draft,true);
    }
    void setNavigationFov(float value){
        if(!available() || (!drafting() && (!useWork || !hasWork)))return;
        auto &pose=navigationPose();
        if(drafting() && !draftLight.isEmpty() && draftVertical>0 && draftVertical<180){
            // Limit the change by the tighter cone axis.
            float low=qMin(1.f,qMin(initial.fov,draftVertical)),high=qMax(179.f,qMax(initial.fov,draftVertical));
            pose.fov=qBound(qMax(low,initial.fov+(low-draftVertical)),value,qMin(high,initial.fov+(high-draftVertical)));
        }else pose.fov=qBound(1.f,value,179.f);
        if(orbitGesture && navigating)orbit.scale=pose.fov;
        lensReadout.start(1100);update();++s.revision;
    }
    bool navigating=false,orbitGesture=false;
    // Retail BeginOrbit uses the depth of the manipulator along the
    // view axis. The orbit target is independent of the lens focus plane.
    struct Orbit {
        QVector3D target;
        float distance=100,scale=60;
        void begin(const CameraPose &pose){
            QVector3D f,r,u;cameraBasis(pose,f,r,u);
            QVector3D eye(pose.x,pose.y,pose.z);
            scale=pose.fov;distance=100;
            auto h=worldHandles.constFind(tools3d.selected);
            if(tools3d.frame==s.frame && h!=worldHandles.cend()){
                auto pivot=tools3d.rotate() && !tools3d.localRotation?h->rotationCenter():h->pivot;
                float depth=QVector3D::dotProduct(f,pivot-eye);
                if(qIsFinite(depth))distance=depth;
            }
            target=eye+f*distance;
        }
        bool drag(CameraPose &pose,QPoint d,Qt::MouseButtons buttons){
            float orbit,pan;QtOrbitSpeeds(orbit,pan);
            if(!qIsFinite(orbit) || !qIsFinite(pan))return false;
            QVector3D f,r,u;cameraBasis(pose,f,r,u);
            auto next=pose;
            auto point=target;
            float depth=distance;
            if(buttons==Qt::LeftButton){
                const float pitchSign=gOptions.invertPitch?-1.f:1.f;
                const float yawSign=gOptions.invertYaw?-1.f:1.f;
                next.pitch=qBound(-89.f,pose.pitch+pitchSign*d.y()*orbit,89.f);
                next.yaw=std::remainder(pose.yaw-yawSign*d.x()*orbit,360.f);
                cameraBasis(next,f,r,u);
            }else if(buttons==Qt::MiddleButton){
                point+=(u*d.y()-r*d.x())*(distance*.01f*pan*scale/60.f);
            }else if(buttons==Qt::RightButton || buttons==(Qt::LeftButton|Qt::MiddleButton)){
                depth-=(d.x()-d.y())*(pan*10.f);
            }else return false;
            auto eye=point-f*depth;
            if(!qIsFinite(eye.x()) || !qIsFinite(eye.y()) || !qIsFinite(eye.z()))return false;
            target=point;distance=depth;
            next.x=eye.x();next.y=eye.y();next.z=eye.z();pose=next;
            return true;
        }
    } orbit;
    Qt::MouseButton button=Qt::NoButton;
    QSet<int> held;
    // R is also the roll-drag modifier. A tap without a drag selects the
    // Screen tool on release while that retail action is still bound to R.
    bool rollUsed=false;
    // UpdateCursor 0x1a2650 with the vpa_ctor sfm_select_add/remove/toggle
    // cursors (hot spot 0,0): Ctrl with Alt+Shift, Alt or Shift shows the pick mode.
    bool pickCursorShown=false;
    void pickCursor(Qt::KeyboardModifiers mods,bool inside=false){
        if(monitorOnly)return;
        if(!pickingControls() && (button!=Qt::NoButton || dragging() || previewAnchor>=0 || !(inside || underMouse())))return;
        const int mode=(mods&Qt::ControlModifier)?pickMode(mods):0;
        if(mode){
            static const QCursor cursors[]={
                QCursor(QPixmap("tools:images/cursors/sfm_select_add.png"),0,0),
                QCursor(QPixmap("tools:images/cursors/sfm_select_remove.png"),0,0),
                QCursor(QPixmap("tools:images/cursors/sfm_select_toggle.png"),0,0)};
            const QCursor &c=cursors[mode-1];
            if(c.pixmap().isNull())setCursor(pickingControls()?Qt::CrossCursor:Qt::ArrowCursor);
            else setCursor(c);
            pickCursorShown=true;return;
        }
        if(!pickCursorShown && !pickingControls())return;
        pickCursorShown=false;
        if(pickingControls())setCursor(Qt::CrossCursor);
        else if(hot>=0)setCursor(Qt::OpenHandCursor);
        else if(!hover.isEmpty())setCursor(Qt::PointingHandCursor);
        else unsetCursor();
    }
    static Qt::KeyboardModifiers keyModifiers(QKeyEvent *e,bool down){
        auto mods=e->modifiers();
        if(e->key()==Qt::Key_Shift)mods.setFlag(Qt::ShiftModifier,down);
        else if(e->key()==Qt::Key_Control)mods.setFlag(Qt::ControlModifier,down);
        else if(e->key()==Qt::Key_Alt)mods.setFlag(Qt::AltModifier,down);
        return mods;
    }
    // ShowPickedInElementViewer 0x1a93f0 / PickElement 0x1a8df0: outside the
    // Motion and Graph editors a Ctrl-click inspects the game model whose root
    // projects nearest the click. The handle of a model's lowest bone stands for its root.
    int modelAt(QPoint pos)const{
        if(!hasHandles())return -1;
        auto view=projection();
        QHash<int,QPair<int,QPointF>> roots;
        for(const auto &h:worldHandles){
            auto t=transforms.constFind(h.id);
            // Only game models (kind 0 origin, 1 joint): lights, cameras, particles and rig handles never compete.
            if(h.kind>1 || t==transforms.cend() || t->shot!=s.shotId || t->model==-1 || t->bone<-1 || suppressedControls.contains(h.id))continue;
            QPointF p;if(!view.project(h.pivot,p))continue;
            auto r=roots.find(t->model);
            const int rank=t->bone<0?INT_MAX:t->bone;
            if(r==roots.end())roots.insert(t->model,qMakePair(rank,p));
            else if(rank<r->first)*r=qMakePair(rank,p);
        }
        int best=-1;double distance=0;
        for(auto r=roots.cbegin();r!=roots.cend();++r){
            const QPointF d=r->second-QPointF(pos);
            const double length=d.x()*d.x()+d.y()*d.y();
            if(best==-1 || length<distance){best=r.key();distance=length;}
        }
        return best;
    }
public:
    inline static QAction *screenToolAction=nullptr;
private:
    // FlyCamera 0x1a2df0, Move 0x25c100 and Rotate 0x258f60.
    // The final two axes retain the x64 world-up and world-down bindings.
    struct Fly {
        float velocity[8]={};
        bool coasting=false;
        QVector3D move(const CameraPose &pose,const QSet<int> &keys,Qt::KeyboardModifiers mods,float dt){
            const int codes[]={Qt::Key_W,Qt::Key_A,Qt::Key_S,Qt::Key_D,Qt::Key_Z,Qt::Key_X,Qt::Key_E,Qt::Key_Q};
            dt=qBound(0.f,dt,.1f);
            float amount[8];
            coasting=false;
            for(int i=0;i<8;++i){
                auto &v=velocity[i];
                v=keys.contains(codes[i])?qMin(1.f,v+dt):qMax(0.f,v-5.f*dt);
                amount[i]=v*v*(3.f-2.f*v);
                coasting|=v>0;
            }
            float speed,rotate;QtFlySpeeds(speed,rotate);
            float step=dt*speed*2.f;
            if(mods&Qt::ControlModifier)step*=.1f;
            if(mods&Qt::ShiftModifier)step*=10.f;
            QVector3D f,r,u;cameraBasis(pose,f,r,u);
            auto delta=f*((amount[0]-amount[2])*step*2.f)+
                (r*(amount[3]-amount[1])+u*(amount[4]-amount[5]))*(step*pose.fov/60.f)+
                QVector3D(0,0,(amount[6]-amount[7])*step);
            if(!qIsFinite(delta.lengthSquared()))return {};
            return delta;
        }
        void rotate(CameraPose &pose,QPoint d,bool roll)const{
            float move,speed;QtFlySpeeds(move,speed);
            float scale=speed*pose.fov/60.f;
            if(!qIsFinite(d.x()*scale) || !qIsFinite(d.y()*scale) || !qIsFinite(d.x()*speed))return;
            pose.pitch=qBound(-89.f,pose.pitch+(gOptions.invertPitch?-1.f:1.f)*d.y()*scale,89.f);
            if(roll)pose.roll=qBound(-179.f,pose.roll+d.x()*speed,179.f);
            else{
                pose.yaw=std::remainder(pose.yaw-(gOptions.invertYaw?-1.f:1.f)*d.x()*scale,360.f);
                if(pose.yaw<=-180.f)pose.yaw+=360.f;
            }
        }
    } fly;
    static bool flyKey(int key){
        return key==Qt::Key_W || key==Qt::Key_S || key==Qt::Key_A || key==Qt::Key_D ||
               key==Qt::Key_Z || key==Qt::Key_X || key==Qt::Key_Q || key==Qt::Key_E || key==Qt::Key_R;
    }
    QElapsedTimer clock;
    QAction *toggle,*copy;
    bool thirds=false,safe=false;
    void basis(QVector3D &forward,QVector3D &right,QVector3D &up){
        cameraBasis(navigationPose(),forward,right,up);
    }
#include "transform_path.inl"
#include "viewport_lasso.inl"
#include "viewport_cycle.inl"
#include "handle_view.inl"
#include "picker_overlay.inl"
    void paintFocalPlane(QPainter &p,const HandleView &view,float focus)const{
        if(!qIsFinite(focus) || focus<=0 || !view.focal)return;
        // The plane faces the active camera, so its projected square is centered.
        // The large faint plane and the compact center marker use retail sizes.
        p.save();
        p.setClipRect(view.area);
        auto square=[&](double radius){
            return QRectF(view.center-QPointF(radius,radius),QSizeF(2*radius,2*radius));
        };
        p.fillRect(square(10000*view.focal/(focus+.02)).intersected(QRectF(view.area)),QColor(245,173,255,20));
        p.fillRect(square(12*view.focal/focus).intersected(QRectF(view.area)),QColor(245,173,255,50));
        const double radius=12*view.focal/qMax(.02,focus-.02);
        const QPointF x(qMin(radius,view.area.width()/2.),0),y(0,qMin(radius,view.area.height()/2.));
        p.setPen(Qt::black);
        p.drawLine(view.center-x,view.center+x);
        p.drawLine(view.center-y,view.center+y);
        p.restore();
    }
    void paintCameraFrustum(QPainter &p,const HandleView &view)const{
        const auto pose=sceneCameraPose();
        if(!(pose.fov>0 && pose.fov<180) || !view.focal)return;
        QVector3D forward,right,up;
        cameraBasis(pose,forward,right,up);
        const QVector3D eye(pose.x,pose.y,pose.z);
        const float nearZ=frustumPlane("znear",3.f),farZ=frustumPlane("zfar",16384.f*1.7320508f);
        const float tV=frustumVerticalTangent(pose.fov),tH=tV*cameraAspect();
        auto corners=[&](float depth){
            const QVector3D center=eye+forward*depth,x=right*(tH*depth),y=up*(tV*depth);
            return std::array<QVector3D,4>{center+x+y,center-x+y,center-x-y,center+x-y};
        };
        auto line=[&](QVector3D a,QVector3D b){
            float da=HandleView::dot(a-view.eye,view.f),db=HandleView::dot(b-view.eye,view.f);
            const float minDepth=.25f;
            if(da<minDepth && db<minDepth)return;
            if(da<minDepth)a+=(b-a)*((minDepth-da)/(db-da));
            else if(db<minDepth)b+=(a-b)*((minDepth-db)/(da-db));
            QPointF from,to;
            if(view.project(a,from) && view.project(b,to))p.drawLine(from,to);
        };
        auto plane=[&](const std::array<QVector3D,4> &points,const QColor &color){
            p.setPen(color);
            for(int i=0;i<4;++i)line(points[i],points[(i+1)%4]);
        };
        const auto farCorners=corners(farZ);
        p.save();p.setClipRect(view.area);p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::white);
        for(const auto &corner:farCorners)line(eye,corner);
        plane(corners(nearZ),QColor(168,217,243));
        plane(farCorners,QColor(207,255,182));
        if(pose.focus>nearZ && pose.focus<farZ)plane(corners(pose.focus),QColor(250,192,206));
        // sfm_drawstereofrustrum (ifm.dll 0x10279f94 tests it before any orange
        // line) outlines the zero parallax plane and adds a ray from each eye
        // through its corners, scaled to the far clip distance.
        if(QtDrawStereoFrustum()){
            const auto parallax=corners(frustumPlane("zeroParallaxDistance",LiveCamera::ZeroParallaxDistance));
            plane(parallax,QColor(248,205,131));
            const QVector3D half=right*(.5f*frustumEyeSeparation());
            auto rays=[&](const QVector3D &from,const QColor &color){
                p.setPen(color);
                for(const auto &corner:parallax){
                    QVector3D ray=corner-from;
                    if(ray.lengthSquared()>0)line(from,from+ray.normalized()*farZ);
                }
            };
            rays(eye-half,QColor(89,123,200));
            rays(eye+half,QColor(201,108,87));
        }
        p.restore();
    }
    void moveBy(const QVector3D &v){auto &p=navigationPose();p.x+=v.x();p.y+=v.y();p.z+=v.z();}
    bool canNavigate(){
        if(!available())return false;
        if(drafting())return sameTarget();
        if(!useWork && directEdit && directEdit->isChecked()){
            if(button==Qt::NoButton || !sceneEdit)return false;
            if(!lightId.isEmpty() && !updateLight())return false;
            initial=draft=currentPose();draftVertical=lightVertical;
            if(!sceneEdit(initial,draft,false))return false;
            draftLight=lightId;draftLightHandle=lights.value(lightId).handle;
            draftTarget=shotCamera.value(s.shotId);draftFrame=s.frame;draftShot=s.shotId;
            ++s.revision;return true;
        }
        if(!useWork){
            // The automatic camera switch clears input. Keep the mouse press
            // even if a movement key or wheel event arrives before the drag.
            auto pending=button;bool pendingOrbit=orbitGesture,roll=held.contains(Qt::Key_R);
            if(!lightId.isEmpty())copyAndUseWork();
            else toggleCamera();
            button=pending;orbitGesture=pendingOrbit;if(roll)held.insert(Qt::Key_R);
        }
        return useWork && hasWork;
    }
    void endNavigation(bool restore){
        if(explainedDrag)QToolTip::hideText();
        invalidManipulation.clear();explainedDrag=false;
        button=Qt::NoButton;orbitGesture=false;
        if(!navigating)return;
        navigating=false;
        unsetCursor();
        if(restore && isActiveWindow())QCursor::setPos(pressGlobal);
    }
    void stopInput(bool restore=true){
        clearLasso();endPlot();endScrub(false,false,restore);finishSceneDrag(false);
        endNavigation(restore);endRelativeMotion(restore);
        drag3d.finish(false);held.clear();fly=Fly{};hover.clear();hot=-1;unsetCursor();
    }
public:
    TimelineBindings viewKeys;
    std::function<void()> createFirstCamera;
    // HandleShortcut_a52a0 (sfm_controller_r6.cpp:10-18): while a camera or
    // light is manipulated (m_b202) Toggle Play is the only global shortcut
    // still handled. Returns true when the key was the Toggle Play shortcut.
    std::function<bool(QKeyEvent*)> togglePlayKey;
    // Playback moves s.frame, which would make finishSceneDrag drop an
    // 'Edit Scene Camera or Light in Viewport' draft. Toggle Play commits it
    // first, as a mouse release would. Work-camera fly/orbit is unaffected.
    void commitSceneDrag(){if(drafting()){endNavigation(true);finishSceneDrag(true);}}
    void rejectManipulation(const QString &why){if(button!=Qt::NoButton)invalidManipulation=why;}
    std::function<QString(const QString&)> controlLabel;
    std::function<QSet<QString>(QSet<QString>&,QSet<QString>&)> readControlRows;
    QAction *directEdit=nullptr;
    std::function<bool(CameraPose,CameraPose,bool)> sceneEdit;
    // Writes the scene camera's focal distance as one "Set Camera Focal Distance" step.
    std::function<bool(float)> setFocalDistance;
    // CViewPortArea::SetAutoFocusDepth 0x317100: trace up to 5000 units from
    // the viewed camera through the click and focus it at the hit distance.
    // A light view has no DmeCamera focal distance, so retail does nothing.
    void autoFocusAt(QPoint pos){
        if(!available() || !lightId.isEmpty() || drafting())return;
        const auto view=projection();
        if(!view.focal || !view.area.contains(pos))return;
        const auto dir=view.ray(pos);
        float eye[]={view.eye.x(),view.eye.y(),view.eye.z()},ray[]={dir.x(),dir.y(),dir.z()},hit[3],normal[3];
        int model=-1;
        const bool traced=QtSurfaceTrace(eye,ray,nullptr,0,hit,normal,model);
        QtEndSurfaceTrace();
        if(!traced)return;
        const float distance=(QVector3D(hit[0],hit[1],hit[2])-view.eye).length();
        if(!qIsFinite(distance) || !(distance>0) || distance>=5000.f)return;
        // Same test as currentPose: without a work pose the scene camera is shown.
        if(useWork && hasWork){
            workPose.focus=distance;++s.revision;update();
        }else if(setFocalDistance)setFocalDistance(distance);
    }
    QPointer<Timestrip> strip;
    void previewFocalDistance(QSlider *slider,const QString &camera={}){
        focalSlider=slider;
        focalCamera=camera;
        update();
    }
    void stopDrag(){if(dragging() || button!=Qt::NoButton){stopInput();update();}}
    bool transforming()const{return drag3d.active();}
    bool previewPivot(const QString &id,QVector3D &target)const{
        if(!drag3d.active() || !drag3d.movingPivot() || drag3d.activeControl!=id)return false;
        target=drag3d.h.pivot+drag3d.h.worldBasis.mapVector(drag3d.pivotPreview);
        return true;
    }
    bool dragging()const{return pickingControls() || drafting() || previewAnchor>=0 || drag3d.active() || navigating || plotting;}
    void previewControl(const QString &id){menuPreview=id;update();}
    QStringList controlsBy(QPoint pos)const{
        if(!available() || tools3d.frame!=s.frame || frame.isNull())return {};
        // Keep the same tie order as controlAt, including colocated rigs.
        QVector<QPair<double,QString>> hits;
        visitControlHits(pos,true,16,[&](const QString &id,double score){
            hits.append(qMakePair(score,id));
        });
        std::stable_sort(hits.begin(),hits.end(),[](const auto &a,const auto &b){return a.first<b.first;});
        QStringList result;
        for(const auto &hit:hits)if(!result.contains(hit.second))result<<hit.second;
        return result;
    }
#include "viewport_image.inl"
    QToolButton *camera;
    QString cameraName;
    // CQTabbedToolButton::event (toolbutton.cpp:62-77) appends the first action's shortcut.
    QString toggleKeyText;
    void fitCameraLabel(){
        // SetFilmClip 0x1afa60 elides the camera name to the button width less 18.
        camera->setText(camera->fontMetrics().elidedText(cameraName,Qt::ElideLeft,qMax(0,camera->width()-18)));
    }
    bool useWork;
    bool monitorOnly=false;
    bool showTransformLabels=false;
    QAction *labelsAction=nullptr;
    // Per-view m_pAutoAimAction (CreateControls 0x1b0740).
    QAction *aimAction=nullptr;
    QAction *thirdsAction=nullptr,*safeAction=nullptr;
    QString lightId;
    CameraPose lightPose={};
    float lightVertical=0,draftVertical=0;
    QAction *useScene=nullptr;
    void publishLightDraft(EditorRequest &request)const{
        if(!drafting() || draftLight.isEmpty() || !sameTarget() || !isVisible() ||
           request.frame!=draftFrame || !validCamera(draft))return;
        request.draftLight=draftLightHandle;
        request.draftPose=draft;
        request.draftFovDelta=draft.fov-initial.fov;
    }
    bool overrideView()const{return drafting() || useWork || !lightId.isEmpty();}
    // A focal-distance slider drag on this viewport's shot camera.
    bool focusDragActive(){
        return focalSlider && focalSlider->isSliderDown() && !useWork &&
            cameraGroups.value(s.uid(s.shotId)).selected==focalCamera;
    }
    // viewport_area_r2c.cpp WantsContinuousRender_1a1a60 and r4d.cpp Slot4_1a3570:
    // Alt during a screen-space pivot drag puts the plane through the pivot.
    bool altPivotPlane(){
        return drag3d.active() && drag3d.movingPivot() &&
            QGuiApplication::queryKeyboardModifiers().testFlag(Qt::AltModifier);
    }
    // IsSessionShowingFocalPlane || m_b44 || the Alt pivot depth plane: retail
    // (moviedoc.cpp:15560-15567) then renders one sample, no refinement or blur.
    bool showingFocalPlane(){
        return showFocalPlane || (available() && lightId.isEmpty() && (focusDragActive() || altPivotPlane()));
    }
    bool sameCamera(const Viewport *other)const{return !drafting() && !other->drafting() && other->useWork==useWork && other->lightId==lightId;}
    CameraPose currentPose()const{
        if(drafting())return draft;
        if(!lightId.isEmpty())return lightPose;
        if(useWork && hasWork)return workPose;
        return sceneCameraPose();
    }
    bool updateLight(){
        if(lightId.isEmpty())return false;
        auto it=lights.constFind(lightId);
        if(it!=lights.constEnd() && it->shot==s.uid(s.shotId) && QtLightPose(it->handle,lightPose,&lightVertical))return true;
        lightId.clear();return false;
    }
    void lookThrough(QString id){
        stopInput();useWork=false;lightId=id;refresh();++s.revision;setFocus();
    }
    QString droppedObject(QDropEvent *e)const{
        if(!e->source() || !available())return {};
        auto id=QString::fromLatin1(e->mimeData()->data("application/x-sfm-view-object"));
        if(id.isEmpty())return {};
        auto shot=s.uid(s.shotId);
        return cameraGroups.value(shot).cameras.contains(id) ||
            (lights.contains(id) && lights.value(id).shot==shot)?id:QString();
    }
    bool available()const{return scenePose.fov>0 && scenePose.fov<180;}
    Viewport(bool secondary=false):useWork(secondary){
        setMinimumSize(240,135);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        setFocusPolicy(Qt::StrongFocus);setMouseTracking(true);setAcceptDrops(true);
        qApp->installEventFilter(this);
        camera=new QToolButton;
        camera->setFixedSize(128,32);
        // CreateControls 0x1b0740 (createcontrols_1b0740.cpp:115-117): the camera art,
        // which CQTabbedStyle paints under the label, as CreateTabbedToolButton maps it.
        {
            const QSize art(128,32);
            const QString path="tools:images/sfm/icon_cp_camera";
            QIcon artwork;
            artwork.addFile(path+".png",art,QIcon::Normal,QIcon::Off);
            artwork.addFile(path+"_activated.png",art,QIcon::Normal,QIcon::On);
            artwork.addFile(path+".png",art,QIcon::Selected,QIcon::Off);
            artwork.addFile(path+"_activated.png",art,QIcon::Selected,QIcon::On);
            artwork.addFile(path+"_disabled.png",art,QIcon::Disabled,QIcon::Off);
            camera->setIcon(artwork);camera->setIconSize(art);
        }
        camera->setToolButtonStyle(Qt::ToolButtonTextOnly);camera->setPopupMode(QToolButton::MenuButtonPopup);
        QMenu *menu=new QMenu(tr("Camera"),camera);camera->setMenu(menu);
        toggle=menu->addAction(tr("Switch to Work Camera"),this,SLOT(toggleCamera()));
        copy=menu->addAction(tr("Copy to Work Camera"),this,SLOT(copyAndUseWork()));
        lensReadout.setSingleShot(true);
        connect(&lensReadout,&QTimer::timeout,this,[this]{update();});
        lensAction=menu->addAction(tr("Work Camera Field of View..."));
        connect(lensAction,&QAction::triggered,this,[this]{
            if(!useWork || !hasWork || !available())return;
            bool ok=false;
            auto value=QInputDialog::getDouble(this,tr("Work Camera"),tr("Horizontal field of view at 4:3 (degrees)"),
                                               workPose.fov,1,179,3,&ok);
            if(ok)setNavigationFov(float(value));
        });
        lensPresets=menu->addMenu(tr("Work Camera Lens Presets"));
        lensPresets->setToolTipsVisible(true);
        const struct { const char *name; float fov; } presets[]={
            {"Very wide (100 degrees)",100.f},{"Wide (75 degrees)",75.f},
            {"Normal (50 degrees)",50.f},{"Telephoto (25 degrees)",25.f}
        };
        for(const auto &preset:presets){
            auto action=lensPresets->addAction(tr(preset.name));
            action->setToolTip(tr("Set the Work Camera's 4:3 reference field of view to %1 degrees.").arg(preset.fov));
            connect(action,&QAction::triggered,this,[this,value=preset.fov]{
                if(useWork && hasWork && available())setNavigationFov(value);
            });
        }
        useScene=menu->addAction(tr("Return to Scene Camera"),this,SLOT(showScene()));
        // The editor appends the guides after the retail camera menu entries.
        thirdsAction=new QAction(tr("Show Thirds"),menu);thirdsAction->setCheckable(true);
        connect(thirdsAction,SIGNAL(toggled(bool)),this,SLOT(showThirds(bool)));
        safeAction=new QAction(tr("Show Safe Areas"),menu);safeAction->setCheckable(true);
        connect(safeAction,SIGNAL(toggled(bool)),this,SLOT(showSafe(bool)));
        connect(camera,SIGNAL(clicked()),this,SLOT(clickCamera()));
        clock.start();refresh();
    }
    void cameraHints(int switchKey,int copyKey){
        toggle->setText(viewKeys.caption(switchKey,useWork?tr("Switch to Scene Camera"):tr("Switch to Work Camera")));
        toggleKeyText=viewKeys.actions.at(switchKey)->shortcut().toString(QKeySequence::NativeText);
        cameraTips();
        // OnAboutToShowCameraMenu 0x1b1fc0 renames Copy on the work camera (refresh disables it).
        copy->setText(viewKeys.caption(copyKey,useWork?tr("Copy to Scene Camera"):tr("Copy to Work Camera")));
    }
    void refresh(){
        updateLight();
        if(isVisible() && useWork && available() && !hasWork)copyCamera();
        const bool canCreate=!available() && createFirstCamera && s.shotId!=-1 && s.shot!="slug" &&
            cameraGroups.contains(s.uid(s.shotId)) && cameraGroups.constFind(s.uid(s.shotId))->selected.isEmpty();
        // SetFilmClip 0x1afa60 enables the button only with a shot under the playhead.
        camera->setEnabled((available() && s.shotId!=-1) || canCreate);
        toggle->setEnabled(available());
        QString label=canCreate?tr("Create Camera"):!available()?tr("<No Camera>"):useWork?tr("Work Camera"):s.camera;
        if(!lightId.isEmpty())label=lights.value(lightId).name;
        lensAction->setEnabled(useWork && hasWork && available());
        lensPresets->setEnabled(useWork && hasWork && available());
        copy->setEnabled(available() && !useWork);
        useScene->setVisible(!lightId.isEmpty());
        cameraName=label;fitCameraLabel();
        toggle->setText(useWork?tr("Switch to Scene Camera"):tr("Switch to Work Camera"));
        cameraCanCreate=canCreate;cameraTips();
        if(!available())stopInput();
    }
    bool cameraCanCreate=false;
    // CreateControls 0x1b0740 gives the button the tooltip "Camera". SetFilmClip
    // 0x1afa60 puts the CTRL-LEFT hint in the status bar while it is hovered
    // (SetToolTip 0x69cb20). x64 keeps its create hint as the tooltip.
    void cameraTips(){
        QString tip=tr("Camera");
        if(!toggleKeyText.isEmpty())tip+=QString(" (%1)").arg(toggleKeyText);
        camera->setToolTip(cameraCanCreate?tr("Create a scene camera for this shot"):tip);
        const QString status=cameraCanCreate || useWork || !available()?QString():
            tr("[CTRL]-[LEFT] copies Scene Camera to Work Camera and selects the Work Camera");
        if(camera->statusTip()==status)return;
        camera->setStatusTip(status);
        // Qt sends the clearing tip on Leave only while statusTip is set, so
        // update the status bar now if the button is hovered.
        if(camera->underMouse()){QStatusTipEvent tipEvent(status);QCoreApplication::sendEvent(camera,&tipEvent);}
    }
    void advance(){
        double dt=qMin(0.10,clock.restart()/1000.);
        if(previewAnchor>=0){
            if(!strip || strip->viewPreview<0 || !isActiveWindow() || !hasFocus() ||
               (relativeMotionActive && previewButton!=Qt::NoButton &&
                GetCapture()!=reinterpret_cast<HWND>(effectiveWinId())))endScrub(false,false,false);
            return;
        }
        if((button!=Qt::NoButton || relativeMotionActive) && (!isActiveWindow() || GetCapture()!=reinterpret_cast<HWND>(effectiveWinId())))stopInput(false);
        if(drafting() && !sameTarget()){stopInput();return;}
        if((!useWork && !drafting()) || (!fly.coasting && held.isEmpty()) || !hasFocus() || !available())return;
        if(pickingControls() || orbitGesture || drag3d.active()){fly=Fly{};return;}
        auto delta=fly.move(navigationPose(),held,QApplication::keyboardModifiers(),float(dt));
        if(!delta.isNull()){moveBy(delta);++s.revision;}
    }
signals:
    void viewObject(QString);
    void sequenceDropped(QString);
    void contextControls(QPoint);
    void manipulatorMenu(QPoint);
    void editedAxis(int);
    void editScene();
    void picked(QString,bool);
    void pickedGroup(QStringList,int);
    void switchTool(int);
    void unavailableHandle(QString reason);
    void inspectModel(int);
public slots:
    void showScene(){lookThrough(QString());}
    void clickCamera(){
        if(!available() && createFirstCamera){createFirstCamera();return;}
        if(!useWork && (QApplication::keyboardModifiers()&Qt::ControlModifier))copyAndUseWork();
        else toggleCamera();
    }
    void copyAndUseWork(){
        if(!available())return;
        copyCamera();if(!useWork)toggleCamera();
    }
    void toggleCamera(){
        if(!available())return;
        if(!useWork && !hasWork)copyCamera();
        lightId.clear();useWork=!useWork;stopInput();refresh();++s.revision;setFocus();
    }
    void copyCamera(){
        if(!available())return;
        workPose=lightId.isEmpty()?sceneCameraPose():lightPose;
        if(!(workPose.focus>1 && workPose.focus<100000))workPose.focus=128;
        hasWork=true;++s.revision;
    }
    void showThirds(bool on){thirds=on;update();}
    void showSafe(bool on){safe=on;update();}
protected:
    // CQViewportArea::m_nDragState==1 (controller_qt/viewport_area_r4c.cpp): a white
    // 40-alpha wash over the whole area while an accepted drop source hovers.
    bool dropHover=false;
    void setDropHover(bool on){if(dropHover==on)return;dropHover=on;update();}
    void paintDropHover(QPainter &p){if(dropHover)p.fillRect(rect(),QColor(255,255,255,40));}
    void dragEnterEvent(QDragEnterEvent *e){
        if(e->source() && e->mimeData()->data("application/x-sfm-root-sequence").size()==16){
            e->setDropAction(Qt::CopyAction);e->accept();setDropHover(true);return;
        }
        if(!droppedObject(e).isEmpty()){e->acceptProposedAction();setDropHover(true);}
        else{e->ignore();setDropHover(false);}
    }
    void dragLeaveEvent(QDragLeaveEvent*){setDropHover(false);}
    void dropEvent(QDropEvent *e){
        setDropHover(false);
        auto root=e->mimeData()->data("application/x-sfm-root-sequence");
        if(e->source() && root.size()==16){
            e->setDropAction(Qt::CopyAction);e->accept();
            emit sequenceDropped(QString::fromLatin1(root.toHex()));return;
        }
        auto id=droppedObject(e);
        if(id.isEmpty()){e->ignore();return;}
        e->acceptProposedAction();emit viewObject(id);
    }
    void showEvent(QShowEvent*){++s.revision;}
    void hideEvent(QHideEvent*){stopInput();dropHover=false;}
    void focusOutEvent(QFocusEvent*){stopInput(false);}
    void mouseDoubleClickEvent(QMouseEvent *e) override{
        if(!monitorOnly && tools3d.mode==ViewTools::Screen && e->button()==Qt::LeftButton &&
           !dragging() && partAt(e->pos())==ScreenGizmo::Pivot){
            emit editScene();
            if(!ScreenGizmo::setPivot(tools3d.selected,{}))emit unavailableHandle(tr("This control has no editable pivot."));
            update();return;
        }
        QWidget::mouseDoubleClickEvent(e);
    }
    void enterEvent(QEnterEvent *e)override{
        pickCursor(QApplication::keyboardModifiers(),true);
        QWidget::enterEvent(e);
    }
    void mousePressEvent(QMouseEvent *e){
        if(pickingControls() || plotting)return;
        // Handles stay drawn during the Shift preview, but clicks there
        // belong to the time selection (retail states 8/9).
        if(previewAnchor<0 && beginLasso(e)){pickCursor(e->modifiers());return;}
        if(beginPlot(e))return;
        // Shift normally previews time. An explicit click on a control
        // toggles that row before the preview starts a time selection.
        if(!monitorOnly && previewAnchor<0 && previewButton==Qt::NoButton && !drag3d.active() && button==Qt::NoButton &&
           e->button()==Qt::LeftButton && (e->modifiers()&Qt::ShiftModifier) &&
           !(e->modifiers()&Qt::AltModifier) && hasHandles()){
            auto id=controlAt(e->pos(),e->modifiers()&Qt::ControlModifier);
            if(!id.isEmpty()){endScrub();setFocus();emit picked(id,true);return;}
        }
        if(previewAnchor>=0){
            if(strip && previewButton==Qt::NoButton && (e->button()==Qt::LeftButton || e->button()==Qt::RightButton)){
                // A hover scrub that already warps the pointer keeps its accumulated x.
                const int x=relativeMotionActive?qRound(motionCursor.x()):e->x();
                strip->moveViewPreview(previewAnchor,x-previewX,e->modifiers());
                if(!relativeMotionActive)motionStart=e->globalPosition().toPoint();
                previewButton=e->button();strip->startViewRange(previewButton==Qt::RightButton,e->modifiers());
            }
            return;
        }
        if(!available() || button!=Qt::NoButton || drag3d.active())return;
        if(e->button()!=Qt::LeftButton && e->button()!=Qt::MiddleButton && e->button()!=Qt::RightButton)return;
        setFocus();if(!monitorOnly && pressHandle(e))return;
        // CQViewportArea::mousePressEvent states 0/5 (viewport_area_r7g):
        // without Alt, a right press calls ShowContextMenu 0x1adf60 at once.
        // A click on the manipulator opens the Manipulator Menu (0x1a94f0).
        // Retail has no plain right-drag dolly. Plain middle-drag pan stays
        // as an x64 extra (retail middle only plots while recording).
        if(e->button()==Qt::RightButton && !e->modifiers().testFlag(Qt::AltModifier)){
            if(!monitorOnly && partAt(e->pos())>=0)emit manipulatorMenu(e->pos());
            else emit contextControls(e->pos());
            return;
        }
        pressGlobal=e->globalPos();button=e->button();orbitGesture=e->modifiers().testFlag(Qt::AltModifier);
    }
    void mouseReleaseEvent(QMouseEvent *e){
        if(plotting){
            if(e->button()==Qt::MiddleButton)endPlot();
            return;
        }
        if(pickingControls()){
            if(e->button()!=Qt::LeftButton)return;
            const bool click=!drawingLasso() && pickFrame==s.frame && pickShot==s.shotId &&
                (e->position()-screenPath.first()).manhattanLength()<=8 && imageRect().contains(screenPath.first().toPoint());
            // CameraHelper::OnMousePressed 0x2fb6b0 +0x21c: a Ctrl-click also
            // auto-focuses the viewed camera. x64 skips it when the click picks a control.
            const QPoint at=screenPath.first().toPoint();
            const bool focus=click && pickMode(e->modifiers())==0;
            // Clip Editor (retail AS_OFF/AS_PLAYBACK): a Ctrl-click without a lasso drag inspects a model.
            // No control is picked there, so the click always focuses.
            if(click && strip && strip->mode==0){
                const int model=modelAt(at);
                clearLasso();pickCursor(e->modifiers());
                if(model!=-1)emit inspectModel(model);
                if(focus)autoFocusAt(at);
                return;
            }
            const bool focusAfterPick=focus && controlAt(at,true).isEmpty();
            commitLasso(e);pickCursor(e->modifiers());
            if(focusAfterPick)autoFocusAt(at);
            return;
        }
        if(previewAnchor>=0){
            if(strip && e->button()==previewButton){
                if(!moveScrub(e,true))return;
                const QPoint next=relativeMotionActive?mapFromGlobal(motionStart):e->pos();
                bool keep=e->modifiers().testFlag(Qt::ShiftModifier) && rect().contains(next);
                endScrub(true,keep);
                // Keep Shift held for a second drag to define the falloffs.
                if(keep && strip && strip->mode==1 && strip->beginViewPreview()){
                    previewAnchor=strip->viewPreview;previewX=next.x();setCursor(Qt::SizeHorCursor);
                }
            }
            return;
        }
        if(drag3d.active() && e->button()==Qt::LeftButton){
            moveHandle(e,true);
            bool edit=drag3d.active() && drag3d.component>=0;
            drag3d.finish(true);unsetCursor();
            if(edit)emit editedAxis(drag3d.component);
            update();
        }
        if(orbitGesture && e->buttons()!=Qt::NoButton){
            button=e->buttons().testFlag(Qt::LeftButton)?Qt::LeftButton:
                e->buttons().testFlag(Qt::MiddleButton)?Qt::MiddleButton:Qt::RightButton;
            return;
        }
        if(e->button()!=button)return;
        // The viewport menu opens on the right press (see mousePressEvent).
        endNavigation(true);finishSceneDrag(true);
    }
    void leaveEvent(QEvent*){clearControlCycle();if(previewButton==Qt::NoButton)endScrub();if(!dragging()){hover.clear();hot=-1;unsetCursor();update();}}
    void mouseMoveEvent(QMouseEvent *e){
        if(e->pos()!=cyclePoint)clearControlCycle();
        if(pickingControls()){
            if(!(e->buttons()&Qt::LeftButton))clearLasso();
            else{pickMods=e->modifiers();extendLasso(e->position());}
            return;
        }
        if(plotting){
            if(e->buttons()&Qt::MiddleButton)plotPoint(e->pos());
            else endPlot();
            return;
        }
        if(previewAnchor>=0){
            moveScrub(e,false);
            update();return;
        }
        if(drag3d.active()){moveHandle(e,false);update();return;}
        if(button==Qt::NoButton){
            if(!monitorOnly)hoverHandle(e->pos());
            if(pickCursorShown || (e->modifiers()&Qt::ControlModifier))pickCursor(e->modifiers(),true);
            return;
        }
        // Qt already owns Win32 capture from button down until button up.
        // Sample the live pointer so queued moves from a warp add no rotation.
        auto drag=button;
        if(!(e->buttons()&drag) || !isActiveWindow() || GetCapture()!=reinterpret_cast<HWND>(effectiveWinId())){
            stopInput(false);return;
        }
        QPoint d=QCursor::pos()-(navigating?anchor:pressGlobal);
        if(d.isNull())return;
        if(!navigating){
            if(!invalidManipulation.isEmpty() || !canNavigate()){explainDrag(e->pos());return;}
            if(orbitGesture)orbit.begin(navigationPose());
            QRect screen=screenForPoint(pressGlobal)->geometry();
            QRect visible=screen.intersected(QRect(mapToGlobal(QPoint()),size()));
            anchor=visible.isEmpty()?pressGlobal:visible.center();
            navigating=true;hover.clear();hot=-1;setCursor(Qt::BlankCursor);
        }
        QCursor::setPos(anchor);
        if(orbitGesture){
            if(orbit.drag(navigationPose(),d,e->buttons()))++s.revision;
            return;
        }
        QVector3D f,r,u;basis(f,r,u);
        float scale=2*navigationPose().focus*tan(navigationPose().fov*0.00872664626)/qMax(1.,qMin(double(width()),height()*double(cameraAspect())));
        // x64 extra: plain middle-drag pans. Retail has no plain right-drag
        // dolly; Alt+right (Orbit) still dollies.
        if(drag==Qt::MiddleButton)moveBy((u*d.y()-r*d.x())*scale);
        else fly.rotate(navigationPose(),d,held.contains(Qt::Key_R));
        ++s.revision;
    }
    void wheelEvent(QWheelEvent *e)override{
        if(cycleControls(e)){e->accept();return;}
        clearControlCycle();
        if(previewAnchor>=0){if(strip)strip->viewWheel(e);e->accept();return;}
        // CQViewportArea states 2/3, AddScale 0x258bf0. A wheel event
        // can precede the first mouse move and initialization of Orbit.
        int delta=e->angleDelta().y();
        if(gOptions.invertWheelFov)delta=-delta;
        const bool gesture=orbitGesture || button==Qt::LeftButton;
        const bool idle=button==Qt::NoButton && useWork;
        if(!delta || pickingControls() || drag3d.active() || (!gesture && !idle) || !canNavigate()){
            e->ignore();return;
        }
        setNavigationFov(gesture?navigationPose().fov+delta*.01f:
                   navigationPose().fov*float(pow(.9,delta/120.)));
        e->accept();
    }
    // CQViewportArea::OnKeyboardModifiersChanged (viewport_area_r4.cpp): Shift
    // pressed over an idle viewport focuses it and starts the preview scrub,
    // whichever widget had keyboard focus. Text entry keeps its Shift.
    bool eventFilter(QObject *o,QEvent *e)override{
        if(e->type()!=QEvent::KeyPress || o==this || !o->isWidgetType())return false;
        auto k=static_cast<QKeyEvent*>(e);
        if(k->key()!=Qt::Key_Shift || k->isAutoRepeat() || hasFocus() || !isVisible() ||
           !window()->isActiveWindow() || QApplication::widgetAt(QCursor::pos())!=this ||
           QApplication::mouseButtons()!=Qt::NoButton)return false;
        auto f=QApplication::focusWidget();
        if(f && (qobject_cast<QLineEdit*>(f) || qobject_cast<QTextEdit*>(f) || qobject_cast<QPlainTextEdit*>(f) ||
                 qobject_cast<QAbstractSpinBox*>(f) || (qobject_cast<QComboBox*>(f) && static_cast<QComboBox*>(f)->isEditable())))
            return false;
        if(QApplication::activePopupWidget())return false;
        setFocus(Qt::OtherFocusReason);
        if(!hasFocus())return false;
        QKeyEvent forwarded(k->type(),k->key(),k->modifiers(),k->nativeScanCode(),k->nativeVirtualKey(),
                            k->nativeModifiers(),k->text(),k->isAutoRepeat(),k->count());
        QCoreApplication::sendEvent(this,&forwarded);
        return true;
    }
    bool event(QEvent *e)override{
        // During a fly drag Ctrl modifies speed. Keep Ctrl+S, Ctrl+Z etc.
        // from reaching document shortcuts until the button is released.
        if(e->type()==QEvent::ShortcutOverride && button==Qt::LeftButton && !orbitGesture &&
           flyKey(static_cast<QKeyEvent*>(e)->key())){e->accept();return true;}
        if(e->type()==QEvent::ShortcutOverride && button==Qt::NoButton && !dragging()){
            auto k=static_cast<QKeyEvent*>(e);
            if(k->key()==Qt::Key_R && k->modifiers()==Qt::NoModifier && screenToolAction &&
               screenToolAction->shortcut()==QKeySequence(Qt::Key_R)){e->accept();return true;}
        }
        if(e->type()==QEvent::MouseButtonPress && held.contains(Qt::Key_R))rollUsed=true;
        if(e->type()==QEvent::FocusOut || e->type()==QEvent::MouseButtonPress){viewKeys.reset();clearControlCycle();}
        if((e->type()==QEvent::ShortcutOverride || e->type()==QEvent::KeyPress) &&
           button==Qt::NoButton && !dragging() && viewKeys.route(static_cast<QKeyEvent*>(e)))return true;
        return QWidget::event(e);
    }
    void keyPressEvent(QKeyEvent *e){
        int key=e->key();
        if(navigating && !e->isAutoRepeat() && togglePlayKey && togglePlayKey(e))return;
        if(key==Qt::Key_Escape && (dragging() || button!=Qt::NoButton)){stopDrag();return;}
        if(!e->isAutoRepeat() && (key==Qt::Key_Shift || key==Qt::Key_Control || key==Qt::Key_Alt))pickCursor(keyModifiers(e,true));
        if(key==Qt::Key_Alt && drag3d.movingPivot())update();
        if(gestureModifier(e,true) || pickingControls() || drag3d.active() || previewAnchor>=0)return;
        // CQViewportArea::keyPressEvent (viewport_area_r4b.cpp): Shift starts the preview only from
        // drag state 0. With Ctrl held the view is in pick state 5 and Shift picks the mode.
        if(key==Qt::Key_Shift && !e->isAutoRepeat() && !(e->modifiers()&Qt::ControlModifier) && strip && available() &&
           button==Qt::NoButton && held.isEmpty() && !fly.coasting && QApplication::widgetAt(QCursor::pos())==this &&
           strip->beginViewPreview()){
            motionStart=QCursor::pos();previewAnchor=strip->viewPreview;previewX=mapFromGlobal(motionStart).x();
            hover.clear();hot=-1;setCursor(Qt::SizeHorCursor);update();return;
        }
        if(key>=Qt::Key_1 && key<=Qt::Key_4){
            int mode[]={ViewTools::Select,ViewTools::Move,ViewTools::Rotate,ViewTools::Screen};
            emit switchTool(mode[key-Qt::Key_1]);return;
        }
        if(key==Qt::Key_Escape && overrideView()){showScene();return;}
        if(flyKey(key) && !orbitGesture){
            if(key==Qt::Key_R || canNavigate())held.insert(key);
            return;
        }
        QWidget::keyPressEvent(e);
    }
    void keyReleaseEvent(QKeyEvent *e){
        if(!e->isAutoRepeat() && (e->key()==Qt::Key_Shift || e->key()==Qt::Key_Control || e->key()==Qt::Key_Alt))pickCursor(keyModifiers(e,false));
        if(e->key()==Qt::Key_Alt && drag3d.movingPivot())update();
        if(gestureModifier(e,false))return;
        if(e->key()==Qt::Key_Shift && !e->isAutoRepeat() && previewButton==Qt::NoButton){
            endScrub();if(strip)strip->releaseViewShift();
        }
        if(e->key()==Qt::Key_R && !e->isAutoRepeat()){
            const bool tap=held.contains(Qt::Key_R) && !rollUsed && button==Qt::NoButton && !dragging();
            rollUsed=false;
            if(tap && screenToolAction && screenToolAction->isEnabled() &&
               screenToolAction->shortcut()==QKeySequence(Qt::Key_R))screenToolAction->trigger();
        }
        if(!e->isAutoRepeat())held.remove(e->key());
        QWidget::keyReleaseEvent(e);
    }
    void paintEvent(QPaintEvent*){
        QPainter p(this);p.fillRect(rect(),Qt::black);
        if(!edgeFrame.isNull()){
            paintImage(p,edgeFrame,edgeFraming);
            paintDropHover(p);
            return;
        }
        bool mapReady=false;
        const QString mapState=viewportStateText(mapReady);
        if(mapReady)EngineNotices::levelReady();
        // DrawMapLoadState: red, bold, 20 pixel text centred along the top of the area.
        auto paintMapState=[&]{
            if(mapState.isEmpty())return;
            p.save();
            QFont bold(font());bold.setPixelSize(20);bold.setBold(true);
            p.setFont(bold);p.setPen(Qt::red);
            p.drawText(rect(),Qt::AlignHCenter|Qt::AlignTop,mapState);
            p.restore();
        };
        // paintevent.cpp:231-246: the wash follows the frame copy and precedes the overlays.
        if(frame.isNull()){paintDropHover(p);paintMapState();return;}
        const QRect area=imageRect(),gate=gateRect().toRect();
        paintImage(p,frame,framing);
        // A heartbeat can repaint in the middle of a level load, when the
        // scene behind the overlays is gone: the held picture only.
        if(SessionMaps::gate.phase==SessionMaps::Gate::Load){paintMapState();return;}
        paintCameraBorder(p);
        paintDropHover(p);
        bool focalReadout=false;
        if(available() && lightId.isEmpty()){
            const bool adjustingFocus=focusDragActive();
            const bool altPivot=altPivotPlane();
            if(showFocalPlane || adjustingFocus || altPivot){
                const auto view=projection();
                const float focus=currentPose().focus;
                float plane=focus;
                if(altPivot)plane=HandleView::dot(drag3d.h.pivot+drag3d.h.worldBasis.mapVector(drag3d.pivotPreview)-view.eye,view.f);
                paintFocalPlane(p,view,plane);
                focalReadout=qIsFinite(focus);
                // viewport_area_r5j.cpp DrawFocalDistance_1a45c0: the camera's
                // focal distance, white, bold, 20 pixels.
                if(qIsFinite(focus)){
                    p.save();
                    QFont bold(font());bold.setPixelSize(20);bold.setBold(true);
                    p.setFont(bold);p.setPen(Qt::white);
                    p.drawText(area.adjusted(0,0,0,-8),Qt::AlignHCenter|Qt::AlignBottom,
                               QString::number(focus,'f',1));
                    p.restore();
                }
            }
        }
        // renderinteractiveframe.cpp:350-355: the shot camera's frustum shows
        // whenever the viewport camera is not the shot camera (the Work Camera
        // or a projected light looked through).
        if(available() && showCameraFrustum && (useWork || !lightId.isEmpty()))paintCameraFrustum(p,projection());
        if(!monitorOnly){
            // CQViewportArea::paintEvent (paintevent.cpp:75-130): the Shift
            // preview (drag states 8/9) still paints the transform path and the
            // manipulator. The handles reported with the shown preview frame
            // describe that pose, so they are drawn for it.
            const int rendered=tools3d.frame;
            if(strip && strip->viewPreview>=0 && rendered>=0)tools3d.frame=s.frame;
            paintHandles(p);
            tools3d.frame=rendered;
            paintPickerOverlay(p);
        }
        p.setPen(QColor(255,255,255,140));
        if(thirds)for(int i=1;i<=2;++i){
            int x=gate.left()+i*gate.width()/3,y=gate.top()+i*gate.height()/3;
            p.drawLine(x,gate.top(),x,gate.bottom());p.drawLine(gate.left(),y,gate.right(),y);
        }
        if(safe)for(int i=1;i<=2;++i){
            int dx=i*gate.width()/20,dy=i*gate.height()/20;
            p.drawRect(gate.adjusted(dx,dy,-dx,-dy));
        }
        if(previewAnchor>=0 && strip && strip->viewPreview>=0){
            const int offset=strip->viewPreview-previewAnchor;
            const QString text=tr("Preview  %1  (%2%3 frames)").arg(s.time(strip->viewPreview),
                offset>0?QString("+"):QString()).arg(offset);
            QRect tag(0,0,p.fontMetrics().horizontalAdvance(text)+16,p.fontMetrics().height()+6);
            tag.moveCenter(QPoint(area.center().x(),area.top()+tag.height()));
            p.fillRect(tag,QColor(255,193,84));p.setPen(Qt::black);p.drawText(tag,Qt::AlignCenter,text);
        }
        if(drafting()){
            const QString text=tr("Editing %1   -   Esc cancels").arg(draftLight.isEmpty()?s.camera:lights.value(draftLight).name);
            QRect tag(0,0,p.fontMetrics().horizontalAdvance(text)+16,p.fontMetrics().height()+6);
            tag.moveCenter(QPoint(area.center().x(),area.top()+tag.height()));
            p.fillRect(tag,QColor(156,48,32));p.setPen(Qt::white);p.drawText(tag,Qt::AlignCenter,text);
        }
        if(((useWork && hasWork) || drafting()) && available() && lensReadout.isActive()){
            const float reference=navigationPose().fov;
            const float aspect=cameraAspect();
            const float horizontal=2.f*atan(frustumVerticalTangent(reference)*aspect)*57.29577951308232f;
            const QString label=drafting() && !draftLight.isEmpty()?
                tr("Horizontal %1\u00b0   Vertical %2\u00b0").arg(draft.fov,0,'f',2).arg(draftVertical+draft.fov-initial.fov,0,'f',2):
                tr("4:3 reference %1\u00b0   View %2\u00b0 (%3:%4)").arg(reference,0,'f',2).arg(horizontal,0,'f',2).arg(gate.width()).arg(gate.height());
            QRect box(0,0,p.fontMetrics().horizontalAdvance(label)+18,p.fontMetrics().height()+8);
            box.moveTopLeft(area.topLeft()+QPoint(8,8));
            p.fillRect(box,QColor(0,0,0,185));p.setPen(Qt::white);
            p.drawText(box,Qt::AlignCenter,label);
        }
        paintMapState();
        // paintevent.cpp:258-261 gates the labels only on the document and
        // the Show Shot ID Overlay flag. DrawTimeLabels_1a40f0 draws them in
        // white QFont("Courier",24,Bold) with ForceOutline.
        if(showShotIdOverlay && s.film && s.fps>0){
            p.save();
            QFont overlay("Courier",24,QFont::Bold);
            overlay.setStyleStrategy(QFont::ForceOutline);
            p.setFont(overlay);
            p.setPen(Qt::white);
            // DrawTimeLabels_1a40f0 drops the shot name while the map state shows.
            if(mapState.isEmpty())p.drawText(area,Qt::AlignHCenter|Qt::AlignTop,s.shot.isEmpty()?QStringLiteral("<NO SHOT FOUND>"):s.shot);
            p.drawText(area,Qt::AlignLeft|Qt::AlignBottom,s.time(s.frame));
            // Outside a shot the shot time is the movie time.
            p.drawText(area,Qt::AlignRight|Qt::AlignBottom,s.shotId!=-1?
                TimeDisplay::format(s.shotTicks,s.fps,TimeDisplay::globalMode):s.time(s.frame));
            p.restore();
        }
        // paintevent.cpp:279-286: the shot's clip text on its first frame, white,
        // bold and 20 pixels, unless the view renders continuously or shows the
        // focal distance in that place.
        if(!focalReadout && !trail.playing && !dragging() && s.shotId!=-1){
            const QString shot=s.uid(s.shotId);
            for(const auto &c:s.clips)if(!c.lane && c.id==shot){
                if(c.begin==s.frame && !c.note.isEmpty()){
                    p.save();
                    QFont bold(font());bold.setPixelSize(20);bold.setBold(true);
                    p.setFont(bold);p.setPen(Qt::white);
                    p.drawText(rect(),Qt::AlignHCenter|Qt::AlignBottom,c.note);
                    p.restore();
                }
                break;
            }
        }
    }
};
